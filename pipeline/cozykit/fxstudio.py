"""Previews of the rework's effects and props (cozykit/fxprops.py), rendered from the EXPORTED .glb (re-imported into
an empty Blender scene), so each picture is also a round trip of what ships.

  preview(aid, set, out_root)   -> previews/assets/<set>/<aid>.jpg (512 x 512); the slash arc also gets
                                   <aid>.tints.jpg: the five staff levels' tints side by side
  sheet(ids, out_root)          -> previews/assets/combatfx_props_sheet.jpg: every preview on one sheet

The look: the asset ALONE at a three-quarter view (35 degrees round from its front, 16 degrees up) against a neutral
dark-dusk sky (deep blue-violet over a dusky horizon), a dark floor under it (it stands on the floor when it stands;
a thing that floats or hangs has the floor below it, so its light has something to fall on), a low warm key from the
front left, a cool fill from the right, a rim from behind. Cycles on 2 threads (the machine is shared). The render is
written linear (EXR); where the asset has an emit_* slot a bloom is added to the linear light in numpy (the compositor's
Glare wants a GPU here), standing for the game's own bloom so that light reads as light; then Blender's AgX view
transform makes the picture (Image.save_render). A light socket becomes a point light unless the asset carries its own
emissive light (the ground lamp's flame lights its cage).
"""
import json
import math
import os

import bpy
from mathutils import Vector

from . import glb as glbmod
from . import paths

RES = 512
SAMPLES = 64
AZIMUTH = 35.0
ELEVATION = 16.0
FOV = 30.0
# per asset (azimuth, elevation): what faces the camera in the game (the slash, the wave, the projectiles that fly
# flat to it) is seen nearly as the game's camera sees it; the ring that lies on the floor from higher up
VIEWS = {'pk_fx_slash_arc': (12.0, 6.0), 'pk_fx_sun_crescent': (18.0, 6.0), 'pk_fx_feather': (14.0, 12.0),
         'pk_fx_spanner': (14.0, 10.0), 'pk_fx_saw_wheel': (16.0, 8.0), 'pk_fx_shock_ring': (28.0, 30.0)}


def _reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def _settings():
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = SAMPLES
    sc.cycles.use_adaptive_sampling = True
    sc.cycles.adaptive_threshold = 0.02
    sc.cycles.use_denoising = True
    sc.cycles.max_bounces = 6
    sc.cycles.diffuse_bounces = 3
    sc.cycles.glossy_bounces = 3
    sc.cycles.sample_clamp_indirect = 8.0
    sc.render.threads_mode = 'FIXED'
    sc.render.threads = 2
    sc.render.resolution_x = sc.render.resolution_y = RES
    sc.render.resolution_percentage = 100
    sc.render.film_transparent = False
    sc.render.image_settings.file_format = 'OPEN_EXR'
    sc.render.image_settings.color_depth = '32'
    sc.view_settings.view_transform = 'AgX'
    sc.view_settings.look = 'AgX - Medium High Contrast'
    sc.view_settings.exposure = 0.35


def _bloom(rgb, strength=0.55, threshold=0.9, knee=0.6):
    """A soft-threshold bloom on linear light: what burns above the threshold spreads at three radii."""
    import numpy as np
    from scipy.ndimage import gaussian_filter
    lum = rgb @ np.array([0.2126, 0.7152, 0.0722], np.float32)
    w = np.clip((lum - threshold) / knee, 0.0, 1.0) ** 2
    bright = rgb * w[..., None]
    k = RES / 512.0
    glow = np.zeros_like(rgb)
    for sigma, weight in ((2.5, 0.45), (7.0, 0.35), (18.0, 0.20)):
        glow += weight * np.stack([gaussian_filter(bright[..., c], sigma * k) for c in range(3)], -1)
    return rgb + strength * glow


def _develop(exr, png, glare):
    """The linear render -> (bloom) -> the scene's view transform -> PNG."""
    import numpy as np
    im = bpy.data.images.load(exr, check_existing=False)
    w, h = im.size
    px = np.empty(w * h * 4, np.float32)
    im.pixels.foreach_get(px)
    px = px.reshape(h, w, 4)
    rgb = px[..., :3]
    if glare:
        rgb = _bloom(rgb)
    out = bpy.data.images.new('developed', w, h, float_buffer=True)
    out.pixels.foreach_set(np.concatenate([rgb, np.ones((h, w, 1), np.float32)], -1).ravel())
    sc = bpy.context.scene
    sc.render.image_settings.file_format = 'PNG'
    sc.render.image_settings.color_depth = '8'
    out.save_render(png, scene=sc)
    bpy.data.images.remove(im)
    bpy.data.images.remove(out)


