"""The level builder's pieces: what one module emits, the helpers that make collision, strike points, the kit, scenery
and stand-ins, and the street's storeys.

Scene space (TECH_SPEC): metres, +X right, +Y up, +Z into the screen; the play plane is z = 0. The street stands at
y = 0 (`STREET`); the storeys of REWORK_2026_12.md section 11 are named here (balconies and roofs about 4 - 6 m, hidden
passages and niches about 8 - 10 m).

Everything a module emits goes into one `Piece` (absolute coordinates). The assembler (build.py) concatenates the
pieces of the chapter's modules, resolves lamp ids to indices and writes the probe's sections. Nothing here reads a
clock or a random source: a module's "variety" comes from its index and position (`vary`), so the same description
gives the same bytes.

The kit (the play line's generated iron: posts, lanterns, bollards, bells, signs, door lamps) is shared by the five
chapters; its pieces' shapes relative to their origin (strike points, worn-brass marks, the stand-in shapes drawn when a
mesh is missing) are copied here from chapter I's file as the v1.0 sprint left it (pass S stage 2 fitted them).
"""

STREET = 0.0          # the street (storey 1)
BALCONY = 4.4         # balconies (storey 2, one-way slabs)
ROOF = 5.2            # roofs (storey 2, solid blocks)
TOP = 8.8             # hidden passages and niches (storey 3)

# Her body (feel.json, at the rework's 0.78): the box the collision must leave room for
BODY_W = 0.351
BODY_H = 1.326

# stand-in tints (code-built shapes are stand-ins and are called so: DIRECTOR_NOTES 54)
TINT = {
    'facade': '#9C8A76', 'facade_top': '#8E5B43', 'balcony': '#6C5542', 'stair': '#A49480', 'house': '#B39C7E',
    'tower': '#8F8577', 'tower_top': '#7A6E62', 'arcade': '#857868', 'arena': '#7C7064',
    'dungeon_wall': '#3E3222', 'dungeon_floor': '#5A4628', 'dungeon_gear': '#8A6A2E', 'dungeon_gallery': '#6B5230',
    'niche': '#6F6458', 'channel': '#5F6A70',
    # stage 2a
    'backing': '#8C7A68', 'rock': '#A88A78', 'tunnel': '#4A3B30', 'gallery': '#5E4632', 'gate': '#7A2E22',
    # stage 2b (each chapter's description may override them in its "tints")
    'water': '#4E5E66', 'deck': '#7A6650', 'hull': '#4A3A2E', 'mast': '#5A4636', 'ice': '#C8D6DC', 'snow': '#E4ECEE',
    'statue': '#8A8478', 'pier': '#7E7466', 'clock': '#6E5A3E', 'dial': '#B08A3A', 'wheel': '#7A6440',
    'figure': '#8A6E44', 'lighthouse': '#C9C2B6', 'lantern_room': '#3E4A50', 'bridge_deck': '#8E8272',
}


def r4(v):
    return round(float(v), 4)


def vec(*v):
    return [r4(c) for c in v]


def vary(seed, i, lo, hi):
    """A deterministic value in [lo, hi] from two integers (no random source)."""
    h = (seed * 2654435761 + i * 40503 + 12345) & 0xFFFFFFFF
    h ^= h >> 13
    h = (h * 1274126177) & 0xFFFFFFFF
    h ^= h >> 16
    return lo + (hi - lo) * (h / 4294967295.0)


