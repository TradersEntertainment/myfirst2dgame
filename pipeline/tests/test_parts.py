# -*- coding: utf-8 -*-
"""The parts splitter (pipeline/cozykit/parts.py) on a creature built by code: a body with two wings.

Run:  /opt/sunturn/venv/bin/python pipeline/tests/test_parts.py
No Blender: numpy and pillow only (the same as on the owner's PC, where the real models are cut).
"""
import hashlib
import json
import os
import shutil
import sys
import tempfile
import unittest

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
PIPELINE = os.path.normpath(os.path.join(HERE, '..'))
if PIPELINE not in sys.path:
    sys.path.insert(0, PIPELINE)

from cozykit import glb as glbmod  # noqa: E402
from cozykit import parts  # noqa: E402
from cozykit.validate import check_file  # noqa: E402

SCRATCH = '/tmp/sunturn-parts-test'
# the synthetic moth's wings begin 5 cm from its middle, inside the body (radius 9 cm): cut just outside the body
WING_ROOT = 0.115


def quiet(*_a, **_k):
    return None


def positions_s(g):
    """Every triangle of a GLB as (m, 3, 3) scene-space corners, with its material name."""
    out = []
    mats = g.json.get('materials', [])
    for p in g.json['meshes'][0]['primitives']:
        pos = np.asarray(g.accessor(p['attributes']['POSITION'])[0], np.float64).reshape(-1, 3) * [1, 1, -1]
        idx = np.asarray(g.accessor(p['indices'])[0], np.int64).reshape(-1, 3)
        out.append((pos[idx], mats[p['material']]['name']))
    return out


