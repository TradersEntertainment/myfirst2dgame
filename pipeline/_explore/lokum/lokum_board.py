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
from character import pose as posemod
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
ap.add_argument('--only', default='turn,close,lantern,world',
                help='any of turn,close,lantern,world,cover (cover = the cover-blocking frame, LOKUM.md "The cover")')
ap.add_argument('--meter-only', action='store_true',
                help='world: build the scene, run the pane meter on the existing world_<hour>_full.jpg, render nothing')
ap.add_argument('--cover-spp', type=int, default=None)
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


def _oklab_L(rgb8):
    c = rgb8.astype(np.float64) / 255.0
    c = np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)
    m1 = np.array([[0.4122214708, 0.5363325363, 0.0514459929], [0.2119034982, 0.6806995451, 0.1073969566],
                   [0.0883024619, 0.2817188376, 0.6299787005]])
    l = np.cbrt(c @ m1.T)
    return l @ np.array([0.2104542553, 0.7936177850, -0.0040720468])


def pane_meter(img_path, cam, lantern_meshes, res, margin=12):
    """LOKUM.md 4.4: the lit panes sit at OKLab L 0.80-0.85, never clipped, no bloom wider than 2 px.
    The lantern's vertices are projected into the frame (its pixel box); inside the box: max / p99 L of the
    pixels and the count of clipped pixels (any channel >= 250); around it (a ring `margin` px wide): how far
    clipped pixels reach beyond the box (the bloom width). Measured on the display-referred frame as saved."""
    co = stage.world_points(lantern_meshes)
    pts = np.array([stage.project(cam, tuple(v), res) for v in co])
    x0, y0 = np.floor(pts.min(0)).astype(int)
    x1, y1 = np.ceil(pts.max(0)).astype(int)
    im = np.asarray(Image.open(img_path).convert('RGB'))
    H, W = im.shape[:2]
    X0, Y0, X1, Y1 = max(0, x0 - margin), max(0, y0 - margin), min(W, x1 + margin + 1), min(H, y1 + margin + 1)
    win = im[Y0:Y1, X0:X1]
    L = _oklab_L(win.reshape(-1, 3)).reshape(win.shape[:2])
    clip = (win >= 250).any(-1)
    inside = np.zeros_like(clip)
    inside[y0 - Y0:y1 - Y0 + 1, x0 - X0:x1 - X0 + 1] = True
    ys, xs = np.nonzero(clip & ~inside)
    reach = 0
    if len(xs):
        dx = np.maximum(np.maximum((x0 - X0) - xs, xs - (x1 - X0)), 0)
        dy = np.maximum(np.maximum((y0 - Y0) - ys, ys - (y1 - Y0)), 0)
        reach = int(np.max(np.maximum(dx, dy)))
    Li = L[inside]
    return {'image': Path(img_path).name, 'lantern_box_px': [int(x0), int(y0), int(x1), int(y1)],
            'max_L': round(float(Li.max()), 3), 'p99_L': round(float(np.percentile(Li, 99)), 3),
            'clipped_px_inside': int((clip & inside).sum()), 'clipped_px_outside': int(len(xs)),
            'bloom_reach_px': reach,
            'pass_4_4': bool(Li.max() <= 0.85 and not (clip & inside).any() and reach <= 2)}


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
    world = meta.get('world', {}) if a.meter_only else {}
    for hour in a.hours.split(','):
        for o in [o for o in bpy.data.objects if o.type == 'LIGHT' and o.name.split('.')[0] in ('moon', 'sun')]:
            bpy.data.objects.remove(o, do_unlink=True)
        info = stage.light_hour(hour)
        stage.game_camera(cam, x_follow=1.6)
        full = (1920, 1080)
        if a.meter_only:
            f = PARTS / f'world_{hour}_full.jpg'
            if f.exists():
                world.setdefault(hour, {})['pane_meter'] = pane_meter(f, cam, lm, full)
                print(hour, world[hour]['pane_meter'])
            continue
        png = stage.render(str(TMP / f'world_{hour}_full.png'), full, SPP // 2 if a.draft else 32, exposure=info['exposure'])
        fj = save(png, f'world_{hour}_full.jpg', q=95)
        pm = pane_meter(png, cam, lm, full)
        c = Vector((0.55, -0.30, 0.12))
        px = stage.project(cam, (c.x - 0.19, c.y, 0.0), full), stage.project(cam, (c.x + 0.19, c.y, 0.0), full)
        stage.game_crop(cam, (0.45, -0.2, 0.55), 3.0, (720, 720))
        png = stage.render(str(TMP / f'world_{hour}_3x.png'), (720, 720), SPP, exposure=info['exposure'])
        cj = save(png, f'world_{hour}_3x.jpg')
        stage.game_crop(cam, (0.55, -0.30, 0.14), 8.0, (720, 480))
        png = stage.render(str(TMP / f'world_{hour}_8x.png'), (720, 480), SPP, exposure=info['exposure'])
        ej = save(png, f'world_{hour}_8x.jpg')
        world[hour] = {'full': fj, 'crop3x': cj, 'crop8x': ej, 'carapace_px_at_1080p': round(abs(px[1][0] - px[0][0]), 1),
                       'pane_meter': pm}
    meta['world'] = world

# ---------------------------------------------------------------- the cover, blocked (LOKUM.md "The cover")
if 'cover' in only:
    # The first dusk: she kneels (the studio's pose p8_diz_cokme, without the studio's tortoise), he stands
    # side-on before her knee facing screen right, his right side (the lantern door) to the camera; the
    # lantern is NOT lit yet (the match is the only key light, LALE.md "The cover"); night; the game camera
    # at 1080p and a 3x optical crop. The draft Lale is a stand-in for the pose only (labelled on the board).
    stage.reset()
    bpy.context.scene.cycles.adaptive_threshold = 0.05
    stage.build_street()
    F = stage.load_figure(str(LALE_DRAFT), rig=str(LALE_DRAFT), height=1.66, name='lale')
    pz = posemod.load(ROOT / 'pipeline/character/poses/p8_diz_cokme.json')
    pz = json.loads(json.dumps(pz))
    pz['set'] = [st for st in pz.get('set', []) if st.get('kind') != 'tortoise']
    log = []
    r = posemod.apply(F, pz, log)
    made = posemod.build_props(F, pz, r, log, lit=True)
    k = F.height / 1.66
    lighter = stage.standin_lighter((-0.25 * k, -0.12 * k), yaw_deg=25)
    posemod._keep_with(F, lighter)
    stage.set_yaw(F, 70.0)                      # facing screen right, 20 deg toward the camera
    bpy.context.view_layer.update()
    mk = made['markers'].get('match')            # the marker turns with her; made['flames'] is pre-yaw
    match_at = Vector(posemod.marker_world(mk)) if mk is not None else None
    troot, tm = load_tortoise()
    top = shell_top(tm)
    lroot, lm, _ = load_lantern(at=top, lit=False)
    pair = stage.empty('lokum')
    bpy.context.view_layer.update()
    for o in [troot, lroot]:
        mw = o.matrix_world.copy(); o.parent = pair; o.matrix_world = mw
    bpy.context.view_layer.update()
    # put the lantern's camera-side face (his right side, the door) 0.05 m behind the match, the match
    # on the camera's side of the door: so the hands are in front of the open door
    lco = stage.world_points(lm)
    lc = (lco.min(0) + lco.max(0)) / 2
    door_face_y = lco[:, 1].min()
    if match_at is not None:
        want = Vector((match_at.x - lc[0], match_at.y + 0.05 - door_face_y, 0.0))
    else:
        want = Vector((0.40, -0.25, 0.0))
    pair.location += want
    bpy.context.view_layer.update()
    # keep him clear of her body: push him toward screen right until no tortoise vertex is inside her hull
    fco = stage.figure_points(F) if hasattr(stage, 'figure_points') else stage.world_points(F.meshes)
    for _ in range(30):
        tco = stage.world_points(tm)
        near = fco[(fco[:, 2] < tco[:, 2].max()) & (fco[:, 0] > tco[:, 0].min()) & (fco[:, 0] < tco[:, 0].max())
                   & (fco[:, 1] > tco[:, 1].min()) & (fco[:, 1] < tco[:, 1].max())]
        if len(near) == 0:
            break
        pair.location.x += 0.01
        bpy.context.view_layer.update()
    lco = stage.world_points(lm)
    cover = {'pose_log': log[-6:], 'match_world': [round(float(v), 3) for v in match_at] if match_at is not None else None,
             'lantern_centre_world': [round(float(v), 3) for v in (lco.min(0) + lco.max(0)) / 2],
             'match_to_door_m': round(float(match_at.y - lco[:, 1].min()), 3) if match_at is not None else None,
             'tortoise_shift_from_match_x_m': round(float(pair.location.x - want.x), 3),
             'lantern_top_z_m': round(float(lco[:, 2].max()), 3),
             'match_above_lantern_top_m': round(float(match_at.z - lco[:, 2].max()), 3) if match_at is not None else None}
    for o in [o for o in bpy.data.objects if o.type == 'LIGHT' and o.name.split('.')[0] in ('moon', 'sun')]:
        bpy.data.objects.remove(o, do_unlink=True)
    info = stage.light_hour('night')
    cam = stage.camera('game')
    bpy.context.scene.camera = cam
    centre = Vector(((lco[:, 0].min() + lco[:, 0].max()) / 2, 0, 0))
    stage.game_camera(cam, x_follow=float(centre.x) + 1.0)
    full = (1920, 1080)
    if a.dry:
        print(json.dumps(cover, indent=1)); sys.exit(0)
    spp = a.cover_spp or (16 if a.draft else 32)
    png = stage.render(str(TMP / 'cover_night_full.png'), full, spp, exposure=info['exposure'])
    cover['full'] = save(png, 'cover_night_full.jpg', q=95)
    cover['pane_meter_unlit'] = pane_meter(png, cam, lm, full)
    fpts = stage.figure_points(F) if hasattr(stage, 'figure_points') else stage.world_points(F.meshes)
    mid = Vector(((fpts[:, 0].min() + lco[:, 0].max()) / 2, float(lco[:, 1].mean()), 0.45))
    stage.game_crop(cam, mid, 3.0, (960, 720))
    png = stage.render(str(TMP / 'cover_night_3x.png'), (960, 720), spp * 2, exposure=info['exposure'])
    cover['crop3x'] = save(png, 'cover_night_3x.jpg')
    meta['cover'] = cover

meta['seconds'] = round(time.time() - t0, 1)
meta_path.write_text(json.dumps(meta, indent=1, ensure_ascii=False))
print(json.dumps(meta, indent=1, ensure_ascii=False))
