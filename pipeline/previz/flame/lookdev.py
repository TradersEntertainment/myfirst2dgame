"""Flame look-dev renders (FLAME_BOOK.md §7). Runs with the venv's bpy; one render at a time.

    python pipeline/previz/flame/lookdev.py closeup --out previews/fx/flame/closeup_sheet.jpg [--samples 48]
    python pipeline/previz/flame/lookdev.py strip kindle --out previews/fx/flame/strips [--res 240 320]
    python pipeline/previz/flame/lookdev.py idle --out previews/fx/flame/strips          (8 s at 30 fps)
    python pipeline/previz/flame/lookdev.py sixpx night|day --out previews/fx/flame/sixpx

Every output path is made absolute; scratch goes to $SUNTURN_FLAME_TMP (default: the system temp dir).
SUNTURN_RENDER_DEVICE=GPU uses OptiX/CUDA when present (the owner's PC); CPU (2 threads) otherwise.
SUNTURN_RENDER_QUALITY multiplies every sample count (the PC brief uses 8).
"""
import argparse
import json
import math
import os
import sys
import time

import bpy
import numpy as np
from mathutils import Vector
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import flame_model as fm  # noqa: E402
import flame_grade as fg  # noqa: E402
import flame_rig as fr  # noqa: E402
from exr import read_exr  # noqa: E402

DEVICE = os.environ.get('SUNTURN_RENDER_DEVICE', 'CPU').strip().upper()
QUALITY = float(os.environ.get('SUNTURN_RENDER_QUALITY', '1') or 1)
FONT = None
for p in ('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', 'C:/Windows/Fonts/arial.ttf', 'C:/Windows/Fonts/segoeui.ttf'):
    if os.path.exists(p):
        FONT = p
        break


def font(sz):
    return ImageFont.truetype(FONT, sz) if FONT else ImageFont.load_default()


# ------------------------------------------------------------------------------------------------ scene
def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def setup_render(res, samples):
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.samples = max(4, int(samples * QUALITY))
    sc.cycles.use_adaptive_sampling = True
    sc.cycles.adaptive_threshold = 0.02
    sc.cycles.use_denoising = True
    sc.cycles.denoiser = 'OPENIMAGEDENOISE'
    sc.cycles.max_bounces = 8
    sc.cycles.diffuse_bounces = 2
    sc.cycles.glossy_bounces = 2
    sc.cycles.transmission_bounces = 6
    sc.cycles.transparent_max_bounces = 24
    sc.cycles.sample_clamp_indirect = 1.0
    sc.cycles.device = 'CPU'
    if DEVICE == 'GPU':
        prefs = bpy.context.preferences.addons['cycles'].preferences
        for kind in ('OPTIX', 'CUDA', 'HIP', 'METAL', 'ONEAPI'):
            try:
                prefs.compute_device_type = kind
                prefs.refresh_devices()
            except (TypeError, AttributeError):
                continue
            devs = [d for d in prefs.devices if d.type == kind]
            if devs:
                for d in prefs.devices:
                    d.use = d.type == kind
                sc.cycles.device = 'GPU'
                break
    if sc.cycles.device == 'CPU':
        sc.render.threads_mode = 'FIXED'
        sc.render.threads = 2
    sc.render.resolution_x, sc.render.resolution_y = res
    sc.render.resolution_percentage = 100
    sc.view_settings.view_transform = 'Standard'
    st = sc.render.image_settings
    st.media_type = 'MULTI_LAYER_IMAGE'
    st.file_format = 'OPEN_EXR_MULTILAYER'
    st.exr_codec = 'NONE'
    st.color_depth = '32'


def render_linear(tag):
    path = os.path.join(fg.tmpdir('exr'), tag + '.exr')
    bpy.context.scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    ch = read_exr(path)

    def g(suf):
        return next(v for k, v in ch.items() if k.endswith(suf))
    return np.stack([g('Combined.R'), g('Combined.G'), g('Combined.B')], -1)


def world(night=True, lux=None):
    w = bpy.data.worlds.new('w')
    bpy.context.scene.world = w
    nt = w.node_tree
    nt.nodes.clear()
    out = nt.nodes.new('ShaderNodeOutputWorld')
    bg = nt.nodes.new('ShaderNodeBackground')
    if night:
        col, L = fm.srgb_lin('#4A5A7E'), (0.35 if lux is None else lux)
    else:
        col, L = fm.srgb_lin('#C9D4DE'), (2.5 if lux is None else lux)
    lum = float(col @ np.array([0.2126, 0.7152, 0.0722]))
    bg.inputs['Color'].default_value = (*col, 1)
    bg.inputs['Strength'].default_value = L / math.pi / lum
    nt.links.new(bg.outputs[0], out.inputs['Surface'])


