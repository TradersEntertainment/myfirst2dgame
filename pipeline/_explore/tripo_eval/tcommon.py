"""Shared helpers for the Tripo evaluation: import a decoded (plain) Tripo GLB into Blender,
re-orient it into our authoring space, scale it to its true size, and switch its material
between looks. Only parses the files; nothing from them is executed.

Our authoring space (TECH_SPEC 3): Blender, +Z up, the asset's front faces -Y (the camera),
origin on the ground at the footprint centre, 1 unit = 1 m.
Blender's glTF importer maps glTF (x, y, z) -> Blender (x, -z, y).
"""
import json
import math
import os

import bpy
import numpy as np
from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
DEC = '/tmp/sunturn-tripo-eval2/dec'
TEST = os.path.normpath(os.path.join(HERE, '..', 'tripo_test'))

# Per asset: true size, and the yaw (degrees about +Z, applied after import) that turns the
# model's face toward -Y. Facings were read off orient.jpg (four-side renders of each file).
# 'axis' is what the true size measures: height (z) or length (longest horizontal side).
INTENT = json.load(open(os.path.join(HERE, 'intent.json')))


def import_plain(path, name=None):
    """Import one plain GLB, return its single mesh object with transforms applied."""
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=path)
    new = [o for o in bpy.data.objects if o not in before]
    meshes = [o for o in new if o.type == 'MESH']
    assert len(meshes) == 1, f'{path}: {len(meshes)} meshes'
    ob = meshes[0]
    ob.data.transform(ob.matrix_world)
    ob.matrix_world = Matrix.Identity(4)
    ob.parent = None
    ob.rotation_mode = 'XYZ'   # the importer leaves objects in QUATERNION mode: rotation_euler would be ignored
    for o in new:
        if o is not ob:
            bpy.data.objects.remove(o, do_unlink=True)
    if name:
        ob.name = name
    return ob


def bounds(ob):
    n = len(ob.data.vertices)
    co = np.empty(n * 3, np.float32)
    ob.data.vertices.foreach_get('co', co)
    co = co.reshape(-1, 3)
    return co.min(0), co.max(0)


def shoulder_height(ob, lo, hi):
    """Height of the back of a four-legged animal facing -Y (head at the -Y end): the median of
    the top heights of 20 slabs across its length, taken over the rear torso (50-85 % of the
    length), which skips the head, ears and tail."""
    n = len(ob.data.vertices)
    co = np.empty(n * 3, np.float32)
    ob.data.vertices.foreach_get('co', co)
    co = co.reshape(-1, 3)
    e = np.linspace(lo[1], hi[1], 21)
    tops = [co[(co[:, 1] >= e[i]) & (co[:, 1] < e[i + 1]), 2].max() for i in range(10, 17)
            if ((co[:, 1] >= e[i]) & (co[:, 1] < e[i + 1])).any()]
    return float(np.median(tops) - lo[2])


def normalise(ob, yaw_deg, axis, metres):
    """Rotate the face toward -Y, scale to true size, origin on the ground at footprint centre."""
    ob.data.transform(Matrix.Rotation(math.radians(yaw_deg), 4, 'Z'))
    lo, hi = bounds(ob)
    size = hi - lo
    if axis == 'shoulder':
        s = metres / shoulder_height(ob, lo, hi)
    else:
        s = metres / (size[2] if axis == 'height' else max(size[0], size[1]))
    c = (lo + hi) / 2
    ob.data.transform(Matrix.Scale(s, 4) @ Matrix.Translation((-c[0], -c[1], -lo[2])))
    ob.data.update()
    return s


def load_asset(asset, variant, name=None):
    it = INTENT[asset]
    ob = import_plain(os.path.join(DEC, f'{asset}__{variant}.glb'), name or f'{asset}_{variant}')
    yaw = it['yaw'].get(variant, it['yaw'].get('default', 0.0)) if isinstance(it['yaw'], dict) else it['yaw']
    normalise(ob, yaw, it['axis'], it['metres'])
    return ob


def principled(mat):
    return next(n for n in mat.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')


def base_image(mat):
    bs = principled(mat)
    stack = [l.from_node for l in bs.inputs['Base Color'].links]
    while stack:
        n = stack.pop()
        if n.type == 'TEX_IMAGE':
            return n.image
        for i in n.inputs:
            stack.extend(l.from_node for l in i.links)
    return None


def set_look(ob, look, rough=0.85, normal_strength=0.3):
    """look: 'as_is' | 'matte' (rough 0.85, metal 0, normal map weakened) | 'matte_nonormal' |
    'nonormal' (as is but without the normal map) | 'flat' (base colour as emission only)."""
    src = ob.data.materials[0]
    if look == 'as_is':
        return src
    m = src.copy()
    m.name = f'{src.name}_{look}'
    ob.data.materials[0] = m
    nt = m.node_tree
    bs = principled(m)
    if look in ('matte', 'matte_nonormal'):
        for name in ('Roughness', 'Metallic'):
            for l in list(bs.inputs[name].links):
                nt.links.remove(l)
        bs.inputs['Roughness'].default_value = rough
        bs.inputs['Metallic'].default_value = 0.0
    if look in ('nonormal', 'matte_nonormal'):
        for l in list(bs.inputs['Normal'].links):
            nt.links.remove(l)
    if look == 'matte':
        for n in nt.nodes:
            if n.type == 'NORMAL_MAP':
                n.inputs['Strength'].default_value = normal_strength
    if look == 'flat':
        img = base_image(m)
        for n in list(nt.nodes):
            if n.type not in ('TEX_IMAGE', 'OUTPUT_MATERIAL', 'TEX_COORD', 'UVMAP') or (n.type == 'TEX_IMAGE' and n.image != img):
                nt.nodes.remove(n)
        out = next(n for n in nt.nodes if n.type == 'OUTPUT_MATERIAL')
        tx = next(n for n in nt.nodes if n.type == 'TEX_IMAGE')
        em = nt.nodes.new('ShaderNodeEmission')
        nt.links.new(tx.outputs['Color'], em.inputs['Color'])
        nt.links.new(em.outputs['Emission'], out.inputs['Surface'])
    return m


def studio_world(strength=1.0, color=(0.5, 0.5, 0.5)):
    w = bpy.data.worlds.new('studio')
    bpy.context.scene.world = w
    bg = w.node_tree.nodes.get('Background')
    bg.inputs['Color'].default_value = (*color, 1)
    bg.inputs['Strength'].default_value = strength
    return w


def cycles(res, samples, threads=2, view='Standard', exposure=0.0, look=None):
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    sc.render.threads_mode = 'FIXED'
    sc.render.threads = threads
    sc.render.resolution_x, sc.render.resolution_y = res
    sc.render.resolution_percentage = 100
    sc.render.image_settings.file_format = 'PNG'
    sc.view_settings.view_transform = view
    if look:
        sc.view_settings.look = look
    sc.view_settings.exposure = exposure


def camera(loc, target, lens=50.0, ortho=None, name='cam'):
    cd = bpy.data.cameras.new(name)
    if ortho:
        cd.type = 'ORTHO'
        cd.ortho_scale = ortho
    else:
        cd.lens = lens
    cd.clip_start = 0.01
    cd.clip_end = 500
    ob = bpy.data.objects.new(name, cd)
    bpy.context.scene.collection.objects.link(ob)
    ob.location = loc
    ob.rotation_euler = (Vector(target) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler()
    bpy.context.scene.camera = ob
    return ob


def render(path):
    bpy.context.scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
