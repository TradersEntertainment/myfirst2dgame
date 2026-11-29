"""Body stage 2, item 5: the PC round's reference stills of her body, rendered in Blender with real depth.

usage (the venv's python: bpy; Cycles on 2 threads, one render at a time):
  BODY_WORK=<the recipe's folder> python pipeline/cozykit/body_pcref.py --tag r3_e --dump <bones.json> --out <dir>
      [--rest-step 1] [--steps 126,128] [--samples 32]

<bones.json> is `feel_tool dump-bones <the showpiece record> --from 1 --to 128 --body <Data/body/rest_<tag>.json>`: per
step every bone's world head and rotation and its change from rest, as the lab hands them to the game (the suite's
wear_tests proves the lab's world view equals these numbers step for step).

Nothing here uses the dump's positions to pose her: she is posed the way the shell poses the skeletal mesh
(Shell/SunturnBody.cpp), from the pelvis' place and each bone's change from rest alone: parent first, a bone's rotation
= its change x its rest rotation, its head carried by its parent (parent's head + parent's change x the rest offset),
the whole figure moved so that the pelvis bone's head is where the lab says. The dump's own positions are only the
check: the largest distance between a bone posed so and the solve's bone is written beside the stills.
The rest still: every change the identity (the unposed mesh), her pelvis where the lab's is at --rest-step.

For each still: <out>/pcref_<name>.jpg (a close-up of her alone through the lab's camera: the same perspective, a
window of the 1920 x 1080 frame round her, rendered at 3x), <out>/pcref_<name>_game.jpg (the whole 1920 x 1080 frame,
her alone on a plain ground), a panel beside each with three bones in Unreal's axes, and <out>/pcref_numbers.json.
The pole is the lab's (thin cylinders along the parts the dump gives). The light is a plain studio light, not the dusk:
these stills prove the axes and the pose, not the look.
"""
import json
import math
import os
import sys

import bpy
from bpy_extras.object_utils import world_to_camera_view
from mathutils import Matrix, Quaternion, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(REPO, 'pipeline', 'body'))
import figure  # noqa: E402
from wear import S, m3_blender, order  # noqa: E402

W, H = 1920, 1080
CLOSE_SCALE = 3
BONES_SHOWN = ('pelvis', 'head', 'hand_r')
M = ((1, 0, 0), (0, 0, -1), (0, 1, 0))          # scene -> Unreal axes


def qmul(a, b):
    w1, x1, y1, z1 = a
    w2, x2, y2, z2 = b
    return (w1 * w2 - x1 * x2 - y1 * y2 - z1 * z2, w1 * x2 + x1 * w2 + y1 * z2 - z1 * y2,
            w1 * y2 - x1 * z2 + y1 * w2 + z1 * x2, w1 * z2 + x1 * y2 - y1 * x2 + z1 * w2)


def m3_of_q(q):
    w, x, y, z = q
    return ((1 - 2 * (y * y + z * z), 2 * (x * y - w * z), 2 * (x * z + w * y)),
            (2 * (x * y + w * z), 1 - 2 * (x * x + z * z), 2 * (y * z - w * x)),
            (2 * (x * z - w * y), 2 * (y * z + w * x), 1 - 2 * (x * x + y * y)))


def mv(m, v):
    return tuple(sum(m[i][k] * v[k] for k in range(3)) for i in range(3))


def mm(a, b):
    return tuple(tuple(sum(a[i][k] * b[k][j] for k in range(3)) for j in range(3)) for i in range(3))


def to_unreal_q(q):
    """A scene rotation's quaternion in Unreal's axes (SunturnSpace::Rotation: (x, -z, y), w kept)."""
    return (q[0], q[1], -q[3], q[2])


def to_unreal_p(p):
    return tuple(100.0 * c for c in mv(M, p))


def shell_pose(rest, deltas, pelvis_at):
    """Shell/SunturnBody.cpp's pose in scene space: {name: (head, world rotation 3x3)}."""
    names = [b['name'] for b in rest['bones']]
    out = {}
    for i, b in enumerate(rest['bones']):
        rr = (tuple(b['rot'][0:3]), tuple(b['rot'][3:6]), tuple(b['rot'][6:9]))
        d = m3_of_q(deltas[i])
        if b['parent'] < 0:
            head = tuple(b['head'])
        else:
            pb = rest['bones'][b['parent']]
            ph, _pr = out[pb['name']]
            pd = m3_of_q(deltas[b['parent']])
            off = tuple(b['head'][k] - pb['head'][k] for k in range(3))
            head = tuple(ph[k] + mv(pd, off)[k] for k in range(3))
        out[b['name']] = (head, mm(d, rr))
    p0 = out['pelvis'][0]
    shift = tuple(pelvis_at[k] - p0[k] for k in range(3))
    return {n: (tuple(h[k] + shift[k] for k in range(3)), r) for n, (h, r) in ((n, out[n]) for n in names)}


