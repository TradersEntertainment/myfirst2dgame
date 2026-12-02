"""Neutral studio previews, rendered from the EXPORTED .glb (re-imported into an empty scene), so
every preview is also a round-trip check of what ships.

  preview(spec, out_root)        -> previews/assets/<set>/<id>.jpg   (512 x 512, front view)
                                    + <id>.night.jpg for assets with an emit_* slot or a light socket
  contact_sheet(set, out_root)   -> previews/assets/<set>/_sheet.jpg

Rig: warm key (sun, front-left, high), cool fill (right), rim (back-right), soft grey ambient,
floor with a faint 0.25 m checker, and a 1.25 m mannequin (Lale's height) at the left edge for
true scale. Camera on the game camera's side (-Y in Blender, the asset's front), 12 degrees up,
framed on the asset. The camera is 12 degrees up so tops read. Light sockets become real point lights using the TECH_SPEC 7 scale
(sun 10 lux <-> key strength STUDIO_SUN; cd -> watts via cd_to_watts).
The look specialist owns moods and scenes (cozykit/look.py); this rig stays neutral on purpose.
"""
import json
import math
import os

import bpy
from mathutils import Vector

from . import paths, vocab

STUDIO_SUN = 3.2          # Blender sun strength that stands for TECH_SPEC 7's 10 lux noon
RES = 512
SAMPLES = 32
LALE_H = 1.25


def cd_to_watts(cd, sun_strength=STUDIO_SUN, sun_lux=10.0):
    """Point light power (Blender W) for an intensity in candela, keeping TECH_SPEC 7's ratio of
    local lights to a sun of `sun_lux` rendered with strength `sun_strength`."""
    return 4.0 * math.pi * cd * (sun_strength / sun_lux)


def _render_settings(night=False):
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = SAMPLES
    sc.cycles.use_adaptive_sampling = True
    sc.cycles.adaptive_threshold = 0.03
    sc.cycles.use_denoising = True
    sc.cycles.max_bounces = 6
    sc.cycles.diffuse_bounces = 3
    sc.cycles.glossy_bounces = 2
    sc.cycles.transparent_max_bounces = 40
    sc.cycles.sample_clamp_indirect = 5.0
    sc.render.threads_mode = 'FIXED'
    sc.render.threads = 2
    sc.render.resolution_x = sc.render.resolution_y = RES
    sc.render.resolution_percentage = 100
    sc.render.image_settings.file_format = 'PNG'
    sc.view_settings.view_transform = 'AgX'
    sc.view_settings.look = 'AgX - Medium High Contrast'
    sc.view_settings.exposure = 0.9 if night else 0.0


def _world(bg_top, bg_bottom, amb, amb_strength):
    w = bpy.data.worlds.new('studio')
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
    ramp.color_ramp.elements[0].color = (*bg_bottom, 1)
    ramp.color_ramp.elements[1].color = (*bg_top, 1)
    bg = nt.nodes.new('ShaderNodeBackground')
    nt.links.new(ramp.outputs['Color'], bg.inputs['Color'])
    am = nt.nodes.new('ShaderNodeBackground')
    am.inputs['Color'].default_value = (*amb, 1)
    am.inputs['Strength'].default_value = amb_strength
    lp = nt.nodes.new('ShaderNodeLightPath')
    mix = nt.nodes.new('ShaderNodeMixShader')
    nt.links.new(lp.outputs['Is Camera Ray'], mix.inputs['Fac'])
    nt.links.new(am.outputs['Background'], mix.inputs[1])
    nt.links.new(bg.outputs['Background'], mix.inputs[2])
    nt.links.new(mix.outputs['Shader'], out.inputs['Surface'])


def _sun(direction, color, strength, angle=4.0):
    ld = bpy.data.lights.new('key', 'SUN')
    ld.energy = strength
    ld.color = color
    ld.angle = math.radians(angle)
    ob = bpy.data.objects.new('key', ld)
    bpy.context.scene.collection.objects.link(ob)
    ob.rotation_euler = (-Vector(direction).normalized()).to_track_quat('-Z', 'Y').to_euler()
    return ob


