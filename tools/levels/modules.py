"""The level builder's modules (REWORK_2026_12.md section 11; the brief's item 1). Each module is a function
`module(ctx, name, x0, y0, p) -> Piece`: it lays its stretch of the chapter from x0 (the street's level y0 at its west
edge) and returns what it placed, its east edge (piece.x1) and the level its east edge leaves the street at
(piece.exit_y). p: the module's parameters from the chapter description (every key optional unless said).

Street modules (the street, storey 1 at y = 0, and what rises over it):
  street_run          a stretch of street: its lamp, iron, crates, an optional low balcony with a reward
  moth_lamp_square    a square with lit lamps and moths that hunt light (REWORK 5.6), its checkpoint lamp
  beetle_gate         a beetle in a narrow way (an arcade, a low ceiling) and a moth at its mouth
  lokum_plate_door    a door across the street held open by Lokum's shell on a weight plate (REWORK 9)
  stair_up            a stair from the street to a raised landing (storey 1.5) with its checkpoint lamp
  balcony_run         one-way balconies over a lower lane (storey 2), the lane below with a seam house
  roof_run            roofs over water with gaps (storey 2): a plain gap, the crow gap, the dash gap; a hidden passage
                      and niche over them (storey 3); the drop to the next square
  forge_square        the townsperson, the forge's lamp, crates, a pigeon (no foes: a rest)
  seam_house          the house that opens the memory dungeon, the chasm its Time Bridge spans, the street's niche
  ember_run           an arcade with rusted teeth along its floor under a low ceiling: Kor Atilmasi (the dash
                      that cannot be hit) crosses it unharmed; a fight at its east mouth
  keeper_arena        the clock tower's hall: its checkpoint lamp, the keeper's arena between two gates
  tower_climb         the tower's ledges up to the summit lamp (the chapter's end, ruling 16) and the gate
Dungeon modules (a region of the same file; REWORK 10):
  dungeon_hall        storey A: the entry, its lamp, the first fight, the gear-platform climb
  dungeon_gallery     storey B: the pogo chain of hanging bulbs over the drop, Lokum's plate door, the climb to C
  dungeon_crown       storey C: the second fight (an elder), the guardian's arena, the Memory Bell, the exit

The generic modules named by the brief are these functions too: `pogo_chain`, `crow_gap`, `hidden_niche`,
`gear_climb` are helpers the modules above call (and the tests call directly).
"""
from geom import (Piece, STREET, TINT, KIT_Z, vary, lamp_post, bollard, bell, signs, door_lamp, _point,
                  POSTS, LANTERNS, BOLLARDS)


# =================================================================================================
# The build context: the chapter's scenery palette and counters (ids are unique per chapter)
# =================================================================================================

class Ctx:
    def __init__(self, desc):
        self.desc = desc
        self.seed = int(desc.get('seed', 1))
        sc = desc.get('scenery', {})
        self.walk = sc.get('walk', [])                  # the walkway's pieces in turn (scenery ids)
        self.walk_step = float(sc.get('walk_step', 4.3))
        self.edge = sc.get('edge')                      # a walkway's end at a drop (cliff_end)
        self.edge_in = float(sc.get('edge_in', 1.1))
        self.stair = sc.get('stair')                    # a low stair (0.6 m)
        self.behind = sc.get('behind', [])              # dressing behind the lane: [{asset, z}]
        self.behind_step = float(sc.get('behind_step', 4.6))
        self.counters = {}
        self.posts = 0
        self.module_index = 0

    def n(self, kind):
        self.counters[kind] = self.counters.get(kind, 0) + 1
        return self.counters[kind]

    def post_assets(self, full=True):
        i = self.posts
        self.posts += 1
        posts = POSTS[:3] if full else POSTS[3:]
        return posts[i % len(posts)], LANTERNS[i % len(LANTERNS)]


# =================================================================================================
# Shared helpers: the walkway's scenery, the lane's dressing, foes and breakables as data
# =================================================================================================

def dress_walk(ctx, pc, x0, x1, y, edges=(False, False)):
    """The chapter's walkway pieces along [x0, x1] at y (their tops are the floor), edge pieces at drops."""
    if not ctx.walk or x1 - x0 < 1.0:
        return
    step = ctx.walk_step
    n = max(1, int((x1 - x0) / step + 0.5))
    w = (x1 - x0) / n
    for i in range(n):
        cx = x0 + (i + 0.5) * w
        asset = ctx.walk[(int(cx * 7.0) + i) % len(ctx.walk)]
        pc.static(asset, cx, y, 0.0)
    if ctx.edge:
        if edges[0]:
            pc.static(ctx.edge, x0 + ctx.edge_in, y, 0.0)
        if edges[1]:
            pc.static(ctx.edge, x1 - ctx.edge_in, y, 0.0)


def dress_behind(ctx, pc, x0, x1, y, every=None):
    """The lane's dressing behind her (parapets and planters, at their depth), in turn along [x0, x1]."""
    if not ctx.behind or x1 - x0 < 1.5:
        return
    step = every or ctx.behind_step
    x = x0 + 0.5 * step
    i = 0
    while x < x1 - 0.4:
        b = ctx.behind[(i + int(x)) % len(ctx.behind)]
        jitter = vary(ctx.seed, int(x * 10), -0.35, 0.35)
        pc.static(b['asset'], x + jitter, y, float(b['z']))
        x += step
        i += 1


def foe(pc, fid, kind, x, y, hour='05:17', patrol=None, pair=None, elder=False, fragment=False):
    f = {'id': fid, 'kind': kind, 'at': [round(x, 4), round(y, 4)]}
    if elder:
        f['elder'] = True
    if patrol is not None:
        f['patrol'] = [round(patrol[0], 4), round(patrol[1], 4)]
    if hour:
        f['hour'] = hour
    if fragment:
        f['fragment'] = True
    if pair is not None:
        f['pair'] = pair
    pc.foes.append(f)
    return f


def crate(pc, cid, x, y, loot):
    pc.breakables.append({'id': cid, 'kind': 'crate', 'at': [round(x, 4), round(y, 4)], 'loot': int(loot)})


def niche(pc, nid, x, y, loot, storey, charm=None):
    """A hidden niche (a breakable that holds 15 - 30 sparks, REWORK 8.1): she breaks it with the staff. `charm`: the key
    of a found charm it also holds, given once when it breaks (REWORK 8.3: Ayna Dislisi in II, Agir Cekic Carki in III,
    Son Nefes Cani in IV; integration B's `breakables[].charm`; build.py checks the key against gear.json)."""
    b = {'id': nid, 'kind': 'niche', 'at': [round(x, 4), round(y, 4)], 'loot': int(loot)}
    r = {'id': nid, 'x': round(x, 4), 'y': round(y, 4), 'storey': storey, 'module': pc.name}
    if charm:
        b['charm'] = charm
        r['charm'] = charm
    pc.breakables.append(b)
    pc.reach_niches.append(r)


def bulb(pc, bid, x, y):
    pc.bulbs.append({'id': bid, 'at': [round(x, 4), round(y, 4)]})


def hazard(pc, hid, x0, x1, y, h=0.3, pogo=False):
    pc.hazards.append({'id': hid, 'min': [round(x0, 4), round(y, 4)], 'max': [round(x1, 4), round(y + h, 4)], 'pogo': pogo})


def ground_lamp(pc, lid, x, y, lit=False, hour=None):
    g = {'id': lid, 'x': round(x, 4), 'y': round(y, 4)}
    if lit:
        g['lit'] = True
        g['hour'] = hour
    pc.ground_lamps.append(g)


def balcony(pc, x0, x1, y, what='a balcony', storey=2, depth=(0.0, 1.3)):
    """A one-way balcony (a ledge) and its stand-in slab (no generated balcony exists yet)."""
    pc.ledge(x0, x1, y)
    pc.standin_box(x0, x1, y - 0.22, y, depth[0], depth[1], TINT['balcony'], what, storey,
                   'a wooden balcony with its brackets and its underside (generated)')
    pc.platform(what, x0, x1, y, storey)


HOUSE_NEEDS = 'a house front of the street a balcony hangs on: wall, windows, a door, eaves (generated)'
HOUSE_Z = (1.45, 2.3)    # behind the planters and parapets (z <= 1.38), before the seam houses (z 4.1 - 5.1)


