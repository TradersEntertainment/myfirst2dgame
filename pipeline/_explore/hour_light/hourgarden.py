"""Saat Bahcesi / Hour Garden (CORE_DELTA 6.2) as pure data + the hour-light resolver.

No bpy here: everything is a pure function, so it can be checked with plain python
(`python hourgarden.py` prints the resolved local hour of every object in every frame).

Scene space as TECH_SPEC: metres, +X right, +Y up, +Z into the screen.
Rules implemented exactly as MECHANIC R2-R5:
  R2.1 pool = sphere of radius reach around the flame point
  R2.5 hysteresis (enter <= reach, leave > reach + 0.3) - stills have no history, so a
       fresh evaluation uses <= reach (the state argument allows a previous answer)
  R3.1 rooms (all outdoors here), R3.2 occluders (2D segment in x/y + z band)
  R5.1 no pool -> sky hour; R5.2 nearest reaching flame wins, keep current unless another is
       >= 0.25 m nearer, exact ties to the flame listed first (Lokum counts as listed last)
  R5.4 quiet pool: within 0.25 h of the sky on the 24 h circle
"""
import math

# ------------------------------------------------------------------------------------------
# bands (CORE_DELTA 1.1 / MECHANIC R7.1)
# ------------------------------------------------------------------------------------------
BANDS = [  # id, from, to, colour
    ('night', 23.0, 4.0, '#8affc8'),
    ('predawn', 4.0, 5.75, '#b4a8f0'),
    ('dawn', 5.75, 8.5, '#ffa8b8'),
    ('day', 8.5, 15.5, '#fff2b0'),
    ('sunset', 15.5, 19.5, '#ffb347'),
    ('blue', 19.5, 21.0, '#7ea2ff'),
    ('evening', 21.0, 23.0, '#ff5e3a'),
]
QUIET_H = 0.25
EXIT_MARGIN = 0.3
SWITCH_MARGIN = 0.25
DAWN, NOON, BLUE = 6.083, 12.0, 20.0


def between(h, a, b):
    """Wrap-aware half-open interval test on the 24 h circle: a <= h < b."""
    h %= 24.0
    if a <= b:
        return a <= h < b
    return h >= a or h < b


def band_of(h):
    for i, (bid, a, b, col) in enumerate(BANDS):
        if between(h, a, b):
            return i
    return 0


def band_color(h, linear=True):
    hx = BANDS[band_of(h)][3]
    c = [int(hx[i:i + 2], 16) / 255.0 for i in (1, 3, 5)]
    if linear:
        c = [x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4 for x in c]
    return tuple(c)


def circ_diff(a, b):
    d = abs((a - b) % 24.0)
    return min(d, 24.0 - d)


def is_quiet(flame_hour, sky_hour):
    return circ_diff(flame_hour, sky_hour) <= QUIET_H


# ------------------------------------------------------------------------------------------
# the place: three identical cottages, every object a pure function of its local hour
# ------------------------------------------------------------------------------------------
COTTAGES = (3.0, 9.0, 15.0)

# kind -> (offset from (X, 0, 0), docs) ; anchors exactly as the CORE_DELTA 6.2 table
OBJECT_TABLE = [
    ('window', (0.0, 1.6, 2.9)),
    ('glories', (0.0, 1.0, 2.7)),      # window box of morning glories (sabah sefasi)
    ('aksam_clump', (-0.6, 0.0, 1.6)),  # aksam sefasi clump by the step
    ('aksam_pot', (1.0, 0.0, 2.2)),     # aksam sefasi pot right of the door
    ('cat', (-0.9, 0.3, 2.2)),
    ('frost', (0.0, 0.0, 1.2)),
    ('laundry', (2.2, 1.8, 2.0)),
    ('smoke', (0.9, 2.2, 2.6)),
]


def state_at(kind, h):
    """The track of every object of the place (CORE_DELTA 6.2), by its local hour h."""
    if kind == 'window':
        return 'lit' if (between(h, 5.0, 6.75) or between(h, 18.5, 23.0)) else 'dark'
    if kind == 'glories':
        return 'open' if between(h, 5.75, 11.5) else 'shut'
    if kind in ('aksam_clump', 'aksam_pot'):
        return 'open' if between(h, 16.5, 2.0) else 'shut'
    if kind == 'cat':
        if between(h, 22.0, 5.0):
            return 'curled'
        if between(h, 5.0, 8.5):
            return 'door'
        if between(h, 11.0, 15.5):
            return 'sprawled'
        if between(h, 18.0, 20.5):
            return 'eating'
        return 'curled'
    if kind == 'frost':
        return 'on' if between(h, 3.0, 6.75) else 'off'
    if kind == 'laundry':
        return 'out' if between(h, 8.5, 17.5) else 'in'
    if kind == 'smoke':
        return 'on' if (between(h, 5.25, 8.0) or between(h, 18.0, 20.5)) else 'off'
    raise KeyError(kind)