def sun(lux, toward=(0.4, -0.8, 0.45), color='#FFF3E2'):
    ld = bpy.data.lights.new('sun', 'SUN')
    ld.energy = lux
    ld.color = tuple(fm.srgb_lin(color))
    ld.angle = math.radians(0.5)
    ob = fr.link(bpy.data.objects.new('sun', ld))
    d = fr.S2B(toward).normalized()
    ob.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()


def wall(z, x0=-3, x1=3, y0=-1, y1=3, hexc='#CFC8B8', name='wall'):
    import bmesh
    bm = bmesh.new()
    for p in [(x0, z, y0), (x1, z, y0), (x1, z, y1), (x0, z, y1)]:
        bm.verts.new(p)
    bm.faces.new(bm.verts)
    m = fr.principled(name, hexc, rough=0.95)
    return fr.mesh_ob(name, bm, m)


def ground(y, z0=-3, z1=3, x0=-3, x1=3, hexc='#5A5550', name='ground'):
    import bmesh
    bm = bmesh.new()
    for p in [(x0, z0, y), (x1, z0, y), (x1, z1, y), (x0, z1, y)]:
        bm.verts.new(p)
    bm.faces.new(bm.verts)
    return fr.mesh_ob(name, bm, fr.principled(name, hexc, rough=0.9))


def camera(center_s, frame_h, dist=1.0, aspect=0.75, sensor=36.0):
    cam = bpy.data.cameras.new('cam')
    ob = fr.link(bpy.data.objects.new('cam', cam))
    ob.location = fr.S2B((center_s[0], center_s[1], center_s[2] - dist))
    ob.rotation_euler = (Vector((0, 1, 0))).to_track_quat('-Z', 'Y').to_euler()
    cam.sensor_fit = 'VERTICAL'
    cam.sensor_height = sensor
    cam.lens = sensor / 2 / (frame_h / 2 / dist)
    cam.clip_start = 0.01
    cam.clip_end = 500
    bpy.context.scene.camera = ob
    return ob


def game_camera(center_s):
    """KF1 camera A's lens and distance: 21 m, vfov 24.7 deg -> 117 px/m at 1080p."""
    cam = bpy.data.cameras.new('gcam')
    ob = fr.link(bpy.data.objects.new('gcam', cam))
    ob.location = fr.S2B((center_s[0], center_s[1], center_s[2] - 21.0))
    ob.rotation_euler = (Vector((0, 1, 0))).to_track_quat('-Z', 'Y').to_euler()
    cam.sensor_fit = 'VERTICAL'
    cam.sensor_height = 24.0
    cam.lens = 12.0 / math.tan(math.radians(24.7) / 2)
    cam.clip_start = 0.5
    bpy.context.scene.camera = ob
    return ob


# ------------------------------------------------------------------------------------------------ views
def view_at(ftype, events, t, seed=1, carrier=None, wind=None, state=fm.BURN):
    v = fm.run_script(ftype, events, t, fps=120, seed=seed, carrier=carrier, wind=wind, state=state)[-1]
    return v


BASE = (0.0, 0.25, 0.0)
FRAME = {'lantern': 0.19, 'lokum': 0.16, 'taper': 0.15, 'pole': 0.24, 'oil_lamp': 0.21, 'match': 0.11,
         'lighter': 0.11, 'oven': 0.9, 'bulb': 0.32, 'tube': 0.32}
NAMES = {
    'lokum': ("Lokum'un mumu", "Lokum's candle"), 'taper': ('Mum (ince)', 'the taper'),
    'pole': ('Sırığın fitili', "the pole's wick"), 'lantern': ('Dedenin feneri 18:47', "grandfather's lantern"),
    'oil_lamp': ('Kule yolunun kandili', 'a tower-lane oil lamp'), 'oven': ('Fırının ağzı', 'the bakery oven'),
    'match': ('Kibrit', 'a match'), 'lighter': ('Çakmak (tutmuyor)', 'the failing lighter'),
    'bulb': ('Ampul (karşı örnek)', 'electric bulb (counter-example)'),
    'tube': ('Belediye floresanı', 'municipal tube (counter-example)'),
}
BAND_OF = {'lokum': 'predawn', 'taper': 'dawn', 'pole': 'evening', 'lantern': 'sunset', 'oil_lamp': 'blue'}


def stage_closeup(ftype, band=None, seed=3, tex=(160, 180)):
    reset()
    world(night=True)
    b = BASE
    rig = None
    if ftype in ('bulb', 'tube'):
        wall(0.30)
        fr.bulb_lamp((0, 0.30, 0.0), kind=ftype, nits=40.0 if ftype == 'bulb' else 25.0)
        camera((0, 0.25, 0.0), FRAME[ftype])
        return None
    if ftype == 'oven':
        rig = oven_mouth(b, seed)
        camera((0, b[1] + 0.12, 0.0), FRAME[ftype], dist=2.5)
        return rig
    wall({'lantern': 0.45, 'lokum': 0.45, 'oil_lamp': 0.40}.get(ftype, 0.30))
    world(night=True, lux=0.8)
    rig = fr.FlameRig(ftype, b, band=band or BAND_OF.get(ftype), seed=seed, tex_res=tex,
                      prop_pos=(0, 0, 0.40) if ftype == 'oil_lamp' else None, light_radius=2.0)
    cy = b[1] + fm.TYPES[ftype]['H'] * 0.55 - {'lantern': 0.02, 'oil_lamp': 0.0, 'pole': 0.03}.get(ftype, 0.015)
    camera((0, cy, 0.0), FRAME[ftype])
    return rig


