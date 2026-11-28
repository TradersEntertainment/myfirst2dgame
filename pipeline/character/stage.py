"""Blender side of the character studio: load and normalise a figure, find its front, build the
atelier and the street, light them, render. Runs inside the bpy module (`import bpy`).

Conventions here (Blender world): metres, Z up, the camera of every turnaround / game view on -Y
looking +Y (so +Y is "into the screen", scene +Z of TECH_SPEC), the figure's front turned to -Y,
her left to +X, feet on z = 0, the body axis through the origin.
"""
import math
import os
import time

import bpy
import numpy as np
from mathutils import Matrix, Vector

from . import common

THREADS = 2
LOG = []
# SUNTURN_RENDER_DEVICE: CPU (default; 2 threads, for this shared machine) or GPU (Cycles on OptiX,
# falling back to CUDA, then HIP / Metal / oneAPI; all threads). SUNTURN_RENDER_QUALITY: a multiplier
# on every sample count (default 1.0). SUNTURN_RENDER_SCALE: a multiplier on the board's tile sizes
# (default 1.0, or 1.5 when the quality is above 1.5); game-size frames and silhouettes keep their size.
DEVICE = os.environ.get('SUNTURN_RENDER_DEVICE', 'CPU').strip().upper()
QUALITY = float(os.environ.get('SUNTURN_RENDER_QUALITY', '1.0') or 1.0)
SCALE = float(os.environ.get('SUNTURN_RENDER_SCALE') or (1.5 if QUALITY > 1.5 else 1.0))
_GPU = None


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


def log(msg):
    LOG.append(msg)
    print('[character]', msg, flush=True)


# ---------------------------------------------------------------------------------------------
# scene basics
# ---------------------------------------------------------------------------------------------

def reset():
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
    sc.render.use_persistent_data = True
    sc.view_settings.view_transform = 'AgX'
    sc.view_settings.look = 'AgX - Medium High Contrast'
    sc.view_settings.exposure = 0.0
    sc.render.resolution_percentage = 100
    w = bpy.data.worlds.new('world')
    sc.world = w
    return sc


def render(path, res, samples, exposure=None, transparent=False):
    sc = bpy.context.scene
    sc.render.resolution_x, sc.render.resolution_y = int(res[0]), int(res[1])
    sc.cycles.samples = max(1, int(round(samples * QUALITY)))
    sc.render.film_transparent = transparent
    sc.render.image_settings.color_mode = 'RGBA' if transparent else 'RGB'
    if exposure is not None:
        sc.view_settings.exposure = exposure
    sc.render.filepath = path
    t = time.time()
    bpy.ops.render.render(write_still=True)
    log('rendered %s %dx%d %d spp in %.1f s' % (os.path.basename(path), res[0], res[1], sc.cycles.samples, time.time() - t))
    return path


def import_glb(path):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=common.decode(path))
    new = [o for o in bpy.data.objects if o not in before]
    for o in new:
        o.select_set(False)
        if o.rotation_mode == 'QUATERNION':      # the importer's default; we use Euler angles
            q = o.rotation_quaternion.copy()
            o.rotation_mode = 'XYZ'
            o.rotation_euler = q.to_euler('XYZ')
    return new


def world_points(objs):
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


def empty(name, parent=None, loc=(0, 0, 0)):
    e = bpy.data.objects.new(name, None)
    bpy.context.scene.collection.objects.link(e)
    e.location = loc
    if parent is not None:
        e.parent = parent
    return e


def look_at(ob, target, roll_up=(0, 0, 1)):
    d = Vector(target) - ob.location
    ob.rotation_mode = 'XYZ'
    ob.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()


# ---------------------------------------------------------------------------------------------
# the figure
# ---------------------------------------------------------------------------------------------

class Figure:
    """turn (empty, the turntable) > norm (empty: front to -Y, scale, feet on 0) > imported objects."""

    def __init__(self):
        self.turn = None
        self.norm = None
        self.arm = None
        self.meshes = []
        self.height = 1.66
        self.front = {}
        self.rest = {}          # bone name -> world head position at rest (figure metres)
        self.src = None


def _horizontal(v):
    v = np.array([v[0], v[1], 0.0])
    n = np.linalg.norm(v)
    return v / n if n > 1e-9 else v


def front_from_rig(arm):
    mw = arm.matrix_world
    P = {b.name: np.array(mw @ b.head_local) for b in arm.data.bones}
    out = {'method': 'rig'}
    votes = []
    if all(k in P for k in ('ball_l', 'ball_r', 'foot_l', 'foot_r')):
        toe = _horizontal((P['ball_l'] + P['ball_r']) / 2 - (P['foot_l'] + P['foot_r']) / 2)
        votes.append(('toes', toe))
    if 'upperarm_l' in P and 'upperarm_r' in P:
        left = _horizontal(P['upperarm_l'] - P['upperarm_r'])
        votes.append(('shoulders (left x up)', np.cross(left, [0, 0, 1.0])))
    elif 'thigh_l' in P and 'thigh_r' in P:
        left = _horizontal(P['thigh_l'] - P['thigh_r'])
        votes.append(('hips (left x up)', np.cross(left, [0, 0, 1.0])))
    if not votes:
        return None
    f = _horizontal(sum(v for _, v in votes))
    angles = [math.degrees(math.acos(max(-1, min(1, float(np.dot(v, f)))))) for _, v in votes]
    spread = max(angles) * 2 if len(votes) > 1 else 90.0
    out['vector'] = f.tolist()
    out['votes'] = {n: [round(float(x), 3) for x in v[:2]] for n, v in votes}
    out['disagreement_deg'] = round(spread, 1)
    out['confidence'] = 'high' if (len(votes) > 1 and spread < 20) else ('medium' if spread < 45 else 'low')
    out['note'] = ('the toes (foot -> ball bones) and the left-right axis of the shoulders agree within %.0f deg'
                   % spread) if len(votes) > 1 else 'one cue only'
    return out


def front_from_geometry(co, height=None):
    if height:                                     # measure in real metres
        co = co * (height / (co[:, 2].max() - co[:, 2].min()))
    return _front_from_geometry(co)


