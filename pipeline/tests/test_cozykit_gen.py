# -*- coding: utf-8 -*-
"""The rework's generation rounds on the Linux side (docs/design/env/rework_generation_plan.json, "Linux-side work"
before round A): cozykit.ingest's cut step (cozykit/cut.py), its origins and its size check, the profile "gen", and the
explicit path by which a generated piece replaces a code-built stand-in under the id the game already draws.

    /opt/sunturn/venv/bin/python pipeline/tests/test_cozykit_gen.py

Synthetic sources are made in Blender (bpy, a separate process) so nothing depends on a generator: a wall made of many
faces with a picture (trim: clean planar ends; slices: a strip and a top band, pieces of their own), a hanging lamp
(a ring, a chain of links, a cap, a glass bulb: the glass into emit_bulb by a slot box, the chain made longer by
copies of its own links, the origin at its ring, a light socket at the glass) and a crate (the stand-in path, the
catalogue, the size check). Each ingest runs in its own process, as on the PC. About a minute.
Scratch: $SUNTURN_TEST_SCRATCH or /tmp/sunturn-gen-test (each run in its own folder, removed at the end).
"""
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

from cozykit import fxprops, glb, profile, validate  # noqa: E402

PY = sys.executable
SCRATCH = os.environ.get('SUNTURN_TEST_SCRATCH', '/tmp/sunturn-gen-test')
PROPS = os.path.join(REPO, 'Sunturn', 'SourceAssets', 'meshes', 'props')
INTENTS = os.path.join(REPO, 'Sunturn', 'SourceAssets', 'meshes', 'tripo_rework', '_cfg', 'roundA')
GAME_CATALOG = os.path.join(REPO, 'Sunturn', 'Content', 'Sunturn', 'Data', 'assets.json')

# Blender: the three synthetic sources (one material each, a base colour picture; written as plain GLB)
MAKE_SOURCES = r'''
import sys, math
import bpy, bmesh
import numpy as np
out = sys.argv[sys.argv.index('--') + 1]
from PIL import Image

def picture(path, seed):
    rng = np.random.default_rng(seed)
    a = (rng.random((64, 64, 3)) * 120 + 60).astype(np.uint8)
    Image.fromarray(a, 'RGB').save(path)
    return bpy.data.images.load(path)

def material(name, img):
    m = bpy.data.materials.new(name)
    nt = m.node_tree
    bs = next(n for n in nt.nodes if n.bl_idname == 'ShaderNodeBsdfPrincipled')
    ti = nt.nodes.new('ShaderNodeTexImage')
    ti.image = img
    nt.links.new(ti.outputs['Color'], bs.inputs['Base Color'])
    return m

def finish(ob, mat):
    me = ob.data
    if not me.uv_layers:
        me.uv_layers.new(name='UVMap')
    uv = me.uv_layers[0]
    for poly in me.polygons:
        for li in poly.loop_indices:
            co = me.vertices[me.loops[li].vertex_index].co
            uv.data[li].uv = (co.x * 0.37 + co.y * 0.11, co.z * 0.41)
    me.materials.clear()
    me.materials.append(mat)

def export(path, ob):
    for o in bpy.context.scene.objects:
        o.select_set(o == ob)
    bpy.ops.export_scene.gltf(filepath=path, export_format='GLB', use_selection=True)

def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)

# a wall 6 x 0.6 x 6 m of many faces (x right, y depth, z up), its ends ragged by a few centimetres
reset()
bm = bmesh.new()
bmesh.ops.create_cube(bm, size=1.0)
bmesh.ops.scale(bm, vec=(6.0, 0.6, 6.0), verts=bm.verts)
bmesh.ops.translate(bm, vec=(0.0, 0.0, 3.0), verts=bm.verts)
bmesh.ops.subdivide_edges(bm, edges=bm.edges[:], cuts=11, use_grid_fill=True)
for v in bm.verts:
    if abs(v.co.x) > 2.99:
        v.co.x += 0.04 * math.sin(v.co.z * 5.0) * (1 if v.co.x > 0 else -1)
me = bpy.data.meshes.new('wall')
bm.to_mesh(me)
ob = bpy.data.objects.new('wall', me)
bpy.context.scene.collection.objects.link(ob)
finish(ob, material('stone', picture(out + '/wall.png', 1)))
export(out + '/wall.glb', ob)

# a hanging lamp, 0.6 m: a ring at the top, a chain of four links, a cap, a glass bulb under it
reset()
parts = []
bpy.ops.mesh.primitive_torus_add(major_radius=0.03, minor_radius=0.006, location=(0, 0, 0.57), rotation=(math.pi / 2, 0, 0))
parts.append(bpy.context.active_object)
for k in range(4):
    bpy.ops.mesh.primitive_torus_add(major_radius=0.025, minor_radius=0.005, location=(0, 0, 0.52 - k * 0.045),
                                     rotation=(math.pi / 2, 0, (math.pi / 2) * (k % 2)))
    parts.append(bpy.context.active_object)
bpy.ops.mesh.primitive_cylinder_add(radius=0.07, depth=0.05, location=(0, 0, 0.30))
parts.append(bpy.context.active_object)
bpy.ops.mesh.primitive_uv_sphere_add(radius=0.1, location=(0, 0, 0.13))
parts.append(bpy.context.active_object)
for o in parts:
    o.select_set(True)
bpy.context.view_layer.objects.active = parts[0]
bpy.ops.object.join()
lamp = bpy.context.active_object
lamp.name = 'lamp'
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
finish(lamp, material('brass', picture(out + '/lamp.png', 2)))
export(out + '/lamp.glb', lamp)

# a crate 0.77 m
reset()
bpy.ops.mesh.primitive_cube_add(size=0.77, location=(0, 0, 0.385))
crate = bpy.context.active_object
crate.name = 'crate'
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
finish(crate, material('wood', picture(out + '/crate.png', 3)))
export(out + '/crate.glb', crate)
print('sources written')
'''


