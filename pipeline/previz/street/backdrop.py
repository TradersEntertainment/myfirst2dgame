"""The street behind the playable strip: the round-3 dusk, long, straight-on, cut into cards
(brief docs/handoff/briefs/street_backdrop_for_the_lab.md). From pipeline/:

    python -m previz.street.backdrop --part front_l   (then front_r, band, far: ONE render at a time)
    python -m previz.street.backdrop --assemble        (grade, tiles, backdrop.json, onizleme, pencere_*)
    python -m previz.street.backdrop --test            (all four parts small in one process, then assemble)

Game x = scene x + OFFSET (his lantern at scene -3.55 -> game 54). render.py and post.py are not changed: the
long street is made by patching layout.PIECES and r3.lane in memory before render.build_scene('gurup'), and by
deleting / adding objects after it.
"""
import argparse
import json
import math
import os
import random
import sys
import time

import numpy as np

from . import common as C

OFFSET = 57.5                 # game x - scene x
GX = (16.0, 92.0)             # game x covered
SX = (GX[0] - OFFSET, GX[1] - OFFSET)
Y_TOP = 12.0
Y_BAND = 3.5                  # the card goes down to y = -3.5 (brief: -3)
TILT = 30.0                   # the band camera's look down (deg)
FRONT_ZMAX = 12.0             # objects nearer than this belong to the front layer
FAR = dict(x=-5.2, y=2.9, tx=0.5, ty=(-0.25, 0.45), depth=200.0)   # far camera (scene) and its card depth
GAME_CAM = dict(y=1.9, dist=21.0, vtan=math.tan(math.radians(24.7) / 2))
SEAMS_GAME = (37.5, 69.75)    # tile cuts between houses (scene -20.0 | 12.25)
OUT = os.path.join(C.PIPE, '..', 'previews', 'street', 'backdrop')
EXR = os.path.join(C.CACHE, 'exr', 'backdrop')
OVL = 64                      # px of overlap between the two front halves

# the long street (scene x; front plane z 2.5). name, piece, pos, yaw, scale
EXTRA = [
    ('bd_A', 'v2_house_front', (-17.05, 0.0, 2.5), 0, 1.0),
    ('bd_B', 'env_garden_gate', (-23.0, 0.0, 2.6), 0, 1.0),
    ('bd_B_cyp', 'env_cypress', (-21.6, 0.0, 7.6), 30, 0.78),
    ('bd_C', 'env_house_stone', (-30.3, 0.0, 2.5), 0, 1.0),
    ('bd_D', 'env_house_plaster_stair', (-38.6, 0.0, 2.5), 0, (-1.0, 1.0, 1.0)),
    ('bd_E', 'env_house_plaster_stair', (16.32, 0.0, 2.5), 0, (1.0, 1.0, 0.96)),
    ('bd_F', 'env_house_stone', (24.6, 0.0, 2.5), 0, (-0.98, 1.0, 0.94)),
    ('bd_G', 'env_garden_gate', (31.8, 0.0, 2.6), 0, (-1.0, 1.0, 1.0)),
    ('bd_G_tree', 'v2_plane_tree', (31.2, 0.0, 6.6), 160, 0.92),
    # second-terrace houses (z 10.6-11, on the 3.1 m terrace): roofs over the gardens and the low neighbour
    ('bd_T1', 'v2_house_front', (-23.6, 3.1, 10.6), 0, 0.85),
    ('bd_T2', 'env_house_stone', (11.4, 3.1, 10.9), 0, (0.75, 0.75, 0.72)),
    ('bd_T3', 'env_house_plaster_stair', (33.4, 3.1, 10.8), 0, (-0.8, 0.8, 0.8)),
    ('bd_pots1', 'v2_flower_pots', (-15.2, 0.12, 2.2), 0, 1.0),
    ('bd_pots2', 'sat_pots', (-27.4, 0.12, 2.25), 0, 1.0),
    ('bd_pots3', 'v2_flower_pots', (13.6, 0.12, 2.2), 180, 0.9),
    ('bd_pots4', 'sat_pots', (21.4, 0.12, 2.25), 0, 1.0),
]
LIT_HOUSES = ('bd_C', 'bd_E', 'bd_T1')
GROUND = ('cobbles', 'cobbles_pave', 'lane_bed', 'kerb', 'pavement', 'doorstep', 'leaves', 'bd_kerb', 'bd_pave')


