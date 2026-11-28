"""Tests of the character studio's round-2 parts (pipeline/character: board, stage, pose, key, compare).

    cd pipeline && /opt/sunturn/venv/bin/python -m unittest tests.test_character_board -v

Three layers, so that a fresh checkout on any machine runs what it can:
  1. plain Python (PIL, numpy, scipy): the comparison sheet, the blind round's neutral folders, the
     section's reading, the silhouette difference, the command line. Always run.
  2. Blender in-process (bpy), no render and no model file: the section cut of a made-up figure, the
     hanging cord, the pose files. Skipped when bpy cannot be imported.
  3. a real generated rig (round 1's candidate h, decoded by Node): the stand-ins with and without a rig,
     the fingers, the pinch. Skipped when the model, Node or the decoder packages are missing.
No test of the default run renders a picture: the check renders are listed in the studio's report and were
looked at by eye. SUNTURN_CHARACTER_RENDER_TESTS=1 adds one draft-size smoke run of the board (about 3 minutes).
"""
import json
import math
import os
import shutil
import sys
import tempfile
import unittest

import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
PIPE = os.path.dirname(HERE)
REPO = os.path.dirname(PIPE)
sys.path.insert(0, PIPE)

from character import board, common, compare  # noqa: E402

try:
    import bpy  # noqa: F401
    from character import key, pose as posemod, stage  # noqa: E402
    HAVE_BPY = True
except Exception:                                    # pragma: no cover - a machine without Blender's module
    HAVE_BPY = False

SUBJECT = os.path.join(PIPE, '_explore', 'lale_round1', 'lale_r1_h')


def _can_decode():
    if not HAVE_BPY or not os.path.isfile(os.path.join(SUBJECT, 'rigged.glb')):
        return False
    if not shutil.which('node'):
        return False
    return os.path.isdir(os.path.join(common.TOOLS, 'node_modules', '@gltf-transform'))


HAVE_RIG = _can_decode()


# ---------------------------------------------------------------------------------------------
# helpers: a made-up board on disk, and section shapes
# ---------------------------------------------------------------------------------------------

def circle(cx, cy, r, n=96, ccw=True):
    t = np.linspace(0, 2 * math.pi, n + 1)
    if not ccw:
        t = t[::-1]
    return np.stack([cx + r * np.cos(t), cy + r * np.sin(t)], 1)


def segments(*loops):
    seg = [np.stack([lp[:-1], lp[1:]], 1) for lp in loops]
    seg = np.concatenate(seg)
    return {'seg': seg, 'normal': np.zeros((len(seg), 2)), 'w': np.ones((len(seg), 2)), 'z': 0.67}


