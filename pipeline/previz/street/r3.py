"""Round 3 builders (DIRECTOR_NOTES 25.2): the lane as real stones, the mountain, signs by our own hand, his
shoes, the cat at true size, the traces of people, the baker's room, his two oil lamps and the town's one
mercury lamp. Everything is built by code in S metres (+X east/right, +Y up, +Z north/into); B = Blender.

Nothing here is smaller than life: cobbles 9-17 cm, the shoes 28 cm, the cat 45 cm sitting, letters 22 cm,
simit rings 14 cm, the bicycle's wheels 66 cm.
"""
import math
import os
import random

import bpy
import bmesh
import numpy as np
from mathutils import Matrix, Vector

from . import common as C
from .common import srgb
from .build import S2B, _nodes, mat_simple, mat_emit, mat_plaster, box, quad

SIGNS = os.path.join(C.HERE, 'signs')     # the painted boards (kept in git: the PC has no DejaVu font)


def _link(ob):
    bpy.context.scene.collection.objects.link(ob)
    return ob


def _mesh_ob(name, verts_S, faces, mat=None, smooth=True):
    me = bpy.data.meshes.new(name)
    vb = np.asarray(verts_S, np.float64)[:, [0, 2, 1]]
    me.from_pydata(vb.tolist(), [], faces)
    if smooth:
        me.shade_smooth()
    ob = _link(bpy.data.objects.new(name, me))
    if mat is not None:
        me.materials.append(mat)
    return ob


def drop(x, z, y_from=6.0, ignore=()):
    """Height of the first surface under (x, z), cast down from y_from (S)."""
    dg = bpy.context.evaluated_depsgraph_get()
    sc = bpy.context.scene
    o = S2B((x, y_from, z))
    for _ in range(6):
        hit, loc, nor, idx, ob, mx = sc.ray_cast(dg, o, Vector((0, 0, -1)), distance=50.0)
        if not hit:
            return 0.0
        if ob is not None and ob.name in ignore:
            o = loc + Vector((0, 0, -0.002))
            continue
        return float(loc.z)
    return float(loc.z)


# ------------------------------------------------------------------------------------------------
# 1. the lane: rounded cobbles of uneven size, instanced as one mesh
# ------------------------------------------------------------------------------------------------
_SEG, _RINGS = 10, 4


def _dome_template():
    """Unit dome: a skirt ring below the bed, rings up to the crown, one top vertex. Returns
    (verts (V, 3) in local x, y-up, z; crown (V,); faces)."""
    vs, cr = [], []
    phis = [-0.35, 0.0, 0.5, 0.95, 1.3]
    for r, ph in enumerate(phis):
        for s in range(_SEG):
            th = 2 * math.pi * s / _SEG
            c = math.cos(ph)
            vs.append((c * math.cos(th), math.sin(ph), c * math.sin(th)))
            cr.append(max(0.0, math.sin(ph)))
    vs.append((0.0, 1.0, 0.0))
    cr.append(1.0)
    faces = []
    for r in range(len(phis) - 1):
        for s in range(_SEG):
            a, b = r * _SEG + s, r * _SEG + (s + 1) % _SEG
            faces.append((a, b, b + _SEG, a + _SEG))
    top = len(vs) - 1
    last = (len(phis) - 1) * _SEG
    for s in range(_SEG):
        faces.append((last + s, last + (s + 1) % _SEG, top))
    return np.asarray(vs, np.float64), np.asarray(cr, np.float64), faces


def cobbles(name, xr, zr, y0, mat, seed=1, size=(0.09, 0.17), height=(0.32, 0.5), frustum=True,
            gutter=None, sunk=0.07, arc=0.05):
    """Loose rows of rounded cobbles over x in xr, z in zr, bed at y0. gutter = (z0, z1): a shallow gutter
    line of longer, flatter dressed stones set 2 cm low. Per-vertex attributes: 'rnd' (per stone), 'crown'
    (0 at the bed, 1 on top), 'gut' (1 in the gutter)."""
    rng = np.random.default_rng(seed)
    tv, tc, tf = _dome_template()
    nV = len(tv)
    cen, rad, hgt, yaw, low, gut = [], [], [], [], [], []
    z = zr[0]
    row = 0
    while z < zr[1]:
        in_g = gutter is not None and gutter[0] <= z < gutter[1]
        dep = rng.uniform(*size) * (0.75 if in_g else 1.0)
        x = xr[0] - rng.uniform(0, 0.15)
        while x < xr[1]:
            if in_g:
                w = rng.uniform(0.22, 0.38)
            else:
                w = rng.uniform(*size)
            cx = x + w / 2
            cz = z + dep / 2 + rng.uniform(-0.018, 0.018) + arc * math.sin(cx * 1.7 + row * 0.9) * (0 if in_g else 1)
            half = 0.389 * (cz + 21.0) + 0.6
            if not frustum or abs(cx) < half:
                cen.append((cx, cz))
                rad.append((w / 2 * rng.uniform(0.86, 0.97), dep / 2 * rng.uniform(0.86, 0.97)))
                h = rng.uniform(*height) * min(w, dep) / 2 * (0.45 if in_g else 1.0)
                hgt.append(h)
                yaw.append(rng.uniform(-0.25, 0.25))
                dl = -0.02 if in_g else 0.0
                if rng.random() < sunk:
                    dl -= rng.uniform(0.012, 0.03)
                low.append(dl)
                gut.append(1.0 if in_g else 0.0)
            x += w + rng.uniform(0.008, 0.022)
        z += dep + rng.uniform(0.008, 0.02)
        row += 1
    n = len(cen)
    cen = np.asarray(cen); rad = np.asarray(rad); hgt = np.asarray(hgt); yaw = np.asarray(yaw)
    low = np.asarray(low); gut = np.asarray(gut)
    # irregular outlines: per-stone radial noise on each segment
    wob = 1.0 + rng.uniform(-0.09, 0.09, (n, _SEG))
    wob = np.concatenate([np.tile(wob, (1, 5)), np.ones((n, 1))], 1)          # (n, V)
    lx = tv[None, :, 0] * rad[:, 0:1] * wob
    lz = tv[None, :, 2] * rad[:, 1:2] * wob
    ly = tv[None, :, 1] * hgt[:, None]
    ly = np.where(tv[None, :, 1] < 0, tv[None, :, 1] * 0.05, ly)              # skirt 1.7 cm into the bed
    tilt = rng.uniform(-0.12, 0.12, (n, 2))
    ly = ly + lx * tilt[:, 0:1] + lz * tilt[:, 1:2]
    c, s = np.cos(yaw)[:, None], np.sin(yaw)[:, None]
    X = cen[:, 0:1] + lx * c - lz * s
    Z = cen[:, 1:2] + lx * s + lz * c
    Y = y0 + low[:, None] + ly
    verts = np.stack([X, Y, Z], -1).reshape(-1, 3)
    base = (np.arange(n) * nV)[:, None]
    quads = [f for f in tf if len(f) == 4]
    tris = [f for f in tf if len(f) == 3]
    qa = (np.asarray(quads)[None, :, :] + base[:, :, None]).reshape(-1, 4)
    ta = (np.asarray(tris)[None, :, :] + base[:, :, None]).reshape(-1, 3)
    faces = [tuple(f) for f in qa.tolist()] + [tuple(f) for f in ta.tolist()]
    ob = _mesh_ob(name, verts, faces, mat)
    me = ob.data
    for an, arr in (('rnd', np.repeat(rng.random(n), nV)), ('crown', np.tile(tc, n)), ('gut', np.repeat(gut, nV))):
        a = me.attributes.new(an, 'FLOAT', 'POINT')
        a.data.foreach_set('value', arr.astype(np.float32))
    print('[r3] %s: %d stones' % (name, n), flush=True)
    return ob


