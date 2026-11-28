"""The frames kit: every candidate figure in exactly the same eight pictures.

    from kit import frames
    frames.render_all(build, key, out_dir, quality='draft')     # or 'final'

build(pose) -> None | dict
    Called once per picture, in a FRESH Blender scene (render settings already made, nothing else in
    it). It creates the figure's objects for the named pose ('stand', 'run', 'jump', 'strike', 'kneel',
    'turn'), standing on z = 0 at the origin, facing +X, its left +Y, metres (see joints.py and
    README.md). It may return a dict with any of:
        'match':   (x, y, z) of the match flame in the kneel (default: joints.pose_joints('kneel')['match_flame'])
        'match_stick': False   the figure models its own match stick (the kit then adds only the flame)
        'lantern': (x, y) base centre of the ground lantern in the kneel (default: the joint table's)
        'exclude_from_silhouette': [objects]  e.g. a designer's own light helpers
key
    The direction's id, a short ASCII string ('a_cut_paper'), or a dict:
        {'id': 'a_cut_paper', 'label': 'A — kesik kağıt / cut paper',
         'kneel_props': ['lantern'] | ['lantern', 'tortoise'] | [],   default ['lantern']
         'lantern_lit': True}                                          the lantern's own candle (default True)
out_dir
    Folder for F1..F8 and sheet.jpg (created); renders before conversion go to out_dir/parts/.

Nothing on the figure is lit by the kit except through the scene's real lights (a lamp, the moon,
the sky, the atelier lamps, the match and the lantern candle). Each flame is a small emissive shape
WITH a point light at it: the flame is the visible sun of its pool.
"""
import json
import math
import os
import sys
import tempfile
import time
from pathlib import Path

import bpy
from mathutils import Matrix, Vector

try:
    from . import joints
except ImportError:                       # run as a plain module next to joints.py
    import joints

KIT_DIR = str(Path(__file__).resolve().parent)
REPO = str(Path(KIT_DIR).parents[3])
FONTS = str(Path(REPO) / 'pipeline' / 'ui' / 'fonts')
TORTOISE_GLB = str(Path(REPO) / 'pipeline' / '_explore' / 'tripo_test3' / 'cmn_tortoise' / 'model.glb')
DECODER = str(Path(REPO) / 'pipeline' / 'cozykit' / 'tools' / 'gltf_decode.mjs')
SCRATCH = os.environ.get('SUNTURN_CHARACTER_SCRATCH') or str(Path(tempfile.gettempdir()) / 'sunturn-character')
TOOLS = os.environ.get('SUNTURN_TRIPO_TOOLS') or str(Path(tempfile.gettempdir()) / 'sunturn-tripo-tools')

DEVICE = os.environ.get('SUNTURN_RENDER_DEVICE', 'CPU').strip().upper()
QUALITY_MUL = float(os.environ.get('SUNTURN_RENDER_QUALITY', '1.0') or 1.0)
THREADS = 2

# per-frame (render scale, samples); the written files always have the nominal sizes below
QUALITY = {
    'draft': {'scale': 0.5, 'game': 10, 'cover': 16, 'atelier': 8, 'head': 12, 'sil': 2, 'hours': 10, 'diffuse_bounces': 2,
              'scale_F4': 0.4, 'scale_F6': 0.4},
    'final': {'scale': 1.0, 'game': 256, 'cover': 512, 'atelier': 192, 'head': 256, 'sil': 32, 'hours': 256},
}
SIZES = {
    'F1': (1920, 1080), 'F2': (1920, 1080), 'F3': (1920, 1080), 'F4': (1600, 2000),
    'F5': (1920, 1080), 'F6': (1920, 1080), 'F7': (1920, 540), 'F8': (1920, 1080),
}
FILES = {
    'F1': 'F1_night_stand.jpg', 'F2': 'F2_night_run.jpg', 'F3': 'F3_day_stand.jpg', 'F4': 'F4_cover.jpg',
    'F5': 'F5_turnaround.jpg', 'F6': 'F6_head.jpg', 'F7': 'F7_silhouettes.png', 'F8': 'F8_hours.jpg',
}
CAPTIONS = {
    'F1': ('gece, duruş', 'night, stand'), 'F2': ('gece, koşu', 'night, run'), 'F3': ('gündüz, duruş', 'day, stand'),
    'F4': ('kapak: diz çökmüş, kibrit', 'cover: kneeling, a match'), 'F5': ('dönüş: ön, yan, arka, üç çeyrek', 'turnaround'),
    'F6': ('baş: düz ışık | tek alçak alev', 'head: plain light | one low flame'),
    'F7': ('siluetler 194 px ve 40 px', 'silhouettes 194 px and 40 px'),
    'F8': ('saat havuzları: tan öncesi, öğle, gün batımı', 'hour pools: pre-dawn, noon, sunset'),
}

GAME_CAM = {'dist': 21.0, 'height': 2.6, 'look': 1.9, 'vfov': 24.7, 'lookahead': 1.6}   # ART_DIRECTION 6.1
WALL_Y = 1.1          # the street wall's face, 1.1 m behind her (LOOK_FRAME)
SIL_PX_PER_M = 194.0 / 1.66
LOG = []


def log(msg):
    LOG.append(msg)
    print('[frames]', msg, flush=True)


def hex_lin(h):
    h = h.lstrip('#')
    out = []
    for i in (0, 2, 4):
        c = int(h[i:i + 2], 16) / 255.0
        out.append(c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4)
    return tuple(out)


# ---------------------------------------------------------------------------------------------
# scene basics (copied from pipeline/character/stage.py so that the kit does not move when it does)
# ---------------------------------------------------------------------------------------------

_GPU = None
_DIFFUSE_BOUNCES = None


def _setup_gpu():
    global _GPU
    if _GPU is not None:
        return _GPU or None
    _GPU = ''
    try:
        prefs = bpy.context.preferences.addons['cycles'].preferences
    except (KeyError, AttributeError):
        return None
    for kind in ('OPTIX', 'CUDA', 'HIP', 'METAL', 'ONEAPI'):
        try:
            prefs.compute_device_type = kind
        except TypeError:
            continue
        try:
            prefs.refresh_devices()
        except AttributeError:
            prefs.get_devices()
        devs = [d for d in prefs.devices if d.type == kind]
        if devs:
            for d in prefs.devices:
                d.use = (d.type == kind)
            _GPU = kind
            log('render device: %s (%s)' % (kind, ', '.join(d.name for d in devs)))
            return kind
    log('render device: GPU asked for, none found; CPU')
    return None


def new_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.render.threads_mode = 'FIXED'
    sc.render.threads = THREADS
    if DEVICE == 'GPU' and _setup_gpu():
        sc.cycles.device = 'GPU'
        sc.render.threads_mode = 'AUTO'
    sc.cycles.use_denoising = True
    try:
        sc.cycles.denoiser = 'OPENIMAGEDENOISE'
    except TypeError:
        pass
    sc.cycles.use_adaptive_sampling = True
    sc.cycles.adaptive_threshold = 0.02
    sc.cycles.max_bounces = 6
    sc.cycles.diffuse_bounces = 3
    sc.cycles.glossy_bounces = 2
    sc.cycles.transmission_bounces = 4
    sc.cycles.transparent_max_bounces = 8
    sc.cycles.volume_bounces = 0
    sc.cycles.caustics_reflective = False
    sc.cycles.caustics_refractive = False
    sc.cycles.blur_glossy = 1.0
    sc.render.film_transparent = False
    sc.render.image_settings.file_format = 'PNG'
    sc.render.image_settings.color_depth = '8'
    sc.view_settings.view_transform = 'AgX'
    sc.view_settings.look = 'AgX - Medium High Contrast'
    sc.view_settings.exposure = 0.0
    sc.render.resolution_percentage = 100
    sc.world = bpy.data.worlds.new('world')
    return sc


