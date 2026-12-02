"""Tests of the content pass's stage 2b (chapters IV Prag and V Kuzey, each from its own plan, and what the builder gained
for them): the parts of a place (tools/levels/modules_b.py: set_piece, terraces, ship, dungeon_room), the reachability
model's new parts (a bridge Lokum's plate holds, a world without the moving platforms, a long lift sampled on its way),
the builder's glyph rule, and the two chapter files (what their descriptions build, their length, storeys, economy, lamps,
foes, houses, bells, the abilities act 3 needs, cards, scenery ids, their own shapes; reach.py passes on both).

    /opt/sunturn/venv/bin/python -m unittest discover -s tools/levels/tests -v
"""
import copy
import json
import os
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
sys.path.insert(0, HERE)

import build                # noqa: E402
import modules as M         # noqa: E402
import modules_b as B       # noqa: E402
import reach                # noqa: E402
from test_stage2a import world, reaches, floor, wall, KIT_IDS    # noqa: E402

OWN_SCENERY = {
    '4': {'pk_prg_terrace_4m', 'pk_prg_bridge_arch', 'pk_prg_cliff_end', 'pk_prg_balustrade', 'pk_prg_mooring_posts', 'pk_prg_ramp_4m',
          'pk_prg_canal_water'},
    '5': {'pk_kzy_pier_4m', 'pk_kzy_bridge_arch', 'pk_kzy_cliff_end', 'pk_kzy_railing', 'pk_kzy_pine_tree', 'pk_kzy_ramp_4m',
          'pk_kzy_fjord_water'},
}
WANT = {
    '4': {'probe': 'probe_chapter4.json', 'keeper': 'cark_ustasi', 'guardian': 'muhafiz_prag', 'gift': 'slow_parry',
          'charm': 'last_breath_bell', 'house': 'seam_2', 'npc': 'pk_npc_prg', 'cards': 'bkd_ch4_',
          'assumes': ['ember_dash', 'sun_slam', 'echo_cut']},
    '5': {'probe': 'probe_chapter5.json', 'keeper': 'gundondunun_golgesi', 'guardian': 'muhafiz_kuzey', 'gift': 'seal',
          'charm': None, 'house': 'seam_2', 'npc': 'pk_npc_kzy', 'cards': 'bkd_ch5_',
          'assumes': ['ember_dash', 'sun_slam', 'echo_cut', 'slow_parry']},
}


def ctx(extra=None):
    d = {'seed': 4, 'scenery': {'walk': ['pk_prg_terrace_4m'], 'walk_step': 4.3, 'edge': 'pk_prg_cliff_end',
                                'behind': [{'asset': 'pk_prg_balustrade', 'z': 1.14}]}}
    d.update(extra or {})
    return M.Ctx(d)


# =================================================================================================
# The parts of a place
# =================================================================================================

