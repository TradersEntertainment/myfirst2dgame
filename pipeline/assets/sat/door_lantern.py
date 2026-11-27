"""sat_door_lantern: grandfather's hanging lantern over the workshop door (KF1 anchor).

A hand-made hexagonal lantern of tarnished brass and tinned iron, 0.18 m across the flats, bottom
at the origin (scene: y 1.56), frieze and pierced domed cap to 0.36, ring to 0.42 (scene 1.98).
Six panes in the `glass` slot (the hour band is a runtime parameter: honey #FFB347 for 18:47);
one pane (front-right) is a later repair: a slightly different glass (`glass_mend`) held with
solder beads and a soldered crack across it - grandfather's own mend, the frame's second secret.
The front pane is the little door: brass frame, two pin hinges, a turn-button worn bright by the
hands that opened it every evening. A thick beeswax candle in a brass cup; the flame (`emit_fire`)
has its point 0.14 above the origin (scene y 1.70). Soot inside the top of the glass, soot on the
cap's underside. Slots: opaque (brass, tin, wax and soot share one ORM-mapped atlas: metal where
metal), glass, glass_mend, emit_fire. Light socket at the flame: #FFB354, 14 cd, radius 2.25 m.
"""
import math

from cozykit import geo, glass, surface
from cozykit.registry import asset

from _sat import uv_project

R = 0.104          # circumradius of the hexagon (0.18 m across the flats)
AP = R * math.cos(math.pi / 6)
FLAME_Z = 0.14


def _atlas(k):
    at = surface.MapAtlas(k.id + '_atlas', px=1024)
    # brass: tarnished (left) .. hand-polished (right strip)
    m = at.region('brass', (0.0, 0.5, 0.5, 1.0), 0, 0, 0.30, 0.30, seed=11)
    pol = surface.smooth(m.X, 0.22, 0.27)
    surface.metal(m, 'brass', polish=pol, tarnish=0.55, hammered=0.00025)
    # verdigris and soot in the low corners of the tarnished part
    v = surface.smooth(m.noise(0.02, 3, salt=4), 0.45, 0.8) * (1 - pol)
    surface.mark(m, v, '#5F6E62', 0.6, rough=0.85)
    m.metal *= 1 - v * 0.9
    # tinned iron
    t = at.region('tin', (0.5, 0.5, 1.0, 1.0), 0, 0, 0.30, 0.30, seed=12)
    surface.metal(t, 'tin', tarnish=0.65)
    surface.rust(t, surface.smooth(t.noise(0.03, 3, salt=2), 0.35, 0.9) * 0.6)
    # solder (bright grey lead-tin)
    s = at.region('solder', (0.75, 0.25, 1.0, 0.5), 0, 0, 0.1, 0.1, seed=13)
    surface.metal(s, 'tin', tarnish=0.35, hammered=0.0004)
    s.col *= 0.85
    # the cap unrolled (perimeter 0.71 m x profile 0.13 m): tarnished brass, two rows of vent holes
    c = at.region('cap', (0.0, 0.40, 0.75, 0.5), 0, 0, 0.71, 0.13, seed=17)
    surface.metal(c, 'brass', tarnish=0.7, hammered=0.0003)
    holes = sum(surface.disc_mask(c, 0.012 * i + 0.006 * (j % 2), 0.05 + 0.022 * j, 0.0035, 0.0008)
                for i in range(60) for j in range(2))
    surface.mark(c, holes, '#100E0C', 1.0, rough=0.95, hgt=-0.0015)
    c.metal *= 1 - holes
    so2 = surface.smooth(c.Y, 0.09, 0.13)          # soot from the chimney down the top of the dome
    surface.mark(c, so2 * surface.smooth(c.noise(0.03, 3, salt=5), -0.3, 0.6), '#2A2624', 0.8, rough=0.9)
    c.metal *= 1 - so2 * 0.6
    # beeswax: undyed, warm ivory, drips; soot
    w = at.region('wax', (0.0, 0.0, 0.25, 0.4), 0, 0, 0.1, 0.2, seed=14)
    n = w.noise(0.01, 3, salt=1)
    w.col = surface.lerp(surface.hexc('#D8C9A2'), surface.hexc('#C9B587'), surface.smooth(n, -0.5, 0.8))
    w.rough[:] = 0.55
    w.hgt += n * 0.0004
    so = at.region('soot', (0.25, 0.0, 0.5, 0.4), 0, 0, 0.1, 0.2, seed=15)
    nn = so.noise(0.01, 3, salt=2)
    so.col = surface.lerp(surface.hexc('#1E1C1B'), surface.hexc('#3A3634'), surface.smooth(nn, -0.6, 0.9))
    so.rough[:] = 0.9
    # the flame: warm core -> orange edge (emission = base colour in this slot)
    f = at.region('fire', (0.5, 0.0, 0.75, 0.25), 0, 0, 0.1, 0.2, seed=16)
    ft = surface.smooth(f.Y, 0.0, 0.2)
    f.col = surface.lerp(surface.hexc('#FFB46B'), surface.hexc('#FFF0D0'), surface.smooth(f.Y, 0.03, 0.12))
    f.col = surface.lerp(f.col, surface.hexc('#FF9A4A'), surface.smooth(ft, 0.75, 1.0))
    f.rough[:] = 0.5
    return at


