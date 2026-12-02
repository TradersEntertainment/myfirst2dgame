"""Tests of the content pass's stage 2a (chapters II Kapadokya and III Kyoto and what the builder gained for them): the new
modules (a roof run from a lip with a warm column, several crows and a backing wall; turning gears; cracked floors, the
street cellar and the slam descent; the echo gallery and its gate), the reachability model's new parts (the warm column
as a lift, turning platforms, cracked floors and the slam, doors that open with an ability, the "shut" checks), and the
two chapter files themselves (what their descriptions build, their length, storeys, economy, lamps, foes, houses, bell,
charms, cards, scenery ids; reach.py passes on both).

    /opt/sunturn/venv/bin/python -m unittest discover -s tools/levels/tests -v
"""
import copy
import json
import os
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))

import build                # noqa: E402
import jsonw                # noqa: E402
import modules as M         # noqa: E402
import reach                # noqa: E402

FEEL = build.load_data_json(build.DATA, 'feel.json')['body']
COMBAT = build.load_data_json(build.DATA, 'combat.json')

# the chapters' own scenery ids (their files as the v1.0 sprint left them: never a new asset id)
OWN_SCENERY = {
    '2': {'pk_kap_terrace_4m', 'pk_kap_arch_bridge', 'pk_kap_chimney_edge', 'pk_kap_balustrade', 'pk_kap_amphora', 'pk_kap_ramp_4m'},
    '3': {'pk_jpn_terrace_4m', 'pk_jpn_bridge_arch', 'pk_jpn_cliff_end', 'pk_jpn_stairs_low', 'pk_jpn_stone_lantern',
          'pk_jpn_fern_cluster', 'pk_jpn_fox_statue', 'pk_jpn_torii_gate', 'pk_jpn_torii_corridor', 'pk_jpn_maple_tree',
          'pk_jpn_cedar_tree', 'pk_jpn_bamboo_grove', 'pk_jpn_temple_pavilion', 'pk_jpn_waterfall'},
}
KIT_IDS = {'pk_post_full_a', 'pk_post_full_b', 'pk_post_full_c', 'pk_post_plain_a', 'pk_post_plain_b', 'pk_lantern_a',
           'pk_lantern_b', 'pk_bollard_a', 'pk_bollard_b', 'pk_bollard_c', 'pk_bell', 'pk_gallows_bell', 'pk_gallows_lane_bell',
           'pk_gallows_high_bell', 'pk_signpost_pair_1_2', 'pk_signpost_sign_3', 'pk_signpost_sign_4', 'pk_board_sign_1',
           'pk_board_sign_2', 'pk_board_sign_3', 'pk_board_sign_4', 'pk_door_lamp_a', 'pk_door_lamp_b', 'pk_dio_bell'}
WANT = {
    '2': {'probe': 'probe_chapter2.json', 'keeper': 'kizil_ruzgar', 'guardian': 'muhafiz_kapadokya', 'gift': 'sun_slam',
          'charm': 'mirror_gear', 'house': 'seam_1', 'npc': 'pk_npc_kap', 'cards': 'bkd_ch2_', 'assumes': ['ember_dash']},
    '3': {'probe': 'probe_chapter3.json', 'keeper': 'can_golgesi', 'guardian': 'muhafiz_kyoto', 'gift': 'echo_cut',
          'charm': 'heavy_hammer', 'house': 'seam_2', 'npc': 'pk_npc_jpn', 'cards': 'bkd_ch3_',
          'assumes': ['ember_dash', 'sun_slam']},
}


def ctx(extra=None):
    d = {'seed': 5, 'scenery': {'walk': ['pk_kap_terrace_4m'], 'walk_step': 4.3, 'edge': 'pk_kap_chimney_edge',
                                'behind': [{'asset': 'pk_kap_amphora', 'z': 1.07}]}}
    d.update(extra or {})
    return M.Ctx(d)