def g2s(x):
    return x - OFFSET


# ------------------------------------------------------------------------------------------------
def build(samples):
    import bpy
    from . import render as RD
    from . import layout as L
    from . import r3 as R3
    from . import build as B

    def lane_wide(light):
        mode = 'wet' if light == 'gurup' else 'dew'
        sm = R3.mat_stones('stones_' + mode, mode)
        bed = R3.mat_bed('bed_' + mode, mode)
        B.quad('lane_bed', [(-48, 0.0, -14), (40, 0.0, -14), (40, 0.0, 9.0), (-48, 0.0, 9.0)], bed)
        a = R3.cobbles('cobbles', (SX[0] - 1.5, SX[1] + 1.5), (-5.0, 1.5), 0.0, sm, seed=31, gutter=(1.12, 1.5))
        b = R3.cobbles('cobbles_pave', (SX[0] - 1.0, SX[1] + 1.0), (1.76, 2.62), 0.09, sm, seed=32,
                       size=(0.07, 0.12), sunk=0.04, arc=0.0)
        return a, b
    R3.lane = lane_wide
    args = argparse.Namespace(samples=samples, size=640)
    sc = RD.build_scene('gurup', args)
    Lx = RD.LIGHTS['gurup']
    # ---- what may not stand in the picture: the stair-foot lamp, the bollard, the wall bell, the mercury pole
    # in front of the house line (and its wires)
    for o in list(bpy.data.objects):
        n = o.name
        if n in ('lamp', 'lamp_panes', 'lamp_flame', 'lamp_light', 'bollard', 'bell') or n.startswith('merc'):
            bpy.data.objects.remove(o)
    # ---- the long street
    PH = {k: v['bbox_after_m'][2] for k, v in C.load_pieces().items()}
    obs = {}
    for name, pid, pos, yaw, scale in EXTRA:
        obs[name] = B.piece(pid, name, pos, yaw, scale, unique=name in LIT_HOUSES)
    bpy.context.view_layer.update()
    for k, n in enumerate(LIT_HOUSES):
        B.far_windows(obs[n], 'bdwin_%s' % n, seed=40 + k, share=0.3, cell=1.4)
    # the street's floor, kerb, pavement and terrace wall to the left end (round 3 built them to x -40)
    kerb_m = bpy.data.materials['kerb']
    kr = random.Random(23)
    x = SX[0] - 4.0
    while x < -40.0:
        ln = kr.uniform(0.45, 1.1)
        B.box('bd_kerb_%.1f' % x, (x + ln / 2, 0.05 + kr.uniform(-0.02, 0.02), 1.62 + kr.uniform(-0.03, 0.03)),
              (ln - 0.03, 0.1, 0.22), kerb_m, rot_deg=kr.uniform(-1.5, 1.5))
        x += ln
    B.box('bd_pave', (-44.0, 0.045, 2.1), (8.0, 0.09, 0.8), bpy.data.materials['bed_wet'])
    B.box('bd_terrace', (-44.0, 1.55, 8.4), (8.0, 3.1, 0.4), bpy.data.materials['terrace_plaster'])
    LV = dict(night=False)
    for xr in ((SX[0] - 1.0, -11.0), (11.0, SX[1] + 1.0)):
        B.leaves('leaves_g%d' % int(xr[0]), 160, xr, (1.0, 1.5), y=0.02, seed=int(abs(xr[0])) + 60, size=(0.08, 0.14), **LV)
        B.leaves('leaves_k%d' % int(xr[0]), 140, xr, (1.75, 2.45), y=0.135, seed=int(abs(xr[0])) + 61, size=(0.07, 0.13), **LV)
        B.leaves('leaves_l%d' % int(xr[0]), 50, xr, (-4.5, 1.0), y=0.05, seed=int(abs(xr[0])) + 62, size=(0.08, 0.15), **LV)
    # the town's one mercury lamp, now BEHIND the house line: over the right garden wall, its pale pool on the
    # plane tree and the wall's top
    R3.mercury_pole('merc_bd', (29.6, 0.0, 4.6), arm_y=5.4, arm_len=1.1, arm_dir=(0.0, -1.0),
                    watts=Lx['merc'][0], nits=Lx['merc'][1])
    bpy.context.view_layer.update()
    sc.cycles.samples = C.samples(samples)
    sc.render.use_border = False
    return sc