def _attr(nt, name):
    a = nt.nodes.new('ShaderNodeAttribute')
    a.attribute_name = name
    return a.outputs['Fac']


def _math(nt, op, a, b=None, clamp=False):
    n = nt.nodes.new('ShaderNodeMath')
    n.operation = op
    n.use_clamp = clamp
    for i, v in enumerate((a, b)):
        if v is None:
            continue
        if isinstance(v, (int, float)):
            n.inputs[i].default_value = v
        else:
            nt.links.new(v, n.inputs[i])
    return n.outputs[0]


def mat_stones(name, mode):
    """Cobble stones: river greys and warm browns per stone, mottled; mode 'wet' (freshly sprinkled: dark,
    glossy crowns), 'dew' (dark-ish, satin)."""
    m = bpy.data.materials.new(name)
    nt, out = _nodes(m)
    bs = nt.nodes.new('ShaderNodeBsdfPrincipled')
    rnd = _attr(nt, 'rnd')
    crown = _attr(nt, 'crown')
    ramp = nt.nodes.new('ShaderNodeValToRGB')
    cr = ramp.color_ramp
    cr.interpolation = 'CONSTANT'
    cols = ['#5E5852', '#77706A', '#6A5E52', '#4E4B48', '#857A6C', '#5A5247', '#6F6B66']
    cr.elements[0].color = (*srgb(cols[0]), 1)
    cr.elements[1].position = 0.999
    cr.elements[1].color = (*srgb(cols[-1]), 1)
    for i, c in enumerate(cols[1:-1]):
        e = cr.elements.new((i + 1) / (len(cols) - 1))
        e.color = (*srgb(c), 1)
    nt.links.new(rnd, ramp.inputs['Fac'])
    tc = nt.nodes.new('ShaderNodeTexCoord')
    nz = nt.nodes.new('ShaderNodeTexNoise')
    nz.inputs['Scale'].default_value = 28.0
    nz.inputs['Detail'].default_value = 6.0
    nt.links.new(tc.outputs['Object'], nz.inputs['Vector'])
    mot = nt.nodes.new('ShaderNodeMix')
    mot.data_type = 'RGBA'
    mot.blend_type = 'MULTIPLY'
    mot.inputs['Factor'].default_value = 0.45
    nt.links.new(ramp.outputs['Color'], mot.inputs['A'])
    nt.links.new(nz.outputs['Color'], mot.inputs['B'])
    col = mot.outputs['Result']
    # the joints' grime climbs the stones' feet
    foot = _math(nt, 'POWER', crown, 0.6)
    dk = nt.nodes.new('ShaderNodeMix')
    dk.data_type = 'RGBA'
    nt.links.new(foot, dk.inputs['Factor'])
    dk.inputs['A'].default_value = (*srgb('#2E2A26'), 1)
    nt.links.new(col, dk.inputs['B'])
    col = dk.outputs['Result']
    wet_dark = 0.75 if mode == 'wet' else 0.8
    wd = nt.nodes.new('ShaderNodeMix')
    wd.data_type = 'RGBA'
    wd.blend_type = 'MULTIPLY'
    wd.inputs['Factor'].default_value = 1.0
    nt.links.new(col, wd.inputs['A'])
    wd.inputs['B'].default_value = (wet_dark, wet_dark, wet_dark, 1)
    nt.links.new(wd.outputs['Result'], bs.inputs['Base Color'])
    # roughness: wet crowns 0.08, flanks 0.22 (dusk); dew 0.42 / 0.55; a few dry patches
    r_top, r_side = (0.07, 0.2) if mode == 'wet' else (0.38, 0.55)
    rr = nt.nodes.new('ShaderNodeMapRange')
    rr.inputs['To Min'].default_value = r_side
    rr.inputs['To Max'].default_value = r_top
    nt.links.new(_math(nt, 'POWER', crown, 1.5), rr.inputs['Value'])
    pn = nt.nodes.new('ShaderNodeTexNoise')
    pn.inputs['Scale'].default_value = 0.9
    nt.links.new(tc.outputs['Object'], pn.inputs['Vector'])
    dry = nt.nodes.new('ShaderNodeMapRange')
    dry.inputs['From Min'].default_value = 0.6
    dry.inputs['From Max'].default_value = 0.72
    dry.inputs['To Min'].default_value = 0.0
    dry.inputs['To Max'].default_value = 0.35 if mode == 'wet' else 0.2
    nt.links.new(pn.outputs['Fac'], dry.inputs['Value'])
    nt.links.new(_math(nt, 'ADD', rr.outputs[0], dry.outputs[0], clamp=True), bs.inputs['Roughness'])
    bs.inputs['Specular IOR Level'].default_value = 0.6 if mode == 'wet' else 0.45
    bp = nt.nodes.new('ShaderNodeTexNoise')
    bp.inputs['Scale'].default_value = 90.0
    nt.links.new(tc.outputs['Object'], bp.inputs['Vector'])
    bump = nt.nodes.new('ShaderNodeBump')
    bump.inputs['Strength'].default_value = 0.12 if mode == 'wet' else 0.2
    bump.inputs['Distance'].default_value = 0.004
    nt.links.new(bp.outputs['Fac'], bump.inputs['Height'])
    nt.links.new(bump.outputs['Normal'], bs.inputs['Normal'])
    nt.links.new(bs.outputs[0], out.inputs['Surface'])
    return m