def _area(name, loc, target, size, color, power):
    ld = bpy.data.lights.new(name, 'AREA')
    ld.energy = power
    ld.color = color
    ld.size = size
    ob = bpy.data.objects.new(name, ld)
    ob.location = loc
    ob.rotation_euler = (Vector(target) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler()
    ob.visible_camera = False
    bpy.context.scene.collection.objects.link(ob)
    return ob


def _point(name, loc, color, watts, radius=0.03):
    ld = bpy.data.lights.new(name, 'POINT')
    ld.energy = watts
    ld.color = color
    ld.shadow_soft_size = radius
    ob = bpy.data.objects.new(name, ld)
    ob.location = loc
    bpy.context.scene.collection.objects.link(ob)
    return ob


def _flat_mat(name, color, rough=0.9, checker=None):
    m = bpy.data.materials.new(name)
    nt = m.node_tree
    bs = nt.nodes['Principled BSDF']
    bs.inputs['Roughness'].default_value = rough
    if checker:
        ck = nt.nodes.new('ShaderNodeTexChecker')
        tc = nt.nodes.new('ShaderNodeTexCoord')
        nt.links.new(tc.outputs['Object'], ck.inputs['Vector'])
        ck.inputs['Scale'].default_value = checker
        ck.inputs['Color1'].default_value = (*color, 1)
        ck.inputs['Color2'].default_value = (*[c * 0.93 for c in color], 1)
        nt.links.new(ck.outputs['Color'], bs.inputs['Base Color'])
    else:
        bs.inputs['Base Color'].default_value = (*color, 1)
    return m


def _mannequin(x, y, mat):
    """A neutral 1.25 m figure (Lale's height): legs, poncho-like body, big head, hat brim."""
    from . import geo
    parts = []
    for sx in (-1, 1):
        parts.append(geo.cyl('m_leg', 0.055, 0.05, 0.42, loc=(x + sx * 0.07, y, 0.21), segs=10))
    parts.append(geo.lathe('m_body', [(0.0, 0.36), (0.25, 0.38), (0.22, 0.55), (0.14, 0.78), (0.07, 0.84), (0.0, 0.86)],
                           segs=20, loc=(x, y, 0)))
    parts.append(geo.sphere('m_head', 0.19, loc=(x, y, 1.0), segs=20, rings=12))
    parts.append(geo.cyl('m_brim', 0.3, 0.3, 0.025, loc=(x, y, 1.13), segs=24))
    parts.append(geo.cyl('m_crown', 0.15, 0.12, 0.11, loc=(x, y, 1.19), segs=18))
    for p in parts:
        p.data.materials.clear()
        p.data.materials.append(mat)
        p.visible_shadow = True
    return parts


def _import(glb_path):
    bpy.ops.import_scene.gltf(filepath=glb_path)
    obs = [o for o in bpy.context.scene.objects if o.type == 'MESH']
    if len(obs) != 1:
        raise RuntimeError('re-import of %s gave %d mesh objects' % (glb_path, len(obs)))
    return obs[0]


def _label(png, jpg, text, night=False):
    from PIL import Image, ImageDraw, ImageFont
    im = Image.open(png).convert('RGB')
    d = ImageDraw.Draw(im)
    try:
        font = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', 13)
    except OSError:
        font = ImageFont.load_default()
    h = 22
    d.rectangle([0, RES - h, RES, RES], fill=(30, 27, 34))
    d.text((7, RES - h + 4), text, fill=(236, 226, 208), font=font)
    os.makedirs(os.path.dirname(jpg), exist_ok=True)
    im.save(jpg, 'JPEG', quality=90)


def _scene(glb_path, sc, night):
    from . import geo
    geo.reset_scene()
    ob = _import(glb_path)
    _render_settings(night)
    smin, smax = sc['bounds']['min'], sc['bounds']['max']
    bmin = Vector(vocab.s_to_b(smin))
    bmax = Vector(vocab.s_to_b(smax))
    # S z -> B y: s_to_b gives (x, z, y) so bmin.y = S min z (front). Recompute min/max per axis.
    lo = Vector([min(bmin[i], bmax[i]) for i in range(3)])
    hi = Vector([max(bmin[i], bmax[i]) for i in range(3)])
    # a piece that hangs from its origin (origin "custom" at its top: the generated pogo bulb, cozykit.cut) is lifted
    # for its preview so it hangs over the floor with its lowest point on it, its light sockets with it
    lift = -lo.z if sc.get('origin') == 'custom' and lo.z < -0.01 else 0.0
    if lift:
        ob.location.z += lift
        lo.z += lift
        hi.z += lift
    size = hi - lo
    centre = (lo + hi) / 2
    span = max(size.x, size.z * 1.05, 0.35)
    frame = span * 1.32
    # floor + mannequin
    floor_col = (0.055, 0.06, 0.09) if night else (0.43, 0.41, 0.40)
    floor = geo.box('floor', (200, 200, 0.2), loc=(0, 0, -0.1), bevel=0)
    floor.data.materials.append(_flat_mat('floor', floor_col, 0.95, checker=None if night else 4.0))
    mx = lo.x - 0.03 * frame - 0.36
    _mannequin(mx, centre.y, _flat_mat('mannequin', (0.30, 0.28, 0.36) if not night else (0.12, 0.12, 0.16), 0.8))
    # camera
    vfov = math.radians(22.0)
    elev = math.radians(12.0)
    look = Vector((centre.x, centre.y, lo.z + size.z * 0.5))
    if size.z < span * 0.6:
        look.z = lo.z + span * 0.42
    dist = (frame / 2) / math.tan(vfov / 2) + size.y / 2
    cd = bpy.data.cameras.new('cam')
    cd.sensor_fit = 'VERTICAL'
    cd.lens_unit = 'FOV'
    cd.angle_y = vfov
    cd.clip_start = 0.05
    cd.clip_end = 500
    cam = bpy.data.objects.new('cam', cd)
    bpy.context.scene.collection.objects.link(cam)
    cam.location = look + Vector((0, -math.cos(elev), math.sin(elev))) * dist
    cam.rotation_euler = (look - cam.location).to_track_quat('-Z', 'Y').to_euler()
    bpy.context.scene.camera = cam
    s = max(span, 1.0)
    if night:
        _world((0.020, 0.028, 0.06), (0.008, 0.011, 0.025), (0.06, 0.08, 0.16), 0.35)
        _sun((0.45, 0.6, 0.55), (0.55, 0.66, 1.0), 0.18, angle=2.0)
        _area('rim', (centre.x + 3 * s, centre.y + 4 * s, hi.z + 2 * s), centre, 3 * s, (0.6, 0.7, 1.0), 25 * s * s)
    else:
        _world((0.74, 0.71, 0.70), (0.60, 0.57, 0.58), (0.58, 0.60, 0.70), 0.42)
        _sun((-0.5, -0.65, 0.58), (1.0, 0.92, 0.82), STUDIO_SUN)
        _area('fill', (centre.x + 4 * s, centre.y - 3 * s, lo.z + 1.5 * s), centre, 3 * s, (0.75, 0.82, 1.0), 60 * s * s)
        _area('rim', (centre.x + 2.5 * s, centre.y + 4 * s, hi.z + 2 * s), centre, 2.5 * s, (1.0, 0.95, 0.9), 70 * s * s)
    for name, sk in (sc.get('sockets') or {}).items():
        if name.split('_', 1)[0] == 'light' and 'cd' in sk:
            col = sk.get('color', '#ffc070')
            if isinstance(col, str):
                col = tuple(int(col[i:i + 2], 16) / 255.0 for i in (1, 3, 5))
            p = vocab.s_to_b(sk['pos'])
            _point(name, (p[0], p[1], p[2] + lift), col[:3], cd_to_watts(sk['cd']))
    return ob


def preview(spec, out_root=None, night=None):
    """Render <id>.jpg (and <id>.night.jpg when the asset has light) from the exported file."""
    mdir = paths.mesh_dir(spec.set, out_root)
    glb_path = os.path.join(mdir, spec.id + '.glb')
    with open(os.path.join(mdir, spec.id + '.asset.json'), encoding='utf-8') as f:
        sc = json.load(f)
    has_light = any(m.startswith('emit_') for m in sc['materials']) or \
        any(n.split('_', 1)[0] == 'light' for n in (sc.get('sockets') or {}))
    variants = [False] + ([True] if (has_light if night is None else night) else [])
    outs = []
    pdir = paths.preview_dir(spec.set, out_root)
    sz = sc['size']
    text = '%s  %.2f x %.2f x %.2f m  %d tris  %.0f KB  %s' % (spec.id, sz[0], sz[1], sz[2], sc['triangles'],
                                                            sc['fileBytes'] / 1024.0, '+'.join(sc['materials']))
    for nv in variants:
        _scene(glb_path, sc, nv)
        png = os.path.join(paths.cache_dir('render'), '%s%s_%d.png' % (spec.id, '.night' if nv else '', os.getpid()))
        bpy.context.scene.render.filepath = png
        bpy.ops.render.render(write_still=True)
        jpg = os.path.join(pdir, spec.id + ('.night.jpg' if nv else '.jpg'))
        _label(png, jpg, text + ('  (night)' if nv else ''), nv)
        os.remove(png)
        outs.append(jpg)
    return outs


def contact_sheet(set_name, out_root=None, cols=4, cell=320):
    from PIL import Image, ImageDraw, ImageFont
    pdir = paths.preview_dir(set_name, out_root)
    if not os.path.isdir(pdir):
        return None
    files = sorted(f for f in os.listdir(pdir) if f.endswith('.jpg') and not f.startswith('_') and '.night' not in f)
    files += sorted(f for f in os.listdir(pdir) if f.endswith('.night.jpg'))
    if not files:
        return None
    rows = (len(files) + cols - 1) // cols
    head = 34
    sheet = Image.new('RGB', (cols * cell, head + rows * cell), (34, 30, 38))
    d = ImageDraw.Draw(sheet)
    try:
        font = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', 16)
    except OSError:
        font = ImageFont.load_default()
    d.text((10, 8), 'cozykit set "%s"  -  %d previews (night variants last)' % (set_name, len(files)),
           fill=(236, 226, 208), font=font)
    for i, f in enumerate(files):
        im = Image.open(os.path.join(pdir, f)).convert('RGB').resize((cell, cell), Image.LANCZOS)
        sheet.paste(im, ((i % cols) * cell, head + (i // cols) * cell))
    out = os.path.join(pdir, '_sheet.jpg')
    sheet.save(out, 'JPEG', quality=88)
    return out