class TestParts(unittest.TestCase):
    def test_floors_blocks_ledges_slopes(self):
        p = B.set_piece(ctx(), 'p', 10.0, 0.0, {
            'length': 20.0,
            'floors': [{'x': [0.0, 6.0], 'y': 0.0, 'under': True, 'slab': 0.6}],
            'blocks': [{'x': [6.0, 10.0], 'y': [0.0, 3.0], 'walls': [True, False]}],
            'ledges': [[11.0, 13.0, 4.4]],
            'slopes': [{'from': [14.0, 0.0], 'to': [18.0, 2.0]}]})
        segs = [(s['a'], s['b'], s.get('kind')) for s in p.ground]
        self.assertIn(([10.0, 0.0], [16.0, 0.0], 'ground'), segs)
        self.assertIn(([10.0, -0.6], [16.0, -0.6], 'ceiling'), segs, 'under: its underside is a ceiling')
        self.assertIn(([16.0, 0.0], [16.0, 3.0], 'wall'), segs, 'the block\'s west face')
        self.assertNotIn(([20.0, 0.0], [20.0, 3.0], 'wall'), segs, 'walls [true, false]')
        self.assertEqual(p.one_way[0]['a'], [21.0, 4.4])
        self.assertIn(([24.0, 0.0], [28.0, 2.0], 'ground'), segs)
        slope = [r for r in p.reach_platforms if 'slope' in r['label']][0]
        self.assertEqual(slope['y'], 1.0, 'a slope is recorded at its middle height')
        self.assertTrue(all(s['module'] == 'p' for s in p.standins))

    def test_platforms_keep_their_ids(self):
        p = B.set_piece(ctx(), 'sq', 0.0, 0.0, {
            'length': 10.0,
            'platforms': [{'id': 'fig', 'path': 'line', 'a': [1.0, 2.0], 'travel': [5.0, 0.0], 'period': 480, 'phase': 240},
                          {'id': 'ring', 'path': 'circle', 'centre': [5.0, 8.0], 'r': 2.0, 'period': 720, 'start_deg': -90.0}]})
        ids = [q['id'] for q in p.platforms]
        self.assertEqual(ids, ['sq_fig', 'sq_ring'])
        self.assertEqual(p.platforms[0]['travel'], [5.0, 0.0])
        self.assertEqual(p.platforms[0]['phase_steps'], 240)
        self.assertEqual(p.platforms[1]['path'], 'circle')
        self.assertEqual(p.platforms[1]['a'], [4.2, 6.0], 'a circle written at its start angle (the bottom)')

    def test_a_plate_holds_a_door_or_a_bridge(self):
        p = B.set_piece(ctx(), 'mr', 0.0, 0.0, {
            'length': 14.0,
            'plates': [{'id': 'plate', 'x': [2.0, 3.0], 'y': 0.0,
                        'holds': [{'bridge': {'id': 'bridge', 'a': [4.0, 0.0], 'b': [13.0, 0.0]}},
                                  {'door': {'id': 'door', 'at': 3.6, 'h': 3.0, 'top': 6.0}}]}]})
        self.assertEqual(p.plates[0]['id'], 'mr_plate')
        rows = {g['id']: g for g in p.geometry}
        self.assertEqual(rows['mr_bridge'], {'id': 'mr_bridge', 'kind': 'bridge', 'a': [4.0, 0.0], 'b': [13.0, 0.0], 'plate': 'mr_plate'})
        self.assertEqual(rows['mr_door']['plate'], 'mr_plate')
        self.assertEqual(p.barriers[0]['id'], 'mr_door')

    def test_a_gate_by_ability_and_an_arena_that_requires_it(self):
        p = B.set_piece(ctx(), 'top', 100.0, 12.0, {
            'length': 30.0,
            'gates': [{'id': 'gate', 'at': 1.0, 'y': 12.0, 'h': 4.5, 'top': 18.0, 'ability': 'seal'}],
            'arena': {'role': 'keeper', 'keeper': 'gundondunun_golgesi', 'gates': [3.0, 18.4], 'y': 12.0, 'enter': 5.4,
                      'home': 12.0, 'requires': 'seal', 'over': 18.0}})
        self.assertEqual(p.geometry[0], {'id': 'top_gate', 'kind': 'door', 'ability': 'seal'})
        self.assertEqual(p.arena['requires'], 'seal')
        self.assertEqual((p.arena['x0'], p.arena['x1'], p.arena['floor_y'], p.arena['enter_x']), (103.0, 118.4, 12.0, 105.4))
        walls = [s for s in p.ground if s.get('kind') == 'wall' and s['a'][1] == 16.5 and
                 any(abs(s['a'][0] - gx) <= 0.31 for gx in (103.0, 118.4))]
        self.assertEqual(len(walls), 4, 'walls over both arena gates (from the gates\' tops)')

    def test_guardian_bell_entry_exit(self):
        p = B.dungeon_room(ctx(), 'works', 300.0, 0.0, {
            'length': 60.0, 'ceiling_y': 15.0, 'entry': [2.6, 10.6], 'entry_lamp': {'id': 'dg_lamp_1', 'at': [4.4, 10.6]},
            'arena': {'role': 'guardian', 'keeper': 'muhafiz_prag', 'gates': [33.0, 48.4], 'y': 0.0, 'enter': 46.0, 'home': 38.0},
            'memory_bell': {'at': [26.0, 0.0], 'ability': 'slow_parry'}, 'exit': [18.0, 0.0]})
        self.assertEqual(p.dungeon_entry, [302.6, 10.6])
        self.assertEqual(p.dungeon_door, [318.0, 0.0])
        self.assertEqual(p.guardian['keeper'], 'muhafiz_prag')
        self.assertEqual(p.bell['ability'], 'slow_parry')
        self.assertEqual(p.ground_lamps[0]['id'], 'dg_lamp_1')
        self.assertIn({'a': [360.0, -2.0], 'b': [360.0, 16.0], 'kind': 'wall'}, p.ground, 'the room\'s east end wall')

    def test_terraces_step_up(self):
        p = B.terraces(ctx(), 'al', 0.0, 0.0, {'length': 10.0, 'base': 0.0,
                                                'steps': [[0.0, 3.0, 0.0], [3.0, 6.0, 1.8], [6.0, 10.0, 3.6]]})
        walls = sorted((s['a'], s['b']) for s in p.ground if s.get('kind') == 'wall')
        self.assertEqual(walls, [([3.0, 0.0], [3.0, 1.8]), ([6.0, 1.8], [6.0, 3.6])], 'a face at each step, none of zero height')
        self.assertEqual(p.exit_y, 3.6)

    def test_a_ship_has_no_pocket_under_its_castle(self):
        p = B.ship(ctx(), 's', 0.0, 0.0, {'length': 14.0, 'hull': [0.0, 12.8], 'ice': -1.4, 'deck': 5.4,
                                          'castle': {'x': [9.6, 12.8], 'y': 7.0}, 'masts': [{'at': 5.0, 'yards': [[3.4, 6.6, 8.8]]}]})
        decks = [(s['a'][0], s['b'][0]) for s in p.ground if s.get('kind') == 'ground' and s['a'][1] == 5.4]
        self.assertEqual(decks, [(0.0, 9.6)], 'the deck stops where the castle stands')
        self.assertIn({'a': [12.8, -1.6], 'b': [12.8, 7.0], 'kind': 'wall'}, p.ground, 'the hull\'s side rises to the castle')
        self.assertEqual(p.one_way[0]['a'], [3.4, 8.8], 'the yard')


