"""One street frame, one command (from pipeline/):

    python -m previz.street.render --light gurup --size 1920 --out ../previews/street/sokak_gurup.jpg
    python -m previz.street.render --light varis --size 1920 --out ../previews/street/sokak_varis.jpg

--light gurup : Friday 8 October 2004, 18:49; the true sun at alt -1.9 deg, az 264: just under the western
                horizon on the LEFT; the street in cool shadow; only the tower's top and the two highest far
                roofs keep a last pink rim (a linked light, an art decision); the left sky the warmest.
--light varis : Thursday 7 October 2004, 05:17; the waning moon high in the east (upper RIGHT), the
                first paleness low on the right; the town asleep: only the bakery and his lantern.
Options: --samples N (times SUNTURN_RENDER_QUALITY), --size W (16:9), --exr path, --blend path, --no-render,
--post-only (re-grade the cached EXR).
Device from SUNTURN_RENDER_DEVICE (CPU default, 3 threads), see common.py. Output: the graded JPEG, and the
linear EXR (combined with alpha = the geometry, the sky is painted in post; depth) in
pipeline/previz/street/_cache/exr/<name of --out>.exr unless --exr is given, with <that>.json beside it (the
screen points post.py needs: the chimney, the lights). A fresh checkout first builds the git-ignored piece
cache (decode + norm) by itself: that needs node on PATH (or SUNTURN_NODE) and the npm packages of
tools/package.json (see the PC brief docs/handoff/briefs/street_pc_finals.md).
"""
import argparse
import json
import math
import subprocess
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
        sky_strength=0.55,           # the true sky of 18:49 lights the street (the sun is under the horizon)
        rim_hex='#FF7A62', rim_lux=3000.0, rim_angle=0.6, rim_dir=(262.0, 0.6),   # (az, alt): art decision
        rim_receivers=('tower', 'l1_f', 'l1_a'),
        exposure=1.0 / 150.0,
        lamps_on=True, windows='dusk', lantern=True,
        # aerial haze beyond z 10 (post.py): share at the first step and at the far town; toward the sky's low colour
        haze=dict(d0=27.0, d1=35.0, first=0.5, far=0.72, d_far=230.0, to='sky', gain=0.45, desat=0.4, keep=0.6, soften=7.0),
        grade=dict(shadow='#2B2A3C', shadow_amt=0.10, high='#FFE9D2', high_amt=0.05, sat=0.95, contrast=1.06),
        # the painted sky (display sRGB): amber-rose low on the LEFT, a dusky violet-blue at the top right
        sky_paint=dict(low_left='#F1A782', low_right='#B49AAE', top_left='#8E8BB4', top_right='#46507F',
                       horizon_v=0.36, glow=1.0),
        clouds=dict(seed=4, thr=0.8, amt=0.45, y=0.14, half=0.14, lit='#F7B08E', shade='#7A7393', gain=1.05),
        reflect=dict(squash=9.0, amount=0.6, blur=(4.0, 1.0), ripple=2.5),
        plume=dict(hex='#9C928C', lit='#D9B49A', alpha=0.45, rise_m=3.0, drift_m=0.9, width_m=(0.2, 1.0),
                   level=0.62),
        lane=dict(v0=0.885, amt=0.3),
    ),
    'varis': dict(
        sky_strength=1.5,
        moon_hex='#D6DCE6', moon_lux=0.3, moon_angle=3.0,
        moon_art=(128.0, 38.0),     # (az, alt): the true moon stands at az 100, alt 57 (grazing on the fronts);
                                    # turned 28 deg toward the camera and lowered 19 deg, so its silver reaches
                                    # the walls under the deep eaves (round 2)
        exposure=18.0, practical_scale=1.0 / 9000.0,
        lamps_on=True, windows='dawn', lantern=True,
        haze=dict(d0=27.0, d1=35.0, first=0.68, far=0.88, d_far=230.0, to='#46526A', gain=1.0, soften=7.0, keep=0.7),
        grade=dict(shadow='#141A26', shadow_amt=0.1, high='#F2F4FF', high_amt=0.03, sat=0.8, contrast=1.1),
        stars=dict(n=150, seed=3, gain=0.5, x_fade=(0.45, 0.7)),
        # the painted night: darkest at the upper left, the first paleness low on the RIGHT (steel-blue to a
        # faint rose) behind the far roofs
        sky_paint=dict(low_left='#1A2236', low_right='#2A3550', top_left='#070B16', top_right='#141C30',
                       horizon_v=0.40, glow=1.2,
                       pale=dict(x=(0.56, 1.0), v=(0.06, 0.26), steel='#8E9CB8', rose='#C4AAB4', amt=1.0)),
        vignette=0.18,
        reflect=dict(squash=12.0, amount=0.6, blur=(4.0, 1.0), ripple=2.5),
        plume=dict(hex='#8D939E', lit='#D9BE98', alpha=0.45, rise_m=3.2, drift_m=0.25, width_m=(0.16, 0.8),
                   level=2.2, from_below=True),
        lane=dict(v0=0.885, amt=0.45),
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
    for n in ('tower', 'cypress1', 'cypress2'):          # the silhouettes the haze must keep (post.py index 3)
        if n in obs:
            obs[n].pass_index = 3
    # ---- ground: cobbled lane, kerb and gutter, the terrace and the hill ------------------------------
    cob = B.mat_cobble('cobble', 7.0)
    g = B.quad('lane', [(-40, 0, -14), (40, 0, -14), (40, 0, 9.0), (-40, 0, 9.0)], cob)   # to the terrace wall: no gap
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
    gut = B.mat_simple('gutter', '#262422', 0.5)
    B.box('gutter', (0.0, 0.004, 1.25), (80, 0.01, 0.34), gut)
    # round 2: ONE wet line along the gutter under his house and the lamp (x 450-1150 px): standing water at
    # roughness 0.28 draws the lantern's and the lamp's streaks toward the camera
    wet = B.wet_strip('wet_gutter', (-4.9, 1.9), 1.5, 3.2, B.mat_wet('wet'), seed=3)   # ~25 px tall at 1080: the lane is foreshortened
    wet.pass_index = 7                    # post.py paints the wet line's reflection inside this mask
    pud = B.puddle('puddle_front', (-2.6, -5.0), (1.35, 0.85), B.mat_wet('wet'), seed=4)
    pud.pass_index = 7
    # round 2: about 30 % of the leaves, gathered against the kerb, the doorsteps and the stair's foot
    LV = dict(night=(light == 'varis'))
    B.leaves('leaves', 40, (-11.0, 11.0), (-5.0, 1.0), seed=5, size=(0.08, 0.15), **LV)
    B.leaves('leaves_gutter', 120, (-11.0, 11.0), (1.0, 1.5), y=0.016, seed=6, size=(0.08, 0.14),
             clusters=[(-4.6, 1.42, 0.9, 0.08, 0.25), (2.1, 1.42, 0.8, 0.08, 0.25), (6.4, 1.42, 1.2, 0.08, 0.2)], **LV)
    B.leaves('leaves_kerb', 110, (-11.0, 11.0), (1.75, 2.45), y=0.095, seed=9, size=(0.07, 0.13),
             clusters=[(-4.05, 2.3, 0.45, 0.12, 0.35), (2.1, 2.3, 1.2, 0.15, 0.35), (-9.0, 2.2, 1.2, 0.2, 0.15)], **LV)
    crate_m = B.mat_simple('crate', '#7A5A3A', 0.8)
    fruit = ['#B5702C', '#8E2A22', '#B19A4C']           # oranges, pomegranates, quinces (muted by the dusk)
    for i, (cx, cy) in enumerate(((6.55, 0.0), (7.05, 0.0), (6.8, 0.31))):
        B.box('crate%d' % i, (cx, 0.12 + cy + 0.15, 2.05), (0.46, 0.3, 0.34), crate_m)
        B.produce('fruit%d' % i, (cx, 0.12 + cy + 0.3, 2.05), (0.42, 0.3), fruit[i], seed=i)
    hill_m = B.mat_plaster('hill', '#4B443C', stain='#29241F', scale=0.6)     # grey-brown: never green
    B.terrain('hill', hill_m, height=L.ground_y, z=(8.45, 820.0), nx=96, nz=90)   # starts on the terrace wall's top
    ridge_m = B.mat_simple('ridge', '#2F3430', 0.95)
    B.ridge('mountain', L.ridge_y, 720.0, ridge_m)
    # fill walls that close the gaps between generated pieces (nothing may read as a cut)
    wall_a = B.mat_plaster('fillwall', '#CFC3AE', stain='#8C7E68', scale=1.2)
    # round 2: lime plaster over a dark rubble plinth (the voronoi stones read as a tile wall)
    tw_m = B.mat_plaster_plinth('terrace_plaster', '#9A8E7C', '#3E3832', 0.75, stain='#5E5244')
    B.box('terrace_wall', (0.0, 1.55, 8.4), (80, 3.1, 0.4), tw_m)
    # the stair's left pier (a lumpy, carved-looking blob in the piece) -> the piece's own plain right wall,
    # mirrored onto the left (a mirrored copy of the piece keeps only that wall)
    st = obs['steps']
    nr_, ce_ = B._face_arrays(st.data)
    B.delete_faces(st, ce_[:, 0] < -1.55)
    pl, (px_, py_, pz_), pyaw, psc = [e for e in L.PIECES if e[0] == 'steps'][0][1:]
    mir = B.piece(pl, 'steps_left_wall', (px_, py_, pz_), pyaw, (-psc[0], psc[1], psc[2]), unique=True)
    nr_, ce_ = B._face_arrays(mir.data)
    B.delete_faces(mir, ce_[:, 0] < 1.55)
    # ---- fixtures on the facades -------------------------------------------------------------------
    fz = L.FRONT_Z
    fx = {}
    fx['lantern'] = B.piece('env_wall_lantern_arm', 'lantern', (-3.55, 2.45, fz - 0.18), 0, 1.0)
    fx['clock'] = B.piece('sat_shop_clock', 'shopclock', (-4.65, 2.55, fz - 0.08), 0, 1.0)
    fx['sign'] = B.piece('env_shop_sign', 'sign', (4.95, 3.25, fz - 0.35), 0, 1.0)
    fx['bell'] = B.piece('env_bell_bracket', 'bell', (-6.35, 2.75, fz - 0.15), 0, 1.0)
    obs['stone'] = obs['grocer']        # (round 2: the stone house left the frame; its television moved here)
    # round 2: the awning without its ground poles (all below 2.3 m), tilted out so it reads as an awning
    aw = B.piece('env_awning_arm', 'awning', (8.15, 1.75, fz - 0.05), 0, (1.1, 1.0, 1.05), unique=True)
    B.delete_below(aw, 2.3)
    co_ = np.empty(len(aw.data.vertices) * 3, np.float32)
    aw.data.vertices.foreach_get('co', co_)
    co_ = co_.reshape(-1, 3)
    piv = aw.matrix_world @ Vector((0.0, float(co_[:, 1].max()), float(co_[:, 2].max())))
    aw.matrix_world = Matrix.Translation(piv) @ Matrix.Rotation(math.radians(-14.0), 4, 'X') @ Matrix.Translation(-piv) @ aw.matrix_world
    fx['awning'] = aw
    fx['shut_o1'] = B.piece('env_shutters_pair', 'shutters_open_l', (-5.1, 4.4, fz - 0.06), 0, (0.5, 1.0, 0.86))
    fx['shut_o2'] = B.piece('env_shutters_pair', 'shutters_open_r', (-3.5, 4.4, fz - 0.06), 0, (0.5, 1.0, 0.86))
    B.piece('cmn_street_cat_loaf', 'cat_loaf', (-1.6, 0.62, fz - 0.15), 180, 1.0)
    # 2004 western Turkey: two sagging cables across the street from his eave to the grocer, one dish
    wire = B.mat_simple('wire', '#141312', 0.6)
    B.cable('cable_a', (-5.9, 5.55, 2.2), (5.4, 6.35, 2.3), 0.55, wire)
    B.cable('cable_b', (-2.6, 6.05, 2.25), (8.6, 5.95, 2.35), 0.42, wire, r=0.006)
    B.dish('dish', (8.35, 5.75, 2.05), diameter=0.55, yaw=-62.0, tilt=38.0)     # on the grocer's upper balcony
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
    bgl = nt.nodes.new('ShaderNodeBackground')
    bgl.inputs['Strength'].default_value = Lx['sky_strength']
    nt.links.new(env.outputs['Color'], bgl.inputs['Color'])
    nt.links.new(bgl.outputs[0], out.inputs['Surface'])
    # round 2: the camera does not see the sky texture (film transparent): post.py paints the sky behind the
    # geometry's alpha, so its gradient is a decision, not a side effect of the model
    sc.render.film_transparent = True
    facts = skyworld.facts(light)
    if light == 'gurup':
        # the sun is 1.9 deg under the horizon: nothing in the street sees it. A last pink rim from the LEFT on
        # the tower's top and the two highest far roofs only (light linking): an art decision
        az, alt = (math.radians(v) for v in Lx['rim_dir'])
        d = Vector((math.sin(az) * math.cos(alt), math.cos(az) * math.cos(alt), math.sin(alt))).normalized()
        ld = bpy.data.lights.new('rim_sun', 'SUN')
        ld.energy = Lx['rim_lux']
        ld.color = srgb(Lx['rim_hex'])
        ld.angle = math.radians(Lx['rim_angle'])
        so = bpy.data.objects.new('rim_sun', ld)
        sc.collection.objects.link(so)
        so.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
        rc = bpy.data.collections.new('rim_receivers')
        for n in Lx['rim_receivers']:
            if n in obs:
                rc.objects.link(obs[n])
        so.light_linking.receiver_collection = rc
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
    cam_ob = camera(bpy, Vector)
    sc['street_meta'] = json.dumps(screen_meta(sc, cam_ob, B, Lx))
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
    vl.use_pass_object_index = True
    st = sc.render.image_settings
    st.media_type = 'MULTI_LAYER_IMAGE'
    st.file_format = 'OPEN_EXR_MULTILAYER'
    st.color_mode = 'RGBA'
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
        if len(rect_local) == 5 and rect_local[4] == 'panes':  # only the painted-dark panes: mullions stay
            return B.cut_window(ob, rect_local[:4], dark=0.2)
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
            ('grocer', (-1.15, 0.45, 2.3, 1.75, 'flush'), '#8E968C', None, None, 0.0),       # shutter half up: the shop
            ('cumba', (0.82, 3.68, 1.62, 5.02, 'bay'), '#E6C08E', dict(hex='#FFA858', watts=12000), ('l', 0.3, '#E2CDB0'), 0.0),
            ('stone', (-2.15, 4.35, -1.05, 6.1), '#3A4660', None, ('l', 0.3, '#B9C4D8'), 0.0),   # television above the shop
            ('teahouse', (-2.95, 0.35, 2.95, 3.35), '#C9A57C', dict(hex='#FFB870', watts=9000), None, 0.1),
        ]
    wins += [
        ('bakery', (-1.45, 0.92, -0.42, 2.25), '#EBD3A8', dict(hex='#FFC680', watts=16000), None, 0.22),
        ('bakery', (0.58, 0.92, 1.55, 2.25), '#EBD3A8', dict(hex='#FFC680', watts=16000), None, 0.22),
    ]
    for k, (obn, rect, wall, li, curt, frost) in enumerate(wins):
        n, yl = cut(obn, rect)
        rect = rect[:4]
        if obn == 'grocer' and dusk:
            rect = (-1.85,) + tuple(rect[1:])      # the room also spans the opened door (no inner wall behind it)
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
            # round 2: the blank grey door panel beside the shutter is opened too: the lit shop shows through it
            nd, _ = B.cut_window(ob, (-1.85, 0.45, -1.15, 2.4), depth=(-0.4, 0.9))
            print('[street] grocer door: %d faces cut' % nd, flush=True)
            # the shop: deep, shelves of tins and crates, a cold green-white tube on the ceiling (~4500 K, a
            # little green: the evening-only marker) whose light spills a pale rectangle onto the crates
            objs = B.room('shop', (x0, y0, x1, y1 + 0.65, zf), (0.85, free), wall, None, None, shelf=True, seed=11)
            sh = B.mat_simple('shop_shelf', '#6E6A5E', 0.6)
            for j in range(4):
                B.box('shop_shelf_%d' % j, ((x0 + x1) / 2 - 0.4, y0 + 0.35 + j * 0.45, zf + free - 0.2), (x1 - x0 + 1.5, 0.03, 0.35), sh)
                for q in range(int((x1 - x0 + 1.2) / 0.22)):
                    c = rng_choice(['#6E4A3E', '#8A7C52', '#4E5A64', '#8E897E', '#5C6648'], k * 100 + j * 10 + q)
                    B.box('tin_%d_%d' % (j, q), (x0 - 0.95 + q * 0.23, y0 + 0.45 + j * 0.45, zf + free - 0.2),
                          (0.14, 0.18, 0.14), B.mat_simple('tin_' + c, c, 0.45))
            tube = B.box('fluo', ((x0 + x1) / 2, y1 + 0.3, zf + free * 0.35), (1.3, 0.04, 0.04), B.mat_emit('fluo', '#EEF6DC', 700.0))
            ld = bpy.data.lights.new('fluo_area', 'AREA')
            ld.shape = 'RECTANGLE'
            ld.size, ld.size_y = 1.3, 0.1
            ld.energy = 9000.0
            ld.color = srgb('#E2F0CC')
            lo = bpy.data.objects.new('fluo_area', ld)
            bpy.context.scene.collection.objects.link(lo)
            lo.location = B.S2B(((x0 + x1) / 2, y1 + 0.25, zf + free * 0.35))
            lo.rotation_euler = (0, 0, 0)            # area lights face -Z (down) by default
            # the spill out of the opening: the tube's light seen from the pavement (faces the street, downward)
            ld = bpy.data.lights.new('fluo_spill', 'AREA')
            ld.shape = 'RECTANGLE'
            ld.size, ld.size_y = (x1 - x0) * 0.9, 0.3
            ld.energy = 2000.0
            ld.color = srgb('#E2F0CC')
            lo = bpy.data.objects.new('fluo_spill', ld)
            bpy.context.scene.collection.objects.link(lo)
            lo.location = B.S2B(((x0 + x1) / 2, y1 - 0.1, zf + 0.15))
            lo.rotation_euler = (math.radians(-50), 0, 0)
            continue
        if wall == '#3A4660':
            objs = B.room('tv', (x0, y0, x1, y1, zf), (0.35, free), '#8C8A86', None, curt, shelf=False, seed=k)
            # round 2: no lit panel: a dim blue that rakes up over the ceiling and the curtain's edge from a
            # screen low and out of sight beside the window
            ld = bpy.data.lights.new('tv', 'AREA')
            ld.size = 0.4
            ld.energy = 220.0
            ld.color = srgb('#6A8BD6')
            lo = bpy.data.objects.new('tv', ld)
            bpy.context.scene.collection.objects.link(lo)
            lo.location = B.S2B((x0 - 0.15, y0 - 0.35, zf + min(free, 1.2) * 0.5))
            lo.rotation_euler = (math.radians(165), math.radians(-25), 0)   # faces up and toward the window
            continue
        if li:
            li = dict(li, zfrac=min(0.5, 0.45 * free) / max(free, 0.3))
        objs = B.room('room%d' % k, (x0, y0, x1, y1, zf), (0.35, free), wall, li, curt, shelf=True, seed=k)
        if obn == 'teahouse':
            # the kahvehane: tables and chair backs against the light; one bare hanging bulb (the room's light);
            # a tulip tea glass on the nearest table, a silhouette against the room
            bx = x1 - 0.9          # the visible (right) end of the row of glazed doors
            by = y1 + 0.35
            bz = zf + min(free, 2.0) * 0.45
            B.box('tea_bulb', (bx, by, bz), (0.07, 0.09, 0.07), B.mat_emit('tea_bulb', '#FFD49A', 900.0))
            B.box('tea_flex', (bx, (by + y1 + 0.69) / 2, bz), (0.01, y1 + 0.69 - by, 0.01), B.mat_simple('flex', '#1A1612', 0.7))
            lampo = [o for o in objs if o.type == 'LIGHT']
            if lampo:
                lampo[0].location = B.S2B((bx, by - 0.08, bz))
                lampo[0].data.shadow_soft_size = 0.04
            gl_m = B.mat_simple('tea_glass', '#3A1E0E', 0.2)
            for q, gx in enumerate((x1 - 1.55, x1 - 0.55)):
                B.box('tea_cup%d' % q, (gx, y0 + 0.81, zf + 0.42), (0.055, 0.1, 0.055), gl_m)
                B.box('tea_saucer%d' % q, (gx, y0 + 0.755, zf + 0.42), (0.11, 0.012, 0.11), B.mat_simple('saucer', '#D8D2C6', 0.4))
                B.box('tea_tabn%d' % q, (gx + 0.1, y0 + 0.74, zf + 0.42), (0.5, 0.03, 0.4), B.mat_simple('tea_furn', '#3A2A1E', 0.7))
                B.box('tea_legn%d' % q, (gx + 0.1, y0 + 0.37, zf + 0.42), (0.05, 0.74, 0.05), B.mat_simple('tea_furn', '#3A2A1E', 0.7))
            dark = B.mat_simple('tea_furn', '#3A2A1E', 0.7)
            for q in range(7):
                cx = x0 + 0.4 + q * (x1 - x0 - 0.8) / 6
                B.box('tea_tab%d' % q, (cx, y0 + 0.72, zf + free * 0.5), (0.6, 0.04, 0.6), dark)
                B.box('tea_leg%d' % q, (cx, y0 + 0.36, zf + free * 0.5), (0.06, 0.72, 0.06), dark)
                B.box('tea_chair%d' % q, (cx + 0.38, y0 + 0.62, zf + free * 0.38), (0.4, 0.04, 0.04), dark)
                B.box('tea_chairb%d' % q, (cx + 0.38, y0 + 0.75, zf + free * 0.38), (0.42, 0.5, 0.03), dark)
        if frost > 0:
            gm = B.mat_glass('steam%d' % k, frost=frost, steam_nits=12.0)
            B.quad('pane%d' % k, [(x0, y0, zf - 0.06), (x1, y0, zf - 0.06), (x1, y1, zf - 0.06), (x0, y1, zf - 0.06)], gm)
        else:
            gm = B.mat_glass('glass%d' % k)
            B.quad('pane%d' % k, [(x0, y0, zf - 0.06), (x1, y0, zf - 0.06), (x1, y1, zf - 0.06), (x0, y1, zf - 0.06)], gm)
    # ---- the lamp post: its painted panes become glowing glass, a flame inside ---------------------------
    lamp_ob = obs['lamp']
    gl = B.glow_panes(lamp_ob, (-0.3, -0.3, 3.3, 0.3, 0.3, 3.95), 'lamp_panes')
    if gl is not None:
        gl.data.materials.clear()
        gl.data.materials.append(B.mat_emit('lamp_glass', '#FFA650', 55.0 if dusk else 0.0))
        gl.visible_shadow = False
    lx, ly, lz = lamp_ob.matrix_world.translation.x, lamp_ob.matrix_world.translation.z, lamp_ob.matrix_world.translation.y
    if dusk:
        lo = lamp('lamp_light', (lx, ly + 3.62, lz), 3400.0, '#FFA650', 0.06)     # third after lantern and bakery
        # round 2: the lamp no longer floods his bay (the lantern is that house's light): light linking
        ex = bpy.data.collections.new('lamp_receivers')
        ex.objects.link(obs['cumba'])
        ex.objects.link(lamp_ob)          # its own iron next to the flame burned to white (head peak <= 200)
        lo.light_linking.receiver_collection = ex
        for co in ex.collection_objects:
            co.light_linking.link_state = 'EXCLUDE'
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
    lamp('lantern_light', (p.x, p.z, p.y), 2600.0 if dusk else 1100.0, '#FFA94D', 0.04)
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
    # round 2: no smoke volume (grainy at any sample count): post.py paints a soft plume from this point
    bpy.context.scene['street_chimney_S'] = (tw.x, tw.z + 0.05, tw.y)
    # ---- dials with OUR hands at 5:17 -----------------------------------------------------------------
    dial(bpy, B, obs['tower'], centre_local=(0.05, 9.2), r_cover=0.5, r_hand=0.75, scale=1.0)


