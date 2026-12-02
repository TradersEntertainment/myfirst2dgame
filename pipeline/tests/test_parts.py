# -*- coding: utf-8 -*-
"""The parts splitter (pipeline/cozykit/parts.py), proved on creatures built by code: a moth, a crow, a beetle and the
first keeper, each made of known parts and saved the way a fitted model may arrive (facing the camera, a Tripo-like
material name, double-sided), then cut with params fitted on it the way the owner's PC fits them on the real models.

Run:  /opt/sunturn/venv/bin/python pipeline/tests/test_parts.py
numpy (and Pillow, bpy where a test says so); no Blender scene is made.
"""
import builtins
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
PIPELINE = os.path.normpath(os.path.join(HERE, '..'))
if PIPELINE not in sys.path:
    sys.path.insert(0, PIPELINE)

from cozykit import glb as glbmod  # noqa: E402
from cozykit import parts, raster  # noqa: E402
from cozykit.validate import check_file  # noqa: E402

SCRATCH = '/tmp/sunturn-parts-test'
# REWORK_2026_12 section 16: the moving parts of each kind
DESIGN = {'moth': ('pk_foe_moth_{part}', ['wing_l', 'wing_r', 'body']),
          'beetle': ('pk_foe_beetle_{part}', ['claw_l', 'claw_r', 'legs_l', 'legs_r', 'body']),
          'crow': ('pk_foe_crow_{part}', ['wing_l', 'wing_r', 'head', 'body']),
          'keeper1': ('pk_keeper1_{part}', ['arm_r', 'arm_l', 'head', 'cloak', 'body'])}
# the params fitted on each code-built creature (looking at its fit picture, as the PC does on the real ones)
FITTED = {'moth': {'wing_root': 0.12},
          'crow': {'wing_root': 0.105, 'head_x': 0.77},
          'beetle': {'leg_side': 0.258, 'leg_top': 0.45, 'claw_root_x': 0.708},
          'keeper1': {'middle_z': 0.475, 'arm_split': 0.189, 'weapon_split': 0.41, 'neck_y': 0.757, 'head_half': 0.2,
                      'cloak_top': 0.43, 'bell_min_x': 0.40, 'bell_max_x': 0.85, 'bell_min_y': 0.35,
                      'bell_max_y': 0.48, 'bell_min_z': 0.79, 'bell_max_z': 1.0}}
SIZE = {'moth': (2, 0.8), 'crow': (2, 1.2), 'beetle': (0, 1.1), 'keeper1': (1, 3.63)}


def quiet(*_a, **_k):
    return None


def tris_s(g):
    """Every triangle of a GLB as (m, 3, 3) scene-space corners, with its material name, primitive by primitive."""
    out = []
    mats = g.json.get('materials', [])
    for p in g.json['meshes'][0]['primitives']:
        pos = np.asarray(g.accessor(p['attributes']['POSITION'])[0], np.float64).reshape(-1, 3) * [1, 1, -1]
        idx = np.asarray(g.accessor(p['indices'])[0], np.int64).reshape(-1, 3)
        out.append((pos[idx], mats[p['material']]['name']))
    return out


class Base(unittest.TestCase):
    def setUp(self):
        os.makedirs(SCRATCH, exist_ok=True)
        self.tmp = tempfile.mkdtemp(prefix='p_', dir=SCRATCH)

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def creature(self, kind, front='-z', up='+y'):
        raw, labels = parts.synthetic(kind, front, up)
        path = os.path.join(self.tmp, 'synthetic_%s.glb' % kind)
        with open(path, 'wb') as f:
            f.write(raw)
        return path, labels

    def split(self, kind, src, out=None, front='-z', up='+y', **kw):
        over = dict(FITTED[kind])
        over.update(kw.pop('overrides', {}))
        return parts.split(src, parts.load_spec(kind), None, out or os.path.join(self.tmp, 'out'), over, log=quiet,
                           catalog=False, front=front, up=up, **kw)

    def part(self, kind, name, out=None):
        d = os.path.join(out or os.path.join(self.tmp, 'out'), 'Sunturn', 'SourceAssets', 'meshes', 'foes')
        pid = DESIGN[kind][0].format(part=name)
        with open(os.path.join(d, pid + '.asset.json'), encoding='utf-8') as f:
            sc = json.load(f)
        return os.path.join(d, pid + '.glb'), glbmod.read_glb(os.path.join(d, pid + '.glb')), sc


