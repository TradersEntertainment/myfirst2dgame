"""One street frame, one command (from pipeline/):

    python -m previz.street.render --light gurup --size 1920 --out ../previews/street/sokak_gurup.jpg
    python -m previz.street.render --light varis --size 1920 --out ../previews/street/sokak_varis.jpg

--light gurup : Friday 8 October 2004, 18:35; the sun (alt 1.1 deg, az 262) just behind the western
                houses on the LEFT; the street in shadow, the high walls and the tower still pink.
--light varis : Thursday 7 October 2004, 05:17; the waning moon high in the east (upper RIGHT), the
                first paleness low on the right; the town asleep: only the bakery and his lantern.
Options: --samples N (times SUNTURN_RENDER_QUALITY), --size W (16:9), --exr path, --blend path, --no-render.
Device from SUNTURN_RENDER_DEVICE (CPU default, 3 threads), see common.py. Output: the graded JPEG, and
<out>.exr (linear, with depth) unless --exr is given.
"""
import argparse
import math
import os
import random
import sys
import time

from . import common as C


# ------------------------------------------------------------------------------------------------
# the moments (art decisions are named; physics from pipeline/sky where it applies)
# ------------------------------------------------------------------------------------------------
LIGHTS = {
    'gurup': dict(
        sky_strength=0.4,            # the street sits in the hill's shadow: less of the sky reaches it
        sun_hex='#FF8F5E', sun_lux=2600.0, sun_angle=0.55,
        occluder=(10.5, 0.14),        # western houses/hill: top height = a + b * z (S), at x = -120
        exposure=1.0 / 260.0, sky_cam=0.35,
        lamps_on=True, windows='dusk', lantern=True, smoke=True,
        fog=dict(density=0.0028, start=24.0, hex='#C9A898', top_hex='#8E9AB0', level=0.8),
        grade=dict(shadow='#2B2A3C', shadow_amt=0.12, high='#FFE9D2', high_amt=0.06, sat=0.95, contrast=1.06),
        sky_tint=dict(low_left='#F79A6A', amt=0.85, top_hex='#6F80BC', top_amt=0.45, top_dark=0.55),
        clouds=dict(seed=4, thr=0.8, amt=0.55, y=0.14, half=0.16, lit='#F6A386', shade='#7E7894', gain=1.15),
    ),
    'varis': dict(
        sky_strength=2.6,
        moon_hex='#D6DCE6', moon_lux=0.12, moon_angle=0.52,
        moon_art=(128.0, 48.0),     # (az, alt): the true moon stands at az 100, alt 57 (grazing on the fronts);
                                    # turned 28 deg toward the camera so its silver reaches the walls
        exposure=36.0, sky_cam=3.0, practical_scale=1.0 / 9000.0,
        lamps_on=True, windows='dawn', lantern=True, smoke=False,
        fog=dict(density=0.004, start=24.0, hex='#5B6A80', top_hex='#3A465A', level=0.8),
        grade=dict(shadow='#1B2230', shadow_amt=0.08, high='#F2F4FF', high_amt=0.03, sat=0.8, contrast=1.06),
        sky_tint=dict(low_right='#C4C2C6', amt=0.75, low_span=0.13, top_hex='#5E6E92', top_amt=0.25, top_dark=0.55),
    ),
}

CAM = dict(x=0.0, h=2.0, dist=21.0, vfov=24.7, sensor=36.0, fstop=2.8, ground_frac=0.88)