def _front_from_geometry(co):
    """The front of a figure from its vertices alone. Two cues, scored over 72 directions:
    (1) toes: how far the lowest slice (the soles) reaches beyond the ankle slice in a direction,
        minus how far it reaches the opposite way (shoes stick out forward much more than back);
    (2) lap: the horizontal offset of the lower body's centroid from the upper body's (knees
        forward of the back: decisive for a seated figure, near zero for a standing one).
    A weak prior for +X (the generator's usual facing) breaks ties. Confidence from the margin."""
    z0, z1 = co[:, 2].min(), co[:, 2].max()
    H = z1 - z0
    sole = co[co[:, 2] < z0 + 0.035 * H]
    ankle = co[(co[:, 2] > z0 + 0.06 * H) & (co[:, 2] < z0 + 0.10 * H)]
    low = co[(co[:, 2] > z0 + 0.05 * H) & (co[:, 2] < z0 + 0.45 * H)]
    up = co[(co[:, 2] > z0 + 0.55 * H) & (co[:, 2] < z0 + 0.85 * H)]
    angs = np.radians(np.arange(0, 360, 5))
    D = np.stack([np.cos(angs), np.sin(angs)], 1)

    def reach(pts):
        return (pts[:, :2] @ D.T).max(0) if len(pts) else np.zeros(len(D))
    rs, ra = reach(sole), reach(ankle)
    toe = rs - ra                                  # protrusion of the soles beyond the ankles
    toe_score = toe - np.roll(toe, 36)             # forward minus backward (180 deg = 36 steps)
    # the soles' centroid lies ahead of the ankles' centroid (splayed feet cancel out)
    toe_c = (sole[:, :2].mean(0) - ankle[:, :2].mean(0)) if len(sole) and len(ankle) else np.zeros(2)
    toe_c_score = D @ toe_c
    lap = (low[:, :2].mean(0) - up[:, :2].mean(0)) if len(low) and len(up) else np.zeros(2)
    lap_score = D @ lap
    prior = 0.02 * np.maximum(D[:, 0], 0)          # a tie-break only: the generator usually faces +X
    score = 0.5 * toe_score / (0.04 * H) + toe_c_score / (0.015 * H) + lap_score / (0.06 * H) + prior
    i = int(np.argmax(score))
    best = angs[i]
    opp = score[(i + 36) % 72]
    side = max(score[(i + 18) % 72], score[(i - 18) % 72])
    margin = (score[i] - max(opp, side)) / (abs(score[i]) + 1e-6)
    coarse = math.degrees(best) % 360
    deg, sym = _refine_by_symmetry(co, coarse)
    snapped = round(deg / 90.0) * 90 % 360
    if abs(((deg - snapped + 180) % 360) - 180) <= 6:
        deg = snapped
    f = np.array([math.cos(math.radians(deg)), math.sin(math.radians(deg)), 0.0])
    conf = 'high' if margin > 0.5 else ('medium' if margin > 0.25 else 'low')
    return {
        'method': 'geometry', 'vector': f.tolist(), 'deg': float(deg), 'confidence': conf, 'margin': round(float(margin), 2),
        'toe_forward_cm': round(float(toe[i] * 100), 1), 'toe_backward_cm': round(float(np.roll(toe, 36)[i] * 100), 1),
        'lap_offset_cm': round(float(lap_score[i] * 100), 1),
        'coarse_deg': float(coarse), 'mirror_error_cm': round(sym * 100, 2),
        'sole_centroid_ahead_cm': round(float(toe_c_score[i] * 100), 1),
        'note': 'soles reach %.1f cm beyond the ankles forward, %.1f cm back; sole centroid %.1f cm ahead of the ankles; '
                'lower body %.1f cm forward of the upper; margin over the next direction %.0f %%; the angle refined '
                'by left-right mirror symmetry (%.0f -> %.0f deg, mean mirror error %.1f cm)' % (
                    toe[i] * 100, np.roll(toe, 36)[i] * 100, toe_c_score[i] * 100, lap_score[i] * 100, margin * 100,
                    coarse, deg, sym * 100),
    }


def _refine_by_symmetry(co, coarse_deg, span=35, step=1.0):
    """The angle (near coarse_deg) whose vertical plane mirrors the figure best onto itself."""
    from scipy.spatial import cKDTree
    rng = np.random.default_rng(7)
    pts = co[rng.choice(len(co), size=min(5000, len(co)), replace=False)]
    c = np.array([pts[:, 0].mean(), pts[:, 1].mean(), 0.0])
    p = pts - c
    tree = cKDTree(p)
    best = (1e9, coarse_deg)
    for a in np.arange(coarse_deg - span, coarse_deg + span + 1e-6, step):
        r = math.radians(a)
        n = np.array([-math.sin(r), math.cos(r), 0.0])     # the left-right axis (normal of the mirror plane)
        m = p - 2 * np.outer(p @ n, n)
        d, _ = tree.query(m)
        e = float(np.mean(d))
        if e < best[0]:
            best = (e, a)
    return best[1] % 360, best[0]


def load_figure(glb, rig=None, height=1.66, front_yaw=None, name='fig'):
    """Import, find the front, normalise. Returns a Figure."""
    F = Figure()
    F.height = height
    F.src = rig or glb
    new = import_glb(F.src)
    arm = next((o for o in new if o.type == 'ARMATURE'), None)
    meshes = [o for o in new if o.type == 'MESH']
    if arm is not None:
        # keep the skinned meshes only (the importer adds bone-shape helpers such as an icosphere)
        keep = [o for o in meshes if o.parent is arm or any(m.type == 'ARMATURE' for m in o.modifiers)]
        drop = [o for o in meshes if o not in keep]
        new = [o for o in new if o not in drop]
        for o in drop:
            bpy.data.objects.remove(o, do_unlink=True)
        meshes = keep
    for o in [o for o in new if o.type not in ('MESH', 'ARMATURE') and not o.children]:
        new.remove(o)
        bpy.data.objects.remove(o, do_unlink=True)
    for o in meshes:
        for p in o.data.polygons:
            p.use_smooth = True
    F.arm, F.meshes = arm, meshes
    F.turn = empty(name + '_turn')
    F.norm = empty(name + '_norm', parent=F.turn)
    roots = [o for o in bpy.data.objects if o.parent is None and o not in (F.turn, F.norm)
             and (o is arm or o in meshes or (arm and o in arm.children_recursive) or o in new)]
    for o in roots:
        mw = o.matrix_world.copy()
        o.parent = F.norm
        o.matrix_world = mw
    bpy.context.view_layer.update()
    # the front
    info = front_from_rig(arm) if arm is not None else None
    co = world_points(meshes)
    geo = front_from_geometry(co, height)
    if info is None:
        info = geo
    else:
        g = np.array(geo['vector'])
        agree = math.degrees(math.acos(max(-1, min(1, float(np.dot(g, info['vector']))))))
        info['geometry_check'] = {'deg_from_rig': round(agree, 1), 'geometry_confidence': geo['confidence'], 'note': geo['note']}
    fv = info['vector']
    yaw_src = math.degrees(math.atan2(fv[1], fv[0]))
    if front_yaw is not None:
        info['override'] = float(front_yaw)
        info['confidence'] = 'given'
        yaw_src = float(front_yaw)
    info['front_yaw_in_file_deg'] = round(yaw_src, 1)
    F.front = info
    # rotate so the front goes to -Y (yaw -90 in this frame)
    rot = math.radians(-90.0 - yaw_src)
    F.norm.rotation_euler = (0, 0, rot)
    bpy.context.view_layer.update()
    co = world_points(meshes)
    z0, z1 = co[:, 2].min(), co[:, 2].max()
    s = height / (z1 - z0)
    # the turntable axis: the centre of the legs / coat (z 5-45 %), not of the arms
    band = co[(co[:, 2] > z0 + 0.05 * (z1 - z0)) & (co[:, 2] < z0 + 0.45 * (z1 - z0))]
    c = (band.min(0) + band.max(0)) / 2 if len(band) else (co.min(0) + co.max(0)) / 2
    F.norm.matrix_world = (Matrix.Diagonal((s, s, s, 1.0)) @ Matrix.Translation((-c[0], -c[1], -z0)) @ F.norm.matrix_world)
    bpy.context.view_layer.update()
    if arm is not None:
        mw = arm.matrix_world
        F.rest = {b.name: np.array(mw @ b.head_local) for b in arm.data.bones}
    co = world_points(meshes)
    F.tris = sum(len(o.data.polygons) for o in meshes)
    F.extent = (co.min(0), co.max(0))
    log('figure %s: %d triangles, rig %s, front %s (%s): %s' % (
        os.path.basename(F.src), F.tris, 'yes (%d joints)' % len(arm.data.bones) if arm else 'no',
        info['method'], info['confidence'], info.get('note', '')))
    if 'geometry_check' in info:
        log('  geometry cue alone points %.0f deg from the rig front (%s)' % (
            info['geometry_check']['deg_from_rig'], info['geometry_check']['geometry_confidence']))
    return F