class SyntheticCreature(unittest.TestCase):
    def setUp(self):
        os.makedirs(SCRATCH, exist_ok=True)
        self.tmp = tempfile.mkdtemp(prefix='p_', dir=SCRATCH)
        self.src = os.path.join(self.tmp, 'synthetic_moth.glb')
        with open(self.src, 'wb') as f:
            f.write(parts.synthetic_moth())
        self.out = os.path.join(self.tmp, 'out')
        self.spec = parts.load_spec('moth')

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def split(self, out=None, **kw):
        overrides = {'wing_root': WING_ROOT}
        overrides.update(kw.pop('overrides', {}))
        return parts.split(self.src, self.spec, None, out or self.out, overrides, log=quiet, catalog=False, **kw)

    def part(self, name, out=None):
        d = os.path.join(out or self.out, 'Sunturn', 'SourceAssets', 'meshes', 'foes')
        pid = 'pk_foe_moth_' + name
        with open(os.path.join(d, pid + '.asset.json'), encoding='utf-8') as f:
            sc = json.load(f)
        return os.path.join(d, pid + '.glb'), glbmod.read_glb(os.path.join(d, pid + '.glb')), sc

    def test_cut_into_body_and_two_wings(self):
        ids, errors = self.split()
        self.assertEqual(errors, [])
        self.assertEqual(ids, ['pk_foe_moth_wing_l', 'pk_foe_moth_wing_r', 'pk_foe_moth_body'])
        src = glbmod.read_glb(self.src)
        src_tris = sum(len(t) for t, _ in positions_s(src))
        lo = np.min([t.reshape(-1, 3).min(0) for t, _ in positions_s(src)], 0)
        hi = np.max([t.reshape(-1, 3).max(0) for t, _ in positions_s(src)], 0)
        z_cut = lo[2] + (0.5 + WING_ROOT) * (hi[2] - lo[2])
        total = 0
        for name in ('wing_l', 'wing_r', 'body'):
            path, g, sc = self.part(name)
            # every part is a contract asset: one mesh, the vocabulary's slots, its sidecar agreeing with the file
            rep = check_file(path, expect_set='pk')
            self.assertEqual(rep.errors, [], name)
            self.assertEqual(sc['origin'], 'custom')
            self.assertEqual(sc['set'], 'foes')
            self.assertEqual(sc['part']['of'], 'moth')
            self.assertEqual(sc['part']['name'], name)
            self.assertEqual(sc['part']['source'], 'synthetic_moth.glb')
            with open(self.src, 'rb') as f:
                self.assertEqual(sc['part']['source_sha1'], hashlib.sha1(f.read()).hexdigest())
            pivot = np.array(sc['part']['pivot'])
            tris = positions_s(g)
            n = sum(len(t) for t, _ in tris)
            self.assertEqual(n, sc['triangles'])
            self.assertEqual(n, sc['part']['triangles'])
            total += n
            # back in the creature's frame (origin at the pivot moved back), the centroids lie in the part's region
            cz = np.concatenate([(t + pivot).mean(1)[:, 2] for t, _ in tris])
            if name == 'wing_l':
                self.assertTrue(np.all(cz >= z_cut - 1e-6))
                self.assertEqual([m for _, m in tris], ['opaque_wing'])
            elif name == 'wing_r':
                self.assertTrue(np.all(cz <= lo[2] + (0.5 - WING_ROOT) * (hi[2] - lo[2]) + 1e-6))
                self.assertEqual([m for _, m in tris], ['opaque_wing'])
            else:
                self.assertTrue(np.all(np.abs(cz) < z_cut + 1e-6))
                # the wings' roots inside the body stay with it (nothing is closed or re-cut)
                self.assertEqual(sorted(m for _, m in tris), ['opaque_body', 'opaque_wing'])
        self.assertEqual(total, src_tris)

    def test_pivot_at_the_origin_and_the_pivot_recorded(self):
        self.split()
        src = glbmod.read_glb(self.src)
        lo = np.min([t.reshape(-1, 3).min(0) for t, _ in positions_s(src)], 0)
        hi = np.max([t.reshape(-1, 3).max(0) for t, _ in positions_s(src)], 0)
        _, g, sc = self.part('wing_l')
        p = self.spec['params']
        want = lo + np.array([p['wing_pivot_x'], p['wing_pivot_y'], 0.5 + WING_ROOT]) * (hi - lo)
        self.assertTrue(np.allclose(sc['part']['pivot'], want, atol=1e-4), (sc['part']['pivot'], want))
        self.assertEqual(sc['part']['axis'], [1, 0, 0])
        self.assertIn('raises', sc['part']['positive'])
        # the part's own bounds are the region's, moved by minus the pivot: its root edge sits next to the origin
        b = sc['bounds']
        self.assertLess(abs(b['min'][2] - (z_cut_of(lo, hi) - want[2])), 0.05)
        # body: pivot in the middle of the box at body_pivot_y
        _, _, scb = self.part('body')
        self.assertTrue(np.allclose(scb['part']['pivot'][1], lo[1] + p['body_pivot_y'] * (hi[1] - lo[1]), atol=1e-4))

    def test_uvs_normals_and_pictures_kept(self):
        self.split()
        src = glbmod.read_glb(self.src)
        _, g, sc = self.part('wing_r')
        # the wing's picture travels whole, its bytes unchanged
        self.assertEqual(len(g.json['images']), 1)
        self.assertEqual(g.image_bytes(0), src.image_bytes(0))
        self.assertEqual(g.json['materials'][0]['pbrMetallicRoughness']['baseColorTexture'], {'index': 0})
        prim = g.json['meshes'][0]['primitives'][0]
        self.assertIn('TEXCOORD_0', prim['attributes'])
        uv = np.asarray(g.accessor(prim['attributes']['TEXCOORD_0'])[0]).reshape(-1, 2)
        self.assertGreater(uv.std(), 0.1)              # real UVs, not zeros
        # every (uv, normal) of the part's vertices exists in the source (only positions move, by the pivot)
        sp = src.json['meshes'][0]['primitives'][1]
        suv = np.asarray(src.accessor(sp['attributes']['TEXCOORD_0'])[0]).reshape(-1, 2)
        snrm = np.asarray(src.accessor(sp['attributes']['NORMAL'])[0]).reshape(-1, 3)
        nrm = np.asarray(g.accessor(prim['attributes']['NORMAL'])[0]).reshape(-1, 3)
        have = {(round(a, 5), round(b, 5), round(c, 4), round(d, 4), round(e, 4)) for (a, b), (c, d, e) in zip(suv, snrm)}
        for (a, b), (c, d, e) in zip(uv, nrm):
            self.assertIn((round(a, 5), round(b, 5), round(c, 4), round(d, 4), round(e, 4)), have)
        # the body has both slots (its own and the wings' roots), in the source's order
        _, gb, _ = self.part('body')
        self.assertEqual([m['name'] for m in gb.json['materials']], ['opaque_body', 'opaque_wing'])

    def test_byte_stable(self):
        a = os.path.join(self.tmp, 'a')
        b = os.path.join(self.tmp, 'b')
        self.split(out=a)
        self.split(out=b)
        for name in ('wing_l', 'wing_r', 'body'):
            for ext in ('.glb', '.asset.json'):
                fa = os.path.join(a, 'Sunturn', 'SourceAssets', 'meshes', 'foes', 'pk_foe_moth_' + name + ext)
                fb = os.path.join(b, 'Sunturn', 'SourceAssets', 'meshes', 'foes', 'pk_foe_moth_' + name + ext)
                with open(fa, 'rb') as x, open(fb, 'rb') as y:
                    self.assertEqual(x.read(), y.read(), name + ext)
        pa = os.path.join(a, 'previews', 'assets', 'foes', 'pk_foe_moth_parts.jpg')
        pb = os.path.join(b, 'previews', 'assets', 'foes', 'pk_foe_moth_parts.jpg')
        with open(pa, 'rb') as x, open(pb, 'rb') as y:
            self.assertEqual(x.read(), y.read())

    def test_exploded_preview(self):
        self.split()
        from PIL import Image
        p = os.path.join(self.out, 'previews', 'assets', 'foes', 'pk_foe_moth_parts.jpg')
        im = Image.open(p).convert('RGB')
        self.assertEqual(im.size, (1024, 768))
        a = np.asarray(im, np.float64)
        self.assertGreater(a.std(), 10.0)              # something is drawn
        self.assertLess(os.path.getsize(p), 8 * 1024 * 1024)

    def test_a_region_left_empty_is_named(self):
        with self.assertRaises(parts.PartsError) as cm:
            self.split(overrides={'wing_root': 0.6})     # past the span: no wing at all
        self.assertIn('wing_l', str(cm.exception))
        self.assertIn('fit the params', str(cm.exception))

    def test_unknown_param_and_bad_expression(self):
        with self.assertRaises(parts.PartsError):
            self.split(overrides={'no_such_thing': 1.0})
        with self.assertRaises(parts.PartsError):
            parts.value('wing_root + __import__("os")', {'wing_root': 0.1})
        with self.assertRaises(parts.PartsError):
            parts.value('unknown_name', {'wing_root': 0.1})
        self.assertAlmostEqual(parts.value('0.5 - 2 * wing_root', {'wing_root': 0.1}), 0.3)
        self.assertAlmostEqual(parts.value(-0.25, {}), -0.25)

    def test_compressed_input_is_refused(self):
        g = glbmod.read_glb(self.src)
        g.json['extensionsUsed'] = ['EXT_meshopt_compression']
        bad = os.path.join(self.tmp, 'packed.glb')
        with open(bad, 'wb') as f:
            f.write(glbmod.pack_glb(g.json, g.bin))
        with self.assertRaises(parts.PartsError) as cm:
            parts.split(bad, self.spec, None, self.out, {'wing_root': WING_ROOT}, log=quiet, catalog=False)
        self.assertIn('cozykit.ingest', str(cm.exception))


