"""Lokum board: the generated tortoise and lantern judged in our light (LOKUM.md 8, B8/B10/B11).

Uses the character studio's stage (pipeline/character/stage.py: atelier, street, game camera, hours) but
not its human board (whose face/hands/nape crops assume a person). Copies, never edits, the studio.

Run from the repository root, one at a time, niced:
  nice -n 10 /opt/sunturn/venv/bin/python pipeline/_explore/lokum/lokum_board.py \
      --tortoise <model.glb> --lantern <model.glb> --id <id> [--draft] [--only turn,close,lantern,world]
  [--carapace-front 0.84]   fraction of the file's long axis where the carapace ends and the neck begins
                            (measured by shell_numbers.py; the scale is set so the CARAPACE is 0.38 m)
Writes previews/character/lokum/<id>/parts/*.jpg, board.jpg and board.json.
"""
import os, sys, json, math, time, argparse
from pathlib import Path
ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / 'pipeline'))
import numpy as np
import bpy
from mathutils import Vector, Matrix
from character import common, stage
from PIL import Image, ImageDraw, ImageFont

CARAPACE = 0.38          # ART_DIRECTION 2.2
LANTERN_H = 0.16         # to the top of the ring
LALE_DRAFT = ROOT / 'pipeline/_explore/tripo_test3/chr_lale/rigged.glb'

ap = argparse.ArgumentParser()
ap.add_argument('--tortoise', required=True)
ap.add_argument('--lantern', required=True)
ap.add_argument('--id', required=True)
ap.add_argument('--carapace-front', type=float, default=None)
ap.add_argument('--draft', action='store_true')
ap.add_argument('--dry', action='store_true', help='build the world scene, list lights and emitters, render nothing')
ap.add_argument('--only', default='turn,close,lantern,world')
ap.add_argument('--hours', default='noon,night')
ap.add_argument('--pane-glow', type=float, default=1.5,
                help='emission of the painted panes (the studio uses 6.0; LOKUM.md 4.4 caps the pane glow so the posts read)')
a = ap.parse_args()
only = a.only.split(',')
OUT = ROOT / 'previews/character/lokum' / a.id
PARTS = OUT / 'parts'
PARTS.mkdir(parents=True, exist_ok=True)
S = 0.5 if a.draft else 1.0
SPP = 12 if a.draft else 48
meta_path = OUT / 'board.json'
meta = json.loads(meta_path.read_text()) if meta_path.exists() else {}
meta.update({'id': a.id, 'tortoise': a.tortoise, 'lantern': a.lantern, 'draft': a.draft})
TMP = Path(common.SCRATCH) / 'lokum'
TMP.mkdir(parents=True, exist_ok=True)


def save(png, name, q=92):
    im = Image.open(png).convert('RGB')
    p = PARTS / name
    im.save(p, quality=q)
    return name


def carapace_front_fraction(meshes):
    """The carapace ends where the upper half of the body narrows to the neck (slices above 50 % height)."""
    co = stage.world_points(meshes)
    x, y, z = (co - co.min(0)).T
    L = x.max()
    yc = (y.max() + y.min()) / 2
    up = z > 0.5 * z.max()
    body = np.abs(y[up] - yc).max()
    xs = np.linspace(0, L, 101)
    for i in range(50, 100):
        s = up & (x >= xs[i]) & (x < xs[i + 1])
        if s.sum() and np.abs(y[s] - yc).max() < 0.4 * body:
            return xs[i] / L
    return 1.0


def weld(meshes):
    """The generator's files split vertices at UV seams; the open seams leak a lantern's light through a
    closed-looking shell. Weld coincident vertices (UVs are kept per loop)."""
    import bmesh
    n = 0
    for o in meshes:
        bm = bmesh.new(); bm.from_mesh(o.data)
        before = len(bm.verts)
        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
        n += before - len(bm.verts)
        bm.to_mesh(o.data); bm.free()
    return n


def load_tortoise():
    root, meshes = stage.load_prop(a.tortoise, 'length', 1.0)
    meta['welded_vertices'] = weld(meshes)
    f = a.carapace_front or carapace_front_fraction(meshes)
    total = CARAPACE / f
    s = total / 1.0
    root.matrix_world = Matrix.Diagonal((s, s, s, 1)) @ root.matrix_world
    bpy.context.view_layer.update()
    co = stage.world_points(meshes)
    meta['carapace_front_fraction'] = round(float(f), 3)
    meta['total_length_m'] = round(float(np.ptp(co[:, 0])), 3)
    meta['standing_height_m'] = round(float(co[:, 2].max()), 3)
    return root, meshes


def shell_top(meshes):
    co = stage.world_points(meshes)
    x0, x1 = co[:, 0].min(), co[:, 0].max()
    mid = co[(co[:, 0] > x0 + 0.25 * (x1 - x0)) & (co[:, 0] < x1 - 0.35 * (x1 - x0))]
    return mid[np.argmax(mid[:, 2])]