def _world():
    w = bpy.data.worlds.new('dusk')
    bpy.context.scene.world = w
    nt = w.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = nt.nodes.new('ShaderNodeOutputWorld')
    tc = nt.nodes.new('ShaderNodeTexCoord')
    sep = nt.nodes.new('ShaderNodeSeparateXYZ')
    nt.links.new(tc.outputs['Window'], sep.inputs[0])
    ramp = nt.nodes.new('ShaderNodeValToRGB')
    nt.links.new(sep.outputs['Y'], ramp.inputs[0])
    ramp.color_ramp.elements[0].position = 0.25
    ramp.color_ramp.elements[0].color = (0.034, 0.027, 0.034, 1)       # the dusky horizon
    ramp.color_ramp.elements[1].position = 1.0
    ramp.color_ramp.elements[1].color = (0.009, 0.011, 0.024, 1)       # deep blue-violet above
    bg = nt.nodes.new('ShaderNodeBackground')
    nt.links.new(ramp.outputs['Color'], bg.inputs['Color'])
    am = nt.nodes.new('ShaderNodeBackground')
    am.inputs['Color'].default_value = (0.10, 0.11, 0.18, 1)
    am.inputs['Strength'].default_value = 0.30
    lp = nt.nodes.new('ShaderNodeLightPath')
    mix = nt.nodes.new('ShaderNodeMixShader')
    nt.links.new(lp.outputs['Is Camera Ray'], mix.inputs['Fac'])
    nt.links.new(am.outputs['Background'], mix.inputs[1])
    nt.links.new(bg.outputs['Background'], mix.inputs[2])
    nt.links.new(mix.outputs['Shader'], out.inputs['Surface'])