def house_front(pc, x0, x1, y0, y1, what, storey=1.5):
    """A house front behind the walking plane that a street balcony hangs on (so no balcony floats): no collision (she
    never touches it), a stand-in until its piece is generated."""
    pc.standin_box(x0, x1, y0, y1 - 0.3, HOUSE_Z[0], HOUSE_Z[1], TINT['house'], what, storey, HOUSE_NEEDS)
    pc.standin_box(x0 - 0.15, x1 + 0.15, y1 - 0.3, y1, HOUSE_Z[0] - 0.1, HOUSE_Z[1] + 0.1, TINT['facade_top'],
                   what + ' (eaves)', storey, HOUSE_NEEDS)


def street_balcony(pc, name, x0, y0, b):
    """A street module's balcony {x0, x1, y, crate [dx, loot], house (default true), house_top}: the ledge, its crate,
    and the house front it hangs on (0.8 m wider each side, up to house_top, default 3.4 m over the balcony)."""
    balcony(pc, x0 + b['x0'], x0 + b['x1'], y0 + b['y'], what='%s balcony' % name, storey=1.5)
    if 'crate' in b:
        crate(pc, '%s_balcony_crate' % name, x0 + b['crate'][0], y0 + b['y'], b['crate'][1])
    if b.get('house', True):
        house_front(pc, x0 + b['x0'] - 0.8, x0 + b['x1'] + 0.8, y0, y0 + float(b.get('house_top', b['y'] + 3.4)),
                    '%s house' % name)


def building(pc, x0, x1, y0, y1, what, storey=2, roof_needs='a house of the street: facade, roof edge (generated)'):
    """A solid building block rising from y0 to its roof y1: walls both sides, the roof a floor; stand-in boxes."""
    pc.block(x0, x1, y0, y1)
    pc.standin_box(x0, x1, y0, y1 - 0.25, 0.2, 3.0, TINT['facade'], what, storey, roof_needs)
    pc.standin_box(x0 - 0.1, x1 + 0.1, y1 - 0.25, y1, 0.0, 3.1, TINT['facade_top'], what + ' (roof edge)', storey, roof_needs)
    pc.platform(what, x0, x1, y1, storey)


# =================================================================================================
# Generic pieces the brief names (each also used inside the modules below)
# =================================================================================================

def pogo_chain(pc, prefix, x_from, x_to, y_floor, count, bulb_y):
    """A chain of hanging pogo bulbs over the drop between x_from and x_to (REWORK 5.3, 10): `count` bulbs evenly
    spaced, bulb_y high. The drop itself is the caller's (a pit, or a hole over a lower storey)."""
    span = x_to - x_from
    for i in range(count):
        bx = x_from + span * (i + 1) / (count + 1)
        bulb(pc, '%s_bulb_%d' % (prefix, i + 1), bx, bulb_y)
    pc.note(0.5 * (x_from + x_to), bulb_y + 1.2, 'pogo chain (%d bulbs)' % count)


def crow_gap(pc, prefix, x_lip, x_far, y, crow_x, crow_y, hour='05:17'):
    """A long gap she jumps (and double jumps) under one smoke crow circling over it (REWORK 5.6)."""
    foe(pc, prefix + '_crow', 'crow', crow_x, crow_y, hour=hour)
    pc.note(0.5 * (x_lip + x_far), y + 1.0, 'crow gap %.1f m' % (x_far - x_lip))


def hidden_niche(pc, prefix, x0, x1, y, niche_x, loot, storey, what='a hidden passage', charm=None):
    """A passage on a top storey (a one-way ledge) ending in a niche she breaks for sparks (and a found charm)."""
    balcony(pc, x0, x1, y, what=what, storey=storey)
    niche(pc, prefix + '_niche', niche_x, y, loot, storey, charm=charm)


def gear_climb(pc, prefix, x0, y_low, y_high, period=240, phase=0, width=1.6):
    """A gear platform moving straight up and down between y_low and y_high (the turning path is integration B's;
    until it lands the gear moves on a line: st_play's there-and-back), drawn by the view (pk_prop_gear_platform)."""
    pid = prefix + '_gear'
    pc.platforms.append({'id': pid, 'a': [round(x0, 4), round(y_low, 4)], 'b': [round(x0 + width, 4), round(y_low, 4)],
                         'travel': [0, round(y_high - y_low, 4)], 'period_steps': int(period), 'phase_steps': int(phase)})
    pc.reach_platforms.append({'label': 'gear platform ' + pid, 'x0': round(x0, 4), 'x1': round(x0 + width, 4),
                               'y': round(y_low, 4), 'storey': 0, 'module': pc.name, 'moving': [0.0, round(y_high - y_low, 4)]})
    return pid


# =================================================================================================
# Street modules
# =================================================================================================

def street_run(ctx, name, x0, y0, p):
    """A stretch of street. p: length, start (her start x offset), lokum (his start offset), lamp {at, lit, hour,
    kindled, takes}, bollards [offsets], crates [[offset, loot]], balcony {x0, x1, y, crate [offset, loot]},
    west_wall (true at the chapter's west end), bell {at, kind}, signs {at}."""
    L = float(p.get('length', 14.0))
    pc = Piece(name, x0, x0 + L)
    pc.floor(x0, x0 + L, y0)
    if p.get('west_wall'):
        pc.wall(x0, y0 - 6.0, y0 + 16.0)
    dress_walk(ctx, pc, x0, x0 + L, y0)
    dress_behind(ctx, pc, x0, x0 + L, y0)
    if 'start' in p:
        pc.start = [x0 + p['start'], y0]
        pc.waypoint('start', x0 + p['start'], y0)
    if 'lokum' in p:
        pc.lokum = [x0 + p['lokum'], y0]
    if 'lamp' in p:
        lp = p['lamp']
        post, lan = ctx.post_assets(full=True)
        lamp_post(pc, lp.get('thing', '%s_post' % name), x0 + lp['at'], y0, post, lan, lp)
        if lp.get('waypoint', True):
            pc.waypoint('lamp ' + lp['id'], x0 + lp['at'] - 1.1, y0)
    for i, b in enumerate(p.get('bollards', [])):
        bollard(pc, '%s_bollard_%d' % (name, i + 1), x0 + b, y0, BOLLARDS[(ctx.n('bollard') - 1) % 3])
    for i, c in enumerate(p.get('crates', [])):
        crate(pc, '%s_crate_%d' % (name, i + 1), x0 + c[0], y0, c[1])
    if 'bell' in p:
        bell(pc, '%s_bell' % name, x0 + p['bell']['at'], y0, p['bell'].get('kind', 'lane'))
    if 'signs' in p:
        signs(pc, '%s_sign' % name, x0 + p['signs']['at'], y0, [('pk_board_sign_1', -0.75), ('pk_board_sign_2', 0.75)])
    if 'balcony' in p:
        street_balcony(pc, name, x0, y0, p['balcony'])
    pc.platform(name + ' street', x0, x0 + L, y0, 1)
    pc.exit_y = y0
    return pc


