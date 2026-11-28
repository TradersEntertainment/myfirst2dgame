"""The cover: she kneels and lights the tortoise's lantern with a match (LALE.md, "The cover").

Round 2's frame (`render_cover`), as its own picture, judged by one question: would a stranger remember
HER? A film still, not the game camera:

- she kneels low on her right knee and faces screen right (LALE 5.8); the camera is at her front right,
  low, so that the bowed face is seen three-quarter and from a little below;
- her right hand holds the struck match upright between thumb and forefinger; her left hand is cupped
  behind the flame as a wind shield, its palm to the flame and to the camera; the tortoise stands in
  front of her, the lantern on his back a hand's width from the match, not yet alight;
- ONE warm light: a point light AT the match's flame, plus a narrow cone from the same point towards
  her face (the film set's cheat that keeps a face readable beside a hand 6 cm from the flame: the same
  source, the same shadows, more of it towards the face). Nothing on her gives off light of its own:
  the figure's materials are checked, and a lights-off render is measured;
- a faint cold sky, a moon from behind her back that rakes along the wall (her face is on its dark
  side), and a thin cool rim on her back edge and the braid loop;
- behind her, out of focus, a real place: a lime-washed wall with closed louvred shutters, a plank
  door and its stone step, on wet cobbles;
- our stand-ins: the narrow red band low at the collarbones, the doubled braid loop, the steel fob
  watch pinned upside down on the left lapel, the dead plastic lighter on the cobbles, the pole lying
  along her line.

Round 1's frame is kept as `render_key_r1` (board option --old-key) for comparison.
"""
import math

import bpy
import numpy as np
from mathutils import Vector

from . import common, pose as posemod, stage

KEY_POSE = 'p8_diz_cokme'        # round 1's key frame (kept for comparison)
COVER_POSE = 'k1_kapak'          # round 2's cover
MATCH_LEN = 0.050


# ---------------------------------------------------------------------------------------------
# round 2: the cover
# ---------------------------------------------------------------------------------------------

def _fig(v, n=3):
    return Vector([float(a) for a in v][:n] + [0.0] * (3 - min(n, len(v))))


def json_copy(d):
    import json
    return json.loads(json.dumps(d))


def pinch(F, pose, hand='hand_r', gap=0.012):
    """Close thumb and forefinger of `hand` on a match: the forefinger's curl and the thumb's
    opposition and curl are searched (a small grid) for the pair of angles at which the two fingertips
    are `gap` apart, on this rig's own joints. The other fingers keep what the pose file gives them.
    Returns the distance left between the fingertips."""
    s = hand[-1]
    base = json_copy(pose.get('fingers', {}))
    side = base.setdefault(s, {})
    curl = side.get('curl')
    if not isinstance(curl, dict):
        curl = {'all': list(curl)} if curl else {}
    side['curl'] = curl
    best = None
    k = F.height / 1.66
    for j1 in (10, 25, 40, 55):
        for j2 in (20, 40, 60, 80):
            for op in (15, 35, 55, 75):
                for tc in (0, 20, 40):
                    curl['index'] = [j1, j2, j2 * 0.5]
                    side['thumb'] = {'oppose': op, 'curl': [tc * 0.6, tc]}
                    posemod.set_fingers(F, {s: side})
                    a, b = posemod.fingertip(F, 'thumb', s), posemod.fingertip(F, 'index', s)
                    if a is None or b is None:
                        return None
                    d = float(np.linalg.norm(a - b))
                    cost = abs(d - gap * k) + 0.00006 * (j1 + j2 + op + tc)      # the gentlest hand that does it
                    if best is None or cost < best[0]:
                        best = (cost, d, j1, j2, op, tc)
    _, d, j1, j2, op, tc = best
    curl['index'] = [j1, j2, j2 * 0.5]
    side['thumb'] = {'oppose': op, 'curl': [tc * 0.6, tc]}
    posemod.set_fingers(F, {s: side})
    return d


