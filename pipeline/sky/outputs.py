"""What the rest of the pipeline takes from the sky tool.

- write_hdr(): Radiance RGBE .hdr writer (Blender, Unreal and every image tool read it).
- blender_world_image(): an equirectangular world texture laid out for Blender's Environment
  Texture node, rotated so that the game camera's forward axis (scene +Z = Blender +Y) faces a
  given compass azimuth. Values are nits (cd/m2); in Blender, a world Background of strength 1
  with this image gives that radiance in W/sr/m2-units that Cycles treats like nits.
- blender_world_setup(): builds the node tree inside Blender (call it from bpy).
- engine_star_table(): the brightest N stars/planets of a moment as direction (ENU and scene
  space), magnitude, colour - what the engine side can draw as sprites on a far, DOF-free layer.
"""
import json
import math

import numpy as np

from . import catalog, ephem, render

LUM = np.array([0.2126, 0.7152, 0.0722])


def write_hdr(path, rgb):
    """Write float RGB (H, W, 3) as an uncompressed Radiance .hdr (flat RGBE scanlines)."""
    rgb = np.maximum(np.asarray(rgb, dtype=np.float64), 0.0)
    h, w, _ = rgb.shape
    mx = rgb.max(axis=-1)
    e = np.zeros(mx.shape, dtype=np.int32)
    nz = mx > 1e-32
    mant, ex = np.frexp(mx[nz])
    e[nz] = ex
    scale = np.zeros(mx.shape)
    scale[nz] = mant * 256.0 / mx[nz]
    out = np.zeros((h, w, 4), dtype=np.uint8)
    out[..., :3] = np.clip(rgb * scale[..., None], 0, 255).astype(np.uint8)
    out[..., 3] = np.where(nz, e + 128, 0).astype(np.uint8)
    with open(path, 'wb') as f:
        f.write(b'#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n')
        f.write(('-Y %d +X %d\n' % (h, w)).encode('ascii'))
        f.write(out.tobytes())


def read_hdr(path):
    """Reader for the flat files write_hdr makes (for tests)."""
    with open(path, 'rb') as f:
        data = f.read()
    i = data.index(b'\n\n') + 2
    j = data.index(b'\n', i)
    parts = data[i:j].split()
    h, w = int(parts[1]), int(parts[3])
    px = np.frombuffer(data[j + 1:], dtype=np.uint8).reshape(h, w, 4).astype(np.float64)
    f = np.where(px[..., 3] > 0, np.ldexp(1.0, px[..., 3].astype(np.int32) - 136), 0.0)
    return px[..., :3] * f[..., None]


class BlenderEquirect(render.Equirect):
    """Equirect in Blender's Environment Texture layout: column u = 0.5 - atan2(y, x) / 2pi of the
    Blender world direction. With the game camera facing compass azimuth A0 along Blender +Y (scene
    +Z) and scene +X = Blender +X to the right: u = 0.25 + (A - A0) / 360 (mod 1)."""

    def __init__(self, width, facing_azimuth):
        render.Equirect.__init__(self, width)
        self.a0 = float(facing_azimuth)

    def pixel_dirs(self, rows=None, dx=0.0, dy=0.0):
        r0, r1 = rows if rows else (0, self.h)
        j = np.arange(self.w) + 0.5 + dx
        i = np.arange(r0, r1) + 0.5 + dy
        az = (self.a0 + (j / self.w - 0.25) * 360.0) % 360.0
        alt = 90.0 - i / self.h * 180.0
        alt, az = np.meshgrid(alt, az, indexing='ij')
        return ephem.horizontal_to_enu(alt, az)

    def project(self, v):
        alt, az = ephem.enu_to_horizontal(v)
        u = (0.25 + (az - self.a0) / 360.0) % 1.0
        return u * self.w - 0.5, (90.0 - alt) / 180.0 * self.h - 0.5, np.ones_like(u, dtype=bool)


def blender_world_image(state, facing_azimuth, width=4096, path_hdr=None, path_npy=None, star_sigma_deg=0.02):
    """Render the moment for Blender; writes .hdr (and .npy) in nits. Stars get an angular size of
    `star_sigma_deg` so that the texture filter does not lose them."""
    proj = BlenderEquirect(width, facing_azimuth)
    res = render.render(state, proj, star_sigma_deg=star_sigma_deg)
    if path_hdr:
        write_hdr(path_hdr, res['linear'])
    if path_npy:
        np.save(path_npy, res['linear'])
    return res


