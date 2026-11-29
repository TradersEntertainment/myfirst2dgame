"""cozykit tests (unittest, no rendering, < 60 s).

    /opt/sunturn/venv/bin/python pipeline/tests/test_cozykit.py

Covers: GLB reader / writer, validator rules on synthetic files, the mutation self-test for every
shipped profile, profiles, sidecar -> assets.schema.json, the catalogue fragment and the
text-preserving merge (on copies in /tmp), the registry, the calibration set, the shipped cmn
files, byte stability (two assets built in two separate processes with separate texture caches
must give identical .glb and sidecar bytes, equal to the files in the repository), and the
ingest path on a real Tripo file when Node + gltf-transform are installed.
"""
import hashlib
import io
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
PIPELINE = os.path.dirname(HERE)
REPO = os.path.dirname(PIPELINE)
sys.path.insert(0, PIPELINE)

from cozykit import catalog, glb, profile, selftest, sidecar, validate, vocab  # noqa: E402

PY = sys.executable
MESHES = os.path.join(REPO, 'Sunturn', 'SourceAssets', 'meshes')
GAME_CATALOG = os.path.join(REPO, 'Sunturn', 'Content', 'Sunturn', 'Data', 'assets.json')
TRIPO_CAT = os.path.join(PIPELINE, '_explore', 'tripo_test', 'test_cat_loaf', 'text.glb')
TOOLS = os.environ.get('SUNTURN_TRIPO_TOOLS', '/tmp/sunturn-tripo-tools')


def sha1(path):
    with open(path, 'rb') as f:
        return hashlib.sha1(f.read()).hexdigest()


def probe_files(tmp, prof='storybook', mutate=None, sc_edit=None):
    p = selftest.Probe(profile.get(prof))
    if mutate:
        mutate(p)
    data = p.build()
    d = os.path.join(tmp, 'tst')
    os.makedirs(d, exist_ok=True)
    path = os.path.join(d, p.asset_id + '.glb')
    with open(path, 'wb') as f:
        f.write(data)
    sc = selftest.sidecar_for(data, p)
    if sc_edit:
        sc_edit(sc)
    with open(os.path.join(d, p.asset_id + '.asset.json'), 'w') as f:
        json.dump(sc, f)
    return path


class TmpCase(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.mkdtemp(prefix='cozykit-test-')

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)


class GlbTests(TmpCase):
    def test_roundtrip_and_image_info(self):
        path = probe_files(self.tmp)
        g = glb.read_glb(path)
        self.assertEqual(g.json['nodes'][0]['name'], 'tst_probe')
        fmt, w, h, _ = glb.image_info(g.image_bytes(0))
        self.assertEqual((fmt, w, h), ('jpeg', 16, 16))
        fmt, w, h, _ = glb.image_info(selftest.make_png(64, 32))
        self.assertEqual((fmt, w, h), ('png', 64, 32))
        js, b = glb.rebuild_bin(g)
        self.assertEqual(glb.read_glb(glb.pack_glb(js, b)).json['meshes'], g.json['meshes'])

    def test_bad_magic(self):
        with self.assertRaises(glb.GlbError):
            glb.read_glb(b'notaglbfile' * 3)

    def test_analysis_bounds_in_scene_space(self):
        a = sidecar.analyse(glb.read_glb(probe_files(self.tmp)))
        # box x -0.5..0.5, y 0..1; card in front of it at glTF z = +0.6 -> S z = -0.6
        self.assertAlmostEqual(a['min'][2], -0.6, places=5)
        self.assertAlmostEqual(a['max'][2], 0.5, places=5)
        self.assertEqual(a['triangles'], 14)