# =================================================================================================
# The modules
# =================================================================================================

class TestModules(unittest.TestCase):
    def test_vocab_and_tints(self):
        c = ctx({'vocab': {'balcony': 'a carved balcony (generated)'}, 'tints': {'balcony': '#123456'}})
        pc = c.piece('m', 0.0, 10.0)
        M.balcony(pc, 1.0, 3.0, 4.4)
        self.assertEqual(pc.standins[0]['needs'], 'a carved balcony (generated)')
        self.assertEqual(pc.statics[0]['tint'], '#123456')
        pc = ctx().piece('m', 0.0, 10.0)
        M.balcony(pc, 1.0, 3.0, 4.4)
        self.assertIn('wooden balcony', pc.standins[0]['needs'], 'chapter I keeps its words')

    def test_far_layer_and_foe_hour(self):
        c = ctx({'scenery': {'far': [{'asset': 'pk_jpn_maple_tree', 'z': 4.2, 'dy': -0.3}], 'far_step': 5.0},
                 'foe_hour': '17:55'})
        pc = M.street_run(c, 's', 0.0, 0.0, {'length': 20.0, 'foes': []})
        trees = [s for s in pc.statics if s['asset'] == 'pk_jpn_maple_tree']
        self.assertGreaterEqual(len(trees), 3)
        self.assertTrue(all(abs(t['pos'][1] + 0.3) < 1e-6 and 3.7 <= t['pos'][2] <= 4.7 for t in trees))
        M.extra_foes(c, pc, 0.0, [{'kind': 'moth', 'at': [5.0, 2.0], 'pair': 'a'}, {'kind': 'moth', 'at': [8.0, 2.4], 'pair': 'a'},
                                  {'kind': 'beetle', 'at': [12.0, 0.0], 'patrol': [10.0, 14.0], 'elder': True}])
        self.assertEqual([f['hour'] for f in pc.foes], ['17:55'] * 3)
        self.assertEqual(pc.foes[0]['pair'], pc.foes[1]['pair'])
        self.assertTrue(pc.foes[2]['elder'] and pc.foes[2]['patrol'] == [10.0, 14.0])
        self.assertEqual(len({f['id'] for f in pc.foes}), 3)

    def test_roof_run_from_a_lip_with_a_column(self):
        p = {'length': 30.0, 'lip': 5.0, 'lip_lamp': {'id': 'lamp_g', 'at': 2.0},
             'column': {'x0': 5.3, 'x1': 8.5, 'top_y': 9.4, 'up_speed': 5.0, 'accel': 180.0},
             'roofs': [[8.5, 11.8, 5.6], [14.2, 17.2, 5.2], [20.8, 23.8, 5.6]],
             'crows': [{'lip': 17.2, 'far': 20.8, 'y': 5.6, 'at': [19.0, 10.2]}, {'lip': 11.8, 'far': 14.2, 'y': 5.6, 'at': [13.0, 10.0], 'elder': True}],
             'backing': {'top': 4.0}}
        pc = M.roof_run(ctx(), 'r', 60.0, 0.0, p)
        self.assertEqual(pc.updrafts, [{'about': 'a warm column (ruling 28): chapter data stepped by the lab', 'x0': 65.3, 'x1': 68.5,
                                        'top_y': 9.4, 'up_speed': 5.0, 'accel': 180.0}])
        lip = [s for s in pc.ground if s['a'] == [60.0, 0.0] and s['b'] == [65.0, 0.0]]
        self.assertTrue(lip, 'the street goes on to the lip')
        self.assertTrue(any(v['min'][0] == 65.0 for v in pc.voids), 'the inlet begins at the lip')
        self.assertEqual([f['kind'] for f in pc.foes], ['crow', 'crow'])
        self.assertTrue(pc.foes[1].get('elder'))
        roof1 = [w for w in pc.waypoints if w['label'].startswith('roof 1')][0]
        self.assertEqual(roof1['note'], 'updraft')
        self.assertTrue(any('backing' in s['what'] for s in pc.standins))
        labels = [w['label'] for w in pc.waypoints]
        self.assertLess(labels.index('lamp lamp_g'), labels.index('roof 1 (on the warm column)'))

    def test_turning_gears(self):
        pc = ctx().piece('g', 0.0, 10.0)
        M.gear_turn(pc, 'g', 5.0, 3.0, 2.0, period=480, path='circle')
        row = pc.platforms[0]
        self.assertEqual(row['path'], 'circle')
        self.assertEqual(row['centre'], [5.0, 3.0])
        self.assertEqual(row['a'], [4.2, 1.0])
        self.assertEqual(row['b'], [5.8, 1.0])
        self.assertNotIn('travel', row)
        M.gear_turn(pc, 'h', 2.0, 7.0, 2.5, period=600, path='arc', sweep_deg=-180.0)
        self.assertEqual(pc.platforms[1]['sweep_deg'], -180.0)
        self.assertEqual(pc.platforms[1]['a'], [1.2, 4.5])
        # the lab refuses a turning platform whose middle is at its centre: the builder's never is
        for r in pc.platforms:
            mx = 0.5 * (r['a'][0] + r['b'][0])
            self.assertGreater(abs(mx - r['centre'][0]) + abs(r['a'][1] - r['centre'][1]), 0.05)

    def test_cracked_floor_and_cellar(self):
        pc = ctx().piece('c', 0.0, 10.0)
        M.cracked_floor(pc, 'slab_x', 2.0, 4.0, 0.0)
        b = pc.breakables[0]
        self.assertEqual((b['kind'], b['at'], b['size']), ('cracked_floor', [3.0, -0.3], [2.0, 0.3]))
        self.assertNotIn('loot', b)
        p = {'length': 6.0, 'cellar': {'slab': [2.0, 4.0], 'depth': 2.8, 'room': [0.8, 5.4], 'ledge': [2.2, 3.8, 1.4],
                                       'niche': {'at': 1.6, 'loot': 22}}}
        pc = M.street_run(ctx(), 'store', 100.0, 0.0, p)
        floors0 = sorted((s['a'][0], s['b'][0]) for s in pc.ground if s.get('kind') == 'ground' and s['a'][1] == 0.0)
        self.assertEqual(floors0, [(100.0, 102.0), (104.0, 106.0)], 'the street is open where the slab lies')
        self.assertTrue(any(b['kind'] == 'cracked_floor' and b['at'] == [103.0, -0.3] for b in pc.breakables))
        self.assertTrue(any(b['kind'] == 'niche' and b['at'] == [101.6, -2.8] for b in pc.breakables))
        self.assertTrue(any(abs(s['a'][1] + 2.8) < 1e-6 for s in pc.ground), 'the cellar has its floor')

    def test_slam_descent(self):
        p = {'length': 20.0, 'lamp': {'id': 'lamp_4', 'at': 1.4}, 'slab': [3.6, 5.8], 'rock': [11.0, 15.0, 12.0], 'tunnel_y': -3.3,
             'low': [11.4, 14.6, 1.62], 'vents': [[12.0, 13.2]], 'stair': 18.6,
             'fight': {'beetle': {'at': 8.6, 'patrol': [6.4, 10.6]}, 'moths': [[7.0, 2.0], [9.8, 1.8]]}}
        pc = M.slam_descent(ctx(), 'rock', 100.0, 0.0, p)
        notes = [w['note'] for w in pc.waypoints]
        self.assertIn('slam:rock_slab', notes)
        self.assertIn('ember', notes)
        self.assertTrue(any(b['id'] == 'rock_slab' and b['kind'] == 'cracked_floor' for b in pc.breakables))
        tops = [s for s in pc.ground if s['a'] == [111.0, 12.0] and s['b'] == [115.0, 12.0]]
        self.assertTrue(tops and not tops[0]['safe'], 'the rock\'s top is not hers')
        self.assertTrue(any(s['a'] == [115.0, -3.3] and s['b'] == [118.6, 0.0] for s in pc.ground), 'the old stair out')
        low = [s for s in pc.ground if s.get('kind') == 'ceiling' and abs(s['a'][1] - (-3.3 + 1.62)) < 1e-6]
        self.assertTrue(low, 'the low passage over the vents (no jump over them)')
        self.assertEqual(len(pc.hazards), 1)
        self.assertTrue(all(f['at'][1] >= -3.3 for f in pc.foes))
        self.assertLessEqual(3.3, FEEL['void_drop_depth'] - 0.5, 'the drop through the slab stays under the void cut')

    def test_echo_gallery(self):
        p = {'length': 16.0, 'lamp': {'id': 'lamp_4', 'at': 0.8}, 'gallery': [3.0, 14.0, 1.9, 6.0],
             'gate': {'at': 13.4, 'ability': 'echo_cut'}, 'fight': {'moths': [[6.0, 1.2], [9.0, 1.1]], 'elder_moth': [11.0, 1.3]}}
        pc = M.echo_gallery(ctx(), 'gallery', 50.0, 0.0, p)
        self.assertEqual(pc.barriers, [{'id': 'gallery_gate', 'a': [63.4, 0.0], 'b': [63.4, 1.9]}])
        self.assertEqual(pc.geometry, [{'id': 'gallery_gate', 'kind': 'door', 'ability': 'echo_cut'}])
        self.assertTrue(any(w['note'] == 'door_open:gallery_gate' for w in pc.waypoints))
        self.assertTrue(any(s.get('kind') == 'ceiling' and s['a'][1] == 1.9 for s in pc.ground), 'too low to jump in')
        self.assertEqual(sum(1 for f in pc.foes if f.get('elder')), 1)

    def test_arena_columns(self):
        p = {'length': 18.5, 'gates': [2.2, 17.4], 'enter': 4.4, 'home': 12.0, 'keeper': 'kizil_ruzgar',
             'updrafts': [[5.4, 7.0, 5.0, 5.0, 180.0]]}
        pc = M.keeper_arena(ctx(), 'church', 150.0, 0.0, p)
        self.assertEqual(pc.arena['updrafts'], [{'x0': 155.4, 'x1': 157.0, 'top_y': 5.0, 'up_speed': 5.0, 'accel': 180.0}])


