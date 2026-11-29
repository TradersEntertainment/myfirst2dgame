"""wear.py - the Blender half of the study (bpy): prepare the figure, and render posed cells.

    nice -n 19 /opt/sunturn/venv/bin/python pipeline/body/wear.py rest   [--source <rigged.glb>] [--tag t] [--weights own|auto]
    nice -n 19 /opt/sunturn/venv/bin/python pipeline/body/wear.py render <poses.json> <out_dir>
    nice -n 10 /opt/sunturn/venv/bin/python pipeline/body/wear.py sprites <job.json>     (body stage 1: native/demo/draw_body.py)

`rest` imports the generated figure (decoded), brings it to metres (figure.HEIGHT, soles at 0; the generator already
faces +X with her left on +Y, which is the scene's +X / +Z: no turn is needed), writes the rest pose in scene space
for solve.py (<WORK>/<tag>_rest.json) and saves <WORK>/<tag>.blend. --weights auto replaces the generator's skin
weights by Blender's automatic (heat) weights on the same bones (the "armature of our own" trial).
`render` opens that .blend and renders every cell of poses.json (bone transforms from solve.py, the pole, the lab's
camera, a crop) to <out_dir>/<cell>.png with a transparent background. Cycles on the CPU, ONE thread.
"""
import json
import math
import os
import sys

import bpy
from mathutils import Matrix, Quaternion, Vector

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import figure  # noqa: E402


def S(v):
    """Blender <-> scene (the same swap both ways: x, z, y)."""
    return (v[0], v[2], v[1])


def m3_scene(m):
    """A Blender 3x3 rotation as a scene row-major 9-tuple (P m P with P the y/z swap)."""
    P = Matrix(((1, 0, 0), (0, 0, 1), (0, 1, 0)))
    r = P @ m @ P
    return tuple(r[i][j] for i in range(3) for j in range(3))


def m3_blender(t):
    P = Matrix(((1, 0, 0), (0, 0, 1), (0, 1, 0)))
    m = Matrix(((t[0], t[1], t[2]), (t[3], t[4], t[5]), (t[6], t[7], t[8])))
    return P @ m @ P


def order(arm):
    out = []

    def walk(b):
        out.append(b)
        for c in b.children:
            walk(c)
    for b in arm.data.bones:
        if b.parent is None:
            walk(b)
    return out