def camera(bpy, Vector):
    sc = bpy.context.scene
    cam = bpy.data.cameras.new('game')
    ob = bpy.data.objects.new('game', cam)
    sc.collection.objects.link(ob)
    ob.location = (CAM['x'], -CAM['dist'], CAM['h'])
    ob.rotation_euler = (math.radians(90), 0, 0)              # level, looking north (+Y in Blender)
    cam.sensor_fit = 'HORIZONTAL'
    cam.sensor_width = CAM['sensor']
    t = math.tan(math.radians(CAM['vfov']) / 2)
    tan_h = 16 / 9 * t
    cam.lens = (CAM['sensor'] / 2) / tan_h
    # the ground line (the facades' foot, z = 2.5) at ground_frac of the frame from the top: shift, not tilt,
    # so that verticals stay vertical
    tan_b = -CAM['h'] / (CAM['dist'] + 2.5)
    tan_c = (CAM['ground_frac'] * 2 * t - t) + tan_b
    cam.shift_y = tan_c * cam.lens / CAM['sensor']
    cam.dof.use_dof = True
    cam.dof.aperture_fstop = CAM['fstop']
    cam.dof.focus_distance = CAM['dist']
    cam.clip_start = 0.3
    cam.clip_end = 3000
    sc.camera = ob
    return ob


