"""Tests of the level builder (tools/levels/build.py, jsonw.py): determinism, the merge that keeps what the builder
does not own, the chapter file being what its description builds, the backdrop's cover, the chapter's numbers.

    /opt/sunturn/venv/bin/python -m unittest discover -s tools/levels/tests -v
"""
import copy
import json
import math
import os
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))

import build    # noqa: E402
import jsonw    # noqa: E402


def chapter_text(desc):
    with open(os.path.join(build.DATA, desc['probe']), encoding='utf-8') as f:
        return f.read()


class TestJson(unittest.TestCase):
    def test_numbers(self):
        self.assertEqual(jsonw.num(3), '3')
        self.assertEqual(jsonw.num(3.0), '3')
        self.assertEqual(jsonw.num(-0.00001), '0')
        self.assertEqual(jsonw.num(0.1 + 0.2), '0.3')
        self.assertEqual(jsonw.num(-1.23456), '-1.2346')
        self.assertEqual(jsonw.num(125.0), '125')
        with self.assertRaises(TypeError):
            jsonw.num(True)

    def test_members_keep_text(self):
        text = '{\n  "a": [1,  2],\n  "b": {"x": "}\\"{", "y": [ ] },\n  "c": "z"\n}\n'
        m = jsonw.members(text)
        self.assertEqual([k for k, _ in m], ['a', 'b', 'c'])
        self.assertEqual(m[1][1], '{"x": "}\\"{", "y": [ ] }')

    def test_merge_keeps_unowned_bytes(self):
        text = '{\n  "keep": {"odd":   [1, 2.50, "x"]},\n  "own": 1,\n  "tail": "t"\n}\n'
        out = jsonw.merge_object_text(text, [('own', '2'), ('new', '[]'), ('tail', None)])
        self.assertIn('"keep": {"odd":   [1, 2.50, "x"]}', out)
        self.assertIn('"own": 2', out)
        self.assertIn('"new": []', out)
        self.assertNotIn('"tail"', out)
        self.assertEqual(json.loads(out), {'keep': {'odd': [1, 2.5, 'x']}, 'own': 2, 'new': []})