def screen_meta(sc, cam_ob, B, Lx):
    """Screen points post.py needs (fractions of the frame, v from the TOP): the chimney's mouth, how many
    frame heights one metre is there (for the painted plume)."""
    from bpy_extras.object_utils import world_to_camera_view
    bpy_ctx = __import__('bpy').context
    bpy_ctx.view_layer.update()
    out = {}
    ch = sc.get('street_chimney_S')
    if ch:
        ch = tuple(ch)
        a = world_to_camera_view(sc, cam_ob, B.S2B(ch))
        b = world_to_camera_view(sc, cam_ob, B.S2B((ch[0], ch[1] + 1.0, ch[2])))
        out['chimney'] = [float(a.x), float(1.0 - a.y)]
        out['metre_v'] = float(b.y - a.y)
    return out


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
    disc.pass_index = ob.pass_index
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
        o.pass_index = ob.pass_index          # hazed like the tower it belongs to
        me.materials.append(iron)


# ------------------------------------------------------------------------------------------------
def ensure_pieces():
    """A fresh checkout has no _cache (git-ignored): decode and normalise the pieces first, each in its own
    process (decode needs node and the npm packages of tools/package.json; norm needs bpy)."""
    from . import pieces as P
    need = [pid for pid in P.SOURCES if not os.path.exists(os.path.join(C.CACHE, 'norm', pid + '.blend'))]
    if not need:
        return
    print('[street] %d pieces are not in the cache yet: decode + norm first' % len(need), flush=True)
    for step in ('decode', 'norm'):
        cmd = [sys.executable, '-m', 'previz.street.pieces', step] + need
        print('[street] running', ' '.join(cmd[1:]), flush=True)
        r = subprocess.run(cmd, cwd=C.PIPE)
        if r.returncode != 0:
            sys.exit('[street] "%s" failed. By hand, from pipeline/:\n  python -m previz.street.pieces decode\n'
                     '  python -m previz.street.pieces norm\n(decode needs node on PATH or SUNTURN_NODE, and '
                     'SUNTURN_TRIPO_TOOLS pointing to a folder where "npm install" ran with '
                     'previz/street/tools/package.json; see docs/handoff/briefs/street_pc_finals.md)' % step)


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
        ensure_pieces()
        import bpy
        sc = build_scene(args.light, args)
        sc.render.filepath = exr
        with open(exr + '.json', 'w', encoding='utf-8', newline='\n') as f:
            f.write(sc['street_meta'])
        if args.blend:
            bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath(args.blend))
        if args.no_render:
            return
        print('[street] rendering %dx%d, %d samples' % (sc.render.resolution_x, sc.render.resolution_y, sc.cycles.samples), flush=True)
        bpy.ops.render.render(write_still=True)
        print('[street] rendered in %.0f s' % (time.time() - t0), flush=True)
    from . import post
    meta = {}
    if os.path.exists(exr + '.json'):
        with open(exr + '.json', encoding='utf-8') as f:
            meta = json.load(f)
    post.grade(exr, out, args.light, LIGHTS[args.light], meta)
    print('[street] wrote', out, flush=True)


if __name__ == '__main__':
    main()