def render(path, res, samples, exposure=0.0, transparent=False):
    sc = bpy.context.scene
    sc.render.resolution_x, sc.render.resolution_y = int(res[0]), int(res[1])
    sc.cycles.samples = max(1, int(round(samples * QUALITY_MUL)))
    if _DIFFUSE_BOUNCES is not None:
        sc.cycles.diffuse_bounces = _DIFFUSE_BOUNCES
        sc.cycles.max_bounces = min(sc.cycles.max_bounces, 4)
    sc.render.film_transparent = transparent
    sc.render.image_settings.color_mode = 'RGBA' if transparent else 'RGB'
    sc.view_settings.exposure = exposure
    sc.render.filepath = path
    t = time.time()
    bpy.ops.render.render(write_still=True)
    dt = time.time() - t
    log('rendered %s %dx%d %d spp in %.1f s' % (os.path.basename(path), res[0], res[1], sc.cycles.samples, dt))
    return dt


def link(o):
    bpy.context.scene.collection.objects.link(o)
    return o


def empty(name, loc=(0, 0, 0)):
    e = link(bpy.data.objects.new(name, None))
    e.location = loc
    return e


def look_at(ob, target, up=(0, 0, 1)):
    d = Vector(target) - ob.location
    ob.rotation_mode = 'XYZ'
    ob.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()


def mat_flat(name, col, rough=0.85, spec=0.3):
    m = bpy.data.materials.new(name)
    b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*col, 1)
    b.inputs['Roughness'].default_value = rough
    if 'Specular IOR Level' in b.inputs:
        b.inputs['Specular IOR Level'].default_value = spec
    return m


def mat_emit(name, col, strength):
    """An emissive surface that is only SEEN (its light comes from a point light beside it)."""
    m = bpy.data.materials.new(name)
    try:
        m.cycles.emission_sampling = 'NONE'
    except (AttributeError, TypeError):
        pass
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    e = nt.nodes.new('ShaderNodeEmission')
    e.inputs['Color'].default_value = (*col, 1)
    e.inputs['Strength'].default_value = strength
    o = nt.nodes.new('ShaderNodeOutputMaterial')
    nt.links.new(e.outputs[0], o.inputs['Surface'])
    return m


def mat_glass(name, tint_hex, glow_hex=None, glow=0.0):
    """Thin lamp glass: mostly transparent, a faint tint, optionally a faint glow of its band colour
    (MECHANIC 7.2: the glass round a flame shows the flame's hour). Its glow is never sampled as a light."""
    m = bpy.data.materials.new(name)
    try:
        m.cycles.emission_sampling = 'NONE'
    except (AttributeError, TypeError):
        pass
    b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*hex_lin(tint_hex), 1)
    b.inputs['Roughness'].default_value = 0.15
    b.inputs['Alpha'].default_value = 0.18
    if glow and glow_hex:
        b.inputs['Emission Color'].default_value = (*hex_lin(glow_hex), 1)
        b.inputs['Emission Strength'].default_value = glow
    try:
        m.surface_render_method = 'BLENDED'
    except (AttributeError, TypeError):
        pass
    return m


def world_gradient(top_hex, bottom_hex, strength=1.0, cam_hex=None, cam_strength=1.0):
    w = bpy.context.scene.world
    nt = w.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    tc = nt.nodes.new('ShaderNodeTexCoord')
    sep = nt.nodes.new('ShaderNodeSeparateXYZ')
    nt.links.new(tc.outputs['Generated'], sep.inputs[0])
    ramp = nt.nodes.new('ShaderNodeValToRGB')
    ramp.color_ramp.elements[0].position = 0.5
    ramp.color_ramp.elements[0].color = (*hex_lin(bottom_hex), 1)
    ramp.color_ramp.elements[1].position = 0.85
    ramp.color_ramp.elements[1].color = (*hex_lin(top_hex), 1)
    nt.links.new(sep.outputs['Z'], ramp.inputs[0])
    bg = nt.nodes.new('ShaderNodeBackground')
    bg.inputs['Strength'].default_value = strength
    nt.links.new(ramp.outputs[0], bg.inputs['Color'])
    out = nt.nodes.new('ShaderNodeOutputWorld')
    if cam_hex is None:
        nt.links.new(bg.outputs[0], out.inputs['Surface'])
        return
    bg2 = nt.nodes.new('ShaderNodeBackground')
    bg2.inputs['Color'].default_value = (*hex_lin(cam_hex), 1)
    bg2.inputs['Strength'].default_value = cam_strength
    lp = nt.nodes.new('ShaderNodeLightPath')
    mix = nt.nodes.new('ShaderNodeMixShader')
    nt.links.new(lp.outputs['Is Camera Ray'], mix.inputs[0])
    nt.links.new(bg.outputs[0], mix.inputs[1])
    nt.links.new(bg2.outputs[0], mix.inputs[2])
    nt.links.new(mix.outputs[0], out.inputs['Surface'])


def area_light(name, loc, target, size, col, power, size_y=None):
    ld = bpy.data.lights.new(name, 'AREA')
    ld.energy = power
    ld.color = col
    if size_y is not None:
        ld.shape = 'RECTANGLE'
        ld.size, ld.size_y = size, size_y
    else:
        ld.shape = 'DISK'
        ld.size = size
    o = link(bpy.data.objects.new(name, ld))
    o.location = loc
    look_at(o, target)
    return o


def point_light(name, loc, col, watts, radius=0.02):
    ld = bpy.data.lights.new(name, 'POINT')
    ld.energy = watts
    ld.color = col
    ld.shadow_soft_size = radius
    o = link(bpy.data.objects.new(name, ld))
    o.location = loc
    return o


def spot_light(name, loc, target, col, watts, angle_deg=60, blend=0.6, radius=0.05):
    ld = bpy.data.lights.new(name, 'SPOT')
    ld.energy = watts
    ld.color = col
    ld.spot_size = math.radians(angle_deg)
    ld.spot_blend = blend
    ld.shadow_soft_size = radius
    o = link(bpy.data.objects.new(name, ld))
    o.location = loc
    look_at(o, target)
    return o


def sun_light(name, to_sun, col, strength, angle_deg=1.0):
    ld = bpy.data.lights.new(name, 'SUN')
    ld.energy = strength
    ld.color = col
    ld.angle = math.radians(angle_deg)
    o = link(bpy.data.objects.new(name, ld))
    d = Vector(to_sun).normalized()
    o.rotation_mode = 'XYZ'
    o.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
    return o


def camera(name='cam'):
    cd = bpy.data.cameras.new(name)
    cam = link(bpy.data.objects.new(name, cd))
    bpy.context.scene.camera = cam
    cd.sensor_fit = 'VERTICAL'
    cd.sensor_height = 24.0
    cd.sensor_width = 36.0
    cd.clip_start = 0.05
    cd.clip_end = 300.0
    return cam


def project(cam, p, res):
    from bpy_extras.object_utils import world_to_camera_view
    sc = bpy.context.scene
    sc.render.resolution_x, sc.render.resolution_y = int(res[0]), int(res[1])
    bpy.context.view_layer.update()
    v = world_to_camera_view(sc, cam, Vector(p))
    return (v.x * res[0], (1 - v.y) * res[1])