class OvenRig:
    """The bakery oven seen through its door: not a flame prop (MECHANIC R1.1: no hour, lights nothing it
    could kindle): a bed of embers and ONE fire: three broad, overlapping fire sheets rooted in the embers,
    each breaking upward into ragged tongues of different heights (flame_model kind 'fire'); deeper orange,
    a faster and larger flicker than any hour flame, no glass, no motes. The tongues are not separate objects."""

    N = 3

    def __init__(self, b, seed, ember_top=None, tex=(128, 144)):
        self.tongues = []
        y = b[1] if ember_top is None else ember_top
        # each sheet at its own depth: two coplanar overlapping cards (the outer two were both at +0.36)
        # dropped one card's light where they overlapped and drew a hard vertical edge (close-out 2026-11-28)
        for i, dx in enumerate((-0.10, 0.0, 0.10)):
            r = fr.FlameRig('oven', (b[0] + dx, y - 0.012, b[2] + 0.34 + 0.02 * i), seed=seed + 17 * i,
                            tex_res=tex, props=False, light_radius=3.0, shadow=(i == 1))
            r.c = dict(r.c, cd=fm.TYPES['oven']['cd'] / self.N)
            self.tongues.append(r)
        self.c = fm.TYPES['oven']
        self.last_alpha = None
        self.ftype = 'oven'
        self.seed = seed

    def update(self, v, time_s=0.0):
        for i, r in enumerate(self.tongues):
            vv = dict(v)
            vv['height'] = v['height'] * (0.80 + 0.30 * abs(float(fm.vnoise1(time_s * 1.3 + i * 3.1, 50 + i))) - 0.12 * (i != 1))
            vv['lean'] = 0.06 * float(fm.vnoise1(time_s * 1.7 + i, 70 + i))
            r.update(vv, time_s + i * 0.37)
        self.last_alpha = self.tongues[1].last_alpha