class ValidatorTests(TmpCase):
    def codes(self, **kw):
        return validate.check_file(probe_files(self.tmp, **kw)).codes()

    def test_clean_probe_both_profiles(self):
        for prof in profile.names():
            r = validate.check_file(probe_files(self.tmp, prof=prof))
            self.assertTrue(r.ok, (prof, r.errors))
            self.assertEqual(r.profile, prof)

    def test_rules(self):
        self.assertIn('V06', self.codes(mutate=lambda p: setattr(p, 'color_attr', True)))
        self.assertIn('V09', self.codes(mutate=lambda p: setattr(p, 'foliage_mode', 'OPAQUE')))
        self.assertIn('V18', self.codes(mutate=lambda p: setattr(p, 'card_facing', False)))
        self.assertIn('V15', self.codes(mutate=lambda p: setattr(p, 'y_offset', 0.3)))

    def test_bounds_tolerance(self):
        def nudge(d):
            def f(sc):
                sc['bounds']['max'][0] += d
            return f
        self.assertNotIn('V14', self.codes(sc_edit=nudge(0.0008)))
        self.assertIn('V14', self.codes(sc_edit=nudge(0.002)))

    def test_profile_limits_differ(self):
        # a normal map is an error in storybook and fine in cinematic
        nm = lambda p: setattr(p, 'normal_map', True)  # noqa: E731
        self.assertIn('V11', self.codes(prof='storybook', mutate=nm))
        self.assertNotIn('V11', self.codes(prof='cinematic', mutate=nm))
        # 2048 px is over storybook's limit and inside cinematic's
        big = lambda p: setattr(p, 'tex_px', 2048)  # noqa: E731
        self.assertIn('V11', self.codes(prof='storybook', mutate=big))
        self.assertNotIn('V11', self.codes(prof='cinematic', mutate=big))
        # --profile overrides the sidecar
        path = probe_files(self.tmp, prof='cinematic', mutate=big)
        self.assertIn('V11', validate.check_file(path, profile='storybook').codes())

    def test_cli_exit_codes(self):
        good = probe_files(self.tmp)
        r = subprocess.run([PY, '-m', 'cozykit.validate', good], cwd=PIPELINE, capture_output=True, text=True)
        self.assertEqual(r.returncode, 0, r.stdout)
        os.remove(good[:-4] + '.asset.json')
        r = subprocess.run([PY, '-m', 'cozykit.validate', good], cwd=PIPELINE, capture_output=True, text=True)
        self.assertEqual(r.returncode, 1)

    def test_selftest_catches_everything(self):
        out = io.StringIO()
        self.assertEqual(selftest.run_selftest(out=out), 0, out.getvalue())
        last = out.getvalue().strip().splitlines()[-1]
        n, m = last.split(':')[1].split('violations')[0].split('/')
        self.assertEqual(int(n), int(m))
        self.assertGreaterEqual(int(m), 100)

    def test_calibration_set_passes(self):
        for f in sorted(os.listdir(os.path.join(MESHES, 'cal'))):
            if f.endswith('.glb'):
                r = validate.check_file(os.path.join(MESHES, 'cal', f))
                self.assertTrue(r.ok, (f, r.errors))

    def test_cozykit_sets_pass(self):
        n = 0
        for s in ('cmn', 'kap'):
            d = os.path.join(MESHES, s)
            for f in sorted(os.listdir(d)):
                if f.endswith('.glb'):
                    r = validate.check_file(os.path.join(d, f))
                    self.assertTrue(r.ok, (f, r.errors))
                    n += 1
        self.assertEqual(n, 19)          # 14 + the five KF1 cmn assets (lokum lantern, taper tin, watering can, cat, tortoise)


class ProfileTests(unittest.TestCase):
    def test_shipped_profiles(self):
        self.assertEqual(profile.names(), ['cinematic', 'storybook'])
        sb, ci = profile.get('storybook'), profile.get('cinematic')
        self.assertEqual(sb.budgets['tuft'], 120)
        self.assertEqual(sb.max_slots, 3)
        self.assertEqual(ci.max_slots, 4)
        self.assertEqual(ci.tex_max_px, 2048)
        self.assertEqual(set(sb.budgets), set(ci.budgets))
        for c in ('hero_prop', 'building', 'prop_medium', 'prop_small', 'tree', 'tuft'):
            self.assertGreaterEqual(ci.budgets[c], 9 * sb.budgets[c])

    def test_unknown_profile(self):
        with self.assertRaises(ValueError):
            profile.get('glossy')