def solve_shift(cam, point, want_px, res, iters=4):
    cd = cam.data
    for _ in range(iters):
        x0, y0 = project(cam, point, res)
        cd.shift_x += 0.01
        x1, _ = project(cam, point, res)
        cd.shift_x -= 0.01
        cd.shift_y += 0.01
        _, y1 = project(cam, point, res)
        cd.shift_y -= 0.01
        jx, jy = (x1 - x0) / 0.01, (y1 - y0) / 0.01
        if abs(jx) > 1e-6:
            cd.shift_x += (want_px[0] - x0) / jx
        if abs(jy) > 1e-6:
            cd.shift_y += (want_px[1] - y0) / jy
    return project(cam, point, res)


def _noise_mat(name, base_hex, dark_hex, scale, rough=0.9, bump=0.3, voronoi=False, band=None):
    m = bpy.data.materials.new(name)
    nt = m.node_tree
    b = nt.nodes['Principled BSDF']
    b.inputs['Roughness'].default_value = rough
    if 'Specular IOR Level' in b.inputs:
        b.inputs['Specular IOR Level'].default_value = 0.25
    geo = nt.nodes.new('ShaderNodeNewGeometry')
    if voronoi:
        vo = nt.nodes.new('ShaderNodeTexVoronoi')
        vo.feature = 'DISTANCE_TO_EDGE'
        vo.inputs['Scale'].default_value = scale
        nt.links.new(geo.outputs['Position'], vo.inputs['Vector'])
        mr = nt.nodes.new('ShaderNodeMapRange')
        mr.inputs['From Min'].default_value, mr.inputs['From Max'].default_value = 0.0, 0.35
        mr.interpolation_type = 'SMOOTHSTEP'
        nt.links.new(vo.outputs['Distance'], mr.inputs['Value'])
        fac = mr.outputs[0]
    else:
        no = nt.nodes.new('ShaderNodeTexNoise')
        no.inputs['Scale'].default_value = scale
        no.inputs['Detail'].default_value = 3.0
        nt.links.new(geo.outputs['Position'], no.inputs['Vector'])
        fac = no.outputs['Fac']
    ramp = nt.nodes.new('ShaderNodeValToRGB')
    ramp.color_ramp.elements[0].color = (*hex_lin(dark_hex), 1)
    ramp.color_ramp.elements[1].color = (*hex_lin(base_hex), 1)
    if not voronoi:
        ramp.color_ramp.elements[0].position = 0.35
        ramp.color_ramp.elements[1].position = 0.65
    nt.links.new(fac, ramp.inputs[0])
    col = ramp.outputs[0]
    if band is not None:            # a darker damp plinth below band[0] metres
        sep = nt.nodes.new('ShaderNodeSeparateXYZ')
        nt.links.new(geo.outputs['Position'], sep.inputs[0])
        mr = nt.nodes.new('ShaderNodeMapRange')
        mr.inputs['From Min'].default_value, mr.inputs['From Max'].default_value = band[0] - 0.08, band[0] + 0.08
        nt.links.new(sep.outputs['Z'], mr.inputs['Value'])
        mix = nt.nodes.new('ShaderNodeMix')
        mix.data_type = 'RGBA'
        mix.inputs['B'].default_value = (*hex_lin(band[1]), 1)
        inv = nt.nodes.new('ShaderNodeMath')
        inv.operation = 'SUBTRACT'
        inv.inputs[0].default_value = 1.0
        nt.links.new(mr.outputs[0], inv.inputs[1])
        nt.links.new(inv.outputs[0], mix.inputs['Factor'])
        nt.links.new(ramp.outputs[0], mix.inputs['A'])
        col = mix.outputs['Result']
    nt.links.new(col, b.inputs['Base Color'])
    if bump:
        bp = nt.nodes.new('ShaderNodeBump')
        bp.inputs['Strength'].default_value = bump
        nt.links.new(fac, bp.inputs['Height'])
        nt.links.new(bp.outputs['Normal'], b.inputs['Normal'])
    return m


def box(name, size, at, mat, rot_z=0.0):
    bpy.ops.mesh.primitive_cube_add(size=1, location=at)
    o = bpy.context.active_object
    o.name = name
    o.scale = size
    o.rotation_euler.z = rot_z
    o.data.materials.append(mat)
    return o


def cylinder(name, a, b, r, mat, verts=12):
    a, b = Vector(a), Vector(b)
    d = b - a
    bpy.ops.mesh.primitive_cylinder_add(radius=r, depth=d.length, vertices=verts, location=(a + b) / 2)
    o = bpy.context.active_object
    o.name = name
    o.rotation_mode = 'QUATERNION'
    o.rotation_quaternion = d.normalized().to_track_quat('Z', 'Y')
    o.data.materials.append(mat)
    return o


def flame(name, at, watts, core_hex='#FFE2B0', light_hex='#FFB46B', size=0.008, radius=0.01):
    """A visible flame AND its light (ART_DIRECTION 5.3: core #FFE2B0, light #FFB46B)."""
    bpy.ops.mesh.primitive_uv_sphere_add(radius=size, segments=12, ring_count=8, location=at)
    f = bpy.context.active_object
    f.name = name
    f.scale = (0.75, 0.75, 2.0)
    f.data.materials.append(mat_emit(name + '_core', hex_lin(core_hex), 40.0))
    f.visible_shadow = False
    pl = point_light(name + '_light', at, hex_lin(light_hex), watts, radius=radius)
    return f, pl


# ---------------------------------------------------------------------------------------------
# props offered to the designers
# ---------------------------------------------------------------------------------------------

def pole_prop(butt, tip, cup=True, lit=False, flame_w=0.6, radius=0.0125, wood_hex='#5E4A3A', brass_hex='#8C7448'):
    """The lamplighter's pole: a 1.80 m (butt -> tip) wooden shaft and, at the tip, a small brass cup
    (the flame cup) on a short neck. lit=True puts a small flame with its light in the cup.
    Returns {'objects': [...], 'cup': (x, y, z), 'lights': [...]}. A designer may use or replace it."""
    butt, tip = Vector(butt), Vector(tip)
    d = (tip - butt).normalized()
    wood = mat_flat('pole_wood', hex_lin(wood_hex), rough=0.55)
    brass = mat_flat('pole_brass', hex_lin(brass_hex), rough=0.35, spec=0.6)
    brass.node_tree.nodes['Principled BSDF'].inputs['Metallic'].default_value = 0.8
    objs = [cylinder('pole_shaft', butt, tip - d * 0.06, radius, wood)]
    objs.append(cylinder('pole_ferrule', butt, butt + d * 0.05, radius * 1.15, brass))
    objs.append(cylinder('pole_neck', tip - d * 0.06, tip - d * 0.02, radius * 0.7, brass))
    lights = []
    cup_at = tip
    if cup:
        bpy.ops.mesh.primitive_cone_add(vertices=16, radius1=0.012, radius2=0.032, depth=0.05, location=tip - d * 0.0,
                                        end_fill_type='NOTHING')
        c = bpy.context.active_object
        c.name = 'pole_cup'
        c.rotation_mode = 'QUATERNION'
        c.rotation_quaternion = d.to_track_quat('Z', 'Y')
        c.modifiers.new('solid', 'SOLIDIFY').thickness = 0.002
        c.data.materials.append(brass)
        objs.append(c)
        cup_at = tip + d * 0.01
    if lit:
        f, pl = flame('pole_flame', tuple(cup_at + Vector((0, 0, 0.02))), flame_w)
        objs.append(f)
        lights.append(pl)
    return {'objects': objs, 'cup': tuple(cup_at), 'lights': lights}