def _light(kind, name, loc, target, color, energy, size=1.0, angle=3.0):
    ld = bpy.data.lights.new(name, kind)
    ld.energy = energy
    ld.color = color
    if kind == 'AREA':
        ld.size = size
    elif kind == 'SUN':
        ld.angle = math.radians(angle)
    elif kind == 'POINT':
        ld.shadow_soft_size = size
    ob = bpy.data.objects.new(name, ld)
    ob.location = loc
    if target is not None:
        ob.rotation_euler = (Vector(target) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler()
    if kind == 'AREA':
        ob.visible_camera = False
    bpy.context.scene.collection.objects.link(ob)
    return ob


def _floor(z):
    me = bpy.data.meshes.new('floor')
    s = 60.0
    me.from_pydata([(-s, -s, z), (s, -s, z), (s, s, z), (-s, s, z)], [], [(0, 1, 2, 3)])
    ob = bpy.data.objects.new('floor', me)
    m = bpy.data.materials.new('floor')
    bs = m.node_tree.nodes['Principled BSDF']
    bs.inputs['Base Color'].default_value = (0.040, 0.036, 0.034, 1)
    bs.inputs['Roughness'].default_value = 0.85
    me.materials.append(m)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def _import(glb_path):
    before = set(bpy.context.scene.objects)
    bpy.ops.import_scene.gltf(filepath=glb_path)
    obs = [o for o in bpy.context.scene.objects if o not in before and o.type == 'MESH']
    if len(obs) != 1:
        raise RuntimeError('re-import of %s gave %d mesh objects' % (glb_path, len(obs)))
    return obs[0]


def _bounds(obs):
    pts = [o.matrix_world @ Vector(c) for o in obs for c in o.bound_box]
    lo = Vector([min(p[i] for p in pts) for i in range(3)])
    hi = Vector([max(p[i] for p in pts) for i in range(3)])
    return lo, hi


def _camera(lo, hi, azimuth=AZIMUTH, elevation=ELEVATION, margin=0.10):
    """A camera looking at the bounds from the front (-Y) turned `azimuth` toward +X and raised `elevation`, at the
    distance where every corner of the bounds fits inside the frame less `margin`."""
    az, el = math.radians(azimuth), math.radians(elevation)
    d = Vector((math.sin(az) * math.cos(el), -math.cos(az) * math.cos(el), math.sin(el)))     # target -> camera
    fwd = -d
    right = fwd.cross(Vector((0, 0, 1))).normalized()
    up = right.cross(fwd).normalized()
    c = (lo + hi) / 2
    t = math.tan(math.radians(FOV) / 2) * (1.0 - margin)
    corners = [Vector((x, y, z)) for x in (lo.x, hi.x) for y in (lo.y, hi.y) for z in (lo.z, hi.z)]
    # centre the corners' projection: pan the target in the camera plane
    rs = [(p - c).dot(right) for p in corners]
    us = [(p - c).dot(up) for p in corners]
    c = c + right * (max(rs) + min(rs)) / 2 + up * (max(us) + min(us)) / 2
    dist = 0.1
    for p in corners:
        q = p - c
        f = q.dot(fwd)
        dist = max(dist, -f + abs(q.dot(right)) / t, -f + abs(q.dot(up)) / t)
    cd = bpy.data.cameras.new('cam')
    cd.sensor_fit = 'VERTICAL'
    cd.lens_unit = 'FOV'
    cd.angle_y = math.radians(FOV)
    cd.clip_start = 0.01
    cd.clip_end = 500
    cam = bpy.data.objects.new('cam', cd)
    bpy.context.scene.collection.objects.link(cam)
    cam.location = c + d * dist
    cam.rotation_euler = fwd.to_track_quat('-Z', 'Y').to_euler()
    bpy.context.scene.camera = cam
    return cam, c, dist


def _rig(lo, hi, centre, dist):
    s = max((hi - lo).length, 0.3)
    _light('SUN', 'key', (0, 0, 0), None, (1.0, 0.70, 0.46), 2.4, angle=4.0)
    key = bpy.data.objects['key']
    key.rotation_euler = (-Vector((-0.62, -0.55, 0.36)).normalized()).to_track_quat('-Z', 'Y').to_euler()
    _light('AREA', 'fill', centre + Vector((2.2 * s, -1.6 * s, 0.6 * s)), centre, (0.55, 0.64, 1.0), 45.0 * s * s, size=2.0 * s)
    _light('AREA', 'rim', centre + Vector((-1.2 * s, 2.4 * s, 1.6 * s)), centre, (1.0, 0.86, 0.72), 70.0 * s * s, size=1.5 * s)


def _label(png, jpg, text, standin):
    from PIL import Image, ImageDraw, ImageFont
    im = Image.open(png).convert('RGB')
    d = ImageDraw.Draw(im)
    try:
        font = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', 12)
        bold = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', 12)
    except OSError:
        font = bold = ImageFont.load_default()
    h = 21
    d.rectangle([0, RES - h, RES, RES], fill=(22, 20, 27))
    d.text((7, RES - h + 4), text, fill=(232, 222, 204), font=font)
    if standin:
        d.rectangle([RES - 92, 6, RES - 6, 24], fill=(70, 52, 34))
        d.text((RES - 86, 9), 'STAND-IN', fill=(240, 214, 160), font=bold)
    os.makedirs(os.path.dirname(jpg), exist_ok=True)
    im.save(jpg, 'JPEG', quality=90, optimize=True)


def _render(png, glare):
    exr = png[:-4] + '.exr'
    bpy.context.scene.render.filepath = exr
    bpy.ops.render.render(write_still=True)
    _develop(exr, png, glare)
    os.remove(exr)


def _floor_gap(sc, lo, hi):
    """How far below the asset's lowest point the floor lies: 0 for what stands (origin 'ground') and for the saw that
    rolls on it; a little for what floats or hangs."""
    if sc.get('origin') == 'ground' or sc.get('roll_radius'):
        return 0.0
    return 0.10 * max(hi.z - lo.z, hi.x - lo.x) + 0.08


def preview(aid, set_name, out_root=None):
    mdir = paths.mesh_dir(set_name, out_root)
    glb_path = os.path.join(mdir, aid + '.glb')
    with open(os.path.join(mdir, aid + '.asset.json'), encoding='utf-8') as f:
        sc = json.load(f)
    glows = any(m.startswith('emit_') for m in sc['materials'])
    _reset()
    _settings()
    _world()
    ob = _import(glb_path)
    lo, hi = _bounds([ob])
    _floor(lo.z - _floor_gap(sc, lo, hi))
    az, el = VIEWS.get(aid, (AZIMUTH, ELEVATION))
    cam, centre, dist = _camera(lo, hi, az, el)
    _rig(lo, hi, centre, dist)
    if not glows:
        for name, sk in sorted((sc.get('sockets') or {}).items()):
            if name.split('_', 1)[0] == 'light':
                p = sk['pos']
                col = sk.get('color', '#ffb060')
                rgb = tuple(int(col[i:i + 2], 16) / 255.0 for i in (1, 3, 5))
                _light('POINT', name, (p[0], p[2], p[1]), None, rgb, 2.2 * float(sk.get('cd', 10)), size=0.025)
    png = os.path.join(paths.cache_dir('render'), '%s_%d.png' % (aid, os.getpid()))
    _render(png, glows)
    sz = sc['size']
    text = '%s  %.2f x %.2f x %.2f m  %d tris  %.0f KB  %s' % (aid, sz[0], sz[1], sz[2], sc['triangles'],
                                                            sc['fileBytes'] / 1024.0, '+'.join(sc['materials']))
    pdir = paths.preview_dir(set_name, out_root)
    jpg = os.path.join(pdir, aid + '.jpg')
    _label(png, jpg, text, sc.get('standin'))
    os.remove(png)
    outs = [jpg]
    if sc.get('tints'):
        outs.append(_tints(aid, glb_path, sc, pdir))
    return outs


def _tints(aid, glb_path, sc, pdir):
    """The slash at each staff level: the same file with its emit slot's factor set to the level's tint (what the
    shell's EmissiveFactor does), five copies side by side, seen from the front."""
    from .fxprops import lin
    g = glbmod.read_glb(glb_path)
    _reset()
    _settings()
    _world()
    obs = []
    levels = sorted(sc['tints'])
    for k, lvl in enumerate(levels):
        js = json.loads(json.dumps(g.json))
        for m in js['materials']:
            if m['name'].startswith('emit_'):
                m['emissiveFactor'] = lin(sc['tints'][lvl])
        tmp = os.path.join(paths.cache_dir('render'), '%s_tint%s_%d.glb' % (aid, lvl, os.getpid()))
        with open(tmp, 'wb') as f:
            f.write(glbmod.pack_glb(js, g.bin))
        ob = _import(tmp)
        os.remove(tmp)
        ob.location.x += (k - 2) * 0.62 - 1.575
        obs.append(ob)
    bpy.context.view_layer.update()
    lo, hi = _bounds(obs)
    _floor(lo.z - 0.25)
    cam, centre, dist = _camera(lo, hi, azimuth=0.0, elevation=6.0, margin=0.06)
    _rig(lo, hi, centre, dist)
    png = os.path.join(paths.cache_dir('render'), '%s_tints_%d.png' % (aid, os.getpid()))
    _render(png, True)
    jpg = os.path.join(pdir, aid + '.tints.jpg')
    _label(png, jpg, '%s  staff levels 1-5: copper, amber, gold, pale gold, sun-white (EmissiveFactor)' % aid, False)
    os.remove(png)
    return jpg


def sheet(ids, out_root=None, cols=6, cell=300):
    """Every preview of the two sets on one sheet (combatfx first, then props; the slash's tints after the slash)."""
    from PIL import Image, ImageDraw, ImageFont
    from .fxprops import RECIPES
    files = []
    for aid in ids:
        pdir = paths.preview_dir(RECIPES[aid]['set'], out_root)
        for suffix in ('.jpg', '.tints.jpg'):
            p = os.path.join(pdir, aid + suffix)
            if os.path.exists(p):
                files.append((RECIPES[aid]['set'], p))
    files.sort(key=lambda f: (0 if f[0] == 'combatfx' else 1))
    rows = (len(files) + cols - 1) // cols
    head = 36
    out = Image.new('RGB', (cols * cell, head + rows * cell), (24, 22, 29))
    d = ImageDraw.Draw(out)
    try:
        font = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', 16)
    except OSError:
        font = ImageFont.load_default()
    n_fx = sum(1 for aid in ids if RECIPES[aid]['set'] == 'combatfx')
    d.text((10, 9), 'Savaş efektleri ve eşyalar / combat effects (%d, the slash also at the five staff levels) and props '
                    '(%d): cozykit/fxprops.py, rendered from the exported GLB' % (n_fx, len(ids) - n_fx),
           fill=(236, 226, 208), font=font)
    for i, (_, p) in enumerate(files):
        im = Image.open(p).convert('RGB').resize((cell, cell), Image.LANCZOS)
        out.paste(im, ((i % cols) * cell, head + (i // cols) * cell))
    path = os.path.join(paths.out_root(out_root), 'previews', 'assets', 'combatfx_props_sheet.jpg')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    out.save(path, 'JPEG', quality=86, optimize=True)
    return path
