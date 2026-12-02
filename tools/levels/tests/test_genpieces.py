"""The generated pieces in place of chapter I's stand-ins (tools/levels/genpieces.py, chapters/1.json "pieces"; the
rework's generation round A: docs/handoff/briefs/rework_gen_roundA_pc.md).

    /opt/sunturn/venv/bin/python -m unittest discover -s tools/levels/tests -v

Round A's pieces are made on the owner's PC; here they are stood in for by sidecars of the sizes the plan asks for
(rework_generation_plan.json "real_size_m", the origins the ingest gives them) in a scratch meshes folder: what the
builder does when they arrive, and that nothing changes before they do.
"""
import json
import os
import shutil
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))

import build        # noqa: E402
import genpieces    # noqa: E402

REPO = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
PLAN = os.path.join(REPO, 'docs', 'design', 'env', 'rework_generation_plan.json')
INTENTS = os.path.join(REPO, 'Sunturn', 'SourceAssets', 'meshes', 'tripo_rework', '_cfg', 'roundA')
SCRATCH = os.environ.get('SUNTURN_TEST_SCRATCH', None)


def fake_pieces(root, skip=(), standin=()):
    """A sidecar and an (empty) .glb for every piece and slice of round A, at the plan's sizes: origin on the ground at
    the footprint's middle, or at the top for the pieces the intents hang from it; a slice at its box's share."""
    with open(PLAN, encoding='utf-8') as f:
        plan = json.load(f)
    made = []
    for a in plan['assets']:
        if a['round'] != 'A' or a['id'] in skip:
            continue
        with open(os.path.join(INTENTS, a['id'] + '.json'), encoding='utf-8') as f:
            it = json.load(f)
        sz = a['real_size_m']
        size = [sz['w'], sz['h'], sz['d']]
        items = [(a['id'], size, it.get('origin', 'ground'))]
        for s in it.get('slices', []):
            b = s['box']          # fractions: x, depth, up
            items.append((s['id'], [size[0] * (b[3] - b[0]), size[1] * (b[5] - b[2]), size[2] * (b[4] - b[1])],
                          s.get('origin', 'ground')))
        for aid, (w, h, d), origin in items:
            if aid in skip:
                continue
            lo = [-w / 2, -h if origin == 'top' else 0.0, -d / 2]
            hi = [w / 2, 0.0 if origin == 'top' else h, d / 2]
            sc = {'format': 'cozykit-sidecar/1', 'assetId': aid, 'set': it['set'],
                  'bounds': {'min': lo, 'max': hi, 'space': 'S', 'units': 'm'}}
            if aid in standin:
                sc['standin'] = True
            folder = os.path.join(root, it['set'])
            os.makedirs(folder, exist_ok=True)
            with open(os.path.join(folder, aid + '.asset.json'), 'w', encoding='utf-8') as f:
                json.dump(sc, f)
            with open(os.path.join(folder, aid + '.glb'), 'wb') as f:
                f.write(b'glTF')
            made.append(aid)
    return made


