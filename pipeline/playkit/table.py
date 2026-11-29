"""Step 1: the table of the play line, in numbers, from the lab's own data.

    /opt/sunturn/venv/bin/python -m playkit.table        (from pipeline/)

Reads `feel_tool probe-json` (the strike world: points, lamps) and `feel_tool dump-strip` (blocks), and the
shapes and pivots the lab draws (Sunturn/Source/Sunturn/Shell/Demo/st_feel_lab.cpp, read only; the numbers
below are copied from it, with the function each comes from). Writes out/play_line_table.json:
  things:  one row per thing on the play plane (kind, foot, size, rule points relative to the foot, moving
           parts with their pivot, the primitive the lab draws today), and the supports the lab draws for
           bells and signs (gallows).
Nothing here moves a point: every 'rule' number is the lab's.
"""
import json
import subprocess

from . import common as C

# st_feel_lab.cpp, zone2_statics / world_view (pass N), relative to the foot (x, G) unless said otherwise
POST = dict(shaft_h=2.48, shaft_d=0.10, bar=1.40, bar_w=0.56, port=2.20, crown=2.60, crown_sphere=[2.44, 2.60],
            bracket=[0.45, 2.10], bracket_arm=[-0.03, 0.47],
            lantern_pivot=2.40, lantern_drop=0.36, lantern_size=[0.24, 0.36, 0.24], flame=2.22)
BOLLARD = dict(h=0.60, d=0.24, cap=[0.54, 0.60])
BELL = dict(pivot_above=0.28, drop=0.46, size=[0.30, 0.40, 0.30], arm_above=0.45,
            offsets=[0.6, -0.6, 0.9, -0.9, 1.2, -1.2, 1.5, -1.5])
SIGN = dict(pivot_abs=C.G + 2.6, board=[0.52, 0.34, 0.04], board_below_centre=0.17)


def tool(*args):
    return json.loads(subprocess.check_output([C.FEEL_TOOL] + list(args)))


def bell_offset(p, points):
    """zone2_statics: the gallows post 0.6 m east, or the nearest offset clear of iron below the bell."""
    for o in BELL['offsets']:
        clear = all(not (q is not p and q['at'][1] < p['at'][1] and abs(q['at'][0] - (p['at'][0] + o)) < 0.45)
                    for q in points)
        if clear:
            return o
    return BELL['offsets'][0]