def match_in_fingers(F, hand='hand_r', lit=True):
    """A 50 mm match pinched between thumb and forefinger of `hand`, upright (the way she holds a
    syringe): the stick starts 12 mm below the pinch, the flame burns on its head. Returns
    (objects, flame point, pinch point). No light is made here: the cover puts its light AT the flame."""
    k = F.height / 1.66
    s = hand[-1]
    tt, it = posemod.fingertip(F, 'thumb', s), posemod.fingertip(F, 'index', s)
    if tt is None or it is None:
        pinch_pt = Vector(posemod.grip_world(F, hand))
    else:
        pinch_pt = Vector((tt + it) / 2)
    up = Vector((0, 0, 1))
    base = pinch_pt - up * 0.012 * k
    L = MATCH_LEN * k
    bpy.ops.mesh.primitive_cylinder_add(radius=0.0015 * k, depth=L, vertices=8, location=base + up * L / 2)
    stick = bpy.context.active_object
    stick.data.materials.append(stage.mat_flat('match_wood', common.hex_to_linear('#CDBB98'), rough=0.8))
    bpy.ops.mesh.primitive_uv_sphere_add(radius=0.0025 * k, segments=8, ring_count=6, location=base + up * (L + 0.0008 * k))
    head = bpy.context.active_object
    head.scale = (1, 1, 1.4)
    head.data.materials.append(stage.mat_flat('match_head', common.hex_to_linear('#3A2622'), rough=0.7))
    objs = [stick, head]
    flame = base + up * (L + 0.014 * k)
    if lit:
        bpy.ops.mesh.primitive_uv_sphere_add(radius=0.006 * k, segments=14, ring_count=10, location=flame)
        fl = bpy.context.active_object
        fl.name = 'match_flame'
        fl.scale = (0.72, 0.72, 2.6)
        fl.data.materials.append(stage.mat_emit('match_flame', common.hex_to_linear('#FFC978'), 14.0))
        fl.visible_shadow = False
        objs.append(fl)
    return objs, flame, pinch_pt


def _cup_hand(F, pose, flame, log):
    """The other hand cupped behind the flame: its palm centre at flame + cup_offset (figure axes), the
    palm turned to the flame, the fingers along cup_fingers. The wrist target is found by solving the
    arm, turning the hand and correcting, three times. Logs how far the palm ended from its place."""
    C = pose.get('cover', {})
    hand = C.get('cup_hand', 'hand_l')
    k = F.height / 1.66
    want = Vector(flame) + _fig(C.get('cup_offset', [0.058, 0.03, -0.015])) * k
    fingers = _fig(C.get('cup_fingers', [-0.2, -0.85, 0.42]))
    pole = Vector(posemod.head_world(F, 'upperarm_' + hand[-1])) + _fig(C.get('cup_pole', [0.7, 0.15, 0.45]))
    target = Vector(posemod.head_world(F, hand)) + (want - Vector(posemod.grip_world(F, hand)))
    err = 0.0
    for _ in range(3):
        posemod.solve_arm(F, hand, target, pole, [])
        posemod.orient_hand(F, hand, palm=Vector(flame) - want, fingers=fingers)
        err_v = want - Vector(posemod.grip_world(F, hand))
        err = err_v.length
        target = target + err_v
    log.append('cover: the cupped %s hand: its palm is %.1f cm from its place, %.1f cm from the flame' % (
        'left' if hand[-1] == 'l' else 'right', err * 100, (Vector(posemod.grip_world(F, hand)) - Vector(flame)).length * 100))
    return err


def solve_frame(cam, eyes, flame, ground, res, lens=70.0, cam_z=0.5, eyes_y=0.20, ground_y=0.95, flame_x=0.58):
    """A level camera on -Y that looks along +Y (verticals stay vertical), at height cam_z. Its distance
    is the one at which her eyes sit at eyes_y of the frame's height and the cobbles under the tortoise
    (`ground`) at ground_y: she, the flame and the whole tortoise are in the frame whatever the rig's
    reach is. The lens is then shifted: the eyes to their height, the flame to flame_x of the width.
    Returns the pixel places."""
    cd = cam.data
    cd.type = 'PERSP'
    cd.lens = lens
    cd.shift_x = cd.shift_y = 0
    cam.rotation_mode = 'XYZ'
    cam.rotation_euler = (math.radians(90), 0, 0)
    mid = (Vector(eyes) + Vector(flame)) / 2
    d = 3.0
    for _ in range(10):
        cam.location = (mid.x, mid.y - d, cam_z)
        ey = stage.project(cam, eyes, res)[1]
        gy = stage.project(cam, ground, res)[1]
        got = (gy - ey) / res[1]
        if got < 1e-4:
            break
        d *= got / (ground_y - eyes_y)
    cam.location = (mid.x, mid.y - d, cam_z)
    fy = stage.project(cam, flame, res)[1] + (res[1] * eyes_y - stage.project(cam, eyes, res)[1])
    fx, fy = stage.solve_shift(cam, flame, (res[0] * flame_x, fy), res)
    ex, ey = stage.project(cam, eyes, res)
    gx, gy = stage.project(cam, ground, res)
    return {'flame_px': (fx, fy), 'eyes_px': (ex, ey), 'ground_px': (gx, gy), 'distance_m': d}


