"""The rework's combat effects and props, built by code (REWORK_2026_12 §12, §13, §16): sets "combatfx" and "props".

usage (from pipeline/, with the venv's python: numpy and pillow; bpy only for --preview):
  python -m cozykit.fxprops [combatfx|props|all] [ids...] [--out R] [--no-catalog] [--preview] [--list]
    --out R        write meshes / previews under R instead of the repository (tests)
    --no-catalog   do not merge the pk_* entries into Content/Sunturn/Data/assets.json
    --preview      render each asset alone (three-quarter view, dark-dusk background; cozykit/fxstudio.py, Blender
                   Cycles on 2 threads) and the sheet of all of them (previews/assets/combatfx_props_sheet.jpg)

The road is the kit's (cozykit/kit.py): pure Python geometry (cozykit/solid.py, numpy), one GLB and one sidecar per
asset in Sunturn/SourceAssets/meshes/<set>/, a preview JPG under previews/assets/<set>/, the assets.json entries
(merged with every other pk_* sidecar, cozykit.kit.merge_catalog). Byte-stable: the same code gives the same bytes
(float64 maths, float32 output, painters seeded, deterministic encoders, files written only when their bytes change).

Space: built in glTF space (x right, y up, z toward the camera); sidecars and sockets are in scene space S (x, y, -z).
Profiles: an effect that glows uses profile "fx" (profiles/fx.json: emit_<use> slots, emissiveFactor x an emissive
picture x KHR_materials_emissive_strength, base colour near black, so the shell's slot emission path sets its colour
(EmissiveFactor) and its nits (EmissiveStrength)); a solid thing uses profile "kit" (lit: painted base colours, metallic
and roughness factors; no photographs). Every prop and every solid projectile is a code-built STAND-IN ("standin": true
in its sidecar) until generated pieces replace it (CLAUDE.md: every object on the screen is made from generated pieces);
light, smoke and dust are effects ("standin": false).
"""
import hashlib
import io
import json
import math
import os
import sys

import numpy as np

from . import KIT_VERSION
from . import glb as glbmod
from . import paths, sidecar
from . import profile as profmod
from . import solid as S
from .solid import Soup

ID_PREFIX = 'pk'
SETS = ('combatfx', 'props')
SHEET = os.path.join('previews', 'assets', 'combatfx_props_sheet.jpg')
# the staff's flame by level (REWORK §8.2: copper -> amber -> gold -> pale gold -> sun-white), sRGB; the shell tints
# the slash's emit slot with these (EmissiveFactor); the game's data (gear.json) has the last word
STAFF_TINTS = {'1': '#c8743a', '2': '#e3963f', '3': '#efbf4f', '4': '#f2db98', '5': '#fff5e3'}


class FxError(Exception):
    pass


# ------------------------------------------------------------------------------------------------
# colours, materials, pictures
# ------------------------------------------------------------------------------------------------

def lin(hexc):
    """sRGB '#rrggbb' -> linear (r, g, b) (glTF factors are linear)."""
    h = hexc.lstrip('#')
    out = []
    for i in (0, 2, 4):
        c = int(h[i:i + 2], 16) / 255.0
        out.append(c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4)
    return [round(v, 4) for v in out]


def lit(base='#808080', metal=0.0, rough=0.8, tex=None):
    m = {'pbrMetallicRoughness': {'baseColorFactor': lin(base) + [1.0] if tex is None else [1.0, 1.0, 1.0, 1.0],
                                  'metallicFactor': float(metal), 'roughnessFactor': float(rough)}}
    if tex is not None:
        m['pbrMetallicRoughness']['baseColorTexture'] = {'index': tex}
    return m


def glow(color, nits, tex=None, base='#050404'):
    """An emissive slot: emissive = picture (or white) x factor x strength (nits); base colour near black, rough."""
    m = {'pbrMetallicRoughness': {'baseColorFactor': lin(base) + [1.0], 'metallicFactor': 0.0, 'roughnessFactor': 0.9},
         'emissiveFactor': lin(color),
         'extensions': {'KHR_materials_emissive_strength': {'emissiveStrength': float(nits)}}}
    if tex is not None:
        m['emissiveTexture'] = {'index': tex}
    return m


def to8(img):
    return (np.clip(img, 0.0, 1.0) * 255.0 + 0.5).astype(np.uint8)


def png_bytes(img):
    from PIL import Image
    a8 = to8(img)
    if a8.ndim == 2:
        a8 = np.repeat(a8[..., None], 3, 2)
    buf = io.BytesIO()
    Image.fromarray(a8, 'RGB').save(buf, 'PNG', optimize=True)
    return buf.getvalue()


def jpg_bytes(img, px):
    from . import paint
    return paint.encode(img, px, masked=False, quality=88)


def srgb(v):
    """linear value -> sRGB-encoded value (pictures are stored sRGB)."""
    v = np.clip(v, 0.0, 1.0)
    return np.where(v <= 0.0031308, v * 12.92, 1.055 * np.power(v, 1 / 2.4) - 0.055)


def noise1(n, cells, seed, octaves=3):
    """Smooth 1D value noise in [0, 1], n samples, wrapping."""
    rng = np.random.default_rng(seed)
    out = np.zeros(n)
    amp, tot, c = 1.0, 0.0, cells
    for _ in range(octaves):
        g = rng.random(c + 1)
        g[-1] = g[0]
        x = np.linspace(0, c, n, endpoint=False)
        i = x.astype(int)
        f = x - i
        f = f * f * (3 - 2 * f)
        out += amp * (g[i] + (g[i + 1] - g[i]) * f)
        tot += amp
        amp *= 0.5
        c *= 2
    return out / tot


def stretch(a):
    lo, hi = float(a.min()), float(a.max())
    return (a - lo) / max(hi - lo, 1e-9)


def noise2(h, w, cells, seed, octaves=4):
    from . import paint
    return paint.value_noise(h, w, cells, np.random.default_rng(seed), octaves).astype(np.float64)


def smoothstep(a, b, x):
    t = np.clip((x - a) / (b - a), 0.0, 1.0)
    return t * t * (3 - 2 * t)


# -- the light pictures (linear values, stored sRGB, grey: the slot's factor gives the colour) ----------------------

def _streaks(size, seed, cells=46):
    """Fine streaks along u (lines of constant v), each fading in and out along u: the motion of a sweep."""
    lines = 0.80 + 0.20 * stretch(noise1(size, cells, seed, 3))[:, None]
    fade = 0.45 + 0.55 * noise2(size, size, 5, seed + 1, 2)
    return 1.0 - (1.0 - lines) * fade


def glow_slash(size=256, seed=11):
    """The slash's light: columns = u along the arc (tail 0 .. head 1), rows = v across (the cutting edge 0 .. the inner
    edge 1). A white-hot line just inside the cutting edge, a hot zone behind it, then a body that glows all through but
    much dimmer (the mesh is opaque: it must never fall to black, or it reads as a solid blade), dimmest at the inner
    edge; the tail fades (the oldest part of the sweep); slow flicker and fine streaks along the arc."""
    u = (np.arange(size) + 0.5) / size
    v = (np.arange(size) + 0.5) / size
    U, V = np.meshgrid(u, v)
    core = np.exp(-((V - 0.03) / 0.030) ** 2)
    hot = 0.45 * np.exp(-((V - 0.10) / 0.10) ** 2)
    body = 0.17 + 0.17 * np.exp(-((V - 0.30) / 0.30) ** 2)
    inner = 1.0 - 0.40 * smoothstep(0.55, 1.0, V)
    along = 0.34 + 0.66 * smoothstep(0.0, 0.90, U) ** 1.3
    flicker = 0.80 + 0.20 * stretch(noise2(size, size, 3, seed + 2, 2))
    val = (0.80 * core + hot + body * inner) * along * flicker * (0.80 + 0.20 * _streaks(size, seed))
    return srgb(np.clip(val, 0.0, 1.0))


def glow_wave(size=256, seed=21):
    """The sun-crescent's light: columns = u from the lower tip (0) to the upper tip (1), rows = v from the leading
    (outer) edge (0) to the trailing edge (1). A white-hot leading line, a hot zone behind it, a body that glows all
    through but dimmer, dimmest at the trailing edge and the tips; slow flicker and streaks along it."""
    u = (np.arange(size) + 0.5) / size
    v = (np.arange(size) + 0.5) / size
    U, V = np.meshgrid(u, v)
    rim = np.exp(-((V - 0.03) / 0.035) ** 2)
    hot = 0.60 * np.exp(-((V - 0.11) / 0.11) ** 2)
    body = 0.13 + 0.17 * np.exp(-((V - 0.32) / 0.28) ** 2)
    trail = 1.0 - 0.50 * smoothstep(0.50, 1.0, V)
    tips = 0.35 + 0.65 * np.sin(np.pi * U) ** 0.8
    flicker = 0.70 + 0.30 * stretch(noise2(size, size, 3, seed + 2, 2))
    val = (0.80 * rim + hot + body * trail) * tips * flicker * (0.62 + 0.38 * _streaks(size, seed, 34))
    return srgb(np.clip(val, 0.0, 1.0))


def glow_ring(size=256, seed=31):
    """The shock ring's light: columns = u round the ring (from behind), rows = v from the outer (leading) edge (0) to the
    inner edge (1). A white-hot line along the crest, a hot zone at the leading face, a body that glows all through but
    dimmer, dimmest at the inner edge; its strength wandering round the ring (never out: the breaks are in the mesh),
    fine radial striations (it moves outward)."""
    u = (np.arange(size) + 0.5) / size
    v = (np.arange(size) + 0.5) / size
    U, V = np.meshgrid(u, v)
    crest = np.exp(-((V - 0.16) / 0.045) ** 2)
    hot = 0.45 * np.exp(-((V - 0.12) / 0.12) ** 2)
    body = 0.28 + 0.18 * np.exp(-((V - 0.35) / 0.25) ** 2)
    inner = 1.0 - 0.35 * smoothstep(0.50, 1.0, V)
    round_ = ring_strength(size, seed)[None, :]
    stria = 0.78 + 0.22 * stretch(noise1(size, 150, seed + 1, 2))[None, :]
    val = (0.75 * crest + hot + body * inner) * round_ * stria
    return srgb(np.clip(val, 0.0, 1.0))


def ring_strength(size=256, seed=31):
    """How strongly the shock ring burns round its circumference (0.55..1, u from behind): its picture's brightness
    and its crest's height both follow it."""
    return 0.55 + 0.45 * smoothstep(0.15, 0.85, stretch(noise1(size, 7, seed, 3)))


def tongues(t, n, seed, depth=0.4, tip=0.3, jitter=0.35):
    """A modulation (len(t),) in [1 - depth, 1] along t (0..1): n tongues of flame along an edge, irregular in spacing
    and size. 1 at a tongue's tip, 1 - depth * (0.6..1) at the notch between two. tip: where in its period the tip
    stands (0.5 a symmetric tongue; less: its tip leans back toward t = 0, a tongue swept behind a moving edge)."""
    rng = np.random.default_rng(seed)
    t = np.asarray(t, np.float64)
    phase = n * t + jitter * (noise1(len(t), 3, seed, 2) - 0.5) * 2.0
    k = np.floor(phase).astype(np.int64)
    s = phase - k
    amp = rng.uniform(0.6, 1.0, int(n) + 4)[np.clip(k + 2, 0, int(n) + 3)]
    rise = np.clip(s / tip, 0.0, 1.0) ** 0.75
    fall = np.clip((1.0 - s) / (1.0 - tip), 0.0, 1.0) ** 1.35
    f = np.where(s < tip, rise, fall)
    return 1.0 - depth * amp * (1.0 - f)


def glow_bulb(size=128, seed=41):
    """The pogo bulb's glass: columns = u round, rows = v along its profile (bottom tip 0 .. neck 1). Brightest across
    the middle (the filament's glow behind the glass), dim at the neck and the tip; a faint streak where the
    filament hangs."""
    u = (np.arange(size) + 0.5) / size
    v = (np.arange(size) + 0.5) / size
    U, V = np.meshgrid(u, v)
    body = 0.30 + 0.70 * np.exp(-((V - 0.45) / 0.26) ** 2)
    neck = 1.0 - 0.6 * smoothstep(0.8, 1.0, V)
    fil = 1.0 + 0.25 * np.exp(-((np.abs(((U - 0.5 + 0.5) % 1.0) - 0.5)) / 0.04) ** 2) * np.exp(-((V - 0.5) / 0.18) ** 2)
    val = np.clip(body * neck * fil, 0.0, 1.0)
    return srgb(val)