# =================================================================================================
# The reachability model's new parts, in small worlds
# =================================================================================================

def floor(x0, x1, y=0.0):
    return {'a': [x0, y], 'b': [x1, y], 'kind': 'ground', 'safe': True}


def wall(x, y0, y1):
    return {'a': [x, y0], 'b': [x, y1], 'kind': 'wall'}


def world(segments, one_way=(), barriers=(), voids=(), geometry=(), platforms=(), breakables=(), updrafts=(), state=None,
          kind='conservative'):
    root = {'collision': {'segments': list(segments), 'one_way': list(one_way), 'barriers': list(barriers), 'voids': list(voids)},
            'combat': {'hazards': [], 'bulbs': [], 'geometry': list(geometry), 'platforms': list(platforms),
                       'breakables': list(breakables)},
            'updrafts': list(updrafts)}
    mv = reach.Move(FEEL, COMBAT, kind)
    st = {'doors_open': set(), 'bridge': False, 'ember': False, 'abilities': set(), 'broken': set()}
    st.update(state or {})
    w = reach.World(root, mv, st)
    g = reach.Graph(w)
    g.build()
    return w, g


def reaches(w, g, a, b):
    return w.node_at(*b) in g.reach(w.node_at(*a))


class TestReachModel(unittest.TestCase):
    GULLY = [floor(0, 10), wall(10, -6, 0), floor(10, 14, -6.0), wall(14, -6, 5.6), floor(14, 20, 5.6), wall(20, -6, 5.6)]
    GULLY_VOID = [{'min': [10, -6], 'max': [14, -1.2]}]
    COLUMN = [{'x0': 10.3, 'x1': 13.6, 'top_y': 9.4, 'up_speed': 5.0, 'accel': 180.0}]

    def test_the_warm_column_lifts_her(self):
        w, g = world(self.GULLY, voids=self.GULLY_VOID, updrafts=self.COLUMN)
        self.assertTrue(reaches(w, g, (5, 0), (17, 5.6)), 'the column lifts her to the chimney 5.6 m up')
        w, g = world(self.GULLY, voids=self.GULLY_VOID)
        self.assertFalse(reaches(w, g, (5, 0), (17, 5.6)), 'without it nothing reaches')
        w, g = world(self.GULLY, voids=self.GULLY_VOID, updrafts=[dict(self.COLUMN[0], up_speed=1.7, accel=30.0)])
        self.assertFalse(reaches(w, g, (5, 0), (17, 5.6)), 'v1.0\'s 1.7 m/s at 30 m/s2 only slows her fall')

    def test_a_turning_gear_carries_her(self):
        segs = [floor(0, 20), floor(0, 6, 6.0), wall(6, 5.55, 6.0), {'a': [0, 5.55], 'b': [6, 5.55], 'kind': 'ceiling'}]
        gear = {'id': 'g', 'a': [9.2, 1.0], 'b': [10.8, 1.0], 'path': 'circle', 'centre': [10.0, 3.6], 'period_steps': 480,
                'phase_steps': 0}
        w, g = world(segs, platforms=[gear])
        self.assertTrue(reaches(w, g, (15, 0), (3, 6.0)), 'up on the gear, off at its top onto the ledge')
        w, g = world(segs)
        self.assertFalse(reaches(w, g, (15, 0), (3, 6.0)), 'without it the ledge is out of reach')

    def test_the_slam_breaks_a_cracked_floor(self):
        segs = [floor(0, 4), floor(6, 10), wall(4, -3.2, 0), wall(6, -3.2, 0), floor(0, 10, -3.2), wall(0, -3.2, 8), wall(10, -3.2, 8)]
        slab = [{'id': 'slab', 'kind': 'cracked_floor', 'at': [5.0, -0.3], 'size': [2.0, 0.3]}]
        w, g = world(segs, breakables=slab)
        self.assertFalse(reaches(w, g, (2, 0), (5, -3.2)), 'the slab holds without Gunes Cakilmasi')
        w, g = world(segs, breakables=slab, state={'abilities': {'sun_slam'}})
        self.assertTrue(reaches(w, g, (2, 0), (5, -3.2)), 'the slam breaks it and she drops through to the shaft\'s floor')
        self.assertTrue(reaches(w, g, (5, -3.2), (2, 0)), 'and climbs back out through the hole')

    def test_a_door_by_ability(self):
        segs = [floor(0, 20), {'a': [9.6, 1.9], 'b': [10.4, 1.9], 'kind': 'ceiling'}, wall(9.6, 1.9, 8), wall(10.4, 1.9, 8)]
        barriers = [{'id': 'gate', 'a': [10, 0], 'b': [10, 1.9]}]
        geometry = [{'id': 'gate', 'kind': 'door', 'ability': 'echo_cut'}]
        w, g = world(segs, barriers=barriers, geometry=geometry, state={'abilities': {'ember_dash', 'sun_slam'}})
        self.assertFalse(reaches(w, g, (5, 0), (15, 0)), 'shut before Yanki Kesmesi')
        w, g = world(segs, barriers=barriers, geometry=geometry, state={'abilities': {'echo_cut'}})
        self.assertTrue(reaches(w, g, (5, 0), (15, 0)), 'open owning it')

    def test_ceilings_are_never_landed_on(self):
        segs = [floor(0, 10), floor(4, 6, 5.0), {'a': [4, 4.55], 'b': [6, 4.55], 'kind': 'ceiling'}, wall(4, 4.55, 5.0), wall(6, 4.55, 5.0)]
        w, g = world(segs)
        self.assertIsNone(w.node_at(5.0, 4.55, tol=0.05), 'a slab\'s underside is no floor')