def moth_lamp_square(ctx, name, x0, y0, p):
    """A square: a lamp already lit (the moths' prey), the checkpoint lamp, a pair of moths that hunt light, a bell,
    signs, bollards, crates, pogo bulbs over it, an optional morning lamp (it takes only a morning hour: a moth's 05:17
    on a capped staff lights it; REWORK 5.0). p: length, lit_lamp {...}, lamp {...}, morning_lamp {...}, moths
    [[dx, y]], bell, signs, bollards, crates, bulbs [[dx, y]], balcony."""
    L = float(p.get('length', 20.0))
    pc = Piece(name, x0, x0 + L)
    pc.floor(x0, x0 + L, y0)
    dress_walk(ctx, pc, x0, x0 + L, y0)
    dress_behind(ctx, pc, x0, x0 + L, y0)
    for key in ('lit_lamp', 'lamp', 'morning_lamp'):
        if key in p:
            lp = p[key]
            post, lan = ctx.post_assets(full=key != 'morning_lamp')
            lamp_post(pc, lp.get('thing', '%s_%s' % (name, key)), x0 + lp['at'], y0, post, lan, lp)
            if key == 'lamp':
                pc.waypoint('lamp ' + lp['id'], x0 + lp['at'] - 1.1, y0)
    pair = ctx.n('pair')
    for i, m in enumerate(p.get('moths', [])):
        foe(pc, '%s_moth_%d' % (name, i + 1), 'moth', x0 + m[0], y0 + m[1], pair=pair if len(p['moths']) == 2 else None)
    if 'bell' in p:
        bell(pc, '%s_bell' % name, x0 + p['bell']['at'], y0, p['bell'].get('kind', 'street'))
    if 'signs' in p:
        signs(pc, '%s_sign' % name, x0 + p['signs']['at'], y0, [('pk_board_sign_1', -0.75), ('pk_board_sign_2', 0.75)])
    for i, b in enumerate(p.get('bollards', [])):
        bollard(pc, '%s_bollard_%d' % (name, i + 1), x0 + b, y0, BOLLARDS[(ctx.n('bollard') - 1) % 3])
    for i, c in enumerate(p.get('crates', [])):
        crate(pc, '%s_crate_%d' % (name, i + 1), x0 + c[0], y0, c[1])
    for i, b in enumerate(p.get('bulbs', [])):
        bulb(pc, '%s_bulb_%d' % (name, i + 1), x0 + b[0], y0 + b[1])
    if 'balcony' in p:
        street_balcony(pc, name, x0, y0, p['balcony'])
    pc.platform(name + ' square', x0, x0 + L, y0, 1)
    pc.note(x0 + 0.5 * L, y0 + 3.6, 'moths hunt the lit lamp')
    pc.exit_y = y0
    return pc


def beetle_gate(ctx, name, x0, y0, p):
    """A beetle patrolling a narrow way under an arcade (a low ceiling: she cannot jump over it; her ways in are the
    dash behind it, a pogo, Lokum's shell, a parried claw: REWORK 5.6), and a moth at its east mouth. p: length,
    arcade [dx0, dx1, ceiling], beetle {at, patrol}, moth [dx, y], crates."""
    L = float(p.get('length', 10.0))
    pc = Piece(name, x0, x0 + L)
    pc.floor(x0, x0 + L, y0)
    dress_walk(ctx, pc, x0, x0 + L, y0)
    a0, a1, ceil = p.get('arcade', [1.5, L - 1.5, 2.2])
    top = y0 + float(p.get('arcade_top', 6.0))
    # the arcade: a solid mass over the way (its underside the ceiling, its sides walls); its top is not reachable
    pc.ceiling(x0 + a0, x0 + a1, y0 + ceil)
    pc.wall(x0 + a0, y0 + ceil, top)
    pc.wall(x0 + a1, y0 + ceil, top)
    pc.floor(x0 + a0, x0 + a1, top, safe=False)
    pc.standin_box(x0 + a0, x0 + a1, y0 + ceil, top, 0.0, 3.0, TINT['arcade'], name + ' arcade', 1,
                   'an arcade over the street: arches, the mass above (generated)')
    b = p.get('beetle', {'at': 0.5 * L, 'patrol': [a0 + 0.5, a1 - 0.5]})
    foe(pc, name + '_beetle', 'beetle', x0 + b['at'], y0, patrol=[x0 + b['patrol'][0], x0 + b['patrol'][1]])
    if 'moth' in p:
        foe(pc, name + '_moth', 'moth', x0 + p['moth'][0], y0 + p['moth'][1])
    for i, c in enumerate(p.get('crates', [])):
        crate(pc, '%s_crate_%d' % (name, i + 1), x0 + c[0], y0, c[1])
    pc.platform(name + ' narrow way', x0, x0 + L, y0, 1)
    pc.note(x0 + 0.5 * L, y0 + ceil + 0.4, 'beetle gate (ceiling %.1f m)' % ceil)
    pc.exit_y = y0
    return pc


def lokum_plate_door(ctx, name, x0, y0, p):
    """A door across the street in a house's ground floor, held open by Lokum's shell on a weight plate before it
    (REWORK 9: Q sends the shell along the floor, up to 12 m; on the plate it stops and holds the door until Q calls
    him back). The house's wall above the door reaches higher than her double jump. p: length, plate [dx0, dx1],
    door dx, door_h, wall_top, send_from (where she stands to send the shell), crates."""
    L = float(p.get('length', 10.0))
    pc = Piece(name, x0, x0 + L)
    pc.floor(x0, x0 + L, y0)
    dress_walk(ctx, pc, x0, x0 + L, y0)
    dress_behind(ctx, pc, x0, x0 + L, y0)
    p0, p1 = p.get('plate', [4.5, 5.5])
    pid = name + '_plate'
    pc.plates.append({'id': pid, 'min': [round(x0 + p0, 4), round(y0, 4)], 'max': [round(x0 + p1, 4), round(y0 + 0.1, 4)]})
    dx = float(p.get('door', 8.0))
    dh = float(p.get('door_h', 3.0))
    top = float(p.get('wall_top', 7.5))
    did = name + '_door'
    pc.barriers.append({'id': did, 'a': [round(x0 + dx, 4), round(y0, 4)], 'b': [round(x0 + dx, 4), round(y0 + dh, 4)]})
    pc.geometry.append({'id': did, 'kind': 'door', 'plate': pid})
    # the house over the door: a wall block from the door's top to the house's roof (not reachable)
    pc.ceiling(x0 + dx - 0.4, x0 + dx + 0.4, y0 + dh)
    pc.wall(x0 + dx - 0.4, y0 + dh, y0 + top)
    pc.wall(x0 + dx + 0.4, y0 + dh, y0 + top)
    pc.floor(x0 + dx - 0.4, x0 + dx + 0.4, y0 + top, safe=False)
    pc.standin_box(x0 + dx - 1.6, x0 + dx + 1.6, y0 + dh, y0 + top, 0.6, 3.6, TINT['facade'], name + ' house over the door', 1,
                   'the house the door opens through: facade over a doorway (generated)')
    for i, c in enumerate(p.get('crates', [])):
        crate(pc, '%s_crate_%d' % (name, i + 1), x0 + c[0], y0, c[1])
    for i, b in enumerate(p.get('bollards', [])):
        bollard(pc, '%s_bollard_%d' % (name, i + 1), x0 + b, y0, BOLLARDS[(ctx.n('bollard') - 1) % 3])
    if 'bell' in p:
        bell(pc, '%s_bell' % name, x0 + p['bell']['at'], y0, p['bell'].get('kind', 'lane'))
    if 'balcony' in p:
        street_balcony(pc, name, x0, y0, p['balcony'])
    send = float(p.get('send_from', p0 - 2.5))
    pc.waypoint('send the shell (Q) at the plate', x0 + send, y0, note='lokum_plate:' + pid)
    pc.waypoint('through the door', x0 + dx + 1.0, y0, stage=1, note='door_open:' + did)
    pc.note(x0 + dx, y0 + dh + 0.3, 'plate door')
    pc.platform(name + ' street', x0, x0 + L, y0, 1)
    pc.exit_y = y0
    return pc


def stair_up(ctx, name, x0, y0, p):
    """A stair from the street to a raised landing (a solid block: under it nothing), the landing's checkpoint lamp.
    p: length, stair [dx0, dx1] (the slope's run), landing_y, lamp {...}, crates [[dx, loot]] (on the landing)."""
    L = float(p.get('length', 10.0))
    pc = Piece(name, x0, x0 + L)
    s0, s1 = p.get('stair', [2.0, 7.0])
    ly = y0 + float(p.get('landing_y', 3.0))
    pc.floor(x0, x0 + s0, y0)
    dress_walk(ctx, pc, x0, x0 + s0, y0)
    pc.slope(x0 + s0, y0, x0 + s1, ly)
    pc.floor(x0 + s1, x0 + L, ly)
    pc.wall(x0 + L, y0, ly)                      # the landing's east face (the lane below goes on)
    # stand-ins: the stair's mass and the landing's block
    steps = max(2, int((s1 - s0) / 0.6))
    for i in range(steps):
        sx0 = x0 + s0 + (s1 - s0) * i / steps
        sx1 = x0 + s0 + (s1 - s0) * (i + 1) / steps
        sy1 = y0 + (ly - y0) * (i + 1) / steps
        pc.standin_box(sx0, sx1, y0, sy1, -0.2, 1.4, TINT['stair'], name + ' stair', 1.5,
                       'a stone stair up a house front (generated; the low stair pk_ege_stairs_low is 0.6 m)')
    pc.standin_box(x0 + s1, x0 + L, y0, ly, -0.2, 1.6, TINT['facade'], name + ' landing', 1.5,
                   'a raised stone landing with its retaining wall (generated)')
    if 'lamp' in p:
        lp = p['lamp']
        post, lan = ctx.post_assets(full=True)
        lamp_post(pc, lp.get('thing', '%s_post' % name), x0 + lp['at'], ly, post, lan, lp)
        pc.waypoint('lamp ' + lp['id'], x0 + lp['at'] - 1.1, ly)
    for i, c in enumerate(p.get('crates', [])):
        crate(pc, '%s_crate_%d' % (name, i + 1), x0 + c[0], ly, c[1])
    pc.platform(name + ' foot', x0, x0 + s0, y0, 1)
    pc.platform(name + ' landing', x0 + s1, x0 + L, ly, 1.5)
    pc.exit_y = ly
    return pc


