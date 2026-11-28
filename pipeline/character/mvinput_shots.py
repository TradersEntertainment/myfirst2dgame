"""character.mvinput, the pictures: the four generator views, check_head.png, the corrected GLB, the
contact sheet for the director and the neutral blind-gate folder. Runs inside bpy.

Every picture written for the generator or for blind viewers is saved again through Pillow without
any metadata (Blender stamps scene and camera names into PNG text chunks) and carries no text.
"""
import math
import os
import random
import shutil
import string
import tempfile
import time

import bpy
import numpy as np
from mathutils import Vector
from PIL import Image, ImageDraw, ImageFont

from . import common
from . import mvinput_cut as cut
from . import mvinput_geo as geo
from . import mvinput_mesh as mm
from . import mvinput_scene as scn

SIL_PPM = 117.0             # px per metre at the game camera in 1080p (ART_DIRECTION 6.1): 1.66 m -> 194 px
GAME_CAM = {'dist': 21.0, 'height': 2.6, 'look': 1.9, 'vfov': 24.7, 'follow_x': 1.6}
VIEWS = ('front', 'left', 'back', 'right')


def _scratch(R):
    d = os.path.join(common.SCRATCH, 'mvinput', R.route_id + ('_draft' if R.draft else ''))
    os.makedirs(d, exist_ok=True)
    return d


def clean_save(src_png, dst, mode='RGB'):
    """Save a render again with no metadata at all."""
    im = Image.open(src_png).convert(mode)
    out = Image.new(mode, im.size)
    out.putdata(list(im.getdata()))
    out.save(dst, optimize=True)
    return dst


def _stage(R):
    """Lights, camera and turntable for the figure as it is now (made once per run)."""
    st = R.notes.get('_stage')
    if st is None:
        lights = scn.neutral_light()
        cam = scn.camera()
        turn = scn.turntable(R.B.objects())
        st = {'lights': lights, 'cam': cam, 'turn': turn}
        R.notes['_stage'] = st
    _adopt(R)
    return st


def _adopt(R):
    """Objects made since (a re-cut head, a rebuilt band) join the turntable."""
    st = R.notes.get('_stage')
    if st is None:
        return
    scn.set_yaw(st['turn'], 0)
    for o in R.B.objects():
        if o.parent is None:
            mw = o.matrix_world.copy()
            o.parent = st['turn']
            o.matrix_world = mw
    bpy.context.view_layer.update()


def _figure_extent(R):
    cos = [mm.coords(o) for o in R.B.objects()]
    allc = np.concatenate(cos)
    return allc.min(0), allc.max(0)


def _bbox_of_figure(path, bg=(128, 128, 128), tol=3):
    a = np.asarray(Image.open(path).convert('RGB')).astype(int)
    d = np.abs(a - np.array(bg)).max(2) > tol
    ys, xs = np.nonzero(d)
    if not len(ys):
        return None
    return int(xs.min()), int(ys.min()), int(xs.max()), int(ys.max())