class Piece:
    """What one module (or the whole chapter, once merged) places. Coordinates are absolute."""

    LISTS = ('ground', 'one_way', 'barriers', 'voids', 'points', 'lamps', 'kit', 'statics', 'foes', 'breakables',
             'hazards', 'bulbs', 'plates', 'buttons', 'geometry', 'platforms', 'ground_lamps', 'seams', 'regions',
             'updrafts', 'standins', 'notes', 'bare', 'reach_platforms', 'reach_niches', 'waypoints', 'springs',
             'ember_strips', 'gen_placed')
    SINGLE = ('arena', 'guardian', 'townsperson', 'tower_lamp', 'gate', 'start', 'lokum', 'bell', 'pigeon', 'time_bridge',
              'dungeon_entry', 'dungeon_door')

    def __init__(self, name='', x0=0.0, x1=0.0, vocab=None, tints=None, gen=None):
        self.name = name
        self.x0 = x0
        self.x1 = x1
        self.exit_y = STREET
        # the generated pieces that take a stand-in's place once they exist (genpieces.GenPieces, the description's
        # "pieces"; None: every stand-in is drawn)
        self.gen = gen
        # the chapter's names for what a stand-in stands for (the description's "vocab": key -> the generated piece it
        # needs); a key it does not name keeps chapter I's words (stage 2a: each country names its own pieces)
        self.vocab = vocab or {}
        # and its colours for them (the description's "tints": key -> '#RRGGBB'; chapter I's TINT otherwise): a stand-in
        # is what the engine shows until the generated piece comes, so it wears the country's stone and wood
        self.tints = tints or {}
        # arena: the keeper's (dict as st_combat parses "arena"); guardian: the dungeon's (the same shape);
        # townsperson: x and the texts; gate, start, lokum: [x, y]; bell: the Memory Bell (integration B's
        # regions[].bell, written only when the lab reads it); pigeon: [x0, x1, y]; time_bridge: its geometry row;
        # dungeon_entry / dungeon_door: [x, y]
        for k in Piece.SINGLE:
            setattr(self, k, None)
        for k in Piece.LISTS:
            setattr(self, k, [])

    def t(self, key):
        return self.tints.get(key, TINT[key])

    def add(self, other):
        for k in Piece.LISTS:
            getattr(self, k).extend(getattr(other, k))
        for k in Piece.SINGLE:
            v = getattr(other, k)
            if v is not None:
                if getattr(self, k) is not None:
                    raise ValueError('two modules set %s (%s)' % (k, other.name))
                setattr(self, k, v)
        return self

    def needs(self, key, default):
        """The generated piece a stand-in needs, in the chapter's words (vocab), else chapter I's (default)."""
        return self.vocab.get(key, default)

    # ---- collision ----
    def floor(self, x0, x1, y, safe=True, sid=None):
        """A solid floor (a Ground segment, flat): walkable from above, a ceiling from below."""
        s = {'a': vec(x0, y), 'b': vec(x1, y), 'kind': 'ground', 'safe': safe}
        if sid:
            s['id'] = sid
        self.ground.append(s)
        return s

    def slope(self, x0, y0, x1, y1, safe=True):
        self.ground.append({'a': vec(x0, y0), 'b': vec(x1, y1), 'kind': 'ground', 'safe': safe})

    def wall(self, x, y0, y1):
        self.ground.append({'a': vec(x, y0), 'b': vec(x, y1), 'kind': 'wall'})

    def ceiling(self, x0, x1, y):
        """The underside of something solid over a passage (a Ground segment: also a floor from above)."""
        self.ground.append({'a': vec(x0, y), 'b': vec(x1, y), 'kind': 'ceiling'})

    def ledge(self, x0, x1, y, safe=True, sid=None):
        """A one-way ledge: standable from above, passed from below and from the side."""
        s = {'a': vec(x0, y), 'b': vec(x1, y), 'safe': safe}
        if sid:
            s['id'] = sid
        self.one_way.append(s)
        return s

    def block(self, x0, x1, y0, y1, safe=True, walls=(True, True)):
        """A solid block: its top a floor, its sides walls (left, right), its bottom not needed (it stands on ground)."""
        self.floor(x0, x1, y1, safe)
        if walls[0]:
            self.wall(x0, y0, y1)
        if walls[1]:
            self.wall(x1, y0, y1)

    def pit(self, x0, x1, top_y, floor_y=-6.0, void_top=None):
        """A drop: walls down from both lips, an unsafe floor at floor_y, a void box (the void cut, A14.2)."""
        self.wall(x0, floor_y, top_y)
        self.wall(x1, floor_y, top_y)
        self.ground.append({'a': vec(x0, floor_y), 'b': vec(x1, floor_y), 'kind': 'ground', 'safe': False})
        vt = top_y - 1.85 if void_top is None else void_top
        self.voids.append({'min': vec(x0, floor_y), 'max': vec(x1, vt)})

    # ---- scenery and stand-ins ----
    def static(self, asset, x, y, z, scale=None, yaw=None, tint=None, shadows=None, pitch=None):
        s = {'asset': asset, 'pos': vec(x, y, z)}
        if scale is not None:
            s['scale'] = vec(*scale)
        if yaw is not None:
            s['yaw'] = r4(yaw)
        if pitch is not None:
            s['pitch'] = r4(pitch)          # the shell's pitch about x (+Y toward +Z): a piece stood on its edge
        if tint is not None:
            s['tint'] = tint
        if shadows is not None:
            s['shadows'] = shadows
        self.statics.append(s)
        return s

    def _generated(self, box, what, needs, storey, disc=None):
        """The generated piece the description names for this stand-in, placed when it is present (genpieces.py):
        (placed, the stand-in stays too)."""
        if self.gen is None:
            return False, False
        placed = self.gen.place(self, box, needs, what, disc)
        if placed is None:
            return False, False
        from genpieces import place_statics
        rule, n = place_statics(self, placed)
        self.gen_placed.append({'x0': r4(box[0]), 'x1': r4(box[1]), 'y0': r4(box[2]), 'y1': r4(box[3]), 'what': what,
                                'storey': storey, 'needs': needs, 'asset': rule['asset'], 'fit': rule.get('fit', 'span'),
                                'copies': n, 'module': self.name})
        return True, bool(rule.get('keep_standin'))

    def standin_box(self, x0, x1, y0, y1, z0, z1, tint, what, storey, needs):
        """A code-built box drawn where no generated piece exists yet (a stand-in: DIRECTOR_NOTES 54), recorded for
        the report's table of bare places. When the description names a generated piece for it and that piece is
        present, the piece is placed instead (genpieces.py) and the place is no longer bare."""
        done, keep = self._generated((x0, x1, y0, y1, z0, z1), what, needs, storey)
        if done and not keep:
            return None
        s = self.static('shape_cube', 0.5 * (x0 + x1), y0, 0.5 * (z0 + z1), scale=(x1 - x0, y1 - y0, z1 - z0), tint=tint)
        self.standins.append({'x0': r4(x0), 'x1': r4(x1), 'y0': r4(y0), 'y1': r4(y1), 'what': what, 'storey': storey,
                              'needs': needs, 'module': self.name})
        return s

    def standin_disc(self, gx, gy, gr, z, depth, tint, what, storey, needs):
        """A wheel or a dial seen face on (a flattened sphere: no rotation asked of the shell), a stand-in like the
        boxes; its generated piece, when present, is centred on it at its diameter."""
        done, keep = self._generated((gx - gr, gx + gr, gy - gr, gy + gr, z - 0.5 * depth, z + 0.5 * depth), what,
                                     needs, storey, disc=(gx, gy, gr, z))
        if done and not keep:
            return None
        s = self.static('shape_sphere', gx, gy - gr, z, scale=(2 * gr, 2 * gr, depth), tint=tint)
        self.standins.append({'x0': r4(gx - gr), 'x1': r4(gx + gr), 'y0': r4(gy - gr), 'y1': r4(gy + gr), 'what': what,
                              'storey': storey, 'needs': needs, 'module': self.name})
        return s

    # ---- the reachability check's records ----
    def platform(self, label, x0, x1, y, storey):
        self.reach_platforms.append({'label': label, 'x0': r4(x0), 'x1': r4(x1), 'y': r4(y), 'storey': storey,
                                     'module': self.name})

    def waypoint(self, label, x, y, stage=0, note=''):
        """A point of the critical path: she must be able to stand here (in this order) at this stage."""
        self.waypoints.append({'label': label, 'x': r4(x), 'y': r4(y), 'stage': stage, 'note': note, 'module': self.name})

    def note(self, x, y, text_):
        self.notes.append({'x': r4(x), 'y': r4(y), 'text': text_})


