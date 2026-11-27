"""Render settings, sky/world, moods and the game camera (TECH_SPEC 7 and 8)."""
import math

import bpy
from mathutils import Vector

# --------------------------------------------------------------------------------------------
# moods: all lighting numbers in one table (a production toolkit would read these from the
# chapter's mood keyframes)
# --------------------------------------------------------------------------------------------
MOODS = {
    'dawn': dict(
        sun_dir=(-0.85, 0.28, 0.24),        # direction the light TRAVELS FROM (towards the sun)
        sun_color=(1.0, 0.62, 0.36), sun_strength=4.2, sun_angle=2.5,
        sky_top=(0.20, 0.26, 0.52), sky_mid=(0.62, 0.46, 0.55), sky_hor=(0.95, 0.66, 0.46),
        amb_color=(0.42, 0.40, 0.62), amb_strength=0.85,
        haze=(0.80, 0.60, 0.62), haze_emit=0.45, exposure=0.1,
        window=1.6, lantern=0.45, candle=0.35, stars=0.0, moon=False,
        cloud_tint=(1.0, 0.78, 0.68), cloud_emit=0.9, mist=0.85,
    ),
    'night': dict(
        sun_dir=(0.45, 0.55, 0.70),
        sun_color=(0.55, 0.68, 1.0), sun_strength=0.32, sun_angle=1.0,
        sky_top=(0.010, 0.016, 0.055), sky_mid=(0.030, 0.050, 0.13), sky_hor=(0.07, 0.10, 0.22),
        amb_color=(0.10, 0.14, 0.30), amb_strength=0.30,
        haze=(0.10, 0.14, 0.27), exposure=1.3,
        window=6.0, lantern=1.0, candle=1.0, stars=1.0, moon=True,
        cloud_tint=(0.25, 0.31, 0.5), cloud_emit=0.18, mist=0.25,
    ),
    'noon': dict(
        sun_dir=(-0.35, -0.45, 0.85),
        sun_color=(1.0, 0.96, 0.88), sun_strength=6.0, sun_angle=2.0,
        sky_top=(0.22, 0.42, 0.85), sky_mid=(0.48, 0.66, 0.92), sky_hor=(0.80, 0.86, 0.92),
        amb_color=(0.50, 0.62, 0.90), amb_strength=0.9,
        haze=(0.72, 0.80, 0.90), exposure=-0.45,
        window=0.0, lantern=0.0, candle=0.15, stars=0.0, moon=False,
        cloud_tint=(1.0, 1.0, 1.0), cloud_emit=1.15, mist=0.0,
    ),
}


def setup_render(res=(1600, 900), samples=64, threads=2, exposure=0.0, look='AgX - Medium High Contrast'):
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = samples
    sc.cycles.use_adaptive_sampling = True
    sc.cycles.adaptive_threshold = 0.02
    sc.cycles.use_denoising = True
    try:
        sc.cycles.denoiser = 'OPENIMAGEDENOISE'
    except Exception:
        pass
    sc.cycles.max_bounces = 6
    sc.cycles.diffuse_bounces = 3
    sc.cycles.glossy_bounces = 2
    sc.cycles.transmission_bounces = 2
    sc.cycles.transparent_max_bounces = 48
    sc.cycles.sample_clamp_indirect = 6.0
    sc.cycles.light_sampling_threshold = 0.01
    sc.render.threads_mode = 'FIXED'
    sc.render.threads = threads
    sc.render.resolution_x, sc.render.resolution_y = res
    sc.render.resolution_percentage = 100
    sc.render.film_transparent = False
    sc.render.image_settings.file_format = 'PNG'
    sc.view_settings.view_transform = 'AgX'
    try:
        sc.view_settings.look = look
    except Exception:
        pass
    sc.cycles.film_exposure = 2 ** exposure if False else 1.0
    sc.view_settings.exposure = exposure


