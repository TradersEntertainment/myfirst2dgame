"""Stage 2b's modules (the director's verdict on stages 1 and 2a, DIRECTOR_NOTES 72: every place its own shape).

Chapters I - III were built from one sequence of fixed set pieces. Stage 2b gives each chapter and each memory dungeon
its own layout, so its modules describe a place by its parts instead of choosing one of a few templates:

  set_piece      a stretch of a chapter described by its parts (floors, blocks, ledges, slopes, water, arches, moving
                 platforms, warm columns, Lokum's plates and what they hold, gates that open to an ability, lamps, kit, foes, crates,
                 niches, bulbs, a seam house, the townsperson, a keeper's or guardian's arena, the Memory Bell, the
                 dungeon's entry and exit, stand-ins) and by its route (the critical path's waypoints in order). The
                 clock square, the stone bridge, the frozen harbour, the lighthouse: each is one set piece of its own.
  terraces       stepped terraces climbing (a street that rises: Prague's castle alleys), each step a solid block
  ship           a ship held in the ice: its hull from the ice, its deck, a raised castle, masts with yards and a
                 crow's nest, a net on its side (Kuzey's frozen fleet)
  dungeon_room   a memory dungeon's shell (its end walls, back wall, ceiling, the memory's dressing on the wall, its
                 entry and entry lamp) and, through set_piece's parts, whatever its own layout is

Coordinates: x offsets are metres from the module's west edge (dx); every y is absolute (a street that rises has no
single street level). A part's optional "sd" is its stand-in: {"z": [z0, z1], "tint": key or "#rrggbb", "needs": a
vocab key or the words of the generated piece, "what": its name}; "sd": false draws none. Every stand-in is recorded for
the report's table of bare places (DIRECTOR_NOTES 54: a shape built by code is a stand-in and is called one).

Deterministic like the rest of the builder: no clock, no random source.
"""
import math

from geom import (TINT, KIT_Z, lamp_post, bollard, bell, signs, door_lamp, _point, BOLLARDS, r4)
import modules as M

# The generated piece a stand-in needs, by key (a chapter's "vocab" overrides a key with its own words).
NEEDS = {
    'slab': 'a stone floor, its edge and underside (generated)',
    'block': 'a stone mass: a wall with its top (generated)',
    'ledge': 'a ledge: a cornice, a sill, a bracket (generated)',
    'water': 'the water: its surface and the walls that hold it (generated)',
    'arch': 'an arch over the way: its vault and the house above (generated)',
    'figure': 'a moving figure on its track (generated)',
    'deck': "a ship's deck: planks, rails, hatches (generated)",
    'hull': "a ship's hull held in the ice (generated)",
    'mast': "a mast with its yards and rigging (generated)",
    'house': 'a house front: wall, windows, a door, eaves (generated)',
    'statue': 'a statue on its plinth (generated)',
    'wheel': 'a great wheel of a clock (generated)',
    'door': 'a door in a wall and the wall over it (generated)',
    'gate': 'a gate and the wall over it (generated)',
    'bridge': 'a bridge leaf: planks and its chains (generated)',
    'exit': 'the door back to the street (generated)',
    'back': 'the back wall of the place (generated)',
    'ceiling': 'the ceiling: beams and vaults (generated)',
    'end': 'the end wall (generated)',
    'machine': 'the clockwork under the floor above (generated)',
    'ice': 'the sea ice: floes, ridges, snow (generated)',
    'gate_walls': 'the walls over the arena\'s gates, so they cannot be jumped (generated)',
}


def _need(pc, key):
    if key in pc.vocab:
        return pc.vocab[key]
    if key in NEEDS:
        return NEEDS[key]
    return key


def _tint(pc, t, default):
    if t is None:
        t = default
    if isinstance(t, str) and t.startswith('#'):
        return t
    return pc.tints.get(t, TINT[t])


def standin(pc, x0, x1, y0, y1, sd, need, tint, what, storey, z=(-0.4, 2.0)):
    """A stand-in box from a part's spec (None: the defaults given; False: none)."""
    if sd is False or x1 - x0 < 1e-6 or y1 - y0 < 1e-6:
        return None
    sd = sd or {}
    z0, z1 = sd.get('z', z)
    return pc.standin_box(x0, x1, y0, y1, z0, z1, _tint(pc, sd.get('tint'), tint), sd.get('what', what),
                          sd.get('storey', storey), _need(pc, sd.get('needs', need)))