def load_lantern(at=None, lit=False):
    root, meshes = stage.load_prop(a.lantern, 'height', LANTERN_H)
    if at is not None:
        co = stage.world_points(meshes)
        base = Vector(((co[:, 0].min() + co[:, 0].max()) / 2, (co[:, 1].min() + co[:, 1].max()) / 2, co[:, 2].min()))
        root.location += Vector((at[0], at[1], at[2] - 0.010)) - base   # the felt pad: 1 cm into the crown's curve
        bpy.context.view_layer.update()
    fl = None
    extra = []
    if lit:
        for o in meshes:
            o.visible_shadow = False
            for m in o.data.materials:
                stage._glow_panes(m, a.pane_glow, common.hex_to_linear('#FFB46B'))
                stage.no_emission_sampling(m)
        co = stage.world_points(meshes)
        c = (co.min(0) + co.max(0)) / 2
        flame = Vector((c[0], c[1], co[:, 2].min() + 0.070))
        bpy.ops.mesh.primitive_uv_sphere_add(radius=0.006, segments=12, ring_count=8, location=flame)
        fl = bpy.context.active_object
        fl.scale = (0.8, 0.8, 1.9)
        fl.data.materials.append(stage.mat_emit('flame', common.hex_to_linear('#FFE2B0'), 40.0))
        fl.visible_shadow = False
        pl = stage.point_light('candle', flame, common.hex_to_linear('#FFB46B'), 1.2, radius=0.010)
        extra = [fl, pl]
        meta['flame_point_above_ground_m'] = round(float(flame[2]), 3)
    return root, meshes, extra


def ortho(cam, centre, frame_h, yaw_deg, pitch_deg=6.0, dist=4.0):
    cd = cam.data
    cd.type = 'ORTHO'
    cd.ortho_scale = frame_h
    y, p = math.radians(yaw_deg), math.radians(pitch_deg)
    d = Vector((-math.sin(y) * math.cos(p), -math.cos(y) * math.cos(p), math.sin(p)))
    cam.location = Vector(centre) + d * dist
    stage.look_at(cam, centre)
    cd.shift_x = cd.shift_y = 0


t0 = time.time()
# ---------------------------------------------------------------- atelier parts
if any(k in only for k in ('turn', 'close', 'lantern')):
    stage.reset()
    stage.build_atelier()
    cam = stage.camera('cam')
    bpy.context.scene.camera = cam
    troot, tm = load_tortoise()
    co = stage.world_points(tm)
    cx = (co[:, 0].min() + co[:, 0].max()) / 2
    H = co[:, 2].max()
    if 'turn' in only:
        views = [('yan', 'side (head right)', 90, 4), ('on34', 'three-quarter front', 45, 10), ('on', 'front', 0, 6),
                 ('arka34', 'three-quarter back', 135, 12), ('arka', 'back', 180, 8), ('ust', 'top', 90, 89)]
        # yaw convention of the camera helper: 0 looks from -Y (the tortoise's left side); turn the
        # animal instead so its head (+X) points where we want; simpler: rotate the camera around it.
        turns = []
        for key, label, yaw, pitch in views:
            # camera yaw relative to the head: 90 -> camera on -Y looking at the left flank... use the
            # head direction +X: camera yaw 0 = from -Y (side view, head to the right of frame)
            cyaw = {'yan': 0, 'on34': -45, 'on': -90, 'arka34': 135, 'arka': 90, 'ust': 0}[key]
            ortho(cam, (cx, 0, H * 0.45), 0.36 if key != 'ust' else 0.50, cyaw, pitch)
            if key == 'ust':
                cam.rotation_euler = (0, 0, 0)
                cam.location = (cx, 0, 3.0)
            res = (int(560 * S), int(400 * S))
            png = stage.render(str(TMP / f'turn_{key}.png'), res, SPP)
            turns.append({'key': key, 'label': label, 'file': save(png, f'turn_{key}.jpg')})
        meta['turn'] = turns
    if 'close' in only:
        # the head: the forward 10 % of the model, above the plastron
        x1 = co[:, 0].max()
        headpts = co[co[:, 0] > x1 - 0.06]
        hc = headpts.mean(0)
        closes = []
        for key, target, yaw, fh, lens in (
                ('bas', hc, -60, 0.15, 100),
                ('bas_yan', hc, 0, 0.15, 100)):
            stage.persp_camera(cam, Vector(target), yaw, fh, lens=lens, pitch_deg=8)
            res = (int(560 * S), int(560 * S))
            png = stage.render(str(TMP / f'close_{key}.png'), res, SPP)
            closes.append({'key': key, 'file': save(png, f'close_{key}.jpg')})
        # the left foreleg: front 30 % of the carapace, low, on the -Y side
        fl = co[(co[:, 0] > x1 - 0.20) & (co[:, 0] < x1 - 0.06) & (co[:, 2] < 0.08) & (co[:, 1] < 0)]
        if len(fl):
            stage.persp_camera(cam, Vector(fl.mean(0)), -35, 0.12, lens=100, pitch_deg=10)
            png = stage.render(str(TMP / 'close_onbacak.png'), (int(560 * S), int(560 * S)), SPP)
            closes.append({'key': 'onbacak', 'file': save(png, 'close_onbacak.jpg')})
        # the rear: supracaudal, the tail, the thigh spur (behind the hind leg)
        x0 = co[:, 0].min()
        rr = co[(co[:, 0] < x0 + 0.04) & (co[:, 2] > 0.04)]
        if len(rr):
            stage.persp_camera(cam, Vector(rr.mean(0)), 75, 0.22, lens=100, pitch_deg=22)
            png = stage.render(str(TMP / 'close_arka.png'), (int(560 * S), int(560 * S)), SPP)
            closes.append({'key': 'arka', 'file': save(png, 'close_arka.jpg')})
        meta['close'] = closes
    if 'lantern' in only:
        for o in list(troot.children_recursive) + [troot]:
            o.hide_render = True
        lroot, lm, _ = load_lantern()
        lco = stage.world_points(lm)
        lroot.location.x += 1.5
        bpy.context.view_layer.update()
        lco = stage.world_points(lm)
        c = (lco.min(0) + lco.max(0)) / 2
        stage.persp_camera(cam, Vector(c), 30, 0.22, lens=100, pitch_deg=10)
        png = stage.render(str(TMP / 'lantern_34.png'), (int(480 * S), int(560 * S)), SPP)
        meta['lantern_part'] = save(png, 'lantern_34.jpg')
        meta['lantern_extent_m'] = [round(float(v), 3) for v in np.ptp(lco, 0)]