def mat_bed(name, mode):
    """The sandy joints between the stones: water stands in them at dusk (a mirror-dark film), dew at dawn."""
    m = bpy.data.materials.new(name)
    nt, out = _nodes(m)
    bs = nt.nodes.new('ShaderNodeBsdfPrincipled')
    tc = nt.nodes.new('ShaderNodeTexCoord')
    nz = nt.nodes.new('ShaderNodeTexNoise')
    nz.inputs['Scale'].default_value = 6.0
    nt.links.new(tc.outputs['Object'], nz.inputs['Vector'])
    ramp = nt.nodes.new('ShaderNodeValToRGB')
    ramp.color_ramp.elements[0].color = (*srgb('#221E1A' if mode == 'wet' else '#2C2823'), 1)
    ramp.color_ramp.elements[1].color = (*srgb('#3A332B'), 1)
    nt.links.new(nz.outputs['Fac'], ramp.inputs['Fac'])
    nt.links.new(ramp.outputs['Color'], bs.inputs['Base Color'])
    bs.inputs['Roughness'].default_value = 0.03 if mode == 'wet' else 0.5
    bs.inputs['Specular IOR Level'].default_value = 0.5
    nt.links.new(bs.outputs[0], out.inputs['Surface'])
    return m


def lane(light):
    """The street floor: bed planes, the lane's cobbles with a gutter line, the pavement's smaller stones."""
    mode = 'wet' if light == 'gurup' else 'dew'
    sm = mat_stones('stones_' + mode, mode)
    bed = mat_bed('bed_' + mode, mode)
    quad('lane_bed', [(-40, 0.0, -14), (40, 0.0, -14), (40, 0.0, 9.0), (-40, 0.0, 9.0)], bed)
    a = cobbles('cobbles', (-11.5, 11.5), (-7.4, 1.5), 0.0, sm, seed=31, gutter=(1.12, 1.5))
    b = cobbles('cobbles_pave', (-11.0, 11.0), (1.76, 2.62), 0.09, sm, seed=32, size=(0.07, 0.12), sunk=0.04, arc=0.0)
    return a, b


def doorstep(name, cS, size):
    """A worn limestone doorstep: the middle hollowed by feet (a sagging top), edges rounded."""
    sx, sy, sz = size
    nx, nz = 16, 6
    vs, fs = [], []
    for j in range(nz + 1):
        for i in range(nx + 1):
            u, v = i / nx, j / nz
            sag = 0.018 * math.sin(math.pi * u) ** 2 * math.sin(math.pi * v) ** 1.2
            round_ = 0.012 * (1 - math.sin(math.pi * v)) + 0.008 * (1 - math.sin(math.pi * u))
            vs.append((cS[0] - sx / 2 + sx * u, cS[1] + sy / 2 - sag - round_, cS[2] - sz / 2 + sz * v))
    for j in range(nz):
        for i in range(nx):
            a = j * (nx + 1) + i
            fs.append((a, a + nx + 1, a + nx + 2, a + 1))
    top = len(vs)
    # the front face down to the pavement
    for i in range(nx + 1):
        x, y, z = vs[i]
        vs.append((x, cS[1] - sy / 2, z))
    for i in range(nx):
        fs.append((i, i + 1, top + i + 1, top + i))
    m = bpy.data.materials.new(name)
    nt, out = _nodes(m)
    bs = nt.nodes.new('ShaderNodeBsdfPrincipled')
    tc = nt.nodes.new('ShaderNodeTexCoord')
    nz_ = nt.nodes.new('ShaderNodeTexNoise')
    nz_.inputs['Scale'].default_value = 9.0
    nt.links.new(tc.outputs['Object'], nz_.inputs['Vector'])
    ramp = nt.nodes.new('ShaderNodeValToRGB')
    ramp.color_ramp.elements[0].color = (*srgb('#6E675C'), 1)
    ramp.color_ramp.elements[1].color = (*srgb('#A39A88'), 1)
    nt.links.new(nz_.outputs['Fac'], ramp.inputs['Fac'])
    nt.links.new(ramp.outputs['Color'], bs.inputs['Base Color'])
    bs.inputs['Roughness'].default_value = 0.55
    nt.links.new(bs.outputs[0], out.inputs['Surface'])
    return _mesh_ob(name, vs, fs, m)


# ------------------------------------------------------------------------------------------------
# 2. the land: the mountain to the north (vista's noise), its earth-shadow line
# ------------------------------------------------------------------------------------------------
def mountain(name, mat, xc=-520.0, zc=3200.0, peak=730.0, x=(-4200.0, 4200.0), z=(1500.0, 6500.0), nx=360, nz=150):
    """A massif with a summit, spurs and ravines: a broad dome whose flanks are cut by ridged noise (vista's
    value noise, pipeline/vista/land.fbm), falling to the east (right) as §17.4's land does."""
    import sys
    if C.PIPE not in sys.path:
        sys.path.insert(0, C.PIPE)
    from vista import land
    xs = np.linspace(*x, nx + 1)
    zs = np.linspace(*z, nz + 1)
    X, Z = np.meshgrid(xs, zs)
    dx = (X - xc) / np.where(X < xc, 2300.0, 3400.0)
    dz = (Z - zc) / 1500.0
    r2 = dx * dx + dz * dz
    massif = np.exp(-1.15 * r2)
    rid = 1.0 - np.abs(2.0 * (land.fbm(X / 820.0, Z / 820.0, octaves=5, seed=7) + 0.5) - 1.0)
    rid2 = 1.0 - np.abs(2.0 * (land.fbm(X / 260.0, Z / 260.0, octaves=4, seed=9) + 0.5) - 1.0)
    H = peak * (massif ** 0.85) * (0.7 + 0.24 * rid ** 1.6 + 0.08 * rid2) + 140.0 * land.fbm(X / 400.0, Z / 400.0, seed=3)
    H = H + 150.0 * np.exp(-((X - 900.0) / 1500.0) ** 2 - ((Z - 2500.0) / 900.0) ** 2) * (0.7 + 0.3 * rid)
    verts = np.stack([X, H, Z], -1).reshape(-1, 3)
    faces = []
    for j in range(nz):
        for i in range(nx):
            a = j * (nx + 1) + i
            faces.append((a, a + 1, a + nx + 2, a + nx + 1))
    ob = _mesh_ob(name, verts, faces, mat)
    print('[r3] mountain: summit %.0f m' % H.max(), flush=True)
    return ob