class EveryKind(Base):
    def test_every_triangle_goes_to_its_own_part(self):
        """Each creature, saved facing the camera, is turned back, scaled to its size in the game and cut: every part
        holds exactly the triangles it was built from, each part a valid contract asset."""
        for kind, (pattern, names) in sorted(DESIGN.items()):
            src, labels = self.creature(kind)
            out = os.path.join(self.tmp, kind)
            ids, errors = self.split(kind, src, out, preview=False)
            self.assertEqual(errors, [], kind)
            self.assertEqual(ids, [pattern.format(part=p['name']) for p in parts.load_spec(kind)['parts']], kind)
            self.assertEqual(sorted(p for p in ids), sorted(pattern.format(part=n) for n in names), kind)
            # the true centroids of each part in the creature's frame (the same turn, scale and ground as the cut)
            spec = parts.load_spec(kind)
            g, _s, placed, _p, _f, _o, _c = parts.prepare(src, spec, FITTED[kind], '-z', '+y', None, quiet)
            cents = np.concatenate([parts.to_s(q[0][q[3]].mean(1)) for q in placed.prims])
            lab = np.array(labels)
            total = 0
            for name in names:
                path, gp, sc = self.part(kind, name, out)
                rep = check_file(path, expect_set='pk')
                self.assertEqual(rep.errors, [], (kind, name))
                self.assertEqual(sc['profile'], 'foes')
                self.assertEqual(sc['origin'], 'custom')
                self.assertEqual(sc['part']['name'], name)
                self.assertEqual(sc['part']['triangles'], int((lab == name).sum()), (kind, name))
                got = np.concatenate([t.mean(1) for t, _ in tris_s(gp)]) + np.array(sc['part']['pivot'])
                want = cents[lab == name]
                self.assertEqual(len(got), len(want), (kind, name))
                # every triangle of the part is one of its own (nearest true centroid within 0.1 mm)
                d = np.sqrt(((got[:, None, :] - want[None, :, :]) ** 2).sum(-1)).min(1)
                self.assertLess(float(d.max()), 1e-4, (kind, name))
                total += len(got)
            self.assertEqual(total, len(labels), kind)

    def test_turned_scaled_and_grounded(self):
        """The file faced the camera; the cut parts sit in the spec's frame: head along +x, the left side away from the
        camera (+z), the size of the game along the spec's axis, the origin on the ground under the middle."""
        for kind, (pattern, names) in sorted(DESIGN.items()):
            src, labels = self.creature(kind)
            out = os.path.join(self.tmp, kind)
            self.split(kind, src, out, preview=False)
            _, _, sc = self.part(kind, 'body', out)
            fr = sc['part']['frame']
            self.assertEqual((fr['front_in_file'], fr['up_in_file']), ('-z', '+y'))
            b = sc['part']['creature_bounds']
            ax, metres = SIZE[kind]
            self.assertAlmostEqual(b['max'][ax] - b['min'][ax], metres, places=3)
            self.assertAlmostEqual(b['min'][1], 0.0, places=4)
            self.assertAlmostEqual(b['min'][0] + b['max'][0], 0.0, places=4)
            self.assertAlmostEqual(b['min'][2] + b['max'][2], 0.0, places=4)
            if kind in ('moth', 'crow'):
                for side, sign in (('wing_l', 1), ('wing_r', -1)):
                    _, g, sw = self.part(kind, side, out)
                    cz = np.concatenate([t.mean(1)[:, 2] for t, _ in tris_s(g)]) + sw['part']['pivot'][2]
                    self.assertTrue(np.all(np.sign(cz) == sign), (kind, side))
            if kind == 'crow':
                _, g, sh = self.part(kind, 'head', out)
                cx = np.concatenate([t.mean(1)[:, 0] for t, _ in tris_s(g)]) + sh['part']['pivot'][0]
                self.assertGreater(float(cx.min()), 0.2)        # the head is ahead: along +x

    def test_pivots_axes_and_the_record(self):
        src, _ = self.creature('moth')
        self.split('moth', src, preview=False)
        spec = parts.load_spec('moth')
        _, g, sc = self.part('moth', 'wing_l')
        b = sc['part']['creature_bounds']
        lo, hi = np.array(b['min']), np.array(b['max'])
        p = dict(spec['params'], **FITTED['moth'])
        want = lo + np.array([p['wing_pivot_x'], p['wing_pivot_y'], 0.5 + p['wing_root']]) * (hi - lo)
        self.assertTrue(np.allclose(sc['part']['pivot'], want, atol=2e-4), (sc['part']['pivot'], want))
        self.assertEqual(sc['part']['axis'], [1, 0, 0])
        self.assertIn('raises', sc['part']['positive'])
        self.assertEqual(sc['part']['params']['wing_root'], 0.12)
        self.assertEqual(sc['part']['size'], {'axis': 'z', 'metres': 0.8})
        with open(src, 'rb') as f:
            self.assertEqual(sc['part']['source_sha1'], hashlib.sha1(f.read()).hexdigest())
        # the part's origin is its pivot: its root edge lies next to the origin
        self.assertLess(abs(sc['bounds']['min'][2]), 0.03)

    def test_materials_into_the_vocabulary_pictures_whole(self):
        """The file's material ('tripo_material_0', double-sided) becomes the contract's slot 'opaque', single-sided;
        its picture travels into every part with its bytes unchanged; UVs are kept and normals turn with the turn."""
        src, _ = self.creature('moth')
        self.split('moth', src, preview=False)
        g0 = glbmod.read_glb(src)
        for name in ('wing_l', 'wing_r', 'body'):
            _, g, sc = self.part('moth', name)
            self.assertEqual([m['name'] for m in g.json['materials']], ['opaque'])
            self.assertNotIn('doubleSided', g.json['materials'][0])
            self.assertIn("material 'tripo_material_0' is slot opaque", sc['part']['materials_from_source'])
            self.assertIn('opaque: doubleSided dropped', sc['part']['materials_from_source'])
            self.assertEqual(g.image_bytes(0), g0.image_bytes(0))
        # every (uv, turned normal) of a part's vertices exists in the source
        R_g = parts.MIRROR @ parts.turn_matrix('-z', '+y') @ parts.MIRROR
        sp = g0.json['meshes'][0]['primitives'][0]
        suv = np.asarray(g0.accessor(sp['attributes']['TEXCOORD_0'])[0]).reshape(-1, 2)
        snrm = np.asarray(g0.accessor(sp['attributes']['NORMAL'])[0]).reshape(-1, 3) @ R_g.T
        have = {(round(a, 4), round(b, 4), round(c, 3), round(d, 3), round(e, 3)) for (a, b), (c, d, e) in zip(suv, snrm)}
        _, g, _ = self.part('moth', 'wing_r')
        prim = g.json['meshes'][0]['primitives'][0]
        uv = np.asarray(g.accessor(prim['attributes']['TEXCOORD_0'])[0]).reshape(-1, 2)
        nrm = np.asarray(g.accessor(prim['attributes']['NORMAL'])[0]).reshape(-1, 3)
        self.assertGreater(uv.std(), 0.05)
        for (a, b), (c, d, e) in zip(uv, nrm):
            self.assertIn((round(a, 4), round(b, 4), round(c, 3), round(d, 3), round(e, 3)), have)

    def test_pictures_named_by_role(self):
        """A generator's normal map travels too, named NormalGL_<kind>_<n> (and the colour BaseColor_...), the kit's
        convention by which the editor setup clears a data picture's sRGB."""
        raw, _ = parts.synthetic('moth', '-z', '+y', normal=True)
        src = os.path.join(self.tmp, 'with_normal.glb')
        with open(src, 'wb') as f:
            f.write(raw)
        self.split('moth', src, preview=False)
        for name in DESIGN['moth'][1]:
            path, g, sc = self.part('moth', name)
            self.assertEqual(sorted(im['name'] for im in g.json['images']), ['BaseColor_moth_0', 'NormalGL_moth_1'])
            self.assertEqual(check_file(path, expect_set='pk').errors, [], name)
            self.assertIn('normalTexture', g.json['materials'][0])

    def test_byte_stable(self):
        src, _ = self.creature('beetle')
        a = os.path.join(self.tmp, 'a')
        b = os.path.join(self.tmp, 'b')
        self.split('beetle', src, a)
        self.split('beetle', src, b)
        for name in DESIGN['beetle'][1]:
            for ext in ('.glb', '.asset.json'):
                fa = os.path.join(a, 'Sunturn', 'SourceAssets', 'meshes', 'foes', 'pk_foe_beetle_' + name + ext)
                fb = os.path.join(b, 'Sunturn', 'SourceAssets', 'meshes', 'foes', 'pk_foe_beetle_' + name + ext)
                with open(fa, 'rb') as x, open(fb, 'rb') as y:
                    self.assertEqual(x.read(), y.read(), name + ext)
        pa = os.path.join(a, 'previews', 'assets', 'foes', 'pk_foe_beetle_parts.jpg')
        pb = os.path.join(b, 'previews', 'assets', 'foes', 'pk_foe_beetle_parts.jpg')
        with open(pa, 'rb') as x, open(pb, 'rb') as y:
            self.assertEqual(x.read(), y.read())

    def test_node_transforms_and_a_skin(self):
        """A file whose mesh hangs under a turned parent node cuts like the same mesh baked; the transform of a node
        that holds a skin is ignored (glTF: the bind pose)."""
        src, labels = self.creature('crow')
        g = glbmod.read_glb(src)
        # the same creature, its mesh turned 90 degrees about y (glTF) so that in the FILE it faces +x, then the node
        # turned back the other way under a parent: the scene shows it facing the camera again
        js = json.loads(json.dumps(g.json))
        R = parts.MIRROR @ parts.turn_matrix('-z', '+y') @ parts.MIRROR       # file (-z) -> facing +x
        pos = np.asarray(g.accessor(js['meshes'][0]['primitives'][0]['attributes']['POSITION'])[0]).reshape(-1, 3)
        nrm = np.asarray(g.accessor(js['meshes'][0]['primitives'][0]['attributes']['NORMAL'])[0]).reshape(-1, 3)
        uv = np.asarray(g.accessor(js['meshes'][0]['primitives'][0]['attributes']['TEXCOORD_0'])[0]).reshape(-1, 2)
        prim = {'pos': [float(v) for v in (pos @ R.T).astype(np.float32).ravel()],
                'nrm': [float(v) for v in (nrm @ R.T).astype(np.float32).ravel()],
                'uv': [float(v) for v in uv.astype(np.float32).ravel()], 'idx': list(range(len(pos))), 'material': 0}
        raw = glbmod.write_glb('nested', [prim], js['materials'], images=[('p', 'image/png', g.image_bytes(0))])
        g2 = glbmod.read_glb(raw)
        q = -np.sqrt(0.5)       # -90 degrees about y: back to facing the camera
        g2.json['nodes'] = [{'name': 'root', 'children': [1], 'translation': [3.0, 1.0, -2.0]},
                            {'name': 'nested', 'mesh': 0, 'rotation': [0.0, q, 0.0, np.sqrt(0.5)]}]
        g2.json['scenes'] = [{'nodes': [0]}]
        nested = os.path.join(self.tmp, 'nested.glb')
        with open(nested, 'wb') as f:
            f.write(glbmod.pack_glb(g2.json, g2.bin))
        a = os.path.join(self.tmp, 'a')
        b = os.path.join(self.tmp, 'b')
        self.split('crow', src, a, preview=False)
        self.split('crow', nested, b, preview=False)
        for name in DESIGN['crow'][1]:
            _, ga, sa = self.part('crow', name, a)
            _, gb, sb = self.part('crow', name, b)
            self.assertEqual(sa['triangles'], sb['triangles'], name)
            ta = np.concatenate([t for t, _ in tris_s(ga)])
            tb = np.concatenate([t for t, _ in tris_s(gb)])
            self.assertTrue(np.allclose(ta, tb, atol=1e-5), name)
        # a skin: the node's own transform is ignored, the positions are taken as they are
        g3 = glbmod.read_glb(src)
        g3.json['nodes'][0]['translation'] = [50.0, 0.0, 0.0]
        g3.json['nodes'][0]['skin'] = 0
        g3.json['skins'] = [{'joints': [0]}]
        notes = []
        prims = parts.read_creature(g3, log=notes.append)
        p0 = parts.read_creature(glbmod.read_glb(src), log=quiet)
        self.assertTrue(np.allclose(prims[0][0], p0[0][0]))
        self.assertTrue(any('skin' in n for n in notes))