def pose_armature(arm, pose):
    world = {}
    for b in order(arm):
        h, r = pose[b.name]
        R = m3_blender(tuple(r[i][j] for i in range(3) for j in range(3))).to_4x4()
        R.translation = Vector(S(h))
        world[b.name] = R
    for b in order(arm):
        pb = arm.pose.bones[b.name]
        if b.parent is None:
            pb.matrix_basis = b.matrix_local.inverted() @ world[b.name]
        else:
            rel = b.parent.matrix_local.inverted() @ b.matrix_local
            pb.matrix_basis = rel.inverted() @ world[b.parent.name].inverted() @ world[b.name]
    bpy.context.view_layer.update()


def studio(samples):
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    sc.render.threads_mode = 'FIXED'
    sc.render.threads = 2
    sc.render.film_transparent = False
    sc.render.image_settings.file_format = 'JPEG'
    sc.render.image_settings.quality = 90
    sc.view_settings.view_transform = 'AgX' if 'AgX' in [i.identifier for i in
                                                          sc.view_settings.bl_rna.properties['view_transform'].enum_items] else 'Filmic'
    world = bpy.data.worlds.new('studio')
    sc.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes['Background']
    bg.inputs[0].default_value = (0.42, 0.44, 0.47, 1.0)
    bg.inputs[1].default_value = 0.8
    key = bpy.data.lights.new('key', 'SUN')
    key.energy = 2.6
    key.angle = math.radians(12)
    ko = bpy.data.objects.new('key', key)
    sc.collection.objects.link(ko)
    ko.rotation_euler = (math.radians(55), 0, math.radians(-25))   # from the camera's side (Blender -Y), above
    cam = bpy.data.cameras.new('cam')
    co = bpy.data.objects.new('cam', cam)
    sc.collection.objects.link(co)
    sc.camera = co
    mat = bpy.data.materials.new('pole')
    mat.use_nodes = True
    mat.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (0.16, 0.11, 0.07, 1)
    pole = []
    for k in range(6):
        bpy.ops.mesh.primitive_cylinder_add(vertices=12, radius=0.018, depth=1.0)
        o = bpy.context.active_object
        o.name = 'pole_%d' % k
        o.data.materials.append(mat)
        pole.append(o)
    gm = bpy.data.materials.new('ground')
    gm.use_nodes = True
    gm.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (0.30, 0.28, 0.26, 1)
    bpy.ops.mesh.primitive_plane_add(size=1.0)
    ground = bpy.context.active_object
    ground.name = 'ground'
    ground.data.materials.append(gm)
    return sc, co, pole, ground


def place_camera(co, cam):
    p = Vector(S(cam[0:3]))
    t = Vector(S(cam[3:6]))
    co.location = p
    co.rotation_mode = 'QUATERNION'
    co.rotation_quaternion = (t - p).to_track_quat('-Z', 'Z')
    co.data.sensor_fit = 'VERTICAL'
    co.data.angle_y = math.radians(cam[6])
    co.data.clip_start = 0.5
    co.data.clip_end = 200


def render(sc, path, scale, border):
    sc.render.resolution_x, sc.render.resolution_y = W, H
    sc.render.resolution_percentage = 100 * scale
    sc.render.use_border = border is not None
    sc.render.use_crop_to_border = border is not None
    if border is not None:
        x0, y0, x1, y1 = border
        sc.render.border_min_x, sc.render.border_max_x = x0 / W, x1 / W
        sc.render.border_min_y, sc.render.border_max_y = 1.0 - y1 / H, 1.0 - y0 / H
    sc.render.filepath = path
    bpy.ops.render.render(write_still=True)


def panel(path, lines):
    """The numbers beside the still (a band under it), written with PIL."""
    from PIL import Image, ImageDraw, ImageFont
    im = Image.open(path).convert('RGB')
    size = 16
    try:
        font = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf', size)
    except OSError:
        font = ImageFont.load_default()
    band = (size + 6) * len(lines) + 12
    out = Image.new('RGB', (max(im.width, 1300), im.height + band), (18, 18, 20))
    out.paste(im, (0, 0))
    d = ImageDraw.Draw(out)
    for k, ln in enumerate(lines):
        d.text((10, im.height + 6 + k * (size + 6)), ln, fill=(230, 226, 214), font=font)
    out.save(path, quality=90)