def mat_mountain(name):
    m = bpy.data.materials.new(name)
    nt, out = _nodes(m)
    bs = nt.nodes.new('ShaderNodeBsdfPrincipled')
    geo = nt.nodes.new('ShaderNodeNewGeometry')
    nz = nt.nodes.new('ShaderNodeTexNoise')
    nz.inputs['Scale'].default_value = 0.004
    nz.inputs['Detail'].default_value = 8.0
    nt.links.new(geo.outputs['Position'], nz.inputs['Vector'])
    ramp = nt.nodes.new('ShaderNodeValToRGB')
    ramp.color_ramp.elements[0].position = 0.4
    ramp.color_ramp.elements[0].color = (*srgb('#2E2B26'), 1)       # maquis
    ramp.color_ramp.elements[1].position = 0.62
    ramp.color_ramp.elements[1].color = (*srgb('#6E665A'), 1)       # limestone
    nt.links.new(nz.outputs['Fac'], ramp.inputs['Fac'])
    nt.links.new(ramp.outputs['Color'], bs.inputs['Base Color'])
    bs.inputs['Roughness'].default_value = 0.95
    bs.inputs['Specular IOR Level'].default_value = 0.1
    nt.links.new(bs.outputs[0], out.inputs['Surface'])
    return m


def shadow_only(ob):
    ob.visible_camera = False
    ob.visible_diffuse = False
    ob.visible_glossy = False
    ob.visible_transmission = False
    ob.visible_volume_scatter = False
    ob.visible_shadow = True


# ------------------------------------------------------------------------------------------------
# 6. signs by our own hand
# ------------------------------------------------------------------------------------------------
FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'


def sign_texture(text, w_m, h_m, letter_hex, seed=0, cap_m=0.22, ppm=900):
    """A hand-painted board: cream ground gone yellow, block capitals with brush-edge wobble, flaking."""
    from PIL import Image, ImageDraw, ImageFont, ImageFilter
    path = os.path.join(SIGNS, 'sign_%s.png' % text)
    if not os.path.exists(FONT):
        # the PC has no DejaVu: the boards painted on Linux are kept in the package (signs/), reused as they are
        return path
    os.makedirs(SIGNS, exist_ok=True)
    W, H = int(w_m * ppm), int(h_m * ppm)
    rng = np.random.default_rng(seed)

    def field(sig, shape=(H, W)):
        from scipy.ndimage import gaussian_filter
        f = gaussian_filter(rng.normal(0, 1, shape), sig)
        return (f - f.mean()) / (f.std() + 1e-6)
    ground = np.array([0.85, 0.80, 0.66])[None, None, :] * (1 + 0.05 * field(30)[..., None] + 0.025 * field(3)[..., None])
    yy = np.linspace(0, 1, H)[:, None, None]
    ground = ground * (1 - 0.22 * yy ** 3)                  # rain stains toward the bottom edge
    font = ImageFont.truetype(FONT, 100)
    cap_px = cap_m * ppm
    # DejaVu Bold capitals are 0.73 em tall
    size = int(cap_px / 0.73)
    font = ImageFont.truetype(FONT, size)
    mask = Image.new('L', (W, H), 0)
    d = ImageDraw.Draw(mask)
    widths = [d.textbbox((0, 0), ch, font=font)[2] - d.textbbox((0, 0), ch, font=font)[0] for ch in text]
    track = 0.09 * cap_px
    total = sum(widths) + track * (len(text) - 1)
    x = (W - total) / 2
    for ch, cw in zip(text, widths):
        lm = Image.new('L', (int(cw + cap_px), int(cap_px * 2)), 0)
        ImageDraw.Draw(lm).text((cap_px * 0.3, cap_px * 0.2), ch, font=font, fill=255)
        lm = lm.rotate(float(rng.uniform(-1.6, 1.6)), resample=Image.BICUBIC)
        bb = ImageDraw.Draw(Image.new('L', (1, 1))).textbbox((0, 0), ch, font=font)
        top = (H - cap_px) / 2 + rng.uniform(-0.02, 0.02) * cap_px
        mask.paste(lm, (int(x - cap_px * 0.3 - bb[0]), int(top - cap_px * 0.2 - bb[1])), lm)
        x += cw + track
    # a painted border line
    bd = int(0.035 * H)
    ImageDraw.Draw(mask).rectangle([bd * 2, bd * 2, W - bd * 2, H - bd * 2], outline=255, width=max(2, bd // 2))
    a = np.asarray(mask.filter(ImageFilter.GaussianBlur(1.2)), np.float32) / 255.0
    # brush edge: threshold against a fine noise; flaking: big patches where the paint is gone
    a = np.clip((a - 0.5 + 0.12 * field(1.5)) * 5 + 0.5, 0, 1)
    flake = np.clip((field(6) - 1.2) * 2.0, 0, 1) + np.clip((field(18) - 1.4) * 1.5, 0, 1)
    a = np.clip(a * (1 - np.clip(flake, 0, 1)) * (0.82 + 0.12 * field(12)), 0, 1)
    lc = np.array([int(letter_hex[i:i + 2], 16) / 255 for i in (1, 3, 5)])
    img = ground * (1 - a[..., None]) + lc[None, None, :] * a[..., None]
    # wood showing through where the cream has flaked
    wood = np.clip((field(10) - 1.6) * 2.0, 0, 1)[..., None]
    img = img * (1 - wood) + np.array([0.36, 0.28, 0.2])[None, None, :] * wood
    Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8)).save(path)
    return path