def balcony_run(ctx, name, x0, y0, p):
    """One-way balconies (storey 2) east of a raised landing, over a lower lane on the street. The lane: crates, a
    seam house (the small memory room), a short channel the house's Time Bridge spans (a presentation bridge the shell
    adds in live play: never needed), the landing's east face to climb back. p: length, landing_y (the level she
    comes from: y0), balconies [[dx0, dx1, y]], lane {crates, seam {...}, channel [dx0, dx1]}, moths [[dx, y]],
    balcony_crates [[dx, loot, y]], niche {at, y, loot, charm}, houses [[dx0, dx1, top]] (the house fronts behind
    the balconies)."""
    L = float(p.get('length', 14.0))
    pc = Piece(name, x0, x0 + L)
    street = float(p.get('street_y', STREET))
    lane = p.get('lane', {})
    # the lane below
    ch = lane.get('channel')
    if ch:
        pc.floor(x0, x0 + ch[0], street)
        pc.pit(x0 + ch[0], x0 + ch[1], street, floor_y=street - 3.0, void_top=street - 1.2)
        pc.floor(x0 + ch[1], x0 + L, street)
        dress_walk(ctx, pc, x0, x0 + ch[0], street, edges=(False, True))
        dress_walk(ctx, pc, x0 + ch[1], x0 + L, street, edges=(True, False))
        pc.platform(name + ' lane west', x0, x0 + ch[0], street, 1)
        pc.platform(name + ' lane east', x0 + ch[1], x0 + L, street, 1)
    else:
        pc.floor(x0, x0 + L, street)
        dress_walk(ctx, pc, x0, x0 + L, street)
        pc.platform(name + ' lane', x0, x0 + L, street, 1)
    dress_behind(ctx, pc, x0, x0 + L, street)
    for i, c in enumerate(lane.get('crates', [])):
        crate(pc, '%s_lane_crate_%d' % (name, i + 1), x0 + c[0], street, c[1])
    # the way back up from the lane (an awning, a sill): one-way ledges she climbs to the balconies
    for i, l in enumerate(lane.get('ledges', [])):
        balcony(pc, x0 + l[0], x0 + l[1], street + l[2], what='%s lane awning %d' % (name, i + 1), storey=1.5)
    if 'seam' in lane:
        s = dict(lane['seam'])
        s['at'] = [round(x0 + s['at'], 4), round(street, 4)]
        if 'bridge' in s:
            s['bridge'] = [round(x0 + s['bridge'][0], 4), round(x0 + s['bridge'][1], 4), round(street, 4)]
        pc.seams.append(s)
    for i, b in enumerate(p.get('balconies', [])):
        balcony(pc, x0 + b[0], x0 + b[1], y0 + b[2] if p.get('relative', False) else b[2], what='%s balcony %d' % (name, i + 1))
    # the house fronts the balconies hang on, where no seam house stands behind (it must stay in view)
    for i, h in enumerate(p.get('houses', [])):
        house_front(pc, x0 + h[0], x0 + h[1], street, h[2], '%s house %d' % (name, i + 1))
    for i, c in enumerate(p.get('balcony_crates', [])):
        crate(pc, '%s_crate_%d' % (name, i + 1), x0 + c[0], c[2], c[1])
    pair = ctx.n('pair')
    for i, m in enumerate(p.get('moths', [])):
        foe(pc, '%s_moth_%d' % (name, i + 1), 'moth', x0 + m[0], m[1], pair=pair if len(p['moths']) == 2 else None)
    if 'niche' in p:
        niche(pc, name + '_niche', x0 + p['niche']['at'], p['niche']['y'], p['niche']['loot'], 2, charm=p['niche'].get('charm'))
    last = p['balconies'][-1]
    pc.waypoint('the last balcony', x0 + 0.5 * (last[0] + last[1]), last[2])
    pc.exit_y = last[2]
    return pc


def roof_run(ctx, name, x0, y0, p):
    """Roofs over the harbour's water (storey 2): houses standing in the inlet, gaps between them - a plain jump, the
    crow gap (the chapter's one smoke crow over a long jump), the dash gap (wider than a jump and its double jump: the
    dash teaches itself, the water only sends her back) - and over them a hidden passage (storey 3) to a niche. The
    water: a void (the void cut sets her back on the last roof). East of the last roof she drops to the street.
    p: length, roofs [[dx0, dx1, y]], water_y, crow {at [dx, y]}, passage {x0, x1, y, niche, loot, charm}, moth [dx, y]."""
    L = float(p.get('length', 24.0))
    pc = Piece(name, x0, x0 + L)
    roofs = p['roofs']
    water = float(p.get('water_y', -1.2))
    # the inlet under everything: walls at both ends, an unsafe floor, the void
    pc.wall(x0, water - 4.0, y0)
    pc.ground.append({'a': [round(x0, 4), round(water - 4.0, 4)], 'b': [round(x0 + L, 4), round(water - 4.0, 4)],
                      'kind': 'ground', 'safe': False})
    pc.voids.append({'min': [round(x0, 4), round(water - 4.0, 4)], 'max': [round(x0 + L, 4), round(water, 4)]})
    pc.standin_box(x0, x0 + L, water - 0.6, water, -1.0, 6.0, TINT['channel'], name + ' water', 1,
                   'the harbour inlet\'s water surface and quay walls (generated)')
    crow_lip = p['crow']['lip'] if 'crow' in p else None
    for i, r in enumerate(roofs):
        building(pc, x0 + r[0], x0 + r[1], water - 4.0, r[2], '%s roof %d' % (name, i + 1))
        if i + 1 < len(roofs) and r[1] != crow_lip:            # (the crow's gap is noted by crow_gap)
            gap = roofs[i + 1][0] - r[1]
            kind = 'dash gap' if gap > 4.2 else ('crow gap' if gap > 3.0 else 'gap')
            pc.note(x0 + r[1] + 0.5 * gap, max(r[2], roofs[i + 1][2]) + 0.6, '%s %.1f m' % (kind, gap))
    # the street east of the last roof's block (the drop lands here: the next module's street)
    pc.wall(x0 + L, water - 4.0, y0)
    if 'crow' in p:
        c = p['crow']
        crow_gap(pc, name, x0 + c['lip'], x0 + c['far'], c['y'], x0 + c['at'][0], c['at'][1])
    if 'moth' in p:
        foe(pc, name + '_moth', 'moth', x0 + p['moth'][0], p['moth'][1])
    if 'passage' in p:
        ps = p['passage']
        hidden_niche(pc, name, x0 + ps['x0'], x0 + ps['x1'], ps['y'], x0 + ps['niche'], ps['loot'], 3,
                     what=name + ' hidden passage', charm=ps.get('charm'))
    for i, c in enumerate(p.get('crates', [])):
        crate(pc, '%s_crate_%d' % (name, i + 1), x0 + c[0], c[2], c[1])
    # the way down to the next square: the body cuts back any drop deeper than 4 m (A14.2), so a roof steps down by
    # ledges (awnings) no more than that apart
    for i, l in enumerate(p.get('steps_down', [])):
        balcony(pc, x0 + l[0], x0 + l[1], l[2], what='%s awning %d' % (name, i + 1), storey=1.5)
        pc.waypoint('down by the awning %d' % (i + 1), x0 + 0.5 * (l[0] + l[1]), l[2])
    lamp_roof = -1
    if 'lamp' in p:
        lp = p['lamp']
        lamp_roof = int(lp.get('roof', 0))
        post, lan = ctx.post_assets(full=True)
        lamp_post(pc, lp.get('thing', '%s_post' % name), x0 + lp['at'], roofs[lamp_roof][2], post, lan, lp)
    awnings = [w for w in pc.waypoints if w['label'].startswith('down by the awning')]
    pc.waypoints = [w for w in pc.waypoints if not w['label'].startswith('down by the awning')]
    for i, r in enumerate(roofs):
        pc.waypoint('roof %d' % (i + 1), x0 + 0.5 * (r[0] + r[1]), r[2])
        if i == lamp_roof:
            pc.waypoint('lamp ' + p['lamp']['id'], x0 + p['lamp']['at'] - 1.1, r[2])
    pc.waypoints.extend(awnings)
    pc.exit_y = STREET
    return pc