# =================================================================================================
# The reachability model's new parts
# =================================================================================================

class TestReachModel(unittest.TestCase):
    RACE = [floor(0, 5), wall(5, -6, 0), wall(14, -6, 0), floor(14, 20)]
    RACE_VOID = [{'min': [5, -6], 'max': [14, -1.6]}]
    BRIDGE = {'id': 'b', 'kind': 'bridge', 'a': [4.85, 0.0], 'b': [14.15, 0.0], 'plate': 'p'}

    def test_a_bridge_held_by_a_plate(self):
        w, g = world(self.RACE, voids=self.RACE_VOID, geometry=[self.BRIDGE])
        self.assertFalse(reaches(w, g, (2, 0), (17, 0)), 'the race is too wide without the bridge')
        w, g = world(self.RACE, voids=self.RACE_VOID, geometry=[self.BRIDGE], state={'plates': {'p'}})
        self.assertTrue(reaches(w, g, (2, 0), (17, 0)), 'Lokum on the plate holds the bridge down')

    def test_a_long_lift_lets_her_off_on_the_way(self):
        segs = [floor(0, 4), floor(6, 10)]
        one_way = [{'a': [0.0, 6.0], 'b': [3.6, 6.0], 'safe': True}]
        lift = {'id': 'l', 'a': [4.2, 0.0], 'b': [5.8, 0.0], 'travel': [0.0, 12.0], 'period_steps': 960, 'phase_steps': 0}
        w, g = world(segs, one_way=one_way, platforms=[lift])
        self.assertTrue(reaches(w, g, (2, 0), (2, 6.0)), 'off the lift onto the ledge it passes at 6 m')
        w, g = world(segs, one_way=one_way)
        self.assertFalse(reaches(w, g, (2, 0), (2, 6.0)))

    def test_a_world_without_its_platforms(self):
        segs = [floor(0, 20)]
        one_way = [{'a': [10.0, 5.0], 'b': [14.0, 5.0], 'safe': True}]
        fig = {'id': 'f', 'a': [4.0, 2.4], 'b': [5.6, 2.4], 'travel': [4.0, 0.0], 'period_steps': 480, 'phase_steps': 0}
        w, g = world(segs, one_way=one_way, platforms=[fig], state={'platforms': False})
        self.assertFalse(reaches(w, g, (2, 0), (12, 5.0)), 'the ledge is out of reach from the floor')
        w, g = world(segs, one_way=one_way, platforms=[fig])
        self.assertTrue(reaches(w, g, (2, 0), (12, 5.0)), 'the moving figure carries her within reach')