def set_yaw(F, deg):
    F.turn.rotation_euler = (0, 0, math.radians(deg))
    bpy.context.view_layer.update()


def figure_points(F):
    return world_points(F.meshes)


# ---------------------------------------------------------------------------------------------
# landmarks (from the rig when present, else estimated from the geometry)
# ---------------------------------------------------------------------------------------------

def landmarks(F):
    """Figure-space points at yaw 0: head centre, crown, neck, hands, hem, feet. Each says its source."""
    set_yaw(F, 0)
    co = figure_points(F)
    H = co[:, 2].max()
    L = {}
    if F.arm is not None and F.rest:
        R = F.rest
        g = lambda n: R[n] if n in R else None
        head = g('head')
        crown = np.array([head[0], head[1], H])
        L['head'] = ((head + crown) / 2, 'rig')
        L['crown'] = (crown, 'rig')
        L['neck'] = (g('neck_01'), 'rig')
        L['chest'] = (g('spine_05') if g('spine_05') is not None else g('spine_03'), 'rig')
        L['hand_r'] = (g('hand_r'), 'rig')
        L['hand_l'] = (g('hand_l'), 'rig')
        L['pelvis'] = (g('pelvis'), 'rig')
        fl, fr = g('foot_l'), g('foot_r')
        L['feet'] = ((fl + fr) / 2, 'rig')
        # fingertips: the farthest of the finger joints
        for s in ('l', 'r'):
            tips = [R[n] for n in R if n.endswith('_03_' + s)]
            if tips:
                L['hand_' + s] = ((np.mean(tips, 0) + R['hand_' + s]) / 2, 'rig')
    else:
        top = co[co[:, 2] > H * 0.88]
        hc = top.mean(0)
        L['crown'] = (np.array([hc[0], hc[1], H]), 'geometry')
        L['head'] = (np.array([hc[0], hc[1], H - 0.11 * H / 1.66 * 1.66 * 0.6]), 'geometry')
        neck = co[(co[:, 2] > H * 0.80) & (co[:, 2] < H * 0.84)]
        L['neck'] = (neck.mean(0) if len(neck) else np.array([0, 0, H * 0.82]), 'geometry')
        L['chest'] = (np.array([0, 0, H * 0.72]), 'geometry')
        band = co[(co[:, 2] > H * 0.30) & (co[:, 2] < H * 0.70)]
        for s, sign in (('l', 1), ('r', -1)):
            i = np.argmax(sign * band[:, 0])
            p = band[i]
            near = band[np.linalg.norm(band - p, axis=1) < 0.09]
            L['hand_' + s] = (near.mean(0), 'geometry (outermost point between 30 and 70 % of the height)')
        L['pelvis'] = (np.array([0, 0, H * 0.53]), 'geometry')
        L['feet'] = (np.array([0, 0, 0.06]), 'geometry')
    L['height'] = (np.array([0, 0, H]), 'measured')
    return L


# ---------------------------------------------------------------------------------------------
# materials and light helpers
# ---------------------------------------------------------------------------------------------

def mat_flat(name, color_lin, rough=0.85, spec=0.3):
    m = bpy.data.materials.new(name)
    b = m.node_tree.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*color_lin, 1)
    b.inputs['Roughness'].default_value = rough
    if 'Specular IOR Level' in b.inputs:
        b.inputs['Specular IOR Level'].default_value = spec
    return m


def no_emission_sampling(m):
    """Emissive shapes that only have to be SEEN (flames, glass) must not become thousands of mesh
    lights: their light comes from a point light beside them. Keeps render times sane."""
    try:
        m.cycles.emission_sampling = 'NONE'
    except (AttributeError, TypeError):
        pass


def mat_emit(name, color_lin, strength=1.0):
    m = bpy.data.materials.new(name)
    no_emission_sampling(m)
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    e = nt.nodes.new('ShaderNodeEmission')
    e.inputs['Color'].default_value = (*color_lin, 1)
    e.inputs['Strength'].default_value = strength
    o = nt.nodes.new('ShaderNodeOutputMaterial')
    nt.links.new(e.outputs[0], o.inputs['Surface'])
    return m