def cmd_rest(argv):
    src = figure.SOURCE
    tag = 'body'
    weights = 'own'
    i = 0
    while i < len(argv):
        if argv[i] == '--source':
            src = argv[i + 1]
            i += 1
        elif argv[i] == '--tag':
            tag = argv[i + 1]
            i += 1
        elif argv[i] == '--weights':
            weights = argv[i + 1]
            i += 1
        i += 1
    path = figure.decoded_source(src)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=path)
    arm = [o for o in bpy.data.objects if o.type == 'ARMATURE'][0]
    meshes = [o for o in bpy.data.objects if o.type == 'MESH']
    body = max(meshes, key=lambda o: len(o.data.vertices))
    for o in meshes:
        if o is not body:
            bpy.data.objects.remove(o, do_unlink=True)       # the importer's bone-shape icosphere
    arm.name, body.name = 'rig', 'body'
    zmin = min((body.matrix_world @ v.co).z for v in body.data.vertices)
    zmax = max((body.matrix_world @ v.co).z for v in body.data.vertices)
    s = figure.HEIGHT / (zmax - zmin)
    M = Matrix.Translation((0, 0, -zmin * s)) @ Matrix.Scale(s, 4)
    body.data.transform(M)
    bpy.context.view_layer.objects.active = arm
    bpy.ops.object.mode_set(mode='EDIT')
    for eb in arm.data.edit_bones:
        eb.transform(M)
    bpy.ops.object.mode_set(mode='OBJECT')
    for o in (arm, body):
        o.rotation_mode = 'QUATERNION'
    if weights == 'auto':
        body.vertex_groups.clear()
        for o in bpy.context.selected_objects:
            o.select_set(False)
        body.parent = None
        for m in list(body.modifiers):
            body.modifiers.remove(m)
        body.select_set(True)
        arm.select_set(True)
        bpy.context.view_layer.objects.active = arm
        bpy.ops.object.parent_set(type='ARMATURE_AUTO')
        empty = sum(1 for v in body.data.vertices if len(v.groups) == 0)
        print('[wear] automatic weights: vertices with no weight', empty, 'of', len(body.data.vertices))
    bones = order(arm)
    idx = {b.name: k for k, b in enumerate(bones)}
    rest = {'source': src, 'height': figure.HEIGHT, 'scale_from_file': s, 'weights': weights, 'bones': []}
    for b in bones:
        rest['bones'].append({'name': b.name, 'parent': idx[b.parent.name] if b.parent else -1,
                              'head': [round(c, 6) for c in S(b.head_local)],
                              'rot': [round(c, 7) for c in m3_scene(b.matrix_local.to_3x3())]})
    hb = {b['name']: b['head'] for b in rest['bones']}
    rest['hip_h'] = round(0.5 * (hb['thigh_l'][1] + hb['thigh_r'][1]), 6)
    rest['ankle_h'] = round(0.5 * (hb['foot_l'][1] + hb['foot_r'][1]), 6)
    os.makedirs(figure.WORK, exist_ok=True)
    with open(os.path.join(figure.WORK, tag + '_rest.json'), 'w') as f:
        json.dump(rest, f, indent=1)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(figure.WORK, tag + '.blend'))
    print('[wear] rest written:', tag, 'scale', s, 'hip_h', rest['hip_h'], 'ankle_h', rest['ankle_h'])


# ------------------------------------------------------------------------------------------------- render
def setup_scene(js):
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = js.get('samples', 24)
    sc.cycles.use_denoising = True
    sc.render.threads_mode = 'FIXED'
    sc.render.threads = 1
    sc.render.film_transparent = True
    sc.render.image_settings.file_format = 'PNG'
    sc.render.image_settings.color_mode = 'RGBA'
    sc.view_settings.view_transform = 'AgX' if 'AgX' in [i.identifier for i in
                                                          sc.view_settings.bl_rna.properties['view_transform'].enum_items] else 'Filmic'
    world = bpy.data.worlds.new('w') if sc.world is None else sc.world
    sc.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes['Background']
    bg.inputs[0].default_value = (0.30, 0.33, 0.40, 1.0)
    bg.inputs[1].default_value = 0.55
    key = bpy.data.lights.new('key', 'SUN')
    key.energy = 3.2
    key.angle = math.radians(8)
    key.color = (1.0, 0.86, 0.70)
    ko = bpy.data.objects.new('key', key)
    sc.collection.objects.link(ko)
    # from the front left, above (the camera looks along Blender +Y; light comes from -Y, -X, +Z)
    ko.rotation_euler = (math.radians(55), 0, math.radians(-35))
    rim = bpy.data.lights.new('rim', 'SUN')
    rim.energy = 1.6
    rim.color = (0.70, 0.80, 1.0)
    ro = bpy.data.objects.new('rim', rim)
    sc.collection.objects.link(ro)
    ro.rotation_euler = (math.radians(-60), 0, math.radians(150))
    cam = bpy.data.cameras.new('cam')
    co = bpy.data.objects.new('cam', cam)
    sc.collection.objects.link(co)
    sc.camera = co
    # the pole: a cylinder of radius 1.6 cm, 1 m long along its local Z, scaled per cell
    mat = bpy.data.materials.new('pole')
    mat.use_nodes = True
    mat.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (0.16, 0.11, 0.07, 1)
    pole = []
    for k in range(6):                     # the pole's parts along its bow (the lab draws up to four)
        bpy.ops.mesh.primitive_cylinder_add(vertices=12, radius=0.016, depth=1.0)
        o = bpy.context.active_object
        o.name = 'pole_%d' % k
        o.data.materials.append(mat)
        pole.append(o)
    bpy.ops.mesh.primitive_uv_sphere_add(segments=12, ring_count=8, radius=0.05)
    hood = bpy.context.active_object
    hood.name = 'hood'
    hm = bpy.data.materials.new('hood')
    hm.use_nodes = True
    hm.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (0.08, 0.07, 0.06, 1)
    hood.data.materials.append(hm)
    return sc, co, pole, hood