def classify(bpy):
    """front / far / ground for every visible object (S z = Blender y)."""
    from mathutils import Vector
    out = {}
    for o in bpy.context.scene.objects:
        if o.type not in ('MESH', 'CURVE'):
            continue
        n = o.name
        if n in ('hill', 'mountain', 'earth_shadow'):
            out[n] = 'far'
            continue
        if n.startswith(GROUND):
            out[n] = 'ground'
            continue
        zs = [(o.matrix_world @ Vector(c)).y for c in o.bound_box]
        out[n] = 'far' if min(zs) > FRONT_ZMAX else 'front'
    return out


def set_part(bpy, part, ppm, kinds):
    from mathutils import Vector
    from .build import S2B
    sc = bpy.context.scene
    show = {'front_l': ('front', 'ground'), 'front_r': ('front', 'ground'), 'front': ('front', 'ground'),
            'band': ('ground',), 'far': ('far',)}[part]
    for o in sc.objects:
        if o.name in kinds:
            o.visible_camera = kinds[o.name] in show
        elif o.type == 'LIGHT' and part == 'band':
            o.visible_camera = False               # the area spills are not shapes on the ground
            if o.data.type == 'AREA':
                o.visible_glossy = False           # nor sharp rectangles mirrored in the wet stones (previz cheats)
    cam = sc.camera
    cd = cam.data
    W = SX[1] - SX[0]
    cx = (SX[0] + SX[1]) / 2
    sc.render.use_border = False
    sc.render.use_crop_to_border = False
    cd.shift_x = cd.shift_y = 0.0
    cd.dof.use_dof = False
    if part.startswith('front'):
        cd.type = 'ORTHO'
        cd.sensor_fit = 'HORIZONTAL'
        cd.ortho_scale = W
        cam.location = S2B((cx, Y_TOP / 2, -40.0))
        cam.rotation_euler = (math.radians(90), 0, 0)
        cd.clip_start, cd.clip_end = 1.0, 80.0
        sc.render.resolution_x = int(round(W * ppm))
        sc.render.resolution_y = int(round(Y_TOP * ppm))
        if part != 'front':
            rx = sc.render.resolution_x
            half = rx // 2
            a, b = (0, half + OVL) if part == 'front_l' else (half - OVL, rx)
            sc.render.use_border = True
            sc.render.use_crop_to_border = True
            sc.render.border_min_x, sc.render.border_max_x = a / rx, b / rx
            sc.render.border_min_y, sc.render.border_max_y = 0.0, 1.0
    elif part == 'band':
        th = math.radians(TILT)
        u = Vector((0.0, math.cos(th), math.sin(th)))      # S (x, y, z)
        f = Vector((0.0, -math.sin(th), math.cos(th)))
        p0 = Vector((cx, 0.0, 2.5)) + u * (-Y_BAND / 2) - f * 30.0
        cd.type = 'ORTHO'
        cd.sensor_fit = 'HORIZONTAL'
        cd.ortho_scale = W
        cam.location = S2B(tuple(p0))
        cam.rotation_euler = (math.radians(90 - TILT), 0, 0)
        cd.clip_start, cd.clip_end = 1.0, 80.0
        sc.render.resolution_x = int(round(W * ppm))
        sc.render.resolution_y = int(round(Y_BAND * ppm))
    else:
        cd.type = 'PERSP'
        cd.sensor_fit = 'HORIZONTAL'
        cd.sensor_width = 36.0
        cd.lens = 18.0 / FAR['tx']
        t0, t1 = FAR['ty']
        cd.shift_y = (t0 + t1) / 2 / (2 * FAR['tx'])
        cam.location = S2B((FAR['x'], FAR['y'], -GAME_CAM['dist']))
        cam.rotation_euler = (math.radians(90), 0, 0)
        cd.clip_start, cd.clip_end = 0.3, 9000.0
        fw = ppm                                   # for 'far', ppm is the image width in px
        sc.render.resolution_x = fw
        sc.render.resolution_y = int(round(fw * (t1 - t0) / (2 * FAR['tx'])))
    sc.render.resolution_percentage = 100