# -- the painted surfaces (sRGB values) -------------------------------------------------------------------------

def paint_iron(size=256, seed=51, base='#363432', rust=('#4d3b2f', '#5f4634'), light=1.0):
    from . import paint
    rng = np.random.default_rng(seed)
    img = np.empty((size, size, 3), np.float32)
    img[:] = paint.hexc(base) * light
    n = paint.value_noise(size, size, 6, rng, 4)
    img *= (0.80 + 0.40 * n)[..., None]
    r = paint.value_noise(size, size, 5, rng, 4)
    m = np.clip((r - 0.64) / 0.16, 0, 1)[..., None] * 0.55
    img[:] = img * (1 - m) + paint.hexc(rust[0]) * m
    k = size / 256.0
    for _ in range(int(30 * k * k)):
        x, y = rng.random() * size, rng.random() * size
        paint.stroke(img, x, y, np.pi / 2 + rng.normal(0, 0.08), rng.uniform(14, 40) * k, rng.uniform(1.5, 3) * k,
                     paint.jitter(paint.hexc(rust[1]), rng), rng.uniform(0.10, 0.25), wrap=True)
    for _ in range(int(500 * k * k)):
        x, y = rng.random() * size, rng.random() * size
        c = paint.hexc(base) * rng.uniform(0.7, 1.3) * light
        paint.stroke(img, x, y, rng.random() * np.pi, rng.uniform(3, 8) * k, rng.uniform(2, 4) * k, c,
                     rng.uniform(0.2, 0.5), wrap=True)
    return np.clip(img, 0, 1)


def paint_brass(size=256, seed=61, base='#7a6338', polish='#a68a52', tarnish='#504024', patina='#5a6e5c'):
    from . import paint
    rng = np.random.default_rng(seed)
    img = np.empty((size, size, 3), np.float32)
    img[:] = paint.hexc(base)
    n = paint.value_noise(size, size, 4, rng, 4)
    t = paint.value_noise(size, size, 7, rng, 4)
    img[:] = paint.mix(paint.mix(paint.hexc(tarnish), paint.hexc(base), np.clip(n * 1.6, 0, 1)[..., None]),
                       paint.hexc(polish), np.clip((t - 0.55) * 2.2, 0, 1)[..., None])
    p = paint.value_noise(size, size, 9, rng, 3)
    m = np.clip((p - 0.70) / 0.10, 0, 1)[..., None] * 0.55
    img[:] = img * (1 - m) + paint.hexc(patina) * m
    k = size / 256.0
    for _ in range(int(400 * k * k)):
        x, y = rng.random() * size, rng.random() * size
        paint.stroke(img, x, y, rng.normal(0, 0.15), rng.uniform(8, 24) * k, rng.uniform(1.5, 3) * k,
                     paint.jitter(img[int(y) % size, int(x) % size] * rng.uniform(0.85, 1.18), rng),
                     rng.uniform(0.2, 0.5), wrap=True)
    return np.clip(img, 0, 1)


def paint_wood(size=512, seed=71, planks=5, vertical=False):
    """Weathered wood: silvered grey-brown planks (not orange), dark gaps, a little dirt low down."""
    from . import paint
    return paint.wood(size=size, seed=seed, base_c='#74695d', light='#988c7c', dark='#3a332c', planks=planks,
                      vertical=vertical, top=1.04, base=0.86, dirt=True, gaps=True)


def paint_soot(size=256, seed=81):
    """A soot feather's vane: rows = v (0 the upper edge .. 0.5 the shaft .. 1 the lower edge), columns = u from the
    quill (0) to the tip (1). Barbs as fine strokes slanting from the shaft toward the tip, darker and frayed at the
    edges, a few ash-grey wisps."""
    from . import paint
    rng = np.random.default_rng(seed)
    img = np.empty((size, size, 3), np.float32)
    img[:] = paint.hexc('#2c292a')
    k = size / 256.0
    for _ in range(int(1600 * k * k)):
        x = rng.random() * size
        y = rng.random() * size
        side = -1.0 if y < size / 2 else 1.0
        ang = side * np.radians(32) + rng.normal(0, 0.06)
        dist = abs(y - size / 2) / (size / 2)
        c = paint.hexc('#4a4446') * (1.05 - 0.45 * dist) * rng.uniform(0.75, 1.25)
        paint.stroke(img, x, y, ang, rng.uniform(10, 26) * k, rng.uniform(0.8, 1.6) * k, c, rng.uniform(0.25, 0.6))
    for _ in range(int(40 * k * k)):
        x, y = rng.random() * size, rng.random() * size
        paint.stroke(img, x, y, rng.normal(0, 0.3), rng.uniform(10, 30) * k, rng.uniform(3, 7) * k,
                     paint.hexc('#6a6466'), rng.uniform(0.10, 0.25))
    vv = (np.arange(size) + 0.5) / size
    edge = np.clip(np.abs(vv - 0.5) * 2.0, 0, 1)
    img *= (1.0 - 0.45 * smoothstep(0.75, 1.0, edge))[:, None, None]
    img *= (0.80 + 0.20 * smoothstep(0.0, 0.25, (np.arange(size) + 0.5) / size))[None, :, None]
    return np.clip(img, 0, 1)


def paint_smoke(size=256, seed=91, ang=0.0):
    """Turned smoke: charcoal with soft, cloudy paler billows (no strokes: lines along the band read as wood grain)."""
    from . import paint
    rng = np.random.default_rng(seed)
    img = np.empty((size, size, 3), np.float32)
    img[:] = paint.hexc('#2c2a29')
    lo = paint.value_noise(size, size, 3, rng, 3)
    hi = paint.value_noise(size, size, 9, rng, 3)
    cloud = np.clip(0.55 * lo + 0.45 * hi, 0.0, 1.0)
    pale = smoothstep(0.45, 0.85, cloud)[..., None]
    img[:] = img * (0.78 + 0.40 * cloud[..., None]) * (1.0 - 0.55 * pale) + paint.hexc('#625b56') * 0.55 * pale
    return np.clip(img, 0, 1)


# ------------------------------------------------------------------------------------------------
# geometry helpers shared by the recipes
# ------------------------------------------------------------------------------------------------

def closed(s):
    """Turn a closed soup so its signed volume is positive (outside out)."""
    a, b, c = s.tris[:, 0], s.tris[:, 1], s.tris[:, 2]
    vol = np.einsum('ij,ij->i', a, np.cross(b, c)).sum() / 6.0
    return s.flipped() if vol < 0 else s


def loop_v(s_vals):
    """v values of a lens cross-section loop: front s0..s_{n-1}, back s_{n-2}..s1, then the wrap (s0)."""
    s_vals = list(s_vals)
    return np.array(s_vals + s_vals[-2:0:-1] + [s_vals[0]])


def lens_sheet(edge_out, edge_in, thick, bow, nu, nv=9, power=0.8, skew=0.0):
    """A thin closed lens-shaped sheet between two edges (nu points each, glTF x, y): across it (s 0 = the outer edge
    .. 1 = the inner edge) the thickness swells to thick[i] (sharp at both edges), its middle plane bowed toward the
    camera by bow[i, j] (z). Returns (points (nu, 2nv-2, 3), v of the loop)."""
    s = np.linspace(0.0, 1.0, nv)
    sk = s ** (1.0 + skew) if skew else s
    eo = np.asarray(edge_out, np.float64)
    ei = np.asarray(edge_in, np.float64)
    base = eo[:, None, :] + (ei - eo)[:, None, :] * sk[None, :, None]
    prof = np.sin(np.pi * s) ** power
    half = 0.5 * np.asarray(thick)[:, None] * prof[None, :]
    z0 = np.asarray(bow)
    front = np.concatenate([base, (z0 + half)[..., None]], -1)
    back = np.concatenate([base, (z0 - half)[..., None]], -1)
    loop = np.concatenate([front, back[:, -2:0:-1]], 1)
    return loop, loop_v(s)


def rivet(at, normal, r=0.016, h=0.008, segs=8):
    """A small dome standing on a surface at `at`, facing `normal` (one of the axes, signed)."""
    prof = [(r, 0.0), (r * 0.92, h * 0.45), (r * 0.62, h * 0.85), (0.0, h)]
    d = S.lathe(prof, segs, smooth=70.0)
    n = np.asarray(normal, float)
    n = n / np.linalg.norm(n)
    up = np.array([0.0, 1.0, 0.0])
    if np.allclose(n, up):
        m = np.eye(3)
    elif np.allclose(n, -up):
        m = S.rot('x', 180)
    else:
        ax = np.cross(up, n)
        m = S.rot(ax / np.linalg.norm(ax), math.degrees(math.acos(np.clip(np.dot(up, n), -1, 1))))
    return d.apply(m, at)


def ring_link(length, width, wire, segs=6, pts=14):
    """One chain link: a stadium path (length along y, width along x) swept by a wire of radius `wire`."""
    a = (length - width) / 2.0
    r = width / 2.0
    path = []
    n2 = pts // 2
    for k in range(n2):
        t = math.pi * k / (n2 - 1)
        path.append((r * math.cos(t), a + r * math.sin(t), 0.0))
    for k in range(n2):
        t = math.pi + math.pi * k / (n2 - 1)
        path.append((r * math.cos(t), -a + r * math.sin(t), 0.0))
    return S.tube(path, wire, segs, closed=True, smooth=75.0)


def polar(r, phi):
    return np.stack([r * np.cos(phi), r * np.sin(phi)], -1)


def grain_uv(s, grain, band, su=1.2, u0=0.0):
    """UVs for a beam of wood: u along `grain` (metres * su, from u0), v across each face inside `band` (v0, v1: one
    painted plank of the picture, so no plank gap runs across the beam)."""
    g = np.asarray(grain, np.float64)
    g = g / np.linalg.norm(g)
    n = np.cross(s.tris[:, 1] - s.tris[:, 0], s.tris[:, 2] - s.tris[:, 0])
    n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12)
    h = np.cross(n, g)
    hl = np.linalg.norm(h, axis=1, keepdims=True)
    end = hl[:, 0] < 0.5                                  # an end face: its own x-y across
    h = np.where(end[:, None], np.cross(n, [0.0, 0.0, 1.0] if abs(g[2]) < 0.9 else [1.0, 0.0, 0.0]), h)
    h /= np.maximum(np.linalg.norm(h, axis=1, keepdims=True), 1e-12)
    pts = s.tris.reshape(-1, 3)
    uv = np.zeros(s.tris.shape[:2] + (2,))
    uv[..., 0] = u0 + (s.tris @ g) * su
    for k in range(len(s.tris)):
        proj = pts @ h[k]
        lo, hi = proj.min(), proj.max()
        f = (s.tris[k] @ h[k] - lo) / max(hi - lo, 1e-9)
        uv[k, :, 1] = band[0] + (band[1] - band[0]) * f
    return Soup(s.tris.copy(), uv, s.smooth.copy())


# ------------------------------------------------------------------------------------------------
# recipes: each returns dict(slots [(soup, slot)], mats {slot: material}, images [(name, mime, bytes)],
#           sockets {name: S-space dict}, extra {sidecar fields}, notes, origin)
# ------------------------------------------------------------------------------------------------

RECIPES = {}


def recipe(aid, set_name, profile, origin, tags, standin):
    def deco(fn):
        RECIPES[aid] = dict(id=aid, set=set_name, profile=profile, origin=origin, tags=list(tags), standin=standin,
                            fn=fn)
        return fn
    return deco


# -- combatfx: light ------------------------------------------------------------------------------------------------