class FitPicture(Base):
    def test_fit_writes_the_picture_and_the_counts(self):
        src, labels = self.creature('keeper1')
        pic = os.path.join(self.tmp, 'fit.jpg')
        path, table = parts.fit(src, parts.load_spec('keeper1'), FITTED['keeper1'], '-z', '+y', None, pic, quiet)
        self.assertEqual(path, pic)
        lab = np.array(labels)
        self.assertEqual(table, {n: int((lab == n).sum()) for n in ['arm_r', 'arm_l', 'head', 'cloak', 'body']})
        from PIL import Image
        im = Image.open(pic).convert('RGB')
        self.assertEqual(im.size, (1600, 1200))
        self.assertGreater(np.asarray(im, np.float64).std(), 10.0)
        # nothing else is written by a fit
        self.assertEqual(sorted(os.listdir(self.tmp)), ['fit.jpg', 'synthetic_keeper1.glb'])

    def test_the_picture_without_pillow(self):
        """Blender's own Python has numpy and bpy, not Pillow: the picture is drawn by cozykit/raster.py and written
        through bpy; with neither, a PNG."""
        src, _ = self.creature('moth')
        real = builtins.__import__

        def no_pil(name, *a, **k):
            if name == 'PIL' or name.startswith('PIL.'):
                raise ImportError('no Pillow here')
            return real(name, *a, **k)
        builtins.__import__ = no_pil
        try:
            p1, _ = parts.fit(src, parts.load_spec('moth'), FITTED['moth'], '-z', '+y', None,
                              os.path.join(self.tmp, 'bpy.jpg'), quiet)
            saved = raster._jpeg_bpy
            raster._jpeg_bpy = lambda a8, q: None
            try:
                p2, _ = parts.fit(src, parts.load_spec('moth'), FITTED['moth'], '-z', '+y', None,
                                  os.path.join(self.tmp, 'none.jpg'), quiet)
            finally:
                raster._jpeg_bpy = saved
        finally:
            builtins.__import__ = real
        with open(p1, 'rb') as f:
            self.assertEqual(f.read(3), b'\xff\xd8\xff')            # a JPEG, through bpy
        self.assertTrue(p2.endswith('none.png'))
        with open(p2, 'rb') as f:
            self.assertEqual(f.read(8), b'\x89PNG\r\n\x1a\n')
        from PIL import Image
        a = np.asarray(Image.open(p1).convert('RGB'), np.float64)
        b = np.asarray(Image.open(p2).convert('RGB'), np.float64)
        self.assertEqual(a.shape, (1200, 1600, 3))
        self.assertLess(np.abs(a - b).mean(), 3.0)                # the same picture

    def test_the_blender_launcher(self):
        """pipeline/cozykit/tools/blender_run.py: the command the PC gives Blender 5.0 ("-- cozykit.parts fit ..."),
        tried here under the venv's Python."""
        src, _ = self.creature('crow')
        pic = os.path.join(self.tmp, 'crow_fit.jpg')
        tool = os.path.join(PIPELINE, 'cozykit', 'tools', 'blender_run.py')
        args = [sys.executable, tool, '--', 'cozykit.parts', 'fit', src, 'crow', '--front', '-z', '--up', '+y',
                '--picture', pic]
        for k, v in sorted(FITTED['crow'].items()):
            args += ['--param', '%s=%s' % (k, v)]
        r = subprocess.run(args, capture_output=True, text=True, cwd=self.tmp, timeout=300)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn('fit crow: wing_l 160, wing_r 160, head 180, body 300', r.stdout)
        self.assertTrue(os.path.isfile(pic))
        # a region left empty fails the fit (exit 1) and names it
        args2 = [sys.executable, tool, '--', 'cozykit.parts', 'fit', src, 'crow', '--front', '-z', '--up', '+y',
                 '--picture', pic, '--param', 'head_x=1.5']
        r2 = subprocess.run(args2, capture_output=True, text=True, cwd=self.tmp, timeout=300)
        self.assertEqual(r2.returncode, 1, r2.stdout + r2.stderr)
        self.assertIn('NO triangle falls in head', r2.stdout)


