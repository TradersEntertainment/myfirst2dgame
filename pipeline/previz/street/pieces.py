"""The street's generated pieces: decode once, look at them from four sides, normalise them.

    python -m previz.street.pieces decode            # meshopt -> plain GLB in _cache/dec (node, no bpy)
    python -m previz.street.pieces views [id ...]    # four-side thumbnails -> _cache/views/<id>.png
    python -m previz.street.pieces norm [id ...]     # yaw, true size, origin -> _cache/norm/<id>.blend
    python -m previz.street.pieces sheet             # previews/street/pieces_true_scale.jpg
(from pipeline/). What was learned about each piece lives in pieces.json (yaw, scale, origin, faults).

Blender's glTF importer maps glTF (x, y, z) to Blender (x, -z, y). Our authoring frame: Blender +Z up,
a piece's FRONT faces -Y (toward the game camera, which looks along Blender +Y = scene +Z = north),
1 unit = 1 m, origin where the piece meets the ground (or, for wall pieces, the wall plane at its
mounting point; see 'origin' in pieces.json).
"""
import json
import math
import os
import subprocess
import sys

from . import common as C

# id -> (source file relative to pipeline/_explore, true-size axis, metres)
# axis: h = height, w = width along the facade/front (x after yaw), l = longest horizontal side
SOURCES = {
    'env_house_cumba': ('street_kit/round1/env_house_cumba/model_retry_2k.glb', 'h', 7.0),
    'env_house_stone': ('street_kit/round1/env_house_stone/model_2k.glb', 'h', 7.5),
    'env_house_plaster_stair': ('street_kit/round1/env_house_plaster_stair/model_2k.glb', 'h', 7.0),
    'env_bakery_front': ('street_kit/round1/env_bakery_front/model_2k.glb', 'h', 4.5),
    'env_grocer_front': ('street_kit/round1/env_grocer_front/model_2k.glb', 'h', 7.0),
    'env_teahouse_front': ('street_kit/round1/env_teahouse_front/model_retry_2k.glb', 'w', 8.0),
    'env_clock_tower': ('street_kit/round1/env_clock_tower/model_2k.glb', 'h', 16.0),
    'env_garden_gate': ('street_kit/round1/env_garden_gate/model_2k.glb', 'w', 6.0),
    'env_step_street': ('street_kit/round1/env_step_street/model_2k.glb', 'w', 5.0),
    'env_hill_block_a': ('street_kit/round1/env_hill_block_a/model_2k.glb', 'w', 25.0),
    'env_hill_block_b': ('street_kit/round1/env_hill_block_b/model_2k.glb', 'w', 30.0),
    'env_lamp_post': ('street_kit/round1/env_lamp_post/model_2k.glb', 'h', 4.0),
    'env_wall_lantern_arm': ('street_kit/round1/env_wall_lantern_arm/model_2k.glb', 'w', 0.8),
    'env_shop_sign': ('street_kit/round1/env_shop_sign/model_2k.glb', 'w', 0.9),
    'env_bell_bracket': ('street_kit/round1/env_bell_bracket/model_2k.glb', 'h', 0.6),
    'env_shutters_pair': ('street_kit/round1/env_shutters_pair/model_2k.glb', 'h', 1.4),
    'env_awning_arm': ('street_kit/round1/env_awning_arm/model_2k.glb', 'w', 3.0),
    'env_bollard_chain': ('street_kit/round1/env_bollard_chain/model_2k.glb', 'h', 0.7),
    'env_olive_tree': ('street_kit/round1/env_olive_tree/model_2k.glb', 'h', 5.0),
    'env_cypress': ('street_kit/round1/env_cypress/model_2k.glb', 'h', 11.0),
    'env_vine_arbor': ('street_kit/round1/env_vine_arbor/model_2k.glb', 'w', 3.0),
    'env_tea_table_chairs': ('street_kit/round1/env_tea_table_chairs/model_2k.glb', 'w', 1.6),
    'env_roof_solar_aerial': ('street_kit/round1/env_roof_solar_aerial/model_2k.glb', 'w', 2.0),
    'env_moped': ('street_kit/round1/env_moped/model_2k.glb', 'w', 1.8),
    # earlier test pieces (sizes set here: the tests gave none)
    'v2_plane_tree': ('tripo_test2/v2_plane_tree/model.glb', 'h', 12.0),
    'v2_fountain': ('tripo_test2/v2_fountain/model.glb', 'h', 2.0),
    'v2_wall_lantern': ('tripo_test2/v2_wall_lantern/model.glb', 'h', 0.7),
    'v2_workshop_door': ('tripo_test2/v2_workshop_door/model.glb', 'h', 2.3),
    'v2_flower_pots': ('tripo_test2/v2_flower_pots/model.glb', 'w', 0.9),
    'v2_street_cat': ('tripo_test2/v2_street_cat/model.glb', 'h', 0.32),
    'v2_house_front': ('tripo_test2/v2_house_front/model.glb', 'h', 6.5),
    'sat_door_lantern': ('tripo_test3/sat_door_lantern/model.glb', 'h', 0.45),
    'sat_shop_clock': ('tripo_test3/sat_shop_clock/model.glb', 'w', 0.55),
    'sat_pots': ('tripo_test3/sat_pots/model.glb', 'w', 0.8),
    'sat_workshop_door': ('tripo_test3/sat_workshop_door/model.glb', 'h', 2.3),
    'cmn_street_cat_loaf': ('tripo_test3/cmn_street_cat_loaf/model_retry.glb', 'l', 0.45),
}