def world_gradient(top_hex, bottom_hex, strength=1.0, cam_top_hex=None, cam_strength=None):
    """Sky gradient by elevation. Optionally a different colour for what the camera sees (the
    backdrop) than for what lights the scene (keeps an atelier background dark and quiet)."""
    w = bpy.context.scene.world
    nt = w.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    tc = nt.nodes.new('ShaderNodeTexCoord')
    sep = nt.nodes.new('ShaderNodeSeparateXYZ')
    nt.links.new(tc.outputs['Generated'], sep.inputs[0])
    ramp = nt.nodes.new('ShaderNodeValToRGB')
    ramp.color_ramp.elements[0].position = 0.5
    ramp.color_ramp.elements[0].color = (*common.hex_to_linear(bottom_hex), 1)
    ramp.color_ramp.elements[1].position = 0.85
    ramp.color_ramp.elements[1].color = (*common.hex_to_linear(top_hex), 1)
    nt.links.new(sep.outputs['Z'], ramp.inputs[0])
    bg = nt.nodes.new('ShaderNodeBackground')
    bg.inputs['Strength'].default_value = strength
    nt.links.new(ramp.outputs[0], bg.inputs['Color'])
    out = nt.nodes.new('ShaderNodeOutputWorld')
    if cam_top_hex is None:
        nt.links.new(bg.outputs[0], out.inputs['Surface'])
        return
    bg2 = nt.nodes.new('ShaderNodeBackground')
    bg2.inputs['Color'].default_value = (*common.hex_to_linear(cam_top_hex), 1)
    bg2.inputs['Strength'].default_value = cam_strength if cam_strength is not None else strength
    lp = nt.nodes.new('ShaderNodeLightPath')
    mix = nt.nodes.new('ShaderNodeMixShader')
    nt.links.new(lp.outputs['Is Camera Ray'], mix.inputs[0])
    nt.links.new(bg.outputs[0], mix.inputs[1])
    nt.links.new(bg2.outputs[0], mix.inputs[2])
    nt.links.new(mix.outputs[0], out.inputs['Surface'])


def area_light(name, loc, target, size, color, power, size_y=None, spread=None):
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
    if spread is not None:
        ld.spread = math.radians(spread)
    o = bpy.data.objects.new(name, ld)
    bpy.context.scene.collection.objects.link(o)
    o.location = loc
    look_at(o, target)
    return o


def point_light(name, loc, color, watts, radius=0.02, shadow=True):
    ld = bpy.data.lights.new(name, 'POINT')
    ld.energy = watts
    ld.color = color
    ld.shadow_soft_size = radius
    ld.use_shadow = shadow
    o = bpy.data.objects.new(name, ld)
    bpy.context.scene.collection.objects.link(o)
    o.location = loc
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
    return cam


def project(cam, p, res):
    """World point -> pixel (x right, y down) for the scene camera."""
    from bpy_extras.object_utils import world_to_camera_view
    sc = bpy.context.scene
    sc.render.resolution_x, sc.render.resolution_y = int(res[0]), int(res[1])
    bpy.context.view_layer.update()
    v = world_to_camera_view(sc, cam, Vector(p))
    return (v.x * res[0], (1 - v.y) * res[1])


# ---------------------------------------------------------------------------------------------
# the atelier
# ---------------------------------------------------------------------------------------------

ATELIER_GROUND = '#2B2A29'     # dark neutral (sRGB); the sweep in the light reads L ~0.25-0.3


def build_atelier():
    """A dark neutral cyclorama, a soft key from the upper left front, a low cool fill, a narrow
    rim from the upper right back; the world gives only a faint neutral ambient."""
    import bmesh
    me = bpy.data.meshes.new('sweep')
    bm = bmesh.new()
    prof = []
    for i in range(25):                      # floor from y -14 to 3, then a quarter circle r 2.5 up to a wall
        prof.append((-14 + i * (17.0 / 24), 0.0))
    for i in range(1, 17):
        a = math.radians(90 * i / 16)
        prof.append((3 + 2.5 * math.sin(a), 2.5 - 2.5 * math.cos(a)))
    prof.append((5.5, 9.0))
    W = 14.0
    rows = []
    for (y, z) in prof:
        rows.append((bm.verts.new((-W, y, z)), bm.verts.new((W, y, z))))
    for a, b in zip(rows, rows[1:]):
        bm.faces.new((a[0], a[1], b[1], b[0]))
    bm.to_mesh(me)
    bm.free()
    for p in me.polygons:
        p.use_smooth = True
    ob = bpy.data.objects.new('sweep', me)
    bpy.context.scene.collection.objects.link(ob)
    ob.data.materials.append(mat_flat('sweep', common.hex_to_linear(ATELIER_GROUND), rough=0.95, spec=0.2))
    world_gradient('#3A3D42', '#2A2B2D', strength=0.35, cam_top_hex='#141516', cam_strength=1.0)
    key = area_light('key', (-2.9, -3.1, 3.5), (0, 0, 1.05), 2.6, (1.0, 0.93, 0.84), 1300)
    fill = area_light('fill', (3.6, -2.6, 0.7), (0, 0, 0.9), 3.2, (0.70, 0.80, 1.0), 170)
    rim = area_light('rim', (1.7, 3.0, 2.9), (0, 0, 1.35), 0.35, (0.86, 0.92, 1.0), 900, size_y=2.4)
    rim2 = area_light('rim_l', (-2.2, 2.6, 2.2), (0, 0, 1.2), 0.3, (0.86, 0.92, 1.0), 260, size_y=1.8)
    return {'sweep': ob, 'key': key, 'fill': fill, 'rim': rim, 'rim_l': rim2}


def ortho_camera(cam, centre_z, frame_h, tilt_deg=5.0, dist=12.0):
    cd = cam.data
    cd.type = 'ORTHO'
    cd.ortho_scale = frame_h
    t = math.radians(tilt_deg)
    cam.location = (0, -dist * math.cos(t), centre_z + dist * math.sin(t))
    cam.rotation_mode = 'XYZ'
    cam.rotation_euler = (math.radians(90) - t, 0, 0)
    cd.shift_x = cd.shift_y = 0.0


def persp_camera(cam, target, yaw_deg, frame_h, lens=100.0, pitch_deg=4.0, aspect=1.0):
    """A perspective camera that frames `frame_h` metres vertically around `target`, looking at it
    from the front direction (-Y) turned by yaw (around the target)."""
    cd = cam.data
    cd.type = 'PERSP'
    cd.lens = lens
    fov = 2 * math.atan(cd.sensor_height / 2 / lens)
    d = (frame_h / 2) / math.tan(fov / 2)
    y = math.radians(yaw_deg)
    p = math.radians(pitch_deg)
    dirv = Vector((-math.sin(y), -math.cos(y), 0)) * math.cos(p) + Vector((0, 0, math.sin(p)))
    cam.location = Vector(target) + dirv * d
    look_at(cam, target)
    cd.shift_x = cd.shift_y = 0.0


# ---------------------------------------------------------------------------------------------
# props: the tortoise and his lantern, the pole, the door step
# ---------------------------------------------------------------------------------------------

