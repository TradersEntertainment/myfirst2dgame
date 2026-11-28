"""The neutral studio of character.mvinput (runs inside bpy): an even, shadowless-on-the-ground light, a
plain mid-grey backdrop, orthographic turntable views and a few perspective close-ups for the checks.

It does not import the board's stage module (that file changes on its own schedule); it shares only
the environment variables with it:

  SUNTURN_RENDER_DEVICE   CPU (default: two threads, for the shared Linux machine) or GPU (OptiX, then
                          CUDA, HIP, Metal, oneAPI; all threads)
  SUNTURN_RENDER_QUALITY  multiplies every sample count (default 1.0)

Conventions: metres, Z up, the figure's front on -Y, her left on +X, feet on z = 0. Views are made by
turning the figure on a turntable in front of a fixed camera and fixed lights, so every view is lit the
same way: two large soft area lights left and right of the camera plus an even ambient, no ground, no
rim, no depth of field.
"""
import math
import os
import time

import bpy
import numpy as np
from mathutils import Matrix, Vector

from . import common

THREADS = 2
DEVICE = os.environ.get('SUNTURN_RENDER_DEVICE', 'CPU').strip().upper()
QUALITY = float(os.environ.get('SUNTURN_RENDER_QUALITY', '1.0') or 1.0)
LOG = []
_GPU = None

BACKDROP = '#808080'
# the turntable angle of each generator view: the figure is turned by this many degrees about Z (counter-
# clockwise seen from above) in front of a camera that stands on -Y. At 90 her front points to screen
# right and the camera sees her RIGHT side; at 270 she faces screen left and it sees her LEFT side.
# 'left' is the view of HER left side, 'right' the view of her right side.
VIEW_YAW = {'front': 0.0, 'left': 270.0, 'back': 180.0, 'right': 90.0}
GAME_YAW = 65.0     # how the board's world frames stand her: facing screen right, turned 25 deg to the camera


def log(msg):
    LOG.append(msg)
    print('[mvinput]', msg, flush=True)


def _setup_gpu():
    """Enable the first GPU backend that has devices. Returns its name or None."""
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


def reset():
    """An empty scene set up for Cycles, with the display transform that shows a colour as it is
    ('Standard'): the backdrop must come out as exactly #808080 and the palette close to its numbers."""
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
    sc.cycles.max_bounces = 4
    sc.cycles.diffuse_bounces = 2
    sc.cycles.glossy_bounces = 1
    sc.cycles.transmission_bounces = 2
    sc.cycles.transparent_max_bounces = 4
    sc.cycles.volume_bounces = 0
    sc.cycles.caustics_reflective = False
    sc.cycles.caustics_refractive = False
    sc.cycles.blur_glossy = 1.0
    sc.render.film_transparent = False
    sc.render.image_settings.file_format = 'PNG'
    sc.render.image_settings.color_depth = '8'
    sc.render.image_settings.compression = 60
    sc.render.dither_intensity = 0.0
    sc.render.use_persistent_data = False
    sc.view_settings.view_transform = 'Standard'
    sc.view_settings.look = 'None'
    sc.view_settings.exposure = 0.0
    sc.view_settings.gamma = 1.0
    sc.render.resolution_percentage = 100
    sc.world = bpy.data.worlds.new('world')
    return sc


def render(path, res, samples, transparent=False):
    sc = bpy.context.scene
    sc.render.resolution_x, sc.render.resolution_y = int(res[0]), int(res[1])
    sc.cycles.samples = max(1, int(round(samples * QUALITY)))
    sc.render.film_transparent = transparent
    sc.render.image_settings.color_mode = 'RGBA' if transparent else 'RGB'
    sc.render.filepath = path
    t = time.time()
    bpy.ops.render.render(write_still=True)
    log('rendered %s %dx%d %d spp in %.1f s' % (os.path.basename(path), res[0], res[1], sc.cycles.samples, time.time() - t))
    return path


# ---------------------------------------------------------------------------------------------
# world, lights, cameras
# ---------------------------------------------------------------------------------------------

