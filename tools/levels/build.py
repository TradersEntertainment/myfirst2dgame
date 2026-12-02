#!/usr/bin/env python3
"""The level builder (the rework's content pass, docs/handoff/briefs/rework_content.md item 1): a compact chapter
description, tools/levels/chapters/<id>.json (a sequence of modules with parameters, the street's and the memory
dungeon's), becomes the chapter's probe sections, merged into the chapter file.

    /opt/sunturn/venv/bin/python tools/levels/build.py <id>            write the chapter file (Content/Sunturn/Data/<probe>)
    /opt/sunturn/venv/bin/python tools/levels/build.py <id> --check    exit 1 when the file differs from what the builder
                                                                         writes (the chapter's test)
    ... --report        print the chapter's numbers (length, storeys, lamps, foes, the spark count)
    ... --out <file>    write there instead (the file is still read from the data folder)
    ... --bare          the table of the places still drawn by code-built stand-ins
    ... --pieces        the table of the places a generated piece now fills (the description's "pieces")
    ... --meshes <dir>  look for the generated pieces there (default Sunturn/SourceAssets/meshes)

The generation rounds (docs/design/env/rework_generation_plan.json; round A: docs/handoff/briefs/rework_gen_roundA_pc.md):
a description's "pieces" names the generated piece each kind of stand-in becomes and how it is fitted to the stand-in's
box (tools/levels/genpieces.py). A piece is placed only once its cozykit sidecar is on disk (ingested and fitted on the
PC, not a stand-in); until then the stand-in stays and the chapter file does not change. Presentation only: statics.

WHAT THE BUILDER OWNS in the chapter file (and writes whole): "about", "backdrop", "statics", "kit", "collision",
"strike", "regions", "seams", "townsperson", "combat", and inside "lab" its "strip" and its "combat" switch; "updrafts"
is written when the chapter has a warm column (stage 2a: Kapadokya's, retuned) and removed otherwise (chapters I, III).
EVERYTHING ELSE IS KEPT BYTE FOR BYTE: version, demo, start_hour, goal_end_hour, texts, looks, look, chapter, the
titles and subtitles, next_chapter, lab.about and lab.camera (the owner's tuned values).

Stage 2a (chapters II and III): a description may also carry "vocab" and "tints" (the country's names and colours for
its stand-ins), "foe_hour", "assumes" (the abilities the chapter starts with: reach.py's state and the route's header
for the bot), "record_gear" (the forge levels the bot's record starts with), "shut" (what must need what: reach.py's
"needs it" proofs), "combat.teach" (the help strip's rows) and, per module, "props" and "foes".
The kept members' text is never parsed and written again (jsonw.merge_object_text keeps their bytes).

Deterministic: no clock, no random source, numbers rounded to 4 decimals (jsonw.num); the same description and the
same kept members give the same bytes.

The Memory Bell (integration B's data, fixed by the director on 2026-12-01: regions[].bell = {point, ability, cores,
bridge, reach, reach_up}, the Time Bridge a "geometry" bridge row with its own a and b and no plate) is written when the
description's "emit_bell" is true (chapter I: yes). A lab that does not read it yet (this copy before B's code is merged)
refuses the file; `--no-bell --out <file>` writes a variant without the bell and the bridge for such a lab (never the
chapter file; native/demo/probe_chapter1_stage1.json is the one the stage-1 record plays on).

What the builder refuses (ValueError, nothing written): a backdrop whose edge the dungeon's view would see; a charm in a
breakable that is not a niche, or not a found charm of gear.json found in this chapter, or twice, or a found charm of
this chapter placed nowhere (REWORK 8.3; integration B's `breakables[].charm`); an arena whose "floor_y" is not the
floor under its gates (integration B wakes a keeper only while her feet are within 2.5 m of that floor, so an arena may
stand over or under walkable ground).
"""
import argparse
import json
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import jsonw                        # noqa: E402
from geom import Piece, r4          # noqa: E402
from modules import Ctx, MODULES, extra_foes    # noqa: E402

REPO = os.path.dirname(os.path.dirname(HERE))
DATA = os.path.join(REPO, 'Sunturn', 'Content', 'Sunturn', 'Data')
CHAPTERS = os.path.join(HERE, 'chapters')

OWNED_TOP = ('about', 'backdrop', 'statics', 'kit', 'collision', 'strike', 'regions', 'seams', 'townsperson', 'combat')
OWNED_LAB = ('strip', 'combat')
REMOVED_TOP = ('updrafts',)