def src_path(pid):
    return os.path.join(C.PIPE, '_explore', *SOURCES[pid][0].split('/'))


def dec_path(pid):
    return os.path.join(C.DEC, pid + '.glb')


# ------------------------------------------------------------------------------------------------
def decode(ids):
    os.makedirs(C.DEC, exist_ok=True)
    node = os.environ.get('SUNTURN_NODE', 'node')
    env = dict(os.environ)
    local = os.path.join(C.HERE, 'tools')
    if 'SUNTURN_TRIPO_TOOLS' not in env and os.path.isdir(os.path.join(local, 'node_modules')):
        env['SUNTURN_TRIPO_TOOLS'] = local        # 'npm install --prefix previz/street/tools' was run here
    args = []
    for pid in ids:
        if not os.path.exists(dec_path(pid)):
            args += [src_path(pid), dec_path(pid)]
    for i in range(0, len(args), 12):
        subprocess.run([node, C.DECODER] + args[i:i + 12], check=True, cwd=C.CACHE, env=env)
    print('decoded', len(args) // 2, 'of', len(ids))


# ------------------------------------------------------------------------------------------------
def _bpy():
    import bpy
    return bpy


def import_plain(path, name):
    bpy = _bpy()
    from mathutils import Matrix
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=path)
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
    ob.name = name
    ob.rotation_mode = 'XYZ'
    return ob


def coords(ob):
    import numpy as np
    co = np.empty(len(ob.data.vertices) * 3, np.float32)
    ob.data.vertices.foreach_get('co', co)
    return co.reshape(-1, 3)


def studio(bpy, res, samples=12):
    sc = bpy.context.scene
    C.setup_device(bpy, sc)
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    sc.render.resolution_x, sc.render.resolution_y = res
    sc.view_settings.view_transform = 'AgX'
    w = bpy.data.worlds.new('w')
    sc.world = w
    w.use_nodes = True
    w.node_tree.nodes['Background'].inputs['Color'].default_value = (0.35, 0.37, 0.4, 1)
    w.node_tree.nodes['Background'].inputs['Strength'].default_value = 0.6
    ld = bpy.data.lights.new('key', 'SUN')
    ld.energy = 3.0
    ld.angle = math.radians(8)
    lo = bpy.data.objects.new('key', ld)
    sc.collection.objects.link(lo)
    lo.rotation_euler = (math.radians(50), 0, math.radians(-35))   # from the front-left, above
    return sc


def views(ids):
    """Four orthographic views of the raw import: from -Y (glTF front), +X, +Y, -X; one strip per piece."""
    bpy = _bpy()
    import numpy as np
    from PIL import Image
    vdir = os.path.join(C.CACHE, 'views')
    os.makedirs(vdir, exist_ok=True)
    for pid in ids:
        out = os.path.join(vdir, pid + '.png')
        if os.path.exists(out):
            continue
        bpy.ops.wm.read_factory_settings(use_empty=True)
        ob = import_plain(dec_path(pid), pid)
        co = coords(ob)
        lo, hi = co.min(0), co.max(0)
        c = (lo + hi) / 2
        span = float(max(hi - lo)) * 1.1
        sc = studio(bpy, (220, 220), 10)
        cam = bpy.data.cameras.new('cam')
        cam.type = 'ORTHO'
        cam.ortho_scale = span
        co_ = bpy.data.objects.new('cam', cam)
        sc.collection.objects.link(co_)
        sc.camera = co_
        tiles = []
        for k, (dx, dy) in enumerate(((0, -1), (1, 0), (0, 1), (-1, 0))):
            co_.location = (c[0] + dx * span * 3, c[1] + dy * span * 3, c[2])
            from mathutils import Vector
            co_.rotation_euler = (Vector((-dx, -dy, 0))).to_track_quat('-Z', 'Y').to_euler()
            tmp = os.path.join(vdir, '%s_%d.png' % (pid, k))
            sc.render.filepath = tmp
            bpy.ops.render.render(write_still=True)
            tiles.append(Image.open(tmp).convert('RGB'))
            os.remove(tmp)
        strip = Image.new('RGB', (220 * 4, 220))
        for k, t in enumerate(tiles):
            strip.paste(t, (220 * k, 0))
        strip.save(out)
        print('views', pid, 'bbox', np.round(hi - lo, 3).tolist(), flush=True)


