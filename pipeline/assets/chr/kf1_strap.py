"""chr_lale_bag_strap: the leather handles of Lale's holdall, looped over her right shoulder (KF1).
Origin (custom) = Lale's root (between her feet), authored in her own frame (front -Y, her left +X),
placed with the same position and yaw as chr_lale; the bag (chr_lale_bag) hangs at her right hip."""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'sat'))

from cozykit import geo, surface  # noqa: E402
from cozykit.registry import asset  # noqa: E402

from _sat import uv_project  # noqa: E402


@asset('chr_lale_bag_strap', category='prop_small', layer='play', origin='custom', tags=['leather', 'bag', 'kf1'],
       profile='cinematic', notes="origin = Lale's root; place with chr_lale's position and yaw.")
def bag_strap(k):
    at = surface.MapAtlas(k.id + '_atlas', px=256)
    m = at.region('leather', (0, 0, 1, 1), 0, 0, 1.2, 0.3, seed=1)
    n = m.noise(0.01, 3, salt=1)
    m.col = surface.lerp(surface.hexc('#5A4434'), surface.hexc('#3E2E24'), surface.smooth(n, -0.5, 0.5))
    m.rough[:] = 0.6
    f = at.files()
    k.material('opaque', f['base'], normal=f['normal'], orm=f['orm'])
    parts = []
    for dy in (-0.035, 0.035):
        pts = [(-0.25, -0.1 + dy, 0.9), (-0.235, -0.06 + dy, 1.15), (-0.2, -0.02 + dy, 1.36), (-0.165, 0.01 + dy, 1.42),
               (-0.14, 0.06 + dy, 1.38), (-0.15, 0.11 + dy, 1.2), (-0.2, 0.13 + dy, 0.92)]
        t = geo.tube('handle', pts, [0.012] * len(pts), sides=4)
        geo.move(t, scale=(1, 1, 1))
        uv_project(t, at, 'leather')
        parts.append(t)
    return k.merge(parts)