SLASH_R = 1.75          # the outer edge's radius: the sweep's reach (REWORK §15.3: 1.75 / 1.90 m)
SLASH_LEN = 2.2         # along the outer edge
SLASH_W = 0.35          # at its widest
SLASH_FULL = (0.56, 0.72)   # where along the arc (tail 0 .. head 1) it runs at its full width: a curved band whose
# inner edge is concentric with the cutting edge (a crescent ribbon, not a leaf: a width of 0.35 m bulging in the
# middle of a 72-degree arc would bow the inner edge the wrong way), tapering slowly to the tail, quickly to the head
# the tail frays into thin trailing streaks: (depth inside the cutting edge, width, where it starts along the arc
# (t < 0: past the tail's tip)), each running along its circle until the band would meet it
SLASH_STREAKS = ((0.010, 0.012, -0.17), (0.045, 0.016, -0.13), (0.086, 0.018, -0.09), (0.130, 0.014, -0.06))


def _slash_width(t):
    tt = np.clip(t, 0.0, 1.0)
    a, b = SLASH_FULL
    rise = np.sin(0.5 * np.pi * np.clip(tt / a, 0.0, 1.0)) ** 1.5
    fall = np.sin(0.5 * np.pi * np.clip((1.0 - tt) / (1.0 - b), 0.0, 1.0)) ** 1.1
    # the inner edge is not a drawn circle: a slow, slight wave along it (a swept trail)
    return SLASH_W * rise * fall * (0.97 + 0.03 * np.sin(2 * np.pi * 2.3 * tt + 0.7))


@recipe('pk_fx_slash_arc', 'combatfx', 'fx', 'custom', ('effect', 'light', 'slash'), False)
def slash_arc():
    theta = SLASH_LEN / SLASH_R
    nu, nv = 161, 7
    t = np.linspace(0.0, 1.0, nu)
    w = _slash_width(t)
    w[0] = w[-1] = 0.0
    phi = theta * (t - 0.5)
    out = polar(np.full(nu, SLASH_R), phi)
    inn = polar(SLASH_R - w, phi)
    thick = 0.016 * w / SLASH_W
    s = np.linspace(0.0, 1.0, nv)

    def bow(tq, depth):
        # very slightly curved in depth: the middle of the arc 6 cm nearer the camera than its tips, and 3 cm farther
        # back for every 0.35 m in from the cutting edge (a shallow cone: the swept surface of a swing)
        return 0.06 * np.sin(np.pi * np.clip(tq, 0.0, 1.0)) - 0.03 * depth / SLASH_W
    P, v = lens_sheet(out, inn, thick, bow(t[:, None], w[:, None] * s[None, :]), nu, nv, power=0.75)
    parts = [closed(S.grid(P, t, v, wrap_v=True, smooth=55.0))]
    # the frayed tail: thin streaks along circles just inside the cutting edge, from past the tail's tip to where the
    # body widens to them; they take the tail's end of the picture (u 0 .. 0.03: the oldest, dimmest light)
    tt = np.linspace(0.0, 1.0, 2001)
    wt = _slash_width(tt)
    for d, sw, ta in SLASH_STREAKS:
        clear = np.nonzero(wt > d - sw / 2 - 0.012)[0]
        tb = float(tt[clear[0]]) if len(clear) else 0.5
        nk = 48
        tk = np.linspace(ta, tb, nk)
        g = np.sin(np.pi * np.linspace(0.0, 1.0, nk)) ** 0.7
        r_mid = SLASH_R - d
        o = polar(r_mid + 0.5 * sw * g, theta * (tk - 0.5))
        i = polar(r_mid - 0.5 * sw * g, theta * (tk - 0.5))
        sk = np.linspace(0.0, 1.0, 5)
        depth = (d - 0.5 * sw + sw * (1.0 - sk))[None, :] + 0.0 * tk[:, None]
        Pk, vk = lens_sheet(o, i, 0.004 * g, bow(tk[:, None], depth), nk, 5, power=0.8)
        uk = 0.03 * np.linspace(0.0, 1.0, nk)
        vk = d / SLASH_W + (vk - 0.5) * sw / SLASH_W
        parts.append(closed(S.grid(Pk, uk, vk, wrap_v=True, smooth=55.0)))
    soup = S.join(parts)
    images = [('pk_fx_slash_arc_light', 'image/png', png_bytes(glow_slash()))]
    mats = {'emit_slash': glow(STAFF_TINTS['1'], 8.0, tex=0)}
    extra = {'uv': 'u along the arc: 0 at the tail (%.0f deg, below +x) .. 1 at the head (+%.0f deg); v across: 0 at the '
                   'cutting edge .. 1 at the inner edge, on both faces (a fade from the edge reads v; a sweep reads u); '
                   'the tail\'s streaks, past the tip, take u 0 .. 0.03 (the oldest light) and v by their depth'
                   % (-math.degrees(theta) / 2, math.degrees(theta) / 2),
             'arc': {'centre': [0, 0, 0], 'radius': SLASH_R, 'degrees': round(math.degrees(theta), 2),
                     'length': SLASH_LEN, 'width': SLASH_W},
             'tints': dict(STAFF_TINTS), 'life_ms': 120}
    notes = ('the slash: a thin crescent of light %.2f m along its cutting edge (a clean circle of radius %.2f m about '
             'the origin, the swing\'s centre: her grip), %.2f m at its widest: a curved band whose inner edge runs '
             'concentric with the cutting edge from %.0f to %.0f %% along the arc, tapering slowly to the tail and '
             'quickly to the head, sharp at both ends, its tail fraying into four thin streaks that run on past the '
             'tip; a lens 1.6 cm thick at '
             'most, bowed 6 cm toward the camera; it lies in the x-y plane, its middle on +x. emit_slash: the picture '
             '(a white-hot line inside the cutting edge, a body that glows all through, dimmer toward the inner edge, '
             'the tail fading, streaks along the arc) x EmissiveFactor (the staff level\'s tint, "tints"; level 1 '
             'copper as authored) x EmissiveStrength (8 nits as authored; the shell fades it over its 120 ms). The '
             'shell scales it by reach / %.2f and turns it by the strike\'s angle; turned 180 degrees about x it '
             'sweeps the other way.' % (SLASH_LEN, SLASH_R, SLASH_W, 100 * SLASH_FULL[0], 100 * SLASH_FULL[1],
                                        SLASH_R))
    return dict(slots=[(soup, 'emit_slash')], mats=mats, images=images, extra=extra, notes=notes)


@recipe('pk_fx_sun_crescent', 'combatfx', 'fx', 'custom', ('effect', 'light', 'wave'), False)
def sun_crescent():
    h = 0.6                     # half the height (1.2 m)
    d_out, d_in = 0.62, 0.26    # sagittas: the outer edge bulges 0.62 m, the inner 0.26 m (0.36 m full at the middle)
    r_out = (h * h + d_out * d_out) / (2 * d_out)
    r_in = (h * h + d_in * d_in) / (2 * d_in)
    nu, nv = 121, 7
    t = np.linspace(0.0, 1.0, nu)
    y = -h * np.cos(np.pi * t)
    # both edges are circles through the tips (0, -h) and (0, +h), bulging toward +x (the way it travels)
    x_out = np.sqrt(np.maximum(r_out ** 2 - y ** 2, 0.0)) - (r_out - d_out)
    x_in = np.sqrt(np.maximum(r_in ** 2 - y ** 2, 0.0)) - (r_in - d_in)
    x_c = 0.5 * (d_out + d_in)
    out = np.stack([x_out - x_c, y], -1)
    inn = np.stack([x_in - x_c, y], -1)
    width = x_out - x_in
    thick = 0.14 * width
    s = np.linspace(0.0, 1.0, nv)
    bow = 0.05 * np.sin(np.pi * t)[:, None] - 0.02 * s[None, :]
    P, v = lens_sheet(out, inn, thick, bow, nu, nv, power=0.7)
    soup = closed(S.grid(P, t, v, wrap_v=True, smooth=55.0))
    images = [('pk_fx_sun_crescent_light', 'image/png', png_bytes(glow_wave()))]
    mats = {'emit_wave': glow('#ffb84a', 4.0, tex=0)}
    extra = {'uv': 'u from the lower tip (0) to the upper tip (1); v from the leading (outer, +x) edge (0) to the '
                   'trailing edge (1), on both faces'}
    notes = ('her sun-crescent wave (REWORK §5.1): a full crescent of light %.2f m tall, %.2f m across at its middle, '
             'its convex edge toward +x (the way it travels at 16 m/s), sharp tips at x %.2f; a lens up to %.0f cm '
             'thick, bowed 5 cm toward the camera. Origin: the middle of its width at mid-height. emit_wave: a white-hot '
             'leading rim, a warm body that glows all through and dims toward the trailing edge and the tips, streaks '
             'along it; sun gold, 4 nits as authored.' % (2 * h, d_out - d_in, -x_c, 100 * float(thick.max())))
    return dict(slots=[(soup, 'emit_wave')], mats=mats, images=images, extra=extra, notes=notes)


RING_GAPS = ((0.07, 0.030), (0.19, 0.022), (0.40, 0.034), (0.57, 0.026), (0.92, 0.030))   # (u centre, width) of
# the breaks round the shock ring (u from behind); none near u 0.25 or 0.75, the ring's -x and +x sides, which are the
# keeper's two waves along the floor seen from the side


@recipe('pk_fx_shock_ring', 'combatfx', 'fx', 'ground', ('effect', 'light', 'shock'), False)
def shock_ring():
    r_out, width, crest_h = 1.0, 0.12, 0.06
    ns = 7
    s = np.linspace(0.0, 1.0, ns)            # across: 0 at the inner (trailing) edge .. 1 at the outer (leading) edge
    sp = 0.80
    prof = np.where(s <= sp, np.sin(0.5 * np.pi * np.clip(s / sp, 0, 1)) ** 1.4,
                    np.clip(np.cos(0.5 * np.pi * np.clip((s - sp) / (1 - sp), 0, 1)), 0, 1) ** 0.7)
    prof[0] = prof[-1] = 0.0
    strength = ring_strength()
    gaps = sorted(RING_GAPS)
    arcs = []
    for k in range(len(gaps)):
        u0 = gaps[k][0] + gaps[k][1] / 2
        u1 = gaps[(k + 1) % len(gaps)][0] - gaps[(k + 1) % len(gaps)][1] / 2
        if u1 <= u0:
            u1 += 1.0
        arcs.append((u0, u1))
    soups = []
    for k, (u0, u1) in enumerate(arcs):
        nt = max(24, int(round((u1 - u0) * 260)))
        t = np.linspace(0.0, 1.0, nt)
        uu = u0 + (u1 - u0) * t
        taper = np.sin(np.pi * t) ** 0.35
        w = width * taper * tongues(t * (u1 - u0) * 30.0, 1.0, 3101 + k, depth=0.22, tip=0.5)
        lift = np.interp(uu % 1.0, (np.arange(len(strength)) + 0.5) / len(strength), strength, period=1.0)
        ang = np.radians(-180.0 + 360.0 * uu)
        rr = r_out - w[:, None] * (1.0 - s[None, :])
        yy = crest_h * prof[None, :] * taper[:, None] * lift[:, None]
        P = np.stack([rr * np.sin(ang)[:, None], yy, rr * np.cos(ang)[:, None]], -1)
        P0 = P.copy()
        P0[..., 1] = 0.0
        vv = 1.0 - s                          # v 0 at the outer edge .. 1 at the inner
        top = S.grid(P[:, ::-1], uu, vv[::-1], smooth=50.0)
        bot = S.grid(P0[:, ::-1], uu, vv[::-1], smooth=10.0, flip=True)
        soups.append(closed(S.join([top, bot])))
    soup = S.join(soups)
    images = [('pk_fx_shock_ring_light', 'image/png', png_bytes(glow_ring()))]
    mats = {'emit_ring': glow('#ffc477', 5.0, tex=0)}
    extra = {'uv': 'u round the ring (0 .. 1 from behind, the seam at the back; an arc that crosses it runs past 1); v '
                   'from the outer (leading) edge (0) to the inner, flame-tongued edge (1)',
             'grow': 'scale x and z to spread it along the floor (radius 1 m as authored); scale y to raise the wave '
                     '(x 11.7 for the keeper\'s 0.7 m shock)',
             'breaks': [[_rs(c - w_ / 2), _rs(c + w_ / 2)] for c, w_ in gaps]}
    notes = ('a shock wave\'s ring of light lying on the floor: outer radius %.2f m, %.2f m wide, broken into %d arcs '
             '(their ends sharp; no break at its +x and -x sides, which are the keeper\'s two waves along the floor seen '
             'from the side); a clean leading edge with a crest %.0f cm high (its height wandering round the ring with '
             'its light), the inner edge breaking into low tongues trailing toward the centre; origin at its centre on '
             'the floor. emit_ring: a white-hot line along the crest, a body that glows all through, dimmer toward the '
             'tongues, fine radial striations; warm gold, 5 nits as authored (the lamp\'s ring of light, a parry\'s '
             'ring, the keeper\'s shock: the shell tints it).' % (r_out, width, len(arcs), 100 * crest_h))
    return dict(slots=[(soup, 'emit_ring')], mats=mats, images=images, extra=extra, notes=notes)