def sign_board(name, text, cS, w_m, h_m, letter_hex, seed=0, depth=0.035):
    """The board: a plank frame and the painted face (UV-mapped quad facing the street)."""
    path = sign_texture(text, w_m, h_m, letter_hex, seed)
    m = bpy.data.materials.new(name)
    nt, out = _nodes(m)
    bs = nt.nodes.new('ShaderNodeBsdfPrincipled')
    tx = nt.nodes.new('ShaderNodeTexImage')
    tx.image = bpy.data.images.load(path, check_existing=True)
    nt.links.new(tx.outputs['Color'], bs.inputs['Base Color'])
    bs.inputs['Roughness'].default_value = 0.8
    bs.inputs['Specular IOR Level'].default_value = 0.2
    nt.links.new(bs.outputs[0], out.inputs['Surface'])
    x, y, z = cS
    zf = z - depth
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(S2B(p)) for p in ((x - w_m / 2, y - h_m / 2, zf), (x + w_m / 2, y - h_m / 2, zf),
                                            (x + w_m / 2, y + h_m / 2, zf), (x - w_m / 2, y + h_m / 2, zf))], [], [(0, 1, 2, 3)])
    uv = me.uv_layers.new()
    for i, c in enumerate(((0, 0), (1, 0), (1, 1), (0, 1))):
        uv.data[i].uv = c
    ob = _link(bpy.data.objects.new(name, me))
    me.materials.append(m)
    box(name + '_back', (x, y, z - depth / 2 + 0.004), (w_m + 0.05, h_m + 0.05, depth), mat_simple('sign_wood', '#3B2C20', 0.8))
    return ob


# ------------------------------------------------------------------------------------------------
# 5. his shoes on the doorstep
# ------------------------------------------------------------------------------------------------
def mat_leather(name):
    m = bpy.data.materials.new(name)
    nt, out = _nodes(m)
    bs = nt.nodes.new('ShaderNodeBsdfPrincipled')
    tc = nt.nodes.new('ShaderNodeTexCoord')
    nz = nt.nodes.new('ShaderNodeTexNoise')
    nz.inputs['Scale'].default_value = 40.0
    nt.links.new(tc.outputs['Object'], nz.inputs['Vector'])
    ramp = nt.nodes.new('ShaderNodeValToRGB')
    ramp.color_ramp.elements[0].position = 0.45
    ramp.color_ramp.elements[0].color = (*srgb('#2A1D15'), 1)
    ramp.color_ramp.elements[1].position = 0.75
    ramp.color_ramp.elements[1].color = (*srgb('#5E4632'), 1)       # scuffed, dulled polish
    nt.links.new(nz.outputs['Fac'], ramp.inputs['Fac'])
    nt.links.new(ramp.outputs['Color'], bs.inputs['Base Color'])
    bs.inputs['Roughness'].default_value = 0.42
    bs.inputs['Specular IOR Level'].default_value = 0.5
    nt.links.new(bs.outputs[0], out.inputs['Surface'])
    return m


def shoe(name, cS, yaw_deg, left, mat, sole_m):
    """A worn men's shoe 28 cm long, toe toward -z (the street): a lofted last, an opening at the heel,
    a sole and a heel block. cS = the middle of the sole on the ground."""
    L, Wd = 0.28, 0.105
    nu, nv = 22, 14
    vs, fs = [], []
    for i in range(nu + 1):
        s = i / nu                       # 0 heel .. 1 toe
        zz = (0.5 - s) * L               # toe at -z
        half = Wd / 2 * (0.78 + 0.3 * math.sin(math.pi * min(1, s * 1.1)) - 0.25 * max(0, s - 0.85) / 0.15)
        half = max(half, 0.012)
        top = 0.095 - 0.055 * s ** 1.4 - 0.015 * (1 - s) ** 6
        if s > 0.93:
            top *= (1 - (s - 0.93) / 0.07) ** 0.5
        # the toe is turned up a little by wear
        lift = 0.012 * max(0, s - 0.8) / 0.2
        for j in range(nv + 1):
            t = j / nv * math.pi * 2
            cx = math.cos(t)
            cy = math.sin(t)
            x = cx * half * (1.0 + (0.08 if (cx > 0) == left else 0.0) * math.sin(math.pi * s))
            y = max(0.0, cy) * top + min(0.0, cy) * 0.0 + lift
            vs.append((x, y + 0.012, zz))
    for i in range(nu):
        for j in range(nv):
            a = i * (nv + 1) + j
            # the opening: top faces of the rear 40 %
            if i < nu * 0.42 and 2 <= j < nv / 2 - 1:
                continue
            fs.append((a, a + 1, a + nv + 2, a + nv + 1))
    c, s_ = math.cos(math.radians(yaw_deg)), math.sin(math.radians(yaw_deg))
    w = [(cS[0] + x * c - z * s_, cS[1] + y, cS[2] + x * s_ + z * c) for x, y, z in vs]
    ob = _mesh_ob(name, w, fs, mat)
    sol = box(name + '_sole', (cS[0], cS[1] + 0.007, cS[2]), (Wd + 0.008, 0.014, L + 0.01), sole_m, rot_deg=yaw_deg)
    hb = box(name + '_heel', (cS[0] - 0.1 * s_, cS[1] + 0.016, cS[2] + 0.1 * c), (0.07, 0.03, 0.07), sole_m, rot_deg=yaw_deg)
    # the dark inside, seen through the opening
    ins = box(name + '_in', (cS[0] - 0.07 * s_, cS[1] + 0.05, cS[2] + 0.07 * c), (0.07, 0.06, 0.1), mat_simple('shoe_in', '#120D0A', 0.9), rot_deg=yaw_deg)
    return ob


# ------------------------------------------------------------------------------------------------
# 8. life by its traces
# ------------------------------------------------------------------------------------------------
def tube(name, a, b, r, mat, seg=8):
    a, b = Vector(S2B(a)), Vector(S2B(b))
    d = b - a
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, segments=seg, radius1=r, radius2=r, depth=d.length)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    ob = _link(bpy.data.objects.new(name, me))
    q = d.to_track_quat('Z', 'Y')
    ob.matrix_world = Matrix.Translation((a + b) / 2) @ q.to_matrix().to_4x4()
    me.materials.append(mat)
    return ob