def oven_mouth(b, seed, half_w=1.2, y_lo=None, y_hi=None, tex=(128, 144)):
    """The oven's front wall (half_w either side; from y_lo to y_hi, absolute, default 0.6 below / 1.0 above
    the mouth) with an arched mouth 0.62 x 0.42; the arch's reveal is soot, not lit stone: a bright stone
    reveal read as a neon outline (review 2026-11-28)."""
    import bmesh
    stone = fr.principled('oven_stone', '#8F8678', rough=0.9)
    soot = fr.principled('oven_inside', '#1E1814', rough=0.95)
    bm = bmesh.new()
    W, Hh, y0 = 0.62, 0.42, b[1] - 0.05
    lo = (y0 - 0.6) if y_lo is None else y_lo
    hi = (y0 + 1.0) if y_hi is None else y_hi
    outer = [(-half_w, 0, lo), (half_w, 0, lo), (half_w, 0, hi), (-half_w, 0, hi)]
    arch = [(-W / 2, 0, y0)] + [(-W / 2 * math.cos(a), 0, y0 + 0.24 + 0.18 * math.sin(a))
                                for a in np.linspace(0, math.pi, 13)] + [(W / 2, 0, y0)]
    vo = [bm.verts.new(p) for p in outer]
    va = [bm.verts.new(p) for p in arch]
    bm.faces.new(vo)
    ob = fr.mesh_ob('oven_front', bm, stone)
    # cut the mouth with a boolean
    cut = bmesh.new()
    vs = [cut.verts.new((x, -0.2, z)) for (x, _, z) in arch]
    vs2 = [cut.verts.new((x, 0.2, z)) for (x, _, z) in arch]
    cut.faces.new(vs)
    cut.faces.new(vs2[::-1])
    for i in range(len(vs)):
        j = (i + 1) % len(vs)
        cut.faces.new((vs[i], vs[j], vs2[j], vs2[i]))
    cob = fr.mesh_ob('oven_cut', cut, soot)       # the cut's faces (the arch's reveal) take the soot
    sol = ob.modifiers.new('solid', 'SOLIDIFY')
    sol.thickness = 0.1
    ob.data.materials.append(soot)
    sol.material_offset_rim = 1           # the reveal (rim) faces take the soot
    mod = ob.modifiers.new('mouth', 'BOOLEAN')
    mod.object = cob
    mod.operation = 'DIFFERENCE'
    try:
        mod.material_mode = 'TRANSFER'
    except (AttributeError, TypeError):
        pass
    cob.hide_render = True
    ob.location = fr.S2B((b[0], 0, b[2]))
    cob.location = ob.location            # the cutter moves with the front (it stayed at the origin: the
                                          # six-pixel sheet's oven had no mouth, close-out 2026-11-28)
    # the inside: floor, back and dome in soot; embers on the floor
    # floor and back 1.8 m wide: seen at an angle (the six-pixel sheet's oven is 7 m off the camera's axis)
    # a 1.0 m back let the sight line through the mouth's far edge pass beside it into the sky
    fr.box('oven_floor', (1.8, 0.02, 0.8), soot, (b[0], y0 - 0.01, b[2] + 0.45))
    fr.box('oven_back', (1.8, 0.8, 0.02), soot, (b[0], y0 + 0.3, b[2] + 0.85))
    fr.box('oven_dome', (1.8, 0.02, 0.8), soot, (b[0], y0 + 0.70, b[2] + 0.45))
    emb = bpy.data.materials.new('embers')
    nt = emb.node_tree
    nt.nodes.clear()
    o = nt.nodes.new('ShaderNodeOutputMaterial')
    vor = nt.nodes.new('ShaderNodeTexVoronoi'); vor.inputs['Scale'].default_value = 40.0
    mr = nt.nodes.new('ShaderNodeMapRange'); mr.inputs['From Min'].default_value = 0.0
    mr.inputs['From Max'].default_value = 0.5; mr.inputs['To Min'].default_value = 9.0; mr.inputs['To Max'].default_value = 0.2
    nt.links.new(vor.outputs['Distance'], mr.inputs['Value'])
    em = nt.nodes.new('ShaderNodeEmission'); em.inputs['Color'].default_value = (1.0, 0.16, 0.02, 1)
    nt.links.new(mr.outputs['Result'], em.inputs['Strength'])
    nt.links.new(em.outputs[0], o.inputs['Surface'])
    fr.box('oven_embers', (0.5, 0.03, 0.18), emb, (b[0], y0 + 0.005, b[2] + 0.37))
    rig = OvenRig(b, seed, ember_top=y0 + 0.02, tex=tex)
    # the fire's lights do not light the front wall: its arch reveal, grazed by them, still drew a thin
    # orange line round the mouth that read as a neon outline (close-out review 2026-11-28). The inside
    # (floor, back, embers) stays lit; the mouth reads by the fire behind it, as a dark arch.
    for r in rig.tongues:
        r.exclude_own(ob)
    return rig


# ------------------------------------------------------------------------------------------------ sheets
def label_cell(im, t1, t2):
    d = ImageDraw.Draw(im)
    d.rectangle([0, im.height - 40, im.width, im.height], fill=(10, 10, 12))
    d.text((8, im.height - 38), t1, font=font(15), fill=(235, 228, 214))
    d.text((8, im.height - 19), t2, font=font(13), fill=(150, 146, 138))
    return im


def to_img(lin, exposure=0.3, ref_h=1080):
    return Image.fromarray((fg.grade(lin, exposure, ref_h=ref_h) * 255 + 0.5).astype(np.uint8))


CLOSEUP_CELLS = [
    # (type, band, events, t, label tr, label en)
    ('lokum', None, [], 2.0, None, None), ('taper', None, [], 2.0, None, None), ('pole', None, [], 2.0, None, None),
    ('lantern', None, [], 2.0, None, None), ('oil_lamp', None, [], 2.0, None, None), ('oven', None, [], 2.0, None, None),
    ('match', None, [], 2.0, None, None), ('lighter', None, [(1.9, 'state', fm.FAIL)], 1.98, None, None),
    ('bulb', None, [], 0, None, None), ('tube', None, [], 0, None, None),
    ('taper', None, [(1.0, 'state', fm.KINDLE)], 1.06, 'Tutuşma: mavi boncuk', 'kindle: the blue bead (0.06 s)'),
    ('taper', None, [(1.0, 'state', fm.KINDLE)], 1.26, 'Tutuşma: alev tırmanıyor', 'kindle: the climb (0.26 s)'),
    ('lokum', None, [(1.0, 'state', fm.BLOOM)], 1.12, 'Veren alevin çiçeği: 0.3', "the giver's bloom at 0.3"),
    ('lokum', None, [(1.0, 'state', fm.BLOOM)], 1.40, 'Veren alevin çiçeği: 1.25', "the giver's bloom at 1.25"),
    ('oil_lamp', None, [(1.0, 'state', fm.OUT), (1.5, 'state', fm.REFUSE)], 1.62, 'Reddedilen ateş: fitil tükürür', 'refused catch: the wick spits'),
    ('pole', None, [(1.0, 'state', fm.CAP)], 1.07, 'Kapak kapanıyor (0.07 s)', 'cap: the hood closing'),
    ('pole', None, [(1.0, 'state', fm.CAP)], 1.70, 'Kapalı: yarıktan duman', 'capped: smoke from the slot'),
    ('oil_lamp', None, [(1.0, 'state', fm.SNUFF)], 1.30, 'Kısılıyor (söndürme)', 'snuff: turned down'),
    ('lantern', None, [(1.0, 'state', fm.BLOWOUT)], 1.10, 'Üfleme: sert eğilme', 'blow-out: the hard lean'),
    ('lantern', None, [(1.0, 'state', fm.BLOWOUT)], 1.22, 'Üfleme: kopma', 'blow-out: the tear'),
    ('lantern', None, [(1.0, 'state', fm.BLOWOUT)], 2.3, 'Üfleme: duman kıvrımı', 'blow-out: the smoke curl'),
    ('taper', None, [(1.0, 'state', fm.PINCH)], 1.5, 'Parmakla: fitil kızıl', 'pinch: the wick glows red'),
    ('taper', None, [(1.0, 'state', fm.PINCH)], 2.9, 'Parmakla: duman ipliği', 'pinch: the smoke thread'),
    ('lantern', None, [(1.0, 'gutter', 1.0)], 1.06, 'Rüzgârda titreme (≥ %60)', 'gutter (floor 60 %)'),
    ('pole', None, [], 1.5, 'Koşarken: geriye akar', 'running: streams back'),
    ('match', None, [(1.0, 'state', fm.FLARE)], 1.06, 'Kibrit çakılınca: parlama', "a match's flare"),
]