def _rs(v):
    return round(float(v) % 1.0, 4)


@recipe('pk_fx_ember', 'combatfx', 'fx', 'custom', ('effect', 'light', 'projectile', 'ember'), False)
def ember():
    rng = np.random.default_rng(1203)
    # an irregular coal: a lump cut flat on a few sides (a broken piece of char), lumpy between the cuts
    cuts = rng.normal(size=(7, 3))
    cuts /= np.linalg.norm(cuts, axis=1, keepdims=True)
    cut_at = rng.uniform(0.80, 0.92, len(cuts))
    bumps = rng.normal(size=(11, 3))
    bumps /= np.linalg.norm(bumps, axis=1, keepdims=True)
    amp = rng.uniform(0.4, 1.0, len(bumps))

    def lump(d):
        f = np.zeros(len(d))
        for k in range(len(bumps)):
            f += amp[k] * np.exp(-7.0 * (1.0 - d @ bumps[k]))
        r = 0.90 + 0.12 * f / 2.0
        for k in range(len(cuts)):             # no point stands farther along a cut's normal than the cut
            along = d @ cuts[k]
            r = np.minimum(r, np.where(along > 1e-6, cut_at[k] / np.maximum(along, 1e-6), np.inf))
        return r
    R = 0.045
    # the crust: plates of char round thirty-four seeds, each domed a little; along every border between two plates
    # the crust sinks below the glowing core, so the light shows in a web of cracks with smooth edges
    seeds = rng.normal(size=(34, 3))
    seeds /= np.linalg.norm(seeds, axis=1, keepdims=True)

    def crust(d):
        dots = d @ seeds.T
        top = np.sort(dots, axis=1)
        b = top[:, -1] - top[:, -2]                  # 0 on a border between two plates
        return 1.0 - 0.20 * np.exp(-(b / 0.040) ** 2) + 0.03 * smoothstep(0.05, 0.35, b)
    shell = S.sphere(R, rows=40, cols=76, smooth=40.0, displace=lambda d: lump(d) * crust(d))
    coal = shell.scaled((1.30, 0.92, 1.05))
    core = S.sphere(R * 0.92, rows=20, cols=36, smooth=80.0, displace=lump).scaled((1.30, 0.92, 1.05))
    mats = {'opaque_coal': lit('#231f1d', 0.0, 0.95), 'emit_ember': glow('#ff7426', 6.0)}
    notes = ('the moth\'s ember (REWORK §5.6): a small broken coal %.0f cm long, cut flat on a few sides, its crust '
             'of char sunk along the borders of thirty-four domed plates below a glowing core, so its light shows '
             'in a web of cracks; origin at its middle. opaque_coal: lit char; emit_ember: the core, deep '
             'orange, 6 nits as authored. The shell adds its glow quad (light) round it.' % (100 * R * 2 * 1.30))
    return dict(slots=[(coal, 'opaque_coal'), (core, 'emit_ember')], mats=mats, images=[], notes=notes)


@recipe('pk_fx_smoke_orb', 'combatfx', 'fx', 'custom', ('effect', 'smoke', 'projectile', 'orb'), False)
def smoke_orb():
    R = 0.25
    bands, twist, gap = 5, 1.7, math.radians(14.0)
    hw = (2 * math.pi / bands - gap) / 2
    t0 = 0.16
    nth, ncr = 36, 8
    th = np.linspace(t0, math.pi - t0, nth)
    sc = np.linspace(0.0, 1.0, ncr)
    rng = np.random.default_rng(5203)

    def at(theta, phi, r):
        return np.stack([r * np.sin(theta) * np.sin(phi), -r * np.cos(theta), r * np.sin(theta) * np.cos(phi)], -1)
    smoke = []
    for k in range(bands):
        TH = th[:, None]
        # each band wanders in width along its length (the slits between them open and close) and billows: its
        # outside swells in uneven lumps across and along it; its inside is flat
        widen = 0.78 + 0.34 * stretch(noise1(nth, 3, 5300 + k, 2))[:, None]
        drift = 0.10 * (noise1(nth, 2, 5310 + k, 2) - 0.5)[:, None]
        phc = 2 * math.pi * k / bands + twist * (th - math.pi / 2)
        PH = phc[:, None] + drift + np.minimum(hw * widen, 0.98 * math.pi / bands) * (2 * sc[None, :] - 1)
        # billows: a few swellings of different sizes along the band, rounded across it
        nb = 7
        cen = rng.uniform(t0, math.pi - t0, nb)
        wid = rng.uniform(0.14, 0.32, nb)
        hgt = rng.uniform(0.45, 1.0, nb)
        bump = (hgt[None, :] * np.exp(-((th[:, None] - cen[None, :]) / wid[None, :]) ** 2)).max(1)
        bump = (0.20 + 0.80 * bump)[:, None]
        across = np.sin(np.pi * sc[None, :]) ** 0.6 * (0.85 + 0.15 * np.sin(2 * np.pi * 1.5 * sc[None, :] +
                                                                              rng.uniform(0, 6.28)))
        r_out = R * (0.86 + 0.18 * bump * across)
        r_in = np.full_like(r_out, 0.80 * R)
        outer = at(TH, PH, r_out)
        inner = at(TH, PH, r_in)[:, ::-1]
        loop = np.concatenate([outer, inner], 1)
        v = np.concatenate([0.5 * sc, 0.5 + 0.5 * sc, [1.0]])
        band = S.grid(loop, np.linspace(0.0, 1.0, nth), v, wrap_v=True, smooth=80.0)
        # the outside must look outward
        c = band.tris.mean(1)
        n = np.cross(band.tris[:, 1] - band.tris[:, 0], band.tris[:, 2] - band.tris[:, 0])
        far = np.linalg.norm(c, axis=1) > 0.9 * R
        if (np.einsum('ij,ij->i', n[far], c[far]) < 0).mean() > 0.5:
            band = band.flipped()
        smoke.append(band)
    # the poles: two small caps where the bands gather
    for top in (False, True):
        tt = np.linspace(0.0, t0 + 0.03, 4) if not top else np.linspace(math.pi - t0 - 0.03, math.pi, 4)
        ph = 2 * np.pi * np.arange(24) / 24
        TT, PP = np.meshgrid(tt, ph)
        for r, outward in ((0.97 * R, True), (0.80 * R, False)):
            cap = S.grid(at(TT, PP, r), np.linspace(0, 1, 25), np.linspace(0, 1, 4), wrap_u=True, smooth=60.0)
            c = cap.tris.mean(1)
            n = np.cross(cap.tris[:, 1] - cap.tris[:, 0], cap.tris[:, 2] - cap.tris[:, 0])
            ok = np.einsum('ij,ij->i', n, c)
            good = ok[np.abs(ok) > 1e-12]
            if ((good > 0).mean() > 0.5) != outward:
                cap = cap.flipped()
            smoke.append(cap)
    smoke = S.join(smoke)
    core = S.sphere(0.15, rows=12, cols=20, smooth=80.0,
                    displace=lambda q: 1.0 + 0.08 * np.sin(5 * q[:, 0] + 1.0) * np.sin(4 * q[:, 1] - 0.5))
    images = [('pk_fx_smoke_orb_smoke', 'image/jpeg', jpg_bytes(paint_smoke(), 256))]
    mats = {'opaque_smoke': lit('#ffffff', 0.0, 1.0, tex=0), 'emit_core': glow('#ff6a20', 2.0)}
    notes = ('the keeper\'s shadow orb (REWORK §5.7 move 4): a %.2f m ball of turned smoke, five billowing bands twisted '
             'round it like a rope (a wall about 5 cm thick, gathered at two small caps), their widths wandering so the '
             'slits between them open and close on a dim lit core %.2f m across; origin at its middle; it spins about y '
             'in flight. opaque_smoke: lit charcoal smoke, soft paler billows painted over it; emit_core: a dull '
             'ember, 2 nits as authored (smoke of a put-out lamp with its last coal).' % (2 * R, 0.30))
    return dict(slots=[(smoke, 'opaque_smoke'), (core, 'emit_core')], mats=mats, images=images, notes=notes)


# -- combatfx: solid things -----------------------------------------------------------------------------------------

@recipe('pk_fx_dust_puff', 'combatfx', 'kit', 'ground', ('effect', 'dust'), False)
def dust_puff():
    """Dust kicked along the ground: a low bank of soft lumps spreading both ways along x (seen from the side camera),
    fullest and highest in the middle, smaller and lower toward its ends where it thins into wisps."""
    rng = np.random.default_rng(907)
    blobs = []
    for k in range(26):
        t = -1.0 + 2.0 * k / 25 + rng.uniform(-0.03, 0.03)          # -1 .. 1 along the bank
        w = 1.0 - abs(t) ** 1.4                                      # fullness: 1 in the middle, 0 at the ends
        r = 0.026 + 0.080 * w * rng.uniform(0.75, 1.25)
        x = 0.38 * t
        y = 0.55 * r + 0.03 * w + rng.uniform(0.0, 0.015)
        z = rng.uniform(-0.09, 0.09) * (0.35 + 0.65 * w)
        blobs.append(((x, y, z), r, (1.25, 0.85, 1.1)))
    for k in range(9):                                              # billows rolling up over the middle
        t = rng.uniform(-0.45, 0.45)
        w = 1.0 - abs(t) ** 1.4
        blobs.append(((0.38 * t, 0.09 + 0.06 * w * rng.uniform(0.6, 1.0), rng.uniform(-0.05, 0.05)),
                      0.030 + 0.034 * w * rng.uniform(0.7, 1.2), (1.2, 0.9, 1.1)))
    for k in range(7):                                              # grit thrown out at the ends, off the floor
        side = 1.0 if k % 2 else -1.0
        blobs.append(((side * rng.uniform(0.36, 0.47), rng.uniform(0.015, 0.07), rng.uniform(-0.08, 0.08)),
                      rng.uniform(0.007, 0.014), (1.2, 0.9, 1.0)))
    parts = []
    for c, r, sq in blobs:
        ph = rng.uniform(0, 2 * np.pi, 6)

        def disp(d, ph=ph):
            # a lumpy, cauliflowered surface: two scales of bumps, no smooth ball left
            a = np.sin(5 * d[:, 0] + ph[0]) * np.sin(5 * d[:, 1] + ph[1]) * np.sin(5 * d[:, 2] + ph[2])
            b = np.sin(11 * d[:, 0] + ph[3]) * np.sin(11 * d[:, 1] + ph[4]) * np.sin(11 * d[:, 2] + ph[5])
            return 1.0 + 0.11 * a + 0.04 * b
        parts.append(S.sphere(r, rows=9, cols=14, smooth=180.0, displace=disp).scaled(sq).moved(c))
    soup = S.join(parts)
    t = soup.tris.copy()
    t[..., 1] = np.maximum(t[..., 1], 0.0)            # on the floor: the lumps' bottoms flattened
    soup = Soup(t, soup.uvs, np.full(len(t), 180.0))
    mats = {'opaque_dust': lit('#958b7e', 0.0, 1.0)}
    lo, hi = soup.bounds()
    notes = ('dust kicked along the ground (take-off, landing, a slam, a beetle\'s hop): a low bank of %d '
             'soft, uneven billows spreading both ways along x, %.2f m long, %.2f m high in its middle, thinning to small low '
             'lumps at its ends, grit thrown out beyond them; flat underneath; origin on the floor at its middle. '
             'opaque_dust: lit, a dusty grey-brown; the shell scales it outward and sinks it as it fades.'
             % (len(blobs), float(hi[0] - lo[0]), float(hi[1])))
    return dict(slots=[(soup, 'opaque_dust')], mats=mats, images=[], notes=notes)