class Refusals(Base):
    def test_a_region_left_empty_is_named(self):
        src, _ = self.creature('moth')
        with self.assertRaises(parts.PartsError) as cm:
            self.split('moth', src, overrides={'wing_root': 0.6}, preview=False)     # past the span: no wing at all
        self.assertIn('wing_l', str(cm.exception))
        self.assertIn('fit the params', str(cm.exception))

    def test_unknown_param_direction_size_and_bad_expression(self):
        src, _ = self.creature('moth')
        with self.assertRaises(parts.PartsError):
            self.split('moth', src, overrides={'no_such_thing': 1.0}, preview=False)
        with self.assertRaises(parts.PartsError):
            self.split('moth', src, front='-z', up='+z', preview=False)              # not at right angles
        with self.assertRaises(parts.PartsError):
            self.split('moth', src, front='sideways', preview=False)
        with self.assertRaises(parts.PartsError):
            self.split('moth', src, size='wingspan=0.8', preview=False)
        with self.assertRaises(parts.PartsError):
            parts.value('wing_root + __import__("os")', {'wing_root': 0.1})
        with self.assertRaises(parts.PartsError):
            parts.value('unknown_name', {'wing_root': 0.1})
        self.assertAlmostEqual(parts.value('0.5 - 2 * wing_root', {'wing_root': 0.1}), 0.3)
        self.assertAlmostEqual(parts.value(-0.25, {}), -0.25)

    def test_size_keep(self):
        src, _ = self.creature('moth', front='+x', up='+y')
        out = os.path.join(self.tmp, 'keep')
        parts.split(src, parts.load_spec('moth'), None, out, FITTED['moth'], preview=False, catalog=False, log=quiet,
                    size='keep')
        _, _, sc = self.part('moth', 'body', out)
        self.assertEqual(sc['part']['frame']['scale'], 1)
        self.assertIsNone(sc['part']['size'])
        self.assertAlmostEqual(sc['part']['creature_bounds']['max'][2] - sc['part']['creature_bounds']['min'][2],
                               0.84, places=3)                            # the code-built moth's own span

    def test_compressed_input_is_refused(self):
        src, _ = self.creature('moth')
        g = glbmod.read_glb(src)
        g.json['extensionsUsed'] = ['EXT_meshopt_compression']
        bad = os.path.join(self.tmp, 'packed.glb')
        with open(bad, 'wb') as f:
            f.write(glbmod.pack_glb(g.json, g.bin))
        with self.assertRaises(parts.PartsError) as cm:
            parts.split(bad, parts.load_spec('moth'), None, self.tmp, FITTED['moth'], log=quiet, catalog=False)
        self.assertIn('cozykit.ingest', str(cm.exception))