# smoke cells: the thread is grey smoke at night; with no light of its own it displayed black (max 31/255).
# A neighbouring lamp's rim (light-linked to the smoke ONLY: it lights nothing else in the cell) shows it,
# as a street lamp or a window would in the game.
SMOKE_RIM = {'blow-out: the smoke curl': (-0.035, 0.09, 0.035), 'pinch: the smoke thread': (-0.05, 0.10, 0.05),
             'capped: smoke from the slot': (-0.05, 0.10, 0.05)}


def rim_on_smoke(rig, off, cd=0.35):
    """A small warm-grey rim light behind and beside the smoke that lights the smoke and nothing else."""
    if rig is None or rig.smoke is None:
        return None
    ld = bpy.data.lights.new('rim', 'POINT')
    ld.energy = 4 * math.pi * cd
    ld.color = tuple(fm.srgb_lin('#E8D8C0'))
    ld.shadow_soft_size = 0.02
    ob = fr.link(bpy.data.objects.new('rim', ld))
    ob.location = fr.S2B((rig.base.x + off[0], rig.base.y + off[1], rig.base.z + off[2]))
    ob.visible_transmission = False
    ob.visible_glossy = False
    coll = bpy.data.collections.new('rim_receivers')
    ld_ob = ob
    ld_ob.light_linking.receiver_collection = coll
    coll.objects.link(rig.smoke)
    coll.collection_objects[0].light_linking.link_state = 'INCLUDE'
    return ob


def flame_px(rig, ft, cell_h):
    """The flame card's own height on screen, from the card's alpha (the texture the render uses: its mask),
    alpha > 0.5, rows from the lowest to the highest covered one; projected with the cell's camera."""
    if rig is None or rig.last_alpha is None:
        return None
    a = rig.last_alpha
    rows = np.where(a.max(1) > 0.5)[0]
    if len(rows) == 0:
        return 0
    H = fm.TYPES[ft]['H']
    card_h = (fm.CARD_Y[1] - fm.CARD_Y[0]) * H
    m = (rows.max() - rows.min() + 1) / a.shape[0] * card_h
    frame_at = FRAME[ft] * ((2.5 + 0.36) / 2.5 if ft == 'oven' else 1.0)
    return int(round(m * cell_h / frame_at))


def title_lines(d, measures, exposure):
    """The sheet's title: the smallest burning flame among the type cells (the first ten; the state cells such as
    a kindle's bead are small on purpose and carry their own number)."""
    lit = [m['flame_px'] for m in measures if m['flame_px'] and m['cell'] < 10]
    d.text((10, 8), 'Alev kitabı · yakın plan (alev boyu her karede yazılı, kartın kendi maskesinden; türlerin en küçüğü %d px; '
           'pozlama %.2f = oyunun 1/5\'i, alev-güvenli parlama)' % (min(lit) if lit else 0, exposure),
           font=font(20), fill=(235, 228, 214))