def sidecar(root, set_name, aid):
    with open(os.path.join(root, 'Sunturn', 'SourceAssets', 'meshes', set_name, aid + '.asset.json'),
              encoding='utf-8') as f:
        return json.load(f)


def positions(root, set_name, aid):
    """Every vertex of a written GLB in scene space S (x, up, depth)."""
    import numpy as np
    g = glb.read_glb(os.path.join(root, 'Sunturn', 'SourceAssets', 'meshes', set_name, aid + '.glb'))
    pts = []
    for prim in g.json['meshes'][0]['primitives']:
        pos, _ = g.accessor(prim['attributes']['POSITION'])
        a = np.asarray(pos, dtype=np.float64).reshape(-1, 3)
        a[:, 2] = -a[:, 2]
        pts.append(a)
    return np.concatenate(pts)


class GenTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        os.makedirs(SCRATCH, exist_ok=True)
        cls.tmp = tempfile.mkdtemp(prefix='gen_', dir=SCRATCH)
        cls.src = os.path.join(cls.tmp, 'src')
        os.makedirs(cls.src)
        script = os.path.join(cls.tmp, 'make_sources.py')
        with open(script, 'w', encoding='utf-8') as f:
            f.write(MAKE_SOURCES)
        r = subprocess.run([PY, script, '--', cls.src], capture_output=True, text=True, timeout=300)
        if r.returncode != 0 or not os.path.exists(os.path.join(cls.src, 'crate.glb')):
            raise RuntimeError('synthetic sources failed: ' + (r.stdout + r.stderr)[-3000:])
        cls.env = dict(os.environ, COZYKIT_CACHE=os.path.join(cls.tmp, 'cache'))

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, ignore_errors=True)

    def ingest(self, name, intent, root, *flags):
        ip = os.path.join(self.tmp, '%s_%s.json' % (name, os.path.basename(root)))
        with open(ip, 'w', encoding='utf-8') as f:
            json.dump(intent, f)
        r = subprocess.run([PY, '-m', 'cozykit.ingest', os.path.join(self.src, name + '.glb'), '--intent', ip,
                            '--out', root] + list(flags), cwd=PIPELINE, env=self.env, capture_output=True, text=True,
                           timeout=300)
        return r.returncode, r.stdout + r.stderr

    def root(self, name):
        d = os.path.join(self.tmp, name)
        os.makedirs(os.path.join(d, 'Sunturn', 'Content', 'Sunturn', 'Data'), exist_ok=True)
        return d

    # ------------------------------------------------------------------------------------------------
    def test_profile_gen(self):
        P = profile.get('gen')
        self.assertEqual(P.size_hard_kb, 8192)              # every file of a generation round in git under 8 MB
        self.assertEqual(P.tex_max_px, 2048)
        self.assertEqual(P.max_slots, 4)
        for cat, n in (('building', 100000), ('landform', 100000), ('hero_prop', 100000), ('prop_medium', 60000),
                       ('prop_small', 30000)):
            self.assertEqual(P.budgets[cat], n, cat)
        for kind in ('baseColorTexture', 'normalTexture', 'metallicRoughnessTexture', 'occlusionTexture',
                     'emissiveTexture'):
            self.assertEqual(P.texture_kinds[kind], 'allow')

    def test_wall_trim_and_slices(self):
        root = self.root('wall')
        intent = {'id': 'pk_mem_tst_wall', 'set': 'mem', 'profile': 'gen', 'category': 'building',
                  'size': {'axis': 'length', 'metres': 6.0}, 'texture_px': 256,
                  'trim': [0.02, 0.0, 0.0, 0.98, 1.0, 1.0],
                  'slices': [{'id': 'pk_mem_tst_wall_strip', 'box': [0.4, 0.0, 0.0, 0.6, 1.0, 1.0]},
                             {'id': 'pk_mem_tst_wall_band', 'box': [0.0, 0.0, 0.8, 1.0, 1.0, 1.0],
                              'notes': 'the wall\'s top band'}],
                  'notes': 'a synthetic wall'}
        rc, out = self.ingest('wall', intent, root, '--no-catalog')
        self.assertEqual(rc, 0, out)
        self.assertIn('prep: trim: cut to', out)
        sc = sidecar(root, 'mem', 'pk_mem_tst_wall')
        self.assertEqual(sc['profile'], 'gen')
        self.assertEqual(sc['slices'], ['pk_mem_tst_wall_strip', 'pk_mem_tst_wall_band'])
        self.assertNotIn('standin', sc)
        # trimmed to 96 % of its 6 m: both ends planar (every vertex at or inside the cut, many exactly on it)
        p = positions(root, 'mem', 'pk_mem_tst_wall')
        self.assertAlmostEqual(sc['size'][0], 5.76, delta=0.01)
        for end in (p[:, 0].min(), p[:, 0].max()):
            on = (abs(p[:, 0] - end) < 1e-4).sum()
            self.assertGreater(on, 20, 'the cut end at x %.3f is not a clean plane' % end)
        self.assertAlmostEqual(p[:, 0].min(), -p[:, 0].max(), delta=0.01)    # the origin at the footprint's middle
        self.assertAlmostEqual(p[:, 1].min(), 0.0, delta=1e-4)
        # the strip: a fifth of the trimmed wall, its full height, a piece of its own on the ground
        st = sidecar(root, 'mem', 'pk_mem_tst_wall_strip')
        self.assertEqual(st['slice_of'], 'pk_mem_tst_wall')
        self.assertEqual(st['box'], [0.4, 0.0, 0.0, 0.6, 1.0, 1.0])
        self.assertAlmostEqual(st['size'][0], 5.76 * 0.2, delta=0.01)
        self.assertAlmostEqual(st['size'][1], sc['size'][1], delta=0.01)
        self.assertEqual(st['origin'], 'ground')
        self.assertEqual(st['bounds']['min'][1], 0)
        self.assertEqual(st['materials'], sc['materials'])
        # the band: its top fifth, standing on the ground (the builder lifts it to the vault)
        bd = sidecar(root, 'mem', 'pk_mem_tst_wall_band')
        self.assertAlmostEqual(bd['size'][1], 0.2 * sc['size'][1], delta=0.01)
        self.assertEqual(bd['notes'], "the wall's top band")
        for aid in ('pk_mem_tst_wall', 'pk_mem_tst_wall_strip', 'pk_mem_tst_wall_band'):
            rep = validate.check_file(os.path.join(root, 'Sunturn', 'SourceAssets', 'meshes', 'mem', aid + '.glb'))
            self.assertTrue(rep.ok, (aid, rep.errors))
            self.assertEqual(rep.profile, 'gen')
        # the same picture bytes in the piece and its slices (one encode)
        imgs = {}
        for aid in ('pk_mem_tst_wall', 'pk_mem_tst_wall_strip'):
            g = glb.read_glb(os.path.join(root, 'Sunturn', 'SourceAssets', 'meshes', 'mem', aid + '.glb'))
            imgs[aid] = sorted(g.image_bytes(i) for i in range(len(g.json['images'])))
        self.assertEqual(imgs['pk_mem_tst_wall'], imgs['pk_mem_tst_wall_strip'])
        # unchanged: skipped as a whole, the slices with it
        rc, out = self.ingest('wall', intent, root, '--no-catalog')
        self.assertEqual(rc, 0, out)
        self.assertIn('skip  pk_mem_tst_wall (unchanged): slices pk_mem_tst_wall_strip, pk_mem_tst_wall_band', out)

    def test_hanging_lamp_glass_chain_top_and_socket(self):
        root = self.root('lamp')
        intent = {'id': 'pk_prop_tst_bulb', 'set': 'props', 'profile': 'gen', 'category': 'prop_small',
                  'size': {'axis': 'height', 'metres': 0.6}, 'texture_px': 128, 'origin': 'top',
                  'slot_boxes': [{'box': [0.0, 0.0, 0.0, 1.0, 1.0, 0.4], 'slot': 'emit_bulb'}], 'emit': 4.0,
                  'slots': {'*': 'opaque_brass'},
                  'repeat': {'band': [0.62, 0.92], 'slot_at_m': {'slot': 'emit_bulb', 'metres': 1.2}},
                  'socket_at_slot': {'light_bulb': {'slot': 'emit_bulb', 'color': '#ffb060', 'cd': 12, 'radius': 5}},
                  'sockets': {'hang': {'pos': [0, 0, 0]}}}
        rc, out = self.ingest('lamp', intent, root, '--no-catalog')
        self.assertEqual(rc, 0, out)
        sc = sidecar(root, 'props', 'pk_prop_tst_bulb')
        self.assertEqual(sc['materials'], ['opaque_brass', 'emit_bulb'])
        self.assertEqual(sc['origin'], 'custom')
        self.assertIn('top', sc['origin_at'])
        # the top at the origin, hanging down: 0.6 m and the chain's copies (the band 0.18 m, four copies: 0.72 m; the
        # band's own faces whole, nothing stretched: the height is exactly the two)
        self.assertAlmostEqual(sc['bounds']['max'][1], 0.0, delta=1e-3)
        self.assertIn('repeat: band [0.62, 0.92] copied 4 times, 0.720 m added', out)
        self.assertAlmostEqual(sc['size'][1], 0.6 + 0.72, delta=0.005)
        # the light at the glass, where the view draws it: 1.2 m under the hang point (within half a band), on the axis
        light = sc['sockets']['light_bulb']
        self.assertAlmostEqual(light['pos'][1], -1.2, delta=0.09)
        self.assertAlmostEqual(light['pos'][0], 0.0, delta=0.01)
        self.assertEqual(light['color'], '#ffb060')
        self.assertEqual(sc['sockets']['hang']['pos'], [0, 0, 0])
        # the glass glows with its own picture at 4 nits; the brass is lit
        g = glb.read_glb(os.path.join(root, 'Sunturn', 'SourceAssets', 'meshes', 'props', 'pk_prop_tst_bulb.glb'))
        mats = {m['name']: m for m in g.json['materials']}
        self.assertEqual(mats['emit_bulb']['extensions']['KHR_materials_emissive_strength']['emissiveStrength'], 4.0)
        self.assertIn('emissiveTexture', mats['emit_bulb'])
        self.assertNotIn('emissiveTexture', mats['opaque_brass'])
        # one base picture for both slots (the slot box shares its piece's pictures)
        self.assertEqual(len(g.json['images']), 1)
        rep = validate.check_file(os.path.join(root, 'Sunturn', 'SourceAssets', 'meshes', 'props', 'pk_prop_tst_bulb.glb'))
        self.assertTrue(rep.ok, rep.errors)

    def test_a_generated_piece_replaces_the_stand_in_explicitly(self):
        root = self.root('crate')
        props = os.path.join(root, 'Sunturn', 'SourceAssets', 'meshes', 'props')
        os.makedirs(props)
        for ext in ('.glb', '.asset.json'):
            shutil.copyfile(os.path.join(PROPS, 'pk_prop_crate' + ext), os.path.join(props, 'pk_prop_crate' + ext))
        shutil.copyfile(GAME_CATALOG, os.path.join(root, 'Sunturn', 'Content', 'Sunturn', 'Data', 'assets.json'))
        with open(os.path.join(props, 'pk_prop_crate.asset.json'), encoding='utf-8') as f:
            standin = json.load(f)
        self.assertIs(standin['standin'], True)
        intent = {'id': 'pk_prop_crate', 'set': 'props', 'profile': 'gen', 'category': 'prop_small',
                  'size': {'axis': 'height', 'metres': 0.76}, 'texture_px': 128, 'tags': ['props', 'breakable', 'crate'],
                  'expect': {'size': [0.77, 0.76, 0.77], 'tolerance': 0.2},
                  'notes': 'the breakable crate, generated (round A)'}
        # 1. without the word: refused, nothing written
        rc, out = self.ingest('crate', intent, root)
        self.assertEqual(rc, 1, out)
        self.assertIn('holds a code-built stand-in (pipeline/cozykit/fxprops.py, "standin": true): write '
                      '"replaces_standin": true', out)
        with open(os.path.join(props, 'pk_prop_crate.asset.json'), encoding='utf-8') as f:
            self.assertEqual(json.load(f), standin)
        # 2. a size the view does not expect (a door turned the wrong way): refused, nothing written
        wrong = dict(intent, replaces_standin=True, expect={'size': [0.31, 0.76, 0.77], 'note': 'the leaf is edge-on'})
        rc, out = self.ingest('crate', wrong, root)
        self.assertEqual(rc, 1, out)
        self.assertIn('off on x', out)
        self.assertIn('check the yaw', out)
        with open(os.path.join(props, 'pk_prop_crate.asset.json'), encoding='utf-8') as f:
            self.assertEqual(json.load(f), standin)
        # 3. with it: the generated crate in place of the stand-in, recorded, the catalogue's entry the new one
        rc, out = self.ingest('crate', dict(intent, replaces_standin=True), root)
        self.assertEqual(rc, 0, out)
        self.assertIn('expect: size 0.760 x 0.760 x 0.760 m (the view expects 0.770 x 0.760 x 0.770, tolerance 20 %)', out)
        self.assertIn('replaces the code-built stand-in (pipeline/cozykit/fxprops.py, glb %s)' % standin['glb_sha1'], out)
        sc = sidecar(root, 'props', 'pk_prop_crate')
        self.assertNotIn('standin', sc)
        self.assertNotIn('standin', sc['tags'])
        self.assertEqual(sc['replaces'], {'standin': 'pipeline/cozykit/fxprops.py', 'glb_sha1': standin['glb_sha1'],
                                          'profile': 'kit'})
        self.assertEqual(sc['profile'], 'gen')
        self.assertNotEqual(sc['glb_sha1'], standin['glb_sha1'])
        self.assertEqual(sc['origin'], 'ground')
        with open(os.path.join(root, 'Sunturn', 'Content', 'Sunturn', 'Data', 'assets.json'), encoding='utf-8') as f:
            cat = json.load(f)['assets']
        with open(GAME_CATALOG, encoding='utf-8') as f:
            before = json.load(f)['assets']
        self.assertEqual(cat['pk_prop_crate']['tris'], sc['triangles'])
        self.assertEqual(cat['pk_prop_crate']['category'], 'prop_small')
        self.assertEqual(cat['pk_prop_crate']['materials'], sc['materials'])
        self.assertNotEqual(cat['pk_prop_crate'], before['pk_prop_crate'])
        for aid, e in before.items():                     # every other entry as it was
            if aid != 'pk_prop_crate' and not aid.startswith('pk_'):
                self.assertEqual(cat[aid], e, aid)
        # 4. fitted again: still no stand-in, the record kept
        rc, out = self.ingest('crate', dict(intent, replaces_standin=True, notes='fitted again'), root, '--no-catalog')
        self.assertEqual(rc, 0, out)
        self.assertEqual(sidecar(root, 'props', 'pk_prop_crate')['replaces'], sc['replaces'])
        # 5. the stand-ins' builder never writes over it (python -m cozykit.fxprops props)
        with open(os.path.join(props, 'pk_prop_crate.glb'), 'rb') as f:
            glb_now = f.read()
        lines = []
        done, errors = fxprops.build('props', ['pk_prop_crate', 'pk_prop_barrel'], root, True, False, lines.append)
        self.assertEqual(errors, [])
        self.assertTrue(any(l.startswith('kept  pk_prop_crate ') and 'a generated piece holds this id' in l
                            for l in lines), lines)
        with open(os.path.join(props, 'pk_prop_crate.glb'), 'rb') as f:
            self.assertEqual(f.read(), glb_now)
        self.assertNotIn('standin', sidecar(root, 'props', 'pk_prop_crate'))
        self.assertIs(sidecar(root, 'props', 'pk_prop_barrel')['standin'], True)     # the others are built as before
        with open(os.path.join(root, 'Sunturn', 'Content', 'Sunturn', 'Data', 'assets.json'), encoding='utf-8') as f:
            self.assertEqual(json.load(f)['assets']['pk_prop_crate']['tris'], sc['triangles'])

    def test_round_a_intents_follow_the_plan(self):
        """Sunturn/SourceAssets/meshes/tripo_rework/_cfg/roundA/<id>.json: one intent per piece of round A, as the
        plan fits it (set, category, measure), with what the game needs of a piece that keeps a drawn id."""
        with open(os.path.join(REPO, 'docs', 'design', 'env', 'rework_generation_plan.json'), encoding='utf-8') as f:
            plan = json.load(f)
        order = [r for r in plan['rounds'] if r['id'] == 'A'][0]['order']
        assets = {a['id']: a for a in plan['assets']}
        self.assertEqual(len(order), 21)
        self.assertEqual(sorted(f[:-5] for f in os.listdir(INTENTS) if f.endswith('.json')), sorted(order))
        P = profile.get('gen')
        sets = {'prop': 'props', 'ege': 'env', 'mem': 'mem'}
        meshes = os.path.join(REPO, 'Sunturn', 'SourceAssets', 'meshes')
        existing = set()
        for s in os.listdir(meshes):
            if os.path.isdir(os.path.join(meshes, s)):
                existing |= {f[:-4] for f in os.listdir(os.path.join(meshes, s)) if f.endswith('.glb')}
        ids = set()
        for aid in order:
            with open(os.path.join(INTENTS, aid + '.json'), encoding='utf-8') as f:
                it = json.load(f)
            fit = assets[aid]['fit']['ingest']
            self.assertEqual(it['id'], aid)
            self.assertEqual(it['set'], sets[assets[aid]['set']], aid)
            self.assertEqual(it['profile'], 'gen', aid)
            self.assertEqual(it['category'], fit['category'], aid)
            self.assertEqual(it['size'], {'axis': fit['axis'], 'metres': fit['metres']}, aid)
            self.assertLessEqual(it['budget'], P.budgets[it['category']], aid)
            self.assertEqual(it['budget'], assets[aid]['settings']['face_limit'], aid)
            self.assertEqual(it['texture_px'], 2048)
            self.assertIn('expect', it, aid)
            self.assertEqual(len(it['expect']['size']), 3)
            # a prop that holds a code-built stand-in in the repository replaces it explicitly; a new id needs nothing
            standin = os.path.join(PROPS, aid + '.asset.json')
            if os.path.exists(standin):
                with open(standin, encoding='utf-8') as f:
                    self.assertIs(json.load(f)['standin'], True, aid)
                self.assertIs(it.get('replaces_standin'), True, aid)
                self.assertNotIn('standin', it['tags'])
            else:
                self.assertNotIn('replaces_standin', it, aid)
                if aid.startswith(('pk_ege_', 'pk_mem_')):
                    self.assertNotIn(aid, existing)                     # a new id: nothing of it is in the repository
            ids.add(aid)
            for s in it.get('slices', []):
                self.assertTrue(s['id'].startswith(aid + '_'), s['id'])
                self.assertNotIn(s['id'], ids)
                self.assertNotIn(s['id'], existing)
                self.assertNotIn(s['id'], order)
                ids.add(s['id'])
        # the view's conventions: the gear is walked on its top, the bulb hangs from its ring with its light 1.2 m down
        def load(aid):
            with open(os.path.join(INTENTS, aid + '.json'), encoding='utf-8') as f:
                return json.load(f)
        self.assertEqual(load('pk_prop_gear_platform')['origin'], 'top')
        bulb = load('pk_prop_pogo_bulb')
        self.assertEqual(bulb['origin'], 'top')
        self.assertEqual(bulb['repeat']['slot_at_m'], {'slot': 'emit_bulb', 'metres': 1.2})
        self.assertEqual(bulb['socket_at_slot']['light_bulb']['slot'], 'emit_bulb')
        self.assertEqual(load('pk_prop_ground_lamp')['sockets']['light_port']['pos'], [0, 0.45, 0])
        self.assertEqual(load('pk_prop_plate_door')['expect']['size'], [0.31, 2.99, 1.24])     # edge-on to the camera

    def test_round_a_intents_run(self):
        """The crate's and the pogo bulb's own intents through the ingest (on the synthetic crate and lamp), over copies
        of their code-built stand-ins: replaced, as the view draws them."""
        root = self.root('round_a')
        props = os.path.join(root, 'Sunturn', 'SourceAssets', 'meshes', 'props')
        os.makedirs(props)
        for aid in ('pk_prop_crate', 'pk_prop_pogo_bulb'):
            for ext in ('.glb', '.asset.json'):
                shutil.copyfile(os.path.join(PROPS, aid + ext), os.path.join(props, aid + ext))
        for name, aid in (('crate', 'pk_prop_crate'), ('lamp', 'pk_prop_pogo_bulb')):
            r = subprocess.run([PY, '-m', 'cozykit.ingest', os.path.join(self.src, name + '.glb'), '--intent',
                                os.path.join(INTENTS, aid + '.json'), '--out', root, '--no-catalog'], cwd=PIPELINE,
                               env=self.env, capture_output=True, text=True, timeout=300)
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            sc = sidecar(root, 'props', aid)
            self.assertNotIn('standin', sc)
            self.assertEqual(sc['replaces']['standin'], 'pipeline/cozykit/fxprops.py')
            self.assertEqual(sc['generator'], 'Sunturn/SourceAssets/meshes/tripo_rework/_cfg/roundA/%s.json' % aid)
        bulb = sidecar(root, 'props', 'pk_prop_pogo_bulb')
        self.assertEqual(bulb['materials'], ['opaque_brass', 'emit_bulb'])
        self.assertAlmostEqual(bulb['sockets']['light_bulb']['pos'][1], -1.2, delta=0.1)
        self.assertAlmostEqual(bulb['bounds']['max'][1], 0.0, delta=1e-3)

    def test_a_pk_piece_names_its_set(self):
        root = self.root('noset')
        rc, out = self.ingest('crate', {'id': 'pk_ege_tst', 'profile': 'gen', 'category': 'prop_small'}, root,
                              '--no-catalog')
        self.assertEqual(rc, 1, out)
        self.assertIn('a pk_ piece names its set', out)