def lantern_prop(base=(0.54, -0.04), lit=True, candle_w=0.8, door_towards=(-1.0, 0.0), height=0.22):
    """A small square tin-and-glass lantern on the ground (0.11 m wide, `height` tall), its door open
    towards `door_towards` (default: towards her, -X), a candle inside; lit=True: a small candle flame
    with its light. Returns {'objects', 'lights', 'wick'}."""
    bx, by = base
    w = 0.11
    tin = mat_flat('lantern_tin', hex_lin('#4A4640'), rough=0.45, spec=0.5)
    tin.node_tree.nodes['Principled BSDF'].inputs['Metallic'].default_value = 0.7
    glass = mat_glass('lantern_glass', '#E8E2D2')
    wax = mat_flat('candle_wax', hex_lin('#E6DDC8'), rough=0.6)
    yaw = math.atan2(door_towards[1], door_towards[0])
    objs = []
    root = empty('lantern', (bx, by, 0))
    root.rotation_euler.z = yaw
    parts = [box('lantern_base', (w, w, 0.018), (0, 0, 0.009), tin), box('lantern_top', (w, w, 0.014), (0, 0, height - 0.04), tin)]
    bpy.ops.mesh.primitive_cone_add(vertices=4, radius1=w * 0.72, radius2=0.012, depth=0.035, location=(0, 0, height - 0.016))
    cap = bpy.context.active_object
    cap.rotation_euler.z = math.pi / 4
    cap.data.materials.append(tin)
    parts.append(cap)
    bpy.ops.mesh.primitive_torus_add(major_radius=0.025, minor_radius=0.003, location=(0, 0, height + 0.012))
    ring = bpy.context.active_object
    ring.rotation_euler.x = math.pi / 2
    ring.data.materials.append(tin)
    parts.append(ring)
    for sx in (-1, 1):
        for sy in (-1, 1):
            parts.append(box('lantern_post', (0.008, 0.008, height - 0.05), (sx * w / 2, sy * w / 2, (height - 0.05) / 2 + 0.01), tin))
    # glass on three sides; the door side (local -X... the door faces local +X, turned by yaw) stands open
    gh = height - 0.07
    parts.append(box('lantern_glass_b', (0.002, w - 0.01, gh), (-w / 2, 0, 0.018 + gh / 2), glass))
    parts.append(box('lantern_glass_l', (w - 0.01, 0.002, gh), (0, w / 2, 0.018 + gh / 2), glass))
    parts.append(box('lantern_glass_r', (w - 0.01, 0.002, gh), (0, -w / 2, 0.018 + gh / 2), glass))
    door = box('lantern_door', (0.002, w - 0.01, gh), (w / 2 + 0.045, -w / 2 - 0.035, 0.018 + gh / 2), glass, rot_z=math.radians(-60))
    parts.append(door)
    for g in parts:
        if g.name.startswith('lantern_glass') or g.name.startswith('lantern_door'):
            g.visible_shadow = False
    parts.append(cylinder('candle', (0, 0, 0.018), (0, 0, 0.06), 0.011, wax))
    wick = Vector((0, 0, 0.066))
    lights = []
    if lit:
        f, pl = flame('candle', tuple(wick + Vector((0, 0, 0.008))), candle_w, size=0.006, radius=0.008)
        parts.append(f)
        lights.append(pl)
    for p in parts + lights:
        p.parent = root
    objs = parts
    bpy.context.view_layer.update()
    return {'objects': objs, 'lights': lights, 'root': root, 'wick': tuple(root.matrix_world @ wick)}


def match_prop(flame_at, towards=None, stick=True, watts=0.5):
    """A lit match: the flame (emissive core + its point light) at `flame_at`; optionally the 4.5 cm
    stick running back from it (away from `towards`, the point the flame is held to)."""
    fa = Vector(flame_at)
    objs, lights = [], []
    f, pl = flame('match', tuple(fa), watts, core_hex='#FFD9A0', size=0.0045, radius=0.004)
    objs.append(f)
    lights.append(pl)
    if stick:
        d = (Vector(towards) - fa).normalized() if towards is not None else Vector((0, 0, 1))
        a = fa - d * 0.012
        b = fa - d * 0.055
        objs.append(cylinder('match_stick', a, b, 0.0012, mat_flat('match_wood', hex_lin('#CDBB98')), verts=8))
        bpy.ops.mesh.primitive_uv_sphere_add(radius=0.0024, segments=8, ring_count=6, location=a)
        h = bpy.context.active_object
        h.data.materials.append(mat_flat('match_head', hex_lin('#2E2420')))
        objs.append(h)
    return {'objects': objs, 'lights': lights}


def _decode(src):
    """The test tortoise is a meshopt-compressed generator file: decode it with the cozykit Node tool
    (cached by hash). Returns a path Blender can import."""
    import hashlib
    import shutil
    import subprocess
    raw = Path(src).read_bytes()
    out = Path(SCRATCH) / 'decoded' / (hashlib.sha1(raw).hexdigest()[:20] + '.glb')
    if out.exists():
        return str(out)
    out.parent.mkdir(parents=True, exist_ok=True)
    node = shutil.which('node')
    if not node:
        raise RuntimeError('node is needed to decode %s' % src)
    env = dict(os.environ, SUNTURN_TRIPO_TOOLS=TOOLS)
    r = subprocess.run([node, DECODER, str(src), str(out)], capture_output=True, text=True, timeout=300, env=env)
    if r.returncode != 0 or not out.exists():
        raise RuntimeError('decode failed: %s' % (r.stderr or r.stdout)[-1500:])
    return str(out)


def tortoise_prop(at=(0.80, 0.42), facing_deg=200.0, length=0.38):
    """The test tortoise (0.38 m), no lantern on him (the lantern is on the ground), watching her.
    Optional: key={'kneel_props': ['lantern', 'tortoise']}."""
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=_decode(TORTOISE_GLB))
    new = [o for o in bpy.data.objects if o not in before]
    meshes = [o for o in new if o.type == 'MESH']
    root = empty('tortoise')
    for o in [o for o in new if o.parent is None]:
        mw = o.matrix_world.copy()
        o.parent = root
        o.matrix_world = mw
    bpy.context.view_layer.update()
    pts = [o.matrix_world @ Vector(c) for o in meshes for c in o.bound_box]
    xs, ys, zs = [p.x for p in pts], [p.y for p in pts], [p.z for p in pts]
    ext = max(max(xs) - min(xs), max(ys) - min(ys))
    s = length / ext
    # the generator's tortoise faces +X when its long axis is X (stage.load_prop measured it); if Y is longer, turn it
    turn = math.pi / 2 if (max(ys) - min(ys)) > (max(xs) - min(xs)) else 0.0
    cx, cy = (max(xs) + min(xs)) / 2, (max(ys) + min(ys)) / 2
    root.matrix_world = (Matrix.Translation((at[0], at[1], 0)) @ Matrix.Rotation(math.radians(facing_deg) + turn, 4, 'Z') @
                         Matrix.Diagonal((s, s, s, 1)) @ Matrix.Translation((-cx, -cy, -min(zs))))
    bpy.context.view_layer.update()
    return {'objects': meshes, 'root': root}


# ---------------------------------------------------------------------------------------------
# the figure
# ---------------------------------------------------------------------------------------------

class Fig:
    pass


def call_build(build, pose):
    """Fresh scene, then the designer's build(pose). Everything it created becomes the figure, under one
    root empty 'figure_root' (so the kit can turn it)."""
    new_scene()
    before = set(bpy.data.objects)
    info = build(pose) or {}
    bpy.context.view_layer.update()
    objs = [o for o in bpy.data.objects if o not in before]
    F = Fig()
    F.pose = pose
    F.info = info
    F.objects = objs
    F.root = empty('figure_root')
    for o in [o for o in objs if o.parent is None]:
        mw = o.matrix_world.copy()
        o.parent = F.root
        o.matrix_world = mw
    bpy.context.view_layer.update()
    F.joints = joints.pose_joints(pose)
    return F