def objects():
    out = []
    for ci, X in enumerate(COTTAGES):
        for kind, (dx, dy, dz) in OBJECT_TABLE:
            out.append(dict(id=f'{kind}_{ci + 1}', kind=kind, cottage=ci + 1, anchor=(X + dx, dy, dz)))
    return out


# ------------------------------------------------------------------------------------------
# sources
# ------------------------------------------------------------------------------------------
LOKUM_FLAME_DY = 0.28          # lantern flame above the paw mark (Lokum's lantern socket)
LAMP_OFFSET = (-0.3, 2.0, 2.4)  # bracket lamp flame point, from (X, 0, 0)
LAMP_REACH = 2.5
LOKUM_SETTLED, LOKUM_WALK = 3.0, 1.2


def paw_mark(ci):
    return (COTTAGES[ci - 1], 0.0, 0.8)


def lokum_source(pos, hour, settled=True):
    p = (pos[0], pos[1] + LOKUM_FLAME_DY, pos[2])
    return dict(id='lokum', kind='lantern', pos=p, base=pos, hour=hour,
                reach=LOKUM_SETTLED if settled else LOKUM_WALK, settled=settled, listed_last=True)


def lamp_source(ci, hour):
    X = COTTAGES[ci - 1]
    p = (X + LAMP_OFFSET[0], LAMP_OFFSET[1], LAMP_OFFSET[2])
    return dict(id=f'lamp_{ci}', kind='prop', pos=p, hour=hour, reach=LAMP_REACH, settled=True,
                listed_last=False)


def wall_occluder(ci):
    X = COTTAGES[ci - 1]
    return dict(id=f'wall_{ci}', a=(X + 0.5, 0.0), b=(X + 0.5, 1.0), z=(1.0, 2.6))


LALE_X = 6.0
LALE_POS = (LALE_X, 0.0, 0.0)
LOKUM_FOLLOW_POS = (5.35, 0.0, 0.15)   # trotting behind Lale (she faces right)

# The seven frames of CORE_DELTA 6.3
FRAMES = {
    'T0d': dict(sky=NOON, sources=lambda: [lokum_source(paw_mark(2), NOON)], occluders=[]),
    'T1': dict(sky=NOON, sources=lambda: [lokum_source(paw_mark(2), DAWN)], occluders=[]),
    'T2': dict(sky=NOON, sources=lambda: [lamp_source(3, DAWN), lokum_source(LOKUM_FOLLOW_POS, DAWN, settled=False)],
               occluders=[]),
    'T0n': dict(sky=BLUE, sources=lambda: [lokum_source(paw_mark(2), BLUE)], occluders=[]),
    'T3': dict(sky=BLUE, sources=lambda: [lokum_source(paw_mark(2), NOON)], occluders=[]),
    'T4': dict(sky=BLUE, sources=lambda: [lamp_source(1, DAWN), lokum_source(paw_mark(2), NOON)], occluders=[]),
    'T5': dict(sky=BLUE, sources=lambda: [lokum_source(paw_mark(2), NOON)], occluders=[wall_occluder(2)]),
}
FRAME_ORDER = ['T0d', 'T1', 'T2', 'T0n', 'T3', 'T4', 'T5']


# ------------------------------------------------------------------------------------------
# resolver
# ------------------------------------------------------------------------------------------
def dist(a, b):
    return math.sqrt(sum((a[i] - b[i]) ** 2 for i in range(3)))


def occluded(f, a, occ):
    """R3.2: the straight line f->a crosses the segment occ.a-occ.b in the x/y plane at a point
    whose z (along the line) lies inside the occluder's z band."""
    (x1, y1), (x2, y2) = occ['a'], occ['b']
    px, py = f[0], f[1]
    rx, ry = a[0] - f[0], a[1] - f[1]
    sx, sy = x2 - x1, y2 - y1
    den = rx * sy - ry * sx
    if abs(den) < 1e-12:
        return False
    qx, qy = x1 - px, y1 - py
    t = (qx * sy - qy * sx) / den
    u = (qx * ry - qy * rx) / den
    if not (0.0 <= t <= 1.0 and 0.0 <= u <= 1.0):
        return False
    z = f[2] + t * (a[2] - f[2])
    return occ['z'][0] <= z <= occ['z'][1]