@recipe('pk_fx_feather', 'combatfx', 'kit', 'custom', ('projectile', 'feather', 'standin'), True)
def feather():
    L = 0.45
    nu = 181
    x = np.linspace(-L / 2, L / 2, nu)
    t = (x + L / 2) / L
    rng = np.random.default_rng(4501)
    bend_y = 0.018 * np.sin(np.pi * t)
    bend_z = -0.014 * (2 * t - 1) ** 2

    def width(side):
        base = np.where(t < 0.12, 0.0, np.sin(np.pi * np.clip((t - 0.12) / 0.88, 0, 1) ** 0.8) ** 0.7)
        w = (0.034 if side > 0 else 0.052) * base
        # ragged: narrow splits between barbs, running in along the barbs toward the shaft (a feather that has been
        # through smoke and wind), and a fringe of uneven barb tips
        notch = np.zeros(nu)
        for _ in range(7 if side > 0 else 9):
            c = rng.uniform(0.22, 0.94)
            depth = rng.uniform(0.45, 0.92)
            wid = rng.uniform(0.006, 0.013)
            notch = np.maximum(notch, depth * np.clip(1.0 - np.abs(t - c) / wid, 0, 1) ** 0.5)
        fringe = 1.0 - 0.07 * stretch(noise1(nu, 40, 4502 + side, 2))
        return w * (1.0 - notch) * fringe
    slant = math.tan(math.radians(32))
    nv = 7
    sv = np.linspace(0.0, 1.0, nv)
    vanes = []
    for side in (1, -1):
        w = width(side)
        X = x[:, None] + slant * w[:, None] * sv[None, :]
        Y = bend_y[:, None] + side * w[:, None] * sv[None, :]
        Z = bend_z[:, None] + 0.010 * (sv[None, :] ** 2)
        P = np.stack([X, Y, Z], -1)
        vv = 0.5 - 0.5 * side * sv
        front = S.grid(P + np.array([0, 0, 0.0012]), t, vv, smooth=60.0, flip=(side < 0))
        back = S.grid(P - np.array([0, 0, 0.0012]), t, vv, smooth=60.0, flip=(side > 0))
        vanes += [front, back]
    vane = S.join(vanes)
    path = np.stack([x, bend_y, bend_z + 0.0005], -1)
    shaft = S.tube(path, np.linspace(0.0055, 0.0012, nu), segs=6, smooth=70.0)
    images = [('pk_fx_feather_vane', 'image/jpeg', jpg_bytes(paint_soot(), 256))]
    mats = {'opaque_soot': lit('#ffffff', 0.0, 0.92, tex=0), 'opaque_quill': lit('#3e3a3a', 0.0, 0.6)}
    notes = ('STAND-IN (code-built until a generated piece replaces it). The smoke crow\'s feather (REWORK §5.6): %.2f m '
             'from quill (-x) to tip (+x), a ragged soot vane (wider behind, torn back to the shaft in places, barbs '
             'slanting toward the tip), the shaft tapering; a thin two-faced sheet curled 1 cm toward the camera, bowed '
             '2 cm; origin at its middle; it flies tip first.' % L)
    return dict(slots=[(vane, 'opaque_soot'), (shaft, 'opaque_quill')], mats=mats, images=images, notes=notes)


@recipe('pk_fx_spanner', 'combatfx', 'kit', 'custom', ('projectile', 'spanner', 'standin'), True)
def spanner():
    parts = []
    T = 0.016

    def head(cx, r, jaw, ang_deg, mirror):
        # an open-ended jaw: a disc of radius r with a slot `jaw` wide cut from its +x side, its bottom round
        oh = math.asin(min(0.95, (jaw / 2) / r))
        n = 40
        ring = [(r * math.cos(oh + (2 * math.pi - 2 * oh) * k / n), r * math.sin(oh + (2 * math.pi - 2 * oh) * k / n))
                for k in range(n + 1)]
        cxs = -0.55 * r + jaw / 2
        slot = [(cxs, -jaw / 2)]
        for k in range(1, 8):
            a = -math.pi / 2 - math.pi * k / 8
            slot.append((cxs + (jaw / 2) * math.cos(a), (jaw / 2) * math.sin(a)))
        slot.append((cxs, jaw / 2))
        outline = np.array(ring + slot)
        c, s_ = math.cos(math.radians(ang_deg)), math.sin(math.radians(ang_deg))
        outline = outline @ np.array([[c, -s_], [s_, c]]).T
        if mirror:
            outline[:, 0] *= -1
        outline += np.array([cx, 0.0])
        return S.prism(outline, -T / 2, T / 2, smooth=35.0)
    parts.append(head(0.19, 0.052, 0.042, 12.0, False))
    parts.append(head(-0.195, 0.044, 0.034, -12.0, True))
    # the handle: one flat bar, slimmest at its middle, flaring into each jaw (a little thinner than the jaws)
    xs = np.linspace(-0.175, 0.17, 29)
    w = 0.0145 + 0.0085 * (np.abs(xs) / 0.175) ** 2.2
    outline = np.concatenate([np.stack([xs, -w], -1), np.stack([xs[::-1], w[::-1]], -1)])
    parts.append(S.prism(outline, -0.0062, 0.0062, smooth=35.0))
    # a shallow ridge down the middle of each face
    for zf in (0.0062, -0.0062):
        rid = np.concatenate([np.stack([xs[3:-3], -0.004 + 0 * xs[3:-3]], -1), np.stack([xs[3:-3][::-1], 0.004 + 0 * xs[3:-3]], -1)])
        parts.append(S.prism(rid, zf - 0.0015, zf + 0.0015, smooth=35.0))
    soup = S.boxmap(S.join(parts), 3.0)
    images = [('pk_fx_spanner_iron', 'image/jpeg', jpg_bytes(paint_iron(256, 52, base='#5a5753', light=1.1), 256))]
    mats = {'opaque_steel': lit('#ffffff', 0.8, 0.38, tex=0)}
    notes = ('STAND-IN (code-built until a generated piece replaces it). The gear master\'s spanner (REWORK §5.7, IV): '
             'a double open-ended spanner 0.5 m long lying in the x-y plane (it faces the camera), its jaws turned '
             '12 degrees, a handle flaring into them with a ridge down each face, worn steel; origin at its middle (it spins about z in flight).')
    return dict(slots=[(soup, 'opaque_steel')], mats=mats, images=images, notes=notes)


@recipe('pk_fx_saw_wheel', 'combatfx', 'kit', 'custom', ('projectile', 'saw', 'brass', 'standin'), True)
def saw_wheel():
    R_tip, R_gul, R_rim_in = 0.70, 0.635, 0.52
    teeth = 36
    per = 8
    n = teeth * per
    ph = 2 * np.pi * np.arange(n) / n
    k = np.arange(n) % per
    f = k / per
    # a hooked tooth: the back rises slowly from the gullet to the tip, the face drops steeply (it rolls toward -phi)
    rr = np.where(f < 0.78, R_gul + (R_tip - R_gul) * np.clip(f / 0.78, 0, 1) ** 1.35,
                  R_tip - (R_tip - R_gul) * np.clip((f - 0.78) / 0.22, 0, 1) ** 0.7)
    outer = polar(rr, ph)
    inner = polar(np.full(n, R_rim_in), ph)
    tb = 0.014
    front = S.strip(outer, inner, tb)
    back = S.strip(outer, inner, -tb, flip=True)
    side_o = S.grid(np.stack([np.c_[outer, np.full(n, tb)], np.c_[outer, np.full(n, -tb)]], 1),
                    np.linspace(0, 1, n + 1), [0.0, 1.0], wrap_u=True, smooth=30.0, flip=True)
    side_i = S.grid(np.stack([np.c_[inner, np.full(n, tb)], np.c_[inner, np.full(n, -tb)]], 1),
                    np.linspace(0, 1, n + 1), [0.0, 1.0], wrap_u=True, smooth=30.0)
    blade = S.join([front, back, side_o, side_i])
    # brass picture by polar mapping: u round, v from the tooth tips (0) inward
    def polar_uv(s):
        c = s.tris
        r = np.hypot(c[..., 0], c[..., 1])
        a = (np.arctan2(c[..., 1], c[..., 0]) / (2 * np.pi)) % 1.0
        uv = np.stack([a * 3.0, np.clip((R_tip - r) / (R_tip - 0.10), 0, 1)], -1)
        # a triangle that straddles the seam takes the near side
        span = uv[..., 0].max(1) - uv[..., 0].min(1)
        fix = span > 1.5
        uv[fix, :, 0] = np.where(uv[fix, :, 0] < 1.5, uv[fix, :, 0] + 3.0, uv[fix, :, 0])
        return Soup(s.tris.copy(), uv, s.smooth.copy())
    blade = polar_uv(blade)
    spokes = []
    for j in range(6):
        a = 360.0 * j / 6 + 15.0
        sp = S.box((0.42, 0.075, 0.032), centre=(0.33, 0.0, 0.0), bevel=0.008)
        spokes.append(sp.rotated('z', a))
    spokes = polar_uv(S.join(spokes))
    hub = S.lathe([(0.0, -0.045), (0.13, -0.045), (0.14, -0.035), (0.14, 0.035), (0.13, 0.045), (0.075, 0.045),
                   (0.07, 0.03), (0.03, 0.03), (0.0, 0.03)], 32, smooth=40.0).rotated('x', 90)
    hub = closed(hub)
    bolts = [rivet((0.10 * math.cos(2 * math.pi * j / 6 + 0.26), 0.10 * math.sin(2 * math.pi * j / 6 + 0.26), 0.045),
                   (0, 0, 1), r=0.014, h=0.012, segs=6) for j in range(6)]
    iron = S.boxmap(S.join([hub] + bolts), 4.0)
    images = [('pk_fx_saw_wheel_brass', 'image/jpeg', jpg_bytes(paint_brass(512, 62), 512)),
              ('pk_fx_saw_wheel_iron', 'image/jpeg', jpg_bytes(paint_iron(128, 53), 128))]
    mats = {'opaque_brass': lit('#ffffff', 0.85, 0.38, tex=0), 'opaque_iron': lit('#ffffff', 0.6, 0.55, tex=1)}
    extra = {'axle': {'pos': [0, 0, 0], 'axis': [0, 0, 1]}, 'roll_radius': R_tip}
    notes = ('STAND-IN (code-built until a generated piece replaces it). The gear master\'s saw wheel (REWORK §5.7, '
             'IV): brass, %.1f m across the tooth tips (%d hooked teeth), a blade 2.8 cm thick on six spokes, an iron '
             'hub with six bolts; it stands in the x-y plane facing the camera; origin at the axle (z): the shell sets '
             'it at y %.2f on the floor and turns it by distance / %.2f.' % (2 * R_tip, teeth, R_tip, R_tip))
    return dict(slots=[(S.join([blade, spokes]), 'opaque_brass'), (iron, 'opaque_iron')], mats=mats,
                images=images, extra=extra, notes=notes)


# -- props ----------------------------------------------------------------------------------------------------------