@asset('sat_door_lantern', category='prop_small', layer='play', tags=['light', 'lantern', 'flame', 'brass', 'kf1'],
       profile='cinematic',
       notes='KF1 anchor: flame point 0.14 above the origin; glass hour band is a runtime parameter; '
             'glass_mend = the soldered replacement pane (secret 2).')
def door_lantern(k):
    at = _atlas(k)
    f = at.files()
    k.material('opaque', f['base'], normal=f['normal'], orm=f['orm'])
    glass.declare(k, 'glass', color=(0.722, 0.787, 0.738), rough=0.06)
    glass.declare(k, 'glass_mend', color=(0.70, 0.74, 0.58), rough=0.1)
    k.material('emit_fire', f['base'], emit=45.0)
    parts = []
    br, tin, sol, wax, soot, fire = 'brass', 'tin', 'solder', 'wax', 'soot', 'fire'

    def P(ob, reg):
        uv_project(ob, at, reg)
        parts.append(ob)
        return ob
    # tray (a shallow hexagonal pan with a drip knob)
    tray = geo.lathe('tray', [(0.0, 0.0), (0.012, 0.0), (0.02, 0.01), (0.07, 0.016), (0.1, 0.026), (0.112, 0.036),
                              (0.108, 0.042), (0.0, 0.042)], segs=6, region=at.rect(br, 0.02))
    geo.move(tray, rot=(0, 0, math.pi / 6 * 0))
    parts.append(tray)
    # corner posts (tinned iron) and the frieze
    zb, zt = 0.042, 0.27
    for i in range(6):
        a = 2 * math.pi * i / 6
        post = geo.box('post', (0.008, 0.008, zt - zb), loc=(R * math.cos(a), R * math.sin(a), (zb + zt) / 2),
                       bevel=0.0015, segs=1, rot=(0, 0, a))
        P(post, tin)
    frieze = geo.lathe('frieze', [(0.104, zt - 0.004), (0.114, zt), (0.116, zt + 0.028), (0.108, zt + 0.032)],
                       segs=6, region=at.rect(tin, 0.05), close_top=False, close_bottom=False)
    parts.append(frieze)
    # the pierced domed cap (ogee), chimney hat and the ring
    # the pierced domed cap: real holes (rows of small square piercings) so the flame throws honey
    # dots up the wall and into the window above - the lantern's own pattern, not a painted one
    cprof = [(0.118, 0.300), (0.112, 0.312), (0.098, 0.319), (0.084, 0.326), (0.07, 0.333), (0.056, 0.341),
             (0.044, 0.348), (0.032, 0.353), (0.022, 0.358), (0.0, 0.36)]
    cap = geo.lathe('cap', cprof, segs=48, region=at.rect('cap', 0.0), sharp_deg=80)
    import bmesh
    bm = bmesh.new()
    bm.from_mesh(cap.data)
    bm.faces.ensure_lookup_table()
    n = len(cprof)
    kill = []
    for f_ in bm.faces:
        if len(f_.verts) != 4:
            continue
        c = f_.calc_center_median()
        r = (c.x ** 2 + c.y ** 2) ** 0.5
        ang = math.atan2(c.y, c.x)
        k_ = int(round((ang % (2 * math.pi)) / (2 * math.pi) * 48))
        band = 0.091 < r < 0.105 or 0.063 < r < 0.08 or 0.03 < r < 0.052
        if band and k_ % 3 != 0:          # every third segment stays: the ribs between the piercings
            kill.append(f_)
    bmesh.ops.delete(bm, geom=kill, context='FACES')
    bm.to_mesh(cap.data)
    bm.free()
    parts.append(cap)
    chim = geo.cyl('chimney', 0.014, 0.012, 0.03, loc=(0, 0, 0.372), segs=8)
    P(chim, br)
    hat = geo.cyl('hat', 0.026, 0.004, 0.012, loc=(0, 0, 0.392), segs=8)
    P(hat, br)
    ring = geo.torus('ring', 0.022, 0.0045, loc=(0, 0, 0.42 - 0.0265), rot=(math.pi / 2, 0, 0), seg=16, rseg=6)
    P(ring, br)
    # soot on the cap's underside and inside the top of the glass
    under = geo.lathe('cap_under', [(0.0, 0.296), (0.104, 0.296)], segs=6, region=at.rect(soot, 0.1),
                      close_top=False, close_bottom=False, facing='out')
    geo.move(under, rot=(math.pi, 0, 0), pivot=(0, 0, 0.296))
    parts.append(under)
    # panes: six thin glass slabs on the flats; one replaced (mend); the front one is the door
    pane_h = zt - zb - 0.006
    side = 2 * R * math.sin(math.pi / 6)
    for i in range(6):
        a = 2 * math.pi * i / 6 + math.pi / 6           # flats at 30, 90, ... 270 degrees (270 = front)
        cx, cy = AP * math.cos(a), AP * math.sin(a)
        mend = abs(math.degrees(a) % 360 - 330) < 1
        g = geo.box('pane', (side - 0.012, 0.0025, pane_h), loc=(cx, cy, (zb + zt) / 2), bevel=0.0, segs=1,
                    rot=(0, 0, a + math.pi / 2), slot='glass_mend' if mend else 'glass')
        geo.uv_fill(g, at.rect(tin, 0.4))
        parts.append(g)
        # soot film inside the top of every pane
        s = geo.box('soot', (side - 0.016, 0.001, 0.018), loc=(cx * 0.965, cy * 0.965, zt - 0.014), bevel=0.0,
                    segs=1, rot=(0, 0, a + math.pi / 2))
        P(s, soot)
        if mend:
            # solder beads round the replaced pane and along a crack across it
            ux, uy = -math.sin(a), math.cos(a)
            ox, oy = cx * 1.03, cy * 1.03
            hw = (side - 0.012) / 2
            for (p0, p1) in (((-hw, zb + 0.006), (hw, zb + 0.006)), ((-hw, zt - 0.006), (hw, zt - 0.006)),
                             ((-hw + 0.002, zb + 0.008), (-hw + 0.002, zt - 0.008)),
                             ((hw - 0.002, zb + 0.008), (hw - 0.002, zt - 0.008))):
                pts = [(ox + ux * q[0], oy + uy * q[0], q[1]) for q in (p0, p1)]
                bead = geo.tube('solder', pts, [0.0022, 0.0022], sides=5, cap_end=True, cap_start=True)
                P(bead, sol)
            crack = [(-hw + 0.004, zb + 0.16), (-0.006, zb + 0.122), (0.012, zb + 0.105), (hw - 0.004, zb + 0.07)]
            pts = [(ox + ux * q[0], oy + uy * q[0], q[1]) for q in crack]
            bead = geo.tube('crack_solder', pts, [0.0018] * len(pts), sides=5, cap_end=True, cap_start=True)
            P(bead, sol)
    # the little door on the front flat: brass frame, pin hinges (left), turn-button (right, polished)
    a = math.radians(270)
    cx, cy = AP * math.cos(a) * 1.04, AP * math.sin(a) * 1.04
    hw = side / 2 - 0.006
    for (x0, x1, z0, z1) in ((-hw, hw, zb + 0.002, zb + 0.01), (-hw, hw, zt - 0.01, zt - 0.002),
                             (-hw, -hw + 0.007, zb, zt), (hw - 0.007, hw, zb, zt)):
        fr = geo.box('door_frame', (x1 - x0, 0.003, z1 - z0), loc=(cx + (x0 + x1) / 2, cy - 0.001, (z0 + z1) / 2),
                     bevel=0.0008, segs=1)
        P(fr, br)
    for z in (zb + 0.04, zt - 0.04):
        pin = geo.cyl('hinge', 0.0035, 0.0035, 0.022, loc=(cx - hw - 0.002, cy - 0.003, z), segs=8)
        P(pin, br)
    button = geo.box('latch', (0.016, 0.004, 0.007), loc=(cx + hw + 0.004, cy - 0.005, (zb + zt) / 2 + 0.01),
                     bevel=0.0015, segs=1)
    uv_project(button, at, br, origin=(-0.26 - cx - hw, 0, 0))
    parts.append(button)
    knob = geo.sphere('latch_knob', 0.0045, loc=(cx + hw + 0.01, cy - 0.008, (zb + zt) / 2 + 0.01), segs=10, rings=6)
    uv_project(knob, at, br, origin=(-0.27 - cx - hw, 0, 0))
    parts.append(knob)
    # candle cup, candle with drips, wick, flame
    cup = geo.lathe('cup', [(0.0, zb), (0.03, zb), (0.033, zb + 0.016), (0.028, zb + 0.016), (0.0, zb + 0.008)],
                    segs=12, region=at.rect(br, 0.1))
    parts.append(cup)
    candle = geo.lathe('candle', [(0.0, zb + 0.006), (0.025, zb + 0.006), (0.0255, 0.10), (0.024, 0.112),
                                  (0.012, 0.114), (0.006, 0.11), (0.0, 0.109)], segs=14, region=at.rect(wax, 0.05))
    parts.append(candle)
    rng = k.rng('drips')
    for i in range(7):
        ang = rng.uniform(0, 2 * math.pi)
        L = rng.uniform(0.015, 0.05)
        z1 = 0.112 - rng.uniform(0, 0.004)
        pts = [(0.0262 * math.cos(ang), 0.0262 * math.sin(ang), z1 - t * L) for t in (0, 0.5, 1)]
        d = geo.tube('drip', pts, [0.0028, 0.0034, 0.0038], sides=6, cap_end=True, cap_start=True)
        P(d, wax)
    wick = geo.cyl('wick', 0.0012, 0.0009, 0.012, loc=(0, 0, 0.114), segs=5)
    P(wick, soot)
    flame = geo.lathe('flame', [(0.0, 0.117), (0.004, 0.121), (0.0075, 0.13), (0.0078, 0.138), (0.006, 0.148),
                                (0.003, 0.158), (0.0, 0.168)], segs=10, region=at.rect(fire, 0.1), slot='emit_fire')
    parts.append(flame)
    k.light((0, 0, FLAME_Z), color='#FFB354', cd=14.0, radius=2.25)
    k.socket('hang', (0, 0, 0.42))
    k.socket('emit_flame', (0, 0, FLAME_Z))
    return k.merge(parts)