# ------------------------------------------------------------------------------------------------
def norm(ids):
    """Yaw the front to -Y, scale to the true size, origin per pieces.json; save one .blend per piece."""
    bpy = _bpy()
    import numpy as np
    from mathutils import Matrix
    P = C.load_pieces()
    ndir = os.path.join(C.CACHE, 'norm')
    os.makedirs(ndir, exist_ok=True)
    for pid in ids:
        e = P[pid]
        bpy.ops.wm.read_factory_settings(use_empty=True)
        ob = import_plain(dec_path(pid), pid)
        ob.data.transform(Matrix.Rotation(math.radians(e['yaw']), 4, 'Z'))
        for extra in e.get('pre_rot', []):           # [axis, degrees] corrections (pitched files)
            ob.data.transform(Matrix.Rotation(math.radians(extra[1]), 4, extra[0]))
        co = coords(ob)
        lo, hi = co.min(0), co.max(0)
        axis, metres = e['size_axis'], e['size_m']
        cur = {'h': hi[2] - lo[2], 'w': hi[0] - lo[0], 'l': max(hi[0] - lo[0], hi[1] - lo[1])}[axis]
        s = metres / float(cur)
        ob.data.transform(Matrix.Scale(s, 4))
        co = coords(ob)
        lo, hi = co.min(0), co.max(0)
        org = e.get('origin', 'ground')
        if org == 'ground':          # footprint centre on the ground
            fp = co[co[:, 2] <= lo[2] + 0.03 * (hi[2] - lo[2])]
            t = (-(fp[:, 0].min() + fp[:, 0].max()) / 2, -(fp[:, 1].min() + fp[:, 1].max()) / 2, -lo[2])
        elif org == 'front':         # centre in x; the main front plane at y = 0; on the ground
            # the front plane: area-weighted median y of the faces looking at the camera (-Y), lower 60 %
            me = ob.data
            n = len(me.polygons)
            nr = np.empty(n * 3, np.float32); me.polygons.foreach_get('normal', nr); nr = nr.reshape(-1, 3)
            ce = np.empty(n * 3, np.float32); me.polygons.foreach_get('center', ce); ce = ce.reshape(-1, 3)
            ar = np.empty(n, np.float32); me.polygons.foreach_get('area', ar)
            sel = (nr[:, 1] < -0.85) & (ce[:, 2] < lo[2] + 0.6 * (hi[2] - lo[2]))
            ys, ws = ce[sel, 1], ar[sel]
            o = np.argsort(ys); cw = np.cumsum(ws[o]) / ws.sum()
            yf = float(ys[o][np.searchsorted(cw, 0.5)])
            e['front_depth_m'] = round(float(hi[1] - yf), 3)
            t = (-(lo[0] + hi[0]) / 2, -yf, -lo[2])
        elif org == 'wall':          # mounting plane = max y (the back), centred in x, top at z = 0
            t = (-(lo[0] + hi[0]) / 2, -hi[1], -hi[2])
        else:                        # 'centre'
            t = tuple(-(lo + hi) / 2)
        ob.data.transform(Matrix.Translation(t))
        ob.data.update()
        co = coords(ob)
        e['scale'] = round(s, 5)
        e['bbox_after_m'] = [round(float(v), 3) for v in (co.max(0) - co.min(0))]
        e['tris'] = sum(len(p.vertices) - 2 for p in ob.data.polygons)
        for img in bpy.data.images:
            if img.source == 'FILE' and not img.packed_file:
                img.pack()
        bpy.ops.wm.save_as_mainfile(filepath=os.path.join(ndir, pid + '.blend'), compress=False)
        print('norm', pid, e['bbox_after_m'], flush=True)
    with open(C.PIECES_JSON, 'w', encoding='utf-8', newline='\n') as f:     # LF on Windows too (tracked file)
        json.dump(P, f, indent=1, ensure_ascii=False)


def main():
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
    cmd, ids = argv[0], argv[1:] or list(SOURCES)
    if cmd == 'decode':
        decode(ids)
    elif cmd == 'views':
        views(ids)
    elif cmd == 'norm':
        norm(ids)
    elif cmd == 'sheet':
        from . import sheet
        sheet.main(ids)


if __name__ == '__main__':
    main()