@recipe('pk_prop_arena_gate', 'props', 'kit', 'ground', ('gate', 'iron', 'arena', 'standin'), True)
def arena_gate():
    W, H, D = 1.2, 4.5, 0.25
    parts = []
    xs = [-0.48, -0.24, 0.0, 0.24, 0.48]
    r = 0.034
    top_y = 4.08
    for x in xs:
        bar = S.lathe([(0.0, 0.0), (0.010, 0.01), (r, 0.20), (r, top_y), (0.0, top_y)], 12, smooth=50.0)
        tip = S.lathe([(0.0, top_y - 0.03), (0.050, top_y - 0.02), (0.054, top_y + 0.02), (0.036, top_y + 0.05),
                       (0.048, top_y + 0.10), (0.024, top_y + 0.27), (0.0, H)], 12, smooth=40.0)
        parts += [bar.moved((x, 0, 0)), tip.moved((x, 0, 0))]
    for y in (0.62, 2.25, 3.80):
        for z in (0.0545, -0.0545):
            parts.append(S.box((W, 0.12, 0.04), centre=(0.0, y, z), bevel=0.009))
        for x in xs:
            for z in (0.0745, -0.0745):
                parts.append(rivet((x, y, z), (0, 0, 1 if z > 0 else -1), r=0.020, h=0.012, segs=8))
    # a sill bar at the foot, deeper than the rest: what rises first out of the floor slot
    parts.append(S.box((W, 0.09, D), centre=(0.0, 0.185, 0.0), bevel=0.012))
    soup = S.boxmap(S.join(parts), 1.6)
    images = [('pk_prop_arena_gate_iron', 'image/jpeg', jpg_bytes(paint_iron(512, 54), 512))]
    mats = {'opaque_iron': lit('#ffffff', 0.55, 0.62, tex=0)}
    notes = ('STAND-IN (code-built until the generated arena gates replace it, REWORK §13). One module of the keeper\'s '
             'arena gate: five round iron bars (7 cm) %.1f m tall with spear points (collars below them), pointed feet, three '
             'cross straps clamping them front and back, bolted at every crossing, and a sill %.2f m deep at the foot; %.1f m wide (modules repeat at 1.2 m), '
             '%.2f m deep; origin on the floor at its middle: it rises out of the floor (the shell moves it up %.1f m) '
             'and sinks when the fight ends.' % (H, D, W, D, H))
    return dict(slots=[(soup, 'opaque_iron')], mats=mats, images=images, notes=notes)


@recipe('pk_prop_pogo_bulb', 'props', 'fx', 'custom', ('lamp', 'pogo', 'brass', 'standin'), True)
def pogo_bulb():
    parts = []
    # the hang ring (its top inner edge at the origin: where it hangs on a hook), then sixteen links, every other one
    # turned 90 degrees, each overlapping the next by 1.5 cm, down to the eye on the cap
    parts.append(ring_link(0.06, 0.05, 0.007, 8, 18).rotated('y', 90).moved((0, -0.023, 0)))
    n_links = 16
    y_first, y_last = -0.073, -0.953
    pitch = (y_first - y_last) / (n_links - 1)
    for k in range(n_links):
        link = ring_link(0.074, 0.040, 0.0055, 6, 14)
        if k % 2 == 0:
            link = link.rotated('y', 90)
        parts.append(link.moved((0, y_first - k * pitch, 0)))
    cap_y = -1.0
    parts.append(ring_link(0.034, 0.030, 0.0055, 6, 14).moved((0, cap_y + 0.006, 0)))
    cap = S.lathe([(0.0, cap_y + 0.004), (0.012, cap_y + 0.004), (0.02, cap_y), (0.05, cap_y - 0.02),
                   (0.075, cap_y - 0.05), (0.085, cap_y - 0.065), (0.07, cap_y - 0.07), (0.0, cap_y - 0.07)][::-1],
                  24, smooth=45.0)
    parts.append(cap)
    # the cage: six ribs from the cap's rim, bowing round the bulb, to a ring at the foot and a finial
    bulb_c = cap_y - 0.20
    for j in range(6):
        a = 2 * math.pi * j / 6 + math.pi / 6
        pts = []
        for i in range(13):
            tt = i / 12
            yy = cap_y - 0.068 - 0.27 * tt
            rr = 0.075 + 0.045 * math.sin(math.pi * tt) - 0.035 * tt
            pts.append((rr * math.sin(a), yy, rr * math.cos(a)))
        parts.append(S.tube(pts, 0.0065, 6, smooth=70.0))
    foot_y = cap_y - 0.338
    parts.append(S.lathe([(0.0, foot_y - 0.012), (0.046, foot_y - 0.012), (0.05, foot_y), (0.046, foot_y + 0.012),
                          (0.0, foot_y + 0.012)], 24, smooth=45.0))
    parts.append(S.lathe([(0.0, foot_y - 0.075), (0.008, foot_y - 0.06), (0.016, foot_y - 0.035), (0.010, foot_y - 0.012),
                          (0.0, foot_y - 0.012)], 12, smooth=45.0))
    brass = S.boxmap(S.join(parts), 4.0)
    # the bulb: a pear of glass inside the cage (its own light)
    prof = [(0.0, bulb_c - 0.11), (0.03, bulb_c - 0.10), (0.06, bulb_c - 0.07), (0.078, bulb_c - 0.02),
            (0.074, bulb_c + 0.04), (0.052, bulb_c + 0.085), (0.030, bulb_c + 0.11), (0.022, bulb_c + 0.135),
            (0.0, bulb_c + 0.135)]
    bulb = closed(S.lathe(prof, 28, a0=-180.0, a1=180.0, smooth=60.0))
    images = [('pk_prop_pogo_bulb_brass', 'image/jpeg', jpg_bytes(paint_brass(256, 63), 256)),
              ('pk_prop_pogo_bulb_light', 'image/png', png_bytes(glow_bulb()))]
    mats = {'opaque_brass': lit('#ffffff', 0.85, 0.4, tex=0), 'emit_bulb': glow('#ffa840', 4.0, tex=1)}
    sockets = {'hang': {'pos': [0, 0, 0]},
               'light_bulb': {'pos': [0, round(bulb_c, 4), 0], 'color': '#ffb060', 'cd': 12, 'radius': 5}}
    extra = {'pivot': {'pos': [0, 0, 0], 'note': 'the hang point: it swings about it'}}
    notes = ('STAND-IN (code-built until a generated piece replaces it). A hanging lamp bulb to pogo on (REWORK §5.3, '
             '§10): a pear of glowing glass in a six-ribbed brass cage under a cap and over a finial, on a 1 m brass '
             'chain of %d links from a hang ring; origin at the hang point (y 0, the chain hangs down; the bulb\'s '
             'middle at y %.2f). opaque_brass: lit; emit_bulb: warm amber, 4 nits as authored (its glass brightest '
             'across the middle); light socket at the bulb.' % (n_links, bulb_c))
    return dict(slots=[(brass, 'opaque_brass'), (bulb, 'emit_bulb')], mats=mats, images=images, sockets=sockets,
                extra=extra, notes=notes)


@recipe('pk_prop_weight_plate', 'props', 'kit', 'ground', ('plate', 'brass', 'lokum', 'standin'), True)
def weight_plate():
    parts_b = []
    # the brass plate, recessed 1.5 cm in its iron frame, engraved with rings like a dial
    prof = [(0.0, 0.0), (0.515, 0.0), (0.515, 0.050), (0.505, 0.055), (0.45, 0.055), (0.445, 0.051), (0.435, 0.051),
            (0.43, 0.055), (0.30, 0.055), (0.295, 0.051), (0.285, 0.051), (0.28, 0.055), (0.10, 0.055),
            (0.095, 0.060), (0.075, 0.066), (0.0, 0.066)]
    plate = closed(S.lathe(prof, 64, a0=-180, a1=180, smooth=30.0))
    parts_b.append(plate)
    # twelve hour ticks between the rings, raised 4 mm
    for j in range(12):
        a = 360.0 * j / 12
        long_ = 0.10 if j % 3 == 0 else 0.065
        tick = S.box((0.022, 0.008, long_), centre=(0.0, 0.058, -(0.30 + 0.43) / 2 + (0.10 - long_) / 2 * 0), bevel=0.002)
        parts_b.append(tick.rotated('y', a))
    brass = S.boxmap(S.join(parts_b), 1.2)
    frame = S.lathe([(0.515, 0.0), (0.60, 0.0), (0.60, 0.058), (0.59, 0.07), (0.53, 0.07), (0.515, 0.066)],
                    64, a0=-180, a1=180, smooth=30.0)
    bolts = []
    for j in range(8):
        a = 2 * math.pi * (j + 0.5) / 8
        bolts.append(rivet((0.558 * math.sin(a), 0.07, 0.558 * math.cos(a)), (0, 1, 0), r=0.016, h=0.009, segs=8))
    iron = S.boxmap(S.join([frame] + bolts), 2.0)
    images = [('pk_prop_weight_plate_brass', 'image/jpeg', jpg_bytes(paint_brass(512, 64), 512)),
              ('pk_prop_weight_plate_iron', 'image/jpeg', jpg_bytes(paint_iron(256, 55), 256))]
    mats = {'opaque_brass': lit('#ffffff', 0.85, 0.42, tex=0), 'opaque_iron': lit('#ffffff', 0.55, 0.6, tex=1)}
    extra = {'press': 'the plate sinks 4 cm under Lokum (the shell moves the whole asset down)'}
    notes = ('STAND-IN (code-built until a generated piece replaces it). Lokum\'s weight plate (REWORK §9): a round '
             'brass plate 1.03 m across engraved like a dial (two rings, twelve hour ticks, a boss), recessed 1.5 cm '
             'in an iron frame 1.2 m across and 7 cm high with eight bolts; origin on the floor at its middle.')
    return dict(slots=[(brass, 'opaque_brass'), (iron, 'opaque_iron')], mats=mats, images=images, extra=extra,
                notes=notes)


@recipe('pk_prop_plate_door', 'props', 'kit', 'ground', ('door', 'bridge', 'iron', 'standin'), True)
def plate_door():
    T, L, D = 0.22, 3.0, 1.2
    leaf = S.box((T - 0.02, L - 0.02, D - 0.02), centre=(0.0, L / 2, 0.0), bevel=0.02)
    straps = []
    for y in (0.35, 1.5, 2.65):
        straps.append(S.box((T + 0.016, 0.13, D + 0.016), centre=(0.0, y, 0.0), bevel=0.01))
    # the edges toward and away from the camera carry an iron band down their length
    for z in (D / 2, -D / 2):
        straps.append(S.box((T + 0.01, L - 0.06, 0.02), centre=(0.0, L / 2, z), bevel=0.006))
    rivets = []
    for y in (0.35, 1.5, 2.65):
        for z in np.linspace(-0.5, 0.5, 6):
            for sx in (1, -1):
                rivets.append(rivet((sx * (T / 2 + 0.008), y, z), (sx, 0, 0), r=0.017, h=0.010, segs=6))
        for sz in (1, -1):
            for x in (-0.06, 0.06):
                rivets.append(rivet((x, y, sz * (D / 2 + 0.008)), (0, 0, sz), r=0.015, h=0.009, segs=6))
    for y in np.linspace(0.2, L - 0.2, 12):
        for sz in (1, -1):
            rivets.append(rivet((0.0, y, sz * (D / 2 + 0.01)), (0, 0, sz), r=0.014, h=0.008, segs=6))
    # the hinge: three knuckles on a pin along z at the foot; a ring for the chain near the top on each face
    hinge = []
    for z0, z1 in ((-0.58, -0.30), (-0.14, 0.14), (0.30, 0.58)):
        k = S.lathe([(0.0, z0), (0.065, z0), (0.07, z0 + 0.01), (0.07, z1 - 0.01), (0.065, z1), (0.0, z1)], 14,
                    smooth=40.0)
        hinge.append(closed(k).rotated('x', 90).moved((0.0, 0.07, 0.0)))
    pin = closed(S.lathe([(0.0, -0.62), (0.025, -0.62), (0.025, 0.62), (0.0, 0.62)], 10, smooth=40.0)).rotated('x', 90).moved((0, 0.07, 0))
    hinge.append(pin)
    rings = []
    for sx in (1, -1):
        rg = ring_link(0.16, 0.16, 0.014, 8, 20).rotated('x', 90).rotated('z', 90 * sx)
        rings.append(rg.moved((sx * (T / 2 + 0.03), L - 0.22, 0.0)))
    plate = S.boxmap(leaf, 0.7)
    iron = S.boxmap(S.join(straps + rivets + hinge + rings), 1.5)
    images = [('pk_prop_plate_door_plate', 'image/jpeg', jpg_bytes(paint_iron(512, 56, base='#46423e'), 512)),
              ('pk_prop_plate_door_bands', 'image/jpeg', jpg_bytes(paint_iron(256, 57, base='#34312e', light=1.0), 256))]
    mats = {'opaque_iron': lit('#ffffff', 0.5, 0.66, tex=0), 'opaque_strap': lit('#ffffff', 0.65, 0.5, tex=1)}
    extra = {'hinge': {'pos': [0, 0.07, 0], 'axis': [0, 0, 1],
                       'note': 'standing it is a door (it sinks or rises along y); turned 90 degrees about this axis it '
                               'is a bridge lying along +x or -x'}}
    notes = ('STAND-IN (code-built until a generated piece replaces it). The leaf held by Lokum\'s weight plate (REWORK '
             '§9, §10): a riveted iron leaf %.1f m long, %.2f m thick, %.1f m deep (toward and away from the camera), '
             'three straps round it, banded edges, a hinge of three knuckles on a pin along z at its foot, a chain ring '
             'near its top on each face. Standing (as authored) it is a door seen edge-on from the camera, like a '
             'side-view gate; turned about the hinge it is a bridge. Origin on the floor under the hinge.' % (L, T, D))
    return dict(slots=[(plate, 'opaque_iron'), (iron, 'opaque_strap')], mats=mats, images=images, extra=extra,
                notes=notes)