def closeup(args):
    cells = []
    W, H = args.cell
    measures = []
    for i, (ft, band, ev, t, l1, l2) in enumerate(CLOSEUP_CELLS):
        if args.only and i not in args.only:
            continue
        t0 = time.time()
        rig = stage_closeup(ft, band=band)
        setup_render((W, H), args.samples)
        if rig is not None:
            carrier = (lambda tt: -2.6) if (ft == 'pole' and not ev) and l1 else None
            v = view_at(ft, ev, t, seed=3, carrier=carrier) if t > 0 else None
            if v is not None:
                if ft == 'pole' and carrier:
                    v['lean'] = fm.run_script(ft, [], t, fps=120, seed=3, carrier=carrier)[-1]['lean']
                rig.update(v, time_s=t)
        rim = None
        if l2 in SMOKE_RIM and rig is not None:
            rim = rim_on_smoke(rig, SMOKE_RIM[l2])
        lin = render_linear('closeup_%02d' % i)
        im = to_img(lin, exposure=args.exposure, ref_h=1080)
        n1, n2 = NAMES[ft]
        band_txt = ''
        if ft in BAND_OF and l1 is None:
            band_txt = ' · cam: %s' % BAND_OF[ft]
        px = flame_px(rig, ft, H)
        tag = ('  · alev %d px' % px) if px else ''
        if rim is not None:
            tag += ' · yan ışık'
        label_cell(im, (l1 or n1) + tag, (l2 or n2) + band_txt)
        cells.append(im)
        arr = np.asarray(im, np.float32)[:-40]
        measures.append({'cell': i, 'type': ft, 'label': l2 or n2, 'flame_px': px, 'rim_on_smoke': rim is not None,
                         'max_display': float(arr.max()), 'p99_display': float(np.percentile(arr, 99))})
        print('cell %d %s %.0fs px=%s' % (i, ft, time.time() - t0, px), flush=True)
    cols = args.cols
    rows = (len(cells) + cols - 1) // cols
    sheet = Image.new('RGB', (cols * W + (cols + 1) * 6, rows * H + (rows + 1) * 6 + 56), (22, 22, 24))
    d = ImageDraw.Draw(sheet)
    title_lines(d, measures, args.exposure)
    d.text((10, 32), 'Flame book · close-up sheet: every type and state; the flame height in px (from the card\'s own mask) is printed '
           'on each cell. Look-dev: the props of taper, pole, oil lamp, match and lighter are simple code models.',
           font=font(14), fill=(150, 146, 138))
    for k, im in enumerate(cells):
        r, c = divmod(k, cols)
        sheet.paste(im, (6 + c * (W + 6), 56 + 6 + r * (H + 6)))
    out = os.path.abspath(args.out)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    sheet.save(out, quality=92)
    with open(os.path.splitext(out)[0] + '_measures.json', 'w') as f:
        json.dump({'cell': [W, H], 'exposure': args.exposure, 'cells': measures}, f, indent=1)
    print('wrote', out)


# ------------------------------------------------------------------------------------------------ strips
STRIPS = {
    # name: (type, events, start, duration, fps, extra)
    'kindle':  ('taper',   [(0.3, 'state', fm.KINDLE)], 0.0, 2.0, 30, {'start_state': fm.OUT}),
    'meeting': ('taper',   [(0.4, 'state', fm.BLOOM)], 0.0, 2.0, 30, {'taker': True}),
    'cap':     ('pole',    [(0.4, 'state', fm.CAP)], 0.0, 2.0, 30, {}),
    'pinch':   ('taper',   [(0.4, 'state', fm.PINCH)], 0.0, 4.0, 30, {}),
    'blowout': ('lantern', [(0.4, 'state', fm.BLOWOUT)], 0.0, 4.0, 30, {}),
    'gutter':  ('lantern', [(0.5, 'gutter', 1.0)], 0.0, 2.0, 30, {}),
    'idle':    ('lantern', [], 0.0, 8.0, 30, {'no_fill': True, 'ambient': 0.25}),
    'snuff':   ('oil_lamp', [(0.4, 'state', fm.SNUFF)], 0.0, 2.0, 30, {}),
    'refuse':  ('oil_lamp', [(0.4, 'state', fm.REFUSE)], 0.0, 2.0, 30, {'start_state': fm.OUT}),
    'flare':   ('match',   [(0.4, 'state', fm.FLARE)], 0.0, 2.0, 30, {'start_state': fm.OUT}),
}