def render_cover(F, pose, path, res=(1920, 1080), samples=24, log=None, standins=('scarf', 'braid', 'watch', 'lighter', 'pole'),
                 yaw=47.0, lens=70.0, cam_z=0.50, eyes_y=0.20, ground_y=0.95, flame_x=0.58, fstop=2.8,
                 match_w=0.3, face_w=24.0, face_cone=40.0, sky=0.9, moon=0.9, rim_w=26.0, exposure=0.9,
                 wall_back=2.8, glow=0.0, close=None, check_self_light=True):
    """Pose her, build the match, the cupped hand, the tortoise, the stand-ins, the place and the light,
    solve the frame and render it. `close`: a path for a second render of her face and hands, the same
    camera at a longer focal length (up to twice: as long as keeps her eyes and the flame both well
    inside the frame), rendered, not enlarged. Returns the measured numbers."""
    log = log if log is not None else []
    k = F.height / 1.66
    C = pose.get('cover', {})
    stage.figure_no_self_light(F)
    posemod.apply(F, pose, log)
    made = {'objects': [], 'lights': [], 'tortoise': [], 'markers': {}}
    # the match pinched in her fingers, then the other hand cupped behind its flame
    gap = pinch(F, pose, C.get('match_hand', 'hand_r'))
    if gap is not None:
        log.append('cover: thumb and forefinger closed on the match, %.1f cm between the fingertips' % (gap * 100))
    mobjs, flame, _ = match_in_fingers(F, C.get('match_hand', 'hand_r'))
    made['objects'] += mobjs
    _cup_hand(F, pose, flame, log)
    # the tortoise: the lantern's wick a hand's width from the match, further along lantern_dir
    ld = _fig(C.get('lantern_dir', [0.5, -0.85]), 2)
    ld.z = 0
    ld.normalize()
    pair, lflame0, tobjs = stage.tortoise_with_lantern(loc=(0, 0, 0), yaw_deg=float(C.get('tortoise_yaw', -35)), lit=False)
    from scipy.spatial import cKDTree
    her = stage.world_points(F.meshes)
    her = cKDTree(her[her[:, 2] < 0.45 * k])
    lgap = float(C.get('lantern_gap', 0.10)) * k
    for _ in range(14):                      # never inside her coat: he steps away along lantern_dir until he is clear of her
        want_xy = Vector(flame) + ld * lgap
        pair.location = (want_xy.x - float(lflame0[0]), want_xy.y - float(lflame0[1]), 0.0)
        bpy.context.view_layer.update()
        clear = float(her.query(stage.world_points([o for o in tobjs if o.type == 'MESH']))[0].min())
        if clear >= 0.02 * k:
            break
        lgap += 0.02 * k
    lflame = np.array(lflame0) + np.array([pair.location.x, pair.location.y, 0.0])
    made['tortoise'] = [pair] + tobjs
    log.append('cover: the tortoise stands %.0f cm clear of her (the lantern %.0f cm along from the match)' % (clear * 100, lgap * 100))
    log.append('cover: the match burns %.0f cm above the cobbles, %.0f cm from the lantern\'s wick (which is at %.0f cm)' % (
        flame.z * 100, (Vector(flame) - Vector(lflame)).length * 100, lflame[2] * 100))
    # our stand-ins on her, and the two things on the cobbles
    st = stage.standins(F, [n for n in ('scarf', 'braid', 'watch') if n in standins], where='the cover')
    if 'lighter' in standins:
        kr = posemod.head_world(F, 'calf_r') if 'calf_r' in F.arm.pose.bones else np.zeros(3)
        off = C.get('lighter_from_knee_r', [-0.14, -0.16])
        st += stage.standin_lighter((float(kr[0]) + off[0] * k, float(kr[1]) + off[1] * k), yaw_deg=25)
    if 'pole' in standins:
        ps, pd = C.get('pole_start', [0.50, 0.55]), C.get('pole_dir', [0.10, -1.0])
        st += stage.standin_pole_on_ground((ps[0] * k, ps[1] * k, 0), (pd[0], pd[1], 0), length=1.80)
    made['objects'] += st
    posemod._keep_with(F, made['objects'] + [pair])
    if st:
        log.append('cover stand-ins: %s' % ', '.join(n for n in ('scarf', 'braid', 'watch', 'lighter', 'pole') if n in standins))
    mk_flame = posemod._marker(F, 'mk_match', flame)
    mk_lantern = posemod._marker(F, 'mk_lantern', lflame)
    made['markers'] = {'match': mk_flame, 'lantern': mk_lantern}
    # where her eyes are, before the turn: the head joint, up the head and out along the face
    A = F.arm.matrix_world
    hb = F.arm.pose.bones['head']
    R = A.to_3x3().normalized() @ hb.matrix.to_3x3() @ hb.bone.matrix_local.to_3x3().inverted() @ A.to_3x3().normalized().inverted()
    eyes0 = Vector(A @ hb.head) + R @ Vector((0, -0.075 * k, 0.105 * k))
    mk_eyes = posemod._marker(F, 'mk_eyes', eyes0)
    made['markers']['eyes'] = mk_eyes
    # she faces screen right, turned towards the camera
    stage.set_yaw(F, yaw)
    flame_w = Vector(posemod.marker_world(mk_flame))
    eyes_w = Vector(posemod.marker_world(mk_eyes))
    # the place and the night
    place = stage.build_cover_place(wall_y=wall_back, glow=glow)
    stage.world_gradient('#141B2C', '#262B3D', strength=sky)
    if moon > 0:      # the moon from behind her back, raking along the wall: her face is on its dark side
        stage.sun_light('moon_cover', (-0.75, -0.25, 0.60), common.hex_to_linear('#B7C3D9'), moon, angle_deg=3.0)
    # ONE warm source: the point light at the flame, and its cone towards her face
    warm = common.hex_to_linear('#FFAE63')
    ml = stage.point_light('match_light', tuple(flame_w), warm, match_w, radius=0.008 * k)
    made['lights'].append(ml)
    if face_w > 0:
        fs = stage.spot_light('match_to_face', tuple(flame_w), tuple(eyes_w - Vector((0, 0, 0.03 * k))), warm, face_w,
                              cone_deg=face_cone, blend=0.6, radius=0.03 * k)
        made['lights'].append(fs)
    # the thinnest cool rim from behind her, above: her back edge, the back of the head, the braid loop
    yr = math.radians(yaw)
    back = Vector((-math.sin(yr), math.cos(yr), 0))
    head_w = Vector(A @ hb.head)
    rim = stage.area_light('rim_sky_cover', tuple(head_w + back * 1.2 + Vector((-0.5, 0.5, 0.9))), tuple(head_w + Vector((0, 0, -0.30))),
                           0.25, common.hex_to_linear('#8FA3C8'), rim_w, size_y=1.6)
    stage.link_light(rim, list(F.meshes) + [o for o in st if o.type == 'MESH' and o.name.startswith('standin_braid')])
    made['lights'].append(rim)
    bpy.context.view_layer.update()
    cam = stage.camera('covercam')
    tco = stage.world_points([o for o in tobjs if o.type == 'MESH'])
    near = tco[np.argmin(tco[:, 1] + 4.0 * tco[:, 2])]                 # the tortoise's foot nearest the camera
    ground_w = Vector((float(near[0]), float(near[1]), 0.0))
    fr = solve_frame(cam, eyes_w, flame_w, ground_w, res, lens=lens, cam_z=cam_z * k, eyes_y=eyes_y, ground_y=ground_y, flame_x=flame_x)
    cd = cam.data
    cd.dof.use_dof = True
    # focus nearer her face than her hands: she is the subject
    focus_pt = eyes_w.lerp(flame_w, 0.35)
    cd.dof.focus_distance = abs(focus_pt.y - cam.location.y)
    cd.dof.aperture_fstop = fstop
    cd.dof.aperture_blades = 7
    sc = bpy.context.scene
    sc.cycles.diffuse_bounces = 2
    sc.cycles.glossy_bounces = 2
    looks = [i.identifier for i in sc.view_settings.bl_rna.properties['look'].enum_items]
    if 'AgX - Base Contrast' in looks:
        sc.view_settings.look = 'AgX - Base Contrast'
    out = {'flame_px': [round(v, 1) for v in fr['flame_px']], 'eyes_px': [round(v, 1) for v in fr['eyes_px']],
           'head_px': [round(v, 1) for v in stage.project(cam, head_w, res)],
           'camera': {'yaw_deg': yaw, 'lens_mm': lens, 'height_m': round(cam_z * k, 3), 'distance_m': round(fr['distance_m'], 2),
                      'fstop': fstop, 'focus_m': round(cd.dof.focus_distance, 2)},
           'light': {'match_point_w': match_w, 'match_cone_to_face_w': face_w, 'cone_deg': face_cone, 'sky': sky, 'moon': moon,
                     'rim_w': rim_w, 'exposure': exposure,
                     'note': 'one warm source: a point light at the flame and a cone from the same point towards her face'},
           'made': made}
    for nm in ('_scarf', '_braid', '_watch'):
        if nm in F.__dict__:
            out[nm[1:]] = F.__dict__[nm]
    face_px_h = abs(stage.project(cam, eyes_w + Vector((0, 0, 0.07 * k)), res)[1] - stage.project(cam, eyes_w - Vector((0, 0, 0.11 * k)), res)[1])
    out['face_px_tall'] = round(face_px_h, 0)
    log.append('cover: camera %.2f m away at %.2f m height, %.0f mm, f/%.1f; flame at (%.0f, %.0f) px, eyes at (%.0f, %.0f) px of %dx%d; '
               'her face is about %.0f px tall' % (fr['distance_m'], cam_z * k, lens, fstop, fr['flame_px'][0], fr['flame_px'][1],
                                                   fr['eyes_px'][0], fr['eyes_px'][1], res[0], res[1], face_px_h))
    if check_self_light:
        sc.view_settings.exposure = exposure                 # measured as the cover will be shown
        flames = [o for o in made['objects'] if o.name.startswith('match_flame')] + ([place['glow']] if 'glow' in place else [])
        out['self_light_peak'] = round(stage.lights_off_peak(hide=flames), 4)
        log.append('cover: lights-off check, brightest pixel %.3f (0 = nothing on her or around her gives off light of its own)' % out['self_light_peak'])
    stage.render(path, res, samples, exposure=exposure)
    if close:
        span = abs(fr['flame_px'][1] - fr['eyes_px'][1]) / float(res[1])       # eyes to flame, as a share of the frame's height
        factor = max(1.0, min(2.0, 0.60 / max(span, 1e-3)))                     # after it: eyes near 22 %, the flame near 82 %
        cd.lens = lens * factor
        stage.solve_shift(cam, eyes_w.lerp(flame_w, 0.47), (res[0] / 2.0, res[1] * 0.50), res)
        stage.render(close, res, samples, exposure=exposure)
        cd.lens = lens
        out['close_factor'] = round(factor, 2)
        log.append('cover: the close frame of her face and hands is the same camera at %.2f times the focal length' % factor)
    return out