# ------------------------------------------------------------------------------------------------
def build_scene(light, args):
    import bpy
    import numpy as np
    from mathutils import Matrix, Vector
    from . import build as B
    from . import layout as L
    from . import skyworld
    from .common import srgb
    Lx = LIGHTS[light]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    dev = C.setup_device(bpy, sc)
    print('[street] device', dev, flush=True)
    obs = {}
    PIECES_H = {k: v['bbox_after_m'][2] for k, v in C.load_pieces().items()}
    for name, pid, pos, yaw, scale in L.PIECES:
        hgt = None
        if isinstance(pos[1], tuple):
            sy = scale if isinstance(scale, (int, float)) else scale[2]
            hgt = PIECES_H[pid] * abs(sy)
        obs[name] = B.piece(pid, name, L.resolve(pos, hgt), yaw, scale,
                            unique=name in ('cumba', 'grocer', 'bakery', 'teahouse', 'stone', 'lamp', 'tower') + L.FAR_LIT)
    for i, (pid, pos, yaw, scale) in enumerate(L.scatter()):
        x, y, z = L.resolve(pos)
        y = L.cap_top(x, z, y, PIECES_H[pid] * scale)
        B.piece(pid, 'far_%03d' % i, (x, y, z), yaw, scale)
    rng = random.Random(7)
    # ---- ground: cobbled lane, kerb and gutter, the terrace and the hill ------------------------------
    cob = B.mat_cobble('cobble', 7.0, wet=(0.95, 1.45, 0.25))
    g = B.quad('lane', [(-40, 0, -14), (40, 0, -14), (40, 0, 5.2), (-40, 0, 5.2)], cob)
    kerb_m = B.mat_plaster('kerb', '#5E5850', stain='#38342E', scale=3.0)
    kr = random.Random(21)
    x = -40.0
    while x < 40.0:                      # worn kerb stones of uneven length, a few missing or sunk
        ln = kr.uniform(0.45, 1.1)
        if kr.random() > 0.08:
            B.box('kerb_%.1f' % x, (x + ln / 2, 0.05 + kr.uniform(-0.02, 0.02), 1.62 + kr.uniform(-0.03, 0.03)),
                  (ln - 0.03, 0.1, 0.22), kerb_m, rot_deg=kr.uniform(-1.5, 1.5))
        x += ln
    B.box('pavement', (0.0, 0.045, 2.1), (80, 0.09, 0.8), B.mat_cobble('pavecob', 9.0))
    gut = B.mat_simple('gutter', '#262422', 0.06)
    B.box('gutter', (0.0, 0.004, 1.25), (80, 0.01, 0.34), gut)
    for i, (px, pz, rx, rz) in enumerate(((-2.6, -1.2, 1.1, 0.35), (1.9, 0.3, 0.7, 0.22), (5.8, -3.0, 1.4, 0.45))):
        B.puddle('puddle%d' % i, (px, pz), (rx, rz), gut, seed=i)
    B.leaves('leaves', 260, (-11.0, 11.0), (-5.5, 1.0), seed=5, size=(0.08, 0.16))
    B.leaves('leaves_gutter', 340, (-11.0, 11.0), (0.95, 1.5), y=0.016, seed=6, size=(0.08, 0.15))
    B.leaves('leaves_tree', 160, (5.5, 10.0), (-4.0, -1.0), seed=7, size=(0.09, 0.17))
    B.leaves('leaves_kerb', 160, (-11.0, 11.0), (1.45, 2.45), y=0.125, seed=9)
    crate_m = B.mat_simple('crate', '#7A5A3A', 0.8)
    fruit = ['#B5702C', '#8E2A22', '#B19A4C']           # oranges, pomegranates, quinces (muted by the dusk)
    for i, (cx, cy) in enumerate(((6.55, 0.0), (7.05, 0.0), (6.8, 0.31))):
        B.box('crate%d' % i, (cx, 0.12 + cy + 0.15, 2.05), (0.46, 0.3, 0.34), crate_m)
        B.produce('fruit%d' % i, (cx, 0.12 + cy + 0.3, 2.05), (0.42, 0.3), fruit[i], seed=i)
    hill_m = B.mat_plaster('hill', '#4E4A3A', stain='#262A1E', scale=0.6)
    B.terrain('hill', hill_m, height=L.ground_y, z=(4.6, 820.0), nx=96, nz=90)
    ridge_m = B.mat_simple('ridge', '#2F3430', 0.95)
    B.ridge('mountain', L.ridge_y, 720.0, ridge_m)
    # fill walls that close the gaps between generated pieces (nothing may read as a cut)
    wall_a = B.mat_plaster('fillwall', '#CFC3AE', stain='#8C7E68', scale=1.2)
    B.box('terrace_wall', (0.0, 1.55, 8.4), (80, 3.1, 0.4), B.mat_plaster('terrace', '#9C9282', stain='#5E5648', scale=0.6))
    # ---- fixtures on the facades -------------------------------------------------------------------
    fz = L.FRONT_Z
    fx = {}
    fx['lantern'] = B.piece('env_wall_lantern_arm', 'lantern', (-3.55, 2.45, fz - 0.18), 0, 1.0)
    fx['clock'] = B.piece('sat_shop_clock', 'shopclock', (-4.65, 2.55, fz - 0.08), 0, 1.0)
    fx['sign'] = B.piece('env_shop_sign', 'sign', (4.95, 3.25, fz - 0.35), 0, 1.0)
    fx['bell'] = B.piece('env_bell_bracket', 'bell', (-6.35, 2.75, fz - 0.15), 0, 1.0)
    fx['awning'] = B.piece('env_awning_arm', 'awning', (8.15, 1.6, fz - 0.55), 0, (1.1, 0.6, 1.25))
    fx['shut_c'] = B.piece('env_shutters_pair', 'shutters_closed', (5.78, 5.3, fz - 0.06), 0, (0.9, 1.0, 1.0))
    fx['shut_o1'] = B.piece('env_shutters_pair', 'shutters_open_l', (-5.1, 4.4, fz - 0.06), 0, (0.5, 1.0, 0.86))
    fx['shut_o2'] = B.piece('env_shutters_pair', 'shutters_open_r', (-3.5, 4.4, fz - 0.06), 0, (0.5, 1.0, 0.86))
    B.piece('cmn_street_cat_loaf', 'cat_loaf', (-1.6, 0.62, fz - 0.15), 180, 1.0)
    # ---- lights ---------------------------------------------------------------------------------
    sky = skyworld.build(light)
    w = bpy.data.worlds.new('sky')
    sc.world = w
    w.use_nodes = True
    nt = w.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = nt.nodes.new('ShaderNodeOutputWorld')
    env = nt.nodes.new('ShaderNodeTexEnvironment')
    env.image = bpy.data.images.load(sky, check_existing=True)
    bgc = nt.nodes.new('ShaderNodeBackground')
    bgl = nt.nodes.new('ShaderNodeBackground')
    bgl.inputs['Strength'].default_value = Lx['sky_strength']
    bgc.inputs['Strength'].default_value = Lx.get('sky_cam', 1.0)
    nt.links.new(env.outputs['Color'], bgc.inputs['Color'])
    nt.links.new(env.outputs['Color'], bgl.inputs['Color'])
    lp = nt.nodes.new('ShaderNodeLightPath')
    mx = nt.nodes.new('ShaderNodeMixShader')
    nt.links.new(lp.outputs['Is Camera Ray'], mx.inputs['Fac'])
    nt.links.new(bgl.outputs[0], mx.inputs[1])
    nt.links.new(bgc.outputs[0], mx.inputs[2])
    nt.links.new(mx.outputs[0], out.inputs['Surface'])
    facts = skyworld.facts(light)
    if light == 'gurup':
        sun = facts['sun']['scene']
        ld = bpy.data.lights.new('sun', 'SUN')
        ld.energy = Lx['sun_lux']
        ld.color = srgb(Lx['sun_hex'])
        ld.angle = math.radians(Lx['sun_angle'])
        so = bpy.data.objects.new('sun', ld)
        sc.collection.objects.link(so)
        d = Vector((sun[0], sun[2], sun[1])).normalized()
        so.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
        a, b = Lx['occluder']
        occ_m = B.mat_simple('occluder', '#202020', 1.0)
        zs = [-80, 0, 100, 250, 450]
        for i in range(len(zs) - 1):
            z0, z1 = zs[i], zs[i + 1]
            o = B.quad('west_houses_%d' % i, [(-120, -5, z0), (-120, -5, z1), (-120, a + b * z1, z1), (-120, a + b * z0, z0)], occ_m)
            o.visible_camera = False
            o.visible_diffuse = False
            o.visible_glossy = False
    else:
        moon = facts['moon']['scene']
        if Lx.get('moon_art'):
            az, alt = (math.radians(v) for v in Lx['moon_art'])
            moon = [math.sin(az) * math.cos(alt), math.sin(alt), math.cos(az) * math.cos(alt)]
        ld = bpy.data.lights.new('moon', 'SUN')
        ld.energy = Lx['moon_lux']
        ld.color = srgb(Lx['moon_hex'])
        ld.angle = math.radians(Lx['moon_angle'])
        so = bpy.data.objects.new('moon', ld)
        sc.collection.objects.link(so)
        d = Vector((moon[0], moon[2], moon[1])).normalized()
        so.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
    windows_and_lamps(bpy, B, L, obs, fx, Lx, light)
    k = Lx.get('practical_scale')
    if k:
        # the same flames, seen by an eye adapted to moonlight: every practical light and emitter scaled
        for o in sc.objects:
            if o.type == 'LIGHT' and o.data.type != 'SUN':
                o.data.energy *= k
        for m in bpy.data.materials:
            if m.node_tree:
                for n in m.node_tree.nodes:
                    if n.bl_idname == 'ShaderNodeEmission':
                        n.inputs['Strength'].default_value *= k
                        for l in list(n.inputs['Strength'].links):
                            mm = l.from_node
                            if mm.bl_idname == 'ShaderNodeMath':
                                mm.inputs[1].default_value *= k
    camera(bpy, Vector)
    # ---- render settings ------------------------------------------------------------------------
    sc.cycles.samples = C.samples(args.samples)
    sc.cycles.use_adaptive_sampling = True
    sc.cycles.adaptive_threshold = 0.03
    sc.cycles.use_denoising = True
    sc.cycles.denoiser = 'OPENIMAGEDENOISE'
    sc.cycles.max_bounces = 5
    sc.cycles.diffuse_bounces = 2
    sc.cycles.glossy_bounces = 2
    sc.cycles.transmission_bounces = 4
    sc.cycles.transparent_max_bounces = 12
    sc.cycles.volume_bounces = 0
    sc.cycles.volume_step_rate = 2.0
    sc.cycles.sample_clamp_indirect = 10.0
    sc.cycles.light_sampling_threshold = 0.01
    sc.render.resolution_x = args.size
    sc.render.resolution_y = int(round(args.size * 9 / 16))
    sc.render.resolution_percentage = 100
    sc.view_settings.view_transform = 'Standard'
    vl = sc.view_layers[0]
    vl.use_pass_z = True
    st = sc.render.image_settings
    st.media_type = 'MULTI_LAYER_IMAGE'
    st.file_format = 'OPEN_EXR_MULTILAYER'
    st.exr_codec = 'NONE'
    st.color_depth = '32'
    return sc