# the camera the backdrop must cover (REWORK 3.1, 3.5, ruling 4 and 20: 19 m, arenas 21 m, 22 m the widest; 16:9 and
# 21:9; a 10 % margin on the view)
COVER_DISTANCES = (19.0, 21.0, 22.0)
COVER_ASPECTS = (16.0 / 9.0, 21.0 / 9.0)
COVER_MARGIN = 1.10
VIEW_EDGE = 7.3          # the camera clamp: the view at 19 m is 7.49 m to each side at her plane; the clamp keeps
                         # 0.2 m of the end walls in view


def load_desc(cid):
    path = os.path.join(CHAPTERS, '%s.json' % cid)
    with open(path, encoding='utf-8') as f:
        return json.load(f)


def load_data_json(data, name):
    with open(os.path.join(data, name), encoding='utf-8') as f:
        return json.load(f)


# =================================================================================================
# Assembly
# =================================================================================================

def assemble(desc, meshes=None):
    """Runs the modules: the street's from its x0 eastward, each where the last ended; the dungeon's all from the
    dungeon's x0 (its storeys share the region). Returns (street, dungeon, chapter) pieces. `meshes`: where the
    generated pieces the description's "pieces" names are looked for (default Sunturn/SourceAssets/meshes)."""
    ctx = Ctx(desc, meshes)
    street = Piece('street')
    x = float(desc['street']['x0'])
    street.x0 = x
    for m in desc['street']['modules']:
        fn = MODULES[m['type']]
        pc = fn(ctx, m['name'], x, float(m.get('y0', 0.0)), m)
        module_extras(ctx, pc, m, x)
        street.add(pc)
        x = pc.x1
    street.x1 = x
    dungeon = Piece('dungeon')
    if 'dungeon' in desc:
        dx = float(desc['dungeon']['x0'])
        dungeon.x0 = dx
        dungeon.x1 = dx + float(desc['dungeon']['length'])
        for m in desc['dungeon']['modules']:
            fn = MODULES[m['type']]
            pc = fn(ctx, m['name'], dx, 0.0, m)
            module_extras(ctx, pc, m, dx)
            dungeon.add(pc)
    chapter = Piece('chapter')
    chapter.add(street)
    chapter.add(dungeon)
    chapter.x0 = street.x0
    chapter.x1 = street.x1
    # the critical path in the order she walks it: the street up to the seam house's door, the dungeon (entry to exit),
    # then the rest of the street
    wps = street.waypoints
    at = next((k for k, w in enumerate(wps) if w.get('note', '').startswith('enter:')), None)
    if at is not None and dungeon.waypoints:
        chapter.waypoints = wps[:at + 1] + dungeon.waypoints + wps[at + 1:]
    return street, dungeon, chapter


def module_extras(ctx, pc, m, x0):
    """What any module may carry (stage 2a): "props" [[asset, dx, y, z]] (the chapter's own scenery ids placed by hand
    where a module wants a landmark: a torii corridor, a pavilion, a waterfall) and "foes" (extra foes: modules.extra_foes)."""
    for pr in m.get('props', []):
        pc.static(pr[0], x0 + float(pr[1]), float(pr[2]), float(pr[3]))
    if m.get('foes'):
        extra_foes(ctx, pc, x0, m['foes'])


def region_defs(desc, street, dungeon):
    regs = []
    regs.append({'id': 'street', 'x': [r4(street.x0), r4(street.x1)],
                 'camera_x': [r4(street.x0 + VIEW_EDGE), r4(street.x1 - VIEW_EDGE)], 'look': 'street',
                 'entry': street.start})
    if 'dungeon' in desc:
        d = desc['dungeon']
        r = {'id': d['id'], 'x': [r4(dungeon.x0), r4(dungeon.x1)],
             'camera_x': [r4(dungeon.x0 + VIEW_EDGE), r4(dungeon.x1 - VIEW_EDGE)], 'look': 'memory',
             'entry': dungeon.dungeon_entry, 'door': dungeon.dungeon_door, 'seam': d['seam']}
        if desc.get('emit_bell') and dungeon.bell is not None:
            r['bell'] = dict(dungeon.bell)
        regs.append(r)
    return regs


# =================================================================================================
# What the builder refuses to write
# =================================================================================================