def torus(name, cS, R, r, mat, axis='y', segs=(24, 10)):
    bm = bmesh.new()
    me = bpy.data.meshes.new(name)
    vs, fs = [], []
    nu, nv = segs
    for i in range(nu):
        u = 2 * math.pi * i / nu
        for j in range(nv):
            v = 2 * math.pi * j / nv
            x = (R + r * math.cos(v)) * math.cos(u)
            z = (R + r * math.cos(v)) * math.sin(u)
            y = r * math.sin(v)
            vs.append((x, y, z))
    for i in range(nu):
        for j in range(nv):
            a = i * nv + j
            b = ((i + 1) % nu) * nv + j
            fs.append((a, b, b - j + (j + 1) % nv, a - j + (j + 1) % nv))
    bm.free()
    if axis == 'x':        # ring standing in the y-z plane (a wheel seen from the side along z)
        vs = [(y, x, z) for x, y, z in vs]
    elif axis == 'z':      # ring standing in the x-y plane (faces the street)
        vs = [(x, z, y) for x, y, z in vs]
    vs = [(cS[0] + x, cS[1] + y, cS[2] + z) for x, y, z in vs]
    return _mesh_ob(name, vs, fs, mat)


def bicycle(name, cS, lean_deg=12.0):
    """A man's black-green roadster of the 1980s (Bisan), side-on along x, leaning back against a wall."""
    paint = mat_simple(name + '_paint', '#22302A', 0.45)
    steel = mat_simple(name + '_steel', '#8A8A86', 0.3, 1.0)
    rub = mat_simple(name + '_tyre', '#151413', 0.7)
    x0, y0, z0 = cS
    R = 0.33
    rear, front = (x0 - 0.52, y0 + R, z0), (x0 + 0.53, y0 + R, z0)
    obs = []
    for c in (rear, front):
        obs.append(torus(name + '_tyre', c, R - 0.015, 0.016, rub, axis='z'))
        obs.append(torus(name + '_rim', c, R - 0.04, 0.007, steel, axis='z'))
        for k in range(12):
            a = k * math.pi / 6
            obs.append(tube(name + '_spoke', c, (c[0] + (R - 0.045) * math.cos(a), c[1] + (R - 0.045) * math.sin(a), c[2]), 0.0018, steel, 4))
    bb = (x0 - 0.02, y0 + 0.3, z0)
    seat = (x0 - 0.17, y0 + 0.86, z0)
    head = (x0 + 0.38, y0 + 0.9, z0)
    head_lo = (x0 + 0.42, y0 + 0.76, z0)
    for a, b in ((bb, seat), (bb, head_lo), (seat, head), (rear, bb), (rear, seat), (head_lo, front), (head, head_lo)):
        obs.append(tube(name + '_frame', a, b, 0.016, paint))
    obs.append(tube(name + '_post', seat, (seat[0] - 0.03, seat[1] + 0.12, seat[2]), 0.012, steel))
    obs.append(box(name + '_saddle', (seat[0] - 0.02, seat[1] + 0.15, seat[2]), (0.24, 0.06, 0.15), mat_simple('saddle', '#2A1E16', 0.6)))
    obs.append(tube(name + '_stem', head, (head[0] - 0.03, head[1] + 0.14, head[2]), 0.012, steel))
    hb = (head[0] - 0.08, head[1] + 0.15, head[2])
    obs.append(tube(name + '_bar', (hb[0], hb[1], hb[2] - 0.28), (hb[0], hb[1], hb[2] + 0.28), 0.011, steel))
    obs.append(tube(name + '_guard', (rear[0] - 0.2, rear[1] + 0.2, z0), (rear[0] + 0.15, rear[1] + 0.33, z0), 0.03, paint))
    obs.append(box(name + '_rack', (rear[0] + 0.05, rear[1] + 0.36, z0), (0.36, 0.015, 0.14), steel))
    # lean back against the wall (+z): rotate about the line where the tyres touch the ground
    piv = Vector(S2B((x0, y0, z0)))
    M = Matrix.Translation(piv) @ Matrix.Rotation(math.radians(-lean_deg), 4, 'X') @ Matrix.Translation(-piv)
    for o in obs:
        o.matrix_world = M @ o.matrix_world
    return obs


def tea_glass(name, cS, tea=True):
    """A tulip tea glass (ince belli) on a small saucer: a lathe of 12 sides."""
    prof = [(0.0, 0.0), (0.024, 0.0), (0.026, 0.006), (0.02, 0.03), (0.016, 0.05), (0.021, 0.075), (0.026, 0.1), (0.027, 0.105)]
    seg = 14
    vs, fs = [], []
    for (r, y) in prof:
        for k in range(seg):
            a = 2 * math.pi * k / seg
            vs.append((cS[0] + r * math.cos(a), cS[1] + 0.008 + y, cS[2] + r * math.sin(a)))
    for i in range(len(prof) - 1):
        for k in range(seg):
            a = i * seg + k
            b = i * seg + (k + 1) % seg
            fs.append((a, b, b + seg, a + seg))
    gm = bpy.data.materials.get('tea_glass_r3') or bpy.data.materials.new('tea_glass_r3')
    if not gm.node_tree or 'Glass BSDF' not in gm.node_tree.nodes:
        nt, out = _nodes(gm)
        g = nt.nodes.new('ShaderNodeBsdfGlass')
        g.inputs['Roughness'].default_value = 0.05
        nt.links.new(g.outputs[0], out.inputs['Surface'])
    _mesh_ob(name, vs, fs, gm)
    if tea:
        # the tea left in it, a dark amber
        tvs, tfs = [], []
        for (r, y) in prof[:5]:
            for k in range(seg):
                a = 2 * math.pi * k / seg
                tvs.append((cS[0] + r * 0.9 * math.cos(a), cS[1] + 0.01 + y * 0.9, cS[2] + r * 0.9 * math.sin(a)))
        for i in range(4):
            for k in range(seg):
                a = i * seg + k
                b = i * seg + (k + 1) % seg
                tfs.append((a, b, b + seg, a + seg))
        tfs.append(tuple(range(4 * seg, 5 * seg)))
        _mesh_ob(name + '_tea', tvs, tfs, mat_simple('tea_liquid', '#5A1A08', 0.1))
    torus(name + '_saucer', (cS[0], cS[1] + 0.004, cS[2]), 0.045, 0.006, mat_simple('saucer_r3', '#D9D4C8', 0.35))
    box(name + '_saucer_b', (cS[0], cS[1] + 0.002, cS[2]), (0.08, 0.004, 0.08), mat_simple('saucer_r3', '#D9D4C8', 0.35))