class Specs(unittest.TestCase):
    """The four specs the design asks for (REWORK_2026_12 section 16): their parts, ids, pivots, frame and size."""

    def test_specs_load_and_name_the_design_parts(self):
        self.assertEqual(parts.kinds(), sorted(DESIGN))
        for kind, (pattern, names) in DESIGN.items():
            spec = parts.load_spec(kind)
            self.assertEqual(spec['id'], pattern)
            self.assertEqual(spec['profile'], 'foes')
            self.assertEqual(sorted(p['name'] for p in spec['parts']), sorted(names), kind)
            self.assertEqual([p['name'] for p in spec['parts'] if p['region'] == 'rest'], ['body'])
            self.assertEqual(parts.size_of(spec['size']), SIZE[kind])
            for p in spec['parts']:
                piv = [parts.value(v, spec['params'], kind) for v in p['pivot']]
                self.assertTrue(all(0.0 <= v <= 1.0 for v in piv), (kind, p['name'], piv))
                self.assertTrue(p.get('positive'), (kind, p['name']))
            # every param is explained (a box's six numbers by its first)
            notes = spec['param_notes']
            for k in spec['params']:
                w = k.split('_')
                stem = '_'.join(w[:-2]) + '_min_x' if len(w) >= 3 and w[-2] in ('min', 'max') else k
                self.assertIn(stem, notes, (kind, k))

    def test_every_spec_cuts_its_own_creature_with_the_params_as_written(self):
        """Before any fitting each spec gives every part some triangles on its code-built creature (the regions are
        sane), and the box creature fills every region too."""
        for kind in DESIGN:
            raw, _ = parts.synthetic(kind)
            tmp = tempfile.mkdtemp(prefix='s_', dir=SCRATCH) if os.path.isdir(SCRATCH) else tempfile.mkdtemp()
            try:
                src = os.path.join(tmp, 'c.glb')
                with open(src, 'wb') as f:
                    f.write(raw)
                *_rest, counts = parts.prepare(src, parts.load_spec(kind), None, None, None, None, quiet)
                self.assertTrue(all(c > 0 for c in counts), (kind, counts))
            finally:
                shutil.rmtree(tmp, ignore_errors=True)


if __name__ == '__main__':
    os.makedirs(SCRATCH, exist_ok=True)
    unittest.main()