class TestGlyphs(unittest.TestCase):
    def test_the_builder_refuses_a_curly_apostrophe(self):
        p = B.set_piece(ctx(), 'b', 0.0, 0.0, {'length': 4.0, 'seam': {'id': 'seam_1', 'at': 2.0, 'title': ['Oda', 'Grandfather’s room']}})
        with self.assertRaises(ValueError):
            build.check_glyphs(p)
        p.seams[0]['title'] = ['Oda', "Grandfather's room"]
        build.check_glyphs(p)


# =================================================================================================
# The chapters
# =================================================================================================

def skeleton(cid):
    """The chapter's skeleton points (the director's verdict, DIRECTOR_NOTES 72): where Lokum's plate is, the first rise
    to storey 2, the townsperson, the dungeon's house, the arena (x, floor) and the end."""
    desc = build.load_desc(cid)
    street, dungeon, ch = build.assemble(desc)
    with open(os.path.join(build.DATA, desc['probe']), encoding='utf-8') as f:
        root = json.load(f)
    cb = root['combat']
    end = [l for l in root['strike']['lamps'] if l['id'] == cb['tower_lamp']][0]['flame']
    return {'plate': min(p['min'][0] for p in cb['plates'] if p['min'][0] < street.x1),
            'up': next(w['x'] for w in ch.waypoints if w['y'] >= 3.0),
            'townsperson': root['townsperson']['x'],
            'house': [s['at'][0] for s in root['seams'] if s.get('dungeon')][0],
            'arena': (cb['arena']['x0'], cb['arena']['floor_y']),
            'end': (end[0], end[1])}