def check_charms(desc, chapter, gear):
    """A charm lies in a niche (integration B's `breakables[].charm`: given once when it breaks): a found charm of
    gear.json found in this chapter (REWORK 8.3: II Ayna Dislisi, III Agir Cekic Carki, IV Son Nefes Cani), once; and
    the chapter's found charm lies somewhere."""
    charms = gear.get('charms', {})
    placed = {}
    for b in chapter.breakables:
        key = b.get('charm')
        if key is None:
            continue
        c = charms.get(key)
        if b['kind'] != 'niche':
            raise ValueError("%s: a charm lies only in a niche (this is a %s)" % (b['id'], b['kind']))
        if c is None:
            raise ValueError("%s: no charm '%s' in gear.json" % (b['id'], key))
        if c.get('source') != 'found' or str(c.get('found_in')) != str(desc['id']):
            raise ValueError("%s: '%s' is not found in chapter %s (gear.json: %s%s)" % (
                b['id'], key, desc['id'], c.get('source'), (', chapter %s' % c['found_in']) if 'found_in' in c else ''))
        if key in placed:
            raise ValueError("%s: the charm '%s' already lies in %s" % (b['id'], key, placed[key]))
        placed[key] = b['id']
    for key, c in sorted(charms.items()):
        if c.get('source') == 'found' and str(c.get('found_in')) == str(desc['id']) and key not in placed:
            raise ValueError("chapter %s's found charm '%s' lies in no niche (give a niche \"charm\": \"%s\")"
                             % (desc['id'], key, key))
    return placed


# the owner's glyph rule for player text (REWORK ruling 36): Turkish and English Latin plus these
TEXT_EXTRA = set('·—…“”') | set('çÇğĞıİöÖşŞüÜâÂîÎûÛ')


def check_glyphs(chapter):
    """The player text the builder writes (the seam houses' titles, hour tags, memories and lines; the townsperson's
    name and words) holds no glyph outside Turkish and English Latin and · — … “ ” (stage 2b: the curly apostrophe of
    the v1.0 tables is written as a plain one)."""
    texts = []
    for s in chapter.seams:
        for k in ('title', 'hour_tag', 'memory_title', 'secret'):
            texts.extend(s.get(k, []))
    t = chapter.townsperson or {}
    texts.extend(t.get('name', []))
    for pair in t.get('before', []) + t.get('after', []):
        texts.extend(pair)
    for s in texts:
        for ch in s:
            if ord(ch) >= 128 and ch not in TEXT_EXTRA:
                raise ValueError('player text %r holds U+%04X (ruling 36: Turkish and English Latin plus · — … “ ” only)'
                                 % (s[:40], ord(ch)))


def check_segments(chapter):
    """No zero-length collision segment (the lab ignores one with a warning, and a chapter must read cleanly)."""
    for s in chapter.ground + chapter.one_way + chapter.barriers:
        if s['a'] == s['b']:
            raise ValueError('a zero-length segment at %s (a module whose part has no extent)' % (s['a'],))


def check_arenas(chapter):
    """Each arena's floor_y is the floor under it (at its enter_x and its keeper's home): integration B's start check
    wakes a keeper only while her feet are within 2.5 m of that floor."""
    floors = [g for g in chapter.ground + chapter.one_way
              if g.get('kind', 'ground') == 'ground' and abs(g['a'][1] - g['b'][1]) < 1e-6]
    for name, a in (('arena', chapter.arena), ('guardian', chapter.guardian)):
        if a is None:
            continue
        for what, x in (('enter_x', a['enter_x']), ('home', a['home'][0])):
            if not any(min(g['a'][0], g['b'][0]) <= x <= max(g['a'][0], g['b'][0]) and abs(g['a'][1] - a['floor_y']) < 1e-3
                       for g in floors):
                raise ValueError('the %s of %s: no floor at y %s under its %s (x %s)'
                                 % (name, a['keeper'], jsonw.num(a['floor_y']), what, jsonw.num(x)))


# =================================================================================================
# The backdrop: the chapter's own cards, scaled and moved so no edge shows (REWORK 3.5, ruling 4)
# =================================================================================================

def view_box(cam, D, z, aspect):
    """The view's half width, half height and centre offset (above the framed ground) at depth z behind her plane,
    the camera D in front of it: the lab's pose (st_feel_lab camera; phase1__final.md section 3)."""
    t = math.tan(math.radians(0.5 * cam['fov_v']))
    hh = (D + z) * t
    hw = hh * aspect
    off = cam['height'] + (cam['target_height'] - cam['height']) * (D + z) / D
    return hw, hh, off