def chair(name, cS, yaw_deg, tip_deg, mat):
    """A kahvehane chair (wooden, rush seat 44 cm high), optionally tipped forward onto the table."""
    obs = []
    sh = 0.44
    for dx in (-0.19, 0.19):
        for dz in (-0.19, 0.19):
            obs.append(box(name + '_leg', (dx, sh / 2, dz), (0.035, sh, 0.035), mat))
    obs.append(box(name + '_seat', (0, sh, 0), (0.42, 0.035, 0.42), mat_simple('rush', '#7A6440', 0.85)))
    for dx in (-0.19, 0.19):
        obs.append(box(name + '_post', (dx, sh + 0.24, 0.19), (0.035, 0.48, 0.035), mat))
    obs.append(box(name + '_rail', (0, sh + 0.42, 0.19), (0.4, 0.07, 0.025), mat))
    obs.append(box(name + '_rail2', (0, sh + 0.24, 0.19), (0.4, 0.04, 0.025), mat))
    # tip about the front legs' feet (local -z edge), then yaw, then place
    M = (Matrix.Translation(S2B(cS)) @ Matrix.Rotation(math.radians(yaw_deg), 4, 'Z')
         @ Matrix.Translation(S2B((0, 0, -0.2))) @ Matrix.Rotation(math.radians(tip_deg), 4, 'X') @ Matrix.Translation(S2B((0, 0, 0.2))))
    for o in obs:
        o.matrix_world = M @ o.matrix_world
    return obs


def washing(name, a, b, sag, items, seed=0):
    """A line with washing pegged on it: items = [(t along, width, length, hex)]."""
    from .build import cable
    rng = random.Random(seed)
    cable(name + '_line', a, b, sag, mat_simple('line', '#8E8A80', 0.7), r=0.004)
    for k, (t, w, L, hx) in enumerate(items):
        p = [a[i] + (b[i] - a[i]) * t for i in range(3)]
        p[1] -= sag * 4 * t * (1 - t)
        m = bpy.data.materials.new('%s_%d' % (name, k))
        nt, out = _nodes(m)
        df = nt.nodes.new('ShaderNodeBsdfPrincipled')
        df.inputs['Base Color'].default_value = (*srgb(hx), 1)
        df.inputs['Roughness'].default_value = 0.95
        tl = nt.nodes.new('ShaderNodeBsdfTranslucent')
        tl.inputs['Color'].default_value = (*srgb(hx), 1)
        mx = nt.nodes.new('ShaderNodeMixShader')
        mx.inputs['Fac'].default_value = 0.3
        nt.links.new(df.outputs[0], mx.inputs[1])
        nt.links.new(tl.outputs[0], mx.inputs[2])
        nt.links.new(mx.outputs[0], out.inputs['Surface'])
        nx_, ny_ = 6, 6
        vs, fs = [], []
        for j in range(ny_ + 1):
            for i in range(nx_ + 1):
                u, v = i / nx_, j / ny_
                x = p[0] - w / 2 + w * u
                y = p[1] - L * v + 0.01 * math.sin(u * 3.1) * v
                z = p[2] + 0.04 * math.sin(u * math.pi * 2 + k) * v + rng.uniform(-0.005, 0.005)
                vs.append((x, y, z))
        for j in range(ny_):
            for i in range(nx_):
                q = j * (nx_ + 1) + i
                fs.append((q, q + 1, q + nx_ + 2, q + nx_ + 1))
        _mesh_ob('%s_%d' % (name, k), vs, fs, m)


def simit_tray(name, cS, tilt_deg, n=(3, 2)):
    """A baker's wooden tray of simit (sesame rings, 14 cm), propped toward the street."""
    wood = mat_simple('tray_wood', '#6A4A30', 0.75)
    m = bpy.data.materials.new('simit')
    nt, out = _nodes(m)
    bs = nt.nodes.new('ShaderNodeBsdfPrincipled')
    tc = nt.nodes.new('ShaderNodeTexCoord')
    vo = nt.nodes.new('ShaderNodeTexVoronoi')
    vo.inputs['Scale'].default_value = 320.0
    nt.links.new(tc.outputs['Object'], vo.inputs['Vector'])
    sm = nt.nodes.new('ShaderNodeMapRange')
    sm.inputs['From Min'].default_value = 0.0
    sm.inputs['From Max'].default_value = 0.25
    nt.links.new(vo.outputs['Distance'], sm.inputs['Value'])
    mx = nt.nodes.new('ShaderNodeMix')
    mx.data_type = 'RGBA'
    nt.links.new(sm.outputs[0], mx.inputs['Factor'])
    mx.inputs['A'].default_value = (*srgb('#D8B67A'), 1)     # sesame
    mx.inputs['B'].default_value = (*srgb('#8E4E22'), 1)     # the crust, dipped in grape molasses
    nt.links.new(mx.outputs['Result'], bs.inputs['Base Color'])
    bs.inputs['Roughness'].default_value = 0.6
    nt.links.new(bs.outputs[0], out.inputs['Surface'])
    tw, td = 0.62, 0.42
    obs = [box(name, (0, 0.012, 0), (tw, 0.024, td), wood)]
    for side in (-1, 1):
        obs.append(box(name + '_rim', (side * tw / 2, 0.035, 0), (0.02, 0.05, td), wood))
    obs.append(box(name + '_rimf', (0, 0.035, -td / 2), (tw, 0.05, 0.02), wood))
    k = 0
    for i in range(n[0]):
        for j in range(n[1]):
            c = (-tw / 2 + (i + 0.5) * tw / n[0] + random.Random(k).uniform(-0.015, 0.015), 0.045,
                 -td / 2 + (j + 0.5) * td / n[1])
            obs.append(torus('%s_simit%d' % (name, k), c, 0.052, 0.019, m, axis='y', segs=(20, 8)))
            k += 1
    M = Matrix.Translation(S2B(cS)) @ Matrix.Rotation(math.radians(tilt_deg), 4, 'X')
    for o in obs:
        o.matrix_world = M @ o.matrix_world
    return obs


def figure(name, cS, mat):
    """The baker's silhouette behind the frosted pane: head, shoulders, a body bent to the table."""
    obs = []
    x, y, z = cS
    bm_ = bpy.data.meshes
    for (cx, cy, rx, ry) in ((0.0, 1.62, 0.1, 0.12), (0.05, 1.25, 0.22, 0.3), (0.02, 0.75, 0.18, 0.35)):
        bm = bmesh.new()
        bmesh.ops.create_uvsphere(bm, u_segments=12, v_segments=8, radius=1.0)
        bmesh.ops.scale(bm, vec=Vector((rx, 0.12, ry)), verts=bm.verts)
        me = bm_.new(name)
        bm.to_mesh(me)
        bm.free()
        o = _link(bpy.data.objects.new(name, me))
        o.location = S2B((x + cx, y + cy, z))
        o.rotation_euler = (0, math.radians(-8), 0)
        me.materials.append(mat)
        obs.append(o)
    # an arm reaching forward
    obs.append(tube(name + '_arm', (x + 0.15, y + 1.38, z), (x + 0.55, y + 1.05, z - 0.1), 0.06, mat))
    return obs