def _span(e, keys=('x0', 'x1', 'y')):
    """[a, b, y] or {"x": [a, b], "y": y, ...} -> dict."""
    if isinstance(e, dict):
        d = dict(e)
        if 'x' in d:
            d['x0'], d['x1'] = d['x']
        return d
    return dict(zip(keys, e))


# =================================================================================================
# The parts
# =================================================================================================

def apply(ctx, pc, x0, p):
    """Lays a module's parts (p's lists) from x0. The order is fixed (geometry, dressing, the moving and changing parts,
    the lamps and the kit, loot, the people, the fights' places, the route) so the same description gives the same
    bytes."""
    name = pc.name
    X = lambda v: x0 + float(v)   # noqa: E731

    # ---- floors (solid, walkable; "under": the slab's underside is a ceiling she can stand beneath) ----
    for i, e in enumerate(p.get('floors', [])):
        f = _span(e)
        a, b, y = X(f['x0']), X(f['x1']), float(f['y'])
        what = f.get('what', '%s floor %d' % (name, i + 1))
        pc.floor(a, b, y, safe=f.get('safe', True), sid=f.get('sid'))
        th = float(f.get('slab', 0.45))
        if f.get('under'):
            pc.ceiling(a, b, y - th)
            pc.wall(a, y - th, y)
            pc.wall(b, y - th, y)
        if th > 0.0:
            standin(pc, a, b, y - th, y, f.get('sd'), 'slab', 'facade', what, f.get('storey', 1))
        if f.get('dress'):
            M.dress_walk(ctx, pc, a, b, y, edges=tuple(f.get('edges', (False, False))))
            M.dress_behind(ctx, pc, a, b, y)
        if f.get('reach', True):
            pc.platform(what, a, b, y, f.get('storey', 1))

    # ---- solid blocks (their top a floor, their sides walls) ----
    for i, e in enumerate(p.get('blocks', [])):
        a, b = X(e['x'][0]), X(e['x'][1])
        lo, hi = float(e['y'][0]), float(e['y'][1])
        what = e.get('what', '%s block %d' % (name, i + 1))
        walls = e.get('walls', [True, True])
        pc.floor(a, b, hi, safe=e.get('safe', True))
        if walls[0]:
            pc.wall(a, lo, hi)
        if walls[1]:
            pc.wall(b, lo, hi)
        if e.get('under'):
            pc.ceiling(a, b, lo)
        standin(pc, a, b, lo, hi, e.get('sd'), 'block', 'facade', what, e.get('storey', 1), z=(-0.4, 2.4))
        if e.get('reach', True):
            pc.platform(what, a, b, hi, e.get('storey', 2))

    # ---- one-way ledges ----
    for i, e in enumerate(p.get('ledges', [])):
        f = _span(e)
        a, b, y = X(f['x0']), X(f['x1']), float(f['y'])
        what = f.get('what', '%s ledge %d' % (name, i + 1))
        pc.ledge(a, b, y, safe=f.get('safe', True), sid=f.get('sid'))
        standin(pc, a, b, y - float(f.get('slab', 0.22)), y, f.get('sd'), 'ledge', 'balcony', what, f.get('storey', 2),
                z=(0.0, 1.3))
        if f.get('reach', True):
            pc.platform(what, a, b, y, f.get('storey', 2))

    # ---- slopes (a stair, a ramp, a tilted floe): walkable, drawn as steps ----
    for i, e in enumerate(p.get('slopes', [])):
        a, ya, b, yb = X(e['from'][0]), float(e['from'][1]), X(e['to'][0]), float(e['to'][1])
        what = e.get('what', '%s slope %d' % (name, i + 1))
        pc.slope(a, ya, b, yb, safe=e.get('safe', True))
        base = float(e.get('base', min(ya, yb)))
        n = max(2, int(abs(b - a) / 0.6))
        for k in range(n if e.get('sd') is not False else 0):
            sx0 = a + (b - a) * k / n
            sx1 = a + (b - a) * (k + 1) / n
            sy = ya + (yb - ya) * ((k + 1) / n if yb > ya else k / n)
            standin(pc, min(sx0, sx1), max(sx0, sx1), base, sy, e.get('sd'), 'slab', 'stair', what, e.get('storey', 1),
                    z=(-0.2, 1.4))
        if e.get('reach', True):
            pc.platform(what, min(a, b), max(a, b), 0.5 * (ya + yb), e.get('storey', 1))

    for e in p.get('walls', []):
        pc.wall(X(e[0]), float(e[1]), float(e[2]))
    for e in p.get('ceilings', []):
        pc.ceiling(X(e[0]), X(e[1]), float(e[2]))

    # ---- arches: a mass over the way (its underside the ceiling, its sides walls, its top not hers) ----
    for i, e in enumerate(p.get('arches', [])):
        a, b = X(e['x'][0]), X(e['x'][1])
        c, top = float(e['ceiling']), float(e['top'])
        pc.ceiling(a, b, c)
        pc.wall(a, c, top)
        pc.wall(b, c, top)
        pc.floor(a, b, top, safe=False)
        standin(pc, a, b, c, top, e.get('sd'), 'arch', 'arcade', e.get('what', '%s arch %d' % (name, i + 1)), 1, z=(0.0, 3.0))

    # ---- water (a void: her feet under its surface are set back, A14.2) ----
    for i, e in enumerate(p.get('water', [])):
        a, b = X(e['x'][0]), X(e['x'][1])
        y = float(e['y'])
        bottom = float(e.get('bottom', y - 5.0))
        pc.ground.append({'a': [r4(a), r4(bottom)], 'b': [r4(b), r4(bottom)], 'kind': 'ground', 'safe': False})
        pc.voids.append({'min': [r4(a), r4(bottom)], 'max': [r4(b), r4(y)]})
        for w in e.get('walls', []):
            pc.wall(X(w[0]), bottom, float(w[1]))
        standin(pc, a, b, y - 0.6, y, e.get('sd'), 'water', 'water', e.get('what', '%s water %d' % (name, i + 1)), 1, z=(-1.0, 6.0))

    # ---- stand-ins with no collision: house fronts, statues, towers, the back of a place ----
    for i, e in enumerate(p.get('standins', [])):
        standin(pc, X(e['x'][0]), X(e['x'][1]), float(e['y'][0]), float(e['y'][1]), e, e.get('needs', 'block'),
                e.get('tint', 'facade'), e.get('what', '%s stand-in %d' % (name, i + 1)), e.get('storey', 1),
                z=tuple(e.get('z', (1.45, 2.3))))
    for i, e in enumerate(p.get('houses', [])):
        M.house_front(pc, X(e[0]), X(e[1]), float(e[2]), float(e[3]), '%s house %d' % (name, i + 1), storey=1.5)
    for k, e in enumerate(p.get('discs', [])):
        # a wheel or a dial seen face on (a flattened sphere: no rotation asked of the shell)
        gx, gy, gr = X(e['at'][0]), float(e['at'][1]), float(e['r'])
        pc.static('shape_sphere', gx, gy - gr, float(e.get('z', 3.7)), scale=(2 * gr, 2 * gr, float(e.get('depth', 0.25))),
                  tint=_tint(pc, e.get('tint'), 'dungeon_gear'))
        pc.standins.append({'x0': r4(gx - gr), 'x1': r4(gx + gr), 'y0': r4(gy - gr), 'y1': r4(gy + gr),
                            'what': e.get('what', '%s wheel %d' % (name, k + 1)), 'storey': e.get('storey', 0),
                            'needs': _need(pc, e.get('needs', 'wheel')), 'module': name})

    # ---- the chapter's own scenery along a stretch (walkway pieces, the lane's dressing, the far layer) ----
    for e in p.get('dress', []):
        a, b, y = X(e[0]), X(e[1]), float(e[2])
        if len(e) < 4 or e[3] != 'behind':
            M.dress_walk(ctx, pc, a, b, y)
        M.dress_behind(ctx, pc, a, b, y)

    # ---- moving platforms (integration B: line there and back, circle, arc), drawn by the view ----
    for e in p.get('platforms', []):
        pid = '%s_%s' % (name, e['id'])
        w = float(e.get('width', 1.6))
        path = e.get('path', 'line')
        if path == 'line':
            ax, ay = X(e['a'][0]), float(e['a'][1])
            t = e['travel']
            pc.platforms.append({'id': pid, 'a': [r4(ax), r4(ay)], 'b': [r4(ax + w), r4(ay)],
                                 'travel': [r4(t[0]), r4(t[1])], 'period_steps': int(e['period']),
                                 'phase_steps': int(e.get('phase', 0))})
            pc.reach_platforms.append({'label': 'platform ' + pid, 'x0': r4(ax), 'x1': r4(ax + w), 'y': r4(ay),
                                       'storey': e.get('storey', 2), 'module': name, 'moving': [r4(t[0]), r4(t[1])]})
        else:
            M.gear_turn(pc, pid, X(e['centre'][0]), float(e['centre'][1]), float(e['r']), period=int(e['period']),
                        phase=int(e.get('phase', 0)), width=w, path=path, start_deg=float(e.get('start_deg', -90.0)),
                        sweep_deg=e.get('sweep_deg'), clockwise=bool(e.get('clockwise', False)))
            # gear_turn names its row <prefix>_gear: the description's id is kept
            pc.platforms[-1]['id'] = pid
            pc.reach_platforms[-1]['label'] = 'platform ' + pid
            pc.reach_platforms[-1]['storey'] = e.get('storey', 2)
        if e.get('note'):
            pc.note(X(e['note'][0]), float(e['note'][1]), e['note'][2])

    # ---- warm columns (ruling 28's updrafts: chapter data the lab steps; stage 2b: Hidir's balloon room's shaft) ----
    for e in p.get('columns', []):
        cx0, cx1, top = X(e['x'][0]), X(e['x'][1]), float(e['top_y'])
        pc.updrafts.append({'about': e.get('about', 'a warm column (ruling 28): chapter data stepped by the lab'),
                            'x0': r4(cx0), 'x1': r4(cx1), 'top_y': r4(top), 'up_speed': float(e['up_speed']),
                            'accel': float(e['accel'])})
        pc.note(0.5 * (cx0 + cx1), top + 0.5, 'warm column (to %.1f m)' % top)

    # ---- Lokum's plates and what they hold: doors (open while held) and bridges (there while held) ----
    for e in p.get('plates', []):
        pid = '%s_%s' % (name, e.get('id', 'plate'))
        a, b, y = X(e['x'][0]), X(e['x'][1]), float(e['y'])
        pc.plates.append({'id': pid, 'min': [r4(a), r4(y)], 'max': [r4(b), r4(y + 0.1)]})
        for h in e.get('holds', []):
            if 'door' in h:
                d = h['door']
                did = '%s_%s' % (name, d.get('id', 'door'))
                dx, dy = X(d['at']), float(d.get('y', y))
                dh = float(d.get('h', 3.0))
                pc.barriers.append({'id': did, 'a': [r4(dx), r4(dy)], 'b': [r4(dx), r4(dy + dh)]})
                pc.geometry.append({'id': did, 'kind': 'door', 'plate': pid})
                if 'top' in d:
                    top = float(d['top'])
                    pc.ceiling(dx - 0.35, dx + 0.35, dy + dh)
                    pc.wall(dx - 0.35, dy + dh, top)
                    pc.wall(dx + 0.35, dy + dh, top)
                    standin(pc, dx - 0.35, dx + 0.35, dy + dh, top, d.get('sd'), 'door', 'dungeon_wall',
                            '%s wall over the door' % name, 1)
            if 'bridge' in h:
                d = h['bridge']
                bid = '%s_%s' % (name, d.get('id', 'bridge'))
                row = {'id': bid, 'kind': 'bridge', 'a': [r4(X(d['a'][0])), r4(float(d['a'][1]))],
                       'b': [r4(X(d['b'][0])), r4(float(d['b'][1]))], 'plate': pid}
                if d.get('one_way'):
                    row['one_way'] = True
                pc.geometry.append(row)
                pc.note(0.5 * (X(d['a'][0]) + X(d['b'][0])), max(float(d['a'][1]), float(d['b'][1])) + 0.6,
                        d.get('label', 'bridge (Lokum on the plate)'))
        pc.note(0.5 * (a + b), y + 0.5, 'plate')

    # ---- gates that open to an ability for good (integration B's geometry "ability") ----
    for e in p.get('gates', []):
        gid = '%s_%s' % (name, e.get('id', 'gate'))
        gx, gy = X(e['at']), float(e['y'])
        gh = float(e.get('h', 4.5))
        pc.barriers.append({'id': gid, 'a': [r4(gx), r4(gy)], 'b': [r4(gx), r4(gy + gh)]})
        pc.geometry.append({'id': gid, 'kind': 'door', 'ability': e['ability']})
        if 'top' in e:
            top = float(e['top'])
            pc.ceiling(gx - 0.4, gx + 0.4, gy + gh)
            pc.wall(gx - 0.4, gy + gh, top)
            pc.wall(gx + 0.4, gy + gh, top)
            pc.floor(gx - 0.4, gx + 0.4, top, safe=False)
        standin(pc, gx - 0.5, gx + 0.5, gy, gy + gh, e.get('sd'), 'gate', 'gate', '%s gate' % name, 2, z=(-0.6, 1.0))
        pc.note(gx, gy + gh + 0.6, e.get('label', 'gate (%s)' % e['ability']))

    # ---- cracked floors (the slam) and hazards ----
    for e in p.get('cracked', []):
        M.cracked_floor(pc, '%s_%s' % (name, e.get('id', 'slab')), X(e['x'][0]), X(e['x'][1]), float(e['y']))
    for i, e in enumerate(p.get('hazards', [])):
        hid = '%s_%s' % (name, e.get('id', 'hazard_%d' % (i + 1)))
        M.hazard(pc, hid, X(e['x'][0]), X(e['x'][1]), float(e['y']), h=float(e.get('h', 0.3)), pogo=bool(e.get('pogo', False)))
        standin(pc, X(e['x'][0]), X(e['x'][1]), float(e['y']), float(e['y']) + float(e.get('h', 0.3)), e.get('sd'),
                e.get('needs', 'a hazard (generated)'), '#6B4A33', '%s hazard' % name, 1, z=(-0.4, 0.8))
        if e.get('ember'):
            pc.ember_strips.append((X(e['x'][0]), X(e['x'][1])))

    # ---- lamps (posts with their lanterns: the play line's kit) and ground lamps ----
    for e in p.get('lamps', []):
        post, lan = ctx.post_assets(full=not e.get('plain', False))
        lamp_post(pc, e.get('thing', '%s_%s_post' % (name, e['id'])), X(e['at'][0]), float(e['at'][1]), post, lan, e)
    for e in p.get('ground_lamps', []):
        M.ground_lamp(pc, e['id'], X(e['at'][0]), float(e['at'][1]), lit=bool(e.get('lit', False)), hour=e.get('hour'))
    for i, e in enumerate(p.get('bollards', [])):
        bollard(pc, '%s_bollard_%d' % (name, i + 1), X(e[0]), float(e[1]), BOLLARDS[(ctx.n('bollard') - 1) % 3])
    for i, e in enumerate(p.get('bells', [])):
        bell(pc, '%s_bell_%d' % (name, i + 1), X(e[0]), float(e[1]), e[2] if len(e) > 2 else 'lane')
    for i, e in enumerate(p.get('signs', [])):
        boards = [('pk_board_sign_1', -0.75), ('pk_board_sign_2', 0.75)] if len(e) < 3 else [(e[2], 0.4)]
        signs(pc, '%s_sign_%d' % (name, i + 1), X(e[0]), float(e[1]), boards)
    for i, e in enumerate(p.get('door_lamps', [])):
        door_lamp(pc, '%s_door_lamp_%d' % (name, i + 1), X(e[0]), float(e[1]), e[2])

    # ---- loot ----
    for i, e in enumerate(p.get('crates', [])):
        M.crate(pc, '%s_crate_%d' % (name, i + 1), X(e[0]), float(e[2]), e[1])
    for i, e in enumerate(p.get('niches', [])):
        nid = '%s_niche' % name if len(p['niches']) == 1 else '%s_niche_%d' % (name, i + 1)
        M.niche(pc, nid, X(e['at'][0]), float(e['at'][1]), e['loot'], e['storey'], charm=e.get('charm'))
    for i, e in enumerate(p.get('bulbs', [])):
        M.bulb(pc, '%s_bulb_%d' % (name, i + 1), X(e[0]), float(e[1]))
    if p.get('bulb_note'):
        pc.note(X(p['bulb_note'][0]), float(p['bulb_note'][1]), p['bulb_note'][2])

    # ---- the people and the houses ----
    if 'seam' in p:
        s = dict(p['seam'])
        sy = float(s.pop('y', 0.0))
        s['at'] = [r4(X(s['at'])), r4(sy)]
        ch = s.pop('channel', None)
        if ch is not None:
            # the small memory room's own Time Bridge (presentation: the shell lays it in live play) over a slipway
            pc.pit(X(ch[0]), X(ch[1]), sy, floor_y=sy - 3.0, void_top=sy - 1.2)
            s['bridge'] = [r4(X(ch[0])), r4(X(ch[1])), r4(sy)]
        pc.seams.append(s)
    if 'townsperson' in p:
        t = dict(p['townsperson'])
        t['x'] = r4(X(t.pop('at')))
        pc.townsperson = t
    if 'pigeon' in p:
        pc.pigeon = [X(p['pigeon'][0]), X(p['pigeon'][1]), float(p['pigeon'][2])]
    if 'start' in p:
        pc.start = [r4(X(p['start'][0])), r4(float(p['start'][1]))]
    if 'lokum' in p:
        pc.lokum = [r4(X(p['lokum'][0])), r4(float(p['lokum'][1]))]
    if 'west_wall' in p:
        pc.wall(x0, float(p['west_wall'][0]), float(p['west_wall'][1]))
    if 'east_wall' in p:
        pc.wall(X(p['east_wall'][0]), float(p['east_wall'][1]), float(p['east_wall'][2]))

    # ---- a keeper's or a guardian's arena ----
    if 'arena' in p:
        arena(ctx, pc, x0, p['arena'])

    # ---- the dungeon's entry, Memory Bell and exit ----
    if 'entry' in p:
        pc.dungeon_entry = [r4(X(p['entry'][0])), r4(float(p['entry'][1]))]
    if 'memory_bell' in p:
        b = p['memory_bell']
        bx, by = X(b['at'][0]), float(b['at'][1])
        bid = b.get('point', 'memory_bell')
        dy = float(b.get('dy', 1.6))
        pc.points.append(_point(bid, 'bell', bx, by + dy, True, False, 0.05, 'bronze'))
        pc.kit.append({'asset': 'pk_dio_bell', 'thing': 'memory_bell', 'role': 'bell', 'pos': [r4(bx), r4(by + dy + 0.28), KIT_Z],
                       'point': bid, 'marks': []})
        pc.bell = {'point': bid, 'ability': b['ability'], 'cores': int(b.get('cores', 1)),
                   'bridge': b.get('bridge_id', 'time_bridge'), 'reach': float(b.get('reach', 1.5)),
                   'reach_up': float(b.get('reach_up', 3.0))}
        pc.note(bx, by + dy + 0.8, 'the Memory Bell')
    if 'exit' in p:
        ex, ey = X(p['exit'][0]), float(p['exit'][1])
        pc.dungeon_door = [r4(ex), r4(ey)]
        standin(pc, ex - 0.7, ex + 0.7, ey, ey + 2.4, p.get('exit_sd'), 'exit', '#2E241A', '%s exit door' % name, 3, z=(1.6, 2.0))
        pc.note(ex, ey + 2.9, 'exit door (E)')

    # ---- the chapter's end ----
    if 'tower_lamp' in p:
        pc.tower_lamp = p['tower_lamp']
    if 'gate' in p:
        pc.gate = [r4(X(p['gate'][0])), r4(float(p['gate'][1]))]

    for e in p.get('notes', []):
        pc.note(X(e[0]), float(e[1]), e[2])
    # ---- the critical path through it: [label, dx, y, note, stage] in the order she walks it ----
    for e in p.get('route', []):
        pc.waypoint(e[0], X(e[1]), float(e[2]), stage=int(e[4]) if len(e) > 4 else 0, note=e[3] if len(e) > 3 else '')