def figure_points(F, every=1, skip=()):
    """World-space points of the figure (evaluated: modifiers, curves, metaballs, text), lights excluded."""
    dg = bpy.context.evaluated_depsgraph_get()
    pts = []
    for o in F.objects:
        if o.type in ('LIGHT', 'CAMERA', 'EMPTY', 'ARMATURE') or o.hide_render:
            continue
        if skip and o.name.lower().startswith(skip):
            continue
        oe = o.evaluated_get(dg)
        mw = oe.matrix_world
        if o.type in ('MESH', 'CURVE', 'SURFACE', 'META', 'FONT'):
            try:
                me = oe.to_mesh()
            except RuntimeError:
                me = None
            if me is not None:
                vs = me.vertices
                step = max(1, every, len(vs) // 40000)
                pts.extend(mw @ vs[i].co for i in range(0, len(vs), step))
                oe.to_mesh_clear()
                continue
        pts.extend(mw @ Vector(c) for c in oe.bound_box)
    return pts


def figure_bounds(F, body_only=True):
    """Bounds of the figure; body_only leaves out objects named 'pole*', 'match*', 'lantern*' (props)."""
    pts = figure_points(F, skip=('pole', 'match', 'lantern', 'candle') if body_only else ())
    if not pts:
        return Vector((0, 0, 0)), Vector((0, 0, 1.66))
    lo = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
    hi = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
    return lo, hi


# ---------------------------------------------------------------------------------------------
# sets
# ---------------------------------------------------------------------------------------------

def street(wall_hex='#D6D0C3', wall_dark='#C2BAAC', plinth='#9C968A', door_x=2.9, lamp=None):
    """A strip of andesite cobbles, a gutter, a plastered (lime-washed) wall 1.1 m behind her with a
    damp plinth, a door recess with a stone threshold for scale, the eaves line."""
    bpy.ops.mesh.primitive_plane_add(size=1, location=(0, (WALL_Y - 30) / 2, 0))
    g = bpy.context.active_object
    g.scale = (60, 30 + WALL_Y, 1)
    g.data.materials.append(_noise_mat('cobble', '#5E5B55', '#2C2A27', 7.0, rough=0.78, bump=0.9, voronoi=True))
    box('wall', (60, 0.6, 5.2), (0, WALL_Y + 0.3, 2.6), _noise_mat('plaster', wall_hex, wall_dark, 4.0, rough=0.95, bump=0.05, band=(0.42, plinth)))
    box('gutter', (60, 0.22, 0.004), (0, -1.0, 0.002), mat_flat('gutter', hex_lin('#4A4743'), rough=0.6))
    box('door', (0.9, 0.08, 2.05), (door_x, WALL_Y + 0.02, 1.025), _noise_mat('door', '#6B5E50', '#463D35', 14.0, rough=0.8, bump=0.2))
    box('threshold', (1.2, 0.3, 0.16), (door_x, WALL_Y - 0.15, 0.08), _noise_mat('stone', '#8A857B', '#5E5B55', 8.0, rough=0.9, bump=0.2))
    box('eaves', (60, 0.35, 0.12), (0, WALL_Y - 0.05, 5.25), mat_flat('eaves', hex_lin('#3A3430'), rough=0.8))


def wall_lamp(x, z=2.75, watts=60.0, glass_hex='#E8DCC0', glow_hex='#FFC98A', glow=1.5, light_hex='#FFB46B', wall_y=None,
              spot=False, name='lamp'):
    """An iron bracket from the wall holding a small four-sided lamp; a flame inside it with its light
    (point light, or a downward spot when spot=True). The glass glows faintly (seen, not sampled)."""
    wy = WALL_Y if wall_y is None else wall_y
    iron = mat_flat(name + '_iron', hex_lin('#1E1C1A'), rough=0.5, spec=0.4)
    out = 0.32
    objs = [box(name + '_plate', (0.08, 0.02, 0.16), (x, wy - 0.01, z + 0.25), iron),
            cylinder(name + '_arm', (x, wy - 0.01, z + 0.28), (x, wy - out, z + 0.28), 0.008, iron),
            cylinder(name + '_hang', (x, wy - out, z + 0.28), (x, wy - out, z + 0.18), 0.005, iron)]
    c = Vector((x, wy - out, z))
    objs.append(box(name + '_cap', (0.15, 0.15, 0.03), tuple(c + Vector((0, 0, 0.165))), iron))
    objs.append(box(name + '_base', (0.12, 0.12, 0.025), tuple(c + Vector((0, 0, -0.12))), iron))
    for o in objs[-2:]:
        o.visible_shadow = False        # a lamp's own cap and base would throw a hard bow-tie on the wall
    gm = mat_glass(name + '_glass', glass_hex, glow_hex, glow)
    for sx, sy, sz in ((0.0, 0.06, (0.12, 0.003, 0.25)), (0.0, -0.06, (0.12, 0.003, 0.25)),
                       (0.06, 0.0, (0.003, 0.12, 0.25)), (-0.06, 0.0, (0.003, 0.12, 0.25))):
        g = box(name + '_pane', sz, tuple(c + Vector((sx, sy, 0.02))), gm)
        g.visible_shadow = False
        objs.append(g)
    f, pl = flame(name + '_flame', tuple(c), watts if not spot else 0.0, size=0.012, radius=0.03, light_hex=light_hex)
    objs.append(f)
    if spot:
        bpy.data.objects.remove(pl, do_unlink=True)
        pl = spot_light(name + '_light', tuple(c), tuple(c + Vector((0, 0.2, -3))), hex_lin(light_hex), watts, angle_deg=110, blend=0.9, radius=0.04)
    return objs, pl, c


def night_sky(strength=1.0):
    world_gradient('#182033', '#4A4A62', strength=strength)          # ART_DIRECTION 5.2 before-dawn/night sky


def moon(strength=0.8):
    # high on the right and a little in front, so the play strip is not in the wall's shadow (stage.light_hour)
    return sun_light('moon', (0.60, -0.20, 0.77), hex_lin('#B7C3D9'), strength, angle_deg=0.6)


def game_camera(cam, x_follow):
    cd = cam.data
    cd.type = 'PERSP'
    cd.lens = (cd.sensor_height / 2) / math.tan(math.radians(GAME_CAM['vfov']) / 2)
    cam.location = (x_follow, -GAME_CAM['dist'], GAME_CAM['height'])
    look_at(cam, (x_follow, 0, GAME_CAM['look']))
    cd.shift_x = cd.shift_y = 0.0


# ---------------------------------------------------------------------------------------------
# the frames
# ---------------------------------------------------------------------------------------------

class Ctx:
    pass


def _scale(C, name):
    return C.q.get('scale_' + name, C.q['scale'])


def _res(C, name, scale_ok=True):
    w, h = SIZES[name]
    s = _scale(C, name) if scale_ok else 1.0
    return (int(round(w * s)), int(round(h * s)))


def _part(C, name):
    return str(Path(C.parts) / name)


def _measure_game(C, F, cam, res):
    lo, hi = figure_bounds(F)
    top = project(cam, (0.0, 0.0, hi.z), res)
    bot = project(cam, (0.0, 0.0, max(lo.z, 0.0)), res)
    k = 1080.0 / res[1]
    return {'height_m': round(hi.z - max(lo.z, 0.0), 3), 'px_at_1080': round((bot[1] - top[1]) * k, 1)}


def frame_street(C, build, pose, name, day=False):
    F = call_build(build, pose)
    if day:
        street(wall_hex='#A2978A', wall_dark='#8E8477', plinth='#7A7266')      # a mid-value plaster
        world_gradient('#5F86B8', '#C9D4DE', strength=0.45)                  # ART_DIRECTION 5.2 day
        sun_light('sun', (-0.30, -0.45, 0.84), hex_lin('#FFF3E2'), 4.2, angle_deg=0.6)
        exposure = -0.1
    else:
        street()
        night_sky(0.8)
        moon(0.8)
        wall_lamp(0.55, z=2.55, watts=150.0)
        exposure = 0.55
    cam = camera()
    game_camera(cam, GAME_CAM['lookahead'])
    res = _res(C, name)
    m = _measure_game(C, F, cam, res)
    C.meta.setdefault('figure', {})[name] = m
    log('%s: figure %.3f m tall = %.1f px of 1080' % (name, m['height_m'], m['px_at_1080']))
    C.times[name] = render(_part(C, name + '.png'), res, C.q['game'], exposure=exposure)
    return _finish(C, name)


def frame_cover(C, build, name='F4'):
    F = call_build(build, 'kneel')
    J = F.joints
    info = F.info
    props = C.kneel_props
    lan = info.get('lantern', (J['lantern'][0], J['lantern'][1]))
    made = []
    wick = None
    if 'lantern' in props:
        L = lantern_prop(lan, lit=C.lantern_lit, candle_w=0.2)
        made += L['objects']
        wick = L['wick']
    if 'tortoise' in props:
        T = tortoise_prop()
        made += T['objects']
    mf = info.get('match', J['match_flame'])
    towards = wick if wick else (lan[0], lan[1], 0.08)
    M = match_prop(mf, towards=towards, stick=info.get('match_stick', True), watts=0.45)
    # the set: cobbles, a plastered wall 2.6 m behind her (seen from the camera), a closed wooden shutter
    # on it, a stone step at its foot, a warm wall lamp far to the side (only its light reaches the wall)
    az = math.radians(-42.0)                     # camera direction from her: front-right (her right side, the match hand)
    view = Vector((math.cos(az), math.sin(az), 0))
    back = -view
    side = Vector((-view.y, view.x, 0))          # to the camera's right... (left of frame is -side)
    centre = Vector((0.15, 0, 0))
    wall_c = centre + back * 2.6
    bpy.ops.mesh.primitive_plane_add(size=1, location=(0, 0, 0))
    g = bpy.context.active_object
    g.scale = (30, 30, 1)
    g.data.materials.append(_noise_mat('cobble', '#5E5B55', '#2C2A27', 7.0, rough=0.78, bump=0.9, voronoi=True))
    rz = math.atan2(view.y, view.x) + math.pi / 2
    plaster = _noise_mat('plaster', '#CFC7B8', '#B5AC9C', 3.0, rough=0.95, bump=0.08, band=(0.45, '#8E887D'))
    box('cover_wall', (8.0, 0.4, 5.0), tuple(wall_c + back * 0.2 + Vector((0, 0, 2.5))), plaster, rot_z=rz)
    sh_c = wall_c + side * 0.55 + Vector((0, 0, 1.55))
    wood = _noise_mat('shutter', '#5C6B5E', '#3E4A41', 22.0, rough=0.7, bump=0.25)     # faded green-grey paint
    box('shutter_frame', (1.05, 0.06, 1.25), tuple(sh_c - back * 0.02), mat_flat('frame', hex_lin('#3A3631')), rot_z=rz)
    for i in range(14):                                            # louvres
        z = -0.56 + i * 0.083
        for half in (-1, 1):
            o = box('louvre', (0.46, 0.012, 0.07), tuple(sh_c - back * 0.06 + side * (half * 0.245) + Vector((0, 0, z))), wood, rot_z=rz)
            o.rotation_euler.x = math.radians(35)
    box('sill', (1.2, 0.16, 0.05), tuple(sh_c - back * 0.06 + Vector((0, 0, -0.66))), _noise_mat('sill', '#8A857B', '#5E5B55', 8.0), rot_z=rz)
    box('step', (1.5, 0.42, 0.17), tuple(wall_c - back * 0.21 - side * 0.65 + Vector((0, 0, 0.085))),
        _noise_mat('step', '#7E786E', '#55514B', 6.0, rough=0.9, bump=0.3), rot_z=rz)
    box('step_top', (1.1, 0.34, 0.15), tuple(wall_c - back * 0.17 - side * 0.65 + Vector((0, 0, 0.245))),
        _noise_mat('step2', '#7E786E', '#55514B', 6.0, rough=0.9, bump=0.3), rot_z=rz)
    # the wall lamp (out of frame to the left, high): a warm pool on the wall and the shutter
    point_light('wall_lamp', tuple(wall_c - back * 0.35 - side * 2.2 + Vector((0, 0, 2.6))), hex_lin('#FFB46B'), 45.0, radius=0.05)
    night_sky(0.35)
    sun_light('moon_rim', tuple(back * 0.6 + Vector((0, 0, 0.75))), hex_lin('#B7C3D9'), 0.35, angle_deg=1.5)
    # the camera: three-quarter front from her right, low (her chest height kneeling), 75 mm, f/2
    head = Vector(J['head'])
    fl = Vector(mf)
    cam = camera('covercam')
    cd = cam.data
    cd.lens = 75.0
    res = _res(C, name)
    frame_h = 1.6
    fov = 2 * math.atan(cd.sensor_height / 2 / cd.lens)
    dist = (frame_h / 2) / math.tan(fov / 2)
    mid = (head + fl) / 2
    cam.location = mid + view * dist + Vector((0, 0, 0.25))
    look_at(cam, mid)
    solve_shift(cam, fl, (res[0] * 0.58, res[1] * 0.72), res)
    cd.dof.use_dof = True
    cd.dof.focus_distance = ((head - cam.location).length + (fl - cam.location).length) / 2
    cd.dof.aperture_fstop = 2.0
    cd.dof.aperture_blades = 7
    hx, hy = project(cam, head, res)
    log('%s: flame at %.0f%%, %.0f%%; head at %.0f%%, %.0f%% of the frame' % (
        name, 100 * project(cam, fl, res)[0] / res[0], 100 * project(cam, fl, res)[1] / res[1], 100 * hx / res[0], 100 * hy / res[1]))
    sc = bpy.context.scene
    sc.view_settings.look = 'AgX - Base Contrast'
    C.times[name] = render(_part(C, name + '.png'), res, C.q['cover'], exposure=1.4)
    return _finish(C, name)


def atelier():
    """A dark neutral cyclorama, a soft key from the upper left front, a low cool fill, two narrow rims
    (pipeline/character/stage.py build_atelier, camera on -Y)."""
    import bmesh
    me = bpy.data.meshes.new('sweep')
    bm = bmesh.new()
    prof = [(-14 + i * (17.0 / 24), 0.0) for i in range(25)]
    for i in range(1, 17):
        a = math.radians(90 * i / 16)
        prof.append((3 + 2.5 * math.sin(a), 2.5 - 2.5 * math.cos(a)))
    prof.append((5.5, 9.0))
    rows = [(bm.verts.new((-14, y, z)), bm.verts.new((14, y, z))) for (y, z) in prof]
    for a, b in zip(rows, rows[1:]):
        bm.faces.new((a[0], a[1], b[1], b[0]))
    bm.to_mesh(me)
    bm.free()
    for p in me.polygons:
        p.use_smooth = True
    ob = link(bpy.data.objects.new('sweep', me))
    ob.data.materials.append(mat_flat('sweep', hex_lin('#2B2A29'), rough=0.95, spec=0.2))
    world_gradient('#3A3D42', '#2A2B2D', strength=0.35, cam_hex='#141516', cam_strength=1.0)
    L = [area_light('key', (-2.9, -3.1, 3.5), (0, 0, 1.05), 2.6, (1.0, 0.93, 0.84), 1300),
         area_light('fill', (3.6, -2.6, 0.7), (0, 0, 0.9), 3.2, (0.70, 0.80, 1.0), 170),
         area_light('rim', (1.7, 3.0, 2.9), (0, 0, 1.35), 0.35, (0.86, 0.92, 1.0), 900, size_y=2.4),
         area_light('rim_l', (-2.2, 2.6, 2.2), (0, 0, 1.2), 0.3, (0.86, 0.92, 1.0), 260, size_y=1.8)]
    return ob, L


TURN_VIEWS = (('front', -90.0), ('side', 0.0), ('back', 90.0), ('three-quarter', -45.0))


def frame_turnaround(C, build, name='F5'):
    F = call_build(build, 'turn')
    atelier()
    cam = camera()
    cd = cam.data
    cd.type = 'ORTHO'
    cd.ortho_scale = 2.0
    t = math.radians(5.0)
    cam.location = (0, -12 * math.cos(t), 0.95 + 12 * math.sin(t))
    cam.rotation_euler = (math.radians(90) - t, 0, 0)
    W, H = SIZES[name]
    tile = (int(round(W / 4 * C.q['scale'])), int(round(H * C.q['scale'])))
    paths = []
    C.times[name] = 0.0
    for v, yaw in TURN_VIEWS:
        F.root.rotation_euler.z = math.radians(yaw)
        p = _part(C, '%s_%s.png' % (name, v))
        C.times[name] += render(p, tile, C.q['atelier'], exposure=0.0)
        paths.append(p)
    from PIL import Image
    out = Image.new('RGB', (W, H))
    for i, p in enumerate(paths):
        out.paste(Image.open(p).convert('RGB').resize((W // 4, H), Image.LANCZOS), (i * W // 4, 0))
    return _save(C, name, out)


def frame_head(C, build, name='F6'):
    F = call_build(build, 'turn')
    F.root.rotation_euler.z = math.radians(-45.0)            # three-quarter front to the camera on -Y
    bpy.context.view_layer.update()
    pts = figure_points(F)
    top = max(p.z for p in pts)
    hp = [p for p in pts if p.z > top - 0.24]
    hc = Vector((sum(p.x for p in hp) / len(hp), sum(p.y for p in hp) / len(hp), top - 0.25))
    _, lights = atelier()
    cam = camera()
    cd = cam.data
    cd.lens = 100.0
    frame_h = 0.66
    fov = 2 * math.atan(cd.sensor_height / 2 / cd.lens)
    d = (frame_h / 2) / math.tan(fov / 2)
    p = math.radians(3.0)
    cam.location = hc + Vector((0, -math.cos(p), math.sin(p))) * d
    look_at(cam, hc)
    W, H = SIZES[name]
    tile = (int(round(W / 2 * _scale(C, name))), int(round(H * _scale(C, name))))
    pa, pb = _part(C, name + '_plain.png'), _part(C, name + '_flame.png')
    C.times[name] = render(pa, tile, C.q['head'], exposure=0.0)
    # one low flame: the atelier lamps off, a candle flame at chest height in front of her and to the
    # camera's left (her right), 0.45 m from her face; a faint cool rim from behind
    for l in lights:
        l.data.energy = 0.0
    world_gradient('#141820', '#101216', strength=0.15, cam_hex='#0C0D0F', cam_strength=1.0)
    fp = hc + Vector((-0.30, -0.32, -0.33))
    point_light('low_flame', tuple(fp), hex_lin('#FFB46B'), 2.2, radius=0.012)
    area_light('cool_rim', tuple(hc + Vector((0.9, 1.2, 0.6))), tuple(hc), 0.3, hex_lin('#8FA3C8'), 25.0, size_y=1.0)
    C.times[name] += render(pb, tile, C.q['head'], exposure=0.6)
    from PIL import Image
    out = Image.new('RGB', (W, H))
    out.paste(Image.open(pa).convert('RGB').resize((W // 2, H), Image.LANCZOS), (0, 0))
    out.paste(Image.open(pb).convert('RGB').resize((W // 2, H), Image.LANCZOS), (W // 2, 0))
    return _save(C, name, out)


SIL_POSES = ('stand', 'run', 'jump', 'strike', 'kneel')
SIL_FRAME = {'x0': -1.1, 'x1': 2.1, 'z0': -0.05, 'z1': 2.45}


def frame_silhouettes(C, build, name='F7'):
    from PIL import Image
    fr = SIL_FRAME
    wm, hm = fr['x1'] - fr['x0'], fr['z1'] - fr['z0']
    res = (int(round(wm * SIL_PX_PER_M)), int(round(hm * SIL_PX_PER_M)))
    cells = []
    C.times[name] = 0.0
    for pose in SIL_POSES:
        F = call_build(build, pose)
        if pose == 'stand':
            lo, hi = figure_bounds(F)
            C.meta['silhouette_stand_body_px'] = round((hi.z - max(lo.z, 0.0)) * SIL_PX_PER_M, 1)
            log('%s: standing body %.3f m = %.1f px at %.1f px/m (props such as the pole left out)' % (
                name, hi.z - max(lo.z, 0.0), (hi.z - max(lo.z, 0.0)) * SIL_PX_PER_M, SIL_PX_PER_M))
        for o in F.info.get('exclude_from_silhouette', []):
            o.hide_render = True
        for o in F.objects:
            if o.type == 'LIGHT':
                o.hide_render = True
        vl = bpy.context.view_layer
        vl.material_override = mat_emit('sil_black', (0, 0, 0), 1.0)
        world_gradient('#000000', '#000000', strength=0.0)
        cam = camera()
        cd = cam.data
        cd.type = 'ORTHO'
        cd.ortho_scale = hm
        cam.location = ((fr['x0'] + fr['x1']) / 2, -10.0, (fr['z0'] + fr['z1']) / 2)
        cam.rotation_euler = (math.radians(90), 0, 0)
        p = _part(C, '%s_%s.png' % (name, pose))
        C.times[name] += render(p, res, C.q['sil'], transparent=True)
        cells.append(Image.open(p).convert('RGBA'))
    W, H = SIZES[name]
    out = Image.new('RGB', (W, H), (128, 128, 128))
    ground_row = res[1] - int(round((0 - fr['z0']) * SIL_PX_PER_M))     # the z = 0 row inside a cell
    # crop each cell to its used columns (+ margin), lay them out on a common baseline
    crops = []
    for c in cells:
        a = c.split()[3]
        bb = a.getbbox() or (0, 0, 1, 1)
        crops.append(c.crop((max(0, bb[0] - 6), 0, min(c.width, bb[2] + 6), c.height)))
    gap = 30
    total = sum(c.width for c in crops) + gap * (len(crops) - 1)
    x = (W - total) // 2
    base_big = 400
    for c in crops:
        black = Image.new('RGB', c.size, (0, 0, 0))
        out.paste(black, (x, base_big - ground_row), c.split()[3])
        x += c.width + gap
    k = 40.0 / 194.0
    small = [c.resize((max(1, int(round(c.width * k))), max(1, int(round(c.height * k)))), Image.LANCZOS) for c in crops]
    gap_s = 22
    total = sum(c.width for c in small) + gap_s * (len(small) - 1)
    x = (W - total) // 2
    base_small = 505
    gr_s = int(round(ground_row * k))
    for c in small:
        black = Image.new('RGB', c.size, (0, 0, 0))
        out.paste(black, (x, base_small - gr_s), c.split()[3])
        x += c.width + gap_s
    path = str(Path(C.out) / FILES[name])
    out.save(path)
    C.done[name] = path
    return path


HOUR_POOLS = (
    # name, glass glow, light colour, light kind/placement
    ('tan öncesi / pre-dawn', '#B4A8F0', '#8FA3C8', 'soft'),
    ('öğle / noon', '#FFF2B0', '#FFF3E2', 'high'),
    ('gün batımı / sunset', '#FFB347', '#FF9E5E', 'low'),
)


def frame_hours(C, build, name='F8'):
    from PIL import Image
    W, H = SIZES[name]
    tile = (int(round(W / 3 * C.q['scale'])), int(round(H * C.q['scale'])))
    paths = []
    C.times[name] = 0.0
    for i, (label, glow_hex, light_hex, kind) in enumerate(HOUR_POOLS):
        F = call_build(build, 'stand')
        street()
        night_sky(0.35)
        moon(0.25)
        # the pool's lamp on the wall above her: its glass shows the band, its light is the hour's key
        objs, pl, c = wall_lamp(0.60, z=1.95, watts=0.0, glass_hex='#E8E4DA', glow_hex=glow_hex, glow=2.5, light_hex=light_hex,
                                name='hourlamp')
        bpy.data.objects.remove(pl, do_unlink=True)
        if kind == 'soft':
            # before dawn: a broad, low-contrast cool light from above (the sky's colour)
            area_light('pool', (0.45, -0.6, 3.2), (0.1, 0.0, 0.6), 2.4, hex_lin(light_hex), 160.0)
            exposure = 0.3
        elif kind == 'high':
            # noon: a high, hard white light, short shadows under her
            spot_light('pool', (0.2, -0.4, 6.0), (0.05, 0.0, 0.0), hex_lin(light_hex), 9000.0, angle_deg=34, blend=0.5, radius=0.02)
            exposure = -0.2
        else:
            # sunset: a low amber light raking from the left, long shadow to the right
            spot_light('pool', (-3.2, -1.0, 1.1), (0.3, 0.2, 0.9), hex_lin(light_hex), 6500.0, angle_deg=32, blend=0.6, radius=0.03)
            exposure = 0.2
        cam = camera()
        game_camera(cam, 0.0)
        cam.data.lens *= 2.6
        solve_shift(cam, (0.25, 0.0, 1.0), (tile[0] / 2, tile[1] * 0.52), tile)
        p = _part(C, '%s_%d.png' % (name, i))
        C.times[name] += render(p, tile, C.q['hours'], exposure=exposure)
        paths.append(p)
    out = Image.new('RGB', (W, H))
    for i, p in enumerate(paths):
        out.paste(Image.open(p).convert('RGB').resize((W // 3, H), Image.LANCZOS), (i * W // 3, 0))
    return _save(C, name, out)


# ---------------------------------------------------------------------------------------------
# output
# ---------------------------------------------------------------------------------------------

def _finish(C, name):
    from PIL import Image
    im = Image.open(_part(C, name + '.png')).convert('RGB')
    if im.size != SIZES[name]:
        im = im.resize(SIZES[name], Image.LANCZOS)
    return _save(C, name, im)


def _save(C, name, im):
    path = str(Path(C.out) / FILES[name])
    im.save(path, quality=92)
    C.done[name] = path
    return path


def _font(size, kind='ui'):
    from PIL import ImageFont
    return ImageFont.truetype(str(Path(FONTS) / ('title.ttf' if kind == 'title' else 'ui.ttf')), size)


def contact_sheet(out_dir, label='', meta=None):
    """sheet.jpg: the eight frames in a 4 x 2 grid with small Turkish / English captions."""
    from PIL import Image, ImageDraw
    W = 2400
    cw, pad, top = 570, 24, 96
    thumbs = []
    for k in ('F1', 'F2', 'F3', 'F4', 'F5', 'F6', 'F7', 'F8'):
        p = Path(out_dir) / FILES[k]
        if not p.exists():
            thumbs.append((k, None))
            continue
        im = Image.open(p).convert('RGB')
        s = min(cw / im.width, 340 / im.height)
        thumbs.append((k, im.resize((int(im.width * s), int(im.height * s)), Image.LANCZOS)))
    rowh = 340 + 70
    H = top + 2 * rowh + pad
    sheet = Image.new('RGB', (W, H), (24, 23, 22))
    d = ImageDraw.Draw(sheet)
    d.text((pad, 28), label, font=_font(40, 'title'), fill=(232, 226, 214))
    for i, (k, im) in enumerate(thumbs):
        r, c = divmod(i, 4)
        x0 = pad + c * (cw + pad)
        y0 = top + r * rowh
        if im is not None:
            sheet.paste(im, (x0 + (cw - im.width) // 2, y0 + (340 - im.height) // 2))
        tr, en = CAPTIONS[k]
        d.text((x0, y0 + 348), '%s  %s' % (k, tr), font=_font(24), fill=(220, 214, 200))
        d.text((x0, y0 + 376), en, font=_font(20), fill=(150, 146, 138))
    path = str(Path(out_dir) / 'sheet.jpg')
    sheet.save(path, quality=90)
    return path


def render_all(build, key, out_dir, quality='draft', only=None):
    """Render F1..F8 and sheet.jpg for the designer's build(pose) into out_dir. Returns a dict of paths
    and timings (also written to out_dir/parts/frames.json)."""
    if quality not in QUALITY:
        raise ValueError("quality: 'draft' or 'final'")
    if os.environ.get('SUNTURN_RENDER_QUALITY') and quality == 'draft':
        log('SUNTURN_RENDER_QUALITY=%s multiplies the draft sample counts' % QUALITY_MUL)
    k = key if isinstance(key, dict) else {'id': str(key)}
    C = Ctx()
    C.q = QUALITY[quality]
    global _DIFFUSE_BOUNCES
    _DIFFUSE_BOUNCES = C.q.get('diffuse_bounces')
    C.out = str(Path(out_dir))
    C.parts = str(Path(out_dir) / 'parts')
    Path(C.parts).mkdir(parents=True, exist_ok=True)
    C.kneel_props = tuple(k.get('kneel_props', ('lantern',)))
    C.lantern_lit = bool(k.get('lantern_lit', True))
    C.times, C.done, C.meta = {}, {}, {}
    want = set(only) if only else set(FILES)
    t0 = time.time()
    steps = [
        ('F1', lambda: frame_street(C, build, 'stand', 'F1')),
        ('F2', lambda: frame_street(C, build, 'run', 'F2')),
        ('F3', lambda: frame_street(C, build, 'stand', 'F3', day=True)),
        ('F4', lambda: frame_cover(C, build)),
        ('F5', lambda: frame_turnaround(C, build)),
        ('F6', lambda: frame_head(C, build)),
        ('F7', lambda: frame_silhouettes(C, build)),
        ('F8', lambda: frame_hours(C, build)),
    ]
    for n, fn in steps:
        if n in want:
            t = time.time()
            fn()
            log('%s done in %.1f s (render %.1f s)' % (n, time.time() - t, C.times.get(n, 0.0)))
    label = k.get('label') or k['id']
    sheet = contact_sheet(C.out, label)
    total = time.time() - t0
    log('all frames in %.1f s (%s)' % (total, quality))
    rec = {'key': k, 'quality': quality, 'device': DEVICE, 'quality_mul': QUALITY_MUL, 'files': C.done, 'sheet': sheet,
           'render_s': {n: round(v, 1) for n, v in C.times.items()}, 'total_s': round(total, 1), 'measured': C.meta,
           'joint_notes': joints.report(), 'log': LOG[-80:]}
    with open(Path(C.parts) / 'frames.json', 'w', encoding='utf-8') as f:
        json.dump(rec, f, indent=1, ensure_ascii=False, default=str)
    return rec
