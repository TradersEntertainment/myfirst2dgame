"""Tests of the level builder's modules (tools/levels/modules.py): each module, called alone, places well-formed
things inside its stretch, says where it leaves the street, and keeps its promises (a door names its plate, a chasm is
wider than any flight, the teeth sit under a ceiling too low to jump them, a pogo chain spaces its bulbs, ...).

    /opt/sunturn/venv/bin/python -m unittest discover -s tools/levels/tests -v
"""
import os
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))

import geom                 # noqa: E402
import modules as M         # noqa: E402

SCENERY = {'walk': ['pk_ege_terrace_4m', 'pk_ege_bridge_arch'], 'walk_step': 4.3, 'edge': 'pk_ege_cliff_end',
           'edge_in': 1.1, 'stair': 'pk_ege_stairs_low', 'behind': [{'asset': 'pk_ege_parapet', 'z': 1.16}]}


def ctx():
    return M.Ctx({'seed': 3, 'scenery': SCENERY})


SEAM = {'id': 'seam_x', 'at': 4.0, 'asset': 'pk_dio_ege', 'title': ['A', 'A'], 'hour_tag': ['B', 'B'],
        'memory_title': ['C', 'C'], 'secret': ['D', 'D'], 'dungeon': 'dungeon_x', 'reach': 4.1}