def resolve(sky, sources, occluders=(), prev=None):
    """Returns {object id: dict(hour, src, dist)} for every object of the place.
    prev: optional previous answer {id: src id} for hysteresis / switch margin."""
    prev = prev or {}
    order = sorted(range(len(sources)), key=lambda i: (sources[i].get('listed_last', False), i))
    res = {}
    for ob in objects():
        a = ob['anchor']
        cands = []
        for rank, i in enumerate(order):
            s = sources[i]
            d = dist(s['pos'], a)
            limit = s['reach'] + (EXIT_MARGIN if prev.get(ob['id']) == s['id'] else 0.0)
            if s['reach'] <= 0 or d > limit:
                continue
            if any(occluded(s['pos'], a, o) for o in occluders):
                continue
            cands.append((d, rank, s))
        if not cands:
            res[ob['id']] = dict(hour=sky, src='sky', dist=None)
            continue
        cands.sort(key=lambda c: (c[0], c[1]))
        best = cands[0]
        cur = [c for c in cands if c[2]['id'] == prev.get(ob['id'])]
        if cur and best[2]['id'] != cur[0][2]['id'] and cur[0][0] - best[0] < SWITCH_MARGIN:
            best = cur[0]
        res[ob['id']] = dict(hour=best[2]['hour'], src=best[2]['id'], dist=best[0])
    return res


# Proposed data fixes (FINDINGS.md): the laundry is tested at its near post instead of mid-line
# (2.54 m from the 2.5 m lamp in T2; 2.93 m of Lokum's 3.0 m), and the T5 wall's z band starts
# at 1.3 m so it shades the pot (crossing z 1.5) but not the laundry line (crossing z 1.07-1.19).
FIX_LAUNDRY_ANCHOR = (1.55, 1.8, 2.0)
FIX_WALL_Z = (1.3, 2.6)


def frame_state(name, fixes=False):
    fr = FRAMES[name]
    srcs = fr['sources']()
    occ = fr['occluders']
    if fixes:
        global OBJECT_TABLE
        saved = OBJECT_TABLE
        OBJECT_TABLE = [(k, FIX_LAUNDRY_ANCHOR if k == 'laundry' else a) for k, a in saved]
        occ = [dict(o, z=FIX_WALL_Z) for o in occ]
        try:
            st = _frame_state(name, fr, srcs, occ)
        finally:
            OBJECT_TABLE = saved
        return st
    return _frame_state(name, fr, srcs, occ)


def _frame_state(name, fr, srcs, occ):
    res = resolve(fr['sky'], srcs, occ)
    states = {}
    for ob in objects():
        r = res[ob['id']]
        states[ob['id']] = dict(kind=ob['kind'], cottage=ob['cottage'], hour=r['hour'], src=r['src'],
                                dist=r['dist'], state=state_at(ob['kind'], r['hour']), anchor=ob['anchor'])
    pools = []
    for s in srcs:
        q = is_quiet(s['hour'], fr['sky'])
        pools.append(dict(s, quiet=q, band=band_of(s['hour'])))
    return dict(name=name, sky=fr['sky'], sources=srcs, pools=pools, objects=states, occluders=occ)


def mote_count(reach, day, per_m=6.5, mn=8, mx=24, day_count=1.5):
    n = int(round(per_m * reach))
    n = max(mn, min(mx, n))
    if day:
        n = int(round(n * day_count))
    return n


def fmt_h(h):
    return f'{int(h):02d}:{int(round((h % 1) * 60)):02d}'


if __name__ == '__main__':
    for fn in FRAME_ORDER:
        st = frame_state(fn)
        print(f'== {fn} sky {fmt_h(st["sky"])}  pools: ' +
              ', '.join(f'{p["id"]}@{fmt_h(p["hour"])} r{p["reach"]}{" quiet" if p["quiet"] else ""}' for p in st['pools']))
        for ci in (1, 2, 3):
            row = []
            for kind, _ in OBJECT_TABLE:
                o = st['objects'][f'{kind}_{ci}']
                tag = '' if o['src'] == 'sky' else f'[{o["src"]} {o["dist"]:.2f}]'
                row.append(f'{kind}={o["state"]}{tag}')
            print(f'  c{ci}: ' + '  '.join(row))
    # near-miss report: anchors within 0.3 m of a pool edge
    print('\nnear misses (|d - reach| < 0.3 m):')
    for fn in FRAME_ORDER:
        fr = FRAMES[fn]
        for s in fr['sources']():
            for ob in objects():
                d = dist(s['pos'], ob['anchor'])
                if abs(d - s['reach']) < 0.3:
                    print(f'  {fn} {s["id"]} -> {ob["id"]}: d={d:.2f} reach={s["reach"]}')