def forge_square(ctx, name, x0, y0, p):
    """A calm square (no foes): the checkpoint lamp (U opens the forge's page there), the townsperson (E talks, U at
    him opens the forge), the bakery's door lamp, crates, a pigeon, a low balcony with a crate. p: length, lamp {...},
    townsperson {at, ...texts}, door_lamps [[dx, asset]], crates, pigeon [dx0, dx1], balcony, bollards."""
    L = float(p.get('length', 16.0))
    pc = Piece(name, x0, x0 + L)
    pc.floor(x0, x0 + L, y0)
    dress_walk(ctx, pc, x0, x0 + L, y0)
    dress_behind(ctx, pc, x0, x0 + L, y0)
    if 'lamp' in p:
        lp = p['lamp']
        post, lan = ctx.post_assets(full=True)
        lamp_post(pc, lp.get('thing', '%s_post' % name), x0 + lp['at'], y0, post, lan, lp)
        pc.waypoint('lamp ' + lp['id'] + ' (the forge)', x0 + lp['at'] - 1.1, y0)
    if 'townsperson' in p:
        t = dict(p['townsperson'])
        t['x'] = round(x0 + t.pop('at'), 4)
        pc.townsperson = t
        pc.waypoint('the townsperson', t['x'] - 1.0, y0)
    for i, d in enumerate(p.get('door_lamps', [])):
        door_lamp(pc, '%s_door_lamp_%d' % (name, i + 1), x0 + d[0], y0, d[1])
    for i, b in enumerate(p.get('bollards', [])):
        bollard(pc, '%s_bollard_%d' % (name, i + 1), x0 + b, y0, BOLLARDS[(ctx.n('bollard') - 1) % 3])
    for i, c in enumerate(p.get('crates', [])):
        crate(pc, '%s_crate_%d' % (name, i + 1), x0 + c[0], y0, c[1])
    if 'balcony' in p:
        street_balcony(pc, name, x0, y0, p['balcony'])
    if 'pigeon' in p:
        pc.pigeon = [x0 + p['pigeon'][0], x0 + p['pigeon'][1], y0]
    if 'signs' in p:
        signs(pc, '%s_sign' % name, x0 + p['signs']['at'], y0, [(p['signs'].get('board', 'pk_board_sign_3'), 0.4)])
    for i, b in enumerate(p.get('bulbs', [])):
        bulb(pc, '%s_bulb_%d' % (name, i + 1), x0 + b[0], y0 + b[1])
    pc.platform(name + ' square', x0, x0 + L, y0, 1)
    pc.note(x0 + 0.5 * L, y0 + 3.4, 'the forge (no foes)')
    pc.exit_y = y0
    return pc


def seam_house(ctx, name, x0, y0, p):
    """The seam house that opens the memory dungeon (E at its door), the chasm east of it that only its Time Bridge
    spans (woken by the dungeon's Memory Bell: integration B's bell data, emitted when the lab reads it), and the
    street's hidden niche. p: length, seam {...texts, at, dungeon}, chasm [dx0, dx1], niche {at, loot, charm}, crates,
    bollards, lamp_west (unused)."""
    L = float(p.get('length', 16.0))
    pc = Piece(name, x0, x0 + L)
    c0, c1 = p['chasm']
    pc.floor(x0, x0 + c0, y0)
    pc.pit(x0 + c0, x0 + c1, y0, floor_y=y0 - 8.0, void_top=y0 - 2.0)
    pc.floor(x0 + c1, x0 + L, y0)
    dress_walk(ctx, pc, x0, x0 + c0, y0, edges=(False, True))
    dress_walk(ctx, pc, x0 + c1, x0 + L, y0, edges=(True, False))
    dress_behind(ctx, pc, x0, x0 + c0, y0)
    dress_behind(ctx, pc, x0 + c1, x0 + L, y0)
    s = dict(p['seam'])
    s['at'] = [round(x0 + s['at'], 4), round(y0, 4)]
    s['bridge'] = [round(x0 + c0, 4), round(x0 + c1, 4), round(y0, 4)]
    pc.seams.append(s)
    bid = p.get('bridge_id', 'time_bridge')
    pc.time_bridge = {'id': bid, 'kind': 'bridge', 'a': [round(x0 + c0 - 0.15, 4), round(y0, 4)],
                      'b': [round(x0 + c1 + 0.15, 4), round(y0, 4)]}
    if 'niche' in p:
        niche(pc, name + '_niche', x0 + p['niche']['at'], y0, p['niche']['loot'], 1, charm=p['niche'].get('charm'))
    for i, c in enumerate(p.get('crates', [])):
        crate(pc, '%s_crate_%d' % (name, i + 1), x0 + c[0], y0, c[1])
    for i, b in enumerate(p.get('bollards', [])):
        bollard(pc, '%s_bollard_%d' % (name, i + 1), x0 + b, y0, BOLLARDS[(ctx.n('bollard') - 1) % 3])
    if 'signs' in p:
        sg = p['signs']
        signs(pc, '%s_sign' % name, x0 + sg['at'], y0, [(sg.get('board', 'pk_board_sign_4'), sg.get('dx', -0.4))])
    if 'bell' in p:
        bell(pc, '%s_bell' % name, x0 + p['bell']['at'], y0, p['bell'].get('kind', 'high'))
    pc.waypoint('the seam house (E: the memory dungeon)', s['at'][0], y0, note='enter:' + s['id'])
    pc.waypoint('over the Time Bridge', x0 + c1 + 1.0, y0, stage=2, note='bridge:' + bid)
    pc.note(x0 + 0.5 * (c0 + c1), y0 + 1.6, 'Time Bridge (after the bell)')
    pc.platform(name + ' west', x0, x0 + c0, y0, 1)
    pc.platform(name + ' east', x0 + c1, x0 + L, y0, 1)
    pc.exit_y = y0
    return pc


