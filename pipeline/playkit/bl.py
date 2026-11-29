"""Blender helpers for playkit (bpy is imported lazily: the table and the compositor run without it)."""
import math
import os

import numpy as np

from . import common as C


def bpy_():
    import bpy
    return bpy


def reset():
    bpy = bpy_()
    bpy.ops.wm.read_factory_settings(use_empty=True)


def import_piece(pid, name=None):
    """Import the decoded GLB as one mesh object with identity transform, yawed so its front faces -Y.
    Returns the object (sizes still the file's: the generator normalises the longest side to 1)."""
    bpy = bpy_()
    from mathutils import Matrix
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=C.dec_path(pid))
    new = [o for o in bpy.data.objects if o not in before]
    meshes = [o for o in new if o.type == 'MESH']
    for o in meshes:
        o.data.transform(o.matrix_world)
        o.matrix_world = Matrix.Identity(4)
        o.parent = None
    for o in new:
        if o.type != 'MESH':
            bpy.data.objects.remove(o, do_unlink=True)
    if len(meshes) > 1:
        bpy.ops.object.select_all(action='DESELECT')
        for o in meshes:
            o.select_set(True)
        bpy.context.view_layer.objects.active = meshes[0]
        bpy.ops.object.join()
    ob = meshes[0]
    ob.name = name or pid
    yaw = C.SOURCES[pid][1]
    if yaw:
        ob.data.transform(Matrix.Rotation(math.radians(yaw), 4, 'Z'))
    ob.data.update()
    return ob


def coords(ob):
    co = np.empty(len(ob.data.vertices) * 3, np.float32)
    ob.data.vertices.foreach_get('co', co)
    return co.reshape(-1, 3)


def set_coords(ob, co):
    ob.data.vertices.foreach_set('co', np.asarray(co, np.float32).ravel())
    ob.data.update()


def tris(ob):
    return sum(len(p.vertices) - 2 for p in ob.data.polygons)


def face_arrays(ob):
    me = ob.data
    n = len(me.polygons)
    ce = np.empty(n * 3, np.float32)
    me.polygons.foreach_get('center', ce)
    nr = np.empty(n * 3, np.float32)
    me.polygons.foreach_get('normal', nr)
    ar = np.empty(n, np.float32)
    me.polygons.foreach_get('area', ar)
    return ce.reshape(-1, 3), nr.reshape(-1, 3), ar


def face_uv_centres(ob):
    """Mean UV of each polygon (first UV layer)."""
    me = ob.data
    uv = np.empty(len(me.loops) * 2, np.float32)
    me.uv_layers[0].data.foreach_get('uv', uv)
    uv = uv.reshape(-1, 2)
    start = np.empty(len(me.polygons), np.int32)
    me.polygons.foreach_get('loop_start', start)
    tot = np.empty(len(me.polygons), np.int32)
    me.polygons.foreach_get('loop_total', tot)
    s = np.add.reduceat(uv, start, axis=0)
    return s / tot[:, None]


def base_image(ob):
    """The base colour image of the object's first material (glTF import: Principled BSDF Base Color)."""
    mat = ob.data.materials[0]
    for n in mat.node_tree.nodes:
        if n.type == 'BSDF_PRINCIPLED':
            link = n.inputs['Base Color'].links
            node = link[0].from_node if link else None
            while node is not None and node.type != 'TEX_IMAGE':
                ins = [i for i in node.inputs if i.links]
                node = ins[0].links[0].from_node if ins else None
            if node is not None:
                return node.image
    return None


def image_pixels(img):
    w, h = img.size
    px = np.empty(w * h * 4, np.float32)
    img.pixels.foreach_get(px)
    return px.reshape(h, w, 4)


def face_albedo(ob):
    """Base colour (linear RGB) sampled at each polygon's mean UV."""
    img = base_image(ob)
    px = image_pixels(img)
    h, w = px.shape[:2]
    uv = face_uv_centres(ob)
    xs = np.clip((uv[:, 0] % 1.0) * (w - 1), 0, w - 1).astype(int)
    ys = np.clip((uv[:, 1] % 1.0) * (h - 1), 0, h - 1).astype(int)
    return px[ys, xs, :3]


def delete_faces(ob, mask):
    """Delete the polygons where mask is True (and loose vertices left behind)."""
    import bmesh
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bm.faces.ensure_lookup_table()
    kill = [bm.faces[i] for i in np.nonzero(mask)[0]]
    bmesh.ops.delete(bm, geom=kill, context='FACES')
    loose = [v for v in bm.verts if not v.link_faces]
    bmesh.ops.delete(bm, geom=loose, context='VERTS')
    bm.to_mesh(ob.data)
    bm.free()
    ob.data.update()


def split_faces(ob, mask, name):
    """A copy of ob holding only the polygons where mask is True; ob keeps the rest."""
    bpy = bpy_()
    cp = ob.copy()
    cp.data = ob.data.copy()
    cp.name = name
    bpy.context.scene.collection.objects.link(cp)
    delete_faces(cp, ~mask)
    delete_faces(ob, mask)
    return cp


def duplicate(ob, name):
    bpy = bpy_()
    cp = ob.copy()
    cp.data = ob.data.copy()
    cp.name = name
    bpy.context.scene.collection.objects.link(cp)
    return cp


def weld_parts(ob, tol=0.001):
    """Connected parts (vertex label per vertex) after welding positions closer than tol (UV seams split the
    glTF mesh: raw connectivity would give UV islands)."""
    from scipy.sparse import coo_matrix
    from scipy.sparse.csgraph import connected_components
    co = coords(ob)
    me = ob.data
    ed = np.empty(len(me.edges) * 2, np.int32)
    me.edges.foreach_get('vertices', ed)
    ed = ed.reshape(-1, 2)
    _, weld = np.unique(np.round(co / tol).astype(np.int64), axis=0, return_inverse=True)
    weld = weld.ravel()
    m = int(weld.max()) + 1
    ew = weld[ed]
    g = coo_matrix((np.ones(len(ew)), (ew[:, 0], ew[:, 1])), shape=(m, m))
    k, labw = connected_components(g, directed=False)
    return labw[weld], k


def face_vertex_first(ob):
    me = ob.data
    fv = np.empty(len(me.loops), np.int32)
    me.loops.foreach_get('vertex_index', fv)
    start = np.empty(len(me.polygons), np.int32)
    me.polygons.foreach_get('loop_start', start)
    return fv[start]


def decimate(ob, target):
    bpy = bpy_()
    t = tris(ob)
    if t <= target:
        return t
    mod = ob.modifiers.new('dec', 'DECIMATE')
    mod.decimate_type = 'COLLAPSE'
    mod.ratio = max(0.01, target / float(t))
    mod.use_collapse_triangulate = True
    bpy.context.view_layer.objects.active = ob
    for o in bpy.context.view_layer.objects:
        o.select_set(o == ob)
    bpy.ops.object.modifier_apply(modifier=mod.name)
    return tris(ob)


def apply_matrix(ob, M):
    ob.data.transform(M)
    ob.data.update()