def z_cut_of(lo, hi):
    return lo[2] + (0.5 + WING_ROOT) * (hi[2] - lo[2])


class Specs(unittest.TestCase):
    """The four specs the design asks for (REWORK_2026_12 section 16): their parts, ids and pivots."""

    WANT = {'moth': ('pk_foe_moth_{part}', ['wing_l', 'wing_r', 'body']),
            'beetle': ('pk_foe_beetle_{part}', ['claw_l', 'claw_r', 'legs_l', 'legs_r', 'body']),
            'crow': ('pk_foe_crow_{part}', ['wing_l', 'wing_r', 'head', 'body']),
            'keeper1': ('pk_keeper1_{part}', ['arm_r', 'arm_l', 'head', 'cloak', 'body'])}

    def test_specs_load_and_name_the_design_parts(self):
        for kind, (pattern, names) in self.WANT.items():
            spec = parts.load_spec(kind)
            self.assertEqual(spec['id'], pattern)
            self.assertEqual(sorted(p['name'] for p in spec['parts']), sorted(names), kind)
            self.assertEqual([p['name'] for p in spec['parts'] if p['region'] == 'rest'], ['body'])
            for p in spec['parts']:
                piv = [parts.value(v, spec['params'], kind) for v in p['pivot']]
                self.assertTrue(all(0.0 <= v <= 1.0 for v in piv), (kind, p['name'], piv))
                self.assertTrue(p.get('positive'), (kind, p['name']))
            for k in spec['params']:
                self.assertIn(k.split('_min_')[0].split('_max_')[0] if k.startswith('bell_') else k,
                              list(spec['param_notes']) + ['bell'], (kind, k))

    def test_every_spec_cuts_a_box_creature(self):
        """A crude stand-in of each shape (a box of small triangles filling its bounds) gives every part some
        triangles with the params as written: the regions are sane before they are fitted on the real models."""
        from cozykit import solid as S
        os.makedirs(SCRATCH, exist_ok=True)
        tmp = tempfile.mkdtemp(prefix='s_', dir=SCRATCH)
        try:
            cube = S.box((1.0, 1.0, 1.0), centre=(0.0, 0.5, 0.0))
            # subdivide: a grid of small cubes fills the bounds evenly
            cells = []
            for x in np.linspace(-0.45, 0.45, 10):
                for y in np.linspace(0.05, 0.95, 10):
                    for z in np.linspace(-0.45, 0.45, 10):
                        cells.append(S.box((0.08, 0.08, 0.08), centre=(x, y, z)))
            soup = S.join(cells + [cube])
            raw = S.pack('box_creature', [(soup, 0)], [{'name': 'opaque', 'pbrMetallicRoughness': {
                'baseColorFactor': [0.5, 0.5, 0.5, 1], 'metallicFactor': 0.0, 'roughnessFactor': 0.8}}])
            src = os.path.join(tmp, 'box_creature.glb')
            with open(src, 'wb') as f:
                f.write(raw)
            for kind, (_, names) in self.WANT.items():
                spec = parts.load_spec(kind)
                ids, errors = parts.split(src, spec, None, os.path.join(tmp, kind), {}, preview=False, catalog=False,
                                          log=quiet)
                self.assertEqual(errors, [], kind)
                self.assertEqual(len(ids), len(names))
        finally:
            shutil.rmtree(tmp, ignore_errors=True)


if __name__ == '__main__':
    unittest.main()