def ember_run(ctx, name, x0, y0, p):
    """An arcade under the old sea wall with rusted teeth along its floor and a ceiling too low to jump them: without
    Kor Atilmasi every strip costs a flame; the dash that cannot be hit (the dungeon's gift) crosses each unharmed
    (REWORK 10, 11 act 3). Its checkpoint lamp before it; a fight at its east mouth (a beetle and two moths). p: length,
    lamp {...}, arcade [dx0, dx1, ceiling], teeth [[dx0, dx1]], fight {beetle {at, patrol}, moths [[dx, y]]}, crates."""
    L = float(p.get('length', 18.0))
    pc = Piece(name, x0, x0 + L)
    pc.floor(x0, x0 + L, y0)
    dress_walk(ctx, pc, x0, x0 + L, y0)
    a0, a1, ceil = p['arcade']
    top = y0 + float(p.get('arcade_top', 6.0))
    pc.ceiling(x0 + a0, x0 + a1, y0 + ceil)
    pc.wall(x0 + a0, y0 + ceil, top)
    pc.wall(x0 + a1, y0 + ceil, top)
    pc.floor(x0 + a0, x0 + a1, top, safe=False)
    pc.standin_box(x0 + a0, x0 + a1, y0 + ceil, top, 0.0, 3.0, TINT['arcade'], name + ' sea-wall arcade', 1,
                   'the sea wall\'s low arcade: arches, the wall above (generated)')
    for i, t in enumerate(p['teeth']):
        hazard(pc, '%s_teeth_%d' % (name, i + 1), x0 + t[0], x0 + t[1], y0, h=0.3, pogo=False)
        pc.standin_box(x0 + t[0], x0 + t[1], y0, y0 + 0.3, -0.4, 0.8, '#6B4A33', name + ' rusted teeth', 1,
                       'rusted gear teeth along the floor (generated; a hazard)')
    pc.ember_strips = [(x0 + t[0], x0 + t[1]) for t in p['teeth']]
    if 'lamp' in p:
        lp = p['lamp']
        post, lan = ctx.post_assets(full=True)
        lamp_post(pc, lp.get('thing', '%s_post' % name), x0 + lp['at'], y0, post, lan, lp)
        pc.waypoint('lamp ' + lp['id'], x0 + lp['at'] - 1.1, y0, stage=2)
    f = p.get('fight', {})
    if 'beetle' in f:
        b = f['beetle']
        foe(pc, name + '_beetle', 'beetle', x0 + b['at'], y0, patrol=[x0 + b['patrol'][0], x0 + b['patrol'][1]])
    pair = ctx.n('pair')
    for i, m in enumerate(f.get('moths', [])):
        foe(pc, '%s_moth_%d' % (name, i + 1), 'moth', x0 + m[0], y0 + m[1], pair=pair if len(f['moths']) == 2 else None)
    for i, c in enumerate(p.get('crates', [])):
        crate(pc, '%s_crate_%d' % (name, i + 1), x0 + c[0], y0, c[1])
    pc.waypoint('through the rusted teeth (Kor Atilmasi)', x0 + a1 + 0.8, y0, stage=2, note='ember')
    pc.note(x0 + 0.5 * (a0 + a1), y0 + ceil + 0.3, 'ember-dash run (ceiling %.2f m)' % ceil)
    pc.platform(name + ' arcade floor', x0, x0 + L, y0, 1)
    pc.exit_y = y0
    return pc


def keeper_arena(ctx, name, x0, y0, p):
    """The clock tower's hall: the checkpoint lamp before its west door, the keeper's arena between the two gates
    (iron gates rise at both ends when the fight starts and sink when it ends: REWORK 5.7), the hall's walls above
    the gates (she cannot leave over them). p: length, lamp {...}, gates [dx0, dx1], enter, home, keeper, hall_h."""
    L = float(p.get('length', 22.0))
    pc = Piece(name, x0, x0 + L)
    pc.floor(x0, x0 + L, y0)
    g0, g1 = p['gates']
    hall_h = float(p.get('hall_h', 9.0))
    gate_h = float(p.get('gate_h', 4.5))
    dress_walk(ctx, pc, x0, x0 + L, y0)
    # the hall: walls over the gates' openings (from the gates' tops to the hall's roof) and its roof
    for gx in (x0 + g0, x0 + g1):
        pc.ceiling(gx - 0.3, gx + 0.3, y0 + gate_h)
        pc.wall(gx - 0.3, y0 + gate_h, y0 + hall_h)
        pc.wall(gx + 0.3, y0 + gate_h, y0 + hall_h)
    pc.ceiling(x0 + g0 + 0.3, x0 + g1 - 0.3, y0 + hall_h)
    pc.standin_box(x0 + g0 - 1.0, x0 + g1 + 1.0, y0 + hall_h, y0 + hall_h + 1.2, 0.0, 4.0, TINT['tower'], name + ' hall roof', 1,
                   'the clock tower\'s hall: its vault and the walls over its doors (generated)')
    pc.standin_box(x0 + g0 - 1.0, x0 + g0 + 0.3, y0 + gate_h, y0 + hall_h, 0.0, 4.0, TINT['tower'], name + ' west wall over the gate', 1,
                   'the hall\'s west door: the wall over the gate (generated)')
    pc.standin_box(x0 + g1 - 0.3, x0 + g1 + 1.0, y0 + gate_h, y0 + hall_h, 0.0, 4.0, TINT['tower'], name + ' east wall over the gate', 1,
                   'the hall\'s east door: the wall over the gate (generated)')
    pc.standin_box(x0 + g0, x0 + g1, y0, y0 + hall_h, 3.4, 4.0, TINT['arena'], name + ' hall back wall', 1,
                   'the hall\'s back wall with the clock\'s works behind (generated)')
    if 'lamp' in p:
        lp = p['lamp']
        post, lan = ctx.post_assets(full=True)
        lamp_post(pc, lp.get('thing', '%s_post' % name), x0 + lp['at'], y0, post, lan, lp)
        pc.waypoint('lamp ' + lp['id'] + ' (before the keeper)', x0 + lp['at'] - 1.1, y0, stage=2)
    pc.arena = {'keeper': p.get('keeper', 'golge_bekcisi'), 'x0': round(x0 + g0, 4), 'x1': round(x0 + g1, 4),
                'floor_y': round(y0, 4), 'enter_x': round(x0 + p['enter'], 4), 'home': [round(x0 + p['home'], 4), round(y0, 4)]}
    pc.waypoint('the keeper beaten', x0 + 0.5 * (g0 + g1), y0, stage=2, note='keeper')
    pc.waypoint('through the east gate', x0 + g1 + 1.0, y0, stage=3, note='gates_down')
    pc.note(x0 + 0.5 * (g0 + g1), y0 + 3.6, "keeper's arena (21 m camera)")
    pc.platform(name + ' hall', x0, x0 + L, y0, 1)
    pc.exit_y = y0
    return pc


def tower_climb(ctx, name, x0, y0, p):
    """The clock tower's shaft: one-way ledges zig-zag up to the summit, the summit lamp (the chapter's end: lit after
    the keeper, ruling 16) and the gate; bells and crates on the way. p: length, ledges [[dx0, dx1, y]], summit
    [dx0, dx1, y], lamp {...}, gate dx, bells [[dx, y]], crates [[dx, loot, y]], east_wall, high_bell."""
    L = float(p.get('length', 11.0))
    pc = Piece(name, x0, x0 + L)
    pc.floor(x0, x0 + L, y0)
    top = float(p.get('wall_top', 16.0))
    pc.wall(x0 + L, y0 - 1.0, y0 + top)
    pc.standin_box(x0 + L - 0.2, x0 + L + 1.2, y0, y0 + top, -0.5, 4.0, TINT['tower'], name + ' tower east wall', 3,
                   'the clock tower\'s shaft: its walls, the clock face (generated)')
    pc.standin_box(x0, x0 + L, y0, y0 + top - 1.0, 3.0, 4.0, TINT['tower_top'], name + ' tower back wall', 3,
                   'the clock tower\'s inner wall and stair (generated)')
    for i, l in enumerate(p['ledges']):
        balcony(pc, x0 + l[0], x0 + l[1], y0 + l[2], what='%s ledge %d' % (name, i + 1), storey=2 if l[2] < 7 else 3)
    s0, s1, sy = p['summit']
    pc.floor(x0 + s0, x0 + s1, y0 + sy)
    pc.wall(x0 + s0, y0 + sy - 0.6, y0 + sy)
    pc.ceiling(x0 + s0, x0 + s1, y0 + sy - 0.6)
    pc.standin_box(x0 + s0, x0 + s1, y0 + sy - 0.6, y0 + sy, -0.3, 2.4, TINT['tower_top'], name + ' summit floor', 3,
                   'the belfry\'s floor and parapet at the top of the tower (generated)')
    pc.platform(name + ' summit', x0 + s0, x0 + s1, y0 + sy, 3)
    lp = p['lamp']
    post, lan = ctx.post_assets(full=True)
    lamp_post(pc, lp.get('thing', '%s_post' % name), x0 + lp['at'], y0 + sy, post, lan, lp)
    pc.tower_lamp = lp['id']
    pc.gate = [round(x0 + p['gate'], 4), round(y0 + sy, 4)]
    for i, b in enumerate(p.get('bells', [])):
        bell(pc, '%s_bell_%d' % (name, i + 1), x0 + b[0], y0 + b[1], b[2] if len(b) > 2 else 'lane')
    for i, c in enumerate(p.get('crates', [])):
        crate(pc, '%s_crate_%d' % (name, i + 1), x0 + c[0], y0 + c[2], c[1])
    for i, b in enumerate(p.get('bulbs', [])):
        bulb(pc, '%s_bulb_%d' % (name, i + 1), x0 + b[0], y0 + b[1])
    for i, l in enumerate(p['ledges']):
        pc.waypoint('tower ledge %d' % (i + 1), x0 + 0.5 * (l[0] + l[1]), y0 + l[2], stage=3)
    pc.waypoint('the summit lamp (the end)', x0 + lp['at'] - 1.1, y0 + sy, stage=3, note='end')
    pc.note(x0 + 0.5 * L, y0 + sy + 1.6, 'summit lamp (the end)')
    pc.platform(name + ' tower floor', x0, x0 + L, y0, 1)
    pc.exit_y = y0 + sy
    return pc