def render_part(part, ppm, samples, test=False):
    import bpy
    os.makedirs(EXR, exist_ok=True)
    t0 = time.time()
    sc = build(samples)
    kinds = classify(bpy)
    print('[backdrop] built in %.0f s; front %d far %d ground %d' % (
        time.time() - t0, *[sum(1 for v in kinds.values() if v == k) for k in ('front', 'far', 'ground')]), flush=True)
    parts = part.split(',')
    for p in parts:
        t1 = time.time()
        pp = ppm['far'] if p == 'far' else ppm['front']
        set_part(bpy, p, pp, kinds)
        sc.render.filepath = os.path.join(EXR, ('test_' if test else '') + p + '.exr')
        print('[backdrop] rendering %s %dx%d border %s, %d spp' % (p, sc.render.resolution_x, sc.render.resolution_y,
              sc.render.use_border, sc.cycles.samples), flush=True)
        bpy.ops.render.render(write_still=True)
        print('[backdrop] %s rendered in %.0f s' % (p, time.time() - t1), flush=True)


# ------------------------------------------------------------------------------------------------
# grading and assembly (numpy only)
# ------------------------------------------------------------------------------------------------
def grade_card(rgb, alpha, Lx, ppm, band=False):
    """The dusk final's curve on a card: exposure, bloom (sizes in metres, not frame fractions), ACES-like
    curve, contrast, saturation, split tone; straight (un-premultiplied) colour; no vignette, no painted sky,
    no frame-relative lane darkening (the band darkens by its own depth). Grain is added later on the whole
    strip at once."""
    from scipy.ndimage import gaussian_filter
    from . import post as P
    x = rgb * Lx['exposure']
    lum = x.max(-1, keepdims=True)
    bright = x * np.clip((lum - 1.2) / np.maximum(lum, 1e-6), 0, None)
    acc = np.zeros_like(x)
    for sig_m, w in ((0.03, 0.5), (0.1, 0.3), (0.3, 0.2)):     # round 3 at 1920: 3, 11, 32 px at ~105 px/m
        acc += gaussian_filter(bright, sigma=(sig_m * ppm, sig_m * ppm, 0)) * w
    a = np.clip(alpha, 0, 1)
    st = x / np.maximum(a, 1e-3)[..., None] + acc * 0.5
    if band:
        h = st.shape[0]
        t = np.clip((np.arange(h) / (h - 1) - 0.3) / 0.7, 0, 1)
        st = st * (1 - 0.15 * t * t * (3 - 2 * t))[:, None, None]
    G = Lx['grade']
    y = P.aces(st)
    y = np.clip((y - 0.18) * G['contrast'] + 0.18, 0, 1)
    lm = (y * np.array([0.2126, 0.7152, 0.0722])).sum(-1, keepdims=True)
    y = lm + (y - lm) * G['sat']
    sh = np.clip(1 - lm / 0.25, 0, 1)
    hi = np.clip((lm - 0.6) / 0.4, 0, 1)
    y = y * (1 - G['shadow_amt'] * sh) + P.lin(G['shadow']) * G['shadow_amt'] * sh * 0.6
    y = y * (1 - G['high_amt'] * hi) + P.lin(G['high']) * G['high_amt'] * hi
    # a soft bloom halo may reach past the geometry's edge: let it widen the alpha a little
    halo = np.clip((acc * 0.5).max(-1) * 1.5, 0, 0.6)
    a2 = np.maximum(a, halo)
    return P.to_srgb(y).astype(np.float32), a2.astype(np.float32)


