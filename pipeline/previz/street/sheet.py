"""Contact sheet: every normalised piece from the front, at true relative scale within each row, one
light, a 1.75 m figure in every row. Writes previews/street/pieces_true_scale.jpg.

    python -m previz.street.pieces sheet       (from pipeline/)
"""
import math
import os

from . import common as C

ROWS = [
    ('buildings, tower, trees (1 px = %.0f mm)', 28.0, [
        'env_garden_gate', 'env_house_cumba', 'env_bakery_front', 'env_step_street', 'env_house_stone',
        'env_grocer_front', 'env_house_plaster_stair', 'env_teahouse_front', 'v2_house_front', 'env_clock_tower',
        'env_olive_tree', 'env_cypress', 'v2_plane_tree', 'env_vine_arbor']),
    ('far town blocks (1 px = %.0f mm)', 28.0, ['env_hill_block_a', 'env_hill_block_b']),
    ('street pieces (1 px = %.0f mm)', 110.0, [
        'env_lamp_post', 'env_wall_lantern_arm', 'sat_door_lantern', 'env_shop_sign', 'env_bell_bracket',
        'env_shutters_pair', 'env_awning_arm', 'env_bollard_chain', 'env_tea_table_chairs', 'env_roof_solar_aerial',
        'env_moped', 'v2_fountain', 'v2_workshop_door', 'sat_workshop_door', 'sat_shop_clock', 'v2_flower_pots',
        'sat_pots', 'v2_street_cat', 'cmn_street_cat_loaf', 'v2_wall_lantern']),
]


def append_piece(bpy, pid):
    path = os.path.join(C.CACHE, 'norm', pid + '.blend')
    with bpy.data.libraries.load(path, link=False) as (src, dst):
        dst.objects = [n for n in src.objects if n == pid]
    ob = dst.objects[0]
    bpy.context.scene.collection.objects.link(ob)
    return ob


def figure(bpy, x):
    """A 1.75 m grey stand-in person (capsule body + head)."""
    bpy.ops.mesh.primitive_cylinder_add(radius=0.2, depth=1.45, location=(x, 0, 0.725))
    b = bpy.context.object
    bpy.ops.mesh.primitive_uv_sphere_add(radius=0.13, location=(x, 0, 1.62))
    h = bpy.context.object
    m = bpy.data.materials.new('fig')
    m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (0.08, 0.08, 0.09, 1)
    for o in (b, h):
        o.data.materials.append(m)


def render_row(bpy, ids, px_per_m, tmp):
    import numpy as np
    from .pieces import studio, coords
    bpy.ops.wm.read_factory_settings(use_empty=True)
    x = 0.0
    labels = []
    gap = 0.6 if px_per_m > 50 else 1.5
    figure(bpy, x + 0.3)
    x += 0.6 + gap
    top = 1.8
    for pid in ids:
        ob = append_piece(bpy, pid)
        co = coords(ob)
        lo, hi = co.min(0), co.max(0)
        ob.location = (x - lo[0], 0, 0)
        labels.append((pid, x + (hi[0] - lo[0]) / 2))
        x += (hi[0] - lo[0]) + gap
        top = max(top, hi[2])
    # ground line
    bpy.ops.mesh.primitive_plane_add(size=1, location=(x / 2, 2, 0))
    g = bpy.context.object
    g.scale = (x + 4, 8, 1)
    gm = bpy.data.materials.new('g')
    gm.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value = (0.18, 0.18, 0.18, 1)
    g.data.materials.append(gm)
    W = int(math.ceil(x * px_per_m))
    H = int(math.ceil((top + 0.6) * px_per_m))
    sc = studio(bpy, (W, H), 16)
    sc.render.resolution_percentage = 100
    cam = bpy.data.cameras.new('cam')
    cam.type = 'ORTHO'
    cam.ortho_scale = max(W, H) / px_per_m
    co_ = bpy.data.objects.new('cam', cam)
    sc.collection.objects.link(co_)
    sc.camera = co_
    co_.location = (x / 2, -200, (top + 0.6) / 2 - 0.3)
    co_.rotation_euler = (math.radians(90), 0, 0)
    sc.render.filepath = tmp
    bpy.ops.render.render(write_still=True)
    return labels, x, W, H


def main(_ids=None):
    import bpy
    from PIL import Image, ImageDraw
    tiles = []
    for k, (title, ppm, ids) in enumerate(ROWS):
        tmp = os.path.join(C.CACHE, 'sheet_row%d.png' % k)
        labels, x, W, H = render_row(bpy, ids, ppm, tmp)
        im = Image.open(tmp).convert('RGB')
        band = Image.new('RGB', (W, H + 46), (24, 24, 26))
        band.paste(im, (0, 22))
        d = ImageDraw.Draw(band)
        d.text((6, 4), title % (1000.0 / ppm), fill=(240, 220, 120))
        for i, (pid, cx) in enumerate(labels):
            d.text((int(cx * ppm) - 3 * len(pid), H + 24 + (i % 2) * 11), pid.replace('env_', ''), fill=(220, 220, 220))
        tiles.append(band)
    Wm = max(t.size[0] for t in tiles)
    out = Image.new('RGB', (Wm, sum(t.size[1] for t in tiles)), (24, 24, 26))
    y = 0
    for t in tiles:
        out.paste(t, (0, y))
        y += t.size[1]
    if out.size[0] > 3200:
        s = 3200 / out.size[0]
        out = out.resize((3200, int(out.size[1] * s)), Image.LANCZOS)
    os.makedirs(C.PREVIEWS, exist_ok=True)
    p = os.path.join(C.PREVIEWS, 'pieces_true_scale.jpg')
    out.save(p, quality=88)
    print('wrote', p, out.size)
