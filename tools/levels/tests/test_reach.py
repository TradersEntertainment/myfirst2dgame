"""Tests of the reachability check (tools/levels/reach.py): its movement model against the data and the lab's own arc,
and small worlds where the answer is known (a gap a jump clears and one nothing clears, a ledge for the double jump,
a drop deeper than the void cut allows, a pogo chain, a door before and after its plate, rusted teeth under a low
ceiling with and without Kor Atilmasi), and chapter I itself.

    /opt/sunturn/venv/bin/python -m unittest discover -s tools/levels/tests -v
"""
import json
import os
import subprocess
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))

import build    # noqa: E402
import reach    # noqa: E402

FEEL = build.load_data_json(build.DATA, 'feel.json')['body']
COMBAT = build.load_data_json(build.DATA, 'combat.json')
TOOL = os.path.join(build.REPO, 'native', 'demo', 'build', 'gcc20', 'feel_tool')


def world(segments, one_way=(), barriers=(), voids=(), hazards=(), bulbs=(), geometry=(), state=None, kind='conservative'):
    root = {'collision': {'segments': list(segments), 'one_way': list(one_way), 'barriers': list(barriers), 'voids': list(voids)},
            'combat': {'hazards': list(hazards), 'bulbs': list(bulbs), 'geometry': list(geometry), 'platforms': []}}
    mv = reach.Move(FEEL, COMBAT, kind)
    w = reach.World(root, mv, state or {'doors_open': set(), 'bridge': False, 'ember': False})
    g = reach.Graph(w)
    g.build()
    return w, g


def floor(x0, x1, y=0.0):
    return {'a': [x0, y], 'b': [x1, y], 'kind': 'ground', 'safe': True}


def wall(x, y0, y1):
    return {'a': [x, y0], 'b': [x, y1], 'kind': 'wall'}


def reaches(w, g, a, b, **kw):
    s = w.node_at(*a)
    t = w.node_at(*b)
    return t in g.reach(s, **kw)


class TestModel(unittest.TestCase):
    def test_rise_gravity_is_the_bodys(self):
        mv = reach.Move(FEEL, COMBAT, 'optimistic')
        self.assertAlmostEqual(mv.g_up, 57.56, delta=0.05)   # phase1__final.md: fall / rise 107 / 57.56
        self.assertAlmostEqual(mv.rise(mv.launch(2.4)), 2.4, delta=0.01)

    def test_conservative_is_smaller(self):
        c = reach.Move(FEEL, COMBAT, 'conservative')
        o = reach.Move(FEEL, COMBAT, 'optimistic')
        self.assertLess(c.jump_apex, FEEL['jump_apex_run'])
        self.assertGreater(o.jump_apex, FEEL['jump_apex_run'])
        self.assertLess(c.dash_len, FEEL['dash_steps'] * FEEL['dash_speed'] / 120.0)
        self.assertLess(c.drop_max, FEEL['void_drop_depth'])
        self.assertGreater(c.box_w, FEEL['box_width'])

    @unittest.skipUnless(os.path.exists(TOOL), 'the lab is not built (make -C native/demo)')
    def test_against_the_labs_arc(self):
        dump = json.loads(subprocess.run([TOOL, 'dump-arcs', '--data', build.DATA], capture_output=True, text=True, check=True).stdout)
        arc = [a for a in dump['arcs'] if a['choices'] == '1+4' and not a['tap']][0]['points']   # the base values
        real_apex = max(p[2] for p in arc)
        real_land = arc[-1][1]
        mv = reach.Move(FEEL, COMBAT, 'conservative')
        s = reach.Strategy('jump', (1.0, 1.0, 0), None, None)
        X, Y, V, _ = s.path(mv, 1)
        land = [X[k] for k in range(1, len(X)) if V[k] <= 0 and Y[k] <= 0.0 and Y[k - 1] >= 0.0][0]
        self.assertLess(Y.max(), real_apex, 'the model peaks lower than her real jump')
        self.assertLess(land, real_land, 'and lands short of it')
        self.assertGreater(land, 0.8 * real_land, 'but not absurdly short')


