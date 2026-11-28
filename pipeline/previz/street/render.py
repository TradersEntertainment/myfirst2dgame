"""One street frame, one command (from pipeline/):

    python -m previz.street.render --light gurup --size 1920 --out ../previews/street/sokak_gurup.jpg
    python -m previz.street.render --light varis --size 1920 --out ../previews/street/sokak_varis.jpg

--light gurup : Friday 8 October 2004, 18:49; the true sun at alt -1.9 deg, az 264: just under the western
                horizon on the LEFT; the street in cool shadow; only the tower's top and the two highest far
                roofs keep a last pink rim (a linked light, an art decision); the left sky the warmest.
--light varis : Thursday 7 October 2004, 05:17; the waning moon high in the east (upper RIGHT, out of
                frame); the sun 23 deg under the horizon: no paleness anywhere (round 3); the town asleep and
                shut: only the baker (open door, light down the steps) and his lantern; colour only in flames.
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
        # round 3: no blur but the lens's own (soften 0); the mountain (index 5) takes its own share
        haze=dict(d0=27.0, d1=35.0, first=0.32, far=0.56, d_far=230.0, to='sky', gain=0.42, desat=0.6, keep=0.6, soften=0.0,
                  mountain=0.5, mountain_to='#7E86A8'),
        # round 3: the summit's last rose light (a linked sun over an earth-shadow line; see build_scene)
        alpen=dict(dir=(262.0, 1.5), lux=1500.0, hex='#FF8A70', line=760.0),
        merc=(9000.0, 260.0),        # the mercury lamp: spot watts, lens nits
        bake_light=(12000.0, 26000.0),   # the baker's door: area spill, spot down the steps (W)
        grade=dict(shadow='#2B2A3C', shadow_amt=0.10, high='#FFE9D2', high_amt=0.05, sat=0.95, contrast=1.06),
        # the painted sky (display sRGB): amber-rose low on the LEFT, a dusky violet-blue at the top right
        sky_paint=dict(low_left='#F1A782', low_right='#B49AAE', top_left='#8E8BB4', top_right='#46507F',
                       horizon_v=0.36, glow=1.0),
        clouds=dict(seed=4, thr=0.8, amt=0.45, y=0.14, half=0.14, lit='#F7B08E', shade='#7A7393', gain=1.05),
        plume=dict(hex='#9C928C', lit='#D9B49A', alpha=0.45, rise_m=3.0, drift_m=0.9, width_m=(0.2, 1.0),
                   level=0.62),
        lane=dict(v0=0.885, amt=0.12),
    ),
    'varis': dict(
        sky_strength=1.5,
        moon_hex='#D6DCE6', moon_lux=0.3, moon_angle=3.0,
        moon_art=(128.0, 38.0),     # (az, alt): the true moon stands at az 100, alt 57 (grazing on the fronts);
                                    # turned 28 deg toward the camera and lowered 19 deg, so its silver reaches
                                    # the walls under the deep eaves (round 2)
        exposure=15.0, practical_scale=1.0 / 9000.0,
        lamps_on=True, windows='dawn', lantern=True,
        haze=dict(d0=27.0, d1=35.0, first=0.55, far=0.85, d_far=230.0, to='#343E52', gain=1.0, soften=0.0, keep=0.7,
                  mountain=0.25, mountain_gain=0.3),
        merc=(6000.0, 260.0),
        bake_light=(150000.0, 300000.0),   # x practical_scale: the eye adapted to the moon sees his door as bright
        # round 3 (ruling 2): the moon gives values only; colour returns inside the flames' own contribution
        # (the 'flame' light group pass, Combined_flame): outside it saturation x sat, toward a silver tint
        colour=dict(sat=0.1, tint='#C3CDDC', tint_amt=0.5, gamma=0.7, blur=1.5),
        # round 3: dew and a thin low mist lying in the lane (by height above the street, from the depth pass)
        mist=dict(hex='#66707E', amt=0.5, height=0.6, dist=8.0, glow=0.35),
        grade=dict(shadow='#141A26', shadow_amt=0.1, high='#F2F4FF', high_amt=0.03, sat=0.8, contrast=1.1),
        stars=dict(n=170, seed=3, gain=0.5, x_fade=(0.8, 1.0)),
        # the painted night: darkest at the upper left, a little lighter low toward the moon's side (round 3:
        # no paleness, no rose)
        sky_paint=dict(low_left='#161D2E', low_right='#1A2234', top_left='#04070F', top_right='#0A0F1E',
                       horizon_v=0.40, glow=1.2),          # round 3: no paleness (the sun is 23 deg under)
        vignette=0.18,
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
    cam.clip_end = 9000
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
    # round 3 (ruling 7): the lane is real stones -- rounded cobbles as geometry over a bed whose joints hold
    # the sprinkled water (dusk) or the dew (arrival); a gutter line of dressed stones; the pavement's smaller
    # cobbles; his worn doorstep. No painted reflection anywhere: the glints are ray traced.
    from . import r3 as R3
    stones, pave_stones = R3.lane(light)
    kerb_m = B.mat_plaster('kerb', '#5E5850', stain='#38342E', scale=3.0)
    kr = random.Random(21)
    x = -40.0
    while x < 40.0:                      # worn kerb stones of uneven length, a few missing or sunk
        ln = kr.uniform(0.45, 1.1)
        if kr.random() > 0.08:
            B.box('kerb_%.1f' % x, (x + ln / 2, 0.05 + kr.uniform(-0.02, 0.02), 1.62 + kr.uniform(-0.03, 0.03)),
                  (ln - 0.03, 0.1, 0.22), kerb_m, rot_deg=kr.uniform(-1.5, 1.5))
        x += ln
    B.box('pavement', (0.0, 0.045, 2.1), (80, 0.09, 0.8), bpy.data.materials['bed_' + ('wet' if light == 'gurup' else 'dew')])
    R3.doorstep('doorstep', (-4.25, 0.16, 2.33), (1.12, 0.14, 0.38))
    # round 2: about 30 % of the leaves, gathered against the kerb, the doorsteps and the stair's foot
    # (round 3: lying on the stones' crowns, not under them)
    LV = dict(night=(light == 'varis'))
    B.leaves('leaves', 40, (-11.0, 11.0), (-5.0, 1.0), y=0.05, seed=5, size=(0.08, 0.15), **LV)
    B.leaves('leaves_gutter', 120, (-11.0, 11.0), (1.0, 1.5), y=0.02, seed=6, size=(0.08, 0.14),
             clusters=[(-4.6, 1.42, 0.9, 0.08, 0.25), (2.1, 1.42, 0.8, 0.08, 0.25), (6.4, 1.42, 1.2, 0.08, 0.2)], **LV)
    B.leaves('leaves_kerb', 110, (-11.0, 11.0), (1.75, 2.45), y=0.135, seed=9, size=(0.07, 0.13),
             clusters=[(-3.3, 2.3, 0.45, 0.12, 0.35), (2.1, 2.3, 1.2, 0.15, 0.35), (-9.0, 2.2, 1.2, 0.2, 0.15)], **LV)
    crate_m = B.mat_simple('crate', '#7A5A3A', 0.8)
    fruit = ['#B5702C', '#8E2A22', '#B19A4C']           # oranges, pomegranates, quinces (muted by the dusk)
    for i, (cx, cy) in enumerate(((6.55, 0.0), (7.05, 0.0), (6.8, 0.31))):
        B.box('crate%d' % i, (cx, 0.12 + cy + 0.15, 2.05), (0.46, 0.3, 0.34), crate_m)
        B.produce('fruit%d' % i, (cx, 0.12 + cy + 0.3, 2.05), (0.42, 0.3), fruit[i], seed=i)
    hill_m = B.mat_plaster('hill', '#4B443C', stain='#29241F', scale=0.6)     # grey-brown: never green
    B.terrain('hill', hill_m, height=L.ground_y, z=(8.45, 820.0), nx=96, nz=90)   # starts on the terrace wall's top
    # round 3 (ruling 8): the mountain to the north, a real massif with spurs and ravines (index 5: its own haze)
    mtn = R3.mountain('mountain', R3.mat_mountain('mountain'))
    mtn.pass_index = 5
    obs['mountain'] = mtn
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
    fx['bell'] = B.piece('env_bell_bracket', 'bell', (-6.35, 2.75, fz - 0.15), 0, 1.0)
    obs['stone'] = obs['grocer']        # (round 2: the stone house left the frame; its television moved here)
    # round 2: the awning without its ground poles (all below 2.3 m), tilted out so it reads as an awning
    aw = B.piece('env_awning_arm', 'awning', (6.9, 1.75, fz - 0.05), 0, (0.75, 1.0, 1.05), unique=True)
    B.delete_below(aw, 2.3)
    co_ = np.empty(len(aw.data.vertices) * 3, np.float32)
    aw.data.vertices.foreach_get('co', co_)
    co_ = co_.reshape(-1, 3)
    piv = aw.matrix_world @ Vector((0.0, float(co_[:, 1].max()), float(co_[:, 2].max())))
    aw.matrix_world = Matrix.Translation(piv) @ Matrix.Rotation(math.radians(-14.0), 4, 'X') @ Matrix.Translation(-piv) @ aw.matrix_world
    fx['awning'] = aw
    if light == 'varis':
        bpy.data.objects.remove(aw)        # round 3: at 05:17 the awning is wound in, the roller is down
    # round 3 (ruling 5): his windows are shut at both hours: the closed pair over the upper window
    fx['shut_c'] = B.piece('env_shutters_pair', 'shutters_closed', (-4.3, 3.7, fz - 0.07), 0, (0.92, 1.0, 0.95))
    # round 3: the whitewashed neighbour at the right edge (one storey, lime over a dark plinth): the right
    # third ends in a pale plaster plane that takes the moon
    ww = B.mat_plaster_plinth('whitewash', '#D9D3C4', '#5A534A', 0.45, stain='#9C9282', scale=0.9)
    B.box('neighbour_wall', (10.15, 1.8, 2.6), (4.1, 3.6, 1.1), ww)
    B.box('neighbour_cornice', (10.15, 3.66, 2.03), (4.2, 0.12, 0.16), ww)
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
        # round 3: the land is the largest clock -- the mountain's summit still holds the sun (alt +1.5 deg seen
        # from 900 m) while everything below it is in the blue shadow: a linked sun on the mountain only, and a
        # camera-invisible wall far to the west that casts the earth's shadow line across its flanks (~830 m)
        A = Lx['alpen']
        az, alt = (math.radians(v) for v in A['dir'])
        d = Vector((math.sin(az) * math.cos(alt), math.cos(az) * math.cos(alt), math.sin(alt))).normalized()
        ld = bpy.data.lights.new('alpen', 'SUN')
        ld.energy = A['lux']
        ld.color = srgb(A['hex'])
        ld.angle = math.radians(0.6)
        ao = bpy.data.objects.new('alpen', ld)
        sc.collection.objects.link(ao)
        ao.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
        ac = bpy.data.collections.new('alpen_receivers')
        ac.objects.link(obs['mountain'])
        ao.light_linking.receiver_collection = ac
        wall = B.box('earth_shadow', (-3250.0, A['line'] / 2 - 100.0, 4500.0), (100.0, A['line'] + 200.0, 7000.0),
                     B.mat_simple('none', '#000000'))
        R3.shadow_only(wall)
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
    dress(bpy, B, L, obs, fx, Lx, light)
    k = Lx.get('practical_scale')
    if k:
        # the same flames, seen by an eye adapted to moonlight: every practical light and emitter scaled
        for o in sc.objects:
            if o.type == 'LIGHT' and o.data.type != 'SUN':
                o.data.energy *= k
        for m in bpy.data.materials:
            if m.node_tree and not m.get('no_scale'):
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
        # round 3 (ruling 5): his house is the only dark house in a lit row -- the cumba's rooms stay dark
        # and shut; the neighbours' rooms come on (the shop, a room and a television above it, the tea-house)
        wins += [
            ('grocer', (-1.15, 0.45, 2.3, 1.75, 'flush'), '#8E968C', None, None, 0.0),       # shutter half up: the shop
            ('stone', (-2.15, 4.35, -1.05, 6.1), '#3A4660', None, ('l', 0.3, '#B9C4D8'), 0.0),   # television above the shop
            ('grocer', (1.02, 4.62, 1.95, 5.95), '#E4C9A2', dict(hex='#FFB466', watts=5200), ('r', 0.4, '#E6D2B4'), 0.0),
            ('teahouse', (-2.95, 0.35, 2.95, 3.35), '#C9A57C', dict(hex='#FFB870', watts=9000), None, 0.1),
        ]
    for k, (obn, rect, wall, li, curt, frost) in enumerate(wins):
        n, yl = cut(obn, rect)
        rect = rect[:4]
        if obn == 'grocer' and dusk and rect[1] < 1.0:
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
        if obn == 'grocer' and rect[1] < 1.0:
            # round 2: the blank grey door panel beside the shutter is opened too: the lit shop shows through it
            nd, _ = B.cut_window(ob, (-1.85, 0.45, -1.15, 2.4), depth=(-0.4, 0.9))
            print('[street] grocer door: %d faces cut' % nd, flush=True)
            # the shop: deep, shelves of tins and crates, a cold green-white tube on the ceiling (~4500 K, a
            # little green: the evening-only marker) whose light spills a pale rectangle onto the crates
            objs = B.room('shop', (x0, y0, x1, y1 + 0.65, zf), (0.85, free), wall, None, None, shelf=False, seed=11)
            shop_goods(bpy, B, x0 - 0.95, x1 + 0.55, y0, zf, free)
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
    # ---- round 3 (ruling 1): the baker is up. One room behind both windows and the OPEN door (the stair climbs
    # to it); his light spills down the steps; loaves on the shelves; at 05:17 his shadow behind the steamed pane
    from . import r3 as R3
    bk = obs['bakery']
    yls = []
    for rect in ((-1.45, 0.92, -0.42, 2.25), (0.58, 0.92, 1.55, 2.25)):
        n, yl = B.cut_window(bk, rect)
        yls.append(yl)
    nd, _ = B.cut_window(bk, (-0.42, 0.14, 0.52, 2.3))
    print('[street] bakery: door %d faces cut, pane y %s' % (nd, yls), flush=True)
    yl = yls[0] if yls[0] is not None else 0.1
    zf = (bk.matrix_world @ Vector((0, yl, 0))).y + 0.1
    ax, ay, az = piece_xy('bakery', -1.45, 0.14)
    bx, by, bz = piece_xy('bakery', 1.55, 2.3)
    free = min(2.6, free_depth(bpy, B, (ax, ay + 0.8, bx, by), zf))
    B.room('bake', (ax, ay + 1.0, bx, by, zf), (0.12, free), '#E2C9A0',
           dict(hex='#FFC27A', watts=15000, x=(ax + bx) / 2 - 0.7, zfrac=0.45), None, shelf=False, seed=21)
    lamp('bake_lamp2', ((ax + bx) / 2 + 0.8, by + 0.45, zf + free * 0.45), 1200.0, '#FFC27A', 0.15)
    wood = B.mat_simple('bake_wood', '#5E4430', 0.7)
    loaf_m = B.mat_simple('loaf', '#9C5A28', 0.6)
    zb = zf + free - 0.16
    for j, sy in enumerate((0.95, 1.4, 1.85)):
        B.box('bake_shelf%d' % j, ((ax + bx) / 2, ay + sy, zb), (bx - ax - 0.3, 0.03, 0.3), wood)
        q = 0
        x = ax + 0.25
        rr = random.Random(40 + j)
        while x < bx - 0.3:
            ln = rr.uniform(0.2, 0.3)
            o = R3.torus('bake_loaf%d_%d' % (j, q), (x + ln / 2, ay + sy + 0.05, zb), ln / 2 - 0.02, 0.035, loaf_m, axis='y', segs=(16, 6))
            x += ln + rr.uniform(0.0, 0.06)
            q += 1
    B.box('bake_table', ((ax + bx) / 2 + 0.2, ay + 0.86, zf + free * 0.5), (1.3, 0.06, 0.6), B.mat_simple('floured', '#B9A88E', 0.85))
    B.box('bake_table_leg', ((ax + bx) / 2 + 0.2, ay + 0.42, zf + free * 0.5), (1.1, 0.84, 0.5), wood)
    ld = bpy.data.lights.new('bake_spill', 'AREA')
    ld.shape = 'RECTANGLE'
    ld.size, ld.size_y = 0.9, 0.6
    ld.energy = Lx['bake_light'][0]
    ld.color = srgb('#FFC27A')
    lo = bpy.data.objects.new('bake_spill', ld)
    bpy.context.scene.collection.objects.link(lo)
    dx_, dy_, dz_ = piece_xy('bakery', 0.05, 2.2)
    lo.location = B.S2B((dx_, dy_, zf - 0.35))
    lo.rotation_euler = (math.radians(-68), 0, 0)
    # the landing between the stair piece's top (z 6.1, 2.7 m) and the terrace (3.1 m): the stair climbs to his door
    B.box('landing', (2.1, 2.9 / 2, 7.3), (3.4, 2.9, 2.4), B.mat_plaster('landing', '#77705F', stain='#4A443A', scale=3.0))
    B.box('landing_step', (2.1, 3.0, 8.15), (2.0, 0.2, 0.5), B.mat_plaster('landing', '#77705F', stain='#4A443A', scale=3.0))
    # his light carried down the flight (the stair is convex: the door itself cannot see the low treads, so
    # a soft warm area above the middle of the flight stands for the spill that rolls down it; previz cheat)
    ar = bpy.data.lights.new('bake_flight', 'AREA')
    ar.shape = 'RECTANGLE'
    ar.size, ar.size_y = 2.4, 1.2
    ar.energy = Lx['bake_light'][1] * 0.25
    ar.color = srgb('#FFC27A')
    ao_ = bpy.data.objects.new('bake_flight', ar)
    bpy.context.scene.collection.objects.link(ao_)
    ao_.location = B.S2B((2.1, 4.3, 5.6))
    ao_.rotation_euler = (math.radians(-30), 0, 0)
    # the light that falls out of the open door and down the steps (a spot from just inside the threshold)
    sp = bpy.data.lights.new('bake_door', 'SPOT')
    sp.energy = Lx['bake_light'][1]
    sp.color = srgb('#FFC27A')
    sp.spot_size = math.radians(75)
    sp.spot_blend = 0.8
    sp.shadow_soft_size = 0.3
    so_ = bpy.data.objects.new('bake_door', sp)
    bpy.context.scene.collection.objects.link(so_)
    so_.location = B.S2B((dx_, 4.7, 8.2))
    tgt = B.S2B((dx_, 0.9, 4.0))
    so_.rotation_euler = (tgt - so_.location).to_track_quat('-Z', 'Y').to_euler()
    for q, (lx0, lx1) in enumerate(((-1.45, -0.42), (0.58, 1.55))):
        px0, py0, _ = piece_xy('bakery', lx0, 0.92)
        px1, py1, _ = piece_xy('bakery', lx1, 2.25)
        fr = (0.3 if q == 0 else 0.4) if not dusk else 0.22
        gm = B.mat_glass('bake_steam%d' % q, frost=fr, steam_nits=14.0)
        B.quad('bake_pane%d' % q, [(px0, py0, zf - 0.06), (px1, py0, zf - 0.06), (px1, py1, zf - 0.06), (px0, py1, zf - 0.06)], gm)
        if q == 0 and not dusk:
            R3.figure('baker', ((px0 + px1) / 2 + 0.05, ay, zf + max(0.16, free - 0.14)), B.mat_simple('baker', '#17110D', 0.9))
    fx_, fy_, fz_ = piece_xy('bakery', 0.05, 2.65)
    R3.sign_board('sign_firin', 'FIRIN', (fx_, fy_, fz_ - 0.02), 1.3, 0.38, '#8A3226', seed=5)
    gx_, gy_, gz_ = piece_xy('grocer', -0.55, 4.78)
    R3.sign_board('sign_bakkal', 'BAKKAL', (gx_, gy_, gz_ - 0.62), 2.0, 0.6, '#2E4A36', seed=6)
    # ---- round 3 (ruling 4): HIS oil lamps -- the post at the stair's foot (lit at dusk: her work has begun;
    # dark at 05:17 with the moon on its glass) and one up the stair (dark at both hours). The yellow cap is
    # gone (build.GRADE greys the iron); the flame is a flame.
    bpy.context.view_layer.update()
    lamp2 = B.piece('env_lamp_post', 'lamp2', (3.62, R3.drop(3.62, 5.2, 4.0), 5.2), 0, 0.95, unique=True)
    obs['lamp2'] = lamp2
    for lob in (obs['lamp'], lamp2):
        gl = B.glow_panes(lob, (-0.3, -0.3, 3.3, 0.3, 0.3, 3.95), lob.name + '_panes')
        lit = dusk and lob is obs['lamp']
        if gl is not None:
            gl.data.materials.clear()
            if lit:
                gl.data.materials.append(B.mat_glass('lamp_glass_lit', frost=0.3, steam_nits=22.0, steam_col='#FFB060'))
            else:
                gl.data.materials.append(moon_glass(bpy, B, dusk))
            gl.visible_shadow = False
    lamp_ob = obs['lamp']
    lx, ly, lz = lamp_ob.matrix_world.translation.x, lamp_ob.matrix_world.translation.z, lamp_ob.matrix_world.translation.y
    if dusk:
        # a real flame: a small teardrop of fire inside the head
        import bmesh as _bm
        bm = _bm.new()
        _bm.ops.create_uvsphere(bm, u_segments=10, v_segments=8, radius=1.0)
        for v in bm.verts:
            v.co.x *= 0.016
            v.co.y *= 0.016
            v.co.z = v.co.z * 0.04 + (0.02 * v.co.z if v.co.z > 0 else 0)
        me = bpy.data.meshes.new('lamp_flame')
        bm.to_mesh(me)
        bm.free()
        fo = bpy.data.objects.new('lamp_flame', me)
        bpy.context.scene.collection.objects.link(fo)
        fo.location = B.S2B((lx, ly + 3.6, lz))
        me.materials.append(B.mat_emit('lamp_flame', '#FFB347', 2400.0))
        fo.visible_shadow = False
        lo = lamp('lamp_light', (lx, ly + 3.62, lz), 3400.0, '#FFA650', 0.03)     # third after lantern and bakery
        # round 2: the lamp no longer floods his bay (the lantern is that house's light): light linking
        ex = bpy.data.collections.new('lamp_receivers')
        ex.objects.link(obs['cumba'])
        ex.objects.link(lamp_ob)          # its own iron next to the flame burned to white (head peak <= 200)
        lo.light_linking.receiver_collection = ex
        for co in ex.collection_objects:
            co.light_linking.link_state = 'EXCLUDE'
        lamp_ob.visible_shadow = False      # the head is a closed mesh: its flame must reach the street
    # ---- round 3: the town's own light is electric: one mercury lamp on a concrete pole at the right, burning
    # pale at both hours, its pool far from his lamps, never the brightest thing
    mo, lens, top = R3.mercury_pole('merc', (8.32, 0.09, 1.92), arm_y=5.4, arm_len=1.2, arm_dir=(0.0, -1.0), watts=Lx['merc'][0], nits=Lx['merc'][1])
    wire = B.mat_simple('wire', '#141312', 0.6)
    B.cable('merc_w1', top, (14.0, 7.2, 2.6), 0.25, wire, r=0.007)
    B.cable('merc_w2', top, (-13.0, 7.9, 0.6), 0.9, wire, r=0.007)
    B.cable('merc_w3', (top[0] - 0.38, top[1], top[2]), (6.2, 6.55, 2.47), 0.2, wire, r=0.006)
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


def dress(bpy, B, L, obs, fx, Lx, light):
    """Round 3: his shoes, the cat at true size, the traces of people, the trays of simit, the tower's foot, the
    light groups (post.py gives colour back only inside a flame's pool at 05:17)."""
    from mathutils import Vector
    from . import r3 as R3
    dusk = light == 'gurup'
    bpy.context.view_layer.update()
    # ---- his shoes on the doorstep, toes to the street, inside the lantern's pool (ruling 5)
    st = obs.get('doorstep') or bpy.data.objects.get('doorstep')
    y = R3.drop(-3.94, 2.31, 1.0)
    lm = R3.mat_leather('leather')
    sole = B.mat_simple('sole', '#14100D', 0.6)
    R3.shoe('shoe_l', (-4.02, y, 2.31), 4.0, True, lm, sole)
    R3.shoe('shoe_r', (-3.86, y, 2.33), -3.0, False, lm, sole)
    # ---- the cat: the better generated cat (v2_street_cat) at 45 cm sitting, in profile, in the pool
    cy = R3.drop(-2.95, 2.05, 1.0)
    B.piece('v2_street_cat', 'cat', (-2.95, cy, 2.05), -90, 1.4)
    # ---- the tea-house: glasses left on the table at dusk; at 05:17 the chairs tipped against the table
    tb = obs['table']
    tx, tz = tb.matrix_world.translation.x, tb.matrix_world.translation.y
    if dusk:
        ty = R3.drop(tx, tz, 2.0)
        print('[street] tea table top', round(ty, 3), flush=True)
        R3.tea_glass('glass_a', (tx - 0.25, ty, tz - 0.36))
        R3.tea_glass('glass_b', (tx - 0.05, ty, tz - 0.3))
        R3.tea_glass('glass_c', (tx - 0.4, ty, tz - 0.22), tea=False)
    else:
        bpy.data.objects.remove(tb)
        dark = B.mat_simple('kahve_wood', '#4A3626', 0.75)
        B.box('ktable_top', (tx, 0.79, tz), (0.62, 0.035, 0.62), dark)
        for dx in (-0.26, 0.26):
            for dz in (-0.26, 0.26):
                B.box('ktable_leg', (tx + dx, 0.44, tz + dz), (0.04, 0.7, 0.04), dark)
        R3.chair('kchair_a', (tx - 0.1, 0.09, tz + 0.62), 180, 28, dark)
        R3.chair('kchair_b', (tx + 0.64, 0.09, tz), 90, 28, dark)
        R3.chair('kchair_c', (tx - 0.66, 0.09, tz - 0.05), -90, 28, dark)
    # ---- a bicycle against the tea-house front (its lit room behind it at dusk); washing on the grocer's roof by the heater
    R3.bicycle('bicycle', (-7.75, 0.09, 2.2), lean_deg=9.0)
    R3.washing('washing', (5.0, 8.35, 4.2), (7.7, 8.25, 4.5), 0.12,
               [(0.12, 0.42, 0.6, '#DCD7CC'), (0.36, 0.55, 0.75, '#7D8EA2'), (0.6, 0.32, 0.42, '#B9A48C'),
                (0.83, 0.5, 0.8, '#E3DFD6')], seed=2)
    for px in (5.0, 7.7):
        B.box('wash_pole', (px, 7.7, 4.35), (0.04, 1.3, 0.04), B.mat_simple('wash_pole', '#5A5650', 0.6))
    # ---- two trays of simit cooling on the terrace wall by the baker's door
    R3.simit_tray('tray_a', (3.25, 3.12, 8.38), 24.0)
    R3.simit_tray('tray_b', (3.92, 3.12, 8.4), 20.0)
    # ---- the tower: its foot behind a rank-1 roof (never haze)
    tw = obs['tower']
    bb = [tw.matrix_world @ Vector(c) for c in tw.bound_box]
    foot = min(v.z for v in bb)
    hgt = max(v.z for v in bb) - foot
    tx_, tz_ = tw.matrix_world.translation.x, tw.matrix_world.translation.y
    hp = C.load_pieces()['env_house_stone']['bbox_after_m'][2] * 0.95
    B.piece('env_house_stone', 'tw_hide', (tx_ + 1.5, foot + 0.42 * hgt - hp, tz_ - 9.0), 8, 0.95)
    # ---- light groups: the flames' own contribution (post.py's colour mask at 05:17)
    sc = bpy.context.scene
    vl = sc.view_layers[0]
    if 'flame' not in vl.lightgroups:
        vl.lightgroups.add(name='flame')
    cold = ('moon', 'rim_sun', 'alpen', 'merc', 'tv', 'fluo_area', 'fluo_spill')
    for o in sc.objects:
        if o.type == 'LIGHT' and o.name not in cold:
            o.lightgroup = 'flame'
        elif o.type == 'MESH' and not o.name.startswith(('merc', 'fluo', 'farwin')):
            for m in o.data.materials:
                if m and m.node_tree and any(n.bl_idname == 'ShaderNodeEmission' and n.inputs['Strength'].default_value > 0
                                             for n in m.node_tree.nodes):
                    o.lightgroup = 'flame'
                    break


def shop_goods(bpy, B, xa, xb, y0, zf, free):
    """The grocer's shelves: real things of real sizes, never rows of equal boxes -- tins, jars, bottles and
    packets of different heights with plain colour labels, sacks of pulses on the floor."""
    from . import r3 as R3
    rr = random.Random(77)
    zb = zf + free - 0.22
    sh = B.mat_simple('shop_shelf', '#6E6A5E', 0.6)
    lab = ['#8C3B2E', '#C9B27A', '#3E5A6E', '#D8D2C2', '#6B7A3E', '#A0602E', '#2F3A44', '#B8A890']
    glass = B.mat_simple('jar_glass', '#9A8A5A', 0.15)
    for j in range(4):
        sy = y0 + 0.3 + j * 0.42
        B.box('shop_shelf_%d' % j, ((xa + xb) / 2, sy, zb), (xb - xa, 0.03, 0.36), sh)
        x = xa + rr.uniform(0.02, 0.1)
        while x < xb - 0.12:
            kind = rr.choice(['tin', 'tin', 'jar', 'bottle', 'packet', 'packet', 'gap'])
            c = rr.choice(lab)
            m = B.mat_simple('lab_' + c, c, 0.55)
            zz = zb + rr.uniform(-0.08, 0.08)
            if kind == 'tin':
                r, h = rr.uniform(0.035, 0.05), rr.uniform(0.07, 0.12)
                for st in range(rr.choice([1, 1, 2])):
                    R3.tube('tin', (x + r, sy + 0.015 + st * h, zz), (x + r, sy + 0.015 + (st + 1) * h, zz), r, m, 10)
                w = 2 * r
            elif kind == 'jar':
                r, h = rr.uniform(0.04, 0.055), rr.uniform(0.11, 0.16)
                R3.tube('jar', (x + r, sy + 0.015, zz), (x + r, sy + 0.015 + h, zz), r, glass, 10)
                R3.tube('jar_lid', (x + r, sy + 0.015 + h, zz), (x + r, sy + 0.03 + h, zz), r * 0.9, m, 10)
                w = 2 * r
            elif kind == 'bottle':
                r, h = rr.uniform(0.03, 0.04), rr.uniform(0.2, 0.28)
                R3.tube('bottle', (x + r, sy + 0.015, zz), (x + r, sy + 0.015 + h * 0.7, zz), r, B.mat_simple('bottle', rr.choice(['#2E3A22', '#5A3A1A', '#C8C0A8']), 0.2), 10)
                R3.tube('bottle_neck', (x + r, sy + 0.015 + h * 0.7, zz), (x + r, sy + 0.015 + h, zz), r * 0.35, m, 8)
                w = 2 * r
            elif kind == 'packet':
                w, h, d = rr.uniform(0.08, 0.2), rr.uniform(0.1, 0.3), rr.uniform(0.05, 0.12)
                B.box('packet', (x + w / 2, sy + 0.015 + h / 2, zz), (w, h, d), m, rot_deg=rr.uniform(-6, 6))
            else:
                w = rr.uniform(0.08, 0.25)
            x += w + rr.uniform(0.005, 0.03)
    # sacks of pulses and bulgur on the floor, rolled down at the neck
    sk = B.mat_simple('sack', '#A89878', 0.95)
    for q, (sx, grain) in enumerate(((xa + 0.35, '#B8752E'), (xa + 0.85, '#D8C9A0'), (xb - 0.6, '#E6E0D0'))):
        r = rr.uniform(0.2, 0.26)
        R3.tube('sack%d' % q, (sx, y0, zf + 0.6), (sx, y0 + 0.5, zf + 0.6), r, sk, 12)
        R3.tube('grain%d' % q, (sx, y0 + 0.5, zf + 0.6), (sx, y0 + 0.52, zf + 0.6), r * 0.92, B.mat_simple('grain%d' % q, grain, 0.9), 12)


def moon_glass(bpy, B, dusk):
    """The glass of an unlit lamp: dark, glossy, with a faint cold sheen (the moon on it at 05:17; the sky at
    dusk). Marked no_scale: the arrival's practical scaling does not touch it."""
    from .common import srgb
    name = 'moon_glass_dusk' if dusk else 'moon_glass'
    m = bpy.data.materials.get(name)
    if m:
        return m
    m = bpy.data.materials.new(name)
    nt, out = B._nodes(m)
    bs = nt.nodes.new('ShaderNodeBsdfPrincipled')
    bs.inputs['Base Color'].default_value = (*srgb('#1C2024'), 1)
    bs.inputs['Roughness'].default_value = 0.08
    bs.inputs['Specular IOR Level'].default_value = 0.9
    bs.inputs['Emission Color'].default_value = (*srgb('#A9B6C8'), 1)
    bs.inputs['Emission Strength'].default_value = 0.0 if dusk else 0.09
    nt.links.new(bs.outputs[0], out.inputs['Surface'])
    m['no_scale'] = 1
    return m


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