class SidecarCatalogTests(TmpCase):
    def schema_errors(self, doc):
        errs = catalog.schema_check(doc)
        return [e for e in errs if not e.startswith('jsonschema not installed')]

    def test_sidecars_make_schema_valid_entries(self):
        ents = catalog.entries()
        self.assertIn('cmn_lantern_post_a', ents)
        self.assertEqual(self.schema_errors({'format': 1, 'assets': ents}), [])
        lamp = ents['cmn_lantern_post_a']
        self.assertEqual(lamp['sockets']['light']['cd'], 20)
        self.assertEqual(lamp['sockets']['light']['radius'], 8)
        self.assertIn('emit_lamp', lamp['materials'])

    def test_sidecar_text_is_stable(self):
        p = os.path.join(MESHES, 'cmn', 'cmn_crate_a.asset.json')
        with open(p, encoding='utf-8') as f:
            text = f.read()
        self.assertEqual(sidecar.dumps(json.loads(text)), text)
        sc = json.loads(text)
        for k in ('format', 'profile', 'front', 'origin', 'source_hash', 'glb_sha1'):
            self.assertIn(k, sc)
        self.assertEqual(sc['glb_sha1'], sha1(os.path.join(MESHES, 'cmn', 'cmn_crate_a.glb')))

    def test_fragment_matches_sidecars(self):
        out = os.path.join(self.tmp, 'frag.json')
        self.assertEqual(catalog.main(['--out', out, '--check']), 0)
        with open(out) as f:
            frag = json.load(f)
        self.assertEqual(sorted(frag['assets']), sorted(catalog.entries()))
        repo_frag = os.path.join(PIPELINE, 'cozykit', 'catalog', 'assets.cozykit.json')
        if os.path.exists(repo_frag):
            with open(repo_frag) as f:
                self.assertEqual(json.load(f), frag)

    def test_merge_keeps_foreign_entries_byte_for_byte(self):
        text = ('{\n  "format": 1,\n  "assets": {\n    "cal_x": {"bounds": [[0, 0, 0], [1, 1, 1]],   "category": "calibration"},\n'
                '    "cmn_old": {"bounds": [[0, 0, 0], [1, 1, 1]]},\n    "tmp_y": {"bounds": [[0, 0, 0], [1, 1, 1]]}\n  }\n}\n')
        new = {'cmn_new': {'bounds': [[0, 0, 0], [1, 2, 1]], 'category': 'prop_small'}}
        merged, rep = catalog.merge_text(text, new, {'cmn'})
        self.assertIn('"cal_x": {"bounds": [[0, 0, 0], [1, 1, 1]],   "category": "calibration"}', merged)
        self.assertIn('"tmp_y": {"bounds": [[0, 0, 0], [1, 1, 1]]}', merged)
        self.assertNotIn('cmn_old', merged)
        self.assertEqual(rep['added'], 1)
        self.assertEqual(rep['removed'], 1)
        again, rep2 = catalog.merge_text(merged, new, {'cmn'})
        self.assertEqual(again, merged)
        self.assertEqual(rep2['unchanged'], 1)

    def test_merge_on_a_copy_of_the_game_catalogue(self):
        copy = os.path.join(self.tmp, 'assets.json')
        shutil.copy(GAME_CATALOG, copy)
        with open(copy) as f:
            before = f.read()
        self.assertEqual(catalog.main(['--merge-into', copy, '--check']), 0)
        with open(copy) as f:
            after = f.read()
        doc = json.loads(after)
        self.assertEqual(self.schema_errors(doc), [])
        old = json.loads(before)['assets']
        for aid in old:
            if not aid.startswith('cmn_'):
                self.assertEqual(doc['assets'][aid], old[aid])
        for line in before.splitlines():           # foreign lines survive verbatim
            if '"cal_' in line or '"tmp_' in line:
                self.assertIn(line.rstrip(','), after)
        self.assertIn('cmn_crate_a', doc['assets'])
        self.assertEqual(catalog.main(['--merge-into', copy]), 0)
        with open(copy) as f:
            self.assertEqual(f.read(), after)