class TestWorlds(unittest.TestCase):
    def test_gaps(self):
        w, g = world([floor(0, 10), floor(12.0, 20)])
        self.assertTrue(reaches(w, g, (5, 0), (15, 0)), 'a 2 m gap: a jump')
        w, g = world([floor(0, 10), floor(17.5, 25)])
        self.assertFalse(reaches(w, g, (5, 0), (20, 0)), 'a 7.5 m gap: nothing')

    def test_double_jump_ledge(self):
        w, g = world([floor(0, 20)], one_way=[{'a': [8, 3.0], 'b': [11, 3.0], 'safe': True}])
        self.assertTrue(reaches(w, g, (3, 0), (9.5, 3.0), avoid_spring=True), 'a 3 m ledge: the double jump')
        w, g = world([floor(0, 20)], one_way=[{'a': [8, 4.3], 'b': [11, 4.3], 'safe': True}])
        self.assertFalse(reaches(w, g, (3, 0), (9.5, 4.3), avoid_spring=True), 'a 4.3 m ledge: not without Lokum')
        self.assertTrue(reaches(w, g, (3, 0), (9.5, 4.3)), '... his springboard lifts her there')

    def test_drop_deeper_than_the_void_cut(self):
        segs = [floor(0, 10, 5.0), wall(10, 0.0, 5.0), floor(10, 20, 0.0)]
        w, g = world(segs)
        self.assertFalse(reaches(w, g, (5, 5.0), (15, 0.0)), 'a 5 m drop is a void cut')
        segs = [floor(0, 10, 3.5), wall(10, 0.0, 3.5), floor(10, 20, 0.0)]
        w, g = world(segs)
        self.assertTrue(reaches(w, g, (5, 3.5), (15, 0.0)), 'a 3.5 m drop lands')

    def test_pogo_chain(self):
        segs = [floor(0, 10, 5.0), floor(20, 30, 5.0), wall(10, -6, 5.0), wall(20, -6, 5.0), floor(10, 20, -6.0)]
        voids = [{'min': [10, -6], 'max': [20, 3.2]}]
        bulbs = [{'id': 'b%d' % i, 'at': [10 + 2.0 * (i + 1), 6.4]} for i in range(4)]
        w, g = world(segs, voids=voids, bulbs=bulbs)
        self.assertTrue(reaches(w, g, (5, 5.0), (25, 5.0)), 'the bulbs carry her over')
        w, g = world(segs, voids=voids)
        self.assertFalse(reaches(w, g, (5, 5.0), (25, 5.0)), 'without them, no')

    def test_door(self):
        segs = [floor(0, 20), wall(10, 3.0, 8.0), {'a': [9.6, 3.0], 'b': [10.4, 3.0], 'kind': 'ceiling'}]
        barriers = [{'id': 'door_x', 'a': [10, 0], 'b': [10, 3.0]}]
        w, g = world(segs, barriers=barriers)
        self.assertFalse(reaches(w, g, (5, 0), (15, 0)), 'the door shut')
        w, g = world(segs, barriers=barriers, state={'doors_open': {'door_x'}, 'bridge': False, 'ember': False})
        self.assertTrue(reaches(w, g, (5, 0), (15, 0)), 'held open by the plate')

    def test_teeth(self):
        segs = [floor(0, 20), {'a': [6, 1.62], 'b': [14, 1.62], 'kind': 'ceiling'}, wall(6, 1.62, 6), wall(14, 1.62, 6)]
        teeth = [{'id': 't1', 'min': [9.0, 0.0], 'max': [10.2, 0.3], 'pogo': False}]
        w, g = world(segs, hazards=teeth)
        self.assertFalse(reaches(w, g, (3, 0), (17, 0)), 'without the ember dash every crossing hurts')
        self.assertTrue(reaches(w, g, (3, 0), (17, 0), avoid_hurt=False), '(she can cross by paying a flame)')
        w, g = world(segs, hazards=teeth, state={'doors_open': set(), 'bridge': False, 'ember': True})
        self.assertTrue(reaches(w, g, (3, 0), (17, 0)), 'Kor Atilmasi: the dash crosses unharmed')


class TestChapterOne(unittest.TestCase):
    def test_reach_passes(self):
        res = reach.check('1')
        fails = [r for r in res.rows if r[6] and not r[4]]
        self.assertEqual(fails, [], 'reach.py 1 fails: %s' % fails[:3])
        sections = {r[0] for r in res.rows}
        for s in ('critical path', 'platforms', 'niches', 'lamps', 'crates', 'pogo bulbs', 'shut before the bell'):
            self.assertIn(s, sections)


if __name__ == '__main__':
    unittest.main()