def windows_and_lamps(bpy, B, L, obs, fx, Lx, light):
    """Rooms behind windows, glass, lamps, the lantern, the dial hands."""
    import numpy as np
    from mathutils import Vector
    from .common import srgb
    fz = L.FRONT_Z
    dusk = light == 'gurup'

    def lamp(name, posS, cd, hexc, radius=0.04):
        ld = bpy.data.lights.new(name, 'POINT')
        ld.energy = 4 * math.pi * cd
        ld.color = srgb(hexc)
        ld.shadow_soft_size = radius
        o = bpy.data.objects.new(name, ld)
        bpy.context.scene.collection.objects.link(o)
        o.location = B.S2B(posS)
        return o

    def cut(obname, rect_local):
        ob = obs[obname]
        if len(rect_local) == 5 and rect_local[4] == 'bay':   # the pane stands in front of the main front plane
            return B.cut_window(ob, rect_local[:4], depth=(-1.6, -0.05))
        if len(rect_local) == 5:                                # flush with the front (a rolling shutter)
            return B.cut_window(ob, rect_local[:4], depth=(-0.4, 0.9))
        return B.cut_window(ob, rect_local)

    def piece_xy(obname, lx, lz):
        ob = obs[obname]
        p = ob.matrix_world @ Vector((lx, 0.0, lz))
        return p.x, p.z, p.y     # S x, y, z

    # each lit window: piece, local rect (x0, z0, x1, z1), wall colour, light, curtain, glass
    wins = []
    if dusk:
        wins += [
            ('cumba', (-1.78, 3.78, -0.82, 5.02), '#E8C9A0', dict(hex='#FFB466', watts=14000), ('r', 0.35, '#E9D7B8'), 0.0),
            ('grocer', (-1.15, 0.45, 2.3, 1.75, 'flush'), '#D9DED8', None, None, 0.0),       # shutter half up: the shop
            ('cumba', (0.82, 3.68, 1.62, 5.02, 'bay'), '#E6C08E', dict(hex='#FFA858', watts=12000), ('l', 0.3, '#E2CDB0'), 0.0),
            ('stone', (1.55, 4.25, 2.55, 5.85), '#3A4660', None, ('l', 0.3, '#B9C4D8'), 0.0),   # television
            ('teahouse', (-2.95, 0.35, 2.95, 3.35), '#D6B58C', dict(hex='#FFC27A', watts=22000), None, 0.0),
        ]
    wins += [
        ('bakery', (-1.45, 0.92, -0.42, 2.25), '#EBD3A8', dict(hex='#FFC680', watts=16000), None, 0.45),
        ('bakery', (0.58, 0.92, 1.55, 2.25), '#EBD3A8', dict(hex='#FFC680', watts=16000), None, 0.45),
    ]
    for k, (obn, rect, wall, li, curt, frost) in enumerate(wins):
        n, yl = cut(obn, rect)
        rect = rect[:4]
        ob = obs[obn]
        print('[street] window %s %s: %d faces cut, pane y %s' % (obn, rect, n, yl), flush=True)
        # S rectangle of the opening
        ax, ay, az = piece_xy(obn, rect[0], rect[1])
        bx, by, bz = piece_xy(obn, rect[2], rect[3])
        x0, x1 = min(ax, bx), max(ax, bx)
        y0, y1 = min(ay, by), max(ay, by)
        zf = (ob.matrix_world @ Vector((0, yl, 0))).y + 0.1 if yl is not None else az + 0.12
        free = free_depth(bpy, B, (x0, y0, x1, y1), zf)
        if obn == 'grocer':
            # the shop: deep, shelves of tins and crates, a cold fluorescent tube on the ceiling
            objs = B.room('shop', (x0, y0, x1, y1, zf), (0.5, free), wall, None, None, shelf=True, seed=11)
            sh = B.mat_simple('shop_shelf', '#6E6A5E', 0.6)
            for j in range(3):
                B.box('shop_shelf_%d' % j, ((x0 + x1) / 2, y0 + 0.35 + j * 0.45, zf + free - 0.2), (x1 - x0 + 0.6, 0.03, 0.35), sh)
                for q in range(int((x1 - x0) / 0.22)):
                    c = rng_choice(['#B33A2A', '#E0C14A', '#3C6E9A', '#D8D2C4', '#6E8A3A'], k * 100 + j * 10 + q)
                    B.box('tin_%d_%d' % (j, q), (x0 - 0.2 + q * 0.23, y0 + 0.45 + j * 0.45, zf + free - 0.2),
                          (0.14, 0.18, 0.14), B.mat_simple('tin_' + c, c, 0.45))
            tube = B.box('fluo', ((x0 + x1) / 2, y1 + 0.55, zf + free * 0.45), (1.3, 0.04, 0.04), B.mat_emit('fluo', '#E8F4FF', 900.0))
            ld = bpy.data.lights.new('fluo_area', 'AREA')
            ld.shape = 'RECTANGLE'
            ld.size, ld.size_y = 1.3, 0.1
            ld.energy = 30000.0
            ld.color = srgb('#D8ECFF')
            lo = bpy.data.objects.new('fluo_area', ld)
            bpy.context.scene.collection.objects.link(lo)
            lo.location = B.S2B(((x0 + x1) / 2, y1 + 0.5, zf + free * 0.45))
            lo.rotation_euler = (0, 0, 0)            # area lights face -Z (down) by default
            continue
        if wall == '#3A4660':
            objs = B.room('tv', (x0, y0, x1, y1, zf), (0.35, free), '#8C8A86', None, curt, shelf=False, seed=k)
            ld = bpy.data.lights.new('tv', 'AREA')
            ld.size = 0.5
            ld.energy = 2500.0
            ld.color = srgb('#6E9CFF')
            lo = bpy.data.objects.new('tv', ld)
            bpy.context.scene.collection.objects.link(lo)
            lo.location = B.S2B(((x0 + x1) / 2 + 0.2, y0 + 0.3, zf + free * 0.8))
            lo.rotation_euler = (math.radians(90), 0, 0)   # facing the window (toward -Y in Blender)
            continue
        if li:
            li = dict(li, zfrac=min(0.5, 0.45 * free) / max(free, 0.3))
        objs = B.room('room%d' % k, (x0, y0, x1, y1, zf), (0.35, free), wall, li, curt, shelf=True, seed=k)
        if obn == 'teahouse':
            # the kahvehane: tables and chair backs against the light, a hanging lamp
            dark = B.mat_simple('tea_furn', '#3A2A1E', 0.7)
            for q in range(7):
                cx = x0 + 0.4 + q * (x1 - x0 - 0.8) / 6
                B.box('tea_tab%d' % q, (cx, y0 + 0.72, zf + free * 0.5), (0.6, 0.04, 0.6), dark)
                B.box('tea_leg%d' % q, (cx, y0 + 0.36, zf + free * 0.5), (0.06, 0.72, 0.06), dark)
                B.box('tea_chair%d' % q, (cx + 0.38, y0 + 0.62, zf + free * 0.38), (0.4, 0.04, 0.04), dark)
                B.box('tea_chairb%d' % q, (cx + 0.38, y0 + 0.75, zf + free * 0.38), (0.42, 0.5, 0.03), dark)
        if frost > 0:
            gm = B.mat_glass('steam%d' % k, frost=frost, steam_nits=45.0)
            B.quad('pane%d' % k, [(x0, y0, zf - 0.06), (x1, y0, zf - 0.06), (x1, y1, zf - 0.06), (x0, y1, zf - 0.06)], gm)
        elif obn != 'teahouse':
            gm = B.mat_glass('glass%d' % k)
            B.quad('pane%d' % k, [(x0, y0, zf - 0.06), (x1, y0, zf - 0.06), (x1, y1, zf - 0.06), (x0, y1, zf - 0.06)], gm)
    # ---- the lamp post: its painted panes become glowing glass, a flame inside ---------------------------
    lamp_ob = obs['lamp']
    gl = B.glow_panes(lamp_ob, (-0.3, -0.3, 3.3, 0.3, 0.3, 3.95), 'lamp_panes')
    if gl is not None:
        gl.data.materials.clear()
        gl.data.materials.append(B.mat_emit('lamp_glass', '#FFC46E', 450.0 if dusk else 0.0))
        gl.visible_shadow = False
    lx, ly, lz = lamp_ob.matrix_world.translation.x, lamp_ob.matrix_world.translation.z, lamp_ob.matrix_world.translation.y
    if dusk:
        lamp('lamp_light', (lx, ly + 3.62, lz), 14000.0, '#FFB25C', 0.06)
        lamp_ob.visible_shadow = False      # the head is a closed mesh: its flame must reach the street
    else:
        lamp('lamp_light', (lx, ly + 3.62, lz), 0.0, '#FFB25C', 0.06)   # asleep: the post is not lit at 05:17
    # ---- his lantern by the blue door ---------------------------------------------------------------
    lan = fx['lantern']
    gl = B.glow_panes(lan, (0.0, -0.3, -0.6, 0.6, 0.3, 0.2), 'lantern_panes')
    if gl is not None:
        gl.data.materials.clear()
        gl.data.materials.append(B.mat_emit('lantern_glass', '#FFB860', 380.0))
        gl.visible_shadow = False
    p = lan.matrix_world @ Vector((0.24, -0.12, -0.12))
    lamp('lantern_light', (p.x, p.z, p.y), 2300.0 if dusk else 1800.0, '#FFA94D', 0.04)
    # ---- tiny lit windows in the far town by dusk (dark painted window texels, a few cells lit)
    if dusk:
        for k, n in enumerate(L.FAR_LIT):
            B.far_windows(obs[n], 'farwin_%s' % n, seed=k, share=0.16)
    # ---- the bakery's chimney breathes (thin smoke by dusk; steam-white and straight by dawn)
    bk = obs['bakery']
    import numpy as _np
    co = _np.empty(len(bk.data.vertices) * 3, _np.float32)
    bk.data.vertices.foreach_get('co', co)
    co = co.reshape(-1, 3)
    top = co[co[:, 2].argmax()]
    tw = bk.matrix_world @ Vector((float(top[0]), float(top[1]), float(top[2])))
    print('[street] chimney top S', round(tw.x, 2), round(tw.z, 2), round(tw.y, 2), flush=True)
    if Lx.get('smoke'):
        B.smoke('smoke', (tw.x, tw.z + 0.05, tw.y), height=4.6, drift=1.4, density=1.2, hexc='#B8B4B6')
    else:
        B.smoke('steam', (tw.x, tw.z + 0.05, tw.y), height=4.0, drift=0.3, density=2.0, hexc='#D0D4DC')
    # ---- dials with OUR hands at 5:17 -----------------------------------------------------------------
    dial(bpy, B, obs['tower'], centre_local=(0.05, 9.2), r_cover=0.5, r_hand=0.75, scale=1.0)