# =================================================================================================
# The kit (shared by the five chapters): pieces relative to their origin, copied from chapter I's file (the v1.0
# sprint's fit). A piece: asset, role, the offset of its origin from the thing's foot, its strike point (name, offset of
# the point from the foot, kind, sweep, plant, half_width, material) and its marks (relative to the piece's origin).
# =================================================================================================

KIT_Z = 0.35          # the iron stands just behind her plane (st_feel_lab zone2_z)

_POST_STANDIN = [
    ('shape_cylinder', (0, 0.0, 0.0), (0.1, 2.48, 0.1), '#CFC9BD'),
    ('shape_cube', (0, 1.35, 0.0), (0.56, 0.05, 0.05), '#CFC9BD'),
    ('shape_cube', (0, 1.35, 0.0), (0.16, 0.1, 0.12), '#C8A050'),
    ('shape_cube', (0, 1.34, -0.065), (0.12, 0.12, 0.01), '#9A7840'),
]
_POST_STANDIN_FULL = _POST_STANDIN + [
    ('shape_sphere', (0, 2.44, 0.0), (0.16, 0.16, 0.16), '#C8A050'),
    ('shape_cube', (0, 2.47, -0.085), (0.12, 0.12, 0.01), '#9A7840'),
    ('shape_cube', (0.23, 2.06, 0.0), (0.5, 0.04, 0.04), '#CFC9BD'),
    ('shape_cube', (0.45, 2.05, 0.0), (0.14, 0.1, 0.12), '#C8A050'),
    ('shape_cube', (0.45, 2.04, -0.065), (0.12, 0.12, 0.01), '#9A7840'),
]
_BOLLARD_STANDIN = [
    ('shape_cylinder', (0.0, 0.0, 0.0), (0.24, 0.54, 0.24), '#CFC9BD'),
    ('shape_cube', (0.0, 0.54, 0.0), (0.24, 0.06, 0.24), '#C8A050'),
    ('shape_cube', (0.0, 0.595, 0.0), (0.12, 0.01, 0.12), '#9A7840'),
]
# the marks of each post asset (bar, crown, bracket) relative to the post's origin
_POST_MARKS = {
    'pk_post_full_a': {'bar': (-0.0225, 1.4145, -0.3818), 'crown': (-0.0075, 2.5619, -0.0238), 'bracket': (0.4259, 2.1304, -0.0228)},
    'pk_post_full_b': {'bar': (0.0386, 1.4027, -0.1451), 'crown': (-0.0044, 2.5624, -0.0272), 'bracket': (0.4294, 2.1036, -0.0145)},
    'pk_post_full_c': {'bar': (0.0277, 1.3986, -0.1591), 'crown': (0.0068, 2.5608, -0.0251), 'bracket': (0.3939, 2.095, -0.0178)},
    'pk_post_plain_a': {'bar': (-0.038, 1.4016, -0.1329)},
    'pk_post_plain_b': {'bar': (0.0386, 1.4027, -0.1451)},
}
_LANTERN_MARK = {'pk_lantern_a': (-0.0043, -0.1631, -0.1751), 'pk_lantern_b': (0.0699, -0.1965, -0.1575)}
_BOLLARD_MARK = {'pk_bollard_a': (-0.0073, 0.561, -0.0699), 'pk_bollard_b': (0.0019, 0.561, -0.0791),
                 'pk_bollard_c': (0.0066, 0.5613, -0.0582)}