# ---------------------------------------------------------------- the game camera, day and night
if 'world' in only:
    stage.reset()
    bpy.context.scene.cycles.adaptive_threshold = 0.05
    stage.build_street()
    F = stage.load_figure(str(LALE_DRAFT), rig=str(LALE_DRAFT), height=1.66, name='lale')
    stage.set_yaw(F, 65.0)                    # as the studio's board: facing screen right, 25 deg to the camera
    troot, tm = load_tortoise()
    top = shell_top(tm)
    lroot, lm, lextra = load_lantern(at=top, lit=True)
    pair = stage.empty('lokum')
    bpy.context.view_layer.update()          # new lights have an identity matrix_world until the update
    for o in [troot, lroot] + lextra:
        mw = o.matrix_world.copy(); o.parent = pair; o.matrix_world = mw
    pair.location = (0.55, -0.30, 0.0)        # LALE.md 8: he plods into the space at her feet, ahead of her
    bpy.context.view_layer.update()
    cam = stage.camera('game')
    bpy.context.scene.camera = cam
    if a.dry:
        for o in bpy.data.objects:
            if o.type == 'LIGHT':
                print('LIGHT', o.name, o.data.type, [round(v, 3) for v in o.matrix_world.translation], o.data.energy)
        co = stage.world_points(tm)
        print('TORTOISE z range', co[:, 2].min(), co[:, 2].max(), 'x', co[:, 0].min(), co[:, 0].max())
        lco = stage.world_points(lm)
        print('LANTERN z range', lco[:, 2].min(), lco[:, 2].max(), 'x', lco[:, 0].min(), lco[:, 0].max())
        sys.exit(0)
    world = {}
    for hour in a.hours.split(','):
        for o in [o for o in bpy.data.objects if o.type == 'LIGHT' and o.name.split('.')[0] in ('moon', 'sun')]:
            bpy.data.objects.remove(o, do_unlink=True)
        info = stage.light_hour(hour)
        stage.game_camera(cam, x_follow=1.6)
        full = (1920, 1080)
        png = stage.render(str(TMP / f'world_{hour}_full.png'), full, SPP // 2 if a.draft else 32, exposure=info['exposure'])
        fj = save(png, f'world_{hour}_full.jpg', q=95)
        c = Vector((0.55, -0.30, 0.12))
        px = stage.project(cam, (c.x - 0.19, c.y, 0.0), full), stage.project(cam, (c.x + 0.19, c.y, 0.0), full)
        stage.game_crop(cam, (0.45, -0.2, 0.55), 3.0, (720, 720))
        png = stage.render(str(TMP / f'world_{hour}_3x.png'), (720, 720), SPP, exposure=info['exposure'])
        cj = save(png, f'world_{hour}_3x.jpg')
        stage.game_crop(cam, (0.55, -0.30, 0.14), 8.0, (720, 480))
        png = stage.render(str(TMP / f'world_{hour}_8x.png'), (720, 480), SPP, exposure=info['exposure'])
        ej = save(png, f'world_{hour}_8x.jpg')
        world[hour] = {'full': fj, 'crop3x': cj, 'crop8x': ej, 'carapace_px_at_1080p': round(abs(px[1][0] - px[0][0]), 1)}
    meta['world'] = world

meta['seconds'] = round(time.time() - t0, 1)
meta_path.write_text(json.dumps(meta, indent=1, ensure_ascii=False))
print(json.dumps(meta, indent=1, ensure_ascii=False))