def cover_need(cam, z, cam_lo, cam_hi, frame_lo, frame_hi):
    """The span a row of cards at depth z must cover: [x0, x1, y0, y1]."""
    x0, x1, y0, y1 = 1e9, -1e9, 1e9, -1e9
    for D in COVER_DISTANCES:
        for a in COVER_ASPECTS:
            hw, hh, off = view_box(cam, D, z, a)
            hw *= COVER_MARGIN
            hh *= COVER_MARGIN
            x0 = min(x0, cam_lo - hw)
            x1 = max(x1, cam_hi + hw)
            y0 = min(y0, frame_lo + off - hh)
            y1 = max(y1, frame_hi + off + hh)
    return x0, x1, y0, y1


def extend_backdrop(desc, cam, street_cam, frame, dungeon_cam=None):
    """The cards of the description (their ids, native sizes, anchors, depth, nits; never a new id), each row (one
    depth) scaled uniformly and moved so that it covers the street's views; a row of several cards is tiled edge to
    edge in the order given. Raises when the dungeon's view could see a card's edge."""
    cards = desc['backdrop']
    rows = {}
    for c in cards:
        rows.setdefault(c['z'], []).append(c)
    out = []
    spans = []
    for z in sorted(rows, reverse=True):
        row = rows[z]
        x0, x1, y0, y1 = cover_need(cam, z, street_cam[0], street_cam[1], frame[0], frame[1])
        w = row[0]['width']
        h = row[0]['height']
        n = len(row)
        s = max((x1 - x0) / (n * w), (y1 - y0) / h)
        s = math.ceil(s * 100.0) / 100.0
        total = n * w * s
        left = 0.5 * (x0 + x1) - 0.5 * total
        bottom = 0.5 * (y0 + y1) - 0.5 * h * s
        for i, c in enumerate(row):
            cx = left + (i + 0.5) * w * s
            card = {'asset': c['asset'], 'x': c['x'], 'y': c['y'], 'z': c['z'], 'width': c['width'], 'height': c['height'],
                    'nits': c['nits'], 'scale': [s, s], 'offset': [r4(cx - c['x']), r4(bottom - c['y'])]}
            out.append(card)
        spans.append((z, left, left + total, bottom, bottom + h * s))
    if dungeon_cam is not None:
        for z, sx0, sx1, _, _ in spans:
            for D in COVER_DISTANCES:
                for a in COVER_ASPECTS:
                    hw, _, _ = view_box(cam, D, z, a)
                    if dungeon_cam[0] - hw * COVER_MARGIN <= sx1 or dungeon_cam[1] + hw * COVER_MARGIN <= sx0:
                        raise ValueError('the dungeon\'s view would see the edge of the cards at depth %s (x %.1f - %.1f): '
                                         'move the dungeon east' % (z, sx0, sx1))
    return out, spans


# =================================================================================================
# The sections
# =================================================================================================

def frame_range(street):
    """The framed ground's range in the street (REWORK 3.2: the void floor -2.0 m; the highest a double jump off the
    highest floor takes the frame above the dead zone)."""
    ys = [s['a'][1] for s in street.ground if s['a'][1] == s['b'][1] and s.get('kind') == 'ground' and s.get('safe')]
    ys += [s['a'][1] for s in street.one_way]
    lo = -2.0 if street.voids else min(ys) - 0.4
    lo = min(lo, min(ys) - 0.4)        # stage 2a: a passage under the street (chapter II) is framed too
    hi = max(ys) + 2.4 + 1.6 - 2.3
    return lo, hi


