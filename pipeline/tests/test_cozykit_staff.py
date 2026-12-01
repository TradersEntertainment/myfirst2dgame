"""Her staff through the kit's road (cozykit/staff.py) and her picture's data (Data/body.json "picture").

    /opt/sunturn/venv/bin/python pipeline/tests/test_cozykit_staff.py

Covers: the shipped pk_staff_r3 against its sidecar and the game's byte copy (staff.check), the sidecar's grip block
(the axes the shell assumes, the tip it reads, her picture scale noted), that the kit's rebuild keeps an asset another
tool wrote (kit.foreign), that a new ship of her body keeps the "picture" block (body.ship, no FBX, into a temporary
root), and the staff's rebuild byte for byte into a temporary root when Node + gltf-transform are installed.
"""
import json
import os
import shutil
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
PIPELINE = os.path.dirname(HERE)
REPO = os.path.dirname(PIPELINE)
sys.path.insert(0, PIPELINE)

from cozykit import body, kit, paths, staff  # noqa: E402

KIT_DIR = os.path.join(REPO, 'Sunturn', 'SourceAssets', 'meshes', 'kit')
BODY_JSON = os.path.join(REPO, 'Sunturn', 'Content', 'Sunturn', 'Data', 'body.json')
TOOLS = os.environ.get('SUNTURN_TRIPO_TOOLS', '/tmp/sunturn-tripo-tools')


def read(path):
    with open(path, 'rb') as f:
        return f.read()


class StaffTests(unittest.TestCase):
    def sidecar(self):
        with open(os.path.join(KIT_DIR, staff.AID + '.asset.json'), encoding='utf-8') as f:
            return json.load(f)

    def test_shipped_staff_checks(self):
        self.assertEqual(staff.check(), [])

    def test_grip_block_is_what_the_shell_reads(self):
        sc = self.sidecar()
        g = sc['grip']
        self.assertEqual(sc['assetId'], 'pk_staff_r3')          # the id the shell asks the manifest for
        self.assertEqual(sc['origin'], 'custom')
        self.assertEqual(g['axis'], [0, 1, 0])                   # Unreal local +Z along the shaft
        self.assertGreater(g['face'][0], 0.99)                   # Unreal local +X out of the clock's face
        self.assertEqual(g['tip'], sc['sockets']['light_lantern']['pos'])
        self.assertAlmostEqual(g['tip'][0], 0.0, places=2)
        self.assertAlmostEqual(g['tip'][2], 0.0, places=2)
        self.assertTrue(0.7 < g['tip'][1] < 0.9, g['tip'])      # the lantern 0.70 .. 0.90 m up from the grip
        self.assertAlmostEqual(g['butt'][1], -staff.GRIP_FROM_BUTT_M, places=3)
        self.assertAlmostEqual(g['butt'][1] + g['length_m'], g['top'][1], places=3)
        self.assertTrue(0.0 < g['shaft_top'][1] < g['clock_centre'][1] < g['tip'][1])
        self.assertTrue(0.01 < g['shaft_radius_m'] < 0.03)
        with open(BODY_JSON, encoding='utf-8') as f:
            self.assertAlmostEqual(g['picture_scale'], json.load(f)['picture']['scale'], places=4)
        # the bounds hold the grip: the origin is on the shaft, inside the staff
        lo, hi = sc['bounds']['min'], sc['bounds']['max']
        for i in range(3):
            self.assertTrue(lo[i] < 0.0 < hi[i])

    def test_game_copy_is_byte_equal(self):
        copy = os.path.join(REPO, staff.DATA_COPY)
        self.assertEqual(read(copy), read(os.path.join(KIT_DIR, staff.AID + '.asset.json')))

    def test_kit_rebuild_keeps_the_staff(self):
        self.assertTrue(kit.foreign(KIT_DIR, staff.AID))
        self.assertFalse(kit.foreign(KIT_DIR, 'pk_bell'))
        self.assertFalse(kit.foreign(KIT_DIR, 'pk_no_such_asset'))

    @unittest.skipUnless(shutil.which('node') and os.path.isdir(os.path.join(TOOLS, 'node_modules', '@gltf-transform')),
                         'Node + gltf-transform are needed to decode the generator file')
    def test_rebuild_is_byte_stable(self):
        tmp = tempfile.mkdtemp(prefix='staff-test-')
        cache = tempfile.mkdtemp(prefix='staff-cache-')
        old = os.environ.get('COZYKIT_CACHE')
        os.environ['COZYKIT_CACHE'] = cache
        try:
            staff.build(tmp, catalog=False, log=lambda *_: None)
            for rel in (os.path.join('Sunturn', 'SourceAssets', 'meshes', 'kit', staff.AID + '.glb'),
                        os.path.join('Sunturn', 'SourceAssets', 'meshes', 'kit', staff.AID + '.asset.json'),
                        staff.DATA_COPY):
                self.assertEqual(read(os.path.join(tmp, rel)), read(os.path.join(REPO, rel)), rel)
        finally:
            if old is None:
                os.environ.pop('COZYKIT_CACHE', None)
            else:
                os.environ['COZYKIT_CACHE'] = old
            shutil.rmtree(tmp, ignore_errors=True)
            shutil.rmtree(cache, ignore_errors=True)


class BodyPictureTests(unittest.TestCase):
    def test_picture_block(self):
        with open(BODY_JSON, encoding='utf-8') as f:
            pic = json.load(f)['picture']
        self.assertAlmostEqual(pic['scale'], 0.78)
        self.assertGreater(pic['lab_figure_scale'], 0.0)   # the lab's own figure (1 until the lab draws it at 0.78)
        for clip in ('Walk', 'Run', 'Sprint'):
            self.assertGreater(pic['clips'][clip]['ground_speed'], 0.0)
        self.assertLess(pic['clips']['Walk']['below'], pic['clips']['Run']['below'])
        self.assertAlmostEqual(pic['squash'], 0.92)
        self.assertEqual(pic['squash_steps'], 4)
        self.assertAlmostEqual(pic['stretch'], 1.06)
        for clip in ('Idle', 'Walk', 'Run', 'Sprint', 'Jump', 'DoubleJump', 'Fall', 'Land', 'Mantle', 'Strike'):
            row = pic['staff_carry'][clip]
            self.assertEqual(len(row), 4)
            self.assertTrue(0.0 <= row[3] <= 1.0)

    @unittest.skipUnless(os.path.exists(os.path.join(body.BODY_DIR, 'out', 'r3_e', 'r3_e_body.glb')), 'her body is not built')
    def test_ship_keeps_the_picture(self):
        tmp = tempfile.mkdtemp(prefix='body-ship-test-')
        try:
            dd = body.data_dir(tmp)
            os.makedirs(dd)
            with open(os.path.join(dd, 'body.json'), 'w', encoding='utf-8') as f:
                json.dump({'format': body.DATA_FORMAT, 'tag': 'old', 'picture': {'scale': 0.5}}, f)
            body.ship('r3_e', tmp, fbx=False, log=lambda *_: None)
            with open(os.path.join(dd, 'body.json'), encoding='utf-8') as f:
                wear = json.load(f)
            self.assertEqual(wear['tag'], 'r3_e')
            self.assertEqual(wear['picture'], {'scale': 0.5})
        finally:
            shutil.rmtree(tmp, ignore_errors=True)


if __name__ == '__main__':
    unittest.main(verbosity=2)
