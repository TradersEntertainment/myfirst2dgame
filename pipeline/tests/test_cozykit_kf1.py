"""Tests for the kit additions made for KF1 (unittest, no rendering).

    /opt/sunturn/venv/bin/python pipeline/tests/test_cozykit_kf1.py

cozykit/surface.py  metric PBR maps: deterministic bytes, normal map encodes a flat surface as
                    (0.5, 0.5, 1), height bumps tilt it the right way (OpenGL +Y), canvas / blit
                    keep texel density and register UVs, plaster_over hides the rubble's cavities.
cozykit/glass.py    the `glass` slot builder: an asset with glass exports alphaMode BLEND, no
                    emission, no extension, and validates (cinematic).
cozykit/prep.py     grade lowers chroma; cut removes faces in a fractional box; weld merges split
                    vertices; keep drops islands outside a box (in a subprocess with bpy).
cozykit/ingest.py   the prep hook: an intent with "prep" runs and is part of the source hash.
"""
import json
import os
import subprocess
import sys
import tempfile
import unittest

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
PIPELINE = os.path.dirname(HERE)
sys.path.insert(0, PIPELINE)

from cozykit import surface  # noqa: E402

PY = sys.executable


class SurfaceTests(unittest.TestCase):
    def test_deterministic_files(self):
        def make():
            at = surface.MapAtlas('tst_surface_det', px=128)
            m = at.region('r', (0, 0, 1, 1), 0, 0, 1.0, 1.0, seed=3)
            surface.rubble(m, size_m=0.2)
            surface.lime_wash(m)
            return at.files()
        a, b = make(), make()
        for k in ('base', 'normal', 'orm'):
            with open(a[k], 'rb') as f1, open(b[k], 'rb') as f2:
                self.assertEqual(f1.read(), f2.read(), k)
            self.assertTrue(os.path.basename(a[k]).startswith('tst_surface_det_'))

    def test_normal_flat_and_slope(self):
        flat = surface.normal_from_height(np.zeros((8, 8), np.float32), 100.0)
        self.assertTrue(np.allclose(flat, [0.5, 0.5, 1.0], atol=1e-6))
        # height rising toward +x (right) -> the normal tilts toward -x: R < 0.5
        h = np.tile(np.linspace(0, 0.01, 16, dtype=np.float32), (16, 1))
        n = surface.normal_from_height(h, 100.0)
        self.assertLess(n[8, 8, 0], 0.5)
        # height rising toward the top of the image (+v) -> normal tilts to -v: G < 0.5 (OpenGL +Y up)
        hv = np.tile(np.linspace(0.01, 0, 16, dtype=np.float32)[:, None], (1, 16))
        nv = surface.normal_from_height(hv, 100.0)
        self.assertLess(nv[8, 8, 1], 0.5)

    def test_canvas_blit_density_and_uv(self):
        at = surface.MapAtlas('tst_blit', px=256)
        cv = at.canvas(-1.0, 0.0, 2.0, 1.0, 100.0, seed=1)
        self.assertEqual((cv.w, cv.h), (200, 100))
        rect = at.blit('left', 0.0, 0.5, cv, -1.0, 0.0, 1.0, 1.0)
        self.assertAlmostEqual(rect[2] - rect[0], 100 / 256.0)
        u, v = at.uv('left', -0.5, 0.5)
        self.assertAlmostEqual(u, 50 / 256.0, places=5)
        self.assertAlmostEqual(v, 0.5 + 50 / 256.0, places=5)
        with self.assertRaises(ValueError):
            at.blit('too_big', 0.9, 0.9, cv, -1.0, 0.0, 2.0, 1.0)

    def test_plaster_hides_cavities(self):
        at = surface.MapAtlas('tst_plaster', px=128)
        m = at.region('r', (0, 0, 1, 1), 0, 0, 1.0, 1.0, seed=2)
        surface.rubble(m, size_m=0.15)
        self.assertLess(m.ao.min(), 0.9)
        surface.plaster_over(m, np.zeros_like(m.ao))
        self.assertGreater(m.ao.min(), 0.99)

    def test_library_chroma_ceiling(self):
        """Lime wash over rubble stays inside ART_DIRECTION 4.1 (98 % of texels C <= 0.065)."""
        at = surface.MapAtlas('tst_chroma', px=128)
        m = at.region('r', (0, 0, 1, 1), 0, 0, 1.0, 1.0, seed=4)
        surface.rubble(m)
        surface.lime_wash(m)
        surface.damp(m)
        c = np.clip(m.col, 0, 1)
        lin = np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)
        l = np.cbrt(0.4122214708 * lin[..., 0] + 0.5363325363 * lin[..., 1] + 0.0514459929 * lin[..., 2])
        mm = np.cbrt(0.2119034982 * lin[..., 0] + 0.6806995451 * lin[..., 1] + 0.1073969566 * lin[..., 2])
        s = np.cbrt(0.0883024619 * lin[..., 0] + 0.2817188376 * lin[..., 1] + 0.6299787005 * lin[..., 2])
        a = 1.9779984951 * l - 2.4285922050 * mm + 0.4505937099 * s
        b = 0.0259040371 * l + 0.7827717662 * mm - 0.8086757660 * s
        self.assertLessEqual(np.percentile(np.hypot(a, b), 98), 0.065)