def place_camera(co, cam, W, H, crop):
    p = Vector(S(cam[0]))
    t = Vector(S(cam[1]))
    co.location = p
    co.rotation_mode = 'QUATERNION'
    co.rotation_quaternion = (t - p).to_track_quat('-Z', 'Z')
    co.data.sensor_fit = 'VERTICAL'
    co.data.angle_y = math.radians(cam[2])
    co.data.clip_start = 0.5
    co.data.clip_end = 200
    sc = bpy.context.scene
    sc.render.resolution_x, sc.render.resolution_y = W, H
    sc.render.resolution_percentage = 100
    sc.render.use_border = True
    sc.render.use_crop_to_border = True
    x0, y0, x1, y1 = crop                       # pixels, top-left origin
    sc.render.border_min_x = x0 / W
    sc.render.border_max_x = x1 / W
    sc.render.border_min_y = 1.0 - y1 / H
    sc.render.border_max_y = 1.0 - y0 / H


def pose_rig(arm, bones_pos, bones_rot):
    rest_world = {}
    pose_world = {}
    for k, b in enumerate(order(arm)):
        R = m3_blender(bones_rot[k]).to_4x4()
        R.translation = Vector(S(bones_pos[k]))
        pose_world[b.name] = R
        rest_world[b.name] = b.matrix_local
    for b in order(arm):
        pb = arm.pose.bones[b.name]
        if b.parent is None:
            basis = b.matrix_local.inverted() @ pose_world[b.name]
        else:
            rel = b.parent.matrix_local.inverted() @ b.matrix_local
            basis = rel.inverted() @ pose_world[b.parent.name].inverted() @ pose_world[b.name]
        pb.matrix_basis = basis


def cmd_render(argv):
    poses_path, out_dir = argv[0], argv[1]
    with open(poses_path) as f:
        js = json.load(f)
    bpy.ops.wm.open_mainfile(filepath=os.path.join(figure.WORK, js['tag'] + '.blend'))
    arm = bpy.data.objects['rig']
    sc, co, pole, hood = setup_scene(js)
    os.makedirs(out_dir, exist_ok=True)
    for cell in js['cells']:
        out = os.path.join(out_dir, cell['name'] + '.png')
        if os.path.exists(out) and not js.get('force'):
            continue
        pose_rig(arm, cell['pos'], cell['rot'])
        segs = cell['pole']
        for k, o in enumerate(pole):
            if k >= len(segs):
                o.hide_render = True
                continue
            o.hide_render = False
            a = Vector(S(segs[k][0]))
            b = Vector(S(segs[k][1]))
            d = b - a
            o.location = (a + b) * 0.5
            o.rotation_mode = 'QUATERNION'
            o.rotation_quaternion = d.to_track_quat('Z', 'Y')
            o.scale = (1, 1, max(d.length, 1e-4) + 0.01)
        hood.location = Vector(S(segs[-1][1]))
        place_camera(co, cell['cam'], js['W'], js['H'], cell['crop'])
        sc.render.filepath = out
        bpy.ops.render.render(write_still=True)
        print('[wear] cell', cell['name'], flush=True)