# =================================================================================================
# The memory dungeon (REWORK 10): three storeys of grandfather's workshop in dark gold, as one region of the file
# =================================================================================================

def _dungeon_slab(pc, x0, x1, y, what, storey, one_way=False, thick=0.45):
    if one_way:
        pc.ledge(x0, x1, y)
    else:
        pc.floor(x0, x1, y)
        pc.ceiling(x0, x1, y - thick)
        pc.wall(x0, y - thick, y)
        pc.wall(x1, y - thick, y)
    pc.standin_box(x0, x1, y - thick, y, -0.4, 2.0, TINT['dungeon_gallery'] if one_way else TINT['dungeon_floor'], what, storey,
                   'the workshop\'s floor or gallery in dark gold (generated)')
    pc.platform(what, x0, x1, y, storey)


def dungeon_hall(ctx, name, x0, y0, p):
    """Storey A of the dungeon (y0): the west wall, the entry and its lamp (dying in the dungeon wakes her at its
    entry), Lokum's plate and the door it holds, the first fight (a beetle and a pair of moths), crates, and at the east
    end the gear climb to storey B (a fixed gear and a moving one); storey A ends at a_x1 against the machine block
    that carries storey C. p: length, a_x1, base_top (the block's top), entry, lamp {id, at}, plate [dx0, dx1], door dx,
    door_h, door_wall_top, send_off, fight {beetle {at, patrol}, moths}, crates, gears {ledge [dx0, dx1, y], lift {at,
    low, high, period, phase}}, ceiling_y, wall_gears [[dx, y, r]]."""
    L = float(p.get('length', 65.0))
    pc = Piece(name, x0, x0 + L)
    top = float(p.get('ceiling_y', 14.5))
    # storey A ends at a_x1 against the machine block that carries storey C and the guardian's arena: nothing she walks
    # lies under the arena (built so while an arena's fight began at its enter line whatever her height; integration B
    # now wakes a keeper only near its floor, so this is the dungeon's shape, no longer a need)
    ax1 = float(p.get('a_x1', L))
    pc.floor(x0, x0 + ax1, y0)
    pc.wall(x0, y0 - 2.0, y0 + top + 1.0)
    pc.wall(x0 + L, y0 - 2.0, y0 + top + 1.0)
    pc.ceiling(x0, x0 + L, y0 + top)
    if ax1 < L:
        base_top = y0 + float(p.get('base_top', 9.55))
        pc.wall(x0 + ax1, y0, base_top)
        pc.standin_box(x0 + ax1, x0 + L, y0 - 2.0, base_top, -0.6, 3.6, TINT['dungeon_wall'], name + ' machine block', 0,
                       'the workshop\'s great clock movement under the upper gallery (generated)')
    # the back wall reaches past the ends and the top of what the camera sees at its depth (19 m, 21:9, z 5)
    pc.standin_box(x0 - 6.0, x0 + L + 6.0, y0 - 4.0, y0 + top + 8.0, 4.0, 6.0, TINT['dungeon_wall'], name + ' back wall', 0,
                   'the memory workshop\'s back wall: shelves, clock faces, gear trains in dark gold (generated)')
    pc.standin_box(x0 - 1.0, x0 + L + 1.0, y0 + top, y0 + top + 1.2, -1.0, 4.0, TINT['dungeon_wall'], name + ' ceiling', 0,
                   'the workshop\'s ceiling beams (generated)')
    # the clockwork on the back wall: gear wheels as flattened spheres (stand-ins: a disc facing the camera, no rotation
    # asked of the shell), large and small, placed by the module's index (no random source)
    gears = p.get('wall_gears', [])
    for k, (gx, gy, gr) in enumerate(gears):
        pc.static('shape_sphere', x0 + gx, y0 + gy - gr, 3.7, scale=(2 * gr, 2 * gr, 0.25), tint=TINT['dungeon_gear'])
        pc.standins.append({'x0': round(x0 + gx - gr, 4), 'x1': round(x0 + gx + gr, 4), 'y0': round(y0 + gy - gr, 4),
                            'y1': round(y0 + gy + gr, 4), 'what': name + ' wall gear %d' % (k + 1), 'storey': 0,
                            'needs': 'the clockwork on the workshop\'s wall: gear trains, a pendulum (generated)', 'module': name})
    pc.standin_box(x0 - 1.0, x0, y0 - 2.0, y0 + top + 1.0, -1.0, 6.0, TINT['dungeon_wall'], name + ' west wall', 0,
                   'the workshop\'s end wall (generated)')
    pc.standin_box(x0 + L, x0 + L + 1.0, y0 - 2.0, y0 + top + 1.0, -1.0, 6.0, TINT['dungeon_wall'], name + ' east wall', 0,
                   'the workshop\'s end wall (generated)')
    pc.standin_box(x0, x0 + ax1, y0 - 0.4, y0, -0.6, 3.0, TINT['dungeon_floor'], name + ' floor', 1,
                   'the workshop\'s floor boards (generated)')
    pc.platform(name + ' floor', x0, x0 + ax1, y0, 1)
    ent = x0 + float(p['entry'])
    pc.dungeon_entry = [round(ent, 4), round(y0, 4)]
    pc.waypoint('the dungeon\'s entry', ent, y0, stage=1, note='in_dungeon')
    lp = p['lamp']
    ground_lamp(pc, lp['id'], x0 + lp['at'], y0)
    pc.waypoint('lamp ' + lp['id'] + ' (the dungeon\'s entry lamp)', x0 + lp['at'] - 1.0, y0, stage=1)
    if 'door' in p:
        # Lokum's plate and the door it holds (REWORK 10): on the storey he walks with her from the entry (he cannot
        # climb a gear after her, and a dungeon is too small for his catch-up from out of view)
        p0, p1 = p['plate']
        pid = name + '_plate'
        pc.plates.append({'id': pid, 'min': [round(x0 + p0, 4), round(y0, 4)], 'max': [round(x0 + p1, 4), round(y0 + 0.1, 4)]})
        dx = float(p['door'])
        did = name + '_door'
        dh = float(p.get('door_h', 3.0))
        pc.barriers.append({'id': did, 'a': [round(x0 + dx, 4), round(y0, 4)], 'b': [round(x0 + dx, 4), round(y0 + dh, 4)]})
        pc.geometry.append({'id': did, 'kind': 'door', 'plate': pid})
        wall_top = y0 + float(p.get('door_wall_top', 4.55))
        pc.ceiling(x0 + dx - 0.35, x0 + dx + 0.35, y0 + dh)
        pc.wall(x0 + dx - 0.35, y0 + dh, wall_top)
        pc.wall(x0 + dx + 0.35, y0 + dh, wall_top)
        pc.standin_box(x0 + dx - 0.35, x0 + dx + 0.35, y0 + dh, wall_top, -0.4, 2.0, TINT['dungeon_wall'], name + ' wall over the door', 1,
                       'the workshop\'s partition over the plate door (generated)')
        pc.waypoint('send the shell (Q) at the plate', x0 + p0 - float(p.get('send_off', 1.8)), y0, stage=1, note='lokum_plate:' + pid)
        pc.waypoint('through the door', x0 + dx + 1.0, y0, stage=1, note='door_open:' + did)
    f = p.get('fight', {})
    if 'beetle' in f:
        b = f['beetle']
        foe(pc, name + '_beetle', 'beetle', x0 + b['at'], y0, patrol=[x0 + b['patrol'][0], x0 + b['patrol'][1]])
    pair = ctx.n('pair')
    for i, m in enumerate(f.get('moths', [])):
        foe(pc, '%s_moth_%d' % (name, i + 1), 'moth', x0 + m[0], y0 + m[1], pair=pair if len(f['moths']) == 2 else None)
    for i, c in enumerate(p.get('crates', [])):
        crate(pc, '%s_crate_%d' % (name, i + 1), x0 + c[0], y0 + (c[2] if len(c) > 2 else 0.0), c[1])
    g = p['gears']
    led = g['ledge']
    _dungeon_slab(pc, x0 + led[0], x0 + led[1], y0 + led[2], name + ' fixed gear', 1.5, one_way=True, thick=0.3)
    lf = g['lift']
    gear_climb(pc, name, x0 + lf['at'], y0 + lf['low'], y0 + lf['high'], period=lf.get('period', 240), phase=lf.get('phase', 0))
    pc.note(x0 + lf['at'] + 0.8, y0 + lf['high'] + 0.6, 'gear climb')
    pc.waypoint('the first fight', x0 + f.get('beetle', {}).get('at', 12.0), y0, stage=1)
    pc.waypoint('up the gears', x0 + lf['at'] + 0.8, y0 + lf['high'], stage=1, note='gear')
    pc.exit_y = y0
    return pc