def blender_world_setup(bpy, hdr_path, strength=1.0, camera_only=False, name='sky_true'):
    """Inside Blender: a world that shows the true sky. camera_only=True keeps the sky out of the
    lighting (the scene's own lights stay authoritative; ART_DIRECTION keys are set by hand)."""
    w = bpy.data.worlds.new(name)
    w.use_nodes = True
    nt = w.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = nt.nodes.new('ShaderNodeOutputWorld')
    env = nt.nodes.new('ShaderNodeTexEnvironment')
    env.image = bpy.data.images.load(hdr_path, check_existing=True)
    env.interpolation = 'Cubic'
    bg = nt.nodes.new('ShaderNodeBackground')
    bg.inputs['Strength'].default_value = strength
    nt.links.new(env.outputs['Color'], bg.inputs['Color'])
    if camera_only:
        lp = nt.nodes.new('ShaderNodeLightPath')
        dark = nt.nodes.new('ShaderNodeBackground')
        dark.inputs['Strength'].default_value = 0.0
        mix = nt.nodes.new('ShaderNodeMixShader')
        nt.links.new(lp.outputs['Is Camera Ray'], mix.inputs['Fac'])
        nt.links.new(dark.outputs['Background'], mix.inputs[1])
        nt.links.new(bg.outputs['Background'], mix.inputs[2])
        nt.links.new(mix.outputs['Shader'], out.inputs['Surface'])
    else:
        nt.links.new(bg.outputs['Background'], out.inputs['Surface'])
    return w


def enu_to_scene(v, facing_azimuth):
    """ENU -> scene space S (TECH_SPEC 3: +X right, +Y up, +Z into the screen) for a camera whose
    forward (+Z) faces compass azimuth A0."""
    v = np.asarray(v, dtype=float)
    a = math.radians(facing_azimuth)
    fwd = np.array([math.sin(a), math.cos(a), 0.0])
    right = np.array([math.cos(a), -math.sin(a), 0.0])
    return np.stack([v @ right, v[..., 2], v @ fwd], axis=-1)


def engine_star_table(state, n=300, facing_azimuth=180.0, min_alt=-2.0):
    """The n brightest point sources above min_alt that the chosen eye can see, sorted by observed
    magnitude. Each: name, kind, alt, az, enu, scene (unit vectors), mag (catalogue), mag_obs (after
    extinction), lux, color (linear sRGB, Y = 1), visibility 0..1."""
    st = state.stars()
    idx = np.nonzero((st['alt'] > min_alt) & (st['vis'] > 0.05))[0]
    idx = idx[np.argsort(st['mag_obs'][idx])][:n]
    sc = enu_to_scene(st['dir'][idx], facing_azimuth)
    cat = catalog.load()
    out = []
    for k, i in enumerate(idx):
        nm = state.star_name(i)
        out.append(dict(name=nm, hr=int(cat.hr[i]) if i < len(cat) else None, kind=st['kinds'][i],
                        alt=round(float(st['alt'][i]), 3), az=round(float(st['az'][i]), 3),
                        enu=[round(float(x), 6) for x in st['dir'][i]], scene=[round(float(x), 6) for x in sc[k]],
                        mag=round(float(st['mag'][i]), 2), mag_obs=round(float(st['mag_obs'][i]), 2),
                        lux=float('%.4g' % catalog.magnitude_to_lux(st['mag_obs'][i])),
                        color=[round(float(x), 4) for x in st['color'][i]], visibility=round(float(st['vis'][i]), 3)))
    return out


def save_engine_table(path, state, n=300, facing_azimuth=180.0):
    data = dict(utc=state.m.utc.isoformat(), lat=state.obs.lat, lon=state.obs.lon, facing_azimuth=facing_azimuth,
                note='directions: ENU (x east, y north, z up) and scene S (+X right, +Y up, +Z into the screen) '
                     'for a camera facing facing_azimuth; Unreal = 100*(x, -z, y) for positions, use the unit '
                     'vector times the far-layer radius',
                moon=dict(alt=state.moon['alt'], az=state.moon['az'], illuminated=state.moon['illuminated'],
                          bright_limb_from_zenith=state.moon['bright_limb_from_zenith'],
                          semidiameter_deg=state.moon['semidiameter'],
                          scene=[float(x) for x in enu_to_scene(state.moon['enu'], facing_azimuth)]),
                sun=dict(alt=state.sun['alt'], az=state.sun['az']),
                stars=engine_star_table(state, n, facing_azimuth))
    with open(path, 'w', encoding='utf-8') as f:
        json.dump(data, f, ensure_ascii=False, indent=0)
    return data