def arena(ctx, pc, x0, a):
    """A keeper's arena (role "keeper": the chapter's, REWORK 5.7) or a memory guardian's (role "guardian", 10): the
    gates' x, its floor, where the fight begins (enter: near the west gate she comes from the west, near the east gate
    from the east: st_boss arena_entered), the keeper's home; optionally the ability its gate requires (V: the seal), the
    warm columns it turns on, walls over the gates up to "over" (so the gates cannot be jumped), a hall over it."""
    X = lambda v: x0 + float(v)   # noqa: E731
    g0, g1 = X(a['gates'][0]), X(a['gates'][1])
    fy = float(a['y'])
    row = {'keeper': a['keeper'], 'x0': r4(g0), 'x1': r4(g1), 'floor_y': r4(fy), 'enter_x': r4(X(a['enter'])),
           'home': [r4(X(a['home'])), r4(fy)]}
    if a.get('requires'):
        row['requires'] = a['requires']
    if a.get('updrafts'):
        row['updrafts'] = [{'x0': r4(X(u[0])), 'x1': r4(X(u[1])), 'top_y': r4(fy + u[2]), 'up_speed': float(u[3]),
                            'accel': float(u[4])} for u in a['updrafts']]
    gate_h = float(a.get('gate_h', 4.5))
    if 'over' in a:
        top = float(a['over'])
        for gx in (g0, g1):
            pc.ceiling(gx - 0.3, gx + 0.3, fy + gate_h)
            pc.wall(gx - 0.3, fy + gate_h, top)
            pc.wall(gx + 0.3, fy + gate_h, top)
            standin(pc, gx - 0.3, gx + 0.3, fy + gate_h, top, a.get('over_sd'), 'gate_walls', 'tower',
                    '%s wall over the gate' % pc.name, 1, z=(0.0, 4.0))
    if 'roof' in a:
        pc.ceiling(g0 + 0.3, g1 - 0.3, float(a['roof']))
    for sd in a.get('sds', []):
        standin(pc, X(sd['x'][0]), X(sd['x'][1]), float(sd['y'][0]), float(sd['y'][1]), sd, sd.get('needs', 'back'),
                sd.get('tint', 'arena'), sd.get('what', '%s arena' % pc.name), 1, z=tuple(sd.get('z', (3.4, 4.0))))
    if a.get('role', 'keeper') == 'keeper':
        pc.arena = row
        pc.note(0.5 * (g0 + g1), fy + 3.6, "keeper's arena (21 m camera)")
    else:
        pc.guardian = row
        pc.note(0.5 * (g0 + g1), fy + 3.6, "the guardian's arena")


