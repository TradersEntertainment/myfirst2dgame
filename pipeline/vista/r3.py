"""Round 3 of the vistas (2026-11-28): compose, measure and deliver the four canon pictures.

    cd pipeline
    nice -n 10 python -m vista.run build vista/studies/r3_b_gurup.vista.json --width 960 --samples 16
    nice -n 10 python -m vista.r3 b --width 960            # compose + sheets + notan IoU -> previews/vistas/r3/

Pictures: a = r3_a_arrival (7 Oct 05:17), b = r3_b_gurup (7 Oct 18:44), c = r3_c_morning (8 Oct 07:25, same
camera as b), d = r3_d_last_sunrise (14 Nov 06:58, the belfry).  Each delivery writes <id>.jpg, <id>_layers.jpg,
<id>_values.jpg, <id>_notan_vs.jpg (the hand notan beside the render's own 4-value read, with IoU per value)
and <id>_measures.json.  The calendar gate of deliver.py applies.
"""
import argparse
import json
import os
import time

import numpy as np
from PIL import Image, ImageDraw

from . import compose, sheets
from .deliver import calendar_gate, save
from .run import plates_dir, load_spec

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'previews', 'vistas', 'r3')
STUDIES = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'studies')
SPECS = dict(a='r3_a_arrival', b='r3_b_gurup', c='r3_c_morning', d='r3_d_last_sunrise')


def lum(img):
    """OKLab L of a display-linear (sRGB-encoded 0..1) or uint8 picture."""
    x = np.asarray(img, dtype=np.float64)
    if x.max() > 1.5:
        x = x / 255.0
    lin = np.where(x <= 0.04045, x / 12.92, ((x + 0.055) / 1.055) ** 2.4)
    l_ = 0.4122214708 * lin[..., 0] + 0.5363325363 * lin[..., 1] + 0.0514459929 * lin[..., 2]
    m_ = 0.2119034982 * lin[..., 0] + 0.6806995451 * lin[..., 1] + 0.1073969566 * lin[..., 2]
    s_ = 0.0883024619 * lin[..., 0] + 0.2817188376 * lin[..., 1] + 0.6299787005 * lin[..., 2]
    l_, m_, s_ = np.cbrt(l_), np.cbrt(m_), np.cbrt(s_)
    return 0.2104542553 * l_ + 0.7936177850 * m_ - 0.0040720468 * s_


def notan_iou(final_u8, notan_path, out_path, title=''):
    """VISTAS P1: blur the 96-px thumbnail (sigma 1 px), posterise to the notan's own levels (thresholds
    half-way between its greys), IoU per level; and whether the largest connected region per level is the
    notan's.  Writes a side-by-side sheet."""
    from scipy import ndimage
    nt = np.asarray(Image.open(notan_path).convert('L'), dtype=np.float64) / 255.0
    levels = np.unique(np.round(nt, 2))
    h96 = int(round(96 * nt.shape[0] / nt.shape[1]))
    th = Image.fromarray(final_u8).resize((96, h96), Image.LANCZOS)
    L = ndimage.gaussian_filter(lum(np.asarray(th)), 1.0)
    ntl = np.asarray(Image.fromarray((nt * 255).astype(np.uint8)).resize((96, h96), Image.NEAREST), dtype=np.float64) / 255.0
    ntq = np.argmin(np.abs(ntl[..., None] - levels[None, None, :]), -1)
    # thresholds on the render: its own quantiles matched to the notan's area shares (the notan says how
    # much of the picture each value holds; the render must put those areas in the same places)
    shares = np.array([(ntq == k).mean() for k in range(len(levels))])
    cuts = np.quantile(L, np.cumsum(shares)[:-1])
    rq = np.digitize(L, cuts)
    out = []
    for k in range(len(levels)):
        a, b = ntq == k, rq == k
        inter, union = (a & b).sum(), (a | b).sum()
        la, na = ndimage.label(b)
        lb, nb = ndimage.label(a)
        big_same = False
        if na and nb:
            ra = np.argmax(np.bincount(la.ravel())[1:]) + 1
            rb = np.argmax(np.bincount(lb.ravel())[1:]) + 1
            big_same = bool(((la == ra) & (lb == rb)).sum() > 0.5 * min((la == ra).sum(), (lb == rb).sum()))
        out.append(dict(level=float(levels[k]), share=float(shares[k]), iou=float(inter / max(union, 1)),
                        largest_region_matches=big_same))
    # sheet
    s = 4
    a_img = Image.fromarray((ntl * 255).astype(np.uint8)).resize((96 * s, h96 * s), Image.NEAREST)
    r_img = Image.fromarray((levels[rq] * 255).astype(np.uint8)).resize((96 * s, h96 * s), Image.NEAREST)
    sheet = Image.new('L', (96 * s * 2 + 30, h96 * s + 60), 20)
    sheet.paste(a_img, (10, 40))
    sheet.paste(r_img, (96 * s + 20, 40))
    d = ImageDraw.Draw(sheet)
    d.text((10, 6), (title + '  notan (hand) | render read at the notan\'s areas').strip(), fill=230, font=sheets._font(13))
    d.text((10, 22), '  '.join('L%.2f IoU %.2f%s' % (o['level'], o['iou'], '' if o['largest_region_matches'] else ' (largest region moved)')
                               for o in out), fill=200, font=sheets._font(11))
    sheet.save(out_path)
    return out


def deliver(which, width, exclude=None):
    name = SPECS[which]
    spec = load_spec(os.path.join(STUDIES, name + '.vista.json'))
    calendar_gate(spec)
    os.makedirs(OUT, exist_ok=True)
    pd = plates_dir(spec, width)
    t0 = time.time()
    ex = tuple(exclude if exclude is not None else spec.get('compose_exclude', ['L2_play']))
    r = compose.compose(spec, pd, exclude=ex)
    w0 = r['cam'].w0
    final = r['final'][:, :w0]
    layers = [(l, x[:, :w0]) for l, x in r['layers']]
    suffix = '' if width >= 1920 else '_%d' % width
    base = os.path.join(OUT, name + suffix)
    save(final, base + '.jpg')
    sheets.breakdown(layers, final, base + '_layers.jpg', title='%s - each layer alone, then the composite' % name)
    sheets.thumbs_values(final, base + '_values.jpg', title='%s: 160 px, 96 px, OKLab L, five values' % name)
    m = {}
    try:
        m = sheets.measure(dict(r, final=final, layers=layers, cover=r['cover'][:, :w0]))
    except Exception as e:                       # measures are an aid; never block a delivery on them
        m = dict(error=str(e))
    nt = os.path.join(STUDIES, name + '.notan.png')
    if os.path.exists(nt):
        m['notan'] = notan_iou(compose.to_srgb8(final), nt, base + '_notan_vs.jpg', title=name)
    m['seconds'] = round(time.time() - t0, 1)
    json.dump(m, open(base + '_measures.json', 'w'), indent=1, default=float)
    print('%s delivered in %.0fs; notan %s' % (name, time.time() - t0,
                                               [(round(o['level'], 2), round(o['iou'], 2)) for o in m.get('notan', [])]))
    return m


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('which', choices=sorted(SPECS))
    ap.add_argument('--width', type=int, default=960)
    a = ap.parse_args(argv)
    deliver(a.which, a.width)


if __name__ == '__main__':
    main()