class TestChapterOne(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.desc = build.load_desc('1')
        cls.text = chapter_text(cls.desc)
        cls.street, cls.dungeon, cls.chapter, cls.owned, cls.lab, cls.rep = build.build_sections(cls.desc, build.DATA, cls.text)
        cls.new = build.merge(cls.text, cls.owned, cls.lab)
        cls.root = json.loads(cls.new)

    def test_deterministic(self):
        again = build.build_sections(copy.deepcopy(self.desc), build.DATA, self.text)
        self.assertEqual(build.merge(self.text, again[3], again[4]), self.new)

    def test_file_is_what_the_description_builds(self):
        self.assertEqual(self.new, self.text, 'Content/Sunturn/Data/probe_feel.json is not what chapters/1.json builds: '
                                              'run tools/levels/build.py 1')

    def test_unowned_members_kept(self):
        old = dict(jsonw.members(self.text))
        new = dict(jsonw.members(self.new))
        owned = set(build.OWNED_TOP) | set(build.REMOVED_TOP) | {'lab'}
        for k, v in old.items():
            if k not in owned:
                self.assertEqual(new[k], v, k)
        lo = dict(jsonw.members(old['lab']))
        ln = dict(jsonw.members(new['lab']))
        for k, v in lo.items():
            if k not in build.OWNED_LAB:
                self.assertEqual(ln[k], v, 'lab.' + k)

    def test_length_and_storeys(self):
        x0, x1 = self.rep['street']
        self.assertTrue(150.0 <= x1 - x0 <= 180.0, 'the street is %.1f m (150 - 180)' % (x1 - x0))
        d0, d1 = self.rep['dungeon']
        self.assertTrue(50.0 <= d1 - d0 <= 65.0, 'the dungeon is %.1f m (50 - 65)' % (d1 - d0))
        ys = sorted({p['y'] for p in self.chapter.reach_platforms if x0 <= p['x0'] <= x1})
        self.assertTrue(any(y == 0.0 for y in ys) and any(4.0 <= y <= 6.0 for y in ys) and any(8.0 <= y <= 10.0 for y in ys),
                        'three storeys: the street, 4 - 6 m, 8 - 10 m (%s)' % ys)
        dys = sorted({p['y'] for p in self.chapter.reach_platforms if d0 <= p['x0'] <= d1})
        # stage 2b step 3: the workshop is its own place (the floor, the shelves of clocks, the high shelves and the loft)
        self.assertTrue(0.0 in dys and any(2.0 <= y < 8.0 for y in dys) and any(y >= 8.0 for y in dys),
                        'the dungeon\'s three storeys (%s)' % dys)

    def test_economy(self):
        self.assertTrue(350 <= self.rep['spark_total'] <= 450, 'sparks %d (350 - 450)' % self.rep['spark_total'])

    def test_lamps_every_25_to_35_m(self):
        # the checkpoint lamps along the street's critical path: no stretch longer than 35 m without one
        xs = sorted(l['flame'][0] for l in self.root['strike']['lamps'] if self.street.x0 <= l['flame'][0] <= self.street.x1)
        gaps = [b - a for a, b in zip(xs, xs[1:])]
        self.assertTrue(max(gaps) <= 35.0, 'a lamp gap of %.1f m' % max(gaps))

    def test_teaching_and_groups(self):
        foes = self.root['combat']['foes']
        street = [f for f in foes if f['at'][0] <= self.street.x1]
        kinds = [f['kind'] for f in street]
        self.assertEqual(kinds.count('crow'), 1, 'chapter I teaches one crow')
        self.assertTrue(kinds.count('beetle') >= 1 and kinds.count('moth') >= 4)
        self.assertFalse(any(f.get('elder') for f in street), 'no elder on chapter I\'s street (elders from chapter II)')
        dungeon = [f for f in foes if f['at'][0] >= self.dungeon.x0]
        self.assertTrue(any(f.get('elder') for f in dungeon), 'the dungeon\'s second fight has an elder (REWORK 10)')

    def test_regions_seams_townsperson(self):
        regs = self.root['regions']
        self.assertEqual([r['id'] for r in regs], ['street', 'dungeon_1'])
        self.assertLess(regs[0]['x'][1], regs[1]['x'][0])
        seams = self.root['seams']
        self.assertEqual([s['id'] for s in seams], ['seam_1', 'seam_2'], 'house 0 stays seam_1 (memories_mask, the finale)')
        self.assertEqual(seams[0].get('dungeon'), 'dungeon_1')
        t = self.root['townsperson']
        mid = 0.5 * (self.street.x0 + self.street.x1)
        self.assertTrue(abs(t['x'] - mid) < 0.25 * (self.street.x1 - self.street.x0), 'the townsperson near the middle')
        # the owner's glyph rule (ruling 36) on the texts the builder writes
        allowed = set('çÇğĞıİöÖşŞüÜâÂîÎûÛ·—…“”')
        for txt in json.dumps(seams + [t], ensure_ascii=False):
            self.assertTrue(ord(txt) < 128 or txt in allowed, 'glyph %r' % txt)

    def test_bell_data(self):
        r = self.root['regions'][1]
        self.assertIn('bell', r)
        b = r['bell']
        self.assertEqual(b['ability'], 'ember_dash')
        pts = {p['id']: p for p in self.root['strike']['points']}
        self.assertEqual(pts[b['point']]['kind'], 'bell')
        self.assertTrue(r['x'][0] <= pts[b['point']]['at'][0] <= r['x'][1])
        bridge = [g for g in self.root['combat']['geometry'] if g['id'] == b['bridge']]
        self.assertTrue(bridge and bridge[0]['kind'] == 'bridge' and 'a' in bridge[0] and 'plate' not in bridge[0])

    def test_backdrop_covers_every_view(self):
        cam = self.root['lab']['camera']
        lo, hi = self.root['regions'][0]['camera_x']
        f0, f1 = self.rep['frame']
        rows = {}
        for c in self.root['backdrop']:
            s = c['scale'][0]
            x = c['x'] + c['offset'][0]
            y = c['y'] + c['offset'][1]
            rows.setdefault(c['z'], []).append((x - 0.5 * c['width'] * s, x + 0.5 * c['width'] * s, y, y + c['height'] * s))
        for z, spans in rows.items():
            spans.sort()
            for a, b in zip(spans, spans[1:]):
                self.assertLessEqual(b[0], a[1] + 0.01, 'the row at %s tiles without a gap' % z)
            x0, x1 = spans[0][0], spans[-1][1]
            y0, y1 = spans[0][2], spans[0][3]
            for D in (19.0, 21.0, 22.0):
                for aspect in (16.0 / 9.0, 21.0 / 9.0):
                    hw, hh, off = build.view_box(cam, D, z, aspect)
                    self.assertLessEqual(x0, lo - hw, 'west edge at depth %s, %s m' % (z, D))
                    self.assertGreaterEqual(x1, hi + hw, 'east edge at depth %s, %s m' % (z, D))
                    self.assertLessEqual(y0, f0 + off - hh, 'bottom edge at depth %s, %s m' % (z, D))
                    self.assertGreaterEqual(y1, f1 + off + hh, 'top edge at depth %s, %s m' % (z, D))
            # and the dungeon sees none of it
            dlo, dhi = self.root['regions'][1]['camera_x']
            hw, _, _ = build.view_box(cam, 22.0, z, 21.0 / 9.0)
            self.assertGreater(dlo - hw, x1, 'the dungeon\'s view stays clear of the row at %s' % z)

    def test_charms(self):
        # chapter I has no found charm (REWORK 8.3: II, III, IV); a niche's charm is checked against gear.json
        self.assertEqual(self.rep['charms'], [])
        self.assertFalse(any('charm' in b for b in self.root['combat']['breakables']))
        gear = build.load_data_json(build.DATA, 'gear.json')
        found = {k: c['found_in'] for k, c in gear['charms'].items() if c.get('source') == 'found'}
        self.assertNotIn(1, found.values())
        def with_charm(key, cid='2', kind='niche'):
            d = copy.deepcopy(self.desc)
            d['id'] = cid
            ch = build.assemble(d)[2]
            b = [x for x in ch.breakables if x['kind'] == kind][0]
            b['charm'] = key
            return d, ch
        d, ch = with_charm('mirror_gear')
        self.assertEqual(build.check_charms(d, ch, gear), {'mirror_gear': [b for b in ch.breakables if 'charm' in b][0]['id']})
        for key, cid, kind in (('mirror_gear', '1', 'niche'),        # found in II, not I
                               ('quick_mainspring', '2', 'niche'),   # bought
                               ('no_such_charm', '2', 'niche'),
                               ('mirror_gear', '2', 'crate')):       # only in a niche
            d, ch = with_charm(key, cid, kind)
            with self.assertRaises(ValueError, msg='%s in a %s of chapter %s' % (key, kind, cid)):
                build.check_charms(d, ch, gear)
        d = copy.deepcopy(self.desc)
        d['id'] = '3'
        with self.assertRaises(ValueError, msg="chapter III's found charm lies nowhere"):
            build.check_charms(d, build.assemble(d)[2], gear)

    def test_arenas_stand_on_their_floor(self):
        # integration B wakes a keeper only while her feet are within 2.5 m of its arena's floor_y
        for a in (self.root['combat']['arena'], self.root['combat']['guardian']):
            segs = [g for g in self.root['collision']['segments'] + self.root['collision']['one_way']
                    if g['a'][1] == g['b'][1] == a['floor_y'] and g['a'][0] <= a['enter_x'] <= g['b'][0]]
            self.assertTrue(segs, '%s: a floor at its floor_y under its enter_x' % a['keeper'])
        ch = build.assemble(copy.deepcopy(self.desc))[2]
        # (stage 2b step 3: the workshop's floor lies under the loft's arena, so a wrong floor_y is one with no floor at all)
        ch.guardian = dict(ch.guardian, floor_y=5.0)
        with self.assertRaises(ValueError):
            build.check_arenas(ch)

    def test_dungeon_too_close_is_refused(self):
        d = copy.deepcopy(self.desc)
        d['dungeon']['x0'] = 200.0
        with self.assertRaises(ValueError):
            build.build_sections(d, build.DATA, self.text)

    def test_ids_unique(self):
        cb = self.root['combat']
        for key in ('foes', 'breakables', 'hazards', 'bulbs', 'plates', 'geometry', 'platforms', 'ground_lamps'):
            ids = [x['id'] for x in cb.get(key, [])]
            self.assertEqual(len(ids), len(set(ids)), key)
        pts = [p['id'] for p in self.root['strike']['points']]
        self.assertEqual(len(pts), len(set(pts)))
        lamps = [l['id'] for l in self.root['strike']['lamps']] + [g['id'] for g in cb['ground_lamps']]
        self.assertEqual(len(lamps), len(set(lamps)))
        for p in self.root['strike']['points']:
            if p['kind'] == 'port':
                self.assertTrue(0 <= p['lamp'] < len(self.root['strike']['lamps']))
        point_ids = set(pts)
        for pc in self.root['kit']['pieces']:
            if 'point' in pc:
                self.assertIn(pc['point'], point_ids)
            for m in pc.get('marks', []):
                self.assertIn(m['point'], point_ids)

    def test_scenery_ids_are_the_chapters_own(self):
        # never a new asset id: the scenery is chapter I's own (and code-built stand-ins, called so), and the generated
        # pieces its "pieces" names once a generation round has made them (genpieces.py: placed only when present)
        import genpieces
        allowed = set(self.desc['scenery']['walk']) | {self.desc['scenery']['edge'], self.desc['scenery']['stair']} | \
            {b['asset'] for b in self.desc['scenery']['behind']} | {'shape_cube', 'shape_sphere', 'shape_cylinder'} | \
            genpieces.named_assets(self.desc)
        for st in self.root['statics']:
            self.assertIn(st['asset'], allowed)
        kit_ids = {'pk_post_full_a', 'pk_post_full_b', 'pk_post_full_c', 'pk_post_plain_a', 'pk_post_plain_b', 'pk_lantern_a',
                   'pk_lantern_b', 'pk_bollard_a', 'pk_bollard_b', 'pk_bollard_c', 'pk_bell', 'pk_gallows_bell',
                   'pk_gallows_lane_bell', 'pk_gallows_high_bell', 'pk_signpost_pair_1_2', 'pk_signpost_sign_3',
                   'pk_signpost_sign_4', 'pk_board_sign_1', 'pk_board_sign_2', 'pk_board_sign_3', 'pk_board_sign_4',
                   'pk_door_lamp_a', 'pk_door_lamp_b', 'pk_dio_bell'}
        for pc in self.root['kit']['pieces']:
            self.assertIn(pc['asset'], kit_ids)
        for c in self.root['backdrop']:
            self.assertTrue(c['asset'].startswith('bkd_ch1_'))


if __name__ == '__main__':
    unittest.main()
