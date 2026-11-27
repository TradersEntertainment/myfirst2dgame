"""charboard: one generated character -> one presentation board.

    cd pipeline
    /opt/sunturn/venv/bin/python -m character.board <folder-or-glb> --id <id> [--rig <rigged.glb>]
        [--height 1.66] [--title "..."] [--idea "..."] [--out previews/character/<id>/] [--front-yaw DEG]
        [--draft] [--only turn,face,detail,palette,pose,world,sil,key] [--compose-only]

Renders every part with Cycles (CPU, 2 threads, denoised) into <out>/parts/, writes <out>/parts/parts.json
(measurements, the front and how sure it is, timings, the log) and composes <out>/board.jpg (3840x2160),
<out>/board_1920.jpg and, with a rig, <out>/key.jpg (the key image, 1920x1080).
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
    'detail_px': (480, 480), 'detail_spp': 16,
    'world_px': (1920, 1080), 'world_spp': {'night': 8, 'morning': 4, 'noon': 4},
    'crop_px': (720, 720), 'crop_spp': {'night': 16, 'morning': 8, 'noon': 8},
    'pose_px': 520, 'pose_spp': 8,
    'key_px': (1920, 1080), 'key_spp': 20,
}
Q_DRAFT = {
    'turn_px': 420, 'turn_spp': 12,
    'face_px': (300, 360), 'face_spp': 12, 'portrait_px': (400, 400), 'portrait_spp': 24,
    'detail_px': (280, 280), 'detail_spp': 12,
    'world_px': (1920, 1080), 'world_spp': {'night': 12, 'morning': 8, 'noon': 8},
    'crop_px': (450, 450), 'crop_spp': {'night': 24, 'morning': 12, 'noon': 12},
    'pose_px': 300, 'pose_spp': 8,
    'key_px': (960, 540), 'key_spp': 32,
}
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
            hand = np.array(L['hand_r'][0])
            neck = np.array(L['neck'][0])
            head = np.array(L['head'][0])
            spec = [
                ('eller', 'eller (sağ el)', hand, 20, 0.30, 4, L['hand_r'][1]),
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
                              'file': lit, 'sil': sil, 'view_yaw': vyaw, 'log': log, 'seconds': round(time.time() - t, 1)})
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
            stage.set_yaw(F, 90)
            self.meta['sil_standing'] = {'file': self.silhouette(F, cam, 'sil_standing', hide=[sweep]), 'pose': stand or 'as delivered'}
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
        stage.set_yaw(F, WORLD_YAW)
        import bpy
        bpy.context.scene.cycles.adaptive_threshold = 0.05
        stage.build_street()
        # Lokum at her feet, a little ahead of her and on the camera side, walking her way
        pair, flame, _ = stage.tortoise_with_lantern(loc=(0.30, -0.34, 0.0), yaw_deg=-25.0, lit=True, flame_w=20.0)
        cam = stage.camera('game')
        stage.game_camera(cam, x_follow=FOLLOW_X)
        full = Q['world_px']
        centre_w = (0.12, -0.1, 0.80 * F.height / 1.66)
        centre = stage.project(cam, centre_w, full)
        out = dict(self.meta.get('world', {}))
        for hour in [h for h in ('night', 'morning', 'noon') if h in self.a.hours.split(',')]:
            for o in [o for o in bpy_objects() if o.type == 'LIGHT' and o.name.split('.')[0] in ('moon', 'sun')]:
                bpy_remove([o])
            for o in [o for o in bpy_objects() if o.name.startswith('rim_sky_world')]:
                bpy_remove([o])
            info = stage.light_hour(hour)
            if hour == 'night':
                # the night sky's rim on her back edge (between her and the wall, above): what separates a
                # dark coat from a dark street by night (LOOK_FRAME: Lale rimmed, ΔL >= 0.12)
                rim = stage.area_light('rim_sky_world', (-0.7, 0.85, 2.5), (0.0, 0.0, 1.2), 0.5,
                                       common.hex_to_linear('#8FA3C8'), 45.0, size_y=1.5)
                stage.link_light(rim, list(F.meshes))           # it lights her only, never the wall
            stage.game_camera(cam, x_follow=FOLLOW_X)
            png = stage.render(self.tmp_png('world_%s_full' % hour), full, Q['world_spp'][hour], exposure=info['exposure'])
            fj = os.path.basename(_save_jpg(png, self.part('world_%s_full.jpg' % hour), q=94))
            fig_px = stage.project(cam, (0.0, 0.0, F.height), full)[1], stage.project(cam, (0.0, 0.0, 0.0), full)[1]
            stage.game_crop(cam, centre_w, CROP_FACTOR, Q['crop_px'])
            png = stage.render(self.tmp_png('world_%s_3x' % hour), Q['crop_px'], Q['crop_spp'][hour], exposure=info['exposure'])
            cj = os.path.basename(_save_jpg(png, self.part('world_%s_3x.jpg' % hour)))
            out[hour] = {'full': fj, 'crop': cj, 'figure_px_tall': round(fig_px[1] - fig_px[0], 1), 'crop_centre_px': [round(c, 1) for c in centre]}
            measure_frame(self.part('world_%s_full.jpg' % hour), out[hour])
        out['camera'] = dict(stage.GAME_CAM, follow_x=FOLLOW_X, note='ART_DIRECTION 6.1: 21 m, height 2.6 m, look 1.9 m, vertical FOV 24.7 deg; the figure ~18 % of the frame')
        out['tortoise_flame'] = [round(float(v), 3) for v in flame]
        self.meta['world'] = out
        self.meta['timing_s']['world'] = round(time.time() - t0, 1)
        self.save()

    # -----------------------------------------------------------------------------------------
    def phase_key(self):
        from . import key, pose as posemod, stage
        t0 = time.time()
        F = self.load()
        if F.arm is None:
            return
        ps = [p for p in posemod.load_all(self.a.poses) if p['id'] == key.KEY_POSE]
        if not ps:
            return
        log = []
        png = self.tmp_png('key')
        sti = tuple(x for x in (self.a.standins or '').split(',') if x)
        r = key.render_key(F, ps[0], png, res=self.Q['key_px'], samples=self.Q['key_spp'], log=log, standins=sti)
        _save_jpg(png, os.path.join(self.out, 'key.jpg'), q=94)
        self.meta['key'] = {'file': 'key.jpg', 'log': log, 'flame_px': r['flame_px'], 'head_px': r['head_px'],
                            'standins': list(sti)}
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
    for key in ('face_px', 'portrait_px', 'detail_px', 'crop_px', 'key_px'):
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


def main(argv=None):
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
                    help='stand-ins in the key image (ROUND1_PROTOCOL 1): any of scarf,braid,lighter,pole; "" for none')
    ap.add_argument('--hours', default='night,morning,noon', help='which hours of the world to render')
    ap.add_argument('--only', default='turn,face,detail,palette,weights,pose,sil,world,key,peers')
    ap.add_argument('--compose-only', action='store_true')
    a = ap.parse_args(argv)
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
    B.meta['timing_s']['compose'] = round(time.time() - t1, 1)
    B.save()
    print('board:', *paths, sep='\n  ')
    print('time: %.1f min' % ((time.time() - t0) / 60.0))
    return 0


if __name__ == '__main__':
    sys.exit(main())