# =================================================================================================
# The modules
# =================================================================================================

def set_piece(ctx, name, x0, y0, p):
    """A stretch of a chapter described by its parts and its route (see apply). p: length (its east edge), "piece" (the
    set piece's name: clock_square, stone_bridge, ...), the parts."""
    L = float(p['length'])
    pc = ctx.piece(name, x0, x0 + L)
    apply(ctx, pc, x0, p)
    pc.exit_y = float(p.get('exit_y', y0))
    return pc


def terraces(ctx, name, x0, y0, p):
    """A street that climbs in terraces (Prague's castle alleys): steps [[dx0, dx1, y], ...] west to east, each a solid
    block from `base` to its top (its west face a wall: a jump up), the terraces' house fronts behind, and set_piece's
    parts on top (foes on the steps, crates, the lamp, the gate). p: length, base, steps, sd (the steps' stand-in)."""
    L = float(p['length'])
    pc = ctx.piece(name, x0, x0 + L)
    base = float(p.get('base', y0))
    prev = None
    for i, (a, b, y) in enumerate(p['steps']):
        what = '%s terrace %d' % (name, i + 1)
        ax, bx = x0 + float(a), x0 + float(b)
        pc.floor(ax, bx, float(y))
        lo = base if prev is None else min(prev, float(y))
        hi = float(y) if prev is None else max(prev, float(y))
        if hi - lo > 1e-6:
            pc.wall(ax, lo, hi)          # the step's face (a jump up; going back down it is a drop)
        standin(pc, ax, bx, base - 0.6, float(y), p.get('sd'), 'steps', 'stair', what, 1, z=(-0.6, 1.6))
        pc.platform(what, ax, bx, float(y), 1)
        prev = float(y)
    apply(ctx, pc, x0, p)
    pc.exit_y = float(p['steps'][-1][2])
    return pc