def dungeon_gallery(ctx, name, x0, y0, p):
    """Storey B (y0 + by): a gallery by the gear's top; west of it a hole over storey A (the drop) with the pogo chain
    of hanging bulbs (only the pogo crosses it); west of the hole the west gallery and the climb to storey C. Lokum
    cannot follow her over the bulbs: out of view and far behind he is simply there at her next stop (REWORK 9).
    p: by, by_gear [dx0, dx1], east [dx0, dx1] (optional), hole [dx0, dx1], bulbs (count), bulb_y, west [dx0, dx1],
    climb ledges [[dx0, dx1, y]], crates [[dx, loot]]."""
    pc = Piece(name, x0, x0 + float(p.get('length', 65.0)))
    by = y0 + float(p['by'])
    h0, h1 = p['hole']
    w0, w1 = p['west']
    if 'east' in p:
        e0, e1 = p['east']
        _dungeon_slab(pc, x0 + e0, x0 + e1, by, name + ' east gallery', 2)
    g0, g1 = p['by_gear']
    _dungeon_slab(pc, x0 + g0, x0 + g1, by, name + ' gallery by the gear', 2)
    _dungeon_slab(pc, x0 + w0, x0 + h0, by, name + ' west gallery', 2)
    pogo_chain(pc, name, x0 + h0, x0 + h1, by, int(p.get('bulbs', 4)), by + float(p.get('bulb_y', 1.4)))
    pc.note(x0 + 0.5 * (h0 + h1), by - 1.0, 'the drop (to storey A)')
    pc.waypoint('over the bulbs', x0 + h0 - 1.0, by, stage=1, note='pogo')
    for i, l in enumerate(p.get('climb', [])):
        _dungeon_slab(pc, x0 + l[0], x0 + l[1], y0 + l[2], '%s climb ledge %d' % (name, i + 1), 2.5, one_way=True, thick=0.3)
        pc.waypoint('climb ledge %d' % (i + 1), x0 + 0.5 * (l[0] + l[1]), y0 + l[2], stage=1)
    for i, c in enumerate(p.get('crates', [])):
        crate(pc, '%s_crate_%d' % (name, i + 1), x0 + c[0], by, c[1])
    pc.exit_y = by
    return pc


def dungeon_crown(ctx, name, x0, y0, p):
    """Storey C (y0 + cy), going east: the second fight (an elder moth and a moth), a lamp before the guardian, the
    guardian's arena between its gates, the Memory Bell (after the guardian it gives a core, Kor Atilmasi and wakes the
    Time Bridge outside: integration B), the exit door back to the house, a niche. p: cy, floor [dx0, dx1], entry ledge
    [dx0, dx1] (one-way, where the climb arrives), fight {elder [dx, y], moth [dx, y]}, lamp {id, at}, guardian
    {keeper, gates, enter, home}, bell {at, y}, door dx, niche {at, loot, charm}, crates."""
    pc = Piece(name, x0, x0 + float(p.get('length', 65.0)))
    cy = y0 + float(p['cy'])
    f0, f1 = p['floor']
    _dungeon_slab(pc, x0 + f0, x0 + f1, cy, name + ' crown gallery', 3)
    if 'entry_ledge' in p:
        l0, l1 = p['entry_ledge']
        _dungeon_slab(pc, x0 + l0, x0 + l1, cy, name + ' landing', 3, one_way=True, thick=0.3)
    f = p.get('fight', {})
    if 'elder' in f:
        foe(pc, name + '_elder_moth', 'moth', x0 + f['elder'][0], cy + f['elder'][1], elder=True, fragment=True)
    if 'moth' in f:
        foe(pc, name + '_moth', 'moth', x0 + f['moth'][0], cy + f['moth'][1])
    pc.waypoint('the second fight (an elder)', x0 + f['elder'][0], cy, stage=1)
    lp = p['lamp']
    ground_lamp(pc, lp['id'], x0 + lp['at'], cy)
    pc.waypoint('lamp ' + lp['id'] + ' (before the guardian)', x0 + lp['at'] - 1.0, cy, stage=1)
    g = p['guardian']
    g0, g1 = g['gates']
    pc.guardian = {'keeper': g.get('keeper', 'muhafiz_saatli'), 'x0': round(x0 + g0, 4), 'x1': round(x0 + g1, 4),
                   'floor_y': round(cy, 4), 'enter_x': round(x0 + g['enter'], 4), 'home': [round(x0 + g['home'], 4), round(cy, 4)]}
    pc.waypoint('the guardian beaten', x0 + 0.5 * (g0 + g1), cy, stage=1, note='guardian')
    b = p['bell']
    bid = p.get('bell_point', 'memory_bell')
    pc.points.append(_point(bid, 'bell', x0 + b['at'], cy + b['y'], True, False, 0.05, 'bronze'))
    pc.kit.append({'asset': 'pk_dio_bell', 'thing': 'memory_bell', 'role': 'bell', 'pos': [round(x0 + b['at'], 4), round(cy + b['y'] + 0.28, 4), KIT_Z],
                   'point': bid, 'marks': []})
    # integration B's data (the director, 2026-12-01): regions[].bell = {point, ability, cores, bridge, reach, reach_up};
    # the dungeon's one mainspring core is the bell's (guardians give none)
    pc.bell = {'point': bid, 'ability': p.get('ability', 'ember_dash'), 'cores': int(p.get('bell_cores', 1)),
               'bridge': p.get('bridge_id', 'time_bridge'), 'reach': float(b.get('reach', 1.5)),
               'reach_up': float(b.get('reach_up', 3.0))}
    pc.waypoint('the Memory Bell (rung)', x0 + b['at'] - 1.0, cy, stage=1, note='bell')
    pc.note(x0 + b['at'], cy + b['y'] + 0.8, 'the Memory Bell')
    door = [round(x0 + p['door'], 4), round(cy, 4)]
    pc.dungeon_door = door
    pc.standin_box(x0 + p['door'] - 0.7, x0 + p['door'] + 0.7, cy, cy + 2.4, 1.6, 2.0, '#2E241A', name + ' exit door', 3,
                   'the workshop\'s door back to the street (generated)')
    pc.waypoint('the exit door (E: back to the house)', door[0], cy, stage=1, note='leave')
    pc.note(door[0], cy + 2.9, 'exit door (E)')
    if 'niche' in p:
        niche(pc, name + '_niche', x0 + p['niche']['at'], cy, p['niche']['loot'], 3, charm=p['niche'].get('charm'))
    for i, c in enumerate(p.get('crates', [])):
        crate(pc, '%s_crate_%d' % (name, i + 1), x0 + c[0], cy, c[1])
    pc.note(x0 + 0.5 * (g0 + g1), cy + 3.6, "the guardian's arena")
    pc.exit_y = cy
    return pc


MODULES = {
    'street_run': street_run, 'moth_lamp_square': moth_lamp_square, 'beetle_gate': beetle_gate,
    'lokum_plate_door': lokum_plate_door, 'stair_up': stair_up, 'balcony_run': balcony_run, 'roof_run': roof_run,
    'forge_square': forge_square, 'seam_house': seam_house, 'ember_run': ember_run, 'keeper_arena': keeper_arena,
    'tower_climb': tower_climb, 'dungeon_hall': dungeon_hall, 'dungeon_gallery': dungeon_gallery,
    'dungeon_crown': dungeon_crown,
}