class RoundCheckTests(unittest.TestCase):
    """tools/gen_round_check.py, the PC's check before the round's import (the plan's section 11, checks 1 and 2): an id
    of the round already in another meshes folder or placed elsewhere by gen_manifest.json stops the round (exit 2); a
    prop's own code-built entry under Gen/Props/<id>/ does not; the chapters' scenery is listed with its maker."""

    TOOL = os.path.join(REPO, 'tools', 'gen_round_check.py')

    def setUp(self):
        os.makedirs(SCRATCH, exist_ok=True)
        self.tmp = tempfile.mkdtemp(prefix='roundcheck_', dir=SCRATCH)
        self.meshes = os.path.join(self.tmp, 'meshes')
        cfg = os.path.join(self.meshes, 'tripo_rework', '_cfg', 'roundA')
        os.makedirs(cfg)
        for aid in ('pk_ege_balcony', 'pk_prop_crate'):
            shutil.copyfile(os.path.join(INTENTS, aid + '.json'), os.path.join(cfg, aid + '.json'))
        self.data = os.path.join(self.tmp, 'data')
        os.makedirs(self.data)
        with open(os.path.join(self.data, 'probe_feel.json'), 'w', encoding='utf-8') as f:
            json.dump({'statics': [{'asset': 'pk_ege_terrace_4m', 'pos': [0, 0, 0]},
                                   {'asset': 'shape_cube', 'pos': [0, 0, 0]}]}, f)
        for folder, aid, sc in (('props', 'pk_prop_crate', {'format': 'cozykit-sidecar/1', 'standin': True,
                                                            'generator': 'pipeline/cozykit/fxprops.py'}),
                                ('kit_scenery', 'pk_ege_terrace_4m', None)):
            os.makedirs(os.path.join(self.meshes, folder), exist_ok=True)
            with open(os.path.join(self.meshes, folder, aid + '.glb'), 'wb') as f:
                f.write(b'glTF')
            if sc:
                with open(os.path.join(self.meshes, folder, aid + '.asset.json'), 'w', encoding='utf-8') as f:
                    json.dump(sc, f)
        self.manifest = os.path.join(self.data, 'gen_manifest.json')
        self.write_manifest({'pk_prop_crate': '/Game/Sunturn/Gen/Props/pk_prop_crate/pk_prop_crate.pk_prop_crate',
                             'pk_ege_terrace_4m': '/Game/Sunturn/Gen/Kit/pk_ege_terrace_4m/a.a'})

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def write_manifest(self, paths):
        with open(self.manifest, 'w', encoding='utf-8') as f:
            json.dump({'version': 1, 'meshes': {k: {'path': v, 'slots': ['opaque'], 'bounds_cm': [0, 0, 0, 1, 1, 1]}
                                                for k, v in paths.items()}}, f)

    def run_tool(self):
        p = subprocess.run([sys.executable, '-I', self.TOOL, '--round', 'A', '--meshes', self.meshes, '--data', self.data,
                            '--manifest', self.manifest], capture_output=True, text=True, encoding='utf-8')
        return p.returncode, p.stdout + p.stderr

    def test_clean_round(self):
        rc, out = self.run_tool()
        self.assertEqual(rc, 0, out)
        self.assertIn('round A: 3 ids (env 2, props 1)', out)          # the balcony, its crop, the crate
        self.assertIn('| pk_ege_terrace_4m | 1 | kit_scenery | - | - | /Game/Sunturn/Gen/Kit |', out)
        self.assertIn('by folder: kit_scenery 1', out)
        self.assertIn('TAMAM', out)

    def test_collisions_stop_the_round(self):
        # a balcony already among the PC's scenery, and its crop placed by a hand import in Gen/Kit
        os.makedirs(os.path.join(self.meshes, 'kit_world'))
        with open(os.path.join(self.meshes, 'kit_world', 'pk_ege_balcony.glb'), 'wb') as f:
            f.write(b'glTF')
        self.write_manifest({'pk_ege_balcony_crop': '/Game/Sunturn/Gen/Kit/pk_ege_balcony_crop/a.a'})
        rc, out = self.run_tool()
        self.assertEqual(rc, 2, out)
        self.assertIn('COLLISION pk_ege_balcony: a .glb of this name is already in meshes/kit_world', out)
        self.assertIn('COLLISION pk_ege_balcony_crop: gen_manifest.json already places it at '
                      '/Game/Sunturn/Gen/Kit/pk_ege_balcony_crop/a.a', out)
        self.assertIn('DUR:', out)


if __name__ == '__main__':
    unittest.main()
