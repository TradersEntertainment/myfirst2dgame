"""The true sky of the two moments as Blender world textures (pipeline/sky), cached.

    python -m previz.street.skyworld        (from pipeline/) writes _cache/sky/<light>.hdr and a preview

The camera looks NORTH (azimuth 0): scene +X = east (screen right), scene +Z = north.
Lights: 'gurup' = Friday 8 Oct 2004, the dusk; 'varis' = Thursday 7 Oct 2004 05:17, the arrival.
Round 2: the dusk is 18:49 (true sun alt -1.9 deg, az 263.7: just under the western horizon, as the brief
intends; at the brief's 18:35 the true sun still stood at +1.1 deg and the frame read as late afternoon).
The sun disk is clamped out of the texture (the street's sun is a lamp of our own, so that the
houses to the west can shade it); everything else is the sky model's radiance in nits.
"""
import math
import os
import sys

import numpy as np

from . import common as C

MOMENTS = {
    'gurup': ('2004-10-08', '18:49'),
    'varis': ('2004-10-07', '05:17'),
}


def sky_path(light):
    d, t = MOMENTS[light]
    return os.path.join(C.CACHE, 'sky', '%s_%s%s.hdr' % (light, d.replace('-', ''), t.replace(':', '')))


def facts(light):
    """Sun and moon of the moment: scene-space unit vectors (+X east/right, +Y up, +Z north/into)."""
    if C.PIPE not in sys.path:
        sys.path.insert(0, C.PIPE)
    from sky import render, outputs
    st = render.moment_state(*MOMENTS[light])
    out = {}
    for k in ('sun', 'moon'):
        b = getattr(st, k)
        v = outputs.enu_to_scene(np.asarray(b['enu'], float), 0.0)
        out[k] = dict(scene=[float(x) for x in v], alt=float(b.get('alt', 0.0)), az=float(b.get('az', 0.0)))
    return out


def build(light, width=2048, clamp_nits=20000.0):
    if C.PIPE not in sys.path:
        sys.path.insert(0, C.PIPE)
    from sky import render, outputs
    p = sky_path(light)
    if os.path.exists(p):
        return p
    os.makedirs(os.path.dirname(p), exist_ok=True)
    st = render.moment_state(*MOMENTS[light])
    res = outputs.blender_world_image(st, facing_azimuth=0.0, width=width)
    lin = res['linear'].astype(np.float32)
    lum = lin @ np.array([0.2126, 0.7152, 0.0722], np.float32)
    k = np.minimum(1.0, clamp_nits / np.maximum(lum, 1e-9))
    lin = lin * k[..., None]
    outputs.write_hdr(p, lin)
    # small preview (log tone) to look at
    from PIL import Image
    v = np.log10(1 + lin / max(float(np.percentile(lum, 50)), 1e-6)) / 2.0
    Image.fromarray((np.clip(v, 0, 1) ** (1 / 2.2) * 255).astype(np.uint8)).resize((1024, 512)).save(p[:-4] + '_preview.jpg')
    print('sky', light, 'nits p50 %.4g max %.4g' % (np.percentile(lum, 50), lum.max()))
    return p


if __name__ == '__main__':
    for L in MOMENTS:
        build(L)
        print(L, facts(L))
