"""Render settings, colour management and a neutral studio rig (style C)."""
import math
import bpy
from mathutils import Vector


def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def setup_render(res=(1600, 900), samples=96, exposure=0.0, look='AgX - Medium High Contrast', threads=2):
    sc = bpy.context.scene
    r = sc.render
    r.engine = 'CYCLES'
    r.resolution_x, r.resolution_y = res
    r.resolution_percentage = 100
    r.threads_mode = 'FIXED'
    r.threads = threads
    r.film_transparent = False
    r.image_settings.file_format = 'PNG'
    c = sc.cycles
    c.device = 'CPU'
    c.samples = samples
    c.use_adaptive_sampling = True
    c.adaptive_threshold = 0.02
    c.use_denoising = True
    try:
        c.denoiser = 'OPENIMAGEDENOISE'
    except Exception:
        pass
    c.max_bounces = 6
    c.diffuse_bounces = 3
    c.glossy_bounces = 2
    c.transmission_bounces = 2
    c.transparent_max_bounces = 16
    c.volume_bounces = 0
    c.caustics_reflective = False
    c.caustics_refractive = False
    c.sample_clamp_indirect = 6.0
    c.blur_glossy = 1.0
    sc.view_settings.view_transform = 'AgX'
    sc.view_settings.look = look
    sc.view_settings.exposure = exposure
    return sc


def world_color(col, strength=1.0):
    w = bpy.data.worlds.new('World')
    bpy.context.scene.world = w
    bg = w.node_tree.nodes['Background']
    bg.inputs['Color'].default_value = (*col, 1)
    bg.inputs['Strength'].default_value = strength
    return w


def world_gradient(zenith, horizon, ground, strength=1.0):
    """Ambient dome: zenith/horizon/ground colours (only lights the set; the visible sky is a card)."""
    w = bpy.data.worlds.new('World')
    bpy.context.scene.world = w
    nt = w.node_tree
    bg = nt.nodes['Background']
    tc = nt.nodes.new('ShaderNodeTexCoord')
    sep = nt.nodes.new('ShaderNodeSeparateXYZ')
    ramp = nt.nodes.new('ShaderNodeValToRGB')
    mr = nt.nodes.new('ShaderNodeMapRange')
    mr.inputs['From Min'].default_value = -1
    mr.inputs['From Max'].default_value = 1
    nt.links.new(tc.outputs['Generated'], sep.inputs[0])
    # generated coords on world = view direction
    nt.links.new(tc.outputs['Generated'], sep.inputs[0])
    nt.links.new(sep.outputs['Z'], mr.inputs['Value'])
    nt.links.new(mr.outputs['Result'], ramp.inputs['Fac'])
    cr = ramp.color_ramp
    cr.elements[0].position = 0.40; cr.elements[0].color = (*ground, 1)
    e = cr.elements.new(0.5); e.color = (*horizon, 1)
    cr.elements[-1].position = 0.85; cr.elements[-1].color = (*zenith, 1)
    nt.links.new(ramp.outputs['Color'], bg.inputs['Color'])
    bg.inputs['Strength'].default_value = strength
    return w


def sun(name, direction_from, color, strength, angle_deg=2.5):
    """direction_from: vector pointing FROM the scene TOWARD the light."""
    l = bpy.data.lights.new(name, 'SUN')
    l.energy = strength
    l.color = color
    l.angle = math.radians(angle_deg)
    o = bpy.data.objects.new(name, l)
    d = Vector(direction_from).normalized()
    o.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
    bpy.context.scene.collection.objects.link(o)
    return o


def point(name, loc, color, watts, radius=0.05):
    l = bpy.data.lights.new(name, 'POINT')
    l.energy = watts
    l.color = color
    l.shadow_soft_size = radius
    o = bpy.data.objects.new(name, l)
    o.location = loc
    bpy.context.scene.collection.objects.link(o)
    return o


def area(name, loc, color, watts, size=1.0, aim=None, shape='SQUARE', size_y=None):
    l = bpy.data.lights.new(name, 'AREA')
    l.energy = watts
    l.color = color
    l.size = size
    if size_y:
        l.shape = 'RECTANGLE'; l.size_y = size_y
    o = bpy.data.objects.new(name, l)
    o.location = loc
    if aim is not None:
        d = Vector(aim) - Vector(loc)
        o.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
    bpy.context.scene.collection.objects.link(o)
    return o


def camera(name, loc, target, vfov_deg=24.7, sensor_h=36.0, fstop=None, focus=None):
    c = bpy.data.cameras.new(name)
    c.sensor_fit = 'VERTICAL'
    c.sensor_height = sensor_h
    c.sensor_width = sensor_h * 16 / 9
    c.lens = (sensor_h / 2) / math.tan(math.radians(vfov_deg) / 2)
    c.clip_start = 0.1
    c.clip_end = 2000
    o = bpy.data.objects.new(name, c)
    o.location = loc
    d = Vector(target) - Vector(loc)
    o.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
    bpy.context.scene.collection.objects.link(o)
    bpy.context.scene.camera = o
    if fstop:
        c.dof.use_dof = True
        c.dof.aperture_fstop = fstop
        c.dof.focus_distance = focus if focus else d.length
        c.dof.aperture_blades = 7
    return o


def studio(target=(0, 0, 1), dist=8.0, height=None, res=(800, 800), vfov=30, yaw=-20, backdrop=(0.62, 0.6, 0.58)):
    """Neutral three-point rig + curved paper backdrop sweep."""
    import kit as K
    tgt = Vector(target)
    h = tgt.z + (height if height is not None else dist * 0.18)
    a = math.radians(yaw)
    loc = tgt + Vector((math.sin(a) * dist, -math.cos(a) * dist, 0))
    loc.z = h
    camera('cam', loc, tgt, vfov_deg=vfov)
    world_color((0.55, 0.58, 0.66), 0.5)
    sun('key', (-0.6, -0.7, 0.75), (1.0, 0.92, 0.82), 3.2, angle_deg=6)
    area('fill', (6, -6, 3), (0.8, 0.86, 1.0), 400, size=6, aim=tuple(tgt))
    area('rim', (2, 8, 6), (1.0, 0.95, 0.9), 500, size=4, aim=tuple(tgt))
    # sweep
    bm = K.lathe([(0, 0)], 4) if False else None
    import bmesh
    me = bpy.data.meshes.new('sweep')
    bmm = bmesh.new()
    W = 60
    rows = []
    for i in range(13):
        t = i / 12
        ang = t * math.pi / 2
        y = 6 + 8 * math.sin(ang) if i else -20
        z = 8 - 8 * math.cos(ang) if i else 0
        y = -20 + 26 * t if i < 1 else 6 + 8 * math.sin(ang)
        rows.append([bmm.verts.new((-W, y, z)), bmm.verts.new((W, y, z))])
    rows.insert(0, [bmm.verts.new((-W, -30, 0)), bmm.verts.new((W, -30, 0))])
    for i in range(len(rows) - 1):
        bmm.faces.new((rows[i][0], rows[i][1], rows[i + 1][1], rows[i + 1][0]))
    for f in bmm.faces:
        f.smooth = True
    bmm.to_mesh(me)
    o = bpy.data.objects.new('sweep', me)
    o.location = (tgt.x, tgt.y, 0)
    m = K.mat_opaque('sweep_m', None, color=backdrop, rough=0.95)
    me.materials.append(m)
    bpy.context.scene.collection.objects.link(o)
