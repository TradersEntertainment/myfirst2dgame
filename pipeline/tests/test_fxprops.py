# -*- coding: utf-8 -*-
"""The rework's combat effects and props built by code (pipeline/cozykit/fxprops.py): sets combatfx and props.

Run:  /opt/sunturn/venv/bin/python pipeline/tests/test_fxprops.py
No Blender (the previews are not rendered here): numpy and pillow only.
"""
import json
import os
import shutil
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
PIPELINE = os.path.normpath(os.path.join(HERE, '..'))
REPO = os.path.dirname(PIPELINE)
if PIPELINE not in sys.path:
    sys.path.insert(0, PIPELINE)

from cozykit import fxprops, vocab  # noqa: E402
from cozykit import glb as glbmod  # noqa: E402
from cozykit.validate import check_file  # noqa: E402

SCRATCH = '/tmp/sunturn-fxprops-test'
IDS = {'combatfx': ['pk_fx_dust_puff', 'pk_fx_ember', 'pk_fx_feather', 'pk_fx_saw_wheel', 'pk_fx_shock_ring',
                    'pk_fx_slash_arc', 'pk_fx_smoke_orb', 'pk_fx_spanner', 'pk_fx_sun_crescent'],
       'props': ['pk_prop_arena_gate', 'pk_prop_barrel', 'pk_prop_crate', 'pk_prop_gear_platform',
                 'pk_prop_ground_lamp', 'pk_prop_plate_door', 'pk_prop_pogo_bulb', 'pk_prop_weight_plate']}
STANDIN = {'pk_fx_feather', 'pk_fx_spanner', 'pk_fx_saw_wheel'} | set(IDS['props'])


def quiet(*_a, **_k):
    return None