def build():
    probe = tool('probe-json')
    strip = tool('dump-strip')
    pts = probe['strike']['points']
    lamps = probe['strike']['lamps']
    things = {}
    order = []
    for p in pts:
        tid, part = p['id'].split('.')
        if tid not in things:
            things[tid] = dict(id=tid, points={}, moving=[])
            order.append(tid)
        things[tid]['points'][part] = dict(at=p['at'], kind=p['kind'], sweep=p['sweep'], plant=p['plant'],
                                           half_width=p['half_width'], material=p['material'])
    rows = []
    for tid in order:
        t = things[tid]
        pts_t = t['points']
        if 'port' in pts_t:
            x = pts_t['port']['at'][0]
            full = 'crown' in pts_t
            lamp = next(l for l in lamps if l['id'] == tid)
            row = dict(id=tid, kind='lamp_post' if full else 'lamp_post_plain', foot=[x, C.G], z=C.PLANE_Z,
                       size=[0.56, POST['crown'] if full else POST['lantern_pivot']],
                       rule={k: [round(v['at'][0] - x, 4), round(v['at'][1] - C.G, 4)] for k, v in pts_t.items()},
                       lamp=dict(lit=lamp['lit'], hour=lamp['hour'], takes=lamp['takes']),
                       moving=[dict(part='lantern', pivot=[0.0, POST['lantern_pivot']], hangs=POST['lantern_drop'],
                                    note='world_view: the port is on the lantern; it swings (A8.3) and shivers')],
                       primitive='shaft cylinder 0.10 x 2.48, bar box 0.56, ' +
                                 ('crown sphere 0.16, bracket arm 0.50 at 2.06, ' if full else '') +
                                 'lantern box 0.24 x 0.36 x 0.24 (moving), brass fittings + polish quads')
        elif 'top' in pts_t:
            p = pts_t['top']
            x = p['at'][0]
            row = dict(id=tid, kind='bollard', foot=[x, C.G], z=C.PLANE_Z, size=[BOLLARD['d'], BOLLARD['h']],
                       rule=dict(cap=[0.0, round(p['at'][1] - C.G, 4)]), moving=[],
                       primitive='cylinder 0.24 x 0.54 + brass cap 0.06 + polish quad')
        elif 'bell' in pts_t:
            p = pts_t['bell']
            raw = next(q for q in pts if q['id'] == tid + '.bell')
            off = bell_offset(raw, pts)
            x, y = p['at']
            top = y + BELL['arm_above']
            row = dict(id=tid, kind='bell', foot=[round(x + off, 4), C.G], z=C.PLANE_Z, size=[abs(off) + 0.16, round(top + 0.06 - C.G, 4)],
                       rule=dict(bell=[round(-off, 4), round(y - C.G, 4)]),
                       moving=[dict(part='bell', pivot=[round(-off, 4), round(y + BELL['pivot_above'] - C.G, 4)],
                                    hangs=BELL['drop'], note='the bell body hangs 0.46 below the pivot (bottom), 0.30 x 0.40')],
                       support=dict(kind='gallows', post_x=round(x + off, 4), arm_y=round(top - C.G, 4), arm_to=round(-off, 4)),
                       primitive='gallows: cylinder 0.10 to arm + 0.06, arm box; bell cylinder 0.30 x 0.40 (moving)')
        elif 'sign' in pts_t:
            p = pts_t['sign']
            x, y = p['at']
            pivot = SIGN['pivot_abs']
            row = dict(id=tid, kind='sign', foot=None, z=C.PLANE_Z, size=SIGN['board'][:2],
                       rule=dict(board=[0.0, round(y - C.G, 4)]),
                       moving=[dict(part='board', pivot=[0.0, round(pivot - C.G, 4)], hangs=round(pivot - y + SIGN['board_below_centre'], 4),
                                    note='rods from the pivot to the board top, board 0.52 x 0.34 centred on the point')],
                       primitive='rods box 0.30 wide, plate 0.52 x 0.34, brass edge, polish (all moving)')
            row['at_x'] = x
        else:
            continue
        rows.append(row)
    sx = [r['at_x'] for r in rows if r['kind'] == 'sign']
    signs_gallows = dict(kind='signs_gallows', post_x=round(0.5 * (min(sx) + max(sx)), 4), arm_y=2.6, arm_span=[min(sx) - 0.15, max(sx) + 0.15],
                         note='zone2_statics draws ONE gallows for all signs: since pass M appended sign_3 and sign_4 it is a '
                              'post at x 76.5 with an 8.9 m arm across the lane (the long pale rail in hit_13). It was meant '
                              'for sign_1/sign_2 (the comment in st_feel_lab.cpp: "one gallows (post at x 72.95)").')
    dressing = [dict(id='door_lamp_%d' % i, kind='door_lamp_post', foot=[b['x0'] + 0.06, C.G], z=round(0.5 * (b['z0'] + b['z1']), 3),
                     size=[0.12, round(b['y1'] - b['y0'], 3)], rule={}, moving=[], primitive='dressing cylinder 0.12 x 2.4, no strike point')
                for i, b in enumerate(b for b in strip['blocks'] if b['look'] == 'dressing' and b['round'])]
    ground = [dict(kind=('wall_and_lane_top' if b['look'] in ('chalk', 'foothold') else b['look']), x=[b['x0'], b['x1']], y=[b['y0'], b['y1']],
                   z=[b['z0'], b['z1']]) for b in strip['blocks'] if b['solid'] and b['look'] != 'dressing']
    doc = dict(about=__doc__.strip().splitlines()[0], lane_y=C.G, plane_z=C.PLANE_Z,
               shapes=dict(post=POST, bollard=BOLLARD, bell=BELL, sign=SIGN),
               things=rows, signs_gallows=signs_gallows, door_lamps=dressing, ground_blocks=ground)
    C.save_json(C.TABLE_JSON, doc)
    return doc


def main():
    doc = build()
    for r in doc['things']:
        print('%-10s %-16s foot %-16s rule %s moving %s' % (r['id'], r['kind'], r.get('foot') or r.get('at_x'), r['rule'],
                                                             [(m['part'], m['pivot']) for m in r['moving']]))
    print('signs gallows', doc['signs_gallows']['post_x'], doc['signs_gallows']['arm_span'])
    print('door lamps', [d['foot'] for d in doc['door_lamps']])
    print('wrote', C.TABLE_JSON)


if __name__ == '__main__':
    main()