def render_inputs(R, P):
    """The four orthographic views and check_head.png. Returns the step's record."""
    out = R.args.out
    tmp = _scratch(R)
    st = _stage(R)
    cam, turn = st['cam'], st['turn']
    scn.world_flat(strength=scn.NEUTRAL['ambient'], camera_hex=P['background_hex'])
    k = 0.5 if R.draft else 1.0
    W0, H0 = int(P['size_px'][0] * k), int(P['size_px'][1] * k)
    height = R.B.height
    fh = height / P['fill']
    ppm = H0 / fh
    lo, hi = _figure_extent(R)
    span = float(max(abs(lo[0]), abs(hi[0])) * 2)
    need = span * ppm + 2 * 40 * k
    W = int(max(W0, math.ceil(need / 32.0) * 32))
    spp = max(4, int(P['samples'] * (0.5 if R.draft else 1.0)))
    rec = {'size_px': [W, H0], 'px_per_m': round(ppm, 1), 'samples': spp, 'views': {},
           'frame_height_m': round(fh, 4), 'camera_height_m': P['camera_height_m'],
           'light': 'two %.1f m soft area lights left and right of the camera (%.0f W each) and an even ambient %.2f; no ground, no rim, no depth of field; view transform Standard' % (
               scn.NEUTRAL['area_size'], scn.NEUTRAL['area_w'], scn.NEUTRAL['ambient'])}
    if W != W0:
        rec['canvas_note'] = ('the step says %d x %d px with the figure filling %.0f %% of the height; with the arms %d deg down and lengthened the '
                              'figure is %.3f m wide (%d px at that scale), so every view is %d px wide instead of %d: one size and one scale for '
                              'all four, the hands inside the frame' % (W0, H0, P['fill'] * 100, 45, span, int(span * ppm), W, W0))
    bg = common.hex_to_rgb8(P['background_hex'])
    rec['background'] = ('rendered on a transparent film and laid on a flat %s, so the ground is that exact colour in every pixel '
                         'the figure does not cover' % P['background_hex'])
    for v in VIEWS:
        scn.set_yaw(turn, scn.VIEW_YAW[v])
        scn.ortho_camera(cam, (0.0, P['camera_height_m']), fh)
        raw = scn.render(os.path.join(tmp, 'raw_%s.png' % v), (W, H0), spp, transparent=True)
        fg = Image.open(raw).convert('RGBA')
        flat = Image.new('RGBA', fg.size, bg + (255,))
        comp = Image.alpha_composite(flat, fg).convert('RGB')
        tmp_rgb = os.path.join(tmp, 'flat_%s.png' % v)
        comp.save(tmp_rgb)
        dst = clean_save(tmp_rgb, os.path.join(out, '%s.png' % v))
        im = np.asarray(Image.open(dst).convert('RGB'))
        al = np.asarray(fg)[:, :, 3]
        ys, xs = np.nonzero(al > 8)
        bb = (int(xs.min()), int(ys.min()), int(xs.max()), int(ys.max())) if len(ys) else None
        rec['views'][v] = {'file': '%s.png' % v, 'corner_pixel': [int(x) for x in im[2, 2]],
                           'ground_pixels_off_colour': int((np.abs(im.astype(int) - np.array(bg)).max(2)[al == 0] > 0).sum()),
                           'figure_box_px': bb, 'figure_fills_height': round((bb[3] - bb[1] + 1) / H0, 3) if bb else None,
                           'touches_frame': bool(bb and (bb[0] <= 1 or bb[2] >= W - 2 or bb[1] <= 1 or bb[3] >= H0 - 2))}
    scn.set_yaw(turn, 0)
    rec['check_head'] = check_head(R, os.path.join(out, 'check_head.png'))
    bad = [v for v in VIEWS if rec['views'][v]['touches_frame'] or rec['views'][v]['corner_pixel'] != list(bg) or rec['views'][v]['ground_pixels_off_colour']]
    rec['applied'] = not bad
    if bad:
        rec['why'] = 'views that touch the frame or have a wrong background: %s' % ', '.join(bad)
    return rec


def _head_shots(R, tag, yaws=(0, 40, 90), px=(448, 560), spp=16, frame=0.42):
    st = _stage(R)
    cam, turn = st['cam'], st['turn']
    k = 0.5 if R.draft else 1.0
    px = (int(px[0] * k), int(px[1] * k))
    J = R.B.notes['donor_joints']
    c = np.asarray(J['head'], dtype=float) + np.array([0.0, 0.0, 0.02])
    tmp = _scratch(R)
    files = []
    for yaw in yaws:
        scn.set_yaw(turn, yaw)
        scn.persp_camera(cam, tuple(scn.rot_z(c, yaw)), 0, frame, lens=100, pitch_deg=1.5)
        files.append(scn.render(os.path.join(tmp, 'head_%s_%03d.png' % (tag, yaw)), px, max(4, int(spp * (0.5 if R.draft else 1.0)))))
    scn.set_yaw(turn, 0)
    return files


def _set_bone(R, sign):
    """Add (sign = +1) or take away (-1) the bone step's displacement on the whole donor and cut the
    shown head again."""
    B = R.B
    d = B.notes.get('bone_disp')
    if d is None:
        d = B.notes.get('bone_disp_unapplied')
    if d is None:
        return False
    src = B.notes['donor']
    co = mm.coords(src)
    if len(co) != len(d):
        return False                      # the donor's triangles changed since (the nape step closes a gap): no before/after
    mm.set_coords(src, co + sign * d)
    cut.derive_head(B)
    cut.build_bridge(B, R.mats['band'], colour_from=(R.tex_body, R.tex_head))
    _adopt(R)
    return True


