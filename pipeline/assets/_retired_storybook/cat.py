"""cmn_cat_sleeping_a: a ginger tabby curled up asleep (rounded rigid volumes, painted fur).

The cat sits on crates, sills and benches; its habit (a slow breath) is the game's job. The
front (-Y) shows the face tucked against the tail.
"""
import numpy as np

from cozykit import geo, paint
from cozykit.registry import asset

from _cmn import SW, swatches


def tabby(size=512, seed=91, base_c='#de8a42', light='#f0a85a', stripe='#a8521e', belly='#f4dcb8'):
    """Ginger fur: soft value ramp, fur strokes, tabby stripes across the u direction, a cream
    band at the bottom of the image (belly / chin when mapped height-as-v)."""
    rng = np.random.default_rng(seed)
    B, L, S, C = (paint.hexc(c) for c in (base_c, light, stripe, belly))
    img = paint.vgrad(size, size, L, B * 0.92)
    k = size / 512.0
    paint.paint_strokes(img, rng, int(2600 * k * k), [B, L, B * 1.05], (10 * k, 26 * k), (3 * k, 6 * k),
                        ang=np.pi / 2, ang_jit=0.3, opacity=(0.3, 0.6))
    for i in range(9):
        x = (i + 0.5) * size / 9 + rng.normal(0, 6 * k)
        for s in range(8):
            y = size * 0.05 + s * size * 0.08
            paint.stroke(img, x + rng.normal(0, 3 * k), y, np.pi / 2 + rng.normal(0, 0.15), 34 * k, 10 * k,
                         paint.jitter(S, rng, 0.05), 0.75, soft=0.4)
    t = np.linspace(0, 1, size, dtype=np.float32)[:, None, None]
    m = np.clip((t - 0.72) / 0.12, 0, 1)
    img = img * (1 - m) + C * m
    paint.paint_strokes(img, rng, int(500 * k * k), [C, C * 0.95], (8 * k, 18 * k), (2 * k, 4 * k), ang=np.pi / 2,
                        ang_jit=0.4, opacity=(0.3, 0.6),
                        mask=np.broadcast_to((t[..., 0] > 0.7).astype(np.float32), (size, size)))
    return img


@asset('cmn_cat_sleeping_a', category='prop_small', layer='play', tags=['animal', 'cat', 'sleeping', 'ginger'],
       notes='Static sleeping pose; a breathing scale on the body is a runtime effect.')
def cat_sleeping_a(k):
    at = k.atlas(px=512)
    at.add_array('fur', (0.0, 0.0, 0.5, 1.0), tabby, key='tabby', seed=91)
    at.add_array('fur2', (0.5, 0.5, 1.0, 1.0), tabby, key='tabby', seed=92)
    swatches(at, rect=(0.5, 0.0, 1.0, 0.5))
    k.material('opaque', at, rough=0.86)
    parts = []
    body = geo.blob('body', 0.2, loc=(0.0, 0.0, 0.0), scale=(1.2, 0.95, 0.62), seed=3, subdiv=2, rough=0.06,
                    flatten_base=True)
    geo.ground(body)
    geo.uv_cyl(body, at.uv('fur', 0.01))
    parts.append(body)
    # head tucked at the front-left, cheek resting on the paws
    hx, hy, hz = -0.15, -0.13, 0.13
    head = geo.blob('head', 0.105, loc=(hx, hy, hz), scale=(1.12, 1.0, 0.86), seed=4, subdiv=2, rough=0.04,
                    flatten_base=False)
    geo.uv_box(head, at.uv('fur2', 0.05))
    parts.append(head)
    for sx in (-1, 1):
        ear = geo.cyl('ear', 0.045, 0.006, 0.075, loc=(hx + sx * 0.06, hy + 0.01, hz + 0.095), rot=(0.1, sx * 0.42, 0),
                      segs=5)
        geo.uv_fill(ear, at.cell('sw', SW['ginger']))
        inner = geo.cyl('ear_in', 0.026, 0.004, 0.05, loc=(hx + sx * 0.058, hy - 0.012, hz + 0.09),
                        rot=(0.1, sx * 0.42, 0), segs=4)
        geo.uv_fill(inner, at.cell('sw', SW['red']))
        parts += [ear, inner]
    muzzle = geo.sphere('muzzle', 0.042, loc=(hx - 0.005, hy - 0.085, hz - 0.03), scale=(1.25, 0.8, 0.75), segs=10,
                        rings=6)
    geo.uv_fill(muzzle, at.cell('sw', SW['cream']))
    nose = geo.sphere('nose', 0.011, loc=(hx - 0.005, hy - 0.118, hz - 0.012), scale=(1.3, 0.8, 0.8), segs=6, rings=4)
    geo.uv_fill(nose, at.cell('sw', SW['red']))
    parts += [muzzle, nose]
    for sx in (-1, 1):       # closed eyes: two little dark arcs (the 'slow blink' asleep)
        e = geo.torus('eye', 0.02, 0.0055, loc=(hx + sx * 0.042, hy - 0.098, hz + 0.022), rot=(1.35, 0, 0), arc=0.5,
                      seg=8, rseg=4)
        geo.move(e, rot=(0, 3.14159, 0), pivot=(hx + sx * 0.042, hy - 0.098, hz + 0.022))
        geo.uv_fill(e, at.cell('sw', SW['ink']))
        parts.append(e)
    for px in (-0.06, 0.02):
        paw = geo.sphere('paw', 0.04, loc=(px, -0.2, 0.035), scale=(1.4, 1.1, 0.75), segs=8, rings=5)
        geo.uv_fill(paw, at.cell('sw', SW['cream']))
        parts.append(paw)
    tail = geo.tube('tail', [(0.22, 0.06, 0.05), (0.2, -0.14, 0.05), (0.04, -0.23, 0.05), (-0.08, -0.22, 0.06),
                             (-0.15, -0.2, 0.07)], [0.043, 0.042, 0.038, 0.034, 0.026], sides=8,
                    region=at.sub('fur', (0.0, 0.05, 1.0, 0.6)))
    parts.append(tail)
    return k.merge(parts)