def world_flat(light_hex='#FFFFFF', strength=0.5, camera_hex=BACKDROP):
    """An even ambient from every direction; the camera sees a flat colour instead (the backdrop)."""
    w = bpy.context.scene.world
    nt = w.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    bg = nt.nodes.new('ShaderNodeBackground')
    bg.inputs['Color'].default_value = (*common.hex_to_linear(light_hex), 1)
    bg.inputs['Strength'].default_value = strength
    bg2 = nt.nodes.new('ShaderNodeBackground')
    bg2.inputs['Color'].default_value = (*common.hex_to_linear(camera_hex), 1)
    bg2.inputs['Strength'].default_value = 1.0
    lp = nt.nodes.new('ShaderNodeLightPath')
    mix = nt.nodes.new('ShaderNodeMixShader')
    out = nt.nodes.new('ShaderNodeOutputWorld')
    nt.links.new(lp.outputs['Is Camera Ray'], mix.inputs[0])
    nt.links.new(bg.outputs[0], mix.inputs[1])
    nt.links.new(bg2.outputs[0], mix.inputs[2])
    nt.links.new(mix.outputs[0], out.inputs['Surface'])


def look_at(ob, target):
    d = Vector(target) - ob.location
    ob.rotation_mode = 'XYZ'
    ob.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()


def area_light(name, loc, target, size, color, power, size_y=None):
    ld = bpy.data.lights.new(name, 'AREA')
    ld.energy = power
    ld.color = color
    if size_y is not None:
        ld.shape = 'RECTANGLE'
        ld.size = size
        ld.size_y = size_y
    else:
        ld.shape = 'DISK'
        ld.size = size
    o = bpy.data.objects.new(name, ld)
    bpy.context.scene.collection.objects.link(o)
    o.location = loc
    look_at(o, target)
    return o


def sun_light(name, direction_to_sun, color, strength, angle_deg=1.0):
    ld = bpy.data.lights.new(name, 'SUN')
    ld.energy = strength
    ld.color = color
    ld.angle = math.radians(angle_deg)
    o = bpy.data.objects.new(name, ld)
    bpy.context.scene.collection.objects.link(o)
    d = Vector(direction_to_sun).normalized()
    o.rotation_mode = 'XYZ'
    o.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
    return o


# the neutral light: measured on a grey card (see README, "mvinput"): a card of albedo #808080 facing
# the camera renders within 2/255 of #808080
NEUTRAL = {'ambient': 0.62, 'area_w': 62.0, 'area_size': 3.2, 'area_at': (3.1, -3.4, 1.15), 'aim_z': 0.85}


def neutral_light(k=1.0):
    """Two large soft area lights left and right of the camera and an even ambient. No ground: nothing
    can throw a shadow on the backdrop. Returns the light objects."""
    P = NEUTRAL
    world_flat(strength=P['ambient'] * k)
    x, y, z = P['area_at']
    a = area_light('soft_l', (-x, y, z), (0, 0, P['aim_z']), P['area_size'], (1, 1, 1), P['area_w'] * k)
    b = area_light('soft_r', (x, y, z), (0, 0, P['aim_z']), P['area_size'], (1, 1, 1), P['area_w'] * k)
    return [a, b]


def camera(name='cam'):
    cd = bpy.data.cameras.new(name)
    cam = bpy.data.objects.new(name, cd)
    bpy.context.scene.collection.objects.link(cam)
    bpy.context.scene.camera = cam
    cd.sensor_fit = 'VERTICAL'
    cd.sensor_height = 24.0
    cd.sensor_width = 36.0
    cd.clip_start = 0.05
    cd.clip_end = 200.0
    cd.dof.use_dof = False
    return cam


def ortho_camera(cam, centre, frame_h, dist=12.0):
    """Orthographic, horizontal, standing on -Y, looking +Y at `centre` (x, z); frame_h metres tall."""
    cd = cam.data
    cd.type = 'ORTHO'
    cd.sensor_fit = 'VERTICAL'
    cd.ortho_scale = frame_h
    cam.location = (centre[0], -dist, centre[1])
    cam.rotation_mode = 'XYZ'
    cam.rotation_euler = (math.radians(90), 0, 0)
    cd.shift_x = cd.shift_y = 0.0
    cd.dof.use_dof = False