def far_lights():
    """post.grade's settings for the far card: the dusk final's, with the frame-relative pieces moved to this
    camera's frame (tan -0.25..0.45 instead of -0.138..0.300) and the frame-only ones off."""
    from .render import LIGHTS
    Lx = json.loads(json.dumps(LIGHTS['gurup']))
    t0, t1 = FAR['ty']
    r3_top, r3_h = 0.300, 0.438

    def v_of(v_r3):
        return (t1 - (r3_top - v_r3 * r3_h)) / (t1 - t0)
    Lx['sky_paint']['horizon_v'] = v_of(LIGHTS['gurup']['sky_paint']['horizon_v'])
    Lx['clouds']['y'] = v_of(LIGHTS['gurup']['clouds']['y'])
    Lx['clouds']['half'] = LIGHTS['gurup']['clouds']['half'] * r3_h / (t1 - t0)
    Lx['vignette'] = 0.0
    Lx['lane'] = None
    Lx['plume'] = None
    return Lx


def assemble(ppm, far_w, test=False):
    from PIL import Image
    from . import post as P
    from .render import LIGHTS
    Lx = LIGHTS['gurup']
    pre = 'test_' if test else ''
    os.makedirs(OUT, exist_ok=True)
    W = int(round((SX[1] - SX[0]) * ppm))
    # ---- front: the two halves joined (linear crossfade over the overlap), or one test image
    if os.path.exists(os.path.join(EXR, pre + 'front.exr')):
        rgb, al, _ = P.load(os.path.join(EXR, pre + 'front.exr'))
    else:
        rl, al_l, _ = P.load(os.path.join(EXR, pre + 'front_l.exr'))
        rr, al_r, _ = P.load(os.path.join(EXR, pre + 'front_r.exr'))
        half = W // 2
        rgb = np.zeros((rl.shape[0], W, 3), np.float32)
        al = np.zeros((rl.shape[0], W), np.float32)
        a0, a1 = half - OVL, half + OVL
        w = np.ones(W, np.float32)
        w[a1:] = 0
        w[a0:a1] = np.linspace(1, 0, a1 - a0)
        L4 = np.concatenate([rl, al_l[..., None]], -1)
        R4 = np.concatenate([rr, al_r[..., None]], -1)
        full = np.zeros((rl.shape[0], W, 4), np.float32)
        full[:, :a1] += L4 * w[None, :a1, None]
        full[:, a0:] += R4 * (1 - w[None, a0:, None])
        rgb, al = full[..., :3], full[..., 3]
    front_s, front_a = grade_card(rgb, al, Lx, ppm)
    rb, ab, _ = P.load(os.path.join(EXR, pre + 'band.exr'))
    band_s, band_a = grade_card(rb, ab, Lx, ppm, band=True)
    band_a = np.ones_like(band_a)
    S = np.concatenate([front_s, band_s], 0)
    A = np.concatenate([front_a, band_a], 0)
    # one grain field over the whole strip (as round 3: sigma 0.012 per pixel at ~105 px/m), so no tile edge
    g = np.random.default_rng(3).normal(0, 0.012, S.shape[:2]).astype(np.float32)
    S = np.clip(S + g[..., None], 0, 1)
    H = S.shape[0]
    y0, y1 = -Y_BAND, Y_TOP
    # ---- far card: post.grade in the far camera's frame (sky, clouds, haze, grain: one image)
    far_jpg = os.path.join(OUT, pre + 'layer_far_1.jpg')
    P.grade(os.path.join(EXR, pre + 'far.exr'), far_jpg, 'gurup', far_lights(), {})
    far = np.asarray(Image.open(far_jpg).convert('RGB'), np.float32) / 255.0
    # under the terrace edge (z 8.45, y 3.1) the far camera sees only the mountain's foot and painted sky: the
    # hill is continued down instead (its last rows stretched, darkening), since a jump can look down there
    t0_, t1_ = FAR['ty']
    r0 = int(((t1_ - (3.1 - FAR['y']) / (8.45 + GAME_CAM['dist'])) / (t1_ - t0_)) * far.shape[0]) - 8
    from scipy.ndimage import gaussian_filter as _gf
    src = _gf(far[r0 - 24:r0].mean(0), (6, 0))
    n = far.shape[0] - r0
    k = np.linspace(1.0, 0.55, n)[:, None, None]
    far[r0:] = src[None] * k
    Image.fromarray((np.clip(far, 0, 1) * 255 + 0.5).astype(np.uint8)).save(far_jpg, quality=92)
    D = FAR['depth'] + GAME_CAM['dist']
    t0, t1 = FAR['ty']
    far_rect = (FAR['x'] + OFFSET - FAR['tx'] * D, FAR['x'] + OFFSET + FAR['tx'] * D, FAR['y'] + t0 * D, FAR['y'] + t1 * D)
    # ---- tiles
    cuts = [GX[0]] + list(SEAMS_GAME) + [GX[1]]
    tiles = []
    for i in range(len(cuts) - 1):
        xa = int(round((cuts[i] - GX[0]) * ppm))
        xb = int(round((cuts[i + 1] - GX[0]) * ppm))
        rgba = np.concatenate([S[:, xa:xb], A[:, xa:xb, None]], -1)
        fn = '%slayer_front_%d.png' % (pre, i + 1)
        Image.fromarray((rgba * 255 + 0.5).astype(np.uint8), 'RGBA').save(os.path.join(OUT, fn), optimize=False)
        tiles.append(dict(file=fn, layer='front', rect=[round(GX[0] + xa / ppm, 3), round(GX[0] + xb / ppm, 3), y0, y1],
                          z=2.5, ppm=ppm, px=[xb - xa, H],
                          how='Blender Cycles, orthographic camera looking north (level above y 0, tilted 30 deg down '
                              'for the ground below y 0), round-3 dusk light, %s; alpha = geometry; graded with '
                              'post.py\'s dusk curve as one strip, then cut' % ('test' if test else '64 spp + OIDN')))
    tiles.append(dict(file=pre + 'layer_far_1.jpg', layer='far', rect=[round(v, 2) for v in far_rect], z=FAR['depth'],
                      ppm=round(far.shape[1] / (far_rect[1] - far_rect[0]), 2), px=[far.shape[1], far.shape[0]],
                      how='Blender Cycles, perspective game camera (level, y %.1f, x %.1f, 21 m before the lane) '
                          'seeing only what stands beyond z 12 (hill, far town, tower, mountain); sky, clouds and '
                          'haze painted by post.grade; the card is that view placed at z %.0f' % (FAR['y'], FAR['x'] + OFFSET, FAR['depth'])))
    meta = dict(about='Sunturn street backdrop (dusk, round 3 light). Metres: +X right, +Y up, z behind the play '
                      'lane. Front PNGs are straight (not premultiplied) RGBA. Unreal = 100*(x, -z, y).',
                game_x_minus_scene_x=OFFSET, tiles=tiles)
    with open(os.path.join(OUT, pre + 'backdrop.json'), 'w', encoding='utf-8', newline='\n') as f:
        json.dump(meta, f, indent=1, ensure_ascii=False)
    # ---- the composite (far under front) for the preview and the windows
    def far_sample(xw, yw):
        u = (xw - far_rect[0]) / (far_rect[1] - far_rect[0]) * far.shape[1]
        v = (far_rect[3] - yw) / (far_rect[3] - far_rect[2]) * far.shape[0]
        ui = np.clip(u.astype(int), 0, far.shape[1] - 1)
        vi = np.clip(v.astype(int), 0, far.shape[0] - 1)
        return far[vi, ui]

    def front_sample(xw, yw):
        u = ((xw - GX[0]) * ppm).astype(int)
        v = ((y1 - yw) * ppm).astype(int)
        ok = (u >= 0) & (u < W) & (v >= 0) & (v < H)
        ui, vi = np.clip(u, 0, W - 1), np.clip(v, 0, H - 1)
        return S[vi, ui], A[vi, ui] * ok
    # onizleme: the strip seen as from a camera at mid-height, far card sampled straight behind (no parallax)
    pw = 3000
    ph = int(round(pw * H / W))
    xs = GX[0] + (np.arange(pw) + 0.5) / pw * (GX[1] - GX[0])
    ys = y1 - (np.arange(ph) + 0.5) / ph * (y1 - y0)
    XW, YW = np.meshgrid(xs, ys)
    cs, ca = front_sample(XW, YW)
    # far point along the ray from a camera at (x, 1.9, -21) through the front point
    Dk = D / (2.5 + GAME_CAM['dist'])
    fs = far_sample(XW, GAME_CAM['y'] + (YW - GAME_CAM['y']) * Dk)
    comp = cs * ca[..., None] + fs * (1 - ca[..., None])
    for c in SEAMS_GAME:
        pass
    Image.fromarray((np.clip(comp, 0, 1) * 255 + 0.5).astype(np.uint8)).save(os.path.join(OUT, pre + 'backdrop_onizleme.jpg'), quality=90)
    # pencere: a 16:9 game window at x, 16.4 x 9.2 m at the lane, lower edge 2.7 m under it, a grey figure box
    vt = GAME_CAM['vtan']
    ht = vt * 16 / 9
    ww, wh = 1920, 1080
    for X in (35, 54, 62, 70):
        tx = ((np.arange(ww) + 0.5) / ww - 0.5) * 2 * ht
        ty = (0.5 - (np.arange(wh) + 0.5) / wh) * 2 * vt
        TX, TY = np.meshgrid(tx, ty)
        df = 2.5 + GAME_CAM['dist']
        cs, ca = front_sample(X + TX * df, GAME_CAM['y'] + TY * df)
        fs = far_sample(X + TX * D, GAME_CAM['y'] + TY * D)
        img = cs * ca[..., None] + fs * (1 - ca[..., None])
        # the figure: 0.45 x 1.7 m on the lane (z 0) at the window's centre
        d0 = GAME_CAM['dist']
        fx = (np.abs(TX * d0) < 0.225) & (GAME_CAM['y'] + TY * d0 > 0) & (GAME_CAM['y'] + TY * d0 < 1.7)
        img[fx] = (0.55, 0.55, 0.55)
        # the lane's line (y 0 at z 0) as a thin mark so the strip's level shows
        ln = np.abs(GAME_CAM['y'] + TY * d0) < 0.02
        img[ln] = img[ln] * 0.5 + 0.5 * np.array([0.9, 0.9, 0.9])
        Image.fromarray((np.clip(img, 0, 1) * 255 + 0.5).astype(np.uint8)).save(
            os.path.join(OUT, '%spencere_%d.jpg' % (pre, X)), quality=90)
    print('[backdrop] assembled: %d front tiles, strip %dx%d px' % (len(tiles) - 1, W, H), flush=True)


def main():
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
    ap = argparse.ArgumentParser()
    ap.add_argument('--part', default=None, help='front_l | front_r | band | far (comma list in one process)')
    ap.add_argument('--ppm', type=int, default=100)
    ap.add_argument('--far-w', type=int, default=3200)
    ap.add_argument('--samples', type=int, default=64)
    ap.add_argument('--assemble', action='store_true')
    ap.add_argument('--test', action='store_true', help='front,band,far small (20 px/m, 800 far, 16 spp) + assemble')
    a = ap.parse_args(argv)
    if a.test:
        a.ppm, a.far_w = 20, 800
        render_part('front,band,far', dict(front=a.ppm, far=a.far_w), 16, test=True)
        assemble(a.ppm, a.far_w, test=True)
        return
    if a.part:
        render_part(a.part, dict(front=a.ppm, far=a.far_w), a.samples)
    if a.assemble:
        assemble(a.ppm, a.far_w)


if __name__ == '__main__':
    main()
