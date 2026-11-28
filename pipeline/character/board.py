"""charboard: one generated character -> one presentation board.

    cd pipeline
    /opt/sunturn/venv/bin/python -m character.board <folder-or-glb> --id <id> [--rig <rigged.glb>]
        [--height 1.66] [--title "..."] [--idea "..."] [--out previews/character/<id>/] [--front-yaw DEG]
        [--standins scarf,braid,lighter,pole] [--world-standins scarf,braid] [--hours night,morning,noon,midwall]
        [--old-key] [--draft] [--only turn,face,detail,palette,weights,pose,sil,world,key,peers] [--compose-only]

Renders every part with Cycles (CPU, 2 threads, denoised; or the GPU: see README) into <out>/parts/, writes
<out>/parts/parts.json (measurements, the front and how sure it is, timings, the log) and composes
<out>/board.jpg (3840x2160), <out>/board_1920.jpg and, with a rig, <out>/key.jpg (the cover, 1920x1080).

Round 2 (ROUND2.md, lale_round2.json "studio_before_round2") added: her two shapes as stand-ins (the narrow
red band, the doubled braid loop) in every game-camera frame, in the silhouettes and in the poses; the
daylight frame against a mid-value wall; both hands, spread and as fists, with the gaps counted; the mid-thigh
horizontal section; the cover as its own picture (key.py) with a close frame of her face and hands.
"""
import argparse
import json
import math
import os
import shutil
import sys
import time

from . import common

Q_FINAL = {
    'turn_px': 800, 'turn_spp': 12,
    'face_px': (560, 672), 'face_spp': 16, 'portrait_px': (800, 800), 'portrait_spp': 24,
    'detail_px': (480, 480), 'detail_spp': 16, 'hand_px': (480, 480), 'hand_spp': 16,
    'world_px': (1920, 1080), 'world_spp': {'night': 8, 'morning': 4, 'noon': 4, 'midwall': 4},
    'crop_px': (720, 720), 'crop_spp': {'night': 16, 'morning': 8, 'noon': 8, 'midwall': 8},
    'pose_px': 520, 'pose_spp': 8,
    'key_px': (1920, 1080), 'key_spp': 20,
}
Q_DRAFT = {
    'turn_px': 420, 'turn_spp': 12,
    'face_px': (300, 360), 'face_spp': 12, 'portrait_px': (400, 400), 'portrait_spp': 24,
    'detail_px': (280, 280), 'detail_spp': 12, 'hand_px': (280, 280), 'hand_spp': 12,
    'world_px': (1920, 1080), 'world_spp': {'night': 12, 'morning': 8, 'noon': 8, 'midwall': 8},
    'crop_px': (450, 450), 'crop_spp': {'night': 24, 'morning': 12, 'noon': 12, 'midwall': 12},
    'pose_px': 300, 'pose_spp': 8,
    'key_px': (960, 540), 'key_spp': 16,
}
HOURS = ('night', 'morning', 'noon', 'midwall')
TURN_FRAME_H = 2.0          # metres shown in the turnaround height (the same for every candidate)
TURN_YAWS = [(0, 'ön'), (45, 'üç çeyrek ön'), (90, 'profil'), (135, 'üç çeyrek arka'), (180, 'arka')]
SIL_PPM = 117.0             # px per metre at the game camera in 1080p (ART_DIRECTION 6.1): 1.66 m -> 194 px
POSE_FRAME_H = 2.7
WORLD_YAW = 65.0            # she faces screen right, turned 25 deg toward the camera
CROP_FACTOR = 3
FOLLOW_X = 1.6              # the camera looks 1.6 m ahead of her in her walking direction (ART_DIRECTION 6.1)


def _save_jpg(png, jpg, q=92):
    from PIL import Image
    Image.open(png).convert('RGB').save(jpg, quality=q, subsampling=0)
    return jpg