def strike_section(chapter, desc=None):
    lamps = chapter.lamps
    if desc is not None and desc.get('act3_test'):
        lamps = [dict(l, lit=True, hour=18 * 60 + 47, kindled=1) if l['id'] == 'lamp_4' else l for l in lamps]
    index = {l['id']: i for i, l in enumerate(lamps)}
    points = []
    for p in chapter.points:
        q = dict(p)
        if 'lamp' in q:
            q['lamp'] = index[q['lamp']]
        points.append(q)
    living = []
    pigeon = None
    if chapter.pigeon is not None:
        px0, px1, py = chapter.pigeon
        living.append({'id': 'pigeon', 'at': [r4(px0), r4(py + 0.12)], 'radius': 0.12})
        pigeon = {'path': [r4(px0), r4(px1)], 'speed': 0.3, 'pause_steps': 90}
    lamp_rows = [{'id': l['id'], 'flame': l['flame'], 'lit': l['lit'], 'hour': l['hour'], 'kindled': l['kindled'],
                  'takes': l['takes']} for l in lamps]
    sec = [('about', jsonw.text('The chapter\'s strike points (A9.1: st::parse_strike_point), the lamps they serve (lit, '
                                'hour in minutes, kindled order, takes [from, to) minutes: A6\'s refusal), the living (A10.3) '
                                'and the pigeon. Written by tools/levels/build.py.')),
           ('start', jsonw.compact(chapter.start))]
    sec.append(('points', '[\n' + ',\n'.join('      ' + jsonw.compact(p) for p in points) + '\n    ]'))
    sec.append(('lamps', '[\n' + ',\n'.join('      ' + jsonw.compact(l) for l in lamp_rows) + '\n    ]'))
    sec.append(('living', jsonw.compact(living)))
    if pigeon:
        sec.append(('pigeon', jsonw.compact(pigeon)))
    return jsonw.write_object(sec, 2)


def list_block(items, level=2):
    pad = jsonw.INDENT * level
    if not items:
        return '[]'
    return '[\n' + ',\n'.join(pad + jsonw.compact(i) for i in items) + '\n' + jsonw.INDENT * (level - 1) + ']'


def collision_section(chapter, desc=None):
    ground = list(chapter.ground)
    if desc is not None and desc.get('act3_test') and chapter.time_bridge is not None:
        tb = chapter.time_bridge
        ground.append({'a': tb['a'], 'b': tb['b'], 'kind': 'ground', 'safe': True})
    sec = [('plane_z', '0'), ('segments', list_block(ground, 3))]
    if chapter.one_way:
        sec.append(('one_way', list_block(chapter.one_way, 3)))
    if chapter.barriers:
        sec.append(('barriers', list_block(chapter.barriers, 3)))
    sec.append(('voids', list_block(chapter.voids, 3)))
    return jsonw.write_object(sec, 2)


def kit_section(desc, chapter):
    sec = [('about', jsonw.text(desc.get('kit_about', 'The chapter\'s iron (the play line\'s generated kit) bound to its '
                                                       'strike points. Written by tools/levels/build.py.'))),
           ('covers', '[]'), ('ground_stand_in', '[]'), ('ground_bed', '[]'),
           ('pieces', list_block(chapter.kit, 3))]
    return jsonw.write_object(sec, 2)


def combat_section(desc, chapter, loot):
    c = desc['combat']
    sec = [('seed', jsonw.num(int(c.get('seed', 1)))), ('view_half', jsonw.num(float(c.get('view_half', 7.5))))]
    if chapter.lokum is not None:
        sec.append(('lokum', jsonw.compact({'at': chapter.lokum, 'lokum_hour': c.get('lokum_hour', '18:30')})))
    sec.append(('foes', list_block(chapter.foes, 3)))
    sec.append(('breakables', list_block(chapter.breakables, 3)))
    sec.append(('hazards', list_block(chapter.hazards, 3)))
    sec.append(('bulbs', list_block(chapter.bulbs, 3)))
    if chapter.arena is not None:
        sec.append(('arena', jsonw.compact(chapter.arena)))
    if chapter.guardian is not None:
        sec.append(('guardian', jsonw.compact(chapter.guardian)))
    sec.append(('ground_lamps', list_block(chapter.ground_lamps, 3)))
    sec.append(('plates', list_block(chapter.plates, 3)))
    geometry = list(chapter.geometry)
    if desc.get('emit_bell') and chapter.time_bridge is not None:
        geometry.append(chapter.time_bridge)
    sec.append(('geometry', list_block(geometry, 3)))
    sec.append(('platforms', list_block(chapter.platforms, 3)))
    if chapter.tower_lamp:
        sec.append(('tower_lamp', jsonw.text(chapter.tower_lamp)))
    if c.get('teach'):
        # where the chapter teaches a verb (integration B's help strip: presentation only, not in a record's hash)
        sec.append(('teach', list_block([{'verb': t['verb'], 'x': [jsonw_num(t['x'][0]), jsonw_num(t['x'][1])]} for t in c['teach']], 3)))
    return jsonw.write_object(sec, 2)


def jsonw_num(v):
    return round(float(v), 4)