def _glow_panes(mat, strength, color_lin):
    """Generator lanterns have their glass painted opaque white. Make the pale, unsaturated texels
    (glass, candle) emit warm light; leave the brass (saturated, darker) alone. Not a retouch of a
    character: a stand-in for the glass slot the ingest will add."""
    nt = mat.node_tree
    bsdf = next((n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED'), None)
    tex = None
    if bsdf is not None and bsdf.inputs['Base Color'].is_linked:
        tex = bsdf.inputs['Base Color'].links[0].from_node
    if bsdf is None or tex is None:
        return False
    hsv = nt.nodes.new('ShaderNodeSeparateColor')
    hsv.mode = 'HSV'
    nt.links.new(tex.outputs['Color'], hsv.inputs[0])
    # mask = smoothstep(V, 0.55..0.8) * (1 - smoothstep(S, 0.25..0.5))
    v = nt.nodes.new('ShaderNodeMapRange')
    v.inputs['From Min'].default_value, v.inputs['From Max'].default_value = 0.55, 0.85
    v.interpolation_type = 'SMOOTHSTEP'
    nt.links.new(hsv.outputs[2], v.inputs['Value'])
    s = nt.nodes.new('ShaderNodeMapRange')
    s.inputs['From Min'].default_value, s.inputs['From Max'].default_value = 0.45, 0.20
    s.interpolation_type = 'SMOOTHSTEP'
    nt.links.new(hsv.outputs[1], s.inputs['Value'])
    mul = nt.nodes.new('ShaderNodeMath')
    mul.operation = 'MULTIPLY'
    nt.links.new(v.outputs[0], mul.inputs[0])
    nt.links.new(s.outputs[0], mul.inputs[1])
    mul2 = nt.nodes.new('ShaderNodeMath')
    mul2.operation = 'MULTIPLY'
    mul2.inputs[1].default_value = strength
    nt.links.new(mul.outputs[0], mul2.inputs[0])
    bsdf.inputs['Emission Color'].default_value = (*color_lin, 1)
    nt.links.new(mul2.outputs[0], bsdf.inputs['Emission Strength'])
    return True


def load_prop(path, size_axis, metres, front_to='+X'):
    """Import a generator prop as one parent empty, scaled so size_axis ('length' = longest
    horizontal, 'height') is `metres`, on the ground, centred. The prop's long axis is turned to X
    and its front found from its geometry (for the tortoise: the head end is the narrower, lower end)."""
    new = import_glb(path)
    meshes = [o for o in new if o.type == 'MESH']
    root = empty(os.path.basename(os.path.dirname(path)) + '_root')
    for o in [o for o in new if o.parent is None]:
        mw = o.matrix_world.copy()
        o.parent = root
        o.matrix_world = mw
    for o in meshes:
        for p in o.data.polygons:
            p.use_smooth = True
    bpy.context.view_layer.update()
    co = world_points(meshes)
    ext = co.max(0) - co.min(0)
    if size_axis == 'length':
        # long axis to X
        if ext[1] > ext[0]:
            root.rotation_euler = (0, 0, math.radians(90))
            bpy.context.view_layer.update()
            co = world_points(meshes)
        # the head end: of the two ends, the one whose end slice is lower (a head below the dome)
        x0, x1 = co[:, 0].min(), co[:, 0].max()
        L = x1 - x0
        endA = co[co[:, 0] < x0 + 0.15 * L]
        endB = co[co[:, 0] > x1 - 0.15 * L]
        headA = endA[:, 2].max() < endB[:, 2].max()
        # heads stick out narrow: compare cross-section widths too
        wA = np.ptp(endA[:, 1]) if len(endA) else 1
        wB = np.ptp(endB[:, 1]) if len(endB) else 1
        a_is_head = (wA < wB)
        if a_is_head:                       # head at -X: turn to +X
            root.rotation_euler.z += math.pi
        bpy.context.view_layer.update()
        co = world_points(meshes)
        ext = co.max(0) - co.min(0)
        s = metres / max(ext[0], ext[1])
    else:
        s = metres / ext[2]
    c = (co.min(0) + co.max(0)) / 2
    root.matrix_world = Matrix.Diagonal((s, s, s, 1)) @ Matrix.Translation((-c[0], -c[1], -co[:, 2].min())) @ root.matrix_world
    bpy.context.view_layer.update()
    return root, meshes


def tortoise_with_lantern(loc=(0, 0, 0), yaw_deg=0.0, lit=True, flame_w=1.2):
    """Lokum: the test tortoise at 0.38 m and the test brass lantern (0.16 m) on his shell, with a
    candle flame (point light + small emissive flame). Returns (root, flame world position, objects)."""
    troot, tmeshes = load_prop(common.TORTOISE, 'length', 0.38)
    co = world_points(tmeshes)
    # the top of the shell: the highest point in the middle third
    x0, x1 = co[:, 0].min(), co[:, 0].max()
    mid = co[(co[:, 0] > x0 + 0.3 * (x1 - x0)) & (co[:, 0] < x1 - 0.3 * (x1 - x0))]
    top = mid[np.argmax(mid[:, 2])]
    lroot, lmeshes = load_prop(common.LANTERN, 'height', 0.16)
    lroot.location = (top[0] - 0.01, top[1], top[2] - 0.012)
    bpy.context.view_layer.update()
    pair = empty('lokum')
    for o in (troot, lroot):
        mw = o.matrix_world.copy()
        o.parent = pair
        o.matrix_world = mw
    flame_local = Vector((top[0] - 0.01, top[1], top[2] - 0.012 + 0.075))
    objs = list(tmeshes) + list(lmeshes)
    fl = None
    if lit:
        for o in lmeshes:
            o.visible_shadow = False        # the painted-opaque panes must not block their own candle
            for m in o.data.materials:
                _glow_panes(m, 6.0, common.hex_to_linear('#FFB46B'))
                no_emission_sampling(m)
        bpy.ops.mesh.primitive_uv_sphere_add(radius=0.008, segments=12, ring_count=8, location=flame_local)
        fl = bpy.context.active_object
        fl.scale = (0.8, 0.8, 1.9)
        fl.data.materials.append(mat_emit('flame', common.hex_to_linear('#FFE2B0'), 60.0))
        fl.visible_shadow = False
        fl.parent = pair
        pl = point_light('candle', flame_local, common.hex_to_linear('#FFB46B'), flame_w, radius=0.012)
        pl.parent = pair
    pair.location = loc
    pair.rotation_euler = (0, 0, math.radians(yaw_deg))
    bpy.context.view_layer.update()
    flame_world = pair.matrix_world @ flame_local
    return pair, np.array(flame_world), objs


def pole(a, b, length=2.4, head_beyond=0.8, radius=0.014, mat=None):
    """A plain stand-in pole through points a -> b (hands), its head `head_beyond` past b, a hook
    at the head. A thin cylinder with a hook: a stand-in, not a design."""
    a, b = Vector(a), Vector(b)
    d = (b - a).normalized()
    head = b + d * head_beyond
    butt = head - d * length
    mid = (head + butt) / 2
    bpy.ops.mesh.primitive_cylinder_add(radius=radius, depth=length, vertices=12, location=mid)
    cyl = bpy.context.active_object
    cyl.rotation_mode = 'QUATERNION'
    cyl.rotation_quaternion = d.to_track_quat('Z', 'Y')
    # hook: a half torus at the head, opening sideways
    bpy.ops.mesh.primitive_torus_add(major_radius=0.045, minor_radius=0.007, major_segments=16, minor_segments=6,
                                     location=head + d * 0.03)
    hook = bpy.context.active_object
    hook.rotation_mode = 'QUATERNION'
    side = d.cross(Vector((0, 1, 0)))
    if side.length < 1e-3:
        side = d.cross(Vector((1, 0, 0)))
    hook.rotation_quaternion = side.normalized().to_track_quat('Z', 'Y')
    m = mat or mat_flat('pole', common.hex_to_linear('#6B5646'), rough=0.6)
    for o in (cyl, hook):
        o.data.materials.append(m)
    return [cyl, hook]


def step_block(size, at, hexcol='#6E6A62'):
    bpy.ops.mesh.primitive_cube_add(size=1, location=at)
    o = bpy.context.active_object
    o.scale = size
    bpy.context.view_layer.update()
    o.data.materials.append(_noise_mat('step', hexcol, '#5E5B55', 8.0, rough=0.9, bump=0.15))
    return o


# ---------------------------------------------------------------------------------------------
# the street (the game camera's world strip)
# ---------------------------------------------------------------------------------------------

GAME_CAM = {'dist': 21.0, 'height': 2.6, 'look': 1.9, 'vfov': 24.7}     # ART_DIRECTION 6.1 / TECH_SPEC 8
WALL_Y = 1.1                                                            # LOOK_FRAME: wall face at z 1.10


def _noise_mat(name, base_hex, dark_hex, scale, rough=0.9, bump=0.3, voronoi=False, band=None):
    m = bpy.data.materials.new(name)
    nt = m.node_tree
    b = nt.nodes['Principled BSDF']
    b.inputs['Roughness'].default_value = rough
    if 'Specular IOR Level' in b.inputs:
        b.inputs['Specular IOR Level'].default_value = 0.25
    geo = nt.nodes.new('ShaderNodeNewGeometry')          # world position: scales are per metre
    if voronoi:
        vo = nt.nodes.new('ShaderNodeTexVoronoi')
        vo.feature = 'DISTANCE_TO_EDGE'
        vo.inputs['Scale'].default_value = scale
        nt.links.new(geo.outputs['Position'], vo.inputs['Vector'])
        src = vo.outputs['Distance']
        mr = nt.nodes.new('ShaderNodeMapRange')         # rounded stones: a dome from the joint inwards
        mr.inputs['From Min'].default_value, mr.inputs['From Max'].default_value = 0.0, 0.35
        mr.interpolation_type = 'SMOOTHSTEP'
        nt.links.new(src, mr.inputs['Value'])
        fac = mr.outputs[0]
    else:
        no = nt.nodes.new('ShaderNodeTexNoise')
        no.inputs['Scale'].default_value = scale
        no.inputs['Detail'].default_value = 3.0
        nt.links.new(geo.outputs['Position'], no.inputs['Vector'])
        fac = no.outputs['Fac']
    ramp = nt.nodes.new('ShaderNodeValToRGB')
    ramp.color_ramp.elements[0].color = (*common.hex_to_linear(dark_hex), 1)
    ramp.color_ramp.elements[1].color = (*common.hex_to_linear(base_hex), 1)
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
        mix.inputs['B'].default_value = (*common.hex_to_linear(band[1]), 1)
        nt.links.new(mr.outputs[0], mix.inputs['Factor'])
        nt.links.new(ramp.outputs[0], mix.inputs['A'])
        # factor 0 -> A ... we want damp (B) below: invert
        inv = nt.nodes.new('ShaderNodeMath')
        inv.operation = 'SUBTRACT'
        inv.inputs[0].default_value = 1.0
        nt.links.new(mr.outputs[0], inv.inputs[1])
        nt.links.new(inv.outputs[0], mix.inputs['Factor'])
        col = mix.outputs['Result']
    nt.links.new(col, b.inputs['Base Color'])
    if bump:
        bp = nt.nodes.new('ShaderNodeBump')
        bp.inputs['Strength'].default_value = bump
        nt.links.new(fac, bp.inputs['Height'])
        nt.links.new(bp.outputs['Normal'], b.inputs['Normal'])
    return m


def build_street(wall_y=None, gutter=True):
    """A strip of dark cobbled street, a stone gutter and a lime-washed wall behind (LOOK_FRAME's
    materials: andesite cobble #5E5B55, lime wash #D6D0C3 with a damp plinth), a door recess for scale."""
    WALL_Y = globals()['WALL_Y'] if wall_y is None else wall_y
    bpy.ops.mesh.primitive_plane_add(size=1, location=(0, (WALL_Y - 30) / 2, 0))
    g = bpy.context.active_object
    g.scale = (40, 30 + WALL_Y, 1)
    g.data.materials.append(_noise_mat('cobble', '#5E5B55', '#2C2A27', 7.0, rough=0.78, bump=0.9, voronoi=True))
    bpy.ops.mesh.primitive_cube_add(size=1, location=(0, WALL_Y + 0.3, 2.6))
    w = bpy.context.active_object
    w.scale = (40, 0.6, 5.2)
    w.data.materials.append(_noise_mat('limewash', '#D6D0C3', '#C2BAAC', 4.0, rough=0.95, bump=0.05, band=(0.42, '#9C968A')))
    # gutter: a shallow darker strip along the street
    if gutter:
        bpy.ops.mesh.primitive_cube_add(size=1, location=(0, -1.0, 0.002))
        gu = bpy.context.active_object
        gu.scale = (40, 0.22, 0.004)
        gu.data.materials.append(mat_flat('gutter', common.hex_to_linear('#4A4743'), rough=0.6))
    # a door recess at x 2.6 (0.9 x 2.05, LOOK_FRAME's workshop door), a stone threshold
    bpy.ops.mesh.primitive_cube_add(size=1, location=(2.6, WALL_Y + 0.02, 1.025))
    d = bpy.context.active_object
    d.scale = (0.9, 0.08, 2.05)
    d.data.materials.append(_noise_mat('door', '#7B766C', '#4E4A44', 14.0, rough=0.8, bump=0.2))
    bpy.ops.mesh.primitive_cube_add(size=1, location=(2.6, WALL_Y - 0.15, 0.08))
    st = bpy.context.active_object
    st.scale = (1.2, 0.3, 0.16)
    st.data.materials.append(_noise_mat('stone', '#8A857B', '#5E5B55', 8.0, rough=0.9, bump=0.2))
    # eaves line: a dark band at the top of the wall (roof edge)
    bpy.ops.mesh.primitive_cube_add(size=1, location=(0, WALL_Y - 0.2, 5.25))
    e = bpy.context.active_object
    e.scale = (40, 0.8, 0.12)
    e.data.materials.append(mat_flat('eaves', common.hex_to_linear('#3A3430'), rough=0.8))


def game_camera(cam, x_follow=0.0):
    cd = cam.data
    cd.type = 'PERSP'
    cd.sensor_fit = 'VERTICAL'
    cd.lens = (cd.sensor_height / 2) / math.tan(math.radians(GAME_CAM['vfov']) / 2)
    cam.location = (x_follow, -GAME_CAM['dist'], GAME_CAM['height'])
    look_at(cam, (x_follow, 0, GAME_CAM['look']))
    cd.shift_x = cd.shift_y = 0.0
    cd.dof.use_dof = False


def game_crop(cam, centre_world, factor, crop_res):
    """The same camera position and direction, `factor` times the focal length, shifted so that
    centre_world sits in the middle of the crop: a true optical enlargement (rendered, not upscaled)."""
    cd = cam.data
    game_camera(cam, cam.location.x)
    cd.lens *= factor
    return solve_shift(cam, centre_world, (crop_res[0] / 2.0, crop_res[1] / 2.0), crop_res)


HOURS = {
    'night': {'sky': 1.0, 'moon': 0.8, 'exposure': 0.0},
    'morning': {'sky': 0.28, 'sun': 5.0, 'exposure': 0.0},
    'noon': {'sky': 0.42, 'sun': 5.2, 'exposure': -0.15},
}


def light_hour(hour, flame_world=None, **over):
    """night: the honey candle on Lokum's back + the cold night sky + a thin moon rim from behind right;
    morning: a low warm sun raking from the left, a cool sky fill; noon: a high hard sun."""
    P = dict(HOURS[hour], **over)
    if hour == 'night':
        world_gradient('#182033', '#4A4A62', strength=P['sky'])
        # moon high on the right and a little in front: it must not put the street in the wall's
        # shadow (a moon behind the wall, as in LOOK_FRAME, blacks out the play strip of this set)
        sun_light('moon', (0.60, -0.20, 0.77), common.hex_to_linear('#B7C3D9'), P['moon'], angle_deg=0.6)
        return {'exposure': P['exposure']}
    if hour == 'morning':
        world_gradient('#5D6E95', '#F0B48E', strength=P['sky'])
        # sun 7 deg above the horizon, from the left and a little from the camera's side
        az = math.radians(200)      # direction from the scene towards the sun: -X, slightly -Y
        el = math.radians(7)
        sun_light('sun', (math.cos(az) * math.cos(el), math.sin(az) * math.cos(el) * 0.45, math.sin(el)),
                  common.hex_to_linear('#FFB27A'), P['sun'], angle_deg=0.8)
        return {'exposure': P['exposure']}
    if hour == 'noon':
        world_gradient('#5F86B8', '#C9D4DE', strength=P['sky'])
        sun_light('sun', (-0.25, -0.35, 0.90), common.hex_to_linear('#FFF3E2'), P['sun'], angle_deg=0.6)
        return {'exposure': P['exposure']}
    raise ValueError(hour)


# ---------------------------------------------------------------------------------------------
# silhouettes
# ---------------------------------------------------------------------------------------------

def silhouette_override(on=True, hide=()):
    """Everything renders as flat black over a transparent film; objects in `hide` are hidden."""
    vl = bpy.context.view_layer
    if on:
        m = bpy.data.materials.get('sil_black') or mat_emit('sil_black', (0, 0, 0), 1.0)
        vl.material_override = m
    else:
        vl.material_override = None
    for o in hide:
        o.hide_render = on


def match(base, lit=True):
    """A 4 cm match held upright: a pale stick, a dark head and, lit, a small flame with a soft light."""
    base = Vector(base)
    bpy.ops.mesh.primitive_cylinder_add(radius=0.0012, depth=0.04, vertices=8, location=base + Vector((0, 0, 0.02)))
    stick = bpy.context.active_object
    stick.data.materials.append(mat_flat('match_wood', common.hex_to_linear('#CDBB98'), rough=0.8))
    bpy.ops.mesh.primitive_uv_sphere_add(radius=0.0022, segments=8, ring_count=6, location=base + Vector((0, 0, 0.041)))
    head = bpy.context.active_object
    head.scale = (1, 1, 1.4)
    head.data.materials.append(mat_flat('match_head', common.hex_to_linear('#3A2622'), rough=0.7))
    objs, lights = [stick, head], []
    flame = base + Vector((0, 0, 0.056))
    if lit:
        bpy.ops.mesh.primitive_uv_sphere_add(radius=0.0035, segments=12, ring_count=8, location=flame)
        fl = bpy.context.active_object
        fl.scale = (0.7, 0.7, 2.0)
        fl.data.materials.append(mat_emit('match_flame', common.hex_to_linear('#FFD9A0'), 25.0))
        fl.visible_shadow = False
        objs.append(fl)
        lights.append(point_light('match_light', flame, common.hex_to_linear('#FFB46B'), 0.35, radius=0.006))
    return objs, lights, flame


def solve_shift(cam, point, want_px, res, iters=4):
    """Camera shift so that `point` lands on pixel want_px (perspective unchanged). The pixel per
    shift unit is measured, not assumed (it depends on the sensor fit)."""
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


def leg_weight_map(F, below_z=None):
    """Colour every vertex by its total leg influence (thigh + calf + foot + ball, twists included):
    black 0, red 0.5, yellow 1. Above `below_z` (the hip line) the figure is shown flat grey. Returns
    the material override and a few numbers. Shows how the generator's auto-rig binds the coat skirt."""
    stats = {}
    for ob in F.meshes:
        idx = {g.index for g in ob.vertex_groups if any(k in g.name for k in ('thigh', 'calf', 'foot', 'ball'))}
        n = len(ob.data.vertices)
        w = np.zeros(n)
        for v in ob.data.vertices:
            for g in v.groups:
                if g.group in idx:
                    w[v.index] += g.weight
        co = world_points([ob])
        zmask = co[:, 2] < (below_z if below_z is not None else 1e9)
        col = np.zeros((n, 4))
        col[:, 3] = 1
        r = np.clip(w * 2, 0, 1)
        gch = np.clip(w * 2 - 1, 0, 1)
        col[:, 0], col[:, 1], col[:, 2] = r, gch * 0.9, 0.05
        col[~zmask, :3] = 0.18
        a = ob.data.color_attributes.get('legw') or ob.data.color_attributes.new('legw', 'FLOAT_COLOR', 'POINT')
        a.data.foreach_set('color', col.reshape(-1))
        below = w[zmask]
        stats = {'vertices_below_hip': int(zmask.sum()),
                 'share_over_0.3': round(float((below > 0.3).mean()), 3) if len(below) else None,
                 'share_over_0.9': round(float((below > 0.9).mean()), 3) if len(below) else None}
    m = bpy.data.materials.get('legw_mat')
    if m is None:
        m = bpy.data.materials.new('legw_mat')
        no_emission_sampling(m)
        nt = m.node_tree
        for nd in list(nt.nodes):
            nt.nodes.remove(nd)
        at = nt.nodes.new('ShaderNodeAttribute')
        at.attribute_name = 'legw'
        e = nt.nodes.new('ShaderNodeEmission')
        nt.links.new(at.outputs['Color'], e.inputs['Color'])
        o = nt.nodes.new('ShaderNodeOutputMaterial')
        nt.links.new(e.outputs[0], o.inputs['Surface'])
    return m, stats


# ---------------------------------------------------------------------------------------------
# ROUND1_PROTOCOL 1: the cover's stand-ins (plain shapes, labelled as stand-ins wherever shown)
# ---------------------------------------------------------------------------------------------

def _posed_face_dir(F, bone='head'):
    A3 = F.arm.matrix_world.to_3x3().normalized()
    pb = F.arm.pose.bones[bone]
    d = A3 @ pb.matrix.to_3x3() @ pb.bone.matrix_local.to_3x3().inverted() @ (A3.inverted() @ Vector((0, -1, 0)))
    return d.normalized()


def standin_scarf_ring_r1(F, hexcol='#922B2F'):
    """ROUND 1's scarf stand-in, kept only for the old key frame (`key.render_key_r1`): a flattened
    torus round the neck. Strangers read it as "a neck ring"; round 2 uses `standin_scarf_band`."""
    A = F.arm.matrix_world
    n0 = A @ F.arm.pose.bones['neck_01'].head
    n1 = A @ F.arm.pose.bones['head'].head
    axis = (n1 - n0).normalized()
    c = n0 + axis * 0.035
    co = world_points(F.meshes)
    d = co - np.array(c)
    along = d @ np.array(axis)
    slab = d[np.abs(along) < 0.02]
    radial = slab - np.outer(slab @ np.array(axis), np.array(axis))
    r = np.linalg.norm(radial, axis=1)
    r = r[r < 0.12]
    R = float(np.percentile(r, 85)) + 0.012 if len(r) else 0.065
    bpy.ops.mesh.primitive_torus_add(major_radius=R, minor_radius=0.011, major_segments=40, minor_segments=10, location=c)
    o = bpy.context.active_object
    o.rotation_mode = 'QUATERNION'
    o.rotation_quaternion = axis.to_track_quat('Z', 'Y')
    o.scale = (1.0, 1.0, 3.2)                 # a 7 cm band of wool, not a tube
    for p in o.data.polygons:
        p.use_smooth = True
    o.data.materials.append(mat_flat('scarf_band', common.hex_to_linear(hexcol), rough=0.9, spec=0.15))
    return [o]


def standin_braid_ring_r1(F, hair_hex='#2A231E', band_hex='#D8D0C0'):
    """ROUND 1's braid stand-in, kept only for the old key frame (`key.render_key_r1`): an open torus
    behind the head. Round 2 uses `standin_braid_loop` (the doubled braid of LALE.md 5.1)."""
    A = F.arm.matrix_world
    h = A @ F.arm.pose.bones['head'].head
    back = -_posed_face_dir(F)
    co = world_points(F.meshes)
    d = co - np.array(h)
    near = d[(np.abs(d[:, 2]) < 0.03) & (np.linalg.norm(d[:, :2], axis=1) < 0.16)]
    reach = float((near @ np.array(back)).max()) if len(near) else 0.08
    top = h + back * (reach + 0.005)
    up = Vector((0, 0, 1))
    side = back.cross(up).normalized()
    bpy.ops.mesh.primitive_torus_add(major_radius=0.06, minor_radius=0.017, major_segments=32, minor_segments=8,
                                     location=top - up * 0.10)
    o = bpy.context.active_object
    o.rotation_mode = 'QUATERNION'
    o.rotation_quaternion = side.to_track_quat('Z', 'Y')    # the loop's plane holds up and back
    o.scale = (1.0, 2.0, 1.0)
    for p in o.data.polygons:
        p.use_smooth = True
    o.data.materials.append(mat_flat('braid_loop', common.hex_to_linear(hair_hex), rough=0.6))
    bpy.ops.mesh.primitive_cylinder_add(radius=0.021, depth=0.022, vertices=16, location=top - up * 0.205 + back * 0.0)
    b = bpy.context.active_object
    b.data.materials.append(mat_flat('braid_band', common.hex_to_linear(band_hex), rough=0.8))
    return [o, b]


def standin_lighter(at, yaw_deg=20.0, hexcol='#4E7480'):
    """The dead plastic lighter on the cobbles by her knee."""
    bpy.ops.mesh.primitive_cube_add(size=1, location=(at[0], at[1], 0.0065))
    o = bpy.context.active_object
    o.scale = (0.025, 0.08, 0.012)
    o.rotation_euler = (0, 0, math.radians(yaw_deg))
    o.data.materials.append(mat_flat('lighter', common.hex_to_linear(hexcol), rough=0.35, spec=0.5))
    return [o]


def standin_pole_on_ground(start, direction, length=1.80, radius=0.014):
    """The pole lying on the ground along her line: a 1.80 m cylinder with a hook-and-cup head stand-in."""
    s = Vector(start)
    d = Vector(direction).normalized()
    a = s + Vector((0, 0, radius))
    b = a + d * (length - 0.25)
    objs = pole(a, b, length=length, head_beyond=0.25 - 0.0, radius=radius)
    head = a + d * length
    bpy.ops.mesh.primitive_cylinder_add(radius=0.026, depth=0.05, vertices=16, location=head - d * 0.04 + Vector((0, 0, 0.03)))
    cup = bpy.context.active_object
    cup.data.materials.append(mat_flat('cup', common.hex_to_linear('#8A7A55'), rough=0.45))
    return objs + [cup]


def link_light(light, receivers):
    """Light linking (Cycles): `light` lights only `receivers` (a rim for the figure that must not paint
    the wall behind her)."""
    coll = bpy.data.collections.new(light.name + '_receivers')
    for o in receivers:
        coll.objects.link(o)
    try:
        light.light_linking.receiver_collection = coll
        return True
    except AttributeError:
        return False