class ModuleChecks(unittest.TestCase):
    def well_formed(self, pc, lo=None, hi=None, slack=1.5):
        lo = pc.x0 if lo is None else lo
        hi = pc.x1 if hi is None else hi
        for s in pc.ground + pc.one_way + pc.barriers:
            self.assertGreater(abs(s['a'][0] - s['b'][0]) + abs(s['a'][1] - s['b'][1]), 1e-3, 'a zero-length segment')
            for v in (s['a'], s['b']):
                self.assertTrue(lo - slack <= v[0] <= hi + slack, '%s: a segment at x %.2f outside %.1f - %.1f' % (pc.name, v[0], lo, hi))
        for s in pc.one_way:
            self.assertLessEqual(abs(s['a'][1] - s['b'][1]), abs(s['a'][0] - s['b'][0]), 'a one-way ledge steeper than 45 degrees')
        for f in pc.foes:
            self.assertTrue(lo - slack <= f['at'][0] <= hi + slack)
            self.assertIn(f['kind'], ('moth', 'beetle', 'crow'))
        ids = [x['id'] for x in pc.foes + pc.breakables + pc.hazards + pc.bulbs + pc.plates + pc.geometry + pc.platforms]
        self.assertEqual(len(ids), len(set(ids)))
        for i in ids:
            self.assertRegex(i, r'^[a-z0-9_]+$')
        points = {p['id'] for p in pc.points}
        lamps = {l['id'] for l in pc.lamps}
        for p in pc.points:
            if p['kind'] == 'port':
                self.assertIn(p['lamp'], lamps)
        for k in pc.kit:
            if 'point' in k:
                self.assertIn(k['point'], points)
        for w in pc.waypoints:
            self.assertTrue(lo - slack <= w['x'] <= hi + slack, '%s: waypoint %s at %.1f' % (pc.name, w['label'], w['x']))
        for s in pc.standins:
            self.assertTrue(s['needs'] and s['what'])
        return pc

    def test_street_run(self):
        pc = self.well_formed(M.street_run(ctx(), 'st', 10.0, 0.0, {'length': 12, 'west_wall': True, 'start': 2.0, 'lokum': 1.0,
                                                                   'lamp': {'id': 'l0', 'at': 5.0, 'lit': True, 'hour': '18:47'},
                                                                   'crates': [[8, 3]], 'balcony': {'x0': 6, 'x1': 9, 'y': 3.0}}))
        self.assertEqual(pc.x1, 22.0)
        self.assertEqual(pc.exit_y, 0.0)
        self.assertEqual(pc.start, [12.0, 0.0])
        self.assertTrue(pc.lamps[0]['lit'] and pc.lamps[0]['hour'] == 18 * 60 + 47)
        self.assertEqual(len(pc.one_way), 1)

    def test_moth_lamp_square(self):
        pc = self.well_formed(M.moth_lamp_square(ctx(), 'sq', 0.0, 0.0, {
            'length': 18, 'lit_lamp': {'id': 'la', 'at': 4, 'lit': True, 'hour': '18:47'}, 'lamp': {'id': 'lb', 'at': 16},
            'morning_lamp': {'id': 'lm', 'at': 10, 'takes': ['05:00', '06:00']}, 'moths': [[7, 2.6], [11, 2.3]]}))
        moths = [f for f in pc.foes if f['kind'] == 'moth']
        self.assertEqual(len(moths), 2)
        self.assertEqual(moths[0]['pair'], moths[1]['pair'], 'the two moths are a pair (the second dives 0.7 s later)')
        lit = [l for l in pc.lamps if l['lit']]
        self.assertTrue(lit and all(abs(m['at'][0] - lit[0]['flame'][0]) <= 9.0 for m in moths), 'the moths hunt the lit lamp (9 m)')
        self.assertEqual([l for l in pc.lamps if l['id'] == 'lm'][0]['takes'], [300, 360])

    def test_beetle_gate(self):
        pc = self.well_formed(M.beetle_gate(ctx(), 'bg', 0.0, 0.0, {'length': 9, 'arcade': [1, 8, 2.2], 'moth': [8.5, 2.6]}))
        beetle = [f for f in pc.foes if f['kind'] == 'beetle'][0]
        ceil = [s for s in pc.ground if s['kind'] == 'ceiling'][0]
        self.assertTrue(ceil['a'][0] <= beetle['patrol'][0] and beetle['patrol'][1] <= ceil['b'][0], 'it patrols under the arcade')
        self.assertLess(ceil['a'][1] - geom.BODY_H, 1.0, 'too low to jump over it with room to spare')

    def test_lokum_plate_door(self):
        pc = self.well_formed(M.lokum_plate_door(ctx(), 'pd', 0.0, 0.0, {'length': 10, 'plate': [5, 6], 'door': 8.5}))
        door = pc.geometry[0]
        self.assertEqual(door['kind'], 'door')
        self.assertEqual(door['plate'], pc.plates[0]['id'])
        self.assertEqual(pc.barriers[0]['id'], door['id'])
        self.assertTrue(any(w['note'].startswith('lokum_plate:') for w in pc.waypoints))
        # the wall over the door is higher than her double jump (4.0 m): she cannot go over it
        walls = [s for s in pc.ground if s['kind'] == 'wall' and abs(s['a'][0] - 8.5) < 0.5]
        self.assertGreaterEqual(max(max(s['a'][1], s['b'][1]) for s in walls), 4.5)

    def test_stair_up(self):
        pc = self.well_formed(M.stair_up(ctx(), 'su', 0.0, 0.0, {'length': 11, 'stair': [1.5, 6.5], 'landing_y': 3.0,
                                                                 'lamp': {'id': 'l2', 'at': 8.5}}))
        self.assertEqual(pc.exit_y, 3.0)
        slope = [s for s in pc.ground if s['a'][0] != s['b'][0] and s['a'][1] != s['b'][1]][0]
        tan = abs(slope['b'][1] - slope['a'][1]) / abs(slope['b'][0] - slope['a'][0])
        self.assertLessEqual(tan, 1.0, 'a stair she walks (max_floor_slope_tan 1)')

    def test_balcony_run(self):
        pc = self.well_formed(M.balcony_run(ctx(), 'br', 0.0, 3.0, {'length': 14, 'balconies': [[-1, 2.6, 4.4], [4.2, 7.4, 4.4]],
                                                                    'lane': {'channel': [10, 12], 'ledges': [[5, 7, 2.3]],
                                                                             'seam': dict(SEAM, dungeon=None)}}))
        self.assertEqual(len(pc.seams), 1)
        self.assertEqual(len(pc.voids), 1, 'the lane\'s channel')
        self.assertEqual(len(pc.one_way), 3)

    def test_roof_run(self):
        pc = self.well_formed(M.roof_run(ctx(), 'rr', 0.0, 0.0, {
            'length': 27, 'roofs': [[0.6, 4.6, 5.2], [7.0, 10.6, 5.6], [14.2, 17.8, 5.2], [23.0, 27.0, 5.2]],
            'crow': {'lip': 10.6, 'far': 14.2, 'y': 5.6, 'at': [12.4, 10.6]},
            'passage': {'x0': 8.0, 'x1': 13.0, 'y': 8.8, 'niche': 12.4, 'loot': 25},
            'lamp': {'id': 'lr', 'at': 9.0, 'roof': 1}}))
        self.assertEqual(len([f for f in pc.foes if f['kind'] == 'crow']), 1, 'one crow')
        self.assertEqual(len(pc.reach_niches), 1)
        self.assertEqual(pc.reach_niches[0]['storey'], 3)
        self.assertEqual(len(pc.voids), 1, 'the water under the roofs')
        self.assertTrue(any(w['label'] == 'lamp lr' for w in pc.waypoints))
        self.assertNotIn('charm', pc.breakables[0], 'no charm unless the description names one')

    def test_niche_with_a_charm(self):
        # integration B's breakables[].charm: the charm's key, given once when the niche breaks (stage 2: II - IV)
        pc = self.well_formed(M.roof_run(ctx(), 'rr', 0.0, 0.0, {
            'length': 27, 'roofs': [[0.6, 4.6, 5.2], [7.0, 10.6, 5.6], [14.2, 17.8, 5.2], [23.0, 27.0, 5.2]],
            'passage': {'x0': 8.0, 'x1': 13.0, 'y': 8.8, 'niche': 12.4, 'loot': 25, 'charm': 'mirror_gear'}}))
        n = [b for b in pc.breakables if b['kind'] == 'niche']
        self.assertEqual(len(n), 1)
        self.assertEqual(n[0]['charm'], 'mirror_gear')
        self.assertEqual(n[0]['loot'], 25, 'its sparks as well')
        self.assertEqual(pc.reach_niches[0]['charm'], 'mirror_gear', 'reach.py proves it reachable like any niche')

    def test_forge_square(self):
        pc = self.well_formed(M.forge_square(ctx(), 'fs', 100.0, 0.0, {
            'length': 15, 'lamp': {'id': 'l3', 'at': 3.0}, 'pigeon': [6, 6.6], 'bulbs': [[5, 3.6]],
            'townsperson': {'at': 8.5, 'asset': 'pk_npc_ege', 'name': ['R', 'R'], 'before': [['a', 'a']] * 3, 'after': [['b', 'b']] * 2}}))
        self.assertEqual(pc.townsperson['x'], 108.5)
        self.assertEqual(pc.foes, [], 'the forge square is a rest: no foes')
        self.assertEqual(pc.pigeon, [106.0, 106.6, 0.0])

    def test_seam_house(self):
        pc = self.well_formed(M.seam_house(ctx(), 'sh', 0.0, 0.0, {'length': 19.5, 'chasm': [10, 18.5], 'seam': SEAM,
                                                                   'niche': {'at': 1.2, 'loot': 22}}))
        s = pc.seams[0]
        self.assertEqual(s['dungeon'], 'dungeon_x')
        self.assertGreaterEqual(s['bridge'][1] - s['bridge'][0], 8.0, 'the chasm is wider than any flight (the optimistic '
                                                                         'model reaches about 7.3 m)')
        self.assertEqual(pc.time_bridge['kind'], 'bridge')
        self.assertNotIn('plate', pc.time_bridge)
        self.assertLess(pc.time_bridge['a'][0], s['bridge'][0])
        self.assertGreater(pc.time_bridge['b'][0], s['bridge'][1])

    def test_ember_run(self):
        pc = self.well_formed(M.ember_run(ctx(), 'er', 0.0, 0.0, {'length': 15, 'arcade': [3, 11, 1.62],
                                                                  'teeth': [[4.4, 5.6], [7.0, 8.2], [9.6, 10.8]],
                                                                  'fight': {'beetle': {'at': 13, 'patrol': [12, 14.5]},
                                                                            'moths': [[12.4, 2.8], [14.2, 2.4]]}}))
        ceil = [s for s in pc.ground if s['kind'] == 'ceiling'][0]
        for h in pc.hazards:
            self.assertTrue(ceil['a'][0] <= h['min'][0] and h['max'][0] <= ceil['b'][0], 'the teeth lie under the arcade')
            self.assertLess(ceil['a'][1] - h['max'][1], geom.BODY_H, 'no room to pass over a strip: only the ember dash')
            self.assertLessEqual(h['max'][0] - h['min'][0], 2.25 - geom.BODY_W - 0.2, 'a dash (2.25 m) clears a strip')
            self.assertFalse(h['pogo'], 'no pogo off the teeth')
        gaps = [b['min'][0] - a['max'][0] for a, b in zip(pc.hazards, pc.hazards[1:])]
        self.assertTrue(all(g >= 0.9 for g in gaps), 'room to land between strips')
        self.assertEqual(len(pc.foes), 3, 'a group of three at its mouth')

    def test_keeper_arena(self):
        pc = self.well_formed(M.keeper_arena(ctx(), 'ka', 0.0, 0.0, {'length': 20, 'gates': [2.4, 19.4], 'enter': 4.6, 'home': 14.0,
                                                                     'lamp': {'id': 'l5', 'at': 1.0}}))
        a = pc.arena
        self.assertTrue(a['x0'] < a['enter_x'] < a['home'][0] < a['x1'])
        self.assertEqual(a['keeper'], 'golge_bekcisi')
        self.assertLess(pc.lamps[0]['flame'][0], a['x0'], 'the checkpoint lamp before the west gate')
        # the hall's walls over the gates: she cannot leave over a gate
        for gx in (a['x0'], a['x1']):
            self.assertTrue(any(s['kind'] == 'wall' and abs(s['a'][0] - gx) <= 0.31 and max(s['a'][1], s['b'][1]) >= 9.0 for s in pc.ground))

    def test_tower_climb(self):
        pc = self.well_formed(M.tower_climb(ctx(), 'tc', 0.0, 0.0, {
            'length': 9, 'ledges': [[0.6, 3.0, 2.2], [4.6, 7.2, 4.2], [0.8, 3.2, 6.2]], 'summit': [4.2, 9.0, 8.2],
            'lamp': {'id': 'lt', 'at': 7.4}, 'gate': 8.4}))
        self.assertEqual(pc.tower_lamp, 'lt')
        self.assertEqual(pc.gate, [8.4, 8.2])
        ys = [l['a'][1] for l in pc.one_way]
        self.assertTrue(all(b - a <= 2.2 for a, b in zip([0.0] + ys, ys)), 'each ledge one jump above the last')
        self.assertTrue(pc.waypoints[-1]['note'] == 'end')

    def test_pogo_chain_and_gear(self):
        pc = geom.Piece('t', 0, 20)
        M.pogo_chain(pc, 'pc', 2.0, 12.0, 5.0, 4, 6.4)
        xs = [b['at'][0] for b in pc.bulbs]
        self.assertEqual(xs, [4.0, 6.0, 8.0, 10.0])
        self.assertTrue(all(b['at'][1] == 6.4 for b in pc.bulbs))
        pid = M.gear_climb(pc, 'g', 3.0, 1.9, 5.0, period=300)
        p = pc.platforms[0]
        self.assertEqual(p['id'], pid)
        self.assertEqual(p['travel'], [0, 3.1])
        self.assertGreaterEqual(p['period_steps'], 2)

    def test_dungeon(self):
        c = ctx()
        a = self.well_formed(M.dungeon_hall(c, 'da', 280.0, 0.0, {
            'length': 65, 'a_x1': 24, 'base_top': 9.55, 'entry': 3, 'ceiling_y': 14.5, 'lamp': {'id': 'd1', 'at': 5.0},
            'wall_gears': [[6, 3, 1.5]], 'plate': [7, 8], 'door': 10,
            'fight': {'beetle': {'at': 14.5, 'patrol': [12, 17]}, 'moths': [[13, 2.6], [16.5, 2.4]]},
            'gears': {'ledge': [17.4, 19.0, 1.9], 'lift': {'at': 20, 'low': 1.9, 'high': 5.0}}}), slack=7.0)
        self.assertEqual(a.dungeon_entry, [283.0, 0.0])
        self.assertEqual(len(a.ground_lamps), 1)
        self.assertEqual(a.geometry[0]['plate'], a.plates[0]['id'], 'the door is held by Lokum\'s plate')
        self.assertTrue(any(w.get('note', '').startswith('lokum_plate:') for w in a.waypoints))
        floors = [g for g in a.ground if g['kind'] == 'ground']
        self.assertEqual(max(g['b'][0] for g in floors), 304.0, 'storey A ends at the machine block')
        self.assertTrue(any(g['kind'] == 'wall' and g['a'][0] == 304.0 and g['b'][1] == 9.55 for g in a.ground))
        self.assertEqual(len(a.platforms), 1, 'the moving gear')
        b = self.well_formed(M.dungeon_gallery(c, 'db', 280.0, 0.0, {
            'by': 5.0, 'by_gear': [18, 19.6], 'hole': [8, 18], 'west': [0, 8], 'climb': [[0.3, 2.2, 7.0]],
            'crates': [[6.6, 3]]}), slack=7.0)
        self.assertEqual(len(b.bulbs), 4)
        self.assertTrue(all(280 + 8 < x['at'][0] < 280 + 18 for x in b.bulbs), 'the bulbs hang over the hole')
        cc = self.well_formed(M.dungeon_crown(c, 'dc', 280.0, 0.0, {
            'cy': 10.0, 'floor': [4.15, 65], 'entry_ledge': [0, 4.15], 'fight': {'elder': [10, 2.6], 'moth': [15, 2.2]},
            'lamp': {'id': 'd2', 'at': 21.5}, 'guardian': {'gates': [26, 44], 'enter': 28.5, 'home': 38},
            'bell': {'at': 48, 'y': 1.6}, 'door': 54, 'niche': {'at': 61, 'loot': 20}}), slack=7.0)
        self.assertTrue(any(f.get('elder') for f in cc.foes))
        self.assertEqual(cc.guardian['keeper'], 'muhafiz_saatli')
        self.assertEqual(cc.guardian['floor_y'], 10.0, 'the arena\'s floor is the crown\'s (integration B\'s start check)')
        self.assertEqual(cc.bell['ability'], 'ember_dash')
        self.assertEqual(cc.bell['cores'], 1, 'the dungeon\'s one core is the bell\'s (the director\'s ruling)')
        bell_pt = [p for p in cc.points if p['id'] == cc.bell['point']][0]
        self.assertEqual(bell_pt['kind'], 'bell')
        self.assertTrue(cc.guardian['x1'] < bell_pt['at'][0] < cc.dungeon_door[0], 'the bell after the guardian, the door after it')
        self.assertEqual(len(cc.reach_niches), 1)


class Determinism(unittest.TestCase):
    def test_vary_is_pure(self):
        self.assertEqual(geom.vary(3, 7, 0, 1), geom.vary(3, 7, 0, 1))
        self.assertNotEqual(geom.vary(3, 7, 0, 1), geom.vary(3, 8, 0, 1))
        for i in range(50):
            v = geom.vary(1, i, -0.35, 0.35)
            self.assertTrue(-0.35 <= v <= 0.35)

    def test_hours(self):
        self.assertEqual(geom.hour_min('05:17'), 317)
        self.assertEqual(geom.hour_min(None), -1)


if __name__ == '__main__':
    unittest.main()