@recipe('pk_prop_gear_platform', 'props', 'kit', 'custom', ('platform', 'gear', 'brass', 'standin'), True)
def gear_platform():
    R_tip, R_root, H = 1.2, 1.04, 0.30
    teeth = 16
    per = 12
    n = teeth * per
    ph = 2 * np.pi * (np.arange(n) + 0.5) / n
    f = (np.arange(n) % per) / per
    # a trapezoid tooth with rounded shoulders
    flank = np.clip(np.minimum((f - 0.08) / 0.14, (0.70 - f) / 0.14), 0, 1)
    rr = R_root + (R_tip - R_root) * (flank * flank * (3 - 2 * flank))
    out = polar(rr, ph)
    R_in = 0.86
    inn = polar(np.full(n, R_in), ph)
    ch = 0.025
    out_top = polar(rr - ch, ph)

    def xz(o, y):
        return np.stack([o[:, 0], np.full(len(o), y), -o[:, 1]], -1)
    # top: the toothed band (chamfered edge) and the inner disc with a raised hub ring; sides; bottom
    top_band = S.grid(np.stack([xz(out_top, 0.0), xz(inn, 0.0)], 1), np.linspace(0, 1, n + 1), [0.0, 1.0],
                      wrap_u=True, smooth=10.0)
    chamfer = S.grid(np.stack([xz(out, -ch), xz(out_top, 0.0)], 1), np.linspace(0, 1, n + 1), [0.0, 1.0],
                     wrap_u=True, smooth=30.0)
    side = S.grid(np.stack([xz(out, -H), xz(out, -ch)], 1), np.linspace(0, 1, n + 1), [0.0, 1.0], wrap_u=True,
                  smooth=30.0)
    bottom = S.grid(np.stack([xz(inn, -H), xz(out, -H)], 1), np.linspace(0, 1, n + 1), [0.0, 1.0], wrap_u=True,
                    smooth=10.0)
    disc = S.lathe([(0.0, 0.0), (0.30, 0.0), (0.31, 0.012), (0.40, 0.012), (0.41, 0.0), (0.70, 0.0),
                    (0.705, -0.006), (0.72, -0.006), (0.725, 0.0), (R_in, 0.0)][::-1], n, a0=-180.0, a1=180.0,
                   smooth=30.0)
    under = S.lathe([(0.0, -H), (R_in, -H)], n, a0=-180.0, a1=180.0, smooth=10.0)
    brass_s = S.join([top_band, chamfer, side, bottom, disc, under])
    # orient: the whole is closed
    brass_s = closed(brass_s)
    brass = S.boxmap(brass_s, 0.9)
    bolts = []
    for j in range(8):
        a = 2 * math.pi * j / 8
        bolts.append(rivet((0.355 * math.sin(a), 0.012, 0.355 * math.cos(a)), (0, 1, 0), r=0.022, h=0.012, segs=8))
    ribs = []
    for j in range(8):
        ribs.append(S.box((0.05, 0.008, 0.40), centre=(0.0, 0.004, -0.63), bevel=0.003).rotated('y', 22.5 + 45.0 * j))
    iron = S.boxmap(S.join(bolts + ribs), 3.0)
    images = [('pk_prop_gear_platform_brass', 'image/jpeg', jpg_bytes(paint_brass(512, 65), 512)),
              ('pk_prop_gear_platform_iron', 'image/jpeg', jpg_bytes(paint_iron(128, 58), 128))]
    mats = {'opaque_brass': lit('#ffffff', 0.8, 0.45, tex=0), 'opaque_iron': lit('#ffffff', 0.55, 0.6, tex=1)}
    extra = {'top': 0.0, 'turn_axis': [0, 1, 0]}
    notes = ('STAND-IN (code-built until a generated piece replaces it). A turning gear platform (REWORK §10, §11): a '
             'brass gear lying flat, %.1f m across its %d teeth (root %.2f m), %.2f m thick, its top edge chamfered, a '
             'raised hub ring with eight bolts, eight iron ribs 8 mm high and an engraved ring on the walked top; origin at the middle of the TOP '
             'face (she stands at y 0); it turns about y.' % (2 * R_tip, teeth, 2 * R_root, H))
    return dict(slots=[(brass, 'opaque_brass'), (iron, 'opaque_iron')], mats=mats, images=images, extra=extra,
                notes=notes)


@recipe('pk_prop_crate', 'props', 'kit', 'ground', ('breakable', 'wood', 'crate', 'standin'), True)
def crate():
    A = 0.75
    b = 0.075
    body = S.box((A - 0.03, A - 0.03, A - 0.03), centre=(0, A / 2, 0), bevel=0.01)
    body = S.boxmap(body, 1.0 / (A - 0.03), offset=(-(A - 0.03) / 2, 0.015, -(A - 0.03) / 2))
    battens = []
    h = A / 2 - b / 2
    for ax in range(3):
        for s1 in (-1, 1):
            for s2 in (-1, 1):
                c = [0.0, 0.0, 0.0]
                size = [b, b, b]
                size[ax] = A
                o = [a for a in range(3) if a != ax]
                c[o[0]] = s1 * h
                c[o[1]] = s2 * h
                c[1] += A / 2
                g = [0.0, 0.0, 0.0]
                g[ax] = 1.0
                band = (0.03, 0.17) if (ax + s1 + s2) % 2 else (0.43, 0.57)
                battens.append(grain_uv(S.box(size, centre=c, bevel=0.012), g, band, 1.1, 0.13 * len(battens)))
    braces = []
    inner = A - 2 * b
    diag = math.hypot(inner, inner) + 0.03
    for face in range(4):
        br = grain_uv(S.box((diag, 0.07, 0.012), centre=(0.0, 0.0, 0.0), bevel=0.004), (1, 0, 0), (0.63, 0.77), 1.1,
                      0.21 * face)
        br = br.rotated('z', 45 if face % 2 else -45)
        br = br.moved((0.0, A / 2, (A - 0.03) / 2 + 0.006))
        braces.append(br.rotated('y', 90 * face))
    wood = S.join(battens + braces)
    iron_parts = []
    # iron corner brackets: folded plates over the eight corners, with a nail head on each leaf
    for sx in (-1, 1):
        for sy in (0, 1):
            for sz in (-1, 1):
                y = A if sy else 0.0
                cy = y - 0.06 if sy else y + 0.06
                iron_parts.append(S.box((0.006, 0.12, 0.12), centre=(sx * (A / 2 + 0.003), cy, sz * (A / 2 - 0.06)), bevel=0.002))
                iron_parts.append(S.box((0.12, 0.12, 0.006), centre=(sx * (A / 2 - 0.06), cy, sz * (A / 2 + 0.003)), bevel=0.002))
                iron_parts.append(S.box((0.12, 0.006, 0.12), centre=(sx * (A / 2 - 0.06), y + (0.003 if sy else -0.003),
                                                                    sz * (A / 2 - 0.06)), bevel=0.002))
                iron_parts.append(rivet((sx * (A / 2 + 0.006), cy, sz * (A / 2 - 0.05)), (sx, 0, 0), r=0.009, h=0.005, segs=6))
                iron_parts.append(rivet((sx * (A / 2 - 0.05), cy, sz * (A / 2 + 0.006)), (0, 0, sz), r=0.009, h=0.005, segs=6))
    iron = S.boxmap(S.join(iron_parts), 3.0)
    wood_img = paint_wood(512, 72, planks=5, vertical=False)
    images = [('pk_prop_crate_wood', 'image/jpeg', jpg_bytes(wood_img, 512)),
              ('pk_prop_crate_iron', 'image/jpeg', jpg_bytes(paint_iron(128, 59), 128))]
    mats = {'opaque_wood': lit('#ffffff', 0.0, 0.88, tex=0), 'opaque_iron': lit('#ffffff', 0.55, 0.6, tex=1)}
    notes = ('STAND-IN (code-built until a generated piece replaces it). A breakable crate (REWORK §8.1, §11): %.2f m, '
             'weathered silvered planks, battens on its twelve edges, a diagonal brace on each side, folded iron '
             'brackets nailed over its eight corners; origin on the floor at its middle.' % A)
    return dict(slots=[(S.join([body, wood]), 'opaque_wood'), (iron, 'opaque_iron')], mats=mats, images=images,
                notes=notes)


@recipe('pk_prop_barrel', 'props', 'kit', 'ground', ('breakable', 'wood', 'barrel', 'standin'), True)
def barrel():
    H, r_end, r_mid = 0.86, 0.235, 0.29
    staves = 20
    ys = np.linspace(0.0, H, 15)
    rr = r_end + (r_mid - r_end) * np.sin(np.pi * ys / H) ** 0.9
    prof = list(zip(rr, ys))
    side = S.lathe(prof, staves, a0=-180.0, a1=180.0, smooth=12.0, v=ys / H)
    # u round: 20 staves = 4 runs of the 5 painted planks
    side = Soup(side.tris, side.uvs * np.array([4.0, 1.0]), side.smooth)
    chime = 0.03
    rim_in = r_end - 0.022
    top = S.lathe([(r_end, H), (rim_in, H), (rim_in, H - chime)], staves, a0=-180.0, a1=180.0, smooth=12.0,
                  v=[0.0, 0.03, 0.06])
    head = S.lathe([(rim_in, H - chime), (0.0, H - chime)], staves, a0=-180.0, a1=180.0, smooth=5.0)
    head = S.boxmap(head, 1.6)
    bottom = S.lathe([(0.0, 0.0), (r_end, 0.0)], staves, a0=-180.0, a1=180.0, smooth=5.0)
    bottom = S.boxmap(bottom, 1.6)
    wood = closed(S.join([side, top, head, bottom]))
    hoops = []
    for y0 in (0.07, 0.25, H - 0.25, H - 0.07):
        hh = 0.045
        prof_h = []
        for yy in (y0 - hh / 2, y0 + hh / 2):
            prof_h.append((float(np.interp(yy, ys, rr)) + 0.007, yy))
        p = [(prof_h[0][0] - 0.009, prof_h[0][1]), prof_h[0], prof_h[1], (prof_h[1][0] - 0.009, prof_h[1][1])]
        hoops.append(S.lathe(p, 40, a0=-180.0, a1=180.0, smooth=30.0))
    iron = S.boxmap(S.join(hoops), 2.0)
    wood_img = paint_wood(512, 73, planks=5, vertical=True)
    images = [('pk_prop_barrel_wood', 'image/jpeg', jpg_bytes(wood_img, 512)),
              ('pk_prop_barrel_iron', 'image/jpeg', jpg_bytes(paint_iron(128, 60), 128))]
    mats = {'opaque_wood': lit('#ffffff', 0.0, 0.85, tex=0), 'opaque_iron': lit('#ffffff', 0.55, 0.58, tex=1)}
    notes = ('STAND-IN (code-built until a generated piece replaces it). A breakable barrel (REWORK §8.1, §11): %.2f m '
             'high, %.2f m across its belly, %d weathered staves (flat across, curved along), four iron hoops, a head '
             'sunk 3 cm inside its chime; origin on the floor at its middle.' % (H, 2 * r_mid, staves))
    return dict(slots=[(wood, 'opaque_wood'), (iron, 'opaque_iron')], mats=mats, images=images, notes=notes)