def free_depth(bpy, B, rect, zf, most=3.2):
    """How deep a room can be behind an opening before the piece's own inner surfaces: the nearest hit of
    nine rays cast north from just behind the opening (minus a margin), at least 0.5 m."""
    from mathutils import Vector
    dg = bpy.context.evaluated_depsgraph_get()
    sc = bpy.context.scene
    x0, y0, x1, y1 = rect
    best = most
    for fx in (0.2, 0.5, 0.8):
        for fy in (0.2, 0.5, 0.8):
            o = B.S2B((x0 + (x1 - x0) * fx, y0 + (y1 - y0) * fy, zf + 0.02))
            hit, loc, nor, idx, ob, mx = sc.ray_cast(dg, o, Vector((0, 1, 0)), distance=most)
            if hit:
                best = min(best, loc.y - o.y)
    return max(0.5, best - 0.08)


def rng_choice(seq, k):
    return seq[random.Random(k).randrange(len(seq))]


def dial(bpy, B, ob, centre_local, r_cover, r_hand, scale=1.0):
    """Cover the generator's painted hands with a plain enamel disc and set our hands at 5:17
    (hour hand short and broad, minute hand long and thin)."""
    import numpy as np
    import bmesh
    from mathutils import Vector, Matrix
    nr, ce = B._face_arrays(ob.data)
    cx, cz = centre_local
    m = (np.hypot(ce[:, 0] - cx, ce[:, 2] - cz) < r_cover * 1.2) & (nr[:, 1] < -0.7)
    yf = float(np.median(ce[m, 1])) if m.any() else -1.8
    mw = ob.matrix_world
    enamel = B.mat_simple('enamel', '#DCD6C6', 0.5)
    iron = B.mat_simple('iron_hand', '#1A1714', 0.55, 0.3)

    def to_world(lx, ly, lz):
        return mw @ Vector((lx, ly, lz))
    bm = bmesh.new()
    bmesh.ops.create_circle(bm, cap_ends=True, segments=48, radius=r_cover)
    me = bpy.data.meshes.new('dial_disc')
    bm.to_mesh(me)
    bm.free()
    disc = bpy.data.objects.new('dial_disc', me)
    bpy.context.scene.collection.objects.link(disc)
    disc.matrix_world = mw @ Matrix.Translation((cx, yf - 0.015, cz)) @ Matrix.Rotation(math.radians(90), 4, 'X')
    me.materials.append(enamel)
    for name, ang, length, width, dy in (('hour', (5 + 17 / 60) * 30, 0.48 * r_hand, 0.11 * r_hand, -0.03),
                                         ('minute', 17 * 6, 0.92 * r_hand, 0.045 * r_hand, -0.045)):
        a = math.radians(ang)
        ux, uz = math.sin(a), math.cos(a)            # clockwise from 12 as seen from the front (-Y)
        px, pz = uz, -ux
        tail = 0.18 * length
        pts = [(-tail * ux + px * width / 2, -tail * uz + pz * width / 2),
               (length * ux + px * width / 6, length * uz + pz * width / 6),
               (length * 1.02 * ux, length * 1.02 * uz),
               (length * ux - px * width / 6, length * uz - pz * width / 6),
               (-tail * ux - px * width / 2, -tail * uz - pz * width / 2)]
        me = bpy.data.meshes.new('hand_' + name)
        me.from_pydata([(cx + x, yf + dy, cz + z) for x, z in pts], [], [tuple(range(len(pts)))])
        o = bpy.data.objects.new('hand_' + name, me)
        bpy.context.scene.collection.objects.link(o)
        o.matrix_world = mw.copy()
        me.materials.append(iron)