BPY_SCRIPT = r'''
import json, os, sys, math
import bpy
sys.path.insert(0, %(pipeline)r)
from cozykit import geo, export, validate, prep, materials
from cozykit.registry import AssetSpec
out = %(out)r
res = {}
# glass: export and validate
geo.reset_scene()
spec = AssetSpec('tst_glass_pane', None, 'tst', __file__, 'prop_small', 'play', 'none', [], 12000, 'ground', None, None,
                 'cinematic')
m_op = materials.slot_material('opaque', color=(0.5, 0.5, 0.5))
from cozykit import glass
m_gl = glass.glass_material('glass', color=(0.72, 0.79, 0.74), rough=0.06)
mats = {'opaque': m_op, 'glass': m_gl}
a = geo.box('frame', (0.3, 0.05, 0.3), loc=(0, 0, 0.15), bevel=0.0, segs=1)
b = geo.box('pane', (0.2, 0.005, 0.2), loc=(0, -0.03, 0.15), bevel=0.0, segs=1, slot='glass')
geo.uv_fill(a, (0, 0, 1, 1)); geo.uv_fill(b, (0, 0, 1, 1))
ob = geo.merge([a, b], 'tst_glass_pane', mats)
r = export.export_asset(ob, spec, {}, {}, out)
rep = validate.check_file(r['glb'])
from cozykit import glb as glbmod
g = glbmod.read_glb(open(r['glb'], 'rb').read())
gm = [m for m in g.json['materials'] if m['name'] == 'glass'][0]
res['glass'] = {'ok': rep.ok, 'errors': rep.errors, 'alphaMode': gm.get('alphaMode'),
                'emissive': gm.get('emissiveFactor', [0, 0, 0]), 'ext': list(gm.get('extensions', {}))}
# prep: cut, weld, keep on a two-island mesh with a split seam
geo.reset_scene()
c1 = geo.box('c1', (1, 1, 1), loc=(0, 0, 0.5), bevel=0.0, segs=1)
c2 = geo.box('c2', (1, 1, 1), loc=(3, 0, 0.5), bevel=0.0, segs=1)
import bmesh
for o in (c1, c2):
    bm = bmesh.new(); bm.from_mesh(o.data)
    bmesh.ops.split_edges(bm, edges=bm.edges[:4]); bm.to_mesh(o.data); bm.free()
with bpy.context.temp_override(active_object=c1, selected_editable_objects=[c1, c2], selected_objects=[c1, c2]):
    bpy.ops.object.join()
log = []
n0 = len(c1.data.vertices)
prep.after_orient(c1, {'weld': 1e-5}, log)
res['weld'] = [n0, len(c1.data.vertices)]
f0 = len(c1.data.polygons)
prep.after_orient(c1, {'keep': [0, 0, 0, 0.4, 1, 1]}, log)
res['keep'] = [f0, len(c1.data.polygons)]
f1 = len(c1.data.polygons)
prep.after_orient(c1, {'cut': [[0, 0, 0.9, 1, 1, 1]]}, log)
res['cut'] = [f1, len(c1.data.polygons)]
json.dump(res, open(os.path.join(out, 'res.json'), 'w'), default=str)
'''


class BpyTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.out = tempfile.mkdtemp(prefix='tst_kf1_')
        script = os.path.join(cls.out, 'run.py')
        with open(script, 'w') as f:
            f.write(BPY_SCRIPT % {'pipeline': PIPELINE, 'out': cls.out})
        r = subprocess.run([PY, script], capture_output=True, text=True, timeout=300)
        p = os.path.join(cls.out, 'res.json')
        if not os.path.exists(p):
            raise RuntimeError(r.stdout[-3000:] + r.stderr[-3000:])
        with open(p) as f:
            cls.res = json.load(f)

    def test_glass_slot_exports_and_validates(self):
        g = self.res['glass']
        self.assertTrue(g['ok'], g['errors'])
        self.assertEqual(g['alphaMode'], 'BLEND')
        self.assertEqual(g['ext'], [])
        self.assertTrue(all(abs(v) < 1e-6 for v in g['emissive']))

    def test_prep_weld_keep_cut(self):
        n0, n1 = self.res['weld']
        self.assertEqual(n1, 16)                 # two cubes, 8 verts each, seams merged
        self.assertGreater(n0, n1)
        f0, f1 = self.res['keep']
        self.assertEqual((f0, f1), (12, 6))      # only the cube on the left is kept
        c0, c1 = self.res['cut']
        self.assertEqual(c0 - c1, 1)             # its top face is cut


class GradeTests(unittest.TestCase):
    def test_grade_lowers_chroma(self):
        """prep.grade_image on a saturated orange image lowers its chroma and keeps its size."""
        script = r'''
import io, sys, json
import bpy
import numpy as np
from PIL import Image
sys.path.insert(0, %r)
from cozykit import prep
im = Image.new('RGB', (16, 16), (220, 120, 40)); buf = io.BytesIO(); im.save(buf, 'PNG'); data = buf.getvalue()
b = bpy.data.images.new('t', 16, 16); b.pack(data=data, data_len=len(data)); b.source = 'FILE'
prep.grade_image(b, {'saturation': 0.4, 'value': 0.9})
out = Image.open(io.BytesIO(bytes(b.packed_file.data))).convert('RGB')
a = np.asarray(out, float)[8, 8]
print(json.dumps([float(x) for x in a]))
''' % PIPELINE
        r = subprocess.run([PY, '-c', script], capture_output=True, text=True, timeout=120)
        line = [l for l in r.stdout.splitlines() if l.startswith('[')]
        self.assertTrue(line, r.stdout[-2000:] + r.stderr[-2000:])
        rr, gg, bb = json.loads(line[-1])
        self.assertLess(rr - bb, 180 - 0)        # less spread than the input's 220 - 40
        self.assertLess(rr - bb, 120)


if __name__ == '__main__':
    unittest.main(verbosity=2)