def fake_board(root, cid, round2=True, with_night=True):
    """A folder that looks like a board's output, with tiny flat pictures."""
    out = os.path.join(root, cid)
    parts = os.path.join(out, 'parts')
    os.makedirs(parts)

    def jpg(name, size, col):
        Image.new('RGB', size, col).save(os.path.join(parts, name), quality=90)

    def sil(name, size):
        im = Image.new('RGBA', size, (0, 0, 0, 0))
        im.paste((0, 0, 0, 255), (size[0] // 3, 4, size[0] - 4, size[1]))
        im.save(os.path.join(parts, name))
    meta = {'id': cid, 'title': cid, 'turnaround': [], 'faces': [{'yaw': 40, 'file': 'face_040.jpg'}],
            'portrait': {'file': 'portrait.jpg'}, 'details': [{'key': 'eller', 'file': 'detail_eller.jpg'}, {'key': 'ense', 'file': 'detail_ense.jpg'}],
            'sil_standing': {'file': 'sil_standing.png'}, 'poses': [{'id': 'p3_kosu', 'sil': 'sil_pose_p3_kosu.png', 'file': 'pose_p3_kosu.jpg'}],
            'world': {}}
    for yaw in (0, 45, 90, 135, 180):
        jpg('turn_%03d.jpg' % yaw, (120, 400), (60 + yaw // 2, 60, 60))
        meta['turnaround'].append({'yaw': yaw, 'file': 'turn_%03d.jpg' % yaw, 'px_per_m': 200, 'ticks_px': {}})
    for n in ('face_040.jpg', 'portrait.jpg', 'detail_eller.jpg', 'detail_ense.jpg'):
        jpg(n, (200, 200), (120, 100, 90))
    sil('sil_standing.png', (60, 194))
    sil('sil_pose_p3_kosu.png', (110, 190))
    Image.new('RGB', (1920, 1080), (40, 30, 30)).save(os.path.join(out, 'key.jpg'), quality=90)
    meta['key'] = {'file': 'key.jpg'}
    if with_night:
        frame = Image.new('RGB', (1920, 1080), (20, 22, 30))
        for x in range(1920):                         # a horizontal ramp: a crop that was scaled would lose it
            frame.putpixel((x, 700), (x % 256, 0, 0))
        frame.save(os.path.join(parts, 'world_night_full.jpg'), quality=100, subsampling=0)
        meta['world']['night'] = {'full': 'world_night_full.jpg', 'crop': 'world_night_3x.jpg', 'figure_px_tall': 194.0,
                                  'crop_centre_px': [780.0, 660.0], 'standins': ['braid', 'scarf'] if round2 else []}
        jpg('world_night_3x.jpg', (300, 300), (30, 30, 40))
    if round2:
        meta['key'].update({'frame': 'round 2 cover (key.render_cover)', 'camera': {'lens_mm': 70, 'fstop': 2.8, 'height_m': 0.5},
                            'close': 'key_close.jpg', 'close_factor': 1.5, 'face_px_tall': 150, 'size': [1920, 1080],
                            'standins_built': ['scarf', 'watch']})
        jpg('key_close.jpg', (1920, 1080), (60, 40, 30))
        for h in ('noon', 'midwall'):
            jpg('world_%s_full.jpg' % h, (1920, 1080), (150, 150, 140))
            meta['world'][h] = {'full': 'world_%s_full.jpg' % h, 'figure_px_tall': 194.0, 'crop_centre_px': [780.0, 660.0],
                                'standins': ['braid', 'scarf'], 'wall_L': 0.5}
        tiles = []
        for s in ('r', 'l'):
            for p in ('spread', 'fist'):
                jpg('hand_%s_%s.jpg' % (s, p), (200, 200), (190, 150, 130))
                tiles.append({'hand': s, 'pose': p, 'file': 'hand_%s_%s.jpg' % (s, p)})
        meta['hands'] = {'tiles': tiles, 'sheet': 'detail_eller.jpg',
                         'numbers': {'r': {'gaps_open': 4, 'drag_mm': 0.4}, 'l': {'gaps_open': 3, 'drag_mm': 3.1}}}
        jpg('section_midthigh.jpg', (420, 360), (128, 128, 128))
        meta['section'] = {'file': 'section_midthigh.jpg', 'legs': 2, 'air_share_in_outline': 0.3, 'gate_two_legs_and_gap': True}
        sil('sil_standing_bare.png', (56, 194))
        meta['sil_standing'].update({'bare': 'sil_standing_bare.png', 'added_px': 300, 'behind_px': 12})
    with open(os.path.join(parts, 'parts.json'), 'w', encoding='utf-8') as f:
        json.dump(meta, f)
    return out


# ---------------------------------------------------------------------------------------------
# 1. plain Python
# ---------------------------------------------------------------------------------------------

class TestCommandLine(unittest.TestCase):
    PC = ['_explore/lale_round2/lale_r2_h1', '--id', 'lale_r2_h1', '--title', 'lale_r2_h1 — Sade, sözle', '--idea', 'the idea',
          '--standins', 'scarf,braid,lighter,pole']

    def test_the_pc_helpers_command_line_still_parses(self):
        a = board.parse_args(self.PC)
        self.assertEqual(a.id, 'lale_r2_h1')
        self.assertEqual(a.out, None)                 # the board then writes to previews/character/<id>/
        self.assertEqual(a.height, 1.66)

    def test_round2_defaults(self):
        a = board.parse_args(self.PC)
        self.assertEqual(a.standins.split(','), ['scarf', 'braid', 'lighter', 'pole', 'watch'])   # the cover gets the fob watch
        self.assertEqual(a.world_standins, 'scarf,braid')                                           # both shapes in every game frame
        self.assertEqual(a.hours.split(','), ['night', 'morning', 'noon', 'midwall'])
        self.assertFalse(a.old_key)
        for part in ('turn', 'face', 'detail', 'palette', 'weights', 'pose', 'sil', 'world', 'key', 'peers'):
            self.assertIn(part, a.only.split(','))

    def test_no_old_option_was_renamed_or_removed(self):
        opts = {s for act in board.build_parser()._actions for s in act.option_strings}
        for o in ('--id', '--rig', '--no-rig', '--height', '--title', '--idea', '--out', '--front-yaw', '--poses', '--draft',
                  '--standins', '--hours', '--only', '--compose-only'):
            self.assertIn(o, opts)

    def test_the_input_gates_command_line(self):
        # lale_round2.json, step gate_before_credits: no --standins there, and the night frame must still carry both shapes
        a = board.parse_args(['corrected.glb', '--id', 'x_src', '--no-rig', '--only', 'turn,face,world,sil', '--hours', 'night,noon'])
        self.assertEqual(a.world_standins, 'scarf,braid')
        self.assertTrue(a.no_rig)

    def test_standins_can_be_switched_off(self):
        self.assertEqual(board.parse_args(['x', '--id', 'x', '--standins', '']).standins, '')
        self.assertEqual(board.parse_args(['x', '--id', 'x', '--standins', 'scarf,nowatch']).standins, 'scarf')

    def test_quality_tables_agree(self):
        self.assertEqual(set(board.Q_FINAL), set(board.Q_DRAFT))
        for h in board.HOURS:
            self.assertIn(h, board.Q_FINAL['world_spp'])
            self.assertIn(h, board.Q_DRAFT['world_spp'])
        self.assertEqual(board.Q_FINAL['world_px'], (1920, 1080))            # the gate frame is 1:1, never scaled
        self.assertEqual(board._scaled(board.Q_FINAL, 1.5)['world_px'], (1920, 1080))
        self.assertEqual(board._scaled(board.Q_FINAL, 1.5)['hand_px'], (720, 720))


class TestSilhouetteDifference(unittest.TestCase):
    def test_a_loop_behind_the_nape_is_counted(self):
        d = tempfile.mkdtemp()
        try:
            a = Image.new('RGBA', (60, 194), (0, 0, 0, 0))
            a.paste((0, 0, 0, 255), (20, 0, 60, 194))
            b = Image.new('RGBA', (70, 194), (0, 0, 0, 0))                 # 10 px wider at the back (the left)
            b.paste((0, 0, 0, 255), (30, 0, 70, 194))
            b.paste((0, 0, 0, 255), (18, 20, 30, 50))                      # the loop: 12 px behind, 30 rows
            pa, pb = os.path.join(d, 'a.png'), os.path.join(d, 'b.png')
            a.save(pa)
            b.save(pb)
            r = board.sil_difference(pa, pb)
            self.assertEqual(r['added_px'], 12 * 30)
            self.assertEqual(r['behind_px'], 12)
            self.assertEqual(board.sil_difference(pa, pa)['added_px'], 0)
        finally:
            shutil.rmtree(d)


@unittest.skipUnless(HAVE_BPY, 'the section reader joins lines with the stage module (bpy)')
class TestSectionReading(unittest.TestCase):
    def test_one_welded_mass(self):
        r = board.section_numbers(segments(circle(0, 0, 0.18)))
        self.assertEqual(r['legs'], 1)
        self.assertFalse(r['gate_two_legs_and_gap'])
        self.assertIn('one welded mass', r['verdict_en'])
        self.assertAlmostEqual(r['solid_cm2'], math.pi * 18 ** 2, delta=25)

    def test_two_legs_and_a_separate_shell_pass(self):
        shell_out, shell_in = circle(0, 0, 0.20), circle(0, 0, 0.19, ccw=False)
        legs = [circle(-0.09, 0.0, 0.07), circle(0.09, 0.0, 0.07)]
        r = board.section_numbers(segments(shell_out, shell_in, *legs))
        self.assertEqual(r['legs'], 2)
        self.assertTrue(r['gate_two_legs_and_gap'])
        self.assertEqual(len(r['air_behind_legs_cm']), 2)
        for g in r['air_behind_legs_cm']:
            self.assertGreater(g, 5.0)                 # about 19 - sqrt(...) - 7 cm of air behind each leg
        self.assertGreater(r['air_share_in_outline'], 0.3)

    def test_two_legs_without_a_coat(self):
        r = board.section_numbers(segments(circle(-0.09, 0, 0.07), circle(0.09, 0, 0.07)))
        self.assertEqual(r['legs'], 2)
        self.assertFalse(r['gate_two_legs_and_gap'])
        self.assertIn('no coat', r['verdict_en'])

    def test_legs_welded_to_the_coat_do_not_pass(self):
        # a shell whose inside is joined to both legs by solid bridges: one surface, two thick cores
        t = np.linspace(0, 2 * math.pi, 241)
        outer = np.stack([0.20 * np.cos(t), 0.20 * np.sin(t)], 1)
        inner = circle(0, 0, 0.19, ccw=False)
        bridge_l = np.array([[-0.19, -0.02], [-0.16, -0.02], [-0.16, 0.02], [-0.19, 0.02], [-0.19, -0.02]])
        bridge_r = bridge_l * np.array([-1, 1])
        r = board.section_numbers(segments(outer, inner, circle(-0.09, 0, 0.07), circle(0.09, 0, 0.07), bridge_l, bridge_r[::-1]))
        self.assertEqual(r['legs'], 2)
        self.assertGreaterEqual(r['cloth_outside_legs_cm2'], 15.0)

    def test_two_lobes_joined_by_a_band_of_coat(self):
        # what a round-2 text model gave: two legs, the coat's back a thick band between them, one surface
        dumbbell = np.array([[-0.17, -0.07], [-0.03, -0.07], [-0.03, 0.03], [0.03, 0.03], [0.03, -0.07], [0.17, -0.07],
                             [0.17, 0.07], [-0.17, 0.07], [-0.17, -0.07]])
        r = board.section_numbers(segments(dumbbell))
        self.assertEqual(r['legs'], 2)
        self.assertGreater(r['cores_found_after_mm'], 12)
        self.assertFalse(r['gate_two_legs_and_gap'])
        self.assertIn('welded', r['verdict_en'])
        self.assertEqual(r['air_behind_legs_cm'], [None, None])            # nothing but the outside behind the legs

    def test_nothing_to_read(self):
        r = board.section_numbers({'seg': np.zeros((0, 2, 2)), 'normal': np.zeros((0, 2)), 'w': np.zeros((0, 2)), 'z': 0.6})
        self.assertFalse(r['gate_two_legs_and_gap'])

    def test_the_drawing_is_written(self):
        d = tempfile.mkdtemp()
        try:
            S = segments(circle(0, 0, 0.20), circle(0, 0, 0.19, ccw=False), circle(-0.09, 0, 0.07), circle(0.09, 0, 0.07))
            rec = board.section_numbers(S)
            p = board.draw_section(S, rec, os.path.join(d, 's.jpg'))
            with Image.open(p) as im:
                self.assertEqual(im.height, 360)
                a = np.asarray(im.convert('RGB')).astype(int)
            pale = (np.abs(a - np.array([170, 164, 154])).sum(2) < 30).mean()       # the solid: two legs and a thin shell
            self.assertTrue(0.03 < pale < 0.5, pale)
        finally:
            shutil.rmtree(d)


class TestComparison(unittest.TestCase):
    def setUp(self):
        self.root = tempfile.mkdtemp()
        fake_board(self.root, 'm_r2', round2=True)
        fake_board(self.root, 'm_r1', round2=False)

    def tearDown(self):
        shutil.rmtree(self.root)

    def test_missing_ids_are_skipped_and_named(self):
        have, metas, missing = compare.split_ids(['m_r2', 'no_such', 'm_r1'], self.root)
        self.assertEqual(have, ['m_r2', 'm_r1'])
        self.assertEqual(missing, ['no_such'])
        out = os.path.join(self.root, 'sheet.jpg')
        res = compare.build(['m_r2', 'no_such', 'm_r1'], out, root=self.root, row_keys=compare.SHEETS['faces'])
        self.assertEqual(res[0], out)
        self.assertEqual(len(res), 2)                 # (path, size): as round 1's callers got it
        self.assertTrue(os.path.isfile(out))

    def test_both_round2_sheets_take_the_new_parts(self):
        for sheet in ('faces', 'costume'):
            rows = compare.SHEETS[sheet]
            out = os.path.join(self.root, sheet + '.jpg')
            path, size = compare.build(['m_r2', 'm_r1'], out, root=self.root, row_keys=rows)
            self.assertGreater(size[1], 1500)
        self.assertIn('night1', compare.SHEETS['faces'])
        self.assertIn('key', compare.SHEETS['faces'])
        self.assertIn('keyface', compare.SHEETS['faces'])
        for r in ('hands', 'section', 'weights', 'night1', 'midwall1'):
            self.assertIn(r, compare.SHEETS['costume'])

    def test_the_gate_frame_is_cut_not_scaled(self):
        m = compare._meta('m_r2', self.root)
        cut = compare.one_to_one(self.root, 'm_r2', m, 'night', 520, 300)
        self.assertEqual(cut.size, (520, 300))
        with Image.open(os.path.join(self.root, 'm_r2', 'parts', 'world_night_full.jpg')) as im:
            src = im.copy()
        x0 = int(round(780 - 520 / 2 + 20))
        y0 = int(round(660 - 300 * 0.60))
        self.assertTrue(np.array_equal(np.asarray(cut), np.asarray(src.crop((x0, y0, x0 + 520, y0 + 300)))))

    def test_unknown_row_is_refused(self):
        with self.assertRaises(SystemExit):
            compare.build(['m_r2'], os.path.join(self.root, 'x.jpg'), root=self.root, row_keys=['key', 'nonsense'])

    def test_no_board_at_all(self):
        with self.assertRaises(SystemExit):
            compare.build(['no_such'], os.path.join(self.root, 'x.jpg'), root=self.root)

    def test_gate_sheet_of_one_model(self):
        p = board.gate_sheet(os.path.join(self.root, 'm_r2'), {'id': 'm_r2'})
        self.assertTrue(p and os.path.isfile(p))

    def test_command_line(self):
        out = os.path.join(self.root, 'cli.jpg')
        self.assertEqual(compare.main(['m_r2', 'm_r1', '--sheet', 'faces', '--root', self.root, '--out', out]), 0)
        self.assertTrue(os.path.isfile(out))


class TestCoverCaption(unittest.TestCase):
    """The board's layout file carries round 1's caption under the key image; the board rewrites that one
    line for round 2's cover, and only when the cover really is where the layout puts it."""

    def _board(self, d, key_at_its_place=True):
        from character import compose
        key = Image.effect_noise((1920, 1080), 40).convert('RGB')
        key.save(os.path.join(d, 'key.jpg'), quality=95)
        b = Image.new('RGB', (compose.W, compose.H), compose.BG)
        kw = int(720 * 16 / 9)
        with Image.open(os.path.join(d, 'key.jpg')) as im:
            small = im.resize((kw, 720), Image.LANCZOS)
        b.paste(small, (compose.W - compose.M - kw if key_at_its_place else 100, 236))
        b.save(os.path.join(d, 'board.jpg'), quality=95)
        return compose, kw

    def test_the_line_is_rewritten_when_the_cover_is_in_place(self):
        d = tempfile.mkdtemp()
        try:
            compose, kw = self._board(d)
            meta = {'key': {'camera': {'lens_mm': 70, 'fstop': 2.8, 'height_m': 0.5}, 'standins_built': ['scarf', 'braid', 'watch']}}
            note = board.cover_caption(d, meta)
            self.assertIn('rewritten', note)
            with Image.open(os.path.join(d, 'board.jpg')) as im:
                a = np.asarray(im.convert('RGB')).astype(int)
            x0 = compose.W - compose.M - kw
            strip = a[236 + 720 + 8:236 + 720 + 68, x0:x0 + 900]
            self.assertGreater((np.abs(strip - np.array(compose.BG)).sum(2) > 120).sum(), 500)      # there is text there now
            self.assertTrue(os.path.isfile(os.path.join(d, 'board_1920.jpg')))
        finally:
            shutil.rmtree(d)

    def test_nothing_is_touched_when_the_layout_is_not_the_known_one(self):
        d = tempfile.mkdtemp()
        try:
            self._board(d, key_at_its_place=False)
            with open(os.path.join(d, 'board.jpg'), 'rb') as f:
                before = f.read()
            note = board.cover_caption(d, {'key': {'camera': {'lens_mm': 70, 'fstop': 2.8, 'height_m': 0.5}}})
            self.assertIn('still describes round 1', note)
            with open(os.path.join(d, 'board.jpg'), 'rb') as f:
                self.assertEqual(f.read(), before)
        finally:
            shutil.rmtree(d)

    def test_a_round1_key_frame_keeps_its_caption(self):
        self.assertIsNone(board.cover_caption(tempfile.gettempdir(), {'key': {'file': 'key.jpg', 'standins': ['scarf']}}))


class TestBlindPack(unittest.TestCase):
    def setUp(self):
        self.root = tempfile.mkdtemp()
        self.dest = os.path.join(tempfile.mkdtemp(), 'pack')
        fake_board(self.root, 'm_one', round2=True)
        fake_board(self.root, 'm_two', round2=True)
        fake_board(self.root, 'm_old', round2=False)

    def tearDown(self):
        shutil.rmtree(self.root)
        shutil.rmtree(os.path.dirname(self.dest))

    def test_folders_are_neutral_and_complete(self):
        key = compare.blind_pack(['m_one', 'm_two', 'nope'], self.dest, root=self.root)
        self.assertEqual(key['without_a_board'], ['nope'])
        self.assertEqual(sorted(v['id'] for v in key['models'].values()), ['m_one', 'm_two'])
        names = sorted(os.listdir(self.dest))
        self.assertEqual(len(names), 2)                                   # the key is not inside
        self.assertFalse(os.path.commonpath([self.dest, key['key_file']]) == self.dest)
        self.assertTrue(os.path.isfile(key['key_file']))
        for code in names:
            self.assertNotIn('m_', code)
            for w in compare.TELLING:
                self.assertNotIn(w, code)
            files = sorted(os.listdir(os.path.join(self.dest, code)))
            self.assertEqual(files, ['F1.jpg', 'F2.jpg', 'P1.jpg', 'P2.jpg', 'P3.jpg', 'P4.jpg', 'P5.jpg', 'P6.jpg', 'P7.jpg'])
            with Image.open(os.path.join(self.dest, code, 'P1.jpg')) as im:
                self.assertEqual(im.size, (1280, 720))                     # the gate frame: a 1:1 window, cut
                a = np.asarray(im).astype(int)
            x0, y0 = int(round(780 - 0.41 * 1280)), int(round(660 - 0.62 * 720))
            ramp = a[700 - y0, :, 0]                                       # the source row whose red is x % 256
            want = (np.arange(x0, x0 + 1280) % 256)
            diff = np.abs(ramp - want)
            self.assertLess(np.median(np.minimum(diff, 256 - diff)), 12)   # pixel for pixel (JPEG noise only): it was not scaled
            self.assertTrue(key['models'][code]['gate_frame_ok'])
            self.assertIn('not scaled', key['models'][code]['pictures']['P1'])
            with Image.open(os.path.join(self.dest, code, 'P4.jpg')) as im:
                self.assertEqual(max(im.size), 1536)

    def test_full_frames_for_a_person_at_a_screen(self):
        key = compare.blind_pack(['m_one'], self.dest, root=self.root, window=None)
        code = list(key['models'])[0]
        with Image.open(os.path.join(self.dest, code, 'P1.jpg')) as im:
            self.assertEqual(im.size, (1920, 1080))

    def test_a_round1_board_is_flagged_as_having_no_gate_frame(self):
        key = compare.blind_pack(['m_old'], self.dest, root=self.root)
        rec = list(key['models'].values())[0]
        self.assertFalse(rec['gate_frame_ok'])                            # its night frame has no stand-ins
        self.assertEqual(sorted(rec['missing']), ['P2', 'P3'])

    def test_a_telling_folder_is_refused(self):
        for bad in (os.path.join(os.path.dirname(self.dest), 'lale_pack'), os.path.join(common.PREVIEWS, '_blind'),
                    os.path.join(os.path.dirname(self.dest), 'Sunturn', 'x')):
            with self.assertRaises(SystemExit):
                compare.blind_pack(['m_one'], bad, root=self.root)

    def test_the_key_cannot_be_put_inside(self):
        with self.assertRaises(SystemExit):
            compare.blind_pack(['m_one'], self.dest, root=self.root, key_path=os.path.join(self.dest, 'KEY.json'))

    def test_fillers_are_fixed_and_have_answers(self):
        f1, f2, ans = compare.filler_cards()
        g1, g2, ans2 = compare.filler_cards()
        self.assertEqual(ans, ans2)
        self.assertTrue(np.array_equal(np.asarray(f1), np.asarray(g1)))
        self.assertEqual(sum(ans['F1'].values()), 23)
        self.assertGreater(ans['F1']['triangle'], 2)
        self.assertEqual(ans['F2']['most_frequent'], 'ochre')

    def test_command_line(self):
        self.assertEqual(compare.main(['m_one', '--root', self.root, '--blind-pack', self.dest]), 0)
        self.assertEqual(len(os.listdir(self.dest)), 1)


class TestPoseFiles(unittest.TestCase):
    def setUp(self):
        self.files = {}
        for n in sorted(os.listdir(common.POSES_DIR)):
            if n.endswith('.json'):
                with open(os.path.join(common.POSES_DIR, n), encoding='utf-8') as f:
                    self.files[n] = json.load(f)

    def test_every_file_is_a_pose(self):
        for n, p in self.files.items():
            self.assertEqual(p.get('format'), 'sunturn-pose/1', n)
            self.assertTrue(n.startswith(p['id']), n)
            self.assertIn(p.get('use', 'strip'), ('strip', 'cover', 'hand'), n)

    def test_the_strip_is_still_round_1s_nine(self):
        strip = [p['id'] for p in self.files.values() if p.get('use', 'strip') == 'strip']
        self.assertEqual(len(strip), 9)
        self.assertEqual(sorted(strip)[0], 'p1_durus')

    def test_round_1s_kneel_is_untouched(self):
        # the tortoise's own board (pipeline/_explore/lokum) poses her with this file
        p = self.files['p8_diz_cokme.json']
        self.assertNotIn('use', p)
        self.assertEqual(p['props'], [{'kind': 'match', 'hand': 'hand_r'}])
        self.assertEqual(p['set'][0]['kind'], 'tortoise')
        self.assertEqual(p['pelvis']['offset'], [0, 0.02, -0.37])

    def test_the_cover_pose(self):
        p = self.files['k1_kapak.json']
        self.assertEqual(p['use'], 'cover')
        c = p['cover']
        self.assertEqual((c['match_hand'], c['cup_hand']), ('hand_r', 'hand_l'))          # LALE.md: the right hand holds the match
        self.assertLess(np.linalg.norm(c['cup_offset']), 0.12)                              # a hand's width from the flame
        look = p['look'][-1]['target']
        self.assertLess(look[0], 0)                                                         # the face turns to her right: to the camera
        self.assertLess(look[2], 0)                                                         # and down, to the flame

    def test_the_hand_poses_use_the_json_routes_numbers(self):
        self.assertEqual(self.files['h1_el_acik.json']['fingers']['both']['spread'], [-12, -4, 4, 12])
        self.assertEqual(self.files['h1_el_acik.json']['fingers']['both']['thumb']['spread'], 25)
        self.assertEqual(self.files['h2_el_yumruk.json']['use'], 'hand')


class TestPortability(unittest.TestCase):
    """Everything must run on Windows from a fresh checkout: no /tmp or /opt literal in code that runs."""

    def test_no_unix_only_paths_in_the_studio_files(self):
        import re
        for n in ('board.py', 'stage.py', 'pose.py', 'key.py', 'compare.py'):
            with open(os.path.join(PIPE, 'character', n), encoding='utf-8') as f:
                src = f.read()
            code = re.sub(r'"""[\s\S]*?"""', '', src)                    # docstrings may show the Linux command line
            for line in code.splitlines():
                bare = line.split('#', 1)[0]
                self.assertNotRegex(bare, r"""['"]/(tmp|opt|usr|home)/""", '%s: %s' % (n, line.strip()))

    def test_no_generator_facing_name_in_the_blind_files(self):
        for name, rel, _ in compare.BLIND_FILES:
            self.assertRegex(name, r'^P[1-7]$')

    def test_fonts_come_from_the_repository(self):
        self.assertTrue(common.font_path('serif').replace(os.sep, '/').endswith('pipeline/ui/fonts/ui.ttf'))


# ---------------------------------------------------------------------------------------------
# 2. Blender in-process, no model file, no render
# ---------------------------------------------------------------------------------------------

@unittest.skipUnless(HAVE_BPY, 'bpy is not importable here')
class TestStageGeometry(unittest.TestCase):
    def test_a_cord_hangs_free_then_rests(self):
        s = np.linspace(0, 0.25, 51)
        free = stage.hang_profile(s, np.zeros_like(s))
        self.assertTrue(np.allclose(free, 0.0))                           # nothing behind it: straight down
        g = np.where((s > 0.10) & (s < 0.14), 0.06, 0.0)                   # a collar that sticks out 6 cm
        c = stage.hang_profile(s, g)
        self.assertTrue((c >= g - 1e-9).all())                             # never inside what is behind it
        self.assertTrue((np.diff(c) >= -1e-9).all())                       # it does not swing back in under the collar
        self.assertAlmostEqual(c[-1], 0.06, places=6)
        self.assertLess(c[10], 0.06)                                       # taut from the tie to the collar, not a step

    def test_taut_band_rests_on_what_sticks_out(self):
        x = np.arange(11, dtype=float)
        y = np.zeros(11)
        y[3] = -1.0
        y[8] = -1.0                                                        # two points that stick out forward (-y)
        t = stage._hull_over(x, y, upper=False)
        self.assertTrue((t <= y + 1e-9).all())
        self.assertAlmostEqual(t[5], -1.0)                                 # bridges between them

    def test_section_of_a_made_up_figure(self):
        # a coat tube with two leg tubes inside, cut at mid height
        stage.reset()
        import bmesh

        def tube(name, r, x):
            me = bpy.data.meshes.new(name)
            bm = bmesh.new()
            bmesh.ops.create_cone(bm, cap_ends=False, segments=48, radius1=r, radius2=r, depth=1.0)
            bmesh.ops.translate(bm, verts=bm.verts, vec=(x, 0, 0.5))
            bm.to_mesh(me)
            bm.free()
            o = bpy.data.objects.new(name, me)
            bpy.context.scene.collection.objects.link(o)
            return o
        F = stage.Figure()
        F.turn = stage.empty('t')
        F.meshes = [tube('coat', 0.20, 0.0), tube('leg_l', 0.07, 0.09), tube('leg_r', 0.07, -0.09)]
        F.height = 1.0
        bpy.context.view_layer.update()
        S = stage.horizontal_section(F, 0.5)
        loops = [c for c in stage.section_loops(S['seg']) if c['closed']]
        self.assertEqual(len(loops), 3)
        self.assertAlmostEqual(loops[0]['area_cm2'], math.pi * 20 ** 2, delta=15)
        self.assertTrue(stage.point_in_loop((0.09, 0.0), loops[0]['pts']))
        self.assertFalse(stage.point_in_loop((0.5, 0.0), loops[0]['pts']))
        self.assertIsNone(stage.bone_weights(F, stage.LEG_BONES))          # no rig: no weights, and the section still draws

    def test_pose_sheets(self):
        self.assertEqual(len(posemod.load_all()), 9)                       # the strip
        self.assertEqual([p['id'] for p in posemod.load_all(use='hand')], ['h1_el_acik', 'h2_el_yumruk'])
        self.assertEqual(posemod.find(key.COVER_POSE)['use'], 'cover')
        self.assertEqual(posemod.find(key.KEY_POSE)['id'], 'p8_diz_cokme')
        self.assertIsNone(posemod.find('no_such_pose'))
        d = tempfile.mkdtemp()                                             # a caller's own --poses folder: the package is the fallback
        try:
            self.assertEqual(posemod.find(key.COVER_POSE, d)['id'], 'k1_kapak')
        finally:
            shutil.rmtree(d)

    def test_round_1s_frame_and_standins_are_kept(self):
        self.assertIs(key.render_key, key.render_key_r1)
        for fn in ('standin_scarf_ring_r1', 'standin_braid_ring_r1', 'standin_scarf_band', 'standin_braid_loop', 'standin_fob_watch',
                   'standin_lighter', 'standin_pole_on_ground'):
            self.assertTrue(callable(getattr(stage, fn)), fn)


# ---------------------------------------------------------------------------------------------
# 3. a real generated rig
# ---------------------------------------------------------------------------------------------

@unittest.skipUnless(HAVE_RIG, 'needs bpy, Node, the decoder packages and pipeline/_explore/lale_round1/lale_r1_h')
class TestOnARealRig(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        stage.reset()
        glb, rig = common.resolve_subject(SUBJECT)
        cls.F = stage.load_figure(glb or rig, rig, 1.66)
        posemod.prepare(cls.F)

    def setUp(self):
        posemod.unpose(self.F)
        stage.set_yaw(self.F, 0)

    def _pts(self, objs):
        return stage.world_points([o for o in objs if o.type == 'MESH'])

    def test_palms_and_fingers_are_found_on_both_hands(self):
        for side, sign in (('l', -1.0), ('r', 1.0)):
            w, f, u, n = posemod.hand_axes(self.F, side)
            for a, b in ((f, u), (f, n), (u, n)):
                self.assertAlmostEqual(a.dot(b), 0.0, places=4)
            self.assertGreater(n.x * sign, 0.2)                            # in an A-pose both palms face the body

    def test_the_fan_opens_and_the_fist_closes(self):
        F = self.F

        def tip_span(side):
            return float(np.linalg.norm(posemod.fingertip(F, 'index', side) - posemod.fingertip(F, 'pinky', side)))

        def tip_to_wrist(side):
            return float(np.linalg.norm(posemod.fingertip(F, 'middle', side) - posemod.head_world(F, 'hand_' + side)))
        rest = {s: (tip_span(s), tip_to_wrist(s)) for s in 'lr'}
        posemod.apply(F, posemod.find('h1_el_acik'), [])
        for s in 'lr':
            self.assertGreater(tip_span(s), rest[s][0] + 0.015)            # the fan is wider at the tips
        posemod.apply(F, posemod.find('h2_el_yumruk'), [])
        for s in 'lr':
            self.assertLess(tip_to_wrist(s), rest[s][1] - 0.04)            # the fist brings the fingertips home

    def test_a_hand_can_be_turned_to_face_a_direction(self):
        from mathutils import Vector
        F = self.F
        posemod.orient_hand(F, 'hand_r', palm=(0, 0, -1), fingers=(0, -1, 0))
        w, f, u, n = posemod.hand_axes(F, 'r')
        self.assertGreater(f.dot(Vector((0, -1, 0))), 0.99)
        self.assertGreater(n.dot(Vector((0, 0, -1))), 0.99)

    def test_thumb_and_forefinger_close_on_a_match(self):
        F = self.F
        p = posemod.find(key.COVER_POSE)
        posemod.apply(F, p, [])
        gap = key.pinch(F, p, 'hand_r')
        self.assertIsNotNone(gap)
        self.assertLess(gap, 0.03)
        objs, flame, pinch_pt = key.match_in_fingers(F, 'hand_r')
        self.assertGreater(flame.z - pinch_pt.z, 0.04)                     # the flame stands above the fingers
        self.assertTrue(any(o.name.startswith('match_flame') for o in objs))
        for o in objs:
            bpy.data.objects.remove(o, do_unlink=True)

    def test_the_scarf_is_a_narrow_band_and_not_a_ring(self):
        F = self.F
        objs = stage.standin_scarf_band(F)
        self.assertEqual(len(objs), 1)
        co = self._pts(objs)
        rec = F.__dict__['_scarf']
        self.assertAlmostEqual(rec['length_mm'], 180.0, delta=6.0)
        self.assertEqual(rec['colour'], '#922B2F')
        self.assertLess(np.ptp(co[:, 0]), 0.19)                            # it does not go round the neck
        neck_y = float(F.rest['neck_01'][1])
        self.assertTrue((co[:, 1] < neck_y).all())                         # every part of it is in front of the neck's axis
        self.assertLess(np.ptp(co[:, 2]), 0.08)                            # narrow
        clav = float(F.rest['clavicle_l'][2])
        self.assertAlmostEqual(float(co[:, 2].mean()), clav, delta=0.03)   # low, at the collarbones
        for o in objs:
            bpy.data.objects.remove(o, do_unlink=True)

    def test_the_braid_loop_hangs_from_the_nape(self):
        F = self.F
        objs = stage.standin_braid_loop(F)
        co = self._pts(objs)
        head = F.rest['head']
        self.assertTrue((co[:, 1] > head[1]).all())                        # all of it is behind the head joint
        self.assertAlmostEqual(float(np.ptp(co[:, 2])), 0.25, delta=0.06)  # 0.25 m from the tie to the fold
        self.assertGreater(float(co[:, 2].max()), head[2])                 # the tie is on the skull, above the joint
        self.assertLess(float(co[:, 2].min()), F.rest['neck_01'][2])       # and it reaches below the collar
        self.assertLess(np.ptp(co[:, 0]), 0.06)                            # one braid's width seen from behind
        for o in objs:
            bpy.data.objects.remove(o, do_unlink=True)

    def test_the_watch_is_on_her_left_lapel(self):
        F = self.F
        objs = stage.standin_fob_watch(F)
        co = self._pts(objs)
        self.assertGreater(float(co[:, 0].mean()), 0.04)                   # her left is +X
        self.assertLess(float(co[:, 2].max()), F.rest['clavicle_l'][2])
        self.assertGreater(float(co[:, 2].min()), F.rest['spine_05'][2] - 0.02)
        for o in objs:
            bpy.data.objects.remove(o, do_unlink=True)

    def test_standins_follow_a_pose(self):
        F = self.F
        posemod.apply(F, posemod.find(key.COVER_POSE), [])
        objs = stage.standins(F, ('scarf', 'braid', 'watch'), where='test')
        names = {o.name.split('.')[0] for o in objs}
        self.assertIn('standin_scarf_band', names)
        self.assertIn('standin_braid_loop', names)
        co = self._pts([o for o in objs if o.name.startswith('standin_scarf')])
        self.assertLess(float(co[:, 2].mean()), 1.0)                       # she kneels: the band came down with her chest
        for o in objs:
            bpy.data.objects.remove(o, do_unlink=True)

    def test_her_materials_give_off_no_light(self):
        self.assertEqual(stage.figure_no_self_light(self.F), 0)

    def test_section_of_the_real_coat(self):
        F = self.F
        z = float((F.rest['thigh_l'][2] + F.rest['calf_l'][2]) / 2)
        S = stage.horizontal_section(F, z, stage.bone_weights(F, stage.LEG_BONES))
        r = board.section_numbers(S)
        self.assertGreater(r['solid_cm2'], 300)
        self.assertIn(r['legs'], (1, 2))
        self.assertIn('verdict_tr', r)


@unittest.skipUnless(HAVE_RIG, 'needs bpy, Node, the decoder packages and pipeline/_explore/lale_round1/lale_r1_h')
class TestWithoutARig(unittest.TestCase):
    """The input gate of lale_round2.json boards a figure with --no-rig: the two shapes must still be built."""

    def test_both_shapes_on_a_figure_without_a_rig(self):
        stage.reset()
        glb, rig = common.resolve_subject(SUBJECT)
        F = stage.load_figure(glb or rig, None, 1.66)
        self.assertIsNone(F.arm)
        objs = stage.standins(F, ('scarf', 'braid'))
        names = sorted({o.name.split('.')[0] for o in objs})
        self.assertEqual(names, ['standin_braid_loop', 'standin_braid_wick', 'standin_scarf_band'])
        self.assertEqual(F.__dict__['_scarf']['from'], 'proportion')
        co = stage.world_points([o for o in objs if o.name.startswith('standin_braid_loop')])
        self.assertGreater(float(co[:, 1].min()), -0.02)                   # behind her
        self.assertTrue(1.2 < float(co[:, 2].min()) < 1.4)


@unittest.skipUnless(HAVE_RIG and os.environ.get('SUNTURN_CHARACTER_RENDER_TESTS') == '1',
                     'renders (about 3 minutes on 2 CPU threads): set SUNTURN_CHARACTER_RENDER_TESTS=1 to run')
class TestBoardSmoke(unittest.TestCase):
    """The board's own code paths, at draft size: the hands, the section, the silhouettes with and without her
    two shapes, the whole pose strip with the stand-ins built and cleared nine times. Not part of the default
    run: the machine is shared."""

    def test_draft_board_of_the_cheap_parts(self):
        d = tempfile.mkdtemp()
        try:
            rc = board.main([SUBJECT, '--id', 'smoke', '--out', os.path.join(d, 'smoke'), '--draft', '--only', 'detail,weights,pose,sil',
                             '--standins', 'scarf,braid,lighter,pole'])
            self.assertEqual(rc, 0)
            with open(os.path.join(d, 'smoke', 'parts', 'parts.json'), encoding='utf-8') as f:
                m = json.load(f)
            self.assertEqual(len(m['poses']), 9)
            for p in m['poses']:
                self.assertEqual(p['standins'], ['braid', 'scarf'], p['id'])
            self.assertEqual([t['pose'] for t in m['hands']['tiles']], ['spread', 'spread', 'fist', 'fist'])
            self.assertIn('gaps_open', m['hands']['numbers']['r'])
            self.assertIn('verdict_tr', m['section'])
            self.assertGreater(m['sil_standing']['behind_px'], 4)
            for n in ('board.jpg', 'gates.jpg', os.path.join('parts', 'section_midthigh.jpg'), os.path.join('parts', 'sil_standing_bare.png')):
                self.assertTrue(os.path.isfile(os.path.join(d, 'smoke', n)), n)
        finally:
            shutil.rmtree(d, ignore_errors=True)


if __name__ == '__main__':
    unittest.main()