# =================================================================================================
# The chapters
# =================================================================================================

class TestChapters(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.ch = {}
        for cid in ('2', '3'):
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

    def test_kept_members(self):
        for cid, c in self.each():
            root = c['root']
            for k in ('version', 'demo', 'chapter', 'chapter_title', 'chapter_subtitle', 'next_chapter', 'texts', 'looks', 'look'):
                self.assertIn(k, root)
            self.assertEqual(root['chapter'], int(cid))
            self.assertIn('camera', root['lab'])
            self.assertTrue(root['lab']['combat'])

    def test_length_storeys_economy(self):
        for cid, c in self.each():
            x0, x1 = c['rep']['street']
            self.assertTrue(150.0 <= x1 - x0 <= 180.0, 'the street is %.1f m' % (x1 - x0))
            d0, d1 = c['rep']['dungeon']
            self.assertTrue(50.0 <= d1 - d0 <= 65.0, 'the dungeon is %.1f m' % (d1 - d0))
            ys = {p['y'] for p in c['chapter'].reach_platforms if x0 <= p['x0'] <= x1}
            self.assertTrue(0.0 in ys and any(4.0 <= y <= 6.0 for y in ys) and any(8.0 <= y <= 10.0 for y in ys), sorted(ys))
            dys = {p['y'] for p in c['chapter'].reach_platforms if d0 <= p['x0'] <= d1}
            # stage 2b step 3: each dungeon its own layout (II a shaft of warm air, III an arch over the bell pit)
            self.assertTrue(0.0 in dys and any(2.0 <= y < 8.0 for y in dys) and any(y >= 8.0 for y in dys),
                            'the dungeon\'s three storeys: %s' % sorted(dys))
            self.assertTrue(350 <= c['rep']['spark_total'] <= 450, 'sparks %d' % c['rep']['spark_total'])

    def test_lamps_every_25_to_35_m(self):
        for cid, c in self.each():
            xs = sorted(l['flame'][0] for l in c['root']['strike']['lamps'] if l['flame'][0] <= c['street'].x1)
            self.assertLessEqual(max(b - a for a, b in zip(xs, xs[1:])), 35.0)
            self.assertLess(xs[0], 8.0)
            self.assertGreater(xs[-1], c['street'].x1 - 6.0, 'the summit lamp at the end')

    def test_foes(self):
        for cid, c in self.each():
            street = [f for f in c['root']['combat']['foes'] if f['at'][0] <= c['street'].x1]
            kinds = {f['kind'] for f in street}
            self.assertEqual(kinds, {'moth', 'beetle', 'crow'}, 'every foe kind on the street')
            self.assertGreaterEqual(sum(1 for f in street if f.get('elder')), 2, 'elders from chapter II on')
            for f in street:
                near = [g for g in street if g is not f and abs(g['at'][0] - f['at'][0]) <= 9.0]
                self.assertTrue(near, '%s fights alone (groups of two or three)' % f['id'])
            self.assertTrue(all(f['hour'] == c['desc']['foe_hour'] for f in c['root']['combat']['foes']))
            dungeon = [f for f in c['root']['combat']['foes'] if f['at'][0] >= c['dungeon'].x0]
            self.assertTrue(any(f.get('elder') for f in dungeon), 'the dungeon\'s second fight has an elder')

    def test_houses_bell_arenas(self):
        for cid, c in self.each():
            w = WANT[cid]
            root = c['root']
            regs = root['regions']
            self.assertEqual(regs[1]['seam'], w['house'])
            seams = {s['id']: s for s in root['seams']}
            self.assertEqual(seams[w['house']].get('dungeon'), regs[1]['id'])
            self.assertEqual(sum(1 for s in seams.values() if s.get('dungeon')), 1)
            self.assertEqual(root['townsperson']['asset'], w['npc'])
            mid = 0.5 * (c['street'].x0 + c['street'].x1)
            self.assertLess(abs(root['townsperson']['x'] - mid), 0.25 * (c['street'].x1 - c['street'].x0))
            self.assertEqual(regs[1]['bell']['ability'], w['gift'])
            self.assertEqual(root['combat']['arena']['keeper'], w['keeper'])
            self.assertEqual(root['combat']['guardian']['keeper'], w['guardian'])
            a = root['combat']['arena']
            self.assertLessEqual(a['x1'] - a['x0'], 16.0, 'the arena fits the 21 m camera')
            build.check_arenas(c['chapter'])
            allowed = set('çÇğĞıİöÖşŞüÜâÂîÎûÛ·—…“”')
            for ch in json.dumps(root['seams'] + [root['townsperson']], ensure_ascii=False):
                self.assertTrue(ord(ch) < 128 or ch in allowed, 'glyph %r' % ch)

    def test_charm_one_niche_per_storey(self):
        for cid, c in self.each():
            self.assertEqual([k for k, _ in c['rep']['charms']], [WANT[cid]['charm']])
            storeys = sorted(n['storey'] for n in c['chapter'].reach_niches if n['x'] <= c['street'].x1)
            self.assertEqual(storeys, [1, 2, 3], 'one hidden niche a storey')

    def test_act_three_needs_the_new_ability(self):
        for cid, c in self.each():
            notes = [w['note'] for w in c['chapter'].waypoints]
            bell = notes.index('bell')
            if cid == '2':
                self.assertTrue(any(n.startswith('slam:') for n in notes[bell:]), 'act 3 asks for Gunes Cakilmasi')
                self.assertTrue(any(b['kind'] == 'cracked_floor' for b in c['root']['combat']['breakables']))
            else:
                gates = [g for g in c['root']['combat']['geometry'] if g.get('ability') == 'echo_cut']
                self.assertEqual(len(gates), 1)
                self.assertIn('door_open:' + gates[0]['id'], notes[bell:])
            self.assertTrue(c['desc']['shut'], 'what must need what is proved by reach.py')

    def test_the_warm_column(self):
        u = self.ch['2']['root']['updrafts']
        # the gully's column, and (stage 2b step 3) the burner's in Hidir's balloon room, lower: not to its crowns
        self.assertEqual(len(u), 2)
        self.assertEqual((u[0]['up_speed'], u[0]['accel'], u[0]['top_y']), (5.0, 180.0, 9.4))
        self.assertLess(u[0]['x1'], self.ch['2']['street'].x1)
        self.assertGreater(u[1]['x0'], self.ch['2']['dungeon'].x0)
        self.assertEqual((u[1]['up_speed'], u[1]['accel'], u[1]['top_y']), (5.0, 180.0, 8.4))
        self.assertNotIn('updrafts', self.ch['3']['root'])
        self.assertTrue(self.ch['2']['root']['combat']['arena'].get('updrafts'), 'Kizil Ruzgar rides its arena\'s columns')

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


class TestReachChapters(unittest.TestCase):
    def test_reach_passes(self):
        for cid in ('2', '3'):
            with self.subTest(chapter=cid):
                res = reach.check(cid)
                fails = [r for r in res.rows if r[6] and not r[4]]
                self.assertEqual(fails, [], 'reach.py %s fails: %s' % (cid, fails[:3]))
                sections = {r[0] for r in res.rows}
                for s in ('critical path', 'platforms', 'niches', 'lamps', 'crates', 'pogo bulbs', 'shut before the bell', 'needs it'):
                    self.assertIn(s, sections)


if __name__ == '__main__':
    unittest.main()