class RegistryTests(unittest.TestCase):
    def test_set_loads_and_ids_follow_rules(self):
        from cozykit import registry
        specs = registry.load_set('cmn')
        ids = [s.id for s in specs]
        self.assertEqual(ids, ['cmn_crate_a', 'cmn_flower_tuft_a', 'cmn_flower_tuft_b', 'cmn_flower_tuft_c',
                               'cmn_flowerpot_a', 'cmn_flowerpot_b', 'cmn_grass_tuft_a', 'cmn_grass_tuft_b',
                               'cmn_grass_tuft_c', 'cmn_lantern_post_a', 'cmn_lokum_lantern', 'cmn_pot_a', 'cmn_pot_b',
                               'cmn_pot_c', 'cmn_taper_tin', 'cmn_watering_can_small'])      # KF1 added the last two + lokum
        self.assertEqual([s.id for s in registry.load_set('kap')], ['kap_vine_a'])
        self.assertEqual(registry.list_sets(), ['chr', 'cmn', 'kap', 'sat'])   # _retired_storybook is ignored; chr / sat from KF1
        for s in specs:
            self.assertTrue(s.id.startswith('cmn_'))
            P = profile.get(s.profile)
            self.assertIn(s.category, P.budgets)
            self.assertLessEqual(s.budget, P.budgets[s.category])
            self.assertEqual(len(registry.source_hash(s)), 40)

    def test_bad_registration_is_refused(self):
        from cozykit import registry
        with self.assertRaises(registry.RegistryError):
            registry.asset('tests_thing', category='gizmo')(lambda k: None)
        with self.assertRaises(registry.RegistryError):
            registry.asset('wrongprefix_thing', category='prop_small')(lambda k: None)
        with self.assertRaises(registry.RegistryError):
            registry.asset('tests_thing', category='tuft', budget=500)(lambda k: None)
        with self.assertRaises(ValueError):
            registry.asset('tests_thing', category='tuft', profile='glossy')(lambda k: None)


class ByteStabilityTests(TmpCase):
    IDS = ('cmn_crate_a', 'cmn_grass_tuft_a')

    def build(self, name):
        root = os.path.join(self.tmp, name)
        env = dict(os.environ, COZYKIT_CACHE=os.path.join(self.tmp, 'cache_' + name))
        r = subprocess.run([PY, '-m', 'cozykit.build', 'cmn'] + list(self.IDS) + ['--force', '--out', root],
                           cwd=PIPELINE, env=env, capture_output=True, text=True, timeout=240)
        self.assertEqual(r.returncode, 0, r.stdout[-3000:] + r.stderr[-3000:])
        return os.path.join(root, 'Sunturn', 'SourceAssets', 'meshes', 'cmn')

    def test_two_processes_identical_bytes(self):
        a, b = self.build('a'), self.build('b')
        for aid in self.IDS:
            for ext in ('.glb', '.asset.json'):
                self.assertEqual(sha1(os.path.join(a, aid + ext)), sha1(os.path.join(b, aid + ext)), aid + ext)
                repo = os.path.join(MESHES, 'cmn', aid + ext)
                if os.path.exists(repo):
                    self.assertEqual(sha1(os.path.join(a, aid + ext)), sha1(repo), 'repo copy of ' + aid + ext)


@unittest.skipUnless(os.path.exists(TRIPO_CAT) and os.path.isdir(os.path.join(TOOLS, 'node_modules', '@gltf-transform'))
                     and shutil.which('node'), 'Tripo sample or Node + gltf-transform not available')