# ------------------------------------------------------------------------------------------------- sprites (body stage 1)
def setup_dusk(js):
    """The dusk of the lab's strips: cool from the sky (the world and a high cool sun from behind her), a faint cool
    fill from the camera's side so the dark coat still reads against the dusk; warm from every lit lamp near her (the
    lights the dump says are lit, as point lights in their colour). Cycles, CPU, at most 2 threads."""
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = js.get('samples', 24)
    sc.cycles.use_denoising = True
    sc.render.threads_mode = 'FIXED'
    sc.render.threads = 2
    sc.render.film_transparent = True
    sc.render.image_settings.file_format = 'PNG'
    sc.render.image_settings.color_mode = 'RGBA'
    sc.view_settings.view_transform = 'AgX' if 'AgX' in [i.identifier for i in
                                                          sc.view_settings.bl_rna.properties['view_transform'].enum_items] else 'Filmic'
    sc.view_settings.exposure = js.get('exposure', 0.0)
    world = bpy.data.worlds.new('dusk')
    sc.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes['Background']
    bg.inputs[0].default_value = tuple(js.get('sky', (0.20, 0.25, 0.38))) + (1.0,)
    bg.inputs[1].default_value = js.get('sky_strength', 0.9)
    for name, energy, colr, rot in (('sky_key', js.get('key', 1.1), (0.62, 0.72, 1.0), (math.radians(35), 0, math.radians(200))),
                                    ('fill', js.get('fill', 0.70), (0.70, 0.78, 1.0), (math.radians(75), 0, math.radians(0)))):
        l = bpy.data.lights.new(name, 'SUN')
        l.energy = energy
        l.color = colr
        l.angle = math.radians(10)
        o = bpy.data.objects.new(name, l)
        sc.collection.objects.link(o)
        o.rotation_euler = rot
    # body stage 1, items 6-8: the cool rim (the dusk's sky behind her, from both sides and above): her dark trousers,
    # boots and corset are cut out of the dusk by a thin cool edge, so she reads at the game's size; her colours are not
    # touched (the rim lights her edges only: it comes from behind her, against the camera)
    # (round 2, the jury: "her teal coat and dark hair sink into the dark stone": the fill 0.35 -> 0.70, the rim 4 -> 6)
    for name, dx in (('rim_l', -0.75), ('rim_r', 0.75)):
        l = bpy.data.lights.new(name, 'SUN')
        l.energy = js.get('rim', 6.0)
        l.color = (0.58, 0.74, 1.0)
        l.angle = math.radians(6)
        o = bpy.data.objects.new(name, l)
        sc.collection.objects.link(o)
        o.rotation_mode = 'QUATERNION'
        # its light travels toward the camera (scene -Z = Blender -Y), sideways by dx and a little down
        o.rotation_quaternion = Vector((dx, -1.0, -0.35)).normalized().to_track_quat('-Z', 'Y')
    cam = bpy.data.cameras.new('cam')
    co = bpy.data.objects.new('cam', cam)
    sc.collection.objects.link(co)
    sc.camera = co
    mat = bpy.data.materials.new('pole')
    mat.use_nodes = True
    mat.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (0.16, 0.11, 0.07, 1)
    pole = []
    for k in range(6):
        bpy.ops.mesh.primitive_cylinder_add(vertices=12, radius=0.016, depth=1.0)
        o = bpy.context.active_object
        o.name = 'pole_%d' % k
        o.data.materials.append(mat)
        pole.append(o)
    bpy.ops.mesh.primitive_uv_sphere_add(segments=12, ring_count=8, radius=0.05)
    hood = bpy.context.active_object
    hm = bpy.data.materials.new('hood')
    hm.use_nodes = True
    hm.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (0.08, 0.07, 0.06, 1)
    hood.data.materials.append(hm)
    lamps = []
    for k in range(8):
        ld = bpy.data.lights.new('lamp_%d' % k, 'POINT')
        ld.shadow_soft_size = 0.08
        o = bpy.data.objects.new('lamp_%d' % k, ld)
        sc.collection.objects.link(o)
        lamps.append(o)
    return sc, co, pole, hood, lamps