def mercury(name, wall_S, out_m=0.95, watts=1500.0, nits=260.0):
    """The town's electric light (2004): a cobra-head mercury fitting on a galvanised wall arm, its cable
    along the arm; a cold blue-green pool straight down."""
    galv = mat_simple('galv', '#7C807E', 0.45, 0.8)
    x, y, z = wall_S
    tip = (x, y + 0.18, z - out_m)
    tube(name + '_arm', (x, y, z), (x, y + 0.12, z - out_m * 0.7), 0.025, galv)
    tube(name + '_arm2', (x, y + 0.12, z - out_m * 0.7), tip, 0.025, galv)
    tube(name + '_brace', (x, y - 0.45, z), (x, y + 0.08, z - out_m * 0.55), 0.015, galv)
    box(name + '_plate', (x, y - 0.18, z + 0.01), (0.14, 0.7, 0.02), galv)
    # the head: a flattened shell, the lens underneath
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=16, v_segments=8, radius=1.0)
    bmesh.ops.scale(bm, vec=Vector((0.17, 0.32, 0.1)), verts=bm.verts)
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if v.co.z < -0.02], context='VERTS')
    me = bpy.data.meshes.new(name + '_head')
    bm.to_mesh(me)
    bm.free()
    hd = _link(bpy.data.objects.new(name + '_head', me))
    hd.location = S2B((tip[0], tip[1] - 0.02, tip[2] - 0.18))
    me.materials.append(mat_simple('merc_shell', '#8E9290', 0.5, 0.6))
    hd.visible_shadow = False
    lens = box(name + '_lens', (tip[0], tip[1] - 0.04, tip[2] - 0.18), (0.26, 0.012, 0.46), mat_emit('merc_lens', '#DDEEEA', nits))
    lens.visible_shadow = False
    ld = bpy.data.lights.new(name, 'SPOT')
    ld.energy = watts
    ld.color = srgb('#CFE6E2')
    ld.spot_size = math.radians(125)
    ld.spot_blend = 0.6
    ld.shadow_soft_size = 0.12
    lo = _link(bpy.data.objects.new(name, ld))
    lo.location = S2B((tip[0], tip[1] - 0.08, tip[2] - 0.18))
    lo.rotation_euler = (0, 0, 0)         # points down (-Z)
    return lo, lens


def mercury_pole(name, base_S, height=7.6, arm_y=5.9, arm_len=1.15, watts=9000.0, nits=260.0, arm_dir=(-1.0, 0.0)):
    """The town's electric light of 2004: a tapered concrete pole carrying the wires, a galvanised bracket
    reaching over the pavement toward -x, a cobra-head mercury fitting; a cold blue-green pool straight down."""
    x, y, z = base_S
    conc = mat_plaster('pole_concrete', '#8E8B84', stain='#5E5A52', scale=4.0)
    n = 6
    for i in range(n):
        h0, h1 = height * i / n, height * (i + 1) / n
        w = 0.21 - 0.07 * (i + 0.5) / n
        box('%s_pole%d' % (name, i), (x, y + (h0 + h1) / 2, z), (w, h1 - h0 + 0.002, w), conc)
    galv = mat_simple('galv', '#7C807E', 0.45, 0.8)
    ux, uz = arm_dir
    def P(t, dy):
        return (x + ux * t, y + arm_y + dy, z + uz * t)
    tip = P(arm_len, 0.22)
    tube(name + '_arm', P(0.1, 0.0), P(arm_len * 0.6, 0.18), 0.024, galv)
    tube(name + '_arm2', P(arm_len * 0.6, 0.18), tip, 0.024, galv)
    tube(name + '_brace', P(0.1, -0.45), P(arm_len * 0.5, 0.14), 0.014, galv)
    for k, dy in enumerate((0.05, -0.5)):
        box('%s_band%d' % (name, k), (x, y + arm_y + dy, z), (0.2, 0.05, 0.2), galv)
    # cross-arm with the insulators at the top
    box(name + '_xarm', (x, y + height - 0.25, z), (0.9, 0.08, 0.08), galv)
    ins = mat_simple('insulator', '#D8D4CC', 0.3)
    for dx in (-0.38, 0.0, 0.38):
        box('%s_ins%.0f' % (name, dx * 100), (x + dx, y + height - 0.16, z), (0.05, 0.1, 0.05), ins)
    along_x = abs(ux) > abs(uz)
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=16, v_segments=8, radius=1.0)
    bmesh.ops.scale(bm, vec=Vector((0.32, 0.16, 0.1) if along_x else (0.16, 0.32, 0.1)), verts=bm.verts)
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if v.co.z < -0.02], context='VERTS')
    me = bpy.data.meshes.new(name + '_head')
    bm.to_mesh(me)
    bm.free()
    hd = _link(bpy.data.objects.new(name + '_head', me))
    hx, hz = tip[0] + ux * 0.22, tip[2] + uz * 0.22
    hd.location = S2B((hx, tip[1] - 0.02, hz))
    me.materials.append(mat_simple('merc_shell', '#8E9290', 0.5, 0.6))
    hd.visible_shadow = False
    lens = box(name + '_lens', (hx, tip[1] - 0.04, hz), (0.44, 0.012, 0.24) if along_x else (0.24, 0.012, 0.44),
               mat_emit('merc_lens', '#DDEEEA', nits))
    lens.visible_shadow = False
    ld = bpy.data.lights.new(name, 'SPOT')
    ld.energy = watts
    ld.color = srgb('#CFE6E2')
    ld.spot_size = math.radians(130)
    ld.spot_blend = 0.7
    ld.shadow_soft_size = 0.12
    lo = _link(bpy.data.objects.new(name, ld))
    lo.location = S2B((hx, tip[1] - 0.08, hz))
    top = (x, y + height - 0.1, z)
    return lo, lens, top