class TestChapters(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.ch = {}
        for cid in ('4', '5'):
            desc = build.load_desc(cid)
            with open(os.path.join(build.DATA, desc['probe']), encoding='utf-8') as f:
                text = f.read()
            street, dungeon, chapter, owned, lab, rep = build.build_sections(desc, build.DATA, text)
            new = build.merge(text, owned, lab)
            cls.ch[cid] = {'desc': desc, 'text': text, 'street': street, 'dungeon': dungeon, 'chapter': chapter, 'rep': rep,
                           'new': new, 'root': json.loads(new)}

    def each(self):
        for cid, c in sorted(self.ch.items()):
            with self.subTest(chapter=cid):
                yield cid, c

    def test_file_is_what_the_description_builds(self):
        for cid, c in self.each():
            self.assertEqual(c['new'], c['text'], '%s is not what chapters/%s.json builds' % (c['desc']['probe'], cid))
            again = build.build_sections(copy.deepcopy(c['desc']), build.DATA, c['text'])
            self.assertEqual(build.merge(c['text'], again[3], again[4]), c['new'], 'deterministic')

    def test_kept_members_and_glyphs(self):
        for cid, c in self.each():
            root = c['root']
            self.assertEqual(root['chapter'], int(cid))
            self.assertIn('camera', root['lab'])
            self.assertTrue(root['lab']['combat'])
            self.assertNotIn('’', c['text'])
            self.assertNotIn('‘', c['text'])

    def test_length_storeys_economy(self):
        for cid, c in self.each():
            x0, x1 = c['rep']['street']
            self.assertTrue(150.0 <= x1 - x0 <= 180.0, 'the street is %.1f m' % (x1 - x0))
            d0, d1 = c['rep']['dungeon']
            self.assertTrue(50.0 <= d1 - d0 <= 65.0, 'the dungeon is %.1f m' % (d1 - d0))
            storeys = {p['storey'] for p in c['chapter'].reach_platforms if x0 <= p['x0'] <= x1}
            self.assertTrue({1, 2, 3} <= {int(s) for s in storeys if s >= 1}, sorted(storeys))
            dys = sorted({p['y'] for p in c['chapter'].reach_platforms if d0 <= p['x0'] <= d1 and 'platform' not in p['label']})
            self.assertGreaterEqual(dys[-1] - dys[0], 8.0, 'the dungeon spans its storeys: %s' % dys)
            self.assertTrue(350 <= c['rep']['spark_total'] <= 450, 'sparks %d' % c['rep']['spark_total'])

    def test_lamps(self):
        for cid, c in self.each():
            xs = sorted(l['flame'][0] for l in c['root']['strike']['lamps'] if l['flame'][0] <= c['street'].x1)
            self.assertLessEqual(max(b - a for a, b in zip(xs, xs[1:])), 35.0)
            self.assertLess(xs[0], 8.0)
            self.assertGreater(xs[-1], c['street'].x1 - 6.0, 'the summit lamp at the end')
            takes = [l for l in c['root']['strike']['lamps'] if l['takes'][0] >= 0]
            self.assertEqual(len(takes), 1, 'one lamp takes only a foe\'s hour')

    def test_foes(self):
        for cid, c in self.each():
            street = [f for f in c['root']['combat']['foes'] if f['at'][0] <= c['street'].x1]
            self.assertEqual({f['kind'] for f in street}, {'moth', 'beetle', 'crow'})
            self.assertGreaterEqual(sum(1 for f in street if f.get('elder')), 3, 'later chapters ask more of her')
            for f in street:
                near = [g for g in street if g is not f and abs(g['at'][0] - f['at'][0]) <= 9.0]
                self.assertTrue(near, '%s fights alone (groups of two or three)' % f['id'])
            self.assertTrue(all(f['hour'] == c['desc']['foe_hour'] for f in c['root']['combat']['foes']))
            dungeon = [f for f in c['root']['combat']['foes'] if f['at'][0] >= c['dungeon'].x0]
            self.assertTrue(any(f.get('elder') and f.get('fragment') for f in dungeon), 'the second fight has an elder')

    def test_houses_bell_arenas(self):
        for cid, c in self.each():
            w = WANT[cid]
            root = c['root']
            regs = root['regions']
            self.assertEqual(regs[1]['seam'], w['house'])
            seams = {s['id']: s for s in root['seams']}
            self.assertEqual(seams[w['house']].get('dungeon'), regs[1]['id'])
            self.assertEqual(sum(1 for s in seams.values() if s.get('dungeon')), 1)
            self.assertIn('bridge', seams['seam_1'], 'the small memory room keeps its own small bridge')
            self.assertEqual(root['townsperson']['asset'], w['npc'])
            mid = 0.5 * (c['street'].x0 + c['street'].x1)
            self.assertLess(abs(root['townsperson']['x'] - mid), 0.25 * (c['street'].x1 - c['street'].x0))
            self.assertEqual(regs[1]['bell']['ability'], w['gift'])
            self.assertEqual(root['combat']['arena']['keeper'], w['keeper'])
            self.assertEqual(root['combat']['guardian']['keeper'], w['guardian'])
            a = root['combat']['arena']
            self.assertLessEqual(a['x1'] - a['x0'], 16.0, 'the arena fits the 21 m camera')
            build.check_arenas(c['chapter'])
            build.check_glyphs(c['chapter'])

    def test_charms_and_niches(self):
        for cid, c in self.each():
            want = WANT[cid]['charm']
            self.assertEqual([k for k, _ in c['rep']['charms']], [want] if want else [])
            storeys = sorted(n['storey'] for n in c['chapter'].reach_niches if n['x'] <= c['street'].x1)
            self.assertEqual(storeys, [1, 2, 3], 'one hidden niche a storey')

    def test_act_three_needs_the_new_ability(self):
        for cid, c in self.each():
            notes = [w['note'] for w in c['chapter'].waypoints]
            bell = notes.index('bell')
            gift = WANT[cid]['gift']
            gates = [g for g in c['root']['combat']['geometry'] if g.get('ability') == gift]
            self.assertEqual(len(gates), 1)
            self.assertIn('door_open:' + gates[0]['id'], notes[bell:])
            labels = [s['label'] for s in c['desc']['shut']]
            self.assertTrue(any('without' in l and ('Agir Cekim' in l or 'Gundondu Muhru' in l) for l in labels))
        self.assertEqual(self.ch['5']['root']['combat']['arena'].get('requires'), 'seal', 'the last keeper\'s gate')

    def test_each_plate_holds_a_bridge(self):
        for cid, c in self.each():
            street_plates = [p['id'] for p in c['root']['combat']['plates'] if p['min'][0] <= c['street'].x1]
            held = [g for g in c['root']['combat']['geometry'] if g.get('plate') in street_plates]
            self.assertEqual([g['kind'] for g in held], ['bridge'], 'act 1\'s plate holds a bridge (I - III\'s hold doors)')
        g4 = [g for g in self.ch['4']['root']['combat']['geometry'] if g['id'] == 'millrace_bridge'][0]
        g5 = [g for g in self.ch['5']['root']['combat']['geometry'] if g['id'] == 'boathouse_gangway'][0]
        self.assertEqual(g4['a'][1], g4['b'][1], 'IV: a level drawbridge over the mill-race')
        self.assertGreater(g5['b'][1] - g5['a'][1], 5.0, 'V: a gangway up a ship\'s hull')
        self.assertLessEqual((g5['b'][1] - g5['a'][1]) / (g5['b'][0] - g5['a'][0]), 1.0, 'no steeper than a floor')

    def test_their_own_shapes(self):
        """IV climbs (its arena 7.2 m up, its end 13 m); V crosses low then rises once (its arena 12 m up); IV's dungeon
        descends (its entry above its bell), V's loops (its exit beside its entry); and no two chapters share their
        skeleton (the director's verdict): at most two of the six points within 6 m of another chapter's."""
        r4 = self.ch['4']['root']
        r5 = self.ch['5']['root']
        self.assertGreater(r4['combat']['arena']['floor_y'], 5.0)
        self.assertGreater(r5['combat']['arena']['floor_y'], 10.0)
        d4 = r4['regions'][1]
        d5 = r5['regions'][1]
        self.assertGreater(d4['entry'][1], d4['door'][1] + 8.0, 'IV\'s dungeon is a descent')
        self.assertLess(abs(d5['entry'][0] - d5['door'][0]), 3.0, 'V\'s dungeon is a loop')
        sk = {cid: skeleton(cid) for cid in ('1', '2', '3', '4', '5')}
        # step 3: II and III re-sequenced, so every pair is held to it now (I - III had shared all six)
        for a in ('1', '2', '3', '4', '5'):
            for b in ('1', '2', '3', '4', '5'):
                if a >= b:
                    continue
                shared = []
                for k in ('plate', 'up', 'townsperson', 'house'):
                    if abs(sk[a][k] - sk[b][k]) < 6.0:
                        shared.append(k)
                for k in ('arena', 'end'):
                    if abs(sk[a][k][0] - sk[b][k][0]) < 6.0 and abs(sk[a][k][1] - sk[b][k][1]) < 1.0:
                        shared.append(k)
                with self.subTest(pair=(a, b)):
                    self.assertLessEqual(len(shared), 2, 'chapters %s and %s share %s' % (a, b, shared))

    def test_teach_rows(self):
        for cid, c in self.each():
            rows = c['root']['combat']['teach']
            self.assertTrue(rows)
            for r in rows:
                self.assertIn(r['verb'], ('move', 'jump', 'strike', 'dash', 'parry', 'focus', 'wave', 'lokum', 'talk', 'forge'))
                self.assertLess(r['x'][0], r['x'][1])

    def test_scenery_cards_kit(self):
        for cid, c in self.each():
            for st in c['root']['statics']:
                self.assertIn(st['asset'], OWN_SCENERY[cid] | {'shape_cube', 'shape_sphere', 'shape_cylinder'})
            for pc in c['root']['kit']['pieces']:
                self.assertIn(pc['asset'], KIT_IDS)
            for card in c['root']['backdrop']:
                self.assertTrue(card['asset'].startswith(WANT[cid]['cards']))

    def test_ids_unique(self):
        for cid, c in self.each():
            cb = c['root']['combat']
            for key in ('foes', 'breakables', 'hazards', 'bulbs', 'plates', 'geometry', 'platforms', 'ground_lamps'):
                ids = [x['id'] for x in cb.get(key, [])]
                self.assertEqual(len(ids), len(set(ids)), key)
            pts = [p['id'] for p in c['root']['strike']['points']]
            self.assertEqual(len(pts), len(set(pts)))

    def test_route_names_the_gear(self):
        for cid, c in self.each():
            text = build.route_text(c['desc'], c['chapter'])
            self.assertIn('# abilities ' + ' '.join(WANT[cid]['assumes']), text)
            self.assertIn('# gear staff', text)


class TestStep3(unittest.TestCase):
    """Step 3: the dungeons of I - III each from its memory, and the five dungeons different from each other."""

    @classmethod
    def setUpClass(cls):
        cls.d = {}
        for cid in ('1', '2', '3', '4', '5'):
            desc = build.load_desc(cid)
            street, dungeon, chapter = build.assemble(desc)
            cls.d[cid] = {'desc': desc, 'dungeon': dungeon, 'chapter': chapter}

    def shape(self, cid):
        """(entry, exit door, bell) relative to the dungeon's west edge."""
        dg = self.d[cid]['dungeon']
        x0 = dg.x0
        e, o = dg.dungeon_entry, dg.dungeon_door
        bell = [p for p in dg.points if p['id'] == 'memory_bell'][0]['at']
        return (e[0] - x0, e[1]), (o[0] - x0, o[1]), (bell[0] - x0, bell[1])

    def test_each_its_own_room(self):
        for cid in ('1', '2', '3', '4', '5'):
            self.assertEqual([m['type'] for m in self.d[cid]['desc']['dungeon']['modules']], ['dungeon_room'])
        names = {cid: self.d[cid]['desc']['dungeon']['modules'][0]['name'] for cid in self.d}
        self.assertEqual(names, {'1': 'workshop', '2': 'balloon', '3': 'belfry', '4': 'works', '5': 'lens'})

    def test_their_shapes(self):
        (e1, o1, b1), (e2, o2, b2), (e3, o3, b3) = self.shape('1'), self.shape('2'), self.shape('3')
        # I: a climb from the west floor to the loft at the east end
        self.assertGreater(o1[0] - e1[0], 50.0)
        self.assertGreater(o1[1], e1[1] + 8.0)
        # II: up the shaft and back: the door over the entry
        self.assertLess(abs(o2[0] - e2[0]), 3.0)
        self.assertGreater(o2[1], e2[1] + 8.0)
        # III: over the arch and down: the door on the bell floor at the pit's edge, mid-room, at the entry's height
        self.assertTrue(25.0 < o3[0] < 40.0 and abs(o3[1] - e3[1]) < 0.5)
        # no two of the five alike: entry - door relations differ (a climb, a shaft, an arch, a descent, a loop)
        rel = {}
        for cid in ('1', '2', '3', '4', '5'):
            e, o, b = self.shape(cid)
            rel[cid] = (round((o[0] - e[0]) / 10.0), round((o[1] - e[1]) / 4.0))
        self.assertEqual(len(set(rel.values())), 5, rel)

    def test_moving_parts_and_proofs(self):
        """Each of I - III's dungeons turns her on its own machine (I the great movement, II the winch wheel and the
        burner's warm air, III the bell wheel and the swinging bell) and proves it needs it, and its pogo chain."""
        want = {'1': {'circle'}, '2': {'circle'}, '3': {'circle', 'arc'}}
        for cid, paths in want.items():
            dg = self.d[cid]['dungeon']
            got = {('circle' if p.get('path', 'line') == 'circle' else p.get('path', 'line')) for p in dg.platforms}
            self.assertEqual(got, paths, cid)
            rows = [r for r in self.d[cid]['desc']['shut'] if r['from'][0] >= dg.x0]
            self.assertGreaterEqual(len(rows), 2, cid)
            self.assertTrue(any(r['state'].get('bulbs') is False for r in rows), '%s: the pogo chain is the way' % cid)
            self.assertTrue(any(r['state'].get('platforms') is False for r in rows), '%s: the machine is the way' % cid)
        self.assertTrue(any(u['x0'] >= self.d['2']['dungeon'].x0 for u in self.d['2']['dungeon'].updrafts))


class TestReachColumnOnOpenFloor(unittest.TestCase):
    def test_a_column_over_an_open_floor_lifts_her(self):
        """Step 3's fix: on an open floor the column-less path meets nothing; the flight is flown anyway near a column."""
        w, g = world([floor(0, 40, 0.0), floor(24, 30, 6.0), wall(24, 5.55, 6.0)],
                     updrafts=[{'x0': 20.4, 'x1': 23.6, 'top_y': 8.4, 'up_speed': 5.0, 'accel': 180.0}])
        self.assertTrue(reaches(w, g, (16, 0), (27, 6.0)), 'the warm air lifts her to the gallery')
        w, g = world([floor(0, 40, 0.0), floor(24, 30, 6.0), wall(24, 5.55, 6.0)])
        self.assertFalse(reaches(w, g, (16, 0), (27, 6.0)), 'without it the gallery is out of reach')


class TestReachChapters(unittest.TestCase):
    def test_reach_passes(self):
        for cid in ('4', '5'):
            with self.subTest(chapter=cid):
                res = reach.check(cid)
                fails = [r for r in res.rows if r[6] and not r[4]]
                self.assertEqual(fails, [], 'reach.py %s fails: %s' % (cid, fails[:3]))
                sections = {r[0] for r in res.rows}
                for s in ('critical path', 'platforms', 'niches', 'lamps', 'crates', 'pogo bulbs', 'shut before the bell', 'needs it'):
                    self.assertIn(s, sections)
                needs = [r for r in res.rows if r[0] == 'needs it']
                self.assertGreaterEqual(len(needs), 3)


if __name__ == '__main__':
    unittest.main()