@recipe('pk_prop_ground_lamp', 'props', 'kit', 'ground', ('lamp', 'ground_lamp', 'iron', 'standin'), True)
def ground_lamp():
    port = 0.45
    parts_i = []
    base = S.lathe([(0.0, 0.0), (0.17, 0.0), (0.17, 0.025), (0.15, 0.05), (0.11, 0.07), (0.06, 0.09), (0.045, 0.12),
                    (0.04, 0.30), (0.05, 0.32), (0.05, 0.335), (0.0, 0.335)], 16, smooth=40.0)
    parts_i.append(closed(base))
    # six ribs from the cup's rim, bowing round the flame, into the cap
    for j in range(6):
        a = 2 * math.pi * j / 6
        pts = []
        for i in range(11):
            tt = i / 10
            yy = 0.385 + (0.625 - 0.385) * tt
            rr = 0.085 + 0.045 * math.sin(math.pi * tt) - 0.025 * tt
            pts.append((rr * math.sin(a), yy, rr * math.cos(a)))
        parts_i.append(S.tube(pts, 0.008, 6, smooth=70.0))
    cap = closed(S.lathe([(0.0, 0.62), (0.075, 0.62), (0.095, 0.632), (0.08, 0.645), (0.04, 0.69), (0.018, 0.71),
                          (0.0, 0.71)], 18, smooth=40.0))
    parts_i.append(cap)
    iron = S.boxmap(S.join(parts_i), 3.0)
    cup = closed(S.lathe([(0.0, 0.335), (0.05, 0.335), (0.085, 0.37), (0.095, 0.392), (0.088, 0.398), (0.07, 0.385),
                          (0.03, 0.40), (0.012, 0.43), (0.0, 0.43)], 20, smooth=40.0))
    ringb = ring_link(0.07, 0.07, 0.007, 6, 16).moved((0, 0.745, 0))
    collars = [closed(S.lathe([(0.0, 0.615), (0.10, 0.615), (0.10, 0.628), (0.0, 0.628)], 20, smooth=30.0))]
    brass = S.boxmap(S.join([cup, ringb] + collars), 3.0)
    images = [('pk_prop_ground_lamp_iron', 'image/jpeg', jpg_bytes(paint_iron(256, 61, base='#35322f'), 256)),
              ('pk_prop_ground_lamp_brass', 'image/jpeg', jpg_bytes(paint_brass(256, 66), 256))]
    mats = {'opaque_iron': lit('#ffffff', 0.55, 0.6, tex=0), 'opaque_brass': lit('#ffffff', 0.85, 0.4, tex=1)}
    sockets = {'light_port': {'pos': [0, port, 0], 'color': '#ffb05a', 'cd': 15, 'radius': 4}}
    notes = ('STAND-IN (code-built until a generated piece replaces it). A ground lamp (REWORK §15.13: a lamp kind of '
             'the combat chapters, lit by a strike, a pogo or Lokum\'s shell): an iron foot and post, a brass burner '
             'cup whose PORT (the flame\'s place, the strike point) is %.2f m above the floor, a cage of six iron ribs '
             'round it under a cap with a brass ring; origin on the floor at its middle. No flame in the mesh: the '
             'shell draws it (a glow quad and its light) at the light_port socket, which lights the cage.' % port)
    return dict(slots=[(iron, 'opaque_iron'), (brass, 'opaque_brass')], mats=mats, images=images, sockets=sockets,
                notes=notes)


# ------------------------------------------------------------------------------------------------
# building: GLB, sidecar, validation, catalogue
# ------------------------------------------------------------------------------------------------

class _Spec:
    def __init__(self, r, notes, size_reason=None):
        self.id = r['id']
        self.set = r['set']
        self.profile = r['profile']
        self.category = 'fx' if r['profile'] == 'fx' else 'kit'
        self.tags = [r['set']] + list(r['tags'])
        self.layer = 'play'
        self.sway = 'none'
        self.origin = r['origin']
        self.budget = profmod.get(r['profile']).budgets[self.category]
        self.notes = notes
        self.size_reason = size_reason


def assemble(aid, out):
    """GLB bytes from a recipe's result (slots in their listed order, materials named for their slots)."""
    order = []
    for _, slot in out['slots']:
        if slot not in order:
            order.append(slot)
    mats = []
    for slot in order:
        m = json.loads(json.dumps(out['mats'][slot]))
        m['name'] = slot
        mats.append(m)
    slots = [(S.join([s for s, sl in out['slots'] if sl == slot]), order.index(slot)) for slot in order]
    raw = S.pack(aid, slots, mats, images=out.get('images', ()), generator='cozykit fxprops (code-built)')
    used = sorted({e for m in mats for e in m.get('extensions', {})})
    if used:
        g = glbmod.read_glb(raw)
        g.json['extensionsUsed'] = used
        raw = glbmod.pack_glb(g.json, g.bin)
    return raw


def write_if_changed(path, data):
    """Write bytes only when they differ from what is on disk (cozykit.export's rule, without importing bpy: the build
    needs numpy and Pillow only). Returns True when written."""
    if isinstance(data, str):
        data = data.encode('utf-8')
    if os.path.exists(path):
        with open(path, 'rb') as f:
            if f.read() == data:
                return False
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    tmp = path + '.tmp%d' % os.getpid()
    with open(tmp, 'wb') as f:
        f.write(data)
    os.replace(tmp, path)
    return True


def source_hash(aid):
    h = hashlib.sha1(aid.encode() + b'\0')
    for f in ('fxprops.py', 'solid.py', 'paint.py', 'glb.py', 'sidecar.py'):
        with open(os.path.join(paths.KIT_DIR, f), 'rb') as fh:
            h.update(f.encode() + b'\0' + fh.read())
    return h.hexdigest()


def generated_holder(aid, out_root=None):
    """The sidecar of a generated piece that holds this stand-in's id (the rework's generation rounds: cozykit.ingest
    with "replaces_standin" wrote it over the code-built one, rework_gen_roundA_pc.md), or None. A sidecar there that
    is not a stand-in of this module ("standin" true, or this module as its generator) is a generated piece."""
    r = RECIPES[aid]
    try:
        with open(os.path.join(paths.mesh_dir(r['set'], out_root), aid + '.asset.json'), encoding='utf-8') as f:
            sc = json.load(f)
    except (OSError, ValueError):
        return None
    if not isinstance(sc, dict) or sc.get('standin') or sc.get('generator') == 'pipeline/cozykit/fxprops.py':
        return None
    return sc


def build_one(aid, out_root=None, log=print):
    """Build one asset: GLB, sidecar (validated). Returns (glb path, errors). A generated piece that already holds the
    id is never overwritten by its stand-in: it is kept as it is and named in the log."""
    from .validate import check_file
    r = RECIPES[aid]
    held = generated_holder(aid, out_root)
    if held is not None:
        log('kept  %-24s %-8s a generated piece holds this id (%s, %s): its code-built stand-in is not written over it'
            % (aid, r['set'], held.get('generator') or '?', held.get('glb_sha1') or '?'))
        return os.path.join(paths.mesh_dir(r['set'], out_root), aid + '.glb'), []
    out = r['fn']()
    raw = assemble(aid, out)
    P = profmod.get(r['profile'])
    if len(raw) > P.size_hard_bytes:
        raise FxError('%s: %d bytes, over the %d KB cap' % (aid, len(raw), P.size_hard_kb))
    mesh_dir = paths.mesh_dir(r['set'], out_root)
    os.makedirs(mesh_dir, exist_ok=True)
    glb_path = os.path.join(mesh_dir, aid + '.glb')
    wrote = write_if_changed(glb_path, raw)
    an = sidecar.analyse(glbmod.read_glb(raw))
    spec = _Spec(r, out['notes'], 'its painted pictures' if len(raw) > P.size_guide_bytes else None)
    sc = sidecar.make_sidecar(spec, glb_path, raw, an, paths.preview_rel(r['set'], aid), 'pipeline/cozykit/fxprops.py',
                              source_hash(aid), KIT_VERSION, out.get('sockets', {}))
    sc['standin'] = bool(r['standin'])
    for k, v in sorted((out.get('extra') or {}).items()):
        sc[k] = v
    write_if_changed(os.path.join(mesh_dir, aid + '.asset.json'), sidecar.dumps(sc))
    rep = check_file(glb_path, expect_set=ID_PREFIX)
    errors = ['%s %s %s' % (aid, c, m) for c, m in rep.errors]
    log('%s %-24s %-8s %5d tris %d slots %7.1f KB  %s' % ('wrote' if wrote else 'same ', aid, r['set'], an['triangles'],
                                                         len(an['materials']), len(raw) / 1024.0,
                                                         '+'.join(an['materials'])))
    for c, m in rep.errors:
        log('      error %s %s' % (c, m))
    for c, m in rep.warnings:
        if not (c == 'V13' and 'preview' in m):
            log('      warn  %s %s' % (c, m))
    return glb_path, errors


def merge_catalog(own, out_root=None, log=print):
    """Merge into assets.json the entries of every cozykit sidecar whose id starts with one of `own` (prefixes such as
    'pk_fx_'), replacing, adding and removing only those; every other entry stays byte for byte (the kit's pk_* among
    them, whether or not its sidecars are on disk). The kit's own merge (cozykit.kit) rebuilds all pk_* entries from
    the sidecars on disk, these included, so the two agree."""
    from . import catalog as cat
    target = os.path.join(paths.out_root(out_root), 'Sunturn', 'Content', 'Sunturn', 'Data', 'assets.json')
    if not os.path.exists(target):
        log('assets.json: %s not found, not merged' % target)
        return
    with open(target, encoding='utf-8') as f:
        text = f.read()
    current = json.loads(text)['assets']
    ents = {aid: e for aid, e in current.items() if aid.startswith(ID_PREFIX + '_') and not aid.startswith(tuple(own))}
    ents.update({aid: e for aid, e in cat.entries(out_root).items() if aid.startswith(tuple(own))})
    merged, rep = cat.merge_text(text, ents, {ID_PREFIX})
    write_if_changed(target, merged)
    log('assets.json: %s' % ', '.join('%s %d' % kv for kv in sorted(rep.items())))


OWN = ('pk_fx_', 'pk_prop_')


def ids_of(which):
    if which in ('all', None):
        return sorted(RECIPES)
    if which in SETS:
        return sorted(a for a, r in RECIPES.items() if r['set'] == which)
    raise FxError('unknown set %r (combatfx, props, all)' % which)


def build(which='all', ids=None, out_root=None, catalog=True, preview=False, log=print):
    todo = ids or ids_of(which)
    unknown = [a for a in todo if a not in RECIPES]
    if unknown:
        raise FxError('unknown ids: %s' % ', '.join(unknown))
    errors = []
    for aid in todo:
        _, errs = build_one(aid, out_root, log)
        errors += errs
    if catalog and not errors:
        merge_catalog(OWN, out_root, log)
    if preview and not errors:
        from . import fxstudio
        for aid in todo:
            if generated_holder(aid, out_root) is not None:
                continue            # a generated piece's preview is its ingest's (cozykit.studio)
            r = RECIPES[aid]
            outs = fxstudio.preview(aid, r['set'], out_root)
            log('prev  %-24s %s' % (aid, ', '.join(os.path.basename(o) for o in outs)))
        sheet = fxstudio.sheet(sorted(RECIPES), out_root)
        log('sheet %s' % paths.rel_to_repo(sheet))
    return todo, errors


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)

    def opt(name, default=None):
        if name in argv:
            i = argv.index(name)
            v = argv[i + 1]
            del argv[i:i + 2]
            return v
        return default
    out_root = opt('--out')
    catalog = '--no-catalog' not in argv
    preview = '--preview' in argv
    args = [a for a in argv if not a.startswith('--')]
    if '--list' in argv:
        for aid in sorted(RECIPES):
            r = RECIPES[aid]
            print('%-24s %-9s %-4s %-7s standin=%s' % (aid, r['set'], r['profile'], r['origin'], r['standin']))
        return 0
    which = args[0] if args and args[0] in SETS + ('all',) else 'all'
    ids = [a for a in args if a not in SETS + ('all',)] or None
    try:
        done, errors = build(which, ids, out_root, catalog, preview)
    except (FxError, OSError, ValueError, KeyError, glbmod.GlbError) as e:
        print('fxprops: %s' % e)
        return 1
    print('fxprops: %d assets, %d errors' % (len(done), len(errors)))
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main())