def pose_named(arm, bones):
    """Every bone to its world head and rotation (scene space, quaternion w, x, y, z), by name; a bone the dump
    does not name follows its parent."""
    world = {}
    for name, v in bones.items():
        q = Quaternion((v[3], v[4], v[5], v[6]))
        r = q.to_matrix()
        R = m3_blender(tuple(r[i][j] for i in range(3) for j in range(3))).to_4x4()
        R.translation = Vector(S(v[:3]))
        world[name] = R
    for b in order(arm):
        pb = arm.pose.bones[b.name]
        if b.name not in world:
            pb.matrix_basis = Matrix.Identity(4)
            continue
        if b.parent is None:
            pb.matrix_basis = b.matrix_local.inverted() @ world[b.name]
        else:
            rel = b.parent.matrix_local.inverted() @ b.matrix_local
            pw = world.get(b.parent.name)
            if pw is None:
                pw = arm.matrix_world.inverted() @ arm.pose.bones[b.parent.name].matrix
            pb.matrix_basis = rel.inverted() @ pw.inverted() @ world[b.name]


class Staff:
    """The generated staff (figure.STAFF), fitted to the lab's pole by code. Its long axis is the file's Z (Blender's
    import: height 1, from -0.5 to 0.5). Found by its radius along it: the shaft (radius ~0.0155) up to u = 0.70, the
    brass collar, the clock (u 0.775-0.925) and the lantern cage (u 0.925-1.0, its centre at u 0.96); the clock's face looks along the file's X. Fitted: the head
    (u > 0.70) and the shaft's thickness at figure.STAFF_HEAD metres a unit; the shaft's LENGTH alone is scaled so that
    the cage's centre is the pole's tip (the flame burns in the cage) and the butt is the pole's foot. Bent with the
    pole: every vertex goes to its arc length along the lab's pole as drawn (up to four parts along its bow), its
    offset in the frame of the part it is on; the clock's face toward the camera. The generated dial's hand is left as
    it is (the game draws the hour later)."""
    SHAFT_TOP = 0.70
    CAGE = 0.96

    def __init__(self, sc):
        path = figure.decoded_source(figure.STAFF)
        before = set(bpy.data.objects)
        bpy.ops.import_scene.gltf(filepath=path)
        new = [o for o in bpy.data.objects if o not in before]
        self.obj = [o for o in new if o.type == 'MESH'][0]
        for o in new:
            if o is not self.obj:
                bpy.data.objects.remove(o, do_unlink=True)
        self.obj.parent = None
        mw = self.obj.matrix_world.copy()
        self.obj.data.transform(mw)
        self.obj.matrix_world = Matrix.Identity(4)
        import numpy as np
        self.np = np
        n = len(self.obj.data.vertices)
        co = np.zeros(n * 3)
        self.obj.data.vertices.foreach_get('co', co)
        co = co.reshape(n, 3)
        z0, z1 = co[:, 2].min(), co[:, 2].max()
        self.u = (co[:, 2] - z0) / (z1 - z0)
        self.xy = co[:, :2] - np.median(co[:, :2], axis=0)          # x across the clock's face, y through it
        self.height = z1 - z0

    def fit(self, segs):
        """segs: the pole's parts [[foot, end], ...] in scene metres (foot first, tip last)."""
        np = self.np
        pts = [np.array(segs[0][0], float)] + [np.array(s_[1], float) for s_ in segs]
        lens = [float(np.linalg.norm(pts[k + 1] - pts[k])) for k in range(len(pts) - 1)]
        total = sum(lens)
        hs = figure.STAFF_HEAD * self.height                          # metres per unit of u in the head
        head_below_tip = (self.CAGE - self.SHAFT_TOP) * hs
        shaft_len = max(total - head_below_tip, 0.3)
        u = self.u
        s = np.where(u <= self.SHAFT_TOP, u / self.SHAFT_TOP * shaft_len, shaft_len + (u - self.SHAFT_TOP) * hs)
        out = np.zeros((len(u), 3))
        acc = np.concatenate([[0.0], np.cumsum(lens)])
        seg = np.clip(np.searchsorted(acc, s, side='right') - 1, 0, len(lens) - 1)
        cam_dir = np.array([0.0, 0.0, -1.0])                          # scene: toward the camera
        for k in range(len(lens)):
            m = seg == k
            if not m.any():
                continue
            t = (pts[k + 1] - pts[k]) / max(lens[k], 1e-9)
            nrm = cam_dir - t * float(cam_dir @ t)
            nrm /= max(float(np.linalg.norm(nrm)), 1e-9)
            bi = np.cross(t, nrm)
            along = (s[m] - acc[k])[:, None]
            out[m] = pts[k] + along * t + (self.xy[m, 0:1] * figure.STAFF_HEAD * self.height) * nrm + (self.xy[m, 1:2] * figure.STAFF_HEAD * self.height) * bi
        bl = out[:, [0, 2, 1]]                                        # scene -> Blender (S)
        self.obj.data.vertices.foreach_set('co', bl.ravel())
        self.obj.data.update()