class Built(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        os.makedirs(SCRATCH, exist_ok=True)
        cls.tmp = tempfile.mkdtemp(prefix='f_', dir=SCRATCH)
        cls.a = os.path.join(cls.tmp, 'a')
        cls.b = os.path.join(cls.tmp, 'b')
        # a catalogue to merge into: the repository's own
        for root in (cls.a, cls.b):
            d = os.path.join(root, 'Sunturn', 'Content', 'Sunturn', 'Data')
            os.makedirs(d)
            shutil.copyfile(os.path.join(REPO, 'Sunturn', 'Content', 'Sunturn', 'Data', 'assets.json'),
                            os.path.join(d, 'assets.json'))
        cls.done_a, cls.err_a = fxprops.build('all', None, cls.a, True, False, quiet)
        cls.done_b, cls.err_b = fxprops.build('all', None, cls.b, True, False, quiet)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, ignore_errors=True)

    def path(self, aid, ext='.glb', root=None):
        st = fxprops.RECIPES[aid]['set']
        return os.path.join(root or self.a, 'Sunturn', 'SourceAssets', 'meshes', st, aid + ext)

    def sidecar(self, aid):
        with open(self.path(aid, '.asset.json'), encoding='utf-8') as f:
            return json.load(f)

    def test_the_ids_of_the_design(self):
        self.assertEqual(self.err_a, [])
        self.assertEqual(sorted(self.done_a), sorted(IDS['combatfx'] + IDS['props']))
        for st, ids in IDS.items():
            self.assertEqual(fxprops.ids_of(st), ids)

    def test_every_file_is_a_valid_asset_under_8_mb(self):
        for aid in self.done_a:
            rep = check_file(self.path(aid), expect_set='pk')
            self.assertEqual(rep.errors, [], aid)
            self.assertEqual([w for w in rep.warnings if w[0] != 'V13'], [], aid)
            self.assertLess(os.path.getsize(self.path(aid)), 8 * 1024 * 1024)

    def test_byte_stable(self):
        self.assertEqual(self.err_b, [])
        for aid in self.done_a:
            for ext in ('.glb', '.asset.json'):
                with open(self.path(aid, ext), 'rb') as x, open(self.path(aid, ext, self.b), 'rb') as y:
                    self.assertEqual(x.read(), y.read(), aid + ext)
        cat = os.path.join('Sunturn', 'Content', 'Sunturn', 'Data', 'assets.json')
        with open(os.path.join(self.a, cat), 'rb') as x, open(os.path.join(self.b, cat), 'rb') as y:
            self.assertEqual(x.read(), y.read())

    def test_profiles_slots_and_standins(self):
        for aid in self.done_a:
            sc = self.sidecar(aid)
            self.assertEqual(sc['set'], fxprops.RECIPES[aid]['set'])
            self.assertIs(sc['standin'], aid in STANDIN, aid)
            emit = [m for m in sc['materials'] if m.startswith('emit_')]
            for m in sc['materials']:
                self.assertTrue(vocab.slot_ok(m), (aid, m))
            if emit:
                # an effect that glows: the emissive profile, a slot named for its use, nits in the file
                self.assertEqual(sc['profile'], 'fx', aid)
                g = glbmod.read_glb(self.path(aid))
                self.assertEqual(g.json.get('extensionsUsed'), ['KHR_materials_emissive_strength'])
                for m in g.json['materials']:
                    if m['name'].startswith('emit_'):
                        nits = m['extensions']['KHR_materials_emissive_strength']['emissiveStrength']
                        self.assertTrue(1.0 <= nits <= 15.0, (aid, nits))
            else:
                # a solid thing: the kit's lit profile, painted base colours (no emissive, no photographs)
                self.assertEqual(sc['profile'], 'kit', aid)
                g = glbmod.read_glb(self.path(aid))
                for m in g.json['materials']:
                    self.assertNotIn('emissiveTexture', m)
                    self.assertNotIn('emissiveFactor', m)

    def test_sizes_of_the_brief(self):
        size = {aid: self.sidecar(aid)['size'] for aid in self.done_a}
        near = self.assertAlmostEqual
        sl = self.sidecar('pk_fx_slash_arc')
        near(sl['arc']['length'], 2.2)
        near(sl['arc']['width'], 0.35)
        near(sl['arc']['radius'] * sl['arc']['degrees'] * 3.141592653589793 / 180.0, 2.2, delta=0.01)
        self.assertEqual(sorted(sl['tints']), ['1', '2', '3', '4', '5'])
        near(size['pk_fx_shock_ring'][0], 2.0, delta=0.01)          # radius 1 m
        near(size['pk_fx_sun_crescent'][1], 1.2, delta=0.01)        # 1.2 m tall
        near(size['pk_fx_feather'][0], 0.45, delta=0.02)
        near(size['pk_fx_smoke_orb'][0], 0.5, delta=0.03)
        near(size['pk_fx_spanner'][0], 0.5, delta=0.03)
        near(size['pk_fx_saw_wheel'][0], 1.4, delta=0.02)
        near(size['pk_prop_arena_gate'][0], 1.2, delta=0.01)
        near(size['pk_prop_arena_gate'][1], 4.5, delta=0.01)
        near(size['pk_prop_arena_gate'][2], 0.25, delta=0.01)
        near(size['pk_prop_weight_plate'][0], 1.2, delta=0.01)
        near(size['pk_prop_plate_door'][1], 3.0, delta=0.02)
        near(size['pk_prop_gear_platform'][0], 2.4, delta=0.03)
        near(size['pk_prop_gear_platform'][1], 0.3, delta=0.03)
        # the pogo bulb hangs 1 m of chain below its hang point (the origin) before its cap
        bulb = self.sidecar('pk_prop_pogo_bulb')
        self.assertEqual(bulb['sockets']['hang']['pos'], [0, 0, 0])
        self.assertLess(bulb['sockets']['light_bulb']['pos'][1], -1.0)
        # the ground lamp's port (the flame's place) is 0.45 m above the floor
        lamp = self.sidecar('pk_prop_ground_lamp')
        self.assertEqual(lamp['sockets']['light_port']['pos'], [0, 0.45, 0])
        self.assertEqual(lamp['origin'], 'ground')
        # the gear platform is walked at y 0 (its top), the saw wheel turns about its axle at the origin
        gear = self.sidecar('pk_prop_gear_platform')
        self.assertEqual(gear['top'], 0)
        self.assertLessEqual(gear['bounds']['max'][1], 0.03)        # only the hub ring, its bolts and the ribs stand proud
        self.assertAlmostEqual(gear['bounds']['min'][1], -0.3, delta=0.01)
        self.assertEqual(self.sidecar('pk_fx_saw_wheel')['axle']['axis'], [0, 0, 1])

    def test_uvs_run_along_the_slash(self):
        """u along the arc (tail 0 .. head 1), v across (cutting edge 0 .. inner edge 1): the fade from the edge."""
        g = glbmod.read_glb(self.path('pk_fx_slash_arc'))
        p = g.json['meshes'][0]['primitives'][0]
        import numpy as np
        pos = np.asarray(g.accessor(p['attributes']['POSITION'])[0]).reshape(-1, 3)
        uv = np.asarray(g.accessor(p['attributes']['TEXCOORD_0'])[0]).reshape(-1, 2)
        self.assertAlmostEqual(float(uv[:, 0].min()), 0.0, places=5)
        self.assertAlmostEqual(float(uv[:, 0].max()), 1.0, places=5)
        ang = np.degrees(np.arctan2(pos[:, 1], pos[:, 0]))
        half = np.degrees(fxprops.SLASH_LEN / fxprops.SLASH_R) / 2
        body = ang >= -half - 1e-3
        # u grows with the angle along the crescent (the tail below +x, the head above); the streaks that fray past
        # the tail's tip take its first few hundredths of u (the oldest light)
        self.assertGreater(np.corrcoef(uv[body, 0], ang[body])[0, 1], 0.99)
        self.assertTrue(np.all(uv[~body, 0] <= 0.03 + 1e-6))
        self.assertGreater(int((~body).sum()), 0)
        r = np.hypot(pos[:, 0], pos[:, 1])
        edge = uv[:, 1] < 0.01
        self.assertTrue(np.allclose(r[edge], fxprops.SLASH_R, atol=1e-3))     # v 0 lies on the cutting edge
        self.assertGreaterEqual(float(r.min()), fxprops.SLASH_R - fxprops.SLASH_W - 1e-3)

    def test_catalogue_merged(self):
        with open(os.path.join(self.a, 'Sunturn', 'Content', 'Sunturn', 'Data', 'assets.json'), encoding='utf-8') as f:
            cat = json.load(f)['assets']
        with open(os.path.join(REPO, 'Sunturn', 'Content', 'Sunturn', 'Data', 'assets.json'), encoding='utf-8') as f:
            before = json.load(f)['assets']
        for aid in self.done_a:
            self.assertIn(aid, cat)
            self.assertEqual(cat[aid]['tris'], self.sidecar(aid)['triangles'])
            self.assertEqual(cat[aid]['preview'], 'previews/assets/%s/%s.jpg' % (fxprops.RECIPES[aid]['set'], aid))
        # every other entry kept as it was (the kit's included)
        for aid, e in before.items():
            if not (aid.startswith('pk_fx_') or aid.startswith('pk_prop_')):
                self.assertEqual(cat[aid], e, aid)


if __name__ == '__main__':
    unittest.main()