# ------------------------------------------------------------------------------------------------
def main():
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
    ap = argparse.ArgumentParser()
    ap.add_argument('--light', choices=sorted(LIGHTS), default='gurup')
    ap.add_argument('--size', type=int, default=1280)
    ap.add_argument('--samples', type=int, default=48)
    ap.add_argument('--out', required=True)
    ap.add_argument('--exr', default=None)
    ap.add_argument('--blend', default=None)
    ap.add_argument('--no-render', action='store_true')
    ap.add_argument('--post-only', action='store_true', help='re-grade an existing EXR')
    args = ap.parse_args(argv)
    out = os.path.abspath(args.out)
    exr = args.exr or os.path.splitext(out)[0] + '.exr'
    if not args.exr:
        exr = os.path.join(C.CACHE, 'exr', os.path.splitext(os.path.basename(out))[0] + '.exr')
    os.makedirs(os.path.dirname(exr), exist_ok=True)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    t0 = time.time()
    if not args.post_only:
        import bpy
        sc = build_scene(args.light, args)
        sc.render.filepath = exr
        if args.blend:
            bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath(args.blend))
        if args.no_render:
            return
        print('[street] rendering %dx%d, %d samples' % (sc.render.resolution_x, sc.render.resolution_y, sc.cycles.samples), flush=True)
        bpy.ops.render.render(write_still=True)
        print('[street] rendered in %.0f s' % (time.time() - t0), flush=True)
    from . import post
    post.grade(exr, out, args.light, LIGHTS[args.light])
    print('[street] wrote', out, flush=True)


if __name__ == '__main__':
    main()