def persp_camera(cam, target, yaw_deg, frame_h, lens=100.0, pitch_deg=0.0):
    """A long lens that frames frame_h metres around `target`, from the front (-Y) turned by yaw about
    the target and raised by pitch (positive: the camera looks down)."""
    cd = cam.data
    cd.type = 'PERSP'
    cd.sensor_fit = 'VERTICAL'
    cd.lens = lens
    fov = 2 * math.atan(cd.sensor_height / 2 / lens)
    d = (frame_h / 2) / math.tan(fov / 2)
    y = math.radians(yaw_deg)
    p = math.radians(pitch_deg)
    dirv = Vector((-math.sin(y), -math.cos(y), 0)) * math.cos(p) + Vector((0, 0, math.sin(p)))
    cam.location = Vector(target) + dirv * d
    look_at(cam, target)
    cd.shift_x = cd.shift_y = 0.0
    cd.dof.use_dof = False


def empty(name, parent=None):
    e = bpy.data.objects.new(name, None)
    bpy.context.scene.collection.objects.link(e)
    if parent is not None:
        e.parent = parent
    return e


def turntable(objs, name='turn'):
    """Parent the objects (kept where they are) to an empty at the origin; turn it with set_yaw."""
    t = empty(name)
    bpy.context.view_layer.update()
    for o in objs:
        if o.parent is None:
            mw = o.matrix_world.copy()
            o.parent = t
            o.matrix_world = mw
    bpy.context.view_layer.update()
    return t


def set_yaw(turn, deg):
    turn.rotation_euler = (0, 0, math.radians(deg))
    bpy.context.view_layer.update()


def rot_z(p, deg):
    r = math.radians(deg)
    c, s = math.cos(r), math.sin(r)
    p = np.asarray(p, dtype=float)
    return np.array([c * p[0] - s * p[1], s * p[0] + c * p[1], p[2]])


def mat_flat(name, hexcol, rough=0.85, spec=0.3):
    m = bpy.data.materials.new(name)
    b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*common.hex_to_linear(hexcol), 1)
    b.inputs['Roughness'].default_value = rough
    if 'Specular IOR Level' in b.inputs:
        b.inputs['Specular IOR Level'].default_value = spec
    return m


def mat_emit(name, color_lin, strength=1.0):
    m = bpy.data.materials.new(name)
    try:
        m.cycles.emission_sampling = 'NONE'
    except (AttributeError, TypeError):
        pass
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    e = nt.nodes.new('ShaderNodeEmission')
    e.inputs['Color'].default_value = (*color_lin, 1)
    e.inputs['Strength'].default_value = strength
    o = nt.nodes.new('ShaderNodeOutputMaterial')
    nt.links.new(e.outputs[0], o.inputs['Surface'])
    return m


def silhouette_override(on=True):
    """Everything renders as flat black (use with a transparent film)."""
    vl = bpy.context.view_layer
    if on:
        vl.material_override = bpy.data.materials.get('sil_black') or mat_emit('sil_black', (0, 0, 0), 1.0)
    else:
        vl.material_override = None


def world_points(objs):
    """World-space vertices of mesh objects as they are evaluated now (modifiers and poses included)."""
    dg = bpy.context.evaluated_depsgraph_get()
    pts = []
    for o in objs:
        if o.type != 'MESH':
            continue
        ev = o.evaluated_get(dg)
        me = ev.to_mesh()
        co = np.empty(len(me.vertices) * 3)
        me.vertices.foreach_get('co', co)
        co = co.reshape(-1, 3)
        mw = np.array(o.matrix_world)
        pts.append(co @ mw[:3, :3].T + mw[:3, 3])
        ev.to_mesh_clear()
    return np.concatenate(pts) if pts else np.zeros((0, 3))


def mat_vertex_colour(name, attribute='Col', rough=0.6, spec=0.3, fallback_hex='#AF9374'):
    """A material whose base colour is the mesh's own colour attribute (the band over the neck seam
    takes its colours from the skins it joins)."""
    m = bpy.data.materials.new(name)
    nt = m.node_tree
    b = nt.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*common.hex_to_linear(fallback_hex), 1)
    b.inputs['Roughness'].default_value = rough
    if 'Specular IOR Level' in b.inputs:
        b.inputs['Specular IOR Level'].default_value = spec
    at = nt.nodes.new('ShaderNodeVertexColor')
    at.layer_name = attribute
    nt.links.new(at.outputs['Color'], b.inputs['Base Color'])
    return m
