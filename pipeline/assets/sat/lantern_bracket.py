"""sat_lantern_bracket: the wrought-iron scroll bracket that holds grandfather's lantern.

Origin (custom) = the fixing point on the wall face (scene (104.6, 2.20, 1.10)). A flat wall plate
with two hand-made bolts, a square-section arm reaching 0.20 m out from the wall and ending in a
down-turned curl (tip 0.15 below the fixing: scene y 2.05, z 0.90), a scroll brace under the arm, a
small C-scroll ornament of the smith's own, and an S-hook down to the lantern's ring top (scene
y 1.98). Hammer marks; rust at the joints and the bolts; black paint worn off where a hand
reaches up to unhook the lantern (the hook). One slot: opaque (iron metal / rust and paint
dielectric through the ORM map).
"""
import math

from cozykit import geo, surface
from cozykit.registry import asset

from _sat import uv_project


def spiral(cx, cz, r0, r1, a0, a1, n=24, y=0.0):
    pts = []
    for i in range(n + 1):
        t = i / n
        a = a0 + (a1 - a0) * t
        r = r0 + (r1 - r0) * t
        pts.append((y, cx + r * math.cos(a), cz + r * math.sin(a)))
    return pts


@asset('sat_lantern_bracket', category='prop_small', layer='play', tags=['iron', 'bracket', 'kf1'], origin='custom',
       profile='cinematic', notes='origin = wall fixing; the lantern ring hangs 0.22 below it, 0.20 out from the wall.')
def lantern_bracket(k):
    at = surface.MapAtlas(k.id + '_atlas', px=512)
    m = at.region('iron', (0, 0, 1, 1), 0, 0, 0.4, 0.4, seed=21)
    surface.metal(m, 'iron', tarnish=0.5, hammered=0.0006)
    paint = surface.smooth(m.noise(0.05, 3, salt=1), -0.4, 0.3)
    surface.mark(m, paint, '#2E2D2C', 0.85, rough=0.72)
    m.metal *= 1 - paint * 0.8
    r = surface.rust(m, surface.smooth(m.noise(0.03, 4, salt=2), 0.25, 0.8) * 0.8)
    # the polished place on the hook (upper-right of the patch): paint worn off, bare iron
    pol = surface.smooth(m.X, 0.33, 0.37) * surface.smooth(m.Y, 0.33, 0.37)
    surface.mark(m, pol, '#6A6660', 0.9, rough=0.4)
    m.metal = surface.lerp(m.metal, 1.0, pol)
    f = at.files()
    k.material('opaque', f['base'], normal=f['normal'], orm=f['orm'])
    parts = []

    def P(ob, origin=(0, 0, 0)):
        uv_project(ob, at, 'iron', origin=origin)
        parts.append(ob)
    # wall plate (B: wall face is y = 0, outward = -y)
    plate = geo.box('plate', (0.045, 0.008, 0.27), loc=(0, -0.004, -0.09), bevel=0.002, segs=1)
    geo.wonk(plate, 0.0015, 8.0, seed=1)
    P(plate)
    for z in (0.02, -0.2):
        bolt = geo.cyl('bolt', 0.009, 0.006, 0.008, loc=(0, -0.011, z), segs=8, rot=(math.pi / 2, 0, 0))
        P(bolt)
    # the arm: wall -> 0.20 out at the fixing height, then the down-turned curl to the tip
    arm = [(0, -0.006, 0.0), (0, -0.06, 0.003), (0, -0.12, 0.004), (0, -0.17, 0.0), (0, -0.195, -0.02),
           (0, -0.204, -0.05), (0, -0.2, -0.075)]
    arm = [(p[0], p[1], p[2]) for p in arm]
    curl = spiral(-0.176, -0.08, 0.024, 0.008, 0.0, -math.pi * 1.6, n=14)
    curl = [(0.0, c[1], c[2]) for c in curl]
    ob = geo.tube('arm', arm, [0.0075] * len(arm), sides=4)
    P(ob)
    ob = geo.tube('curl', curl, [0.006 - 0.003 * i / len(curl) for i in range(len(curl))], sides=4)
    P(ob)
    # scroll brace: from the plate's foot up under the arm, ending in a spiral
    brace = [(0, -0.006, -0.2)] + [(0, -0.006 - 0.11 * t, -0.2 + 0.17 * t ** 0.8) for t in (0.25, 0.5, 0.75, 1.0)]
    ob = geo.tube('brace', brace, [0.006] * len(brace), sides=4)
    P(ob)
    sp = spiral(-0.085, -0.07, 0.035, 0.006, math.pi * 0.25, -math.pi * 1.9, n=26)
    ob = geo.tube('scroll', sp, [0.0055 - 0.0025 * i / len(sp) for i in range(len(sp))], sides=4)
    P(ob)
    # the smith's own C-scroll above the arm
    cs = spiral(-0.06, 0.03, 0.022, 0.012, -math.pi * 0.5, math.pi * 1.1, n=16)
    ob = geo.tube('cscroll', cs, [0.004] * len(cs), sides=4)
    P(ob)
    # collars where scroll meets arm (forge-welded bands)
    for y, z in ((-0.11, 0.004), (-0.05, 0.003)):
        col = geo.box('collar', (0.02, 0.012, 0.02), loc=(0, y, z), bevel=0.003, segs=1)
        P(col)
    # S-hook from the tip down to the lantern ring (ring top 0.22 below the fixing)
    tip = (0.0, -0.2, -0.08)
    hook = [(0, -0.2, -0.078), (0.006, -0.2, -0.09), (0.004, -0.2, -0.105), (-0.004, -0.2, -0.12),
            (-0.005, -0.2, -0.14), (0.003, -0.2, -0.165), (0.006, -0.2, -0.19), (0.0, -0.2, -0.205),
            (-0.008, -0.2, -0.214), (-0.004, -0.2, -0.224)]
    ob = geo.tube('shook', hook, [0.0028] * len(hook), sides=6)
    uv_project(ob, at, 'iron', origin=(-0.36, 0, -0.36 - 0.2))
    parts.append(ob)
    k.socket('hang', (tip[0], tip[1] - 0.0, -0.22))
    return k.merge(parts)