_BELL_MARK = (-0.0025, -0.3196, -0.1202)
_BOARD_MARK = {'pk_board_sign_1': (-0.0019, -0.4634, 0.0047), 'pk_board_sign_2': (-0.0019, -0.6634, 0.0047),
               'pk_board_sign_3': (-0.0019, -0.7634, 0.0047), 'pk_board_sign_4': (-0.0019, -0.5634, 0.0047)}
# a board's strike point below its origin (sign_1 0.45, sign_2 0.65, sign_3 0.75, sign_4 0.55 in chapter I)
_BOARD_DROP = {'pk_board_sign_1': 0.45, 'pk_board_sign_2': 0.65, 'pk_board_sign_3': 0.75, 'pk_board_sign_4': 0.55}

POSTS = ('pk_post_full_c', 'pk_post_full_b', 'pk_post_full_a', 'pk_post_plain_b', 'pk_post_plain_a')
LANTERNS = ('pk_lantern_b', 'pk_lantern_a')
BOLLARDS = ('pk_bollard_a', 'pk_bollard_b', 'pk_bollard_c')


def _standin(shapes, x, y, z):
    out = []
    for asset, off, scale, tint in shapes:
        s = {'asset': asset, 'pos': vec(x + off[0], y + off[1], z + off[2]), 'scale': vec(*scale), 'tint': tint}
        out.append(s)
    return out