def cmd_sprites(argv):
    """sprites <job.json>: one Blender run renders every cell of the job (one at a time) from the lab's camera to
    a transparent PNG cropped to the cell's border (pixels of the 1920 x 1080 frame, top-left origin)."""
    with open(argv[0]) as f:
        js = json.load(f)
    bpy.ops.wm.open_mainfile(filepath=js['blend'])
    arm = bpy.data.objects['rig']
    sc, co, pole, hood, lamps = setup_dusk(js)
    staff = Staff(sc) if js.get('staff') else None
    for cell in js['cells']:
        pose_named(arm, cell['bones'])
        segs = cell['pole']
        if staff is not None:
            staff.fit(segs)
        for k, o in enumerate(pole):
            if staff is not None or k >= len(segs):
                o.hide_render = True
                continue
            o.hide_render = False
            a = Vector(S(segs[k][0]))
            b = Vector(S(segs[k][1]))
            d = b - a
            o.location = (a + b) * 0.5
            o.rotation_mode = 'QUATERNION'
            o.rotation_quaternion = d.to_track_quat('Z', 'Y')
            o.scale = (1, 1, max(d.length, 1e-4) + 0.01)
        hood.location = Vector(S(cell['tip']))
        hood.hide_render = staff is not None
        for k, o in enumerate(lamps):
            if k < len(cell['lights']):
                lx, ly, lz, r, g, b, cd, rad = cell['lights'][k]
                o.location = Vector(S((lx, ly, lz)))
                o.data.color = (r, g, b)
                o.data.energy = cd * js.get('lamp_watts_per_cd', 30.0)
                if hasattr(o.data, 'use_custom_distance'):
                    o.data.use_custom_distance = True
                    o.data.cutoff_distance = rad * 1.5
                o.hide_render = False
            else:
                o.hide_render = True
        cam = cell['cam']
        p = Vector(S(cam[0]))
        t = Vector(S(cam[1]))
        co.location = p
        co.rotation_mode = 'QUATERNION'
        co.rotation_quaternion = (t - p).to_track_quat('-Z', 'Y')
        co.data.sensor_fit = 'VERTICAL'
        co.data.angle_y = math.radians(cam[2])
        co.data.clip_start = 0.5
        co.data.clip_end = 200
        W, H = js['W'], js['H']
        sc.render.resolution_x, sc.render.resolution_y = W, H
        sc.render.resolution_percentage = 100
        sc.render.use_border = True
        sc.render.use_crop_to_border = True
        x0, y0, x1, y1 = cell['border']
        sc.render.border_min_x = x0 / W
        sc.render.border_max_x = x1 / W
        sc.render.border_min_y = 1.0 - y1 / H
        sc.render.border_max_y = 1.0 - y0 / H
        sc.render.filepath = cell['out']
        bpy.ops.render.render(write_still=True)
        print('[wear] sprite', cell['out'], flush=True)


if __name__ == '__main__':
    cmd = sys.argv[1]
    if cmd == 'rest':
        cmd_rest(sys.argv[2:])
    elif cmd == 'render':
        cmd_render(sys.argv[2:])
    elif cmd == 'sprites':
        cmd_sprites(sys.argv[2:])
    else:
        raise SystemExit(__doc__)