class IngestTests(TmpCase):
    def test_tripo_cat(self):
        intent = {'id': 'tst_cat_loaf_a', 'profile': 'cinematic', 'category': 'creature',
                  'size': {'axis': 'length', 'metres': 0.45}, 'yaw': -90, 'budget': 8000, 'texture_px': 512}
        ip = os.path.join(self.tmp, 'intent.json')
        with open(ip, 'w') as f:
            json.dump(intent, f)
        outs = []
        for run in ('a', 'b'):
            root = os.path.join(self.tmp, run)
            env = dict(os.environ, COZYKIT_CACHE=os.path.join(self.tmp, 'cache_' + run))
            r = subprocess.run([PY, '-m', 'cozykit.ingest', TRIPO_CAT, '--intent', ip, '--out', root], cwd=PIPELINE,
                               env=env, capture_output=True, text=True, timeout=240)
            self.assertEqual(r.returncode, 0, r.stdout[-3000:] + r.stderr[-3000:])
            outs.append(os.path.join(root, 'Sunturn', 'SourceAssets', 'meshes', 'tst', 'tst_cat_loaf_a'))
        with open(outs[0] + '.asset.json') as f:
            sc = json.load(f)
        self.assertEqual(sc['profile'], 'cinematic')
        self.assertLessEqual(sc['triangles'], 8000)
        self.assertAlmostEqual(max(sc['size'][0], sc['size'][2]), 0.45, places=3)
        self.assertEqual(sc['bounds']['min'][1], 0)
        g = glb.read_glb(outs[0] + '.glb')
        m = g.json['materials'][0]
        self.assertEqual(m['name'], 'opaque')
        for key in ('normalTexture', 'occlusionTexture'):
            self.assertIn(key, m)
        self.assertIn('metallicRoughnessTexture', m['pbrMetallicRoughness'])
        self.assertEqual(g.json.get('extensionsUsed', []), [])
        for ext in ('.glb', '.asset.json'):
            self.assertEqual(sha1(outs[0] + ext), sha1(outs[1] + ext), 'ingest bytes differ: ' + ext)


class CardFacingTests(unittest.TestCase):
    """Pass S2a round 2: a backdrop card's quad may lie flat (a top) or stand side-on (a flank); its single-sided
    face must look where the camera is (the winding agrees with the normal), its origin where the lab places it."""

    def quad(self, facing):
        from cozykit import cards
        from PIL import Image
        buf = io.BytesIO()
        Image.new('RGB', (8, 4), (90, 80, 70)).save(buf, 'JPEG')
        g = glb.read_glb(cards.card_glb('bkd_test_%s' % facing, 2.0, 1.0, buf.getvalue(), 'image/jpeg', 1.0, 1.0, False, facing))
        prim = g.json['meshes'][0]['primitives'][0]
        pos, _ = g.accessor(prim['attributes']['POSITION'])
        nrm, _ = g.accessor(prim['attributes']['NORMAL'])
        idx, _ = g.accessor(prim['indices'])
        p = [tuple(pos[3 * i:3 * i + 3]) for i in range(len(pos) // 3)]
        return p, tuple(nrm[0:3]), idx

    def winding(self, p, idx):
        a, b, c = p[idx[0]], p[idx[1]], p[idx[2]]
        u = [b[i] - a[i] for i in range(3)]
        v = [c[i] - a[i] for i in range(3)]
        return (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])

    def test_facings(self):
        # glTF space: S = (G.x, G.y, -G.z); the camera stands at S z -21 (G z +21), above, and west of the flanks
        want = {'front': (0.0, 0.0, 1.0), 'up': (0.0, 1.0, 0.0), 'west': (-1.0, 0.0, 0.0), 'east': (1.0, 0.0, 0.0)}
        for facing, n in want.items():
            p, nrm, idx = self.quad(facing)
            self.assertEqual(tuple(round(v, 6) for v in nrm), n, facing)
            w = self.winding(p, idx)
            self.assertGreater(sum(w[i] * n[i] for i in range(3)), 0.0, facing + ': the winding faces away from its normal')
        p, _, _ = self.quad('up')
        self.assertEqual(sorted(set(round(v[2], 6) for v in p)), [-1.0, 0.0])      # near edge at the origin, depth into S +z
        self.assertEqual(sorted(set(round(v[0], 6) for v in p)), [-1.0, 1.0])      # width along x, centred
        p, _, _ = self.quad('west')
        self.assertEqual(sorted(set(round(v[2], 6) for v in p)), [-2.0, 0.0])      # width = depth along S +z
        self.assertEqual(sorted(set(round(v[1], 6) for v in p)), [0.0, 1.0])
        from cozykit import cards
        with self.assertRaises(cards.CardError):
            cards.card_glb('bkd_bad', 1.0, 1.0, b'', 'image/jpeg', 1.0, 1.0, False, 'down')


if __name__ == '__main__':
    unittest.main(verbosity=2)