class TestChapterOnePieces(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.mkdtemp(prefix='genpieces_', dir=SCRATCH)
        cls.meshes = os.path.join(cls.tmp, 'meshes')
        cls.made = fake_pieces(cls.meshes)
        cls.desc = build.load_desc('1')
        with open(os.path.join(build.DATA, cls.desc['probe']), encoding='utf-8') as f:
            cls.text = f.read()
        cls.bare = build.build_sections(cls.desc, build.DATA, cls.text, os.path.join(cls.tmp, 'none'))
        cls.full = build.build_sections(cls.desc, build.DATA, cls.text, cls.meshes)
        cls.bare_text = build.merge(cls.text, cls.bare[3], cls.bare[4])
        cls.full_text = build.merge(cls.text, cls.full[3], cls.full[4])

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, ignore_errors=True)

    def test_nothing_changes_before_the_pieces_arrive(self):
        """No piece present: nothing placed, every stand-in drawn, the very file a description without "pieces" builds.
        (That the repository's chapter file is this file while no piece has been made, and the placed one after, is
        build.py --check's: the lab's suite runs it.)"""
        self.assertEqual(self.bare[2].gen_placed, [])
        desc = dict(self.desc)
        del desc['pieces']
        plain = build.build_sections(desc, build.DATA, self.text, os.path.join(self.tmp, 'none'))
        self.assertEqual(build.merge(self.text, plain[3], plain[4]), self.bare_text)
        self.assertEqual(plain[2].statics, self.bare[2].statics)
        self.assertEqual(plain[2].standins, self.bare[2].standins)

    def test_the_pieces_take_the_stand_ins_places(self):
        ch = self.full[2]
        assets = {s['asset'] for s in ch.statics}
        for aid in ('pk_ege_balcony', 'pk_ege_balcony_crop', 'pk_ege_arcade', 'pk_ege_gateway', 'pk_ege_quay_wall',
                    'pk_ege_tower_bay', 'pk_ege_tower_bay_band', 'pk_ege_tower_bay_pier', 'pk_prop_gear_platform',
                    'pk_mem_clockwork_wall', 'pk_mem_clockwork_wall_strip', 'pk_mem_clockwork_wall_panel',
                    'pk_mem_beams', 'pk_mem_floor', 'pk_mem_clock_movement', 'pk_mem_ege_tea_table',
                    'pk_mem_ege_workbench', 'pk_mem_ege_clock_shelf', 'pk_mem_ege_clock_shelf_ledge',
                    'pk_mem_ege_longcase'):
            self.assertIn(aid, assets, aid)
        # every rule of the description found its stand-in
        needs = {p['needs'] for p in ch.gen_placed}
        for r in self.desc['pieces']['rules']:
            self.assertIn(r['needs'], needs, r['needs'])
        # what stays bare: the round-1 facades and tower, the kit's stair and landing, the workshop's door, the water
        left = {s['needs'] for s in ch.standins}
        self.assertEqual(left, {
            'a house front of the street a balcony hangs on: wall, windows, a door, eaves (generated)',
            'a stone stair up a house front (generated; the low stair pk_ege_stairs_low is 0.6 m)',
            'a raised stone landing with its retaining wall (generated)',
            "the harbour inlet's water surface and quay walls (generated)",
            'a house of the street: facade, roof edge (generated)',
            "the clock tower's shaft: its walls, the clock face (generated)",
            "the belfry's floor and parapet at the top of the tower (generated)",
            "the workshop's door back to the street (generated)"})
        table = build.bare_table(ch)
        self.assertNotIn('wooden balcony', table)
        self.assertIn('a house front of the street', table)
        # no generated piece is tinted: it wears its own pictures
        for s in ch.statics:
            if s['asset'].startswith(('pk_ege_', 'pk_mem_')) or s['asset'] == 'pk_prop_gear_platform':
                self.assertNotIn('tint', s, s)
        # and the file names no asset but the chapter's own scenery, the engine's shapes and the pieces it names
        sc = self.desc['scenery']
        allowed = set(sc['walk']) | {sc['edge'], sc['stair']} | {b['asset'] for b in sc['behind']} | \
            {'shape_cube', 'shape_sphere', 'shape_cylinder'} | genpieces.named_assets(self.desc)
        self.assertEqual({s['asset'] for s in json.loads(self.full_text)['statics']} - allowed, set())

    def test_only_the_statics_change(self):
        """Collision, strike points, foes, lamps, regions, the kit: the same bytes (presentation only, reach untouched)."""
        a = json.loads(self.bare_text)
        b = json.loads(self.full_text)
        self.assertEqual(sorted(a), sorted(b))
        for k in a:
            if k not in ('statics',):
                self.assertEqual(a[k], b[k], k)
        self.assertNotEqual(a['statics'], b['statics'])
        st, du, ch = self.full[0], self.full[1], self.full[2]
        st0, du0, ch0 = self.bare[0], self.bare[1], self.bare[2]
        for k in ('ground', 'one_way', 'barriers', 'voids', 'points', 'lamps', 'foes', 'breakables', 'platforms',
                  'geometry', 'reach_platforms', 'waypoints'):
            self.assertEqual(getattr(ch, k), getattr(ch0, k), k)

    def test_the_fits(self):
        ch = self.full[2]
        st = [s for s in ch.statics]

        def of(asset):
            return [s for s in st if s['asset'] == asset]
        # the balconies: their tops on the ledges, nothing in front of her plane; the short ones by the crop
        for s in of('pk_ege_balcony') + of('pk_ege_balcony_crop'):
            sc = s['scale']
            self.assertTrue(0.7 - 1e-6 <= sc[0] <= 1.25 + 1e-6, s)
            self.assertGreaterEqual(s['pos'][2] - 0.65 * sc[2], -2e-4, s)      # its front (depth 1.3 at scale 1) at z >= 0
        ledges = {(round(l['a'][0], 2), round(l['b'][0], 2), round(l['a'][1], 2)) for l in ch.one_way}
        tops = {round(s['pos'][1] + 1.4 * s['scale'][1], 2) for s in of('pk_ege_balcony')}
        self.assertTrue(tops <= {y for _, _, y in ledges}, (tops, ledges))
        crops = of('pk_ege_balcony_crop')
        self.assertTrue(crops, 'the 2.0 - 2.2 m ledges take the crop')
        # the hidden passage's 5 m ledge: two balconies at one scale
        five = [s for s in of('pk_ege_balcony') if 81.0 <= s['pos'][0] <= 86.0]
        self.assertEqual(len(five), 2)
        self.assertAlmostEqual(five[0]['scale'][0], 5.0 / 6.8, places=3)
        # the workshop's back wall: 13 columns of 6 m, five rows, every other one mirrored
        wall = of('pk_mem_clockwork_wall')
        self.assertEqual(len(wall), 13 * 5)
        self.assertEqual(sum(1 for s in wall if s['scale'][0] < 0), 6 * 5)
        # the clock movements: each at its disc's diameter, centred on it (the great movement 6.8 m)
        moves = sorted(of('pk_mem_clock_movement'), key=lambda s: -s['scale'][1])
        self.assertAlmostEqual(2.0 * moves[0]['scale'][1], 6.8, places=3)
        self.assertAlmostEqual(moves[0]['pos'][0], 308.4, places=3)
        self.assertAlmostEqual(moves[0]['pos'][1] + 1.0 * moves[0]['scale'][1], 6.2, places=3)
        # the gear's teeth: stood on edge (pitch -90), sunk so only 0.3 m shows over the floor
        teeth = of('pk_prop_gear_platform')
        self.assertEqual(len(teeth), 3)
        for s in teeth:
            self.assertEqual(s['pitch'], -90)
            self.assertAlmostEqual(s['pos'][1] + 1.19 * s['scale'][1], 0.3, places=3)
        # the workbench she stands on: its top on the collision's floor (1.0 m), the lathe mirrored
        benches = sorted(of('pk_mem_ege_workbench'), key=lambda s: s['pos'][0])
        self.assertAlmostEqual(benches[0]['pos'][1] + 1.0 * benches[0]['scale'][1], 1.0, places=3)
        self.assertLess(benches[1]['scale'][0], 0)
        # the hall's piers: the east one mirrored; the band over the back wall at the vault
        piers = sorted(of('pk_ege_tower_bay_pier'), key=lambda s: s['pos'][0])
        self.assertEqual(len(piers), 2)
        self.assertGreater(piers[0]['scale'][0], 0)
        self.assertLess(piers[1]['scale'][0], 0)
        self.assertTrue(all(abs(s['pos'][1] - 9.0) < 1e-6 for s in of('pk_ege_tower_bay_band')))
        # the water stays (a surface, not an object): its stand-in kept, the quay walls behind it
        self.assertTrue(any(s['asset'] == 'shape_cube' and abs(s['pos'][1] + 1.8) < 1e-6 for s in st))
        quay = of('pk_ege_quay_wall')
        self.assertTrue(quay)
        self.assertTrue(all(abs(s['pos'][1] + 5.0 * s['scale'][1]) < 1e-3 for s in quay))   # their tops at the street

    def test_every_piece_stays_near_its_stand_in(self):
        """Each placed copy's box (from its piece's bounds, scale and pitch) lies around the stand-in it replaced: within
        a few metres across (a row overhangs at most a copy) and never far up or down."""
        gp = genpieces.GenPieces(self.desc, self.meshes)
        ch = self.full[2]
        by_asset = {}
        for s in ch.statics:
            if s['asset'].startswith('pk_'):
                by_asset.setdefault(s['asset'], []).append(s)
        for p in ch.gen_placed:
            lo, hi = gp.bounds(p['asset'])
            near = []
            for s in by_asset[p['asset']]:
                sx, sy, sz = s['scale']
                xs = sorted((lo[0] * sx, hi[0] * sx))
                x0, x1 = s['pos'][0] + xs[0], s['pos'][0] + xs[1]
                if x1 >= p['x0'] - 3.5 and x0 <= p['x1'] + 3.5:
                    near.append(s)
            self.assertTrue(near, p)

    def test_a_missing_or_code_built_piece_keeps_its_stand_in(self):
        tmp = tempfile.mkdtemp(prefix='genpieces_part_', dir=SCRATCH)
        try:
            meshes = os.path.join(tmp, 'meshes')
            # the balcony's crop missing, the arcade a code-built stand-in ("standin": true), the rest there
            fake_pieces(meshes, skip=('pk_ege_balcony_crop',), standin=('pk_ege_arcade',))
            st, du, ch = build.assemble(self.desc, meshes)
            left = [s for s in ch.standins if s['needs'] == 'a wooden balcony with its brackets and its underside (generated)']
            self.assertEqual(sorted((s['x0'], s['x1']) for s in left), [(64.6, 66.6), (100.6, 102.8)])   # the short ones
            self.assertTrue(any('arcade' in s['needs'] for s in ch.standins))
            self.assertNotIn('pk_ege_arcade', {s['asset'] for s in ch.statics})
            self.assertIn('pk_ege_balcony', {s['asset'] for s in ch.statics})
        finally:
            shutil.rmtree(tmp, ignore_errors=True)

    def test_deterministic(self):
        again = build.build_sections(self.desc, build.DATA, self.text, self.meshes)
        self.assertEqual(build.merge(self.text, again[3], again[4]), self.full_text)

    def test_the_pieces_table(self):
        table = genpieces.describe(self.full[2].gen_placed)
        self.assertIn('| a wooden balcony with its brackets and its underside (generated) | pk_ege_balcony | span |', table)
        self.assertIn('pk_mem_clockwork_wall | tile | 65 |', table)


if __name__ == '__main__':
    unittest.main()