def _point(pid, kind, x, y, sweep, plant, half_width, material, lamp=None):
    p = {'id': pid, 'kind': kind, 'at': vec(x, y), 'sweep': sweep, 'plant': plant, 'patch': 0.12,
         'half_width': half_width, 'material': material}
    if lamp is not None:
        p['lamp'] = lamp     # a lamp id here; the assembler writes its index
    return p


def lamp_post(pc, thing, x, y, asset, lantern, lamp):
    """A lamp post (a post with its lantern): its port lights `lamp` (a dict: id, lit, hour 'HH:MM' or None,
    kindled, takes); the plain posts carry the bar only, the full ones the bar, crown and bracket (iron to plant on)."""
    full = 'full' in asset
    pts = [_point(thing + '.bar', 'iron', x, y + 1.4, False, True, 0.05, 'iron')]
    pts.append(_point(thing + '.port', 'port', x, y + 2.2, True, False, 0.05, 'glass', lamp=lamp['id']))
    if full:
        pts.append(_point(thing + '.crown', 'iron', x, y + 2.6, False, True, 0.05, 'iron'))
        pts.append(_point(thing + '.bracket', 'iron', x + 0.45, y + 2.1, False, True, 0.05, 'iron'))
    pc.points.extend(pts)
    marks = [{'point': thing + '.' + k, 'at': vec(*v)} for k, v in _POST_MARKS[asset].items()]
    pc.kit.append({'asset': asset, 'thing': thing, 'role': 'post', 'pos': vec(x, y, KIT_Z), 'point': thing + '.bar',
                   'marks': marks, 'stand_in': _standin(_POST_STANDIN_FULL if full else _POST_STANDIN, x, y, KIT_Z)})
    pc.kit.append({'asset': lantern, 'thing': thing, 'role': 'lantern', 'pos': vec(x, y + 2.4, KIT_Z),
                   'point': thing + '.port', 'marks': [{'point': thing + '.port', 'at': vec(*_LANTERN_MARK[lantern])}]})
    l = {'id': lamp['id'], 'flame': vec(x, y + 2.2), 'lit': bool(lamp.get('lit', False)),
         'hour': hour_min(lamp.get('hour')) if lamp.get('lit') else -1, 'kindled': int(lamp.get('kindled', 0)),
         'takes': [hour_min(t) for t in lamp['takes']] if lamp.get('takes') else [-1, -1]}
    pc.lamps.append(l)
    return l


def bollard(pc, thing, x, y, asset):
    pc.points.append(_point(thing + '.top', 'iron', x, y + 0.6, True, True, 0.1, 'iron'))
    pc.kit.append({'asset': asset, 'thing': thing, 'role': 'bollard', 'pos': vec(x, y, KIT_Z), 'point': thing + '.top',
                   'marks': [{'point': thing + '.top', 'at': vec(*_BOLLARD_MARK[asset])}],
                   'stand_in': _standin(_BOLLARD_STANDIN, x, y, KIT_Z)})