def seams_section(desc, chapter):
    # in the order of their ids: the house's index is its place in this list (the progress file's memories_mask bit
    # (chapter - 1) * 2 + house, the finale's meeting at chapter I's house 0): seam_1 stays house 0
    rows = []
    for s in sorted(chapter.seams, key=lambda s: s['id']):
        q = {'id': s['id'], 'at': s['at'], 'z': s.get('z', 4.6), 'depth_offset': s.get('depth_offset', 1.02)}
        if 'bridge' in s:
            q['bridge'] = s['bridge']
        for k in ('asset', 'title', 'hour_tag', 'memory_title', 'secret', 'dungeon', 'reach'):
            if k in s:
                q[k] = s[k]
        rows.append(q)
    return '[\n' + ',\n'.join('    ' + jsonw.block(r, 3, 120) for r in rows) + '\n  ]'


def townsperson_section(chapter):
    t = chapter.townsperson
    q = {'asset': t['asset'], 'x': t['x'], 'z': t.get('z', 0.85), 'name': t['name'], 'before': t['before'],
         'after': t['after'], 'talk_range': t.get('talk_range', 2.2)}
    return jsonw.block(q, 2, 100)


def strip_section(chapter, regions, street):
    lo, hi = regions[0]['camera_x']
    s = {'start': chapter.start, 'zone1': [r4(street.x0), r4(street.x1)], 'zone2_x1': r4(street.x1),
         'zone3_x1': r4(street.x1), 'camera_x': [lo, hi]}
    if chapter.gate is not None:
        s['gate'] = chapter.gate
    return jsonw.write_object([(k, jsonw.compact(v)) for k, v in s.items()], 3)


def about_text(desc):
    return jsonw.text(
        '%s: the chapter\'s own data, written by tools/levels/build.py from tools/levels/chapters/%s.json (the rework\'s '
        'content pass: REWORK_2026_12.md 10, 11; never edit the owned members by hand: change the description and build '
        'again; tools/levels/reach.py proves it playable). The builder owns about, backdrop, statics, kit, collision, '
        'strike, regions, seams, townsperson, combat, lab.strip and lab.combat; every other member is kept byte for byte '
        '(texts, looks, look, lab.camera, the titles). backdrop: x / y = the middle of a card\'s lower edge, z = depth '
        'behind the lane, nits = its emit_card EmissiveStrength; scale [x, y] and offset [x, y] (ruling 4) draw the card '
        'larger about that point and move it (no edge at 19, 21 or 22 m, 16:9 and 21:9, a 10 %% margin, the frame from '
        'the void floor to a double jump off the summit). statics: the chapter\'s own scenery ids placed by module; '
        'shape_cube statics are code-built stand-ins (DIRECTOR_NOTES 54) where no generated piece exists yet (the report\'s '
        'table of bare places).%s' % (desc['title'], desc['id'], desc.get('about_more', '')))


def build_sections(desc, data=DATA, file_text=None, meshes=None):
    """(street, dungeon, chapter, top-level owned [(key, text)], lab owned [(key, text)], report)."""
    street, dungeon, chapter = assemble(desc, meshes)
    if file_text is None:
        with open(os.path.join(data, desc['probe']), encoding='utf-8') as f:
            file_text = f.read()
    root = json.loads(file_text)
    cam = root['lab']['camera']
    regions = region_defs(desc, street, dungeon)
    frame = frame_range(street)
    dcam = regions[1]['camera_x'] if len(regions) > 1 else None
    cards, spans = extend_backdrop(desc, cam, regions[0]['camera_x'], frame, dcam)
    statics = chapter.statics
    combat = load_data_json(data, 'combat.json')
    loot = combat['loot']
    charms = check_charms(desc, chapter, load_data_json(data, 'gear.json'))
    check_arenas(chapter)
    check_glyphs(chapter)
    check_segments(chapter)
    owned = [
        ('about', about_text(desc)),
        ('backdrop', list_block(cards, 2)),
        ('statics', list_block(statics, 2)),
        ('kit', kit_section(desc, chapter)),
        ('collision', collision_section(chapter, desc)),
        ('strike', strike_section(chapter, desc)),
        ('regions', '[\n' + ',\n'.join('    ' + jsonw.compact(r) for r in regions) + '\n  ]'),
        ('seams', seams_section(desc, chapter)),
        ('townsperson', townsperson_section(chapter)),
        ('combat', combat_section(desc, chapter, loot)),
    ]
    for k in REMOVED_TOP:
        if k == 'updrafts' and chapter.updrafts:
            # stage 2a: Kapadokya's warm column (ruling 28; retuned so that it lifts her: the content report)
            owned.append((k, list_block(chapter.updrafts, 2)))
        else:
            owned.append((k, None))
    lab_owned = [('strip', strip_section(chapter, regions, street)), ('combat', 'true')]
    rep = report(desc, street, dungeon, chapter, combat, cards, spans, frame, regions)
    rep['charms'] = sorted(charms.items())
    return street, dungeon, chapter, owned, lab_owned, rep