def ship(ctx, name, x0, y0, p):
    """A ship held in the sea ice (Kuzey's frozen fleet): its hull a solid mass from the ice to its deck (its sides too
    high to jump from the ice: she comes up a gangway, a net or from the next deck), the deck, a raised castle at one
    end, masts with yards (one-way, storey 3) and a crow's nest, a net of one-way rungs on a side; set_piece's parts on
    top. p: length, hull [dx0, dx1], ice (the ice's level), deck (y), castle {x [dx0, dx1], y}, masts [{at, yards
    [[dx0, dx1, y]], nest [dx0, dx1, y], top}], net {side, rungs [y, ...]}, sd_hull, sd_deck."""
    L = float(p['length'])
    pc = ctx.piece(name, x0, x0 + L)
    h0, h1 = x0 + float(p['hull'][0]), x0 + float(p['hull'][1])
    ice = float(p['ice'])
    deck = float(p['deck'])
    # the deck where no castle stands on it (a castle is solid from the hull: no pocket under it), the hull's sides up to
    # the deck or, at a castle's end, up to the castle's top
    spans = [(h0, h1)]
    west_top, east_top = deck, deck
    if 'castle' in p:
        c = p['castle']
        cx0, cx1, cy = x0 + float(c['x'][0]), x0 + float(c['x'][1]), float(c['y'])
        spans = [(a, b) for a, b in ((h0, cx0), (cx1, h1)) if b - a > 0.05]
        pc.floor(cx0, cx1, cy)
        if cx0 > h0 + 0.05:
            pc.wall(cx0, deck, cy)
        else:
            west_top = cy
        if cx1 < h1 - 0.05:
            pc.wall(cx1, deck, cy)
        else:
            east_top = cy
        standin(pc, cx0, cx1, deck, cy, c.get('sd'), 'deck', 'hull', name + ' castle', 2, z=(-1.0, 1.6))
        pc.platform(name + ' castle', cx0, cx1, cy, 2)
    for a, b in spans:
        pc.floor(a, b, deck)
        pc.platform(name + ' deck', a, b, deck, 2)
    pc.wall(h0, ice - 0.2, west_top)
    pc.wall(h1, ice - 0.2, east_top)
    standin(pc, h0, h1, ice - 0.8, deck - 0.35, p.get('sd_hull'), 'hull', 'hull', name + ' hull', 1, z=(-1.2, 1.8))
    standin(pc, h0 - 0.1, h1 + 0.1, deck - 0.35, deck, p.get('sd_deck'), 'deck', 'deck', name + ' deck', 2, z=(-1.3, 1.9))
    for k, m in enumerate(p.get('masts', [])):
        mx = x0 + float(m['at'])
        top = float(m.get('top', deck + 8.0))
        standin(pc, mx - 0.15, mx + 0.15, deck, top, m.get('sd'), 'mast', 'mast', '%s mast %d' % (name, k + 1), 3, z=(0.4, 0.7))
        for j, yd in enumerate(m.get('yards', [])):
            a, b, y = x0 + float(yd[0]), x0 + float(yd[1]), float(yd[2])
            pc.ledge(a, b, y)
            standin(pc, a, b, y - 0.18, y, None, 'mast', 'mast', '%s mast %d yard %d' % (name, k + 1, j + 1), 3, z=(0.2, 0.8))
            pc.platform('%s yard %d.%d' % (name, k + 1, j + 1), a, b, y, 3)
        if 'nest' in m:
            a, b, y = x0 + float(m['nest'][0]), x0 + float(m['nest'][1]), float(m['nest'][2])
            pc.ledge(a, b, y)
            standin(pc, a, b, y - 0.5, y + 0.6, None, 'mast', 'hull', "%s crow's nest" % name, 3, z=(0.0, 1.0))
            pc.platform("%s crow's nest" % name, a, b, y, 3)
    if 'net' in p:
        n = p['net']
        side = n.get('side', 'west')
        for j, y in enumerate(n['rungs']):
            if side == 'west':
                a, b = h0 - 1.2, h0
            else:
                a, b = h1, h1 + 1.2
            pc.ledge(a, b, float(y))
            standin(pc, a, b, float(y) - 0.12, float(y), None, 'net', '#8A7A5E', '%s net %d' % (name, j + 1), 1.5, z=(-0.3, 0.1))
            pc.platform('%s net %d' % (name, j + 1), a, b, float(y), 1.5)
    apply(ctx, pc, x0, p)
    pc.exit_y = float(p.get('exit_y', deck))
    return pc