def world_sky(mood, stars=0.0):
    """Gradient sky seen by the camera, plus a separate (tinted) ambient for lighting.
    Light Path 'Is Camera Ray' splits them: what you see vs. what lights the scene."""
    m = MOODS[mood] if isinstance(mood, str) else mood
    w = bpy.data.worlds.new('sky_' + (mood if isinstance(mood, str) else 'x'))
    bpy.context.scene.world = w
    nt = w.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = nt.nodes.new('ShaderNodeOutputWorld')
    tc = nt.nodes.new('ShaderNodeTexCoord')
    sep = nt.nodes.new('ShaderNodeSeparateXYZ')
    nt.links.new(tc.outputs['Generated'], sep.inputs[0])
    ramp = nt.nodes.new('ShaderNodeValToRGB')
    nt.links.new(sep.outputs['Z'], ramp.inputs[0])
    cr = ramp.color_ramp
    cr.elements[0].position = 0.0; cr.elements[0].color = (*m['sky_hor'], 1)
    cr.elements[1].position = 0.45; cr.elements[1].color = (*m['sky_top'], 1)
    e = cr.elements.new(0.12); e.color = (*m['sky_mid'], 1)
    sky_bg = nt.nodes.new('ShaderNodeBackground')
    col_socket = ramp.outputs['Color']
    if stars > 0:
        vor = nt.nodes.new('ShaderNodeTexVoronoi')
        vor.feature = 'F1'
        vor.inputs['Scale'].default_value = 420.0
        nt.links.new(tc.outputs['Generated'], vor.inputs['Vector'])
        mr = nt.nodes.new('ShaderNodeMapRange')
        mr.inputs['From Min'].default_value = 0.035
        mr.inputs['From Max'].default_value = 0.0
        mr.inputs['To Min'].default_value = 0.0
        mr.inputs['To Max'].default_value = 1.0
        nt.links.new(vor.outputs['Distance'], mr.inputs['Value'])
        # random brightness per star
        rmul = nt.nodes.new('ShaderNodeMath'); rmul.operation = 'MULTIPLY'
        nt.links.new(mr.outputs['Result'], rmul.inputs[0])
        pw = nt.nodes.new('ShaderNodeMath'); pw.operation = 'POWER'; pw.inputs[1].default_value = 3.0
        nt.links.new(vor.outputs['Color'], pw.inputs[0])  # colour -> float (avg)
        nt.links.new(pw.outputs[0], rmul.inputs[1])
        # fade towards horizon
        fade = nt.nodes.new('ShaderNodeMapRange')
        fade.inputs['From Min'].default_value = 0.02; fade.inputs['From Max'].default_value = 0.2
        nt.links.new(sep.outputs['Z'], fade.inputs['Value'])
        mul2 = nt.nodes.new('ShaderNodeMath'); mul2.operation = 'MULTIPLY'
        nt.links.new(rmul.outputs[0], mul2.inputs[0]); nt.links.new(fade.outputs['Result'], mul2.inputs[1])
        mul3 = nt.nodes.new('ShaderNodeMath'); mul3.operation = 'MULTIPLY'; mul3.inputs[1].default_value = 6.0 * stars
        nt.links.new(mul2.outputs[0], mul3.inputs[0])
        add = nt.nodes.new('ShaderNodeMix'); add.data_type = 'RGBA'; add.blend_type = 'ADD'
        add.inputs['Factor'].default_value = 1.0
        nt.links.new(ramp.outputs['Color'], add.inputs['A'])
        starcol = nt.nodes.new('ShaderNodeMix'); starcol.data_type = 'RGBA'; starcol.blend_type = 'MULTIPLY'
        starcol.inputs['Factor'].default_value = 1.0
        starcol.inputs['A'].default_value = (0.9, 0.93, 1.0, 1)
        nt.links.new(mul3.outputs[0], starcol.inputs['B'])
        nt.links.new(starcol.outputs['Result'], add.inputs['B'])
        col_socket = add.outputs['Result']
    nt.links.new(col_socket, sky_bg.inputs['Color'])
    sky_bg.inputs['Strength'].default_value = 1.0
    amb = nt.nodes.new('ShaderNodeBackground')
    amb.inputs['Color'].default_value = (*m['amb_color'], 1)
    amb.inputs['Strength'].default_value = m['amb_strength']
    lp = nt.nodes.new('ShaderNodeLightPath')
    mix = nt.nodes.new('ShaderNodeMixShader')
    nt.links.new(lp.outputs['Is Camera Ray'], mix.inputs['Fac'])
    nt.links.new(amb.outputs['Background'], mix.inputs[1])
    nt.links.new(sky_bg.outputs['Background'], mix.inputs[2])
    nt.links.new(mix.outputs['Shader'], out.inputs['Surface'])
    return w


def add_sun(mood):
    m = MOODS[mood] if isinstance(mood, str) else mood
    ld = bpy.data.lights.new('sun', 'SUN')
    ld.energy = m['sun_strength']
    ld.color = m['sun_color']
    ld.angle = math.radians(m['sun_angle'])
    ob = bpy.data.objects.new('sun', ld)
    bpy.context.scene.collection.objects.link(ob)
    d = Vector(m['sun_dir']).normalized()
    # light points along -Z of the object; aim it from d toward origin
    ob.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
    return ob


def point_light(name, loc, color, power, radius=0.05):
    ld = bpy.data.lights.new(name, 'POINT')
    ld.energy = power; ld.color = color
    ld.shadow_soft_size = radius
    ob = bpy.data.objects.new(name, ld)
    ob.location = loc
    bpy.context.scene.collection.objects.link(ob)
    return ob


def area_light(name, loc, rot, size, color, power):
    ld = bpy.data.lights.new(name, 'AREA')
    ld.energy = power; ld.color = color; ld.size = size
    ob = bpy.data.objects.new(name, ld)
    ob.location = loc; ob.rotation_euler = rot
    ob.visible_camera = False
    bpy.context.scene.collection.objects.link(ob)
    return ob


def game_camera(target_x=0.0, path_y=0.0, dist=16.0, height=2.6, look_h=1.6, vfov=24.7, sensor=360.0,
                fstop=1.4, focus_y=0.0, name='game_cam'):
    """TECH_SPEC 8: 16 m from the play plane, 2.6 m high, aimed at 1.6 m above the path,
    vertical FOV 24.7 deg, DOF focused on the play plane with a large virtual sensor."""
    cd = bpy.data.cameras.new(name)
    cd.sensor_fit = 'VERTICAL'
    cd.sensor_height = sensor * 9 / 16
    cd.sensor_width = sensor
    cd.lens_unit = 'FOV'
    cd.angle_y = math.radians(vfov)
    cd.clip_start = 0.5; cd.clip_end = 2000
    cd.dof.use_dof = True
    cd.dof.aperture_fstop = fstop
    ob = bpy.data.objects.new(name, cd)
    bpy.context.scene.collection.objects.link(ob)
    ob.location = (target_x, path_y - dist, height)
    tgt = Vector((target_x, path_y, look_h))
    ob.rotation_euler = (tgt - ob.location).to_track_quat('-Z', 'Y').to_euler()
    cam_fwd = (tgt - Vector(ob.location)).normalized()
    # focus distance along view axis to the play plane (y = focus_y)
    cd.dof.focus_distance = (focus_y - ob.location.y) / cam_fwd.y
    bpy.context.scene.camera = ob
    return ob


def render(path):
    sc = bpy.context.scene
    sc.render.filepath = path
    bpy.ops.render.render(write_still=True)