def merge(file_text, owned, lab_owned):
    root_pairs = jsonw.members(file_text)
    lab_text = dict(root_pairs)['lab']
    new_lab = jsonw.merge_object_text(lab_text, lab_owned, level=2)
    return jsonw.merge_object_text(file_text, list(owned) + [('lab', new_lab)], level=1) + '\n'


# =================================================================================================
# The chapter's numbers (and the economy, REWORK 8.1)
# =================================================================================================

def spark_count(chapter, combat):
    loot = combat['loot']
    rows = []
    by = {}
    for f in chapter.foes:
        k = 'elder' if f.get('elder') else f['kind']
        by[k] = by.get(k, 0) + 1
    for k, n in sorted(by.items()):
        rows.append(('%s x%d' % (k, n), n * int(loot[k])))
    crates = [b for b in chapter.breakables if b['kind'] == 'crate']
    niches = [b for b in chapter.breakables if b['kind'] == 'niche']
    rows.append(('crates x%d' % len(crates), sum(int(b['loot']) for b in crates)))
    rows.append(('niches x%d' % len(niches), sum(int(b['loot']) for b in niches)))
    rows.append(('pogo bulbs x%d (first bounce)' % len(chapter.bulbs), len(chapter.bulbs) * int(loot['pogo_spring'])))
    if chapter.guardian is not None:
        rows.append(('the guardian', int(loot['guardian'])))
    if chapter.arena is not None:
        rows.append(('the keeper', int(loot['keeper'])))
    return rows, sum(v for _, v in rows)


def report(desc, street, dungeon, chapter, combat, cards, spans, frame, regions):
    rows, total = spark_count(chapter, combat)
    lamps = [(l['id'], l['flame'][0], l['flame'][1], l['lit']) for l in chapter.lamps]
    return {'street': [street.x0, street.x1], 'dungeon': [dungeon.x0, dungeon.x1], 'sparks': rows, 'spark_total': total,
            'lamps': lamps, 'ground_lamps': [(g['id'], g['x'], g['y']) for g in chapter.ground_lamps],
            'foes': [(f['id'], f['kind'], f['at'][0], f['at'][1], bool(f.get('elder'))) for f in chapter.foes],
            'cards': cards, 'card_spans': spans, 'frame': frame, 'regions': regions,
            'standins': chapter.standins, 'counts': {k: len(getattr(chapter, k)) for k in Piece.LISTS}}


def bare_table(chapter):
    """The places drawn by code-built stand-ins because no generated piece exists for them yet (DIRECTOR_NOTES 54): one
    row per kind of piece needed, its x ranges and storeys (markdown)."""
    rows = {}
    for s in chapter.standins:
        key = s['needs']
        r = rows.setdefault(key, {'spans': [], 'storeys': set(), 'what': set()})
        r['spans'].append((s['x0'], s['x1']))
        r['storeys'].add(s['storey'])
        r['what'].add(s.get('module') or s['what'].split(' ', 1)[0])
    lines = ['| needs (a generated piece) | x ranges | storey | modules |', '|---|---|---|---|']
    for need in sorted(rows, key=lambda k: min(a for a, _ in rows[k]['spans'])):
        r = rows[need]
        spans = sorted(r['spans'])
        merged = []
        for a, b in spans:
            if merged and a <= merged[-1][1] + 1.0:
                merged[-1][1] = max(merged[-1][1], b)
            else:
                merged.append([a, b])
        txt = ', '.join('%s - %s' % (jsonw.num(a), jsonw.num(b)) for a, b in merged)
        st = ', '.join(str(x) for x in sorted(r['storeys'], key=float))
        lines.append('| %s | %s | %s | %s |' % (need, txt, st, ', '.join(sorted(r['what']))))
    return '\n'.join(lines)