def dungeon_room(ctx, name, x0, y0, p):
    """A memory dungeon's shell (REWORK 10): its end walls, back wall, ceiling, the memory's dressing on the back wall
    (wheels, dials, shelves as discs and boxes), the entry (where the seam house's door places her) and its entry lamp;
    the room's own layout comes as set_piece's parts (floors, ledges, platforms, the plate and its door, the fights, the
    pogo chain, the guardian's arena, the Memory Bell, the exit, the route). p: length, ceiling_y, floor_y (the lowest
    floor's level, for the end walls), entry [dx, y], entry_lamp {id, at [dx, y]}, back (sd), the parts."""
    L = float(p['length'])
    pc = ctx.piece(name, x0, x0 + L)
    top = float(p.get('ceiling_y', 14.5))
    low = float(p.get('floor_y', 0.0))
    pc.wall(x0, low - 2.0, top + 1.0)
    pc.wall(x0 + L, low - 2.0, top + 1.0)
    pc.ceiling(x0, x0 + L, top)
    standin(pc, x0 - 6.0, x0 + L + 6.0, low - 4.0, top + 8.0, p.get('back'), 'dg_back', 'dungeon_wall', name + ' back wall', 0,
            z=(4.0, 6.0))
    standin(pc, x0 - 1.0, x0 + L + 1.0, top, top + 1.2, p.get('ceiling_sd'), 'dg_ceiling', 'dungeon_wall', name + ' ceiling', 0,
            z=(-1.0, 4.0))
    standin(pc, x0 - 1.0, x0, low - 2.0, top + 1.0, p.get('end_sd'), 'dg_end', 'dungeon_wall', name + ' west wall', 0, z=(-1.0, 6.0))
    standin(pc, x0 + L, x0 + L + 1.0, low - 2.0, top + 1.0, p.get('end_sd'), 'dg_end', 'dungeon_wall', name + ' east wall', 0,
            z=(-1.0, 6.0))
    ent = p['entry']
    pc.dungeon_entry = [r4(x0 + float(ent[0])), r4(float(ent[1]))]
    if 'entry_lamp' in p:
        lp = p['entry_lamp']
        M.ground_lamp(pc, lp['id'], x0 + float(lp['at'][0]), float(lp['at'][1]))
    apply(ctx, pc, x0, p)
    pc.exit_y = low
    return pc


MODULES_B = {'set_piece': set_piece, 'terraces': terraces, 'ship': ship, 'dungeon_room': dungeon_room}