def main(argv):
    def opt(name, default=None):
        return argv[argv.index(name) + 1] if name in argv else default
    tag = opt('--tag', figure.TAG)
    out_dir = os.path.abspath(opt('--out'))
    samples = int(opt('--samples', '32'))
    rest_step = int(opt('--rest-step', '1'))
    steps = [int(s) for s in opt('--steps', '126').split(',')]
    with open(opt('--dump')) as f:
        dump = json.load(f)
    with open(figure.rest_path(tag)) as f:
        rest = json.load(f)
    names = [b['name'] for b in rest['bones']]
    if dump['names'] != names:
        raise SystemExit('body_pcref: the dump\'s bones are not the rest file\'s')
    frames = {fr['step']: fr for fr in dump['frames']}
    os.makedirs(out_dir, exist_ok=True)
    bpy.ops.wm.open_mainfile(filepath=os.path.join(figure.WORK, tag + '_rig.blend'))
    arm = [o for o in bpy.data.objects if o.type == 'ARMATURE'][0]
    sc, co, pole, ground = studio(samples)
    pi = names.index('pelvis')
    rest_pelvis = rest['bones'][pi]['head']
    numbers = {'tag': tag, 'dump': os.path.basename(opt('--dump')), 'stills': {}}
    jobs = [('rest', rest_step, True)] + [(str(s), s, False) for s in steps]
    for name, step, is_rest in jobs:
        fr = frames[step]
        b = fr['b']
        deltas = [(1.0, 0.0, 0.0, 0.0)] * len(names) if is_rest else [tuple(v[7:11]) for v in b]
        pelvis_at = tuple(b[pi][0:3])
        pose = shell_pose(rest, deltas, pelvis_at)
        # (the root bone is left out: the solve keeps it where the rest has it, the shell moves it with the mesh; it
        # carries no skin)
        worst = 0.0 if is_rest else max(math.dist(pose[n][0], tuple(b[i][0:3])) for i, n in enumerate(names) if n != 'root')
        pose_armature(arm, pose)
        for k, o in enumerate(pole):
            segs = fr['pole']
            if k >= len(segs):
                o.hide_render = True
                continue
            o.hide_render = False
            a, c = Vector(S(segs[k][0])), Vector(S(segs[k][1]))
            dvec = c - a
            o.location = (a + c) * 0.5
            o.rotation_mode = 'QUATERNION'
            o.rotation_quaternion = dvec.to_track_quat('Z', 'Y')
            o.scale = (1, 1, max(dvec.length, 1e-4))
        # the lane under her feet: the lab's ankles less her ankle height (the standing ground at the rest step)
        ank = fr['lab']['ankle']
        ground_y = min(ank[0][1], ank[1][1]) - rest['ankle_h']
        ground.location = Vector(S((pelvis_at[0], ground_y, 0.0)))
        ground.scale = (3.0, 1.2, 1.0)
        ground.hide_render = not is_rest
        place_camera(co, fr['cam'])
        bpy.context.view_layer.update()        # the camera's matrix before projecting through it
        # the close-up window: her bones and the pole through the lab's camera, with a margin
        pts = [Vector(S(pose[n][0])) for n in names] + [Vector(S(p)) for seg in fr['pole'] for p in seg]
        uv = [world_to_camera_view(sc, co, p) for p in pts]
        xs = [u.x * W for u in uv]
        ys = [(1.0 - u.y) * H for u in uv]
        m = 0.25 * (max(ys) - min(ys))
        x0, x1 = max(0.0, min(xs) - m), min(float(W), max(xs) + m)
        y0, y1 = max(0.0, min(ys) - m), min(float(H), max(ys) + m)
        close = os.path.join(out_dir, 'pcref_%s.jpg' % name)
        game = os.path.join(out_dir, 'pcref_%s_game.jpg' % name)
        render(sc, close, CLOSE_SCALE, (x0, y0, x1, y1))
        render(sc, game, 1, None)
        info = {'step': step, 'rest': is_rest, 'pelvis_scene_m': pelvis_at, 'camera': fr['cam'],
                'window_px_of_1920x1080': [round(x0), round(y0), round(x1), round(y1)],
                'posed_from_changes_worst_mm': round(1000.0 * worst, 3), 'bones_unreal': {}}
        lines = ['%s: %s, showpiece step %d (%s); Blender, real depth (Cycles), her alone, the lab\'s camera %s' % (
            tag, 'REST (every change the identity)' if is_rest else 'posed', step,
            'frozen' if fr['frozen'] else ('air' if fr['air'] else 'ground'), [round(v, 3) for v in fr['cam']])]
        for n in BONES_SHOWN:
            i = names.index(n)
            h, _r = pose[n]
            q = deltas[i]
            pu = to_unreal_p(h)
            qu = to_unreal_q(q)
            info['bones_unreal'][n] = {'pos_cm': [round(v, 2) for v in pu], 'change_wxyz': [round(v, 4) for v in qu]}
            lines.append('%-7s Unreal %8.2f %8.2f %8.2f cm   change from rest (w, x, y, z) %7.4f %7.4f %7.4f %7.4f' % (
                (n,) + tuple(pu) + tuple(qu)))
        if is_rest:
            sink = (pelvis_at[1] - rest_pelvis[1]) - ground_y
            info['rest_feet_vs_lane_m'] = round(sink, 4)
            lines.append('unposed: the soles stand %+.3f m from the lab\'s standing lane (its pelvis is at the idle\'s height)' % sink)
        else:
            lines.append('posed from the pelvis and the changes alone (as the shell does): every bone within %.3f mm of the solve' % (1000.0 * worst))
        for p in (close, game):
            panel(p, lines)
        numbers['stills'][name] = info
        print('[pcref]', name, info, flush=True)
    with open(os.path.join(out_dir, 'pcref_numbers.json'), 'w') as f:
        json.dump(numbers, f, indent=1)


if __name__ == '__main__':
    main(sys.argv[1:])