def strip(args):
    name = args.name
    ft, ev, _, dur, fps, extra = STRIPS[name]
    outdir = os.path.abspath(os.path.join(args.out, name))
    os.makedirs(outdir, exist_ok=True)
    frames_dir = fg.tmpdir('strip_' + name)
    W, H = args.res
    rig = stage_closeup(ft, tex=(96, 108))
    if extra.get('ambient') is not None:
        world(night=True, lux=extra['ambient'])
    taker = None
    # a neighbouring lamp 0.6 m off to the left (cool, 5 cd): without it a smoke thread at night is invisible
    import bpy as _b
    fl = _b.data.lights.new('fill', 'POINT'); fl.energy = 4 * math.pi * (0.0 if extra.get('no_fill') else 5.0); fl.color = tuple(fm.srgb_lin('#C9D2E0'))
    fl.shadow_soft_size = 0.1
    flo = fr.link(_b.data.objects.new('fill', fl)); flo.location = fr.S2B((-0.45, BASE[1] + 0.25, -0.35))
    if extra.get('taker'):
        # the meeting: a lit taper gives (blooms first at 0.40 s); an unlit taper's wick held 2.4 cm beside its
        # flame catches 0.40 s into the giver's bloom (the swell) and climbs
        taker = fr.FlameRig('taper', (0.024, BASE[1] - 0.006, -0.004), band='predawn', seed=9, tex_res=(96, 108),
                            props=True, light_radius=2.0)
        # neither taper's light lights either taper's wax (1-3 cm away it clips the wax to white)
        if rig.wax is not None and taker.wax is not None:
            rig.exclude_own(taker.wax)
            taker.exclude_own(rig.wax)
    setup_render((W, H), args.samples)
    start = extra.get('start_state', fm.BURN)
    views = fm.run_script(ft, ev, dur, fps=fps, seed=3, state=start)
    tviews = fm.run_script('taper', [(0.80, 'state', fm.KINDLE)], dur, fps=fps, seed=9, state=fm.OUT) if taker else None
    dump = []
    for i, v in enumerate(views):
        t = (i + 1) / fps
        rig.update(v, time_s=t)
        if taker:
            taker.update(tviews[i], time_s=t)
        lin = render_linear('strip_%s_%03d' % (name, i))
        im = to_img(lin, exposure=0.06, ref_h=1080)
        im.save(os.path.join(frames_dir, 'f%03d.png' % i))
        dump.append({k: (list(x) if isinstance(x, tuple) else x) for k, x in v.items()})
        if i % 10 == 0:
            print('strip %s frame %d/%d' % (name, i, len(views)), flush=True)
    with open(os.path.join(outdir, name + '_flameview.json'), 'w') as f:
        json.dump({'type': ft, 'fps': fps, 'events': [[e[0], e[1], e[2]] for e in ev], 'views': dump}, f, indent=0)
    print('frames in', frames_dir)