def print_report(rep):
    print('street x %.1f - %.1f (%.1f m), dungeon x %.1f - %.1f (%.1f m)' % (
        rep['street'][0], rep['street'][1], rep['street'][1] - rep['street'][0], rep['dungeon'][0], rep['dungeon'][1],
        rep['dungeon'][1] - rep['dungeon'][0]))
    print('lamps (strike): ' + ', '.join('%s x %.1f y %.1f%s' % (i, x, y, ' lit' if lit else '') for i, x, y, lit in rep['lamps']))
    print('ground lamps: ' + ', '.join('%s x %.1f y %.1f' % g for g in rep['ground_lamps']))
    print('foes: ' + ', '.join('%s%s' % (f[0], ' (elder)' if f[4] else '') for f in rep['foes']))
    print('sparks:')
    for k, v in rep['sparks']:
        print('  %-34s %4d' % (k, v))
    print('  %-34s %4d' % ('total', rep['spark_total']))
    print('frame range %.2f - %.2f m; cards: ' % rep['frame'] + ', '.join('%s x%.2f' % (c['asset'], c['scale'][0]) for c in rep['cards']))
    print('counts: ' + ', '.join('%s %d' % (k, v) for k, v in rep['counts'].items() if v))


def route_text(desc, chapter):
    """The critical path as the bot reads it: one waypoint a line, 'x y note label' (note '-' when none)."""
    lines = ['# %s: the critical path (tools/levels/build.py %s --route): x y note label; written by the builder from the '
             'same modules reach.py proves' % (desc['title'], desc['id'])]
    if desc.get('record_gear'):
        g = desc['record_gear']
        lines.append('# gear staff %d vessel %d shell %d' % (int(g.get('staff', 1)), int(g.get('vessel', 1)), int(g.get('shell', 1))))
    if desc.get('assumes'):
        lines.append('# abilities ' + ' '.join(desc['assumes']))
    for w in chapter.waypoints:
        lines.append('%s %s %s %s' % (jsonw.num(w['x']), jsonw.num(w['y']), w.get('note') or '-', w['label']))
    return '\n'.join(lines) + '\n'


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('chapter')
    ap.add_argument('--check', action='store_true')
    ap.add_argument('--report', action='store_true')
    ap.add_argument('--bare', action='store_true', help='print the table of bare places (stand-ins) as markdown')
    ap.add_argument('--pieces', action='store_true', help='print the table of the places a generated piece now fills '
                    '(the description\'s "pieces" whose piece is present: genpieces.py)')
    ap.add_argument('--meshes', help='look for the generated pieces there (default Sunturn/SourceAssets/meshes)')
    ap.add_argument('--data', default=DATA)
    ap.add_argument('--out')
    ap.add_argument('--no-bell', action='store_true', help='leave the Memory Bell\'s data out (needs --out)')
    ap.add_argument('--route', help='also write the critical path (the bot\'s route: x y note label, in order) to this file')
    ap.add_argument('--act3-test', action='store_true', help='a scratch variant for testing act 3 before the bell is wired: '
                    'no bell data, the Time Bridge as plain ground, lamp_4 lit (needs --out)')
    a = ap.parse_args(argv)
    desc = load_desc(a.chapter)
    if a.no_bell or a.act3_test:
        if not a.out:
            ap.error('--no-bell and --act3-test write a scratch variant: give --out')
        desc['emit_bell'] = False
        desc['act3_test'] = bool(a.act3_test)
    path = os.path.join(a.data, desc['probe'])
    with open(path, encoding='utf-8') as f:
        text = f.read()
    _, _, chapter, owned, lab_owned, rep = build_sections(desc, a.data, text, a.meshes)
    new = merge(text, owned, lab_owned)
    if a.route:
        with open(a.route, 'w', encoding='utf-8') as f:
            f.write(route_text(desc, chapter))
        print('build.py: wrote %s' % os.path.relpath(a.route, REPO))
    if a.report:
        print_report(rep)
    if a.bare:
        print(bare_table(chapter))
    if a.pieces:
        from genpieces import describe
        print(describe(chapter.gen_placed) if chapter.gen_placed else
              'no generated piece placed (none of the description\'s "pieces" is present yet)')
    if a.check:
        if new != text:
            print('build.py: %s differs from what the builder writes from chapters/%s.json (run tools/levels/build.py %s)'
                  % (desc['probe'], a.chapter, a.chapter))
            return 1
        print('build.py: %s is what chapters/%s.json builds' % (desc['probe'], a.chapter))
        return 0
    out = a.out or path
    with open(out, 'w', encoding='utf-8') as f:
        f.write(new)
    print('build.py: wrote %s (%d bytes)' % (os.path.relpath(out, REPO), len(new.encode('utf-8'))))
    return 0


if __name__ == '__main__':
    sys.exit(main())