class Board:
    def __init__(self, a):
        self.a = a
        from . import stage
        self.Q = _scaled(Q_DRAFT if a.draft else Q_FINAL, stage.SCALE)
        self.out = os.path.abspath(a.out or os.path.join(common.PREVIEWS, a.id))
        self.parts = common.ensure_dir(os.path.join(self.out, 'parts'))
        self.tmp = common.ensure_dir(os.path.join(common.SCRATCH, a.id))
        self.meta_path = os.path.join(self.parts, 'parts.json')
        try:
            with open(self.meta_path, encoding='utf-8') as f:
                self.meta = json.load(f)
        except (OSError, ValueError):
            self.meta = {}
        self.meta.update({'id': a.id, 'source': os.path.relpath(self.src_glb or '', common.REPO) if self.src_glb else None,
                          'rig': os.path.relpath(self.rig, common.REPO) if self.rig else None, 'height_m': a.height,
                          'draft': bool(a.draft)})
        self.meta.setdefault('timing_s', {})
        self.meta.setdefault('log', [])

    @property
    def src_glb(self):
        return getattr(self, '_glb', None)

    @property
    def rig(self):
        return getattr(self, '_rig', None)

    def part(self, name):
        return os.path.join(self.parts, name)

    def tmp_png(self, name):
        return os.path.join(self.tmp, name + '.png')

    def save(self):
        with open(self.meta_path, 'w', encoding='utf-8') as f:
            json.dump(self.meta, f, indent=1, ensure_ascii=False)
            f.write('\n')

    # -----------------------------------------------------------------------------------------
    def load(self):
        from . import pose as posemod, stage
        stage.reset()
        F = stage.load_figure(self._glb, self._rig, self.a.height, self.a.front_yaw)
        if F.arm is not None:
            posemod.prepare(F)
        return F

    # -----------------------------------------------------------------------------------------
    def phase_atelier(self, only):
        import numpy as np
        from . import pose as posemod, stage, palette
        Q = self.Q
        t0 = time.time()
        F = self.load()
        self.meta['front'] = F.front
        self.meta['triangles'] = int(F.tris)
        self.meta['joints'] = len(F.arm.data.bones) if F.arm else 0
        L = stage.landmarks(F)
        self.meta['landmarks'] = {k: {'at': [round(float(x), 3) for x in v[0]], 'from': v[1]} for k, v in L.items()}
        rig_objs = stage.build_atelier()
        cam = stage.camera()
        if 'palette' in only:
            self.meta['palette'] = palette.measure(F)
        # --- turnaround
        if 'turn' in only:
            ppm = Q['turn_px'] / TURN_FRAME_H
            centre_z = TURN_FRAME_H / 2 - 0.04
            turns = []
            for yaw, label in TURN_YAWS:
                stage.set_yaw(F, yaw)
                co = stage.figure_points(F)
                x0, x1 = float(co[:, 0].min()), float(co[:, 0].max())
                wm = (x1 - x0) + 0.22
                res = (int(round(wm * ppm / 2) * 2), Q['turn_px'])
                stage.ortho_camera(cam, centre_z, TURN_FRAME_H)
                cam.location.x = (x0 + x1) / 2
                ticks = {str(h): stage.project(cam, ((x0 + x1) / 2, 0.0, h), res)[1] for h in (0.0, 0.5, 1.0, 1.5)}
                png = stage.render(self.tmp_png('turn_%03d' % yaw), res, Q['turn_spp'])
                jpg = _save_jpg(png, self.part('turn_%03d.jpg' % yaw))
                turns.append({'yaw': yaw, 'label': label, 'file': os.path.basename(jpg), 'px_per_m': ppm, 'ticks_px': ticks,
                              'size': list(res)})
            self.meta['turnaround'] = turns
            stage.set_yaw(F, 0)
        # --- faces
        if 'face' in only:
            faces = []
            head = np.array(L['head'][0])
            tgt0 = head + np.array([0, 0, -0.06 * F.height / 1.66])
            for yaw, label in ((0, 'ön'), (40, 'üç çeyrek'), (90, 'profil')):
                stage.set_yaw(F, yaw)
                tgt = _rot(tgt0, yaw)
                stage.persp_camera(cam, tgt, 0, 0.56 * F.height / 1.66, lens=100, pitch_deg=2, )
                png = stage.render(self.tmp_png('face_%03d' % yaw), Q['face_px'], Q['face_spp'])
                faces.append({'yaw': yaw, 'label': label, 'file': os.path.basename(_save_jpg(png, self.part('face_%03d.jpg' % yaw)))})
            # the portrait: a single warm source, low and to the side, like a candle lantern held at chest height
            yaw = 30
            stage.set_yaw(F, yaw)
            for o in rig_objs.values():
                if o.type == 'LIGHT':
                    o.hide_render = True
            stage.world_gradient('#141A26', '#0E1118', strength=0.12, cam_top_hex='#0B0C0E', cam_strength=1.0)
            lp = _rot(np.array([0.34, -0.36, 0.69 * F.height]), yaw)
            lamp = stage.point_light('portrait_lantern', tuple(lp), common.hex_to_linear('#FFB46B'), 9.0, radius=0.03)
            rim = stage.area_light('portrait_rim', tuple(_rot(np.array([-0.9, 1.4, 1.9]), yaw)), tuple(_rot(head, yaw)),
                                   0.4, common.hex_to_linear('#8FA3C8'), 14.0)
            tgt = _rot(head + np.array([0, 0, -0.07 * F.height / 1.66]), yaw)
            stage.persp_camera(cam, tgt, 0, 0.46 * F.height / 1.66, lens=100, pitch_deg=1)
            png = stage.render(self.tmp_png('portrait'), Q['portrait_px'], Q['portrait_spp'], exposure=0.3)
            self.meta['portrait'] = {'yaw': yaw, 'file': os.path.basename(_save_jpg(png, self.part('portrait.jpg'))),
                                     'light': 'one warm point light (#FFB46B) at chest height, 0.36 m in front and 0.34 m to her left, plus a faint cool rim'}
            bpy_remove([lamp, rim])
            for o in rig_objs.values():
                if o.type == 'LIGHT':
                    o.hide_render = False
            stage.world_gradient('#3A3D42', '#2A2B2D', strength=0.35, cam_top_hex='#141516', cam_strength=1.0)
            bpy_exposure(0.0)
            self.meta['faces'] = faces
        # --- details
        if 'detail' in only:
            H = F.height
            dets = []
            neck = np.array(L['neck'][0])
            head = np.array(L['head'][0])
            # both hands, each spread and as a fist (round 1 rendered only the right hand, hanging); their
            # four pictures make the first detail tile
            hands = self.hands_sheet(F, cam)
            self.meta['hands'] = hands
            dets.append({'key': 'eller', 'label': 'eller (iki el: açık ve yumruk)' if F.arm is not None else 'eller (iki el, geldiği gibi)',
                         'file': hands['sheet'], 'located_from': L['hand_r'][1]})
            spec = [
                ('yaka', 'yaka ve atkı', neck + np.array([0, 0, -0.05]), 25, 0.42, 4, L['neck'][1]),
                ('etek', 'palto eteği ve çizmeler', np.array([0, 0, 0.30 * H / 1.66]), 30, 0.66, 10, 'measured'),
                ('ense', 'başın arkası (saç nasıl toplanmış)', head + np.array([0, 0, -0.02]), 155, 0.36, 6, L['head'][1]),
            ]
            for key, label, p, yaw, fh, pitch, src in spec:
                stage.set_yaw(F, yaw)
                stage.persp_camera(cam, _rot(p, yaw), 0, fh * H / 1.66, lens=100, pitch_deg=pitch)
                png = stage.render(self.tmp_png('detail_' + key), Q['detail_px'], Q['detail_spp'])
                dets.append({'key': key, 'label': label, 'file': os.path.basename(_save_jpg(png, self.part('detail_%s.jpg' % key))),
                             'located_from': src})
            self.meta['details'] = dets
            stage.set_yaw(F, 0)
        # --- the auto-rig's leg influence on the skirt (ROUND1_PROTOCOL sheet j)
        if 'weights' in only and F.arm is not None:
            import bpy
            hip = float(min(F.rest['thigh_l'][2], F.rest['thigh_r'][2])) + 0.03
            m, st = stage.leg_weight_map(F, below_z=hip)
            vl = bpy.context.view_layer
            vl.material_override = m
            rig_objs['sweep'].hide_render = True
            sc = bpy.context.scene
            vt, lk = sc.view_settings.view_transform, sc.view_settings.look
            sc.view_settings.view_transform = 'Standard'
            sc.view_settings.look = 'None'
            ws = []
            for yaw, lab in ((0, 'ön'), (90, 'profil'), (180, 'arka')):
                stage.set_yaw(F, yaw)
                co = stage.figure_points(F)
                x0, x1 = float(co[:, 0].min()), float(co[:, 0].max())
                ppm = 360 / 1.2
                stage.ortho_camera(cam, 0.55, 1.2, tilt_deg=0)
                cam.location.x = (x0 + x1) / 2
                res = (int(round(((x1 - x0) + 0.1) * ppm / 2) * 2), 360)
                png = stage.render(self.tmp_png('weights_%03d' % yaw), res, 4)
                ws.append({'yaw': yaw, 'label': lab, 'file': os.path.basename(_save_jpg(png, self.part('weights_%03d.jpg' % yaw)))})
            sc.view_settings.view_transform, sc.view_settings.look = vt, lk
            vl.material_override = None
            rig_objs['sweep'].hide_render = False
            self.meta['leg_weights'] = {'views': ws, 'hip_z': round(hip, 3), 'stats': st,
                                        'about': 'total thigh+calf+foot influence per vertex below the hip: black 0, red 0.5, yellow 1; grey above the hip'}
            stage.set_yaw(F, 0)
        # --- the mid-thigh horizontal section (ROUND1_PROTOCOL sheet j): drawn, not rendered; with or without a rig
        if 'weights' in only:
            sec = self.section_sheet(F)
            self.meta['section'] = sec
            if 'leg_weights' in self.meta:              # it sits in the weights strip of the board
                self.meta['leg_weights']['views'] = [v for v in self.meta['leg_weights']['views'] if v.get('yaw') != 'section']
                self.meta['leg_weights']['views'].append({'yaw': 'section', 'label': 'uyluk ortası kesiti', 'file': sec['file']})
        # --- poses: lit (atelier, three-quarter) and silhouette (game side view) in one pass
        if 'pose' in only and F.arm is not None:
            poses = []
            ppm = Q['pose_px'] / POSE_FRAME_H
            sweep = rig_objs['sweep']
            for p in posemod.load_all(self.a.poses):
                log = []
                t = time.time()
                r = posemod.apply(F, p, log)
                made = posemod.build_props(F, p, r, log, lit=False)
                sti = self.world_standins(F, where=p['id'])
                sti_names = sorted({o.name.split('_')[1] for o in sti if o.name.startswith('standin_')})
                made['objects'] += sti
                extra = [o for o in made['objects'] + made['tortoise'] if o.type == 'MESH']
                vyaw = float(p.get('view', {}).get('yaw', 45))
                stage.set_yaw(F, vyaw)
                co = stage.world_points(F.meshes + extra + [c for o in made['tortoise'] for c in o.children_recursive if c.type == 'MESH'])
                x0, x1 = float(co[:, 0].min()), float(co[:, 0].max())
                ztop = max(float(co[:, 2].max()), 1.0)
                fh = max(POSE_FRAME_H, ztop + 0.25)
                res = (int(round(((x1 - x0) + 0.2) * Q['pose_px'] / fh / 2) * 2), Q['pose_px'])
                stage.ortho_camera(cam, fh / 2 - 0.04, fh)
                cam.location.x = (x0 + x1) / 2
                png = stage.render(self.tmp_png('pose_' + p['id']), res, Q['pose_spp'])
                lit = os.path.basename(_save_jpg(png, self.part('pose_%s.jpg' % p['id'])))
                # silhouette: profile, facing screen right, at game scale
                stage.set_yaw(F, 90)
                hide = [sweep] + ([made['step']] if made['step'] else [])
                sil = self.silhouette(F, cam, 'sil_pose_' + p['id'], hide=hide,
                                      extra=extra + [c for o in made['tortoise'] for c in o.children_recursive if c.type == 'MESH'])
                posemod.clear_props(made)
                posemod.unpose(F)
                poses.append({'id': p['id'], 'name_tr': p.get('name_tr', p['id']), 'name_en': p.get('name_en', ''),
                              'file': lit, 'sil': sil, 'view_yaw': vyaw, 'log': log, 'seconds': round(time.time() - t, 1),
                              'standins': sti_names})
            self.meta['poses'] = poses
            stage.set_yaw(F, 0)
        # --- the standing silhouette (the standing pose with a rig, as delivered without)
        if 'sil' in only:
            sweep = rig_objs['sweep']
            stand = None
            if F.arm is not None:
                ps = [p for p in posemod.load_all(self.a.poses) if p['id'].startswith('p1')]
                if ps:
                    posemod.apply(F, ps[0], [])
                    stand = ps[0]['id']
            rec = {'pose': stand or 'as delivered'}
            stage.set_yaw(F, 90)
            bare = self.silhouette(F, cam, 'sil_standing_bare', hide=[sweep])
            stage.set_yaw(F, 0)
            sti = self.world_standins(F, where='the standing silhouette')
            stage.set_yaw(F, 90)
            if sti:
                rec['file'] = self.silhouette(F, cam, 'sil_standing', hide=[sweep], extra=[o for o in sti if o.type == 'MESH'])
                rec['bare'] = bare
                rec['standins'] = sorted({o.name.split('_')[1] for o in sti if o.name.startswith('standin_')})
                rec.update(sil_difference(self.part(bare), self.part(rec['file'])))
                stage.log('silhouette: her two shapes add %d px to the standing silhouette at %.0f px/m; the loop stands up to %d px '
                          'behind the bare outline' % (rec['added_px'], SIL_PPM, rec['behind_px']))
                bpy_remove(sti)
            else:
                shutil.copyfile(self.part(bare), self.part('sil_standing.png'))
                rec['file'] = 'sil_standing.png'
            self.meta['sil_standing'] = rec
            if stand:
                posemod.unpose(F)
            stage.set_yaw(F, 0)
        self.meta['timing_s']['atelier'] = round(time.time() - t0, 1)
        self.save()

    def silhouette(self, F, cam, name, hide=(), extra=()):
        """Pure black on transparent at SIL_PPM px per metre, side view (the figure must already be
        turned). Returns the part's file name; the ground line is at the image's bottom row."""
        from . import stage
        co = stage.world_points(list(F.meshes) + list(extra))
        x0, x1 = float(co[:, 0].min()), float(co[:, 0].max())
        z1 = float(co[:, 2].max())
        hm = max(z1, 0.5) + 0.02
        res = (int(math.ceil((x1 - x0 + 0.04) * SIL_PPM)), int(math.ceil(hm * SIL_PPM)))
        cd = cam.data
        cd.type = 'ORTHO'
        cd.ortho_scale = res[1] / SIL_PPM
        cd.sensor_fit = 'VERTICAL'
        cam.location = ((x0 + x1) / 2, -12.0, res[1] / SIL_PPM / 2)
        cam.rotation_euler = (math.radians(90), 0, 0)
        cd.shift_x = cd.shift_y = 0
        stage.silhouette_override(True, hide)
        png = stage.render(self.tmp_png(name), res, 4, transparent=True)
        stage.silhouette_override(False, hide)
        out = self.part(name + '.png')
        shutil.copyfile(png, out)
        return os.path.basename(out)

    # -----------------------------------------------------------------------------------------
    def world_standins(self, F, where=''):
        """Her two shapes (the narrow red band, the doubled braid loop) on the figure as it stands now,
        parented to the turntable. Which ones: --world-standins. Returns the objects."""
        from . import pose as posemod, stage
        names = [n for n in (self.a.world_standins or '').split(',') if n in ('scarf', 'braid')]
        if not names:
            return []
        objs = stage.standins(F, names, where=where)
        posemod._keep_with(F, objs)
        return objs

    def hands_sheet(self, F, cam):
        """Both hands. With a rig: each spread (fingers fanned) and as a fist, seen from the back of the
        hand, the gaps between the fingers counted and the drag of one finger on its neighbours measured.
        Without a rig: both hands as delivered. Writes parts/hand_*.jpg and the 2x2 tile detail_eller.jpg."""
        import numpy as np
        from mathutils import Matrix
        from PIL import Image
        from . import pose as posemod, stage
        Q = self.Q
        k = F.height / 1.66
        tiles, out = [], {}
        if F.arm is None:
            L = stage.landmarks(F)
            for side, yaw, lab in (('r', 20, 'sağ el, geldiği gibi'), ('l', -20, 'sol el, geldiği gibi')):
                p = np.array(L['hand_' + side][0])
                stage.set_yaw(F, yaw)
                stage.persp_camera(cam, _rot(p, yaw), 0, 0.30 * k, lens=100, pitch_deg=4)
                png = stage.render(self.tmp_png('hand_%s_asis' % side), Q['hand_px'], Q['hand_spp'])
                tiles.append({'hand': side, 'pose': 'asis', 'label': lab,
                              'file': os.path.basename(_save_jpg(png, self.part('hand_%s_asis.jpg' % side)))})
            out['note'] = 'no rig: the hands as delivered, located from the geometry; no spread, no fist, no numbers'
            stage.log('hands: no rig, so both hands are shown as delivered (no spread hand, no fist)')
        else:
            for pid, key, tilt, lab in (('h1_el_acik', 'spread', 0.0, 'açık'), ('h2_el_yumruk', 'fist', 35.0, 'yumruk')):
                p = posemod.find(pid, self.a.poses)
                if p is None:
                    stage.log('hands: pose file %s not found; that picture is NOT made' % pid)
                    continue
                posemod.apply(F, p, [])
                if key == 'spread':
                    try:
                        out['numbers'] = finger_report(F)
                    except Exception as e:                           # the pictures matter more than the numbers
                        stage.log('hands: the numbers could not be measured (%s: %s)' % (type(e).__name__, e))
                    posemod.apply(F, p, [])
                for side in ('r', 'l'):
                    stage.set_yaw(F, 0)
                    ax = posemod.hand_axes(F, side)
                    if ax is None:
                        stage.log('hands: no finger joints on side %s; that picture is NOT made' % side)
                        continue
                    w, f, u, n = ax
                    d = -n                                           # look at the back of the hand
                    if math.hypot(d.x, d.y) > 0.25:                  # turn it to the key light and the camera
                        stage.set_yaw(F, -90 - math.degrees(math.atan2(d.y, d.x)))
                        w, f, u, n = posemod.hand_axes(F, side)
                        d = -n
                    c = w + f * 0.085 * k
                    if tilt:
                        t = math.radians(tilt)
                        d = (d * math.cos(t) + f * math.sin(t)).normalized()
                    upv = (f - d * f.dot(d)).normalized()
                    cd = cam.data
                    cd.type = 'PERSP'
                    cd.lens = 100
                    dist = (0.27 * k / 2) / math.tan(math.atan(cd.sensor_height / 2 / cd.lens))
                    cam.matrix_world = Matrix.Translation(c + d * dist) @ Matrix((upv.cross(d), upv, d)).transposed().to_4x4()
                    cd.shift_x = cd.shift_y = 0
                    png = stage.render(self.tmp_png('hand_%s_%s' % (side, key)), Q['hand_px'], Q['hand_spp'])
                    tiles.append({'hand': side, 'pose': key, 'label': '%s el, %s' % ('sağ' if side == 'r' else 'sol', lab),
                                  'file': os.path.basename(_save_jpg(png, self.part('hand_%s_%s.jpg' % (side, key))))})
                posemod.unpose(F)
            stage.set_yaw(F, 0)
        # the detail tile of the board: the pictures side by side, two to a row, each at half size
        ims = []
        for t in tiles:
            with Image.open(self.part(t['file'])) as im:
                ims.append(im.copy())
        if ims:
            w0, h0 = ims[0].size
            cols = 2
            rows = (len(ims) + cols - 1) // cols
            sheet = Image.new('RGB', (w0, int(h0 * rows / cols)), (19, 18, 17))
            for i, im in enumerate(ims):
                sm = im.resize((w0 // cols, h0 // cols), Image.LANCZOS)
                sheet.paste(sm, ((i % cols) * (w0 // cols), (i // cols) * (h0 // cols)))
            if rows < cols:                                         # two pictures only: centre the row in a square tile
                sq = Image.new('RGB', (w0, h0), (19, 18, 17))
                sq.paste(sheet, (0, (h0 - sheet.height) // 2))
                sheet = sq
            sheet.save(self.part('detail_eller.jpg'), quality=92, subsampling=0)
        out['tiles'] = tiles
        out['sheet'] = 'detail_eller.jpg'
        out['about'] = ('each hand from the back: spread (index -12, middle -4, ring +4, little +12 degrees about the palm normal, thumb 25) '
                        'and as a fist; webbed_to: for each pair of neighbouring fingers, the share of their length up to which skin joins '
                        'them, read on a drawing of the hand\'s own triangles seen from its back (0 = free from the knuckle, 1 = joined to '
                        'the tip); gaps_open counts the pairs free from mid-finger outwards (webbed_to <= 0.5) plus the thumb-index gap; '
                        'drag_mm is how far (95th percentile) the other fingers\' skin moves when one finger alone is bent 60 degrees')
        return out

    def section_sheet(self, F):
        """The horizontal section at mid-thigh, drawn from above: parts/section_midthigh.jpg and its numbers."""
        import numpy as np
        from . import stage
        H = F.height
        R = F.rest if F.arm is not None else {}
        if 'thigh_l' in R and 'calf_l' in R:
            z = float((R['thigh_l'][2] + R['thigh_r'][2] + R['calf_l'][2] + R['calf_r'][2]) / 4)
            src = 'rig (half way between the hip joints and the knee joints)'
        else:
            z = 0.40 * H
            src = 'proportion (0.40 of the height)'
        w = stage.bone_weights(F, stage.LEG_BONES)
        S = stage.horizontal_section(F, z, w)
        rec = section_numbers(S)
        rec.update({'z_m': round(z, 3), 'height_from': src, 'file': 'section_midthigh.jpg',
                    'coloured_by': 'leg weight (black 0, red 0.5, yellow 1)' if w is not None else 'no rig: plain lines'})
        draw_section(S, rec, self.part('section_midthigh.jpg'), has_weights=w is not None)
        stage.log('section at mid-thigh (z %.3f m, %s): %s' % (z, src, rec['verdict_en']))
        return rec

    # -----------------------------------------------------------------------------------------
    def phase_world(self):
        import numpy as np
        from . import pose as posemod, stage
        Q = self.Q
        t0 = time.time()
        F = self.load()
        if F.arm is not None:
            ps = [p for p in posemod.load_all(self.a.poses) if p['id'].startswith('p1')]
            if ps:
                posemod.apply(F, ps[0], [])
        # her two shapes, in every frame of the game camera: the 1:1 night frame is the gate's frame
        sti = self.world_standins(F, where='the world frames')
        sti_names = sorted({o.name.split('_')[1] for o in sti if o.name.startswith('standin_')})
        stage.set_yaw(F, WORLD_YAW)
        import bpy
        bpy.context.scene.cycles.adaptive_threshold = 0.05
        street = stage.build_street() or {}
        # Lokum at her feet, a little ahead of her and on the camera side, walking her way
        pair, flame, _ = stage.tortoise_with_lantern(loc=(0.30, -0.34, 0.0), yaw_deg=-25.0, lit=True, flame_w=20.0)
        cam = stage.camera('game')
        stage.game_camera(cam, x_follow=FOLLOW_X)
        full = Q['world_px']
        centre_w = (0.12, -0.1, 0.80 * F.height / 1.66)
        centre = stage.project(cam, centre_w, full)
        out = dict(self.meta.get('world', {}))
        wall = street.get('wall')
        wall_mats = (list(wall.data.materials), stage.midwall_material()) if wall is not None else None
        for hour in [h for h in HOURS if h in self.a.hours.split(',')]:
            for o in [o for o in bpy_objects() if o.type == 'LIGHT' and o.name.split('.')[0] in ('moon', 'sun')]:
                bpy_remove([o])
            for o in [o for o in bpy_objects() if o.name.startswith('rim_sky_world')]:
                bpy_remove([o])
            if wall_mats is not None:                               # the mid-value wall: the same noon, another wall
                wall.data.materials.clear()
                for m in ([wall_mats[1]] if hour == 'midwall' else wall_mats[0]):
                    wall.data.materials.append(m)
            info = stage.light_hour('noon' if hour == 'midwall' else hour)
            if hour == 'night':
                # the night sky's rim on her back edge (between her and the wall, above): what separates a
                # dark coat from a dark street by night (LOOK_FRAME: Lale rimmed, ΔL >= 0.12)
                rim = stage.area_light('rim_sky_world', (-0.7, 0.85, 2.5), (0.0, 0.0, 1.2), 0.5,
                                       common.hex_to_linear('#8FA3C8'), 45.0, size_y=1.5)
                stage.link_light(rim, list(F.meshes) + [o for o in sti if o.type == 'MESH'])     # her only, never the wall
            stage.game_camera(cam, x_follow=FOLLOW_X)
            png = stage.render(self.tmp_png('world_%s_full' % hour), full, Q['world_spp'][hour], exposure=info['exposure'])
            fj = os.path.basename(_save_jpg(png, self.part('world_%s_full.jpg' % hour), q=94))
            fig_px = stage.project(cam, (0.0, 0.0, F.height), full)[1], stage.project(cam, (0.0, 0.0, 0.0), full)[1]
            co = stage.world_points(F.meshes)
            ys = [stage.project(cam, tuple(co[i]), full)[1] for i in (int(np.argmax(co[:, 2])), int(np.argmin(co[:, 2])))]
            rec = {'full': fj, 'figure_px_tall': round(fig_px[1] - fig_px[0], 1), 'figure_px_as_posed': round(abs(ys[1] - ys[0]), 1),
                   'crop_centre_px': [round(c, 1) for c in centre], 'standins': sti_names}
            if hour != 'midwall':                                   # the 3x enlargement: evidence, never the gate
                stage.game_crop(cam, centre_w, CROP_FACTOR, Q['crop_px'])
                png = stage.render(self.tmp_png('world_%s_3x' % hour), Q['crop_px'], Q['crop_spp'][hour], exposure=info['exposure'])
                rec['crop'] = os.path.basename(_save_jpg(png, self.part('world_%s_3x.jpg' % hour)))
            out[hour] = rec
            measure_frame(self.part('world_%s_full.jpg' % hour), out[hour])
            measure_wall(self.part('world_%s_full.jpg' % hour), out[hour], centre, rec['figure_px_tall'])
        if wall_mats is not None:
            wall.data.materials.clear()
            for m in wall_mats[0]:
                wall.data.materials.append(m)
        out['camera'] = dict(stage.GAME_CAM, follow_x=FOLLOW_X, note='ART_DIRECTION 6.1: 21 m, height 2.6 m, look 1.9 m, vertical FOV 24.7 deg; the figure ~18 % of the frame')
        out['tortoise_flame'] = [round(float(v), 3) for v in flame]
        out['gate_frame'] = ('world_night_full.jpg is the 1:1 frame the "a woman at game size by night" gate uses; world_night_3x.jpg is '
                             'evidence only; world_noon_full.jpg and world_midwall_full.jpg are the two daylight frames of the gate')
        for nm in ('_scarf', '_braid'):
            if nm in F.__dict__:
                out['standin_' + nm[1:]] = F.__dict__[nm]
        self.meta['world'] = out
        self.meta['timing_s']['world'] = round(time.time() - t0, 1)
        self.save()

    # -----------------------------------------------------------------------------------------
    def phase_key(self):
        """The cover (key.jpg, with parts/key_close.jpg: her face and hands, the same camera at a longer
        focal length) and, on --old-key, round 1's frame as key_r1.jpg for comparison."""
        from . import key, pose as posemod, stage
        t0 = time.time()
        sti = tuple(x for x in (self.a.standins or '').split(',') if x)
        F = self.load()
        if F.arm is None:
            return
        p = posemod.find(key.COVER_POSE, self.a.poses)
        if p is None:
            stage.log('cover: pose file %s not found; the cover is NOT made' % key.COVER_POSE)
        else:
            log = []
            png = self.tmp_png('key')
            png2 = None if self.a.draft else self.tmp_png('key_close')
            r = key.render_cover(F, p, png, res=self.Q['key_px'], samples=self.Q['key_spp'], log=log, standins=sti, close=png2)
            _save_jpg(png, os.path.join(self.out, 'key.jpg'), q=94)
            rec = {k: v for k, v in r.items() if k != 'made'}
            rec.update({'file': 'key.jpg', 'frame': 'round 2 cover (key.render_cover)', 'pose': key.COVER_POSE, 'log': log,
                        'standins': [STANDIN_TR.get(n, n) for n in sti], 'standins_built': list(sti), 'size': list(self.Q['key_px'])})
            if png2:
                rec['close'] = os.path.basename(_save_jpg(png2, self.part('key_close.jpg'), q=94))
            self.meta['key'] = rec
        if self.a.old_key:
            F = self.load()
            p = posemod.find(key.KEY_POSE, self.a.poses)
            if p is not None:
                log = []
                png = self.tmp_png('key_r1')
                old = tuple(x for x in sti if x in ('scarf', 'braid', 'lighter', 'pole'))
                r = key.render_key_r1(F, p, png, res=self.Q['key_px'], samples=self.Q['key_spp'], log=log, standins=old)
                _save_jpg(png, os.path.join(self.out, 'key_r1.jpg'), q=94)
                self.meta['key_r1'] = {'file': 'key_r1.jpg', 'frame': 'round 1 key frame, kept for comparison', 'log': log,
                                       'flame_px': list(r['flame_px']), 'head_px': list(r['head_px']), 'standins': list(old)}
        self.meta['timing_s']['key'] = round(time.time() - t0, 1)
        self.save()

    # -----------------------------------------------------------------------------------------
    def phase_peers(self):
        """Silhouettes of the other test figures and of the tortoise at the same game scale (cached)."""
        from . import stage
        t0 = time.time()
        done = self.meta.setdefault('peers', [])
        done.clear()
        for peer in common.PEERS:
            if os.path.abspath(peer['glb']) == os.path.abspath(self._glb or '') or peer['id'] == self.a.id:
                continue
            cache = os.path.join(common.ensure_dir(os.path.join(common.SCRATCH, 'peers')), peer['id'] + '.png')
            if not os.path.exists(cache):
                stage.reset()
                P = stage.load_figure(peer['glb'], None, peer['height'])
                stage.set_yaw(P, 90)
                cam = stage.camera()
                name = self.silhouette(P, cam, 'peer_' + peer['id'])
                shutil.copyfile(self.part(name), cache)
            else:
                shutil.copyfile(cache, self.part('peer_%s.png' % peer['id']))
            done.append({'id': peer['id'], 'label': peer['label'], 'file': 'peer_%s.png' % peer['id'], 'height_m': peer['height']})
        tc = os.path.join(common.SCRATCH, 'peers', 'tortoise.png')
        if not os.path.exists(tc):
            stage.reset()
            pair, flame, objs = stage.tortoise_with_lantern(lit=False)
            cam = stage.camera()

            class _T:
                meshes = [o for o in objs if o.type == 'MESH']
            self.silhouette(_T, cam, 'sil_tortoise')
            shutil.copyfile(self.part('sil_tortoise.png'), tc)
        else:
            shutil.copyfile(tc, self.part('sil_tortoise.png'))
        self.meta['sil_tortoise'] = 'sil_tortoise.png'
        self.meta['timing_s']['peers'] = round(time.time() - t0, 1)
        self.save()


def _scaled(Q, k):
    """Tile sizes times k (SUNTURN_RENDER_SCALE); the game frames (1920x1080, 1:1) and silhouettes keep theirs."""
    if abs(k - 1.0) < 1e-6:
        return dict(Q)
    out = dict(Q)
    r = lambda v: int(round(v * k / 2) * 2)
    for key in ('turn_px', 'pose_px'):
        out[key] = r(Q[key])
    for key in ('face_px', 'portrait_px', 'detail_px', 'hand_px', 'crop_px', 'key_px'):
        out[key] = (r(Q[key][0]), r(Q[key][1]))
    return out


def _rot(p, yaw_deg):
    import numpy as np
    r = math.radians(yaw_deg)
    c, s = math.cos(r), math.sin(r)
    p = np.asarray(p, dtype=float)
    return np.array([c * p[0] - s * p[1], s * p[0] + c * p[1], p[2]])


def bpy_objects():
    import bpy
    return list(bpy.data.objects)


def bpy_remove(objs):
    import bpy
    for o in objs:
        try:
            bpy.data.objects.remove(o, do_unlink=True)
        except ReferenceError:
            pass


def bpy_exposure(v):
    import bpy
    bpy.context.scene.view_settings.exposure = v


def measure_frame(path, rec):
    """OKLab L of the displayed frame: mean, darkest 5 %, brightest 2 % (ART_DIRECTION 5.4)."""
    import numpy as np
    from PIL import Image
    a = np.asarray(Image.open(path).convert('RGB'), dtype=np.float64) / 255.0
    lab = common.linear_to_oklab(common.srgb_to_linear(a.reshape(-1, 3)))
    L = lab[:, 0]
    C = np.hypot(lab[:, 1], lab[:, 2])
    rec['oklab_L'] = {'mean': round(float(L.mean()), 3), 'p5': round(float(np.percentile(L, 5)), 3),
                      'p98': round(float(np.percentile(L, 98)), 3)}
    rec['chroma_p95'] = round(float(np.percentile(C, 95)), 3)


# ---------------------------------------------------------------------------------------------
# round 2: numbers that go with the pictures
# ---------------------------------------------------------------------------------------------

def sil_difference(bare_png, with_png):
    """What her two shapes add to a side silhouette (facing screen right, both images' feet on the
    bottom row and their fronts on the right edge): the pixels added, and how far the outline moves
    back at its farthest (the braid loop behind the nape)."""
    import numpy as np
    from PIL import Image
    with Image.open(bare_png) as im:
        a = np.asarray(im.split()[-1]) > 127
    with Image.open(with_png) as im:
        b = np.asarray(im.split()[-1]) > 127
    H, W = max(a.shape[0], b.shape[0]), max(a.shape[1], b.shape[1])

    def pad(m):
        out = np.zeros((H, W), dtype=bool)
        out[H - m.shape[0]:, W - m.shape[1]:] = m
        return out
    a, b = pad(a), pad(b)
    added = b & ~a
    behind = 0
    rows = np.flatnonzero(added.any(1))
    for r in rows:
        xa = np.flatnonzero(a[r])
        xb = np.flatnonzero(b[r])
        if len(xa) and len(xb):
            behind = max(behind, int(xa[0] - xb[0]))
        elif len(xb):
            behind = max(behind, int(len(xb)))
    return {'added_px': int(added.sum()), 'behind_px': int(behind),
            'rows_px': [int(H - rows.max() - 1), int(H - rows.min() - 1)] if len(rows) else None}


def finger_report(F):
    """Gate 4 in numbers, measured on the figure as it stands in the spread-hand pose (yaw 0):
    per hand, how many of the four gaps show (the three between the four fingers, seen from the back of
    the hand, and the thumb-index gap), and how far the other fingers' skin moves when one finger alone
    is bent (the drag of fused weights)."""
    import numpy as np
    from PIL import Image, ImageDraw
    from scipy.spatial import cKDTree
    from . import pose as posemod, stage
    names, W = stage.weight_table(F)
    tri = stage.triangles(F)
    k = F.height / 1.66
    base = stage.world_points(F.meshes)
    out = {}
    for side in ('r', 'l'):
        ax = posemod.hand_axes(F, side)
        if ax is None:
            continue
        w, f, u, n = (np.array(v) for v in ax)

        def cols(prefixes):
            return [i for i, nm in enumerate(names) if nm.endswith('_' + side) and any(nm.startswith(p) for p in prefixes)]
        fing = {g: W[:, cols([g + '_0'])].sum(1) for g in posemod.FINGERS + ('thumb',)}
        hand_w = W[:, cols(['hand', 'index', 'middle', 'ring', 'pinky', 'thumb'])].sum(1)
        thumb_dom = fing['thumb'] >= 0.5
        tm = (hand_w[tri] >= 0.5).all(1) & ~thumb_dom[tri].any(1)
        rel = base - w
        X, Y = rel @ u, rel @ f
        used = np.unique(tri[tm])
        rec = {}
        if len(used) > 10:
            ppm = 2000.0
            x0, y0 = X[used].min() - 0.004, Y[used].min() - 0.004
            Wp, Hp = int((X[used].max() + 0.004 - x0) * ppm) + 1, int((Y[used].max() + 0.004 - y0) * ppm) + 1
            im = Image.new('1', (Wp, Hp), 0)
            dr = ImageDraw.Draw(im)
            for t in tri[tm]:
                dr.polygon([((X[i] - x0) * ppm, (Y[i] - y0) * ppm) for i in t], fill=1)
            mask = np.asarray(im, dtype=bool)
            # for each pair of neighbours: walk out along the two fingers and look for air between them
            ends = {}
            for g in posemod.FINGERS:
                k0 = posemod.head_world(F, '%s_01_%s' % (g, side)) - w
                t0 = posemod.fingertip(F, g, side) - w
                ends[g] = (np.array([k0 @ u, k0 @ f]), np.array([t0 @ u, t0 @ f]))
            fracs = [0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8]
            webs = []
            for ga, gb in zip(posemod.FINGERS[:-1], posemod.FINGERS[1:]):
                opened = []
                for fr in fracs:
                    pa = ends[ga][0] + fr * (ends[ga][1] - ends[ga][0])
                    pb = ends[gb][0] + fr * (ends[gb][1] - ends[gb][0])
                    n_s = max(8, int(np.linalg.norm(pb - pa) * ppm * 2))
                    xs = np.clip(((np.linspace(pa[0], pb[0], n_s) - x0) * ppm).astype(int), 0, Wp - 1)
                    ys = np.clip(((np.linspace(pa[1], pb[1], n_s) - y0) * ppm).astype(int), 0, Hp - 1)
                    air = ~mask[ys, xs]
                    run, best = 0, 0
                    for v in air:
                        run = run + 1 if v else 0
                        best = max(best, run)
                    opened.append(best >= 4)                    # at least 1 mm of air on the way across
                web = 1.0
                for i_ in range(len(fracs) - 1, -1, -1):        # from the tips inwards: where does the air stop?
                    if not opened[i_]:
                        break
                    web = fracs[i_] - 0.1
                webs.append(round(max(web, 0.0), 1))
            between = int(sum(1 for v in webs if v <= 0.5))     # a gap counts when the fingers are apart from mid-finger outwards
            t3 = np.flatnonzero(W[:, cols(['thumb_03'])].sum(1) >= 0.5)
            ix = np.flatnonzero(fing['index'] >= 0.5)
            d_ti = float(cKDTree(base[ix]).query(base[t3])[0].min()) if len(t3) and len(ix) else 0.0
            thumb_open = d_ti > 0.012 * k
            rec.update({'gaps_between_fingers': between, 'webbed_to': webs, 'thumb_index_gap_mm': round(d_ti * 1000, 1),
                        'gaps_open': between + int(thumb_open), 'of': 4})
        # one finger bends alone: how far do the others' vertices go with it?
        worst = (0.0, None, None)
        for g in posemod.FINGERS:
            others = np.zeros(len(base), dtype=bool)
            for o in posemod.FINGERS:
                if o != g:
                    others |= fing[o] >= 0.6
            if not others.any():
                continue
            posemod.set_fingers(F, {side: {'spread': [-12, -4, 4, 12], 'thumb': {'spread': 25}, 'curl': {g: [60, 60, 30]}}})
            moved = np.linalg.norm(stage.world_points(F.meshes)[others] - base[others], axis=1)
            p95 = float(np.percentile(moved, 95))
            if p95 > worst[0]:
                worst = (p95, g, None)
        posemod.set_fingers(F, {side: {'spread': [-12, -4, 4, 12], 'thumb': {'spread': 25}}})
        rec['drag_mm'] = round(worst[0] * 1000, 1)
        rec['drag_worst_finger'] = worst[1]
        rec['bends_alone'] = bool(worst[0] <= 0.002 * k)
        out[side] = rec
        stage.log('hands, %s: %s of 4 gaps open in the spread hand (fingers webbed to %s of their length; thumb to index %s mm); '
                  'bending one finger moves the others by %.1f mm (worst: %s)' % (
                      'right' if side == 'r' else 'left', rec.get('gaps_open', '?'), rec.get('webbed_to', '?'),
                      rec.get('thumb_index_gap_mm', '?'), rec['drag_mm'], rec['drag_worst_finger']))
    return out


def section_numbers(S):
    """Read a horizontal section: the solid area, the air inside its outline, the thick cores that are
    left when 12 mm is taken off every surface (legs: compact cores), the cloth outside them, the air
    straight behind each leg; and the verdict in one line (Turkish and English)."""
    import numpy as np
    from PIL import Image, ImageDraw
    from scipy import ndimage
    from scipy.spatial import ConvexHull
    from . import stage
    loops = stage.section_loops(S['seg'])
    closed = [c for c in loops if c['closed'] and c['area_cm2'] >= 1.0]
    rec = {'loops_closed': len([c for c in closed if c['area_cm2'] >= 15.0]),
           'open_chains': len([c for c in loops if not c['closed'] and c['length_m'] > 0.02])}
    if not closed:
        rec.update({'verdict_tr': 'kesit okunamadı (kapalı çevre yok)', 'verdict_en': 'the section could not be read (no closed outline)',
                    'legs': 0, 'gate_two_legs_and_gap': False})
        return rec
    allp = np.concatenate([c['pts'] for c in closed])
    x0, y0 = allp.min(0) - 0.02
    x1, y1 = allp.max(0) + 0.02
    ppm = 1000.0
    Wp, Hp = int((x1 - x0) * ppm) + 1, int((y1 - y0) * ppm) + 1
    mask = np.zeros((Hp, Wp), dtype=bool)
    for c in closed:
        im = Image.new('1', (Wp, Hp), 0)
        ImageDraw.Draw(im).polygon([((x - x0) * ppm, (y1 - y) * ppm) for x, y in c['pts']], fill=1)
        mask ^= np.asarray(im, dtype=bool)
    solid = float(mask.sum()) / ppm ** 2 * 1e4
    hull = float(ConvexHull(allp).volume) * 1e4

    def cores(r):
        """Compact thick cores left when r mm is taken off every surface, each grown back to its lobe."""
        yy, xx = np.mgrid[-r:r + 1, -r:r + 1]
        disk = (xx * xx + yy * yy) <= r * r
        lab, n = ndimage.label(ndimage.binary_erosion(mask, structure=disk))
        found, grown = [], np.zeros_like(mask)
        for i in range(1, n + 1):
            m = lab == i
            ys, xs = np.nonzero(m)
            bw, bh = xs.max() - xs.min() + 1, ys.max() - ys.min() + 1
            compact = (m.sum() / float(bw * bh)) >= 0.55 and max(bw, bh) / float(min(bw, bh)) <= 1.9
            if float(m.sum()) / ppm ** 2 * 1e4 >= (25.0 if r <= 12 else 12.0) and compact:
                full = ndimage.binary_dilation(m, structure=disk) & mask
                found.append({'area_cm2': round(float(full.sum()) / ppm ** 2 * 1e4, 1),
                              'centre_m': [round(x0 + xs.mean() / ppm, 3), round(y1 - ys.mean() / ppm, 3)], '_m': m})
                grown |= full
        return found, grown

    # legs under a thin coat come apart at 12 mm; legs joined by a thick band of coat need more taken off
    legs, grown, used = [], np.zeros_like(mask), 12
    for r in (12, 25, 35):
        f, g = cores(r)
        if r == 12 or len(f) >= 2:
            legs, grown, used = f, g, r
        if len(f) >= 2:
            break
    cloth = float((mask & ~grown).sum()) / ppm ** 2 * 1e4 if legs else 0.0
    gaps = []
    for lg in legs:                                             # straight back from each leg: air, then cloth?
        ys, xs = np.nonzero(lg['_m'])
        cx = int(round(xs.mean()))
        col = mask[:, cx]
        rr = int(ys.min())
        while rr >= 0 and col[rr]:
            rr -= 1
        air = 0
        while rr >= 0 and not col[rr]:
            rr -= 1
            air += 1
        gaps.append(round(air / ppm * 100, 1) if rr >= 0 else None)   # None: nothing behind the leg at all
    for lg in legs:
        lg.pop('_m')
    sheet = float(sum(c['length_m'] for c in loops if not c['closed']))
    rec.update({'solid_cm2': round(solid, 1), 'outline_hull_cm2': round(hull, 1), 'air_share_in_outline': round(1.0 - solid / max(hull, 1e-6), 3),
                'legs': len(legs), 'leg_cores': legs, 'cores_found_after_mm': used, 'cloth_outside_legs_cm2': round(cloth, 1),
                'air_behind_legs_cm': gaps, 'open_sheet_m': round(sheet, 2)})
    air_ok = [g for g in gaps if g is not None and g >= 0.5]
    if len(legs) >= 2 and cloth < 15.0 and sheet >= 0.30:
        tr = 'iki bacak ve kalınlıksız, tek katlı bir palto yüzeyi: boşluğu gözle bakın'
        en = 'two legs and a coat that is a single sheet with no thickness: judge the gap by eye'
        ok = False
    elif len(legs) >= 2 and cloth >= 15.0 and rec['loops_closed'] >= 3 and len(air_ok) >= 2:
        tr = 'iki bacak ve ayrı bir palto kabuğu; arkada %s cm hava' % ' / '.join(str(g).replace('.', ',') for g in gaps)
        en = 'two legs and a separate coat shell; %s cm of air behind them' % ' / '.join(str(g) for g in gaps)
        ok = True
    elif len(legs) >= 2 and cloth >= 15.0:
        if air_ok:
            tr = 'iki bacak seçiliyor, ama palto bacaklara kaynak (tek yüzey); arkada hava: %s cm' % ' / '.join('yok' if g is None else str(g).replace('.', ',') for g in gaps)
            en = 'two legs can be told, but the coat is welded to them (one surface); air behind: %s cm' % ' / '.join('none' if g is None else str(g) for g in gaps)
        else:
            tr = 'iki bacak seçiliyor, ama palto bacaklara kaynak (tek yüzey); bacakların arkasında hava yok'
            en = 'two legs can be told, but the coat is welded to them (one surface); no air behind the legs'
        ok = False
    elif len(legs) >= 2:
        tr = 'iki bacak; bu yükseklikte palto yok'
        en = 'two legs; no coat at this height'
        ok = False
    elif len(legs) == 1 or solid > 0:
        tr = 'tek kaynaşmış kütle: paltonun içinde ayrı bacak yok'
        en = 'one welded mass: no separate legs inside the coat'
        ok = False
    else:
        tr, en, ok = 'kesit okunamadı', 'the section could not be read', False
    rec.update({'verdict_tr': tr, 'verdict_en': en, 'gate_two_legs_and_gap': ok,
                'method': 'closed cut lines filled even-odd at 1 mm; legs = compact cores left after 12 mm (or, if they do not come apart, 25 or 35 mm) is taken off every surface'})
    return rec


def draw_section(S, rec, path, has_weights=True, ppm=700.0, height=360):
    """The section seen from above, her front at the bottom: the solid a pale fill on mid-grey (air stays
    grey), the cut lines coloured by leg weight (black 0, red 0.5, yellow 1), a 10 cm bar, the verdict."""
    import numpy as np
    from PIL import Image, ImageDraw
    from . import stage
    from .compose import _f, tr_num
    seg = S['seg']
    if not len(seg):
        im = Image.new('RGB', (360, height), (128, 128, 128))
        ImageDraw.Draw(im).text((180, height / 2), 'kesit yok', font=_f('serif', 20), fill=(30, 30, 30), anchor='mm')
        im.save(path, quality=92, subsampling=0)
        return path
    pts = seg.reshape(-1, 2)
    x0, x1 = float(pts[:, 0].min()), float(pts[:, 0].max())
    y0, y1 = float(pts[:, 1].min()), float(pts[:, 1].max())
    draw_h = height - 64
    ppm = min(ppm, (draw_h - 24) / max(y1 - y0, 1e-3))
    Wp = max(int((x1 - x0) * ppm) + 60, 330)
    ox = Wp / 2 - (x0 + x1) / 2 * ppm
    oy = 34 + (draw_h - (y1 - y0) * ppm) / 2 + y1 * ppm

    def px(p):
        return (ox + p[0] * ppm, oy - p[1] * ppm)
    im = Image.new('RGB', (Wp, height), (128, 128, 128))
    d = ImageDraw.Draw(im)
    fill = np.zeros((height, Wp), dtype=bool)
    for c in stage.section_loops(seg):
        if c['closed'] and c['area_cm2'] >= 1.0:
            m = Image.new('1', (Wp, height), 0)
            ImageDraw.Draw(m).polygon([px(p) for p in c['pts']], fill=1)
            fill ^= np.asarray(m, dtype=bool)
    arr = np.asarray(im).copy()
    arr[fill] = (170, 164, 154)
    im = Image.fromarray(arr)
    d = ImageDraw.Draw(im)
    for (p, q), w in zip(seg, S['w']):
        c = float(np.mean(w))
        col = (int(255 * min(1.0, c * 2)), int(230 * max(0.0, c * 2 - 1)), 12) if has_weights else (28, 28, 28)
        d.line([px(p), px(q)], fill=col, width=2)
    ink = (26, 26, 26)
    d.text((8, 6), 'Uyluk ortası kesiti, yukarıdan · z = %s m' % tr_num(S['z'], 2), font=_f('serif', 17), fill=ink)
    d.text((Wp / 2, 30), 'arka', font=_f('serif_italic', 15), fill=ink, anchor='ma')
    d.text((Wp / 2, height - 46), 'ön', font=_f('serif_italic', 15), fill=ink, anchor='ms')
    bx = Wp - 14 - 0.10 * ppm
    d.line([(bx, height - 52), (bx + 0.10 * ppm, height - 52)], fill=ink, width=2)
    d.text((bx + 0.05 * ppm, height - 56), '10 cm', font=_f('serif', 13), fill=ink, anchor='ms')
    words, lines, cur = rec.get('verdict_tr', '').split(), [], ''
    for w_ in words:
        t = (cur + ' ' + w_).strip()
        if d.textlength(t, font=_f('serif', 15)) > Wp - 16 and cur:
            lines.append(cur)
            cur = w_
        else:
            cur = t
    lines.append(cur)
    for i, ln in enumerate(lines[:2]):
        d.text((8, height - 40 + i * 18), ln, font=_f('serif', 15), fill=ink)
    im.save(path, quality=92, subsampling=0)
    return path


def measure_wall(path, rec, centre_px, fig_px):
    """The wall beside her and the coat on her, as OKLab L in the displayed frame: a patch of plain
    wall behind her back (0.9 to 2.2 figure heights to the left, at chest height) and a small patch on
    her trunk. The mid-value wall is one whose patch reads L 0.45-0.60 by day."""
    import numpy as np
    from PIL import Image
    with Image.open(path) as im:
        a = np.asarray(im.convert('RGB'), dtype=np.float64) / 255.0
    H, W = a.shape[:2]
    cx, cy, h = float(centre_px[0]), float(centre_px[1]), float(fig_px)

    def L_of(x0, x1, y0, y1):
        x0, x1 = int(max(0, min(W - 1, x0))), int(max(1, min(W, x1)))
        y0, y1 = int(max(0, min(H - 1, y0))), int(max(1, min(H, y1)))
        if x1 <= x0 or y1 <= y0:
            return None
        return float(common.linear_to_oklab(common.srgb_to_linear(a[y0:y1, x0:x1].reshape(-1, 3)))[:, 0].mean())
    wall = L_of(cx - 2.2 * h, cx - 0.9 * h, cy - 0.45 * h, cy + 0.05 * h)
    coat = L_of(cx - 0.035 * h, cx + 0.035 * h, cy - 0.22 * h, cy - 0.06 * h)
    rec['wall_L'] = round(wall, 3) if wall is not None else None
    rec['coat_L'] = round(coat, 3) if coat is not None else None
    if wall is not None and coat is not None:
        rec['wall_minus_coat_L'] = round(wall - coat, 3)


STANDIN_TR = {'scarf': 'atkı bandı', 'braid': 'örgü halkası', 'watch': 'hemşire saati', 'lighter': 'çakmak', 'pole': '1,80 m sırık'}


def cover_caption(out, meta):
    """The board's layout (compose.py) carries round 1's caption under the key image (90 mm, f/1.6, the
    match and the lantern's candle). When key.jpg is round 2's cover, write its own caption there: the
    place is found from the layout's numbers and checked against the picture itself before a pixel is
    changed. Returns a line for the log, or None when there is nothing to do."""
    k = meta.get('key') or {}
    if 'camera' not in k:                                   # a round-1 key frame: the caption is true
        return None
    try:
        import numpy as np
        from PIL import Image, ImageDraw
        from . import compose
        W, M = compose.W, compose.M
        yA, hA = 236, 720                                   # compose.board: row A
        kw = int(hA * 16 / 9)
        kx = W - M - kw
        p1 = os.path.join(out, 'board.jpg')
        with Image.open(p1) as im:
            b = im.convert('RGB')
        with Image.open(os.path.join(out, 'key.jpg')) as im:
            key = im.convert('RGB')
        sc = min(kw / key.width, hA / key.height, 1.0)
        ks = key.resize((max(1, int(round(key.width * sc))), max(1, int(round(key.height * sc)))), Image.LANCZOS) if sc < 1 else key
        if b.size != (compose.W, compose.H) or kx + ks.width > b.width:
            return 'board caption: the layout is not the one this tool knows; the caption under the cover still describes round 1\'s frame'
        diff = np.abs(np.asarray(b.crop((kx, yA, kx + ks.width, yA + ks.height)), dtype=np.int16) - np.asarray(ks, dtype=np.int16)).mean()
        if diff > 8.0:
            return 'board caption: the cover is not where this tool expects it; the caption under it still describes round 1\'s frame'
        cam, lt = k['camera'], k.get('light', {})
        d = ImageDraw.Draw(b)
        d.rectangle([kx, yA + hA + 4, W - M, yA + hA + 72], fill=compose.BG)
        names = [STANDIN_TR.get(n, n) for n in k.get('standins_built', k.get('standins', []))]
        d.text((kx, yA + hA + 10), 'Kapak — kibritle Lokum’un fenerini yakarken', font=compose._f('serif', 26), fill=compose.INK)
        d.text((kx, yA + hA + 42), 'gece; %s mm, f/%s, alçak kamera (%s m); tek sıcak ışık: kibritin alevi%s' % (
            compose.tr_num(cam.get('lens_mm', 0), 0), compose.tr_num(cam.get('fstop', 0), 1), compose.tr_num(cam.get('height_m', 0), 2),
            ('; yer tutucular: ' + ', '.join(names)) if names else ''), font=compose._f('serif_italic', 21), fill=compose.INK3)
        b.save(p1, quality=92, subsampling=0)
        b.resize((1920, 1080), Image.LANCZOS).save(os.path.join(out, 'board_1920.jpg'), quality=92, subsampling=0)
        return 'board caption: the line under the cover rewritten for round 2\'s frame'
    except Exception as e:
        return 'board caption: could not be rewritten (%s: %s); it still describes round 1\'s frame' % (type(e).__name__, e)


GATE_ROWS = ['key', 'keyface', 'night1', 'noon1', 'midwall1', 'hands', 'weights', 'section', 'sil']


def gate_sheet(out, meta):
    """<out>/gates.jpg: the parts round 2's gates are read from, one model, at their own size (the 1:1
    frames unscaled, the cover and its close frame, both hands with their numbers, the skirt weights and the
    section, the silhouettes without and with her two shapes). Made by the comparison's own code."""
    try:
        from . import compare
        path = os.path.join(out, 'gates.jpg')
        compare.build([os.path.basename(os.path.normpath(out))], path, title='%s — 2. tur kapılarının okunduğu parçalar' % meta.get('id', ''),
                      root=os.path.dirname(os.path.normpath(out)), row_keys=GATE_ROWS)
        return path
    except (Exception, SystemExit) as e:
        print('gate sheet: not made (%s: %s)' % (type(e).__name__, e))
        return None


def build_parser():
    ap = argparse.ArgumentParser(prog='character.board', description=__doc__.split('\n')[0])
    ap.add_argument('subject', help='a folder with model.glb (and rigged.glb), or a .glb')
    ap.add_argument('--id', required=True)
    ap.add_argument('--rig', help='the rigged .glb (default: <folder>/rigged.glb when present)')
    ap.add_argument('--no-rig', action='store_true', help='ignore a rigged.glb in the folder')
    ap.add_argument('--height', type=float, default=1.66, help='real height in metres (crown to sole as modelled)')
    ap.add_argument('--title', help='the title line (default: the id)')
    ap.add_argument('--idea', help="the variant's one-line idea (default: from lale_round1.json when the id matches)")
    ap.add_argument('--out', help='output folder (default previews/character/<id>/)')
    ap.add_argument('--front-yaw', type=float, default=None, help='override: the front as a yaw in the file (deg, 0 = +X)')
    ap.add_argument('--poses', default=None, help='pose folder (default pipeline/character/poses)')
    ap.add_argument('--draft', action='store_true', help='small sizes, few samples (development)')
    ap.add_argument('--standins', default='braid,lighter,pole',
                    help='stand-ins in the cover: any of scarf,braid,watch,lighter,pole; "" for none. The fob watch is added '
                         'to any non-empty list unless it says nowatch')
    ap.add_argument('--world-standins', default='scarf,braid',
                    help='her two shapes in the game-camera frames, the silhouettes and the poses: scarf,braid (default both); "" for none')
    ap.add_argument('--hours', default=','.join(HOURS),
                    help='which frames of the world to render: night, morning, noon, midwall (noon light, a mid-value wall)')
    ap.add_argument('--old-key', action='store_true', help="also render round 1's key frame as key_r1.jpg, for comparison")
    ap.add_argument('--only', default='turn,face,detail,palette,weights,pose,sil,world,key,peers',
                    help='parts to render; "detail" includes both hands, "weights" includes the mid-thigh section')
    ap.add_argument('--compose-only', action='store_true')
    return ap


def parse_args(argv=None, ap=None):
    """The command line as the board understands it. The fob watch belongs to the cover: it joins any
    non-empty --standins list unless the list says nowatch."""
    a = (ap or build_parser()).parse_args(argv)
    sti = [x for x in (a.standins or '').split(',') if x]
    if sti and 'watch' not in sti and 'nowatch' not in sti:
        sti.append('watch')
    a.standins = ','.join(x for x in sti if x != 'nowatch')
    return a


def main(argv=None):
    ap = build_parser()
    a = parse_args(argv, ap)
    glb, rig = common.resolve_subject(a.subject)
    if a.rig:
        rig = a.rig
    if a.no_rig:
        rig = None
    if glb is None and rig is None:
        ap.error('no model.glb / rigged.glb in %s' % a.subject)
    B = Board.__new__(Board)
    B._glb, B._rig = glb or rig, rig
    Board.__init__(B, a)
    v = common.round1_variant(a.id)
    B.meta['title'] = a.title or (('%s — %s' % (a.id, v['name_tr'])) if v else a.id)
    B.meta['idea'] = a.idea or (v['idea'] if v else '')
    only = set(a.only.split(','))
    t0 = time.time()
    if not a.compose_only:
        from . import stage
        stage.LOG.clear()
        if only & {'turn', 'face', 'detail', 'palette', 'weights', 'pose', 'sil'}:
            B.phase_atelier(only)
        if 'peers' in only:
            B.phase_peers()
        if 'world' in only:
            B.phase_world()
        if 'key' in only and rig:
            B.phase_key()
        B.meta['log'] = list(stage.LOG)
        B.meta['timing_s']['render_total'] = round(time.time() - t0, 1)
        B.save()
    from . import compose
    t1 = time.time()
    paths = compose.board(B.out, B.meta)
    note = cover_caption(B.out, B.meta)
    if note:
        B.meta.setdefault('log', []).append(note)
    gates = gate_sheet(B.out, B.meta)
    if gates:
        paths = list(paths) + [gates]
    B.meta['timing_s']['compose'] = round(time.time() - t1, 1)
    B.save()
    print('board:', *paths, sep='\n  ')
    print('time: %.1f min' % ((time.time() - t0) / 60.0))
    return 0


if __name__ == '__main__':
    sys.exit(main())