def bell(pc, thing, x, y, kind='lane'):
    """A bell on its gallows: 'lane' (the bell 0.6 m east of the post, its mouth 2.45 m up), 'street' (0.6 m west,
    2.5 m up) or 'high' (1.2 m west, 4.97 m up: the gallows sunk 0.28 m as in chapter I)."""
    if kind == 'lane':
        gx, gy, bx, by, py = x - 0.6, y, x, y + 2.73, y + 2.45
        gallows = 'pk_gallows_lane_bell'
        si = [('shape_cylinder', (0.0, 0.0, 0.0), (0.1, 2.96, 0.1), '#CFC9BD'), ('shape_cube', (0.33, 2.9, 0.0), (0.76, 0.05, 0.05), '#CFC9BD')]
    elif kind == 'street':
        gx, gy, bx, by, py = x + 0.6, y, x, y + 2.78, y + 2.5
        gallows = 'pk_gallows_bell'
        si = [('shape_cylinder', (0.0, 0.0, 0.0), (0.1, 3.01, 0.1), '#CFC9BD'), ('shape_cube', (-0.33, 2.95, 0.0), (0.76, 0.05, 0.05), '#CFC9BD')]
    else:
        gx, gy, bx, by, py = x + 1.2, y - 0.28, x, y + 5.25, y + 4.97
        gallows = 'pk_gallows_high_bell'
        si = [('shape_cylinder', (0.0, 0.28, 0.0), (0.1, 5.48, 0.1), '#CFC9BD'), ('shape_cube', (-0.66, 5.7, 0.0), (1.36, 0.05, 0.05), '#CFC9BD')]
    pc.kit.append({'asset': gallows, 'thing': thing, 'role': 'gallows', 'pos': vec(gx, gy, KIT_Z), 'stand_in': _standin(si, gx, gy, KIT_Z)})
    pc.points.append(_point(thing + '.bell', 'bell', bx, py, True, False, 0.05, 'bronze'))
    pc.kit.append({'asset': 'pk_bell', 'thing': thing, 'role': 'bell', 'pos': vec(bx, by, KIT_Z), 'point': thing + '.bell',
                   'marks': [{'point': thing + '.bell', 'at': vec(*_BELL_MARK)}]})


def signs(pc, thing, x, y, boards):
    """A sign post with its boards: boards = [(asset, dx)] (dx from the post); one board: the single post
    (pk_signpost_sign_3 when it hangs east, pk_signpost_sign_4 west), two: the pair post."""
    if len(boards) == 2:
        post = 'pk_signpost_pair_1_2'
        si = [('shape_cylinder', (0.0, 0.0, 0.0), (0.1, 2.66, 0.1), '#CFC9BD'), ('shape_cube', (0.0, 2.6, 0.0), (1.8, 0.05, 0.05), '#CFC9BD')]
    else:
        east = boards[0][1] > 0
        post = 'pk_signpost_sign_3' if east else 'pk_signpost_sign_4'
        si = [('shape_cylinder', (0.0, 0.0, 0.0), (0.1, 2.66, 0.1), '#CFC9BD'),
              ('shape_cube', (0.2 if east else -0.2, 2.6, 0.0), (0.7, 0.05, 0.05), '#CFC9BD')]
    pc.kit.append({'asset': post, 'thing': thing, 'role': 'sign_post', 'pos': vec(x, y, KIT_Z), 'stand_in': _standin(si, x, y, KIT_Z)})
    for i, (asset, dx) in enumerate(boards):
        name = '%s_%d' % (thing, i + 1) if len(boards) > 1 else thing
        bx = x + dx
        pc.points.append(_point(name + '.sign', 'sign', bx, y + 2.6 - _BOARD_DROP[asset], True, False, 0.05, 'iron'))
        pc.kit.append({'asset': asset, 'thing': name, 'role': 'board', 'pos': vec(bx, y + 2.6, KIT_Z), 'point': name + '.sign',
                       'marks': [{'point': name + '.sign', 'at': vec(*_BOARD_MARK[asset])}]})


def door_lamp(pc, thing, x, y, asset):
    pc.kit.append({'asset': asset, 'thing': thing, 'role': 'door_lamp', 'pos': vec(x, y, 1.66),
                   'stand_in': [{'asset': 'shape_cylinder', 'pos': vec(x, y, 1.66), 'scale': vec(0.12, 2.4, 0.12),
                                 'tint': '#CFC9BD', 'shadows': False}]})


def hour_min(h):
    """'HH:MM' -> minutes (None -> -1)."""
    if h is None:
        return -1
    if isinstance(h, int):
        return h
    hh, mm = h.split(':')
    return int(hh) * 60 + int(mm)