# ------------------------------------------------------------------------------------------------ six pixels
def sixpx(args):
    """A strip of lamps along one lime wall at the game camera (KF1 A's lens at 21 m: 117 px/m at 1080p):
    the seven band lanterns, then the counter-examples. Bays are separated by short fins so no pool lights
    its neighbour."""
    reset()
    night = args.light == 'night'
    world(night=night, lux=None if night else 3.0)
    if not night:
        sun(9.0)
    order = [('lantern', bd) for bd in fm.BAND_ORDER] + [('bulb', None), ('tube', None), ('oil_lamp', 'sunset'),
                                                       ('taper', 'dawn'), ('lokum', 'blue')]
    if args.set == 'b':
        order = [('oil_lamp', bd) for bd in fm.BAND_ORDER] + [('bulb', None), ('match', None), ('pole', 'evening'),
                                                            ('lokum', 'predawn'), ('tube', None), ('lighter', None),
                                                            ('oven', None)]
    bay = 1.30 if len(order) <= 12 else 1.10
    x0 = -bay * (len(order) - 1) / 2
    # the wall, bay by bay (the oven's bay is its own front wall with the mouth cut in it)
    xs_wall = [x0 - 2] + [x0 - bay / 2 + k * bay for k in range(1, len(order))] + [-x0 + 2]
    for k in range(len(order)):
        if order[k][0] != 'oven':
            wall(0.6, x0=xs_wall[k], x1=xs_wall[k + 1], y0=-0.5, y1=4.0, name='wall%d' % k)
    ground(0.0, z0=-2, z1=0.6, x0=x0 - 2, x1=-x0 + 2)
    fin = fr.principled('fin', '#BDB6A6', rough=0.95)
    for k in range(len(order) + 1):
        fr.box('fin%d' % k, (0.06, 3.0, 0.55), fin, (x0 - bay / 2 + k * bay, 1.5, 0.33))
    rigs = []
    key = {}
    for k, (ft, bd) in enumerate(order):
        x = x0 + k * bay
        if ft == 'bulb':
            fr.bulb_lamp((x, 1.75, 0.45), cd=15.0 * (1.0 if night else 0.08), nits=40.0, kind='bulb', radius=2.25)
            key[k] = ('bulb', None, 1.71, 0.45)
            continue
        if ft == 'tube':
            fr.bulb_lamp((x, 1.75, 0.5), cd=20.0 * (1.0 if night else 0.08), nits=25.0, kind='tube', radius=3.0)
            key[k] = ('tube', None, 1.75, 0.5)
            continue
        if ft == 'oven':
            # a bakery oven's mouth seen through its open door: mouth bottom 0.9 m, front in the wall plane
            ov = oven_mouth((x, 0.95, 0.6), 7 + k, half_w=bay / 2, y_lo=-0.5, y_hi=4.0, tex=(48, 54))
            if not night:
                ov.c = dict(ov.c)
            rigs.append((ov, 'oven'))
            key[k] = ('oven', None, 0.95 + 0.10, 0.75)
            continue
        y = {'lantern': 1.56 + 0.117, 'oil_lamp': 1.70, 'lokum': 0.27 + 0.049, 'taper': 0.95, 'match': 1.0,
             'pole': 1.55, 'lighter': 1.0}[ft]
        if ft == 'lokum':
            tort = fr.asset('cmn_tortoise', (x, 0.0, 0.25))
        if ft in ('taper', 'match', 'pole', 'lighter'):
            # held: a stand-in hand-height post so the prop is not floating
            fr.box('post%d' % k, (0.03, y - 0.05, 0.03), fin, (x - 0.03, (y - 0.05) / 2, 0.3))
        # an oil lamp's flame stands 35 cm off the wall (its bracket's reach): nearer, the wall it lights
        # displays brighter than the flame and the flame vanishes into it (FLAME_BOOK §6 wall rule)
        r = fr.FlameRig(ft, (x, y, {'lantern': 0.40, 'oil_lamp': 0.25}.get(ft, 0.25)), band=bd, seed=11 + k, tex_res=(48, 54),
                        prop_pos=(x, 0, 0.60) if ft == 'oil_lamp' else None, light_radius=2.25)
        if ft == 'lantern':
            fr.asset('sat_lantern_bracket', (x, y - 0.117 + 0.64, 0.60))
        rigs.append((r, ft))
        key[k] = (ft, bd, y + 0.02, {'lantern': 0.40, 'oil_lamp': 0.25}.get(ft, 0.25))
    game_camera((0.0, 1.35, 0.0))
    res = (1920, 1080)
    setup_render(res, args.samples)
    sc = bpy.context.scene
    sc.render.use_border = True
    sc.render.use_crop_to_border = True
    # only the band of the frame holding the lamps (y 0 .. 2.4 m)
    def fy(ys):
        return 0.5 + (ys - 1.35) * 117.0 / 1080
    sc.render.border_min_x, sc.render.border_max_x = 0.0, 1.0
    sc.render.border_min_y, sc.render.border_max_y = fy(-0.1), fy(2.45)
    for i, (r, ft) in enumerate(rigs):
        if not night:
            for rr in (r.tongues if ft == 'oven' else [r]):
                rr.c = dict(rr.c, cd=rr.c['cd'] * 0.08)      # ART 9.3: by day a flame lights almost nothing
        r.update(view_at(ft, [], 2.0 + 0.37 * i, seed=r.seed), time_s=2.0 + 0.37 * i)
    lin = render_linear('sixpx_%s_%s' % (args.light, args.set))
    im = to_img(lin, exposure=0.3 if night else 0.16, ref_h=1080)
    out = os.path.abspath(os.path.join(args.out, 'sixpx_%s_%s.png' % (args.light, args.set)))
    os.makedirs(os.path.dirname(out), exist_ok=True)
    im.save(out)
    with open(out.replace('.png', '_key.json'), 'w') as f:
        # the crop centre with the camera's perspective (21 m to the plane z = 0; an object at depth z is seen at
        # x * 21 / (21 + z)): without it the oven at z ~1 and x 7 m was cropped 22 px off its mouth
        json.dump({'bay_m': bay, 'x0_m': x0, 'px_per_m': 117.0, 'order': [list(key[k][:3]) for k in range(len(order))],
                   'center_x_px': [int(round(960 + (x0 + k * bay) * 117.0 * 21.0 / (21.0 + key[k][3])))
                                   for k in range(len(order))],
                   'note': 'crop rows: y from 2.45 m (top) to -0.1 m'}, f, indent=1)
    print('wrote', out)


def main():
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
    ap = argparse.ArgumentParser()
    sp = ap.add_subparsers(dest='cmd')
    a = sp.add_parser('closeup'); a.add_argument('--out', required=True); a.add_argument('--samples', type=int, default=48)
    a.add_argument('--cell', type=int, nargs=2, default=[450, 600]); a.add_argument('--cols', type=int, default=9)
    a.add_argument('--only', type=int, nargs='*', default=None)
    a.add_argument('--exposure', type=float, default=0.06)
    b = sp.add_parser('strip'); b.add_argument('name', choices=sorted(STRIPS)); b.add_argument('--out', required=True)
    b.add_argument('--samples', type=int, default=24); b.add_argument('--res', type=int, nargs=2, default=[240, 320])
    c = sp.add_parser('sixpx'); c.add_argument('light', choices=['night', 'day']); c.add_argument('--set', default='a')
    c.add_argument('--out', required=True); c.add_argument('--samples', type=int, default=48)
    args = ap.parse_args(argv)
    {'closeup': closeup, 'strip': strip, 'sixpx': sixpx}[args.cmd](args)


if __name__ == '__main__':
    main()