def check_head(R, dst):
    """check_head.png: the grafted head, front, three-quarter (40 deg) and profile; top row before the
    bone step, bottom row after. Everything else in the two rows is the same finished head, so the
    rows differ by the bone step alone. Returns what the rows are."""
    B = R.B
    if B.head is None:
        return {'made': False, 'why': 'no grafted head'}
    applied = B.notes.get('bone_disp') is not None
    shown_only = (not applied) and B.notes.get('bone_disp_unapplied') is not None
    rec = {'file': os.path.basename(dst), 'columns': ['front', 'three-quarter (40 deg)', 'profile'],
           'top_row': 'before the bone step', 'bottom_row': 'after the bone step'}
    if applied:
        ok = _set_bone(R, -1.0)
        before = _head_shots(R, 'before') if ok else None
        if ok:
            _set_bone(R, +1.0)
        after = _head_shots(R, 'after')
        if not ok:
            before = after
            rec['top_row'] = 'the same as the bottom row: the step\'s displacement could not be taken out again'
        rec['bottom_row'] += ' (applied: this is what the four views show)'
    elif shown_only:
        before = _head_shots(R, 'before')
        ok = _set_bone(R, +1.0)
        after = _head_shots(R, 'after') if ok else before
        if ok:
            _set_bone(R, -1.0)
        rec['top_row'] += ' (this is what the four views show)'
        rec['bottom_row'] += ' (NOT applied: shown only so it can be judged)'
    else:
        before = _head_shots(R, 'before')
        after = before
        rec['bottom_row'] = 'the same as the top row: the bone step made no displacement'
    ims = [Image.open(f).convert('RGB') for f in before + after]
    w, h = ims[0].size
    sheet = Image.new('RGB', (w * 3, h * 2), (128, 128, 128))
    for i, im in enumerate(ims):
        sheet.paste(im, ((i % 3) * w, (i // 3) * h))
    tmp = os.path.join(_scratch(R), 'check_head.png')
    sheet.save(tmp)
    clean_save(tmp, dst)
    rec['made'] = True
    rec['size_px'] = [w * 3, h * 2]
    # how much the two rows differ where it matters (so "no visible change" is a number too)
    a = np.asarray(ims[1]).astype(float)
    b = np.asarray(ims[4]).astype(float)
    rec['three_quarter_rows_differ_mean_abs'] = round(float(np.abs(a - b).mean()), 3)
    return rec


# ---------------------------------------------------------------------------------------------
# the corrected figure as a file
# ---------------------------------------------------------------------------------------------

def export_glb(R, path, max_bytes=7_500_000):
    """Write the corrected figure (static: body, head, knot, band, buttons, vent lining) as a GLB. Images
    larger than 2048 px are exported at 2048; if the file is still over max_bytes it is written again with
    1024 px images. Returns its record."""
    B = R.B
    objs = [o for o in B.objects()]
    rec = {'objects': [o.name for o in objs], 'triangles': int(sum(len(o.data.polygons) for o in objs))}
    scn.set_yaw(R.notes['_stage']['turn'], 0) if R.notes.get('_stage') else None
    props = set(bpy.ops.export_scene.gltf.get_rna_type().properties.keys())

    def swap_images(limit):
        swapped = []
        for o in objs:
            for m in o.data.materials:
                if m is None or not m.use_nodes:
                    continue
                for n in m.node_tree.nodes:
                    if n.type == 'TEX_IMAGE' and n.image is not None and max(n.image.size) > limit:
                        small = bpy.data.images.get(n.image.name + '_%d' % limit)
                        if small is None:
                            small = n.image.copy()
                            small.name = n.image.name + '_%d' % limit
                            s = limit / float(max(n.image.size))
                            small.scale(max(1, int(n.image.size[0] * s)), max(1, int(n.image.size[1] * s)))
                        swapped.append((n, n.image))
                        n.image = small
        return swapped
    for limit in (2048, 1024, 512):
        swapped = swap_images(limit)
        for o in bpy.context.view_layer.objects:
            o.select_set(False)
        for o in objs:
            o.hide_render = False
            o.select_set(True)
        bpy.context.view_layer.objects.active = objs[0]
        kw = {'filepath': path, 'export_format': 'GLB', 'use_selection': True}
        for key, val in (('export_apply', True), ('export_image_format', 'JPEG'), ('export_jpeg_quality', 88), ('export_image_quality', 88),
                         ('export_animations', False), ('export_skins', False), ('export_yup', True), ('export_vertex_color', 'MATERIAL'),
                         ('export_materials', 'EXPORT'), ('export_cameras', False), ('export_lights', False)):
            if key in props:
                kw[key] = val
        try:
            bpy.ops.export_scene.gltf(**kw)
        finally:
            for n, img in swapped:
                n.image = img
        size = os.path.getsize(path)
        rec.update({'file': os.path.basename(path), 'bytes': int(size), 'largest_image_px': limit})
        if size <= max_bytes:
            break
    rec['under_8_MB'] = bool(rec['bytes'] < 8_000_000)
    return rec


# ---------------------------------------------------------------------------------------------
# extra pictures for the director's sheet
# ---------------------------------------------------------------------------------------------

def _ortho_crop(R, name, yaw, centre_xz, frame_h, px, spp=12):
    st = _stage(R)
    k = 0.5 if R.draft else 1.0
    scn.set_yaw(st['turn'], yaw)
    scn.ortho_camera(st['cam'], centre_xz, frame_h)
    f = scn.render(os.path.join(_scratch(R), name + '.png'), (int(px[0] * k), int(px[1] * k)), max(4, int(spp * k)))
    scn.set_yaw(st['turn'], 0)
    return f


def silhouette(R, name, yaw):
    """Pure black on transparent at 117 px per metre (game size), the figure turned by yaw."""
    st = _stage(R)
    cam, turn = st['cam'], st['turn']
    scn.set_yaw(turn, yaw)
    co = scn.world_points(R.B.objects())
    x0, x1 = float(co[:, 0].min()), float(co[:, 0].max())
    hm = float(co[:, 2].max()) + 0.02
    res = (int(math.ceil((x1 - x0 + 0.04) * SIL_PPM)), int(math.ceil(hm * SIL_PPM)))
    scn.ortho_camera(cam, ((x0 + x1) / 2, res[1] / SIL_PPM / 2), res[1] / SIL_PPM)
    scn.silhouette_override(True)
    f = scn.render(os.path.join(_scratch(R), name + '.png'), res, 4, transparent=True)
    scn.silhouette_override(False)
    scn.set_yaw(turn, 0)
    return f


def _waist_pair(R):
    """Silhouettes with and without the waist hint: front and side, game size."""
    B = R.B
    undo = R.notes.get('waist_undo')
    out = {'with': [silhouette(R, 'sil_with_front', 0), silhouette(R, 'sil_with_side', 90)]}
    if undo is None or len(undo) != len(mm.coords(B.ob)):
        out['without'] = None
        return out
    now = mm.coords(B.ob).copy()
    mm.set_coords(B.ob, undo)
    out['without'] = [silhouette(R, 'sil_without_front', 0), silhouette(R, 'sil_without_side', 90)]
    mm.set_coords(B.ob, now)
    return out


def _font(kind, size):
    try:
        return ImageFont.truetype(common.font_path(kind), size)
    except (OSError, FileNotFoundError):
        return ImageFont.load_default()


def contact_sheet(R, log, path):
    """One sheet for the director: the four views as fed, the head checks, the nape, both hands, the
    hem from the side (the air between coat and legs), the back vent, the silhouette with and without
    the waist hint at game size, and what every step did. Labels are Turkish first."""
    B = R.B
    out = R.args.out
    os.makedirs(os.path.dirname(path), exist_ok=True)
    J = B.joints
    shots = {}
    if B.head is not None:
        hj = np.asarray(B.notes['donor_joints']['head'], dtype=float)
        st = _stage(R)
        k = 0.5 if R.draft else 1.0
        for nm, yaw in (('nape_back', 180), ('nape_34', 145)):
            scn.set_yaw(st['turn'], yaw)
            c = scn.rot_z(hj + np.array([0, 0, -0.005]), yaw)
            scn.persp_camera(st['cam'], tuple(c), 0, 0.30, lens=100, pitch_deg=0)
            shots[nm] = scn.render(os.path.join(_scratch(R), nm + '.png'), (int(440 * k), int(440 * k)), max(4, int(14 * k)))
        scn.set_yaw(st['turn'], 0)
    for s in 'lr':
        H = geo.hand_frame(J, s)
        c = H['wrist'] + H['f0'] * 0.075
        shots['hand_%s_front' % s] = _ortho_crop(R, 'hand_%s_front' % s, 0, (float(c[0]), float(c[2])), 0.27, (400, 400))
        cb = scn.rot_z(c, 180)
        shots['hand_%s_back' % s] = _ortho_crop(R, 'hand_%s_back' % s, 180, (float(cb[0]), float(cb[2])), 0.27, (400, 400))
    hem = R.notes.get('hem_z', 0.42)
    shots['hem_side'] = _ortho_crop(R, 'hem_side', 90, (0.0, hem + 0.05), 0.62, (440, 440))
    shots['vent'] = _ortho_crop(R, 'vent_back', 180, (0.0, hem + 0.20), 0.70, (440, 440))
    shots['legs_front'] = _ortho_crop(R, 'legs_front', 0, (0.0, hem + 0.20), 0.90, (440, 440))
    shots['chest'] = _ortho_crop(R, 'chest', 0, (0.0, 1.20 * B.height / 1.66), 0.60, (440, 440))
    sil = _waist_pair(R)

    INK, INK2, BG, RULE = (236, 232, 222), (170, 166, 156), (34, 33, 32), (70, 68, 64)
    M = 40
    Wd = 2400
    views = [Image.open(os.path.join(out, v + '.png')).convert('RGB') for v in VIEWS]
    vh = min(860, int((Wd - 2 * M - 3 * 12) * views[0].height / float(sum(v.width for v in views))))
    vs = [im.resize((int(im.width * vh / im.height), vh), Image.LANCZOS) for im in views]
    rows = []
    # row 1: the four views
    r1 = Image.new('RGB', (Wd - 2 * M, vh + 34), BG)
    x = 0
    gap = max(8, (r1.width - sum(v.width for v in vs)) // 3)
    d = ImageDraw.Draw(r1)
    labels_tr = {'front': 'ön / front', 'left': 'sol yanı / her left side', 'back': 'arka / back', 'right': 'sağ yanı / her right side'}
    for v, im in zip(VIEWS, vs):
        r1.paste(im, (x, 0))
        d.text((x + 4, vh + 4), labels_tr[v], font=_font('serif', 22), fill=INK2)
        x += im.width + gap
    rows.append(('Üreticiye giden dört görüntü — the four pictures as fed (%d × %d px, arka plan #808080)' % (views[0].width, views[0].height), r1))
    # row 2: head checks and nape
    parts = []
    ch = os.path.join(out, 'check_head.png')
    if os.path.exists(ch):
        im = Image.open(ch).convert('RGB')
        hh = 640
        parts.append(('baş: ön, üç çeyrek, profil — üst sıra kemik adımından önce, alt sıra sonra', im.resize((int(im.width * hh / im.height), hh), Image.LANCZOS)))
    for nm, lab in (('nape_back', 'ense, arkadan / nape from behind'), ('nape_34', 'ense, üç çeyrek arkadan')):
        if nm in shots:
            im = Image.open(shots[nm]).convert('RGB')
            parts.append((lab, im.resize((int(im.width * 420 / im.height), 420), Image.LANCZOS)))
    rows.append(('Baş ve ense — head and nape', _strip(parts, Wd - 2 * M, BG, INK2)))
    # row 3: hands, hem, vent
    parts = []
    for key, lab in (('hand_l_front', 'sol el, önden'), ('hand_r_front', 'sağ el, önden'), ('hand_l_back', 'sol el, arkadan'), ('hand_r_back', 'sağ el, arkadan'),
                     ('hem_side', 'etek ucu yandan: palto ile bacak arası'), ('vent', 'arka yırtmaç / back vent'), ('legs_front', 'önden: iki paça, açık palto'),
                     ('chest', 'göğüs: kazak, yaka, düğme sırası')):
        im = Image.open(shots[key]).convert('RGB')
        parts.append((lab, im.resize((int(im.width * 280 / im.height), 280), Image.LANCZOS)))
    rows.append(('Eller, etek, yırtmaç, göğüs — hands, hem, vent, chest', _strip(parts, Wd - 2 * M, BG, INK2)))
    # row 4: silhouettes with / without the waist and the step table
    r4 = Image.new('RGB', (Wd - 2 * M, 300), BG)
    d = ImageDraw.Draw(r4)
    x = 0
    for key, lab in (('without', 'bel yok / without the waist hint'), ('with', 'bel var / with the waist hint (as fed)')):
        files = sil.get(key)
        tile = Image.new('RGB', (360, 250), (128, 128, 128))
        if files:
            tx = 30
            for f in files:
                s_ = Image.open(f).convert('RGBA')
                tile.paste((0, 0, 0), (tx, 240 - s_.height), s_.split()[-1])
                tx += s_.width + 36
        else:
            ImageDraw.Draw(tile).text((20, 110), '—', font=_font('serif', 40), fill=(60, 60, 60))
        r4.paste(tile, (x, 0))
        d.text((x + 4, 256), lab, font=_font('serif', 20), fill=INK2)
        x += 380
    d.text((x + 10, 0), 'Siluet 194 px (oyun boyu), orta gri zemin: ön ve yan', font=_font('serif', 20), fill=INK2)
    ty = 34
    for e in log['steps']:
        mark = 'uygulandı' if e['applied'] else 'UYGULANMADI'
        line = '%-28s %s' % (e['step'], mark)
        why = '' if e['applied'] else '  — ' + str(e['result'].get('why', ''))[:110]
        d.text((x + 10, ty), line + why, font=_font('mono', 18), fill=INK if e['applied'] else (232, 150, 110))
        ty += 22
        if ty > 280:
            break
    rows.append(('Bel ipucu ve adımlar — the waist hint and the steps', r4))
    H = 110 + sum(im.height + 58 for _, im in rows) + 20
    sheet = Image.new('RGB', (Wd, H), BG)
    d = ImageDraw.Draw(sheet)
    d.text((M, 26), '%s — resimli yolun girdi görüntüleri (character.mvinput)' % R.route_id, font=_font('serif_bold', 40), fill=INK)
    d.text((M, 74), 'Rötuş yok: görüntüler aynı komuttan çıkar. İçlerinde yazı yok; yazılar yalnız bu sayfada.', font=_font('serif', 22), fill=INK2)
    y = 116
    for title, im in rows:
        d.line([(M, y), (Wd - M, y)], fill=RULE, width=1)
        d.text((M, y + 8), title, font=_font('serif', 24), fill=INK)
        sheet.paste(im, (M, y + 44))
        y += im.height + 58
    sheet.save(path, quality=90, subsampling=0)
    return {'file': os.path.relpath(path, common.REPO).replace(os.sep, '/'), 'size_px': [Wd, H],
            'silhouettes_without_waist': bool(sil.get('without'))}


def _strip(parts, width, bg, ink):
    h = max(im.height for _, im in parts) + 30
    total = sum(im.width for _, im in parts)
    gap = max(8, min(40, (width - total) // max(1, len(parts) - 1))) if total < width else 8
    scale = min(1.0, (width - gap * (len(parts) - 1)) / float(total))
    out = Image.new('RGB', (width, int(h * scale) + 4), bg)
    d = ImageDraw.Draw(out)
    x = 0
    for lab, im in parts:
        if scale < 1.0:
            im = im.resize((int(im.width * scale), int(im.height * scale)), Image.LANCZOS)
        out.paste(im, (x, 0))
        d.text((x + 4, im.height + 3), lab, font=_font('serif', 19), fill=ink)
        x += im.width + gap
    return out


# ---------------------------------------------------------------------------------------------
# the blind input gate's folder
# ---------------------------------------------------------------------------------------------

def standins(R, hair_hex='#2A211C', band_hex='#D8D0C0', red_hex='#922B2F'):
    """The evening stand-ins of the design, plain shapes: the doubled braid loop hanging from the knot
    (0.25 m from tie to fold, with the pale tie) and the narrow red band low at the throat. Returns the
    objects (parented to the turntable)."""
    B = R.B
    k = B.height / 1.66
    made = []
    knot = B.extras.get('knot')
    hj = np.asarray((B.notes.get('donor_joints') or B.joints)['head'], dtype=float)
    if knot is not None:
        kc = mm.coords(knot)
        top = np.array([float(kc[:, 0].mean()), float(kc[:, 1].max()) - 0.012 * k, float(kc[:, 2].mean())])
    else:
        top = hj + np.array([0.0, 0.10 * k, 0.03 * k])
    # the loop: an elongated ring whose plane holds up and back, hanging 0.25 m
    R_maj, R_min, length = 0.024 * k, 0.018 * k, 0.25 * k
    sz = (length / 2) / (R_maj + R_min)
    verts, faces = [], []
    seg_u, seg_v = 40, 10
    cen = top + np.array([0.0, (R_maj + R_min) * 0.55, -length / 2 + 0.01 * k])
    for i in range(seg_u):
        a = 2 * math.pi * i / seg_u
        for j in range(seg_v):
            b = 2 * math.pi * j / seg_v
            rr = R_maj + R_min * math.cos(b)
            y = rr * math.cos(a)
            z = rr * math.sin(a) * sz
            x = R_min * math.sin(b)
            verts.append(cen + np.array([x, y, z]))
    for i in range(seg_u):
        for j in range(seg_v):
            a0 = i * seg_v + j
            a1 = i * seg_v + (j + 1) % seg_v
            b0 = ((i + 1) % seg_u) * seg_v + j
            b1 = ((i + 1) % seg_u) * seg_v + (j + 1) % seg_v
            faces.append((a0, b0, b1, a1))
    me = bpy.data.meshes.new('standin_loop')
    me.from_pydata([tuple(float(c) for c in v) for v in verts], [], faces)
    for p in me.polygons:
        p.use_smooth = True
    me.materials.append(scn.mat_flat('standin_hair', hair_hex, rough=0.6))
    lo = bpy.data.objects.new('standin_loop', me)
    bpy.context.scene.collection.objects.link(lo)
    made.append(lo)
    bpy.ops.mesh.primitive_cylinder_add(radius=(R_maj + R_min) * 1.02, depth=0.02 * k, vertices=20,
                                        location=tuple(top + np.array([0.0, (R_maj + R_min) * 0.55, -0.012 * k])))
    tie = bpy.context.active_object
    tie.scale = (R_min * 1.25 / ((R_maj + R_min) * 1.02), 1.0, 1.0)
    tie.data.materials.append(scn.mat_flat('standin_tie', band_hex, rough=0.8))
    made.append(tie)
    # the red band (the scarf loosened for the evening): a flat band of wool 5 cm wide lying on the collar
    # line, high at the nape and low at the collarbones, outside the shirt's collar and the knit and inside
    # the coat: its shape is the outline of everything but the coat there, 5 mm out
    A = B.notes.get('cut', {}).get('point')
    n = B.notes.get('cut', {}).get('normal')
    if A is not None:
        from mathutils.bvhtree import BVHTree
        J = B.notes['donor_joints']
        ax0, ax1 = np.asarray(J['neck_02']), np.asarray(J['head'])
        ad = geo.unit(ax1 - ax0)
        polys, pts, base = [], [], 0
        zone_b = mm.get_face_int(B.ob, 'zone')
        for ob_, fm in ((B.ob, zone_b != mm.ZONE_ID['coat']), (B.head, None)):
            if ob_ is None:
                continue
            co_ = mm.coords(ob_)
            tv_, _ = mm.triangles(ob_)
            near_ = np.linalg.norm(co_[tv_].mean(1) - np.asarray(A), axis=1) < 0.22 * k
            if fm is not None:
                near_ &= fm
            pts.append(co_)
            polys += (tv_[near_] + base).tolist()
            base += len(co_)
        tree = BVHTree.FromPolygons(np.concatenate(pts).tolist(), polys)
        count = 64
        ang = (np.arange(count) + 0.5) / count * 2 * math.pi - math.pi
        dirs = np.stack([np.sin(ang), np.cos(ang), -(n[0] * np.sin(ang) + n[1] * np.cos(ang)) / n[2]], 1)
        dirs /= np.linalg.norm(dirs, axis=1)[:, None]
        verts, faces = [], []
        offs = (-0.055 * k, -0.03 * k, -0.005 * k)
        rows_r = []
        for off in offs:
            c0 = ax0 + ad * (float((A + n * off - ax0) @ n) / float(ad @ n))
            rad = np.full(count, np.nan)
            for i in range(count):
                start = c0 + dirs[i] * 0.16 * k
                hit = tree.ray_cast(start.tolist(), (-dirs[i]).tolist(), 0.16 * k)
                if hit is not None and hit[0] is not None:
                    rad[i] = 0.16 * k - hit[3]
            ok = np.isfinite(rad) & (rad > 0.03 * k) & (rad < 0.13 * k)
            if ok.sum() >= count // 3:
                idx = np.arange(count)
                rad[~ok] = np.interp(idx[~ok], idx[ok], rad[ok], period=count)
            else:
                rad[:] = 0.075 * k
            for _ in range(2):
                rad = (np.roll(rad, 1) + 2 * rad + np.roll(rad, -1)) / 4.0
            rows_r.append((c0, rad))
        bulge = (0.004 * k, 0.008 * k, 0.004 * k)
        for (c0, rad), bu in zip(rows_r, bulge):
            for i in range(count):
                verts.append(c0 + dirs[i] * (rad[i] + bu))
        for row in range(len(offs) - 1):
            for i in range(count):
                a0, a1 = row * count + i, row * count + (i + 1) % count
                faces.append((a0, a1, a1 + count, a0 + count))
        me = bpy.data.meshes.new('standin_band')
        me.from_pydata([tuple(float(c) for c in v) for v in verts], [], faces)
        for p in me.polygons:
            p.use_smooth = True
        me.materials.append(scn.mat_flat('standin_red', red_hex, rough=0.9, spec=0.15))
        bo = bpy.data.objects.new('standin_band', me)
        bpy.context.scene.collection.objects.link(bo)
        made.append(bo)
    st = _stage(R)
    scn.set_yaw(st['turn'], 0)
    bpy.context.view_layer.update()
    for o in made:
        mw = o.matrix_world.copy()
        o.parent = st['turn']
        o.matrix_world = mw
    bpy.context.view_layer.update()
    return made


def blind_folder(R, wall_hex='#8B8882', ground_hex='#6F6C67'):
    """A folder whose name says nothing, under the system's temp folder, holding 1.png (the front input
    view), 2.png (the back input view) and 3.png: a 1920 x 1080 frame of the corrected figure with the
    braid loop and the red band stand-ins, standing still in side view against a plain mid-value wall
    by day, at the game camera's size (about 194 px tall), nothing else in the frame, no text."""
    out = R.args.out
    name = 'q4_' + ''.join(random.SystemRandom().choice(string.ascii_lowercase) for _ in range(6))
    folder = os.path.join(tempfile.gettempdir(), name)
    os.makedirs(folder, exist_ok=True)
    rec = {'folder': folder, 'files': {}}
    for src, dst in (('front.png', '1.png'), ('back.png', '2.png')):
        clean_save(os.path.join(out, src), os.path.join(folder, dst))
        rec['files'][dst] = 'the %s input view' % src.split('.')[0]
    st = _stage(R)
    made = standins(R)
    # a plain wall and ground, a day's light, the game camera
    for l in st['lights']:
        l.hide_render = True
    bpy.ops.mesh.primitive_plane_add(size=1, location=(0, -12.0, 0))
    ground = bpy.context.active_object
    ground.scale = (60, 28, 1)
    ground.data.materials.append(scn.mat_flat('blind_ground', ground_hex, rough=0.95, spec=0.1))
    bpy.ops.mesh.primitive_plane_add(size=1, location=(0, 1.1, 6.0), rotation=(math.radians(90), 0, 0))
    wall = bpy.context.active_object
    wall.scale = (60, 14, 1)
    wall.data.materials.append(scn.mat_flat('blind_wall', wall_hex, rough=0.95, spec=0.1))
    scn.world_flat(light_hex='#C9D4E6', strength=0.55, camera_hex=wall_hex)
    sun = scn.sun_light('blind_sun', (-0.35, -0.55, 0.76), (1.0, 0.96, 0.9), 2.6, angle_deg=1.5)
    cam = st['cam']
    cd = cam.data
    cd.type = 'PERSP'
    cd.sensor_fit = 'VERTICAL'
    cd.lens = (cd.sensor_height / 2) / math.tan(math.radians(GAME_CAM['vfov']) / 2)
    cam.location = (GAME_CAM['follow_x'], -GAME_CAM['dist'], GAME_CAM['height'])
    scn.look_at(cam, (GAME_CAM['follow_x'], 0, GAME_CAM['look']))
    cd.shift_x = cd.shift_y = 0.0
    cd.dof.use_dof = False
    scn.set_yaw(st['turn'], scn.GAME_YAW)                    # as the board's world frames stand her
    raw = scn.render(os.path.join(_scratch(R), 'blind_frame.png'), (1920, 1080), 8 if R.draft else 24)
    clean_save(raw, os.path.join(folder, '3.png'))
    # measure her size in the frame from where she is: project crown and sole
    from bpy_extras.object_utils import world_to_camera_view
    sc = bpy.context.scene
    top = world_to_camera_view(sc, cam, Vector((0.0, 0.0, R.B.height)))
    bot = world_to_camera_view(sc, cam, Vector((0.0, 0.0, 0.0)))
    rec['files']['3.png'] = ('1920 x 1080: the game camera\'s side view by day against a plain wall; she stands as in the board\'s world '
                             'frames, facing screen right and turned %d deg toward the camera' % int(90 - scn.GAME_YAW))
    rec['figure_px_tall'] = round(float((top.y - bot.y) * 1080), 1)
    rec['camera'] = dict(GAME_CAM)
    rec['wall_hex'], rec['standins'] = wall_hex, ['braid loop with pale tie', 'narrow red band at the throat']
    # put the studio back as it was
    scn.set_yaw(st['turn'], 0)
    for o in made + [ground, wall, sun]:
        bpy.data.objects.remove(o, do_unlink=True)
    for l in st['lights']:
        l.hide_render = False
    scn.world_flat(strength=scn.NEUTRAL['ambient'])
    return rec