# ---------------------------------------------------------------------------------------------
# round 1's key frame, unchanged (for comparison: board option --old-key writes key_r1.jpg)
# ---------------------------------------------------------------------------------------------

def render_key_r1(F, pose, path, res=(1920, 1080), samples=160, log=None, side='left', fstop=1.6,
                  lens=90.0, candle_w=5.0, match_w=4.0, moon=2.0, sky=1.2, exposure=1.1, yaw=-54.0, wall_back=3.0,
                  flame_at=(0.64, 0.70), frame=1.9, rim_w=30.0,
                  standins=('braid', 'lighter', 'pole')):
    """Round 1's frame: night, three-quarter front from her left at 54 degrees, 90 mm at chest height,
    the lantern's candle and a match as lights, a bare wall foot far behind (a near-black void), the
    torus scarf and the open ring of a braid. Kept so that the old and the new cover can be compared."""
    log = log if log is not None else []
    r = posemod.apply(F, pose, log)
    made = posemod.build_props(F, pose, r, log, lit=True)
    k = F.height / 1.66
    st = []
    if 'scarf' in standins:
        st += stage.standin_scarf_ring_r1(F)
    if 'braid' in standins:
        st += stage.standin_braid_ring_r1(F)
    if 'lighter' in standins:
        st += stage.standin_lighter((-0.25 * k, -0.12 * k), yaw_deg=25)
    if 'pole' in standins:
        st += stage.standin_pole_on_ground((-0.36 * k, 0.62 * k, 0), (0.12, -1, 0), length=1.80)
    if st:
        posemod._keep_with(F, st)
        log.append('stand-ins: %s' % ', '.join(sorted(standins)))
    yaw = yaw if yaw is not None else (45.0 if side == 'right' else -45.0)
    stage.set_yaw(F, yaw)
    for l in made['lights']:
        if l.name.startswith('match_light'):
            l.data.energy = match_w
    for o in bpy.data.objects:
        if o.type == 'LIGHT' and o.name.startswith('candle'):
            o.data.energy = candle_w
    stage.build_street(wall_y=stage.WALL_Y + wall_back, gutter=False)
    stage.world_gradient('#182033', '#2A2F44', strength=sky)
    stage.sun_light('moon_rim', (-0.55, 0.85, 0.55) if side == 'right' else (0.55, 0.85, 0.55),
                    common.hex_to_linear('#B7C3D9'), moon, angle_deg=2.0)
    yr = math.radians(yaw)
    back = Vector((-math.sin(yr), math.cos(yr), 0))
    head0 = Vector(np.array(F.arm.matrix_world @ F.arm.pose.bones['head'].head))
    stage.area_light('rim_sky', tuple(head0 + back * 1.1 + Vector((0, 0.4, 0.8))), tuple(head0 + Vector((0, 0, -0.35))),
                     0.25, common.hex_to_linear('#8FA3C8'), rim_w, size_y=1.6)
    bpy.context.view_layer.update()
    flame = Vector(posemod.marker_world(made['markers']['lantern']))
    head = Vector(np.array(F.arm.matrix_world @ F.arm.pose.bones['head'].head)) if F.arm else Vector((0, 0, 1.0))
    cam = stage.camera('keycam')
    cd = cam.data
    cd.type = 'PERSP'
    cd.lens = lens
    chest = 0.62 * (head.z) + 0.1
    mid = (flame + head) / 2
    fov = 2 * math.atan(cd.sensor_height / 2 / lens)
    frame_h = frame * F.height / 1.66
    d = (frame_h / 2) / math.tan(fov / 2)
    cam.location = (mid.x, mid.y - d, chest)
    cam.rotation_mode = 'XYZ'
    cam.rotation_euler = (math.radians(90), 0, 0)
    cd.shift_x = cd.shift_y = 0
    fx, fy = stage.solve_shift(cam, flame, (res[0] * flame_at[0], res[1] * flame_at[1]), res)
    hx, hy = stage.project(cam, head, res)
    log.append('key (round 1 frame): flame at (%.0f, %.0f) px, head at (%.0f, %.0f) px of %dx%d' % (fx, fy, hx, hy, res[0], res[1]))
    cd.dof.use_dof = True
    cd.dof.focus_distance = (head - cam.location).length * 0.5 + (flame - cam.location).length * 0.5
    cd.dof.aperture_fstop = fstop
    cd.dof.aperture_blades = 7
    sc = bpy.context.scene
    sc.cycles.diffuse_bounces = 2
    sc.cycles.glossy_bounces = 1
    sc.view_settings.look = 'AgX - Base Contrast' if 'AgX - Base Contrast' in [i.identifier for i in sc.view_settings.bl_rna.properties['look'].enum_items] else sc.view_settings.look
    stage.render(path, res, samples, exposure=exposure)
    return {'flame_px': (fx, fy), 'head_px': (hx, hy), 'made': made}


render_key = render_key_r1          # the name round 1's callers used
