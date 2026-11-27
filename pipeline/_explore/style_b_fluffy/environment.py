"""Ground, grass/flower tufts, pebbles, foreground clumps, hill layers, clouds, moon, mist."""
import math
import random

import bpy
import numpy as np
from mathutils import Vector, noise

import sbk
import texgen as tg
import assets as A

GROUND_EXT = ((-16.0, 16.0), (-9.0, 14.0))


def path_center(x):
    return math.sin(x * 0.45) * 0.25 + math.sin(x * 1.3 + 1) * 0.1


def build_ground(name='ground'):
    (x0, x1), (y0, y1) = GROUND_EXT
    import os
    p = os.path.join(sbk.TEX_DIR, 'ground.jpg')
    if not os.path.exists(p) or os.environ.get('SB_REPAINT'):
        img, _ = tg.paint_ground(W=3072, H=2208, extent=GROUND_EXT)
        tg.save(img, 'ground.jpg')
    m = sbk.make_mat('ground.opaque', image=sbk.load_image(p), rough=0.95)
    nx, ny = 128, 92
    verts, faces, uvs = [], [], []
    for j in range(ny + 1):
        for i in range(nx + 1):
            x = x0 + (x1 - x0) * i / nx; y = y0 + (y1 - y0) * j / ny
            d = abs(y - path_center(x))
            verge = min(max((d - 0.9) / 1.2, 0), 1)
            z = (noise.noise(Vector((x * 0.35, y * 0.35, 1.7))) * 0.18 + noise.noise(Vector((x * 1.1, y * 1.1, 4.2))) * 0.05) * verge
            z += verge * 0.06 - (1 - verge) * 0.02
            z += max(y - 8, 0) * 0.05  # gentle rise towards the back
            verts.append((x, y, z))
    for j in range(ny):
        for i in range(nx):
            a = j * (nx + 1) + i
            faces.append((a, a + 1, a + nx + 2, a + nx + 1))
            for (ii, jj) in ((i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)):
                uvs.append((ii / nx, jj / ny))
    ob = sbk.obj_from_pydata(name, verts, faces, uvs, m)
    return ob


def ground_height(x, y):
    d = abs(y - path_center(x))
    verge = min(max((d - 0.9) / 1.2, 0), 1)
    z = (noise.noise(Vector((x * 0.35, y * 0.35, 1.7))) * 0.18 + noise.noise(Vector((x * 1.1, y * 1.1, 4.2))) * 0.05) * verge
    return z + verge * 0.06 - (1 - verge) * 0.02 + max(y - 8, 0) * 0.05


def grass_atlas():
    img = np.zeros((1024, 1024, 4), np.float32)
    specs = [dict(seed=21, cols=('#6a8a3a', '#a2bc52', '#d2d272')), dict(seed=22, cols=('#62843a', '#94b24c', '#c2c662')),
             dict(seed=23, flowers=['#f3e9d2', '#f2c14e']), dict(seed=24, flowers=['#e98a3a', '#b9a3d6', '#f0a0a8'])]
    for k, s in enumerate(specs):
        g = tg.grass_card(512, **s)
        img[(k // 2) * 512:(k // 2 + 1) * 512, (k % 2) * 512:(k % 2 + 1) * 512] = g
    return img


def build_grass(name='grass', n=1100, seed=8, avoid=()):
    import os
    p = os.path.join(sbk.TEX_DIR, 'grass_atlas.png')
    if not os.path.exists(p) or os.environ.get('SB_REPAINT'):
        tg.save(grass_atlas(), 'grass_atlas.png')
    mat = sbk.make_mat('grass.foliage', image=sbk.load_image(p), rough=0.8, alpha_clip=True, spec=0.2)
    rng = random.Random(seed)
    cards = []
    regs = [(0, 0.5, 0.5, 1), (0.5, 0.5, 1, 1), (0, 0, 0.5, 0.5), (0.5, 0, 1, 0.5)]
    tries = 0
    centres = []
    for _ in range(n // 9):
        cx = rng.uniform(-13, 13)
        side = rng.choice([-1, 1])
        if rng.random() < 0.55:   # along the path edges
            cy = path_center(cx) + side * rng.uniform(1.0, 1.6)
        else:
            cy = rng.uniform(-7.5, 9)
        centres.append((cx, cy, rng.uniform(0.25, 0.7)))
    while len(cards) < n and tries < n * 10:
        tries += 1
        cx, cy, cr = rng.choice(centres)
        x = cx + rng.gauss(0, cr); y = cy + rng.gauss(0, cr * 0.7)
        d = abs(y - path_center(x))
        if d < 0.95 + rng.random() * 0.25:
            continue
        if any((x - ax) ** 2 + (y - ay) ** 2 < ar * ar for ax, ay, ar in avoid):
            continue
        z = ground_height(x, y) - 0.02
        k = rng.choices([0, 1, 2, 3], [5, 4, 1.4, 1.2])[0]
        hgt = rng.uniform(0.22, 0.45) * (1.25 if d > 2.5 else 1.0)
        cards.append(sbk.card_cross(f'g{len(cards)}', (x, y, z), hgt, hgt * 1.25, mat, regs[k], rot=rng.uniform(0, math.pi), n=2,
                                    tilt=rng.uniform(-0.15, 0.15), normal_up=0.92))
    ob = sbk.mesh_from_cards(name, cards, mat)
    ob.visible_shadow = False   # tufts don't cast (as in-engine grass usually doesn't)
    return ob


def build_pebbles(name='pebbles', n=45, seed=9):
    m, _ = A.rock_mat()
    rng = random.Random(seed)
    parts = []
    for i in range(n):
        x = rng.uniform(-11, 11)
        y = path_center(x) + rng.choice([-1, 1]) * rng.uniform(0.6, 1.3)
        s = rng.uniform(0.05, 0.13)
        pb = sbk.blob_rock(f'pb{i}', s, loc=(x, y, ground_height(x, y) + s * 0.25), scale=(1.3, 1.0, 0.6), seed=i, subdiv=1, rough=0.2, mat=m)
        sbk.uv_box(pb, (0.0, 0.0, 0.5, 0.5))
        parts.append(pb)
    return sbk.join(parts, name)


# ------------------------------------------------------------------------------------------
# backdrop layers: painted hills with aerial perspective baked into the material per mood
# ------------------------------------------------------------------------------------------

def haze_mat(name, base, haze, f, img=None, emit=0.0):
    m = bpy.data.materials.new(name)
    nt = m.node_tree
    bs = nt.nodes.get('Principled BSDF')
    if bs is None:
        for n in list(nt.nodes):
            nt.nodes.remove(n)
        bs = nt.nodes.new('ShaderNodeBsdfPrincipled')
        out = nt.nodes.new('ShaderNodeOutputMaterial')
        nt.links.new(bs.outputs[0], out.inputs[0])
    col = tuple(base[i] * (1 - f) + haze[i] * f for i in range(3))
    if img is not None:
        ti = nt.nodes.new('ShaderNodeTexImage'); ti.image = img
        mix = nt.nodes.new('ShaderNodeMix'); mix.data_type = 'RGBA'; mix.blend_type = 'MIX'
        mix.inputs['Factor'].default_value = f
        nt.links.new(ti.outputs['Color'], mix.inputs['A'])
        mix.inputs['B'].default_value = (*haze, 1)
        nt.links.new(mix.outputs['Result'], bs.inputs['Base Color'])
    else:
        bs.inputs['Base Color'].default_value = (*col, 1)
    bs.inputs['Roughness'].default_value = 1.0
    bs.inputs['Emission Color'].default_value = (*haze, 1)
    bs.inputs['Emission Strength'].default_value = emit * f
    return m


def ridge(name, y, x_range, base_h, amp, freq, depth, seed, mat, nseg=160, spires=()):
    """Extruded rolling ridge silhouette (front face toward camera) with optional spires."""
    x0, x1 = x_range
    verts, faces = [], []
    for i in range(nseg + 1):
        x = x0 + (x1 - x0) * i / nseg
        h = base_h + amp * (noise.noise(Vector((x * freq, seed * 1.3, 0.5))) * 0.8 + 0.5) + \
            amp * 0.25 * noise.noise(Vector((x * freq * 3.1, seed, 2.0)))
        for (sx, sw_, sh) in spires:
            h = max(h, base_h + sh * max(0, 1 - abs(x - sx) / sw_) ** 0.6)
        verts += [(x, y, -2.0), (x, y, h), (x, y + depth, h * 0.85), (x, y + depth, -2.0)]
    for i in range(nseg):
        a = i * 4; b = (i + 1) * 4
        faces += [(a, b, b + 1, a + 1), (a + 1, b + 1, b + 2, a + 2)]
    ob = sbk.obj_from_pydata(name, verts, faces, mat=mat, smooth=True)
    sbk.uv_box(ob)
    return ob


def chimney_cluster(name, y, xs, mat, scale=1.0, seed=0):
    rng = random.Random(seed)
    parts = []
    for k, x in enumerate(xs):
        h = rng.uniform(4, 9) * scale; r = rng.uniform(0.9, 1.6) * scale
        prof = [(r * 1.4, -1), (r * 1.1, h * 0.1), (r * 0.8, h * 0.5), (r * 0.5, h * 0.8), (r * 0.65, h * 0.86), (r * 0.6, h * 0.95), (0, h)]
        c = sbk.lathe(f'{name}{k}', prof, segs=12, mat=mat, loc=(x, y + rng.uniform(-3, 3), 0))
        sbk.wonk(c, 0.15 * scale, 0.5, seed + k)
        parts.append(c)
    return sbk.join(parts, name)


def build_backdrop(mood_cfg):
    haze = mood_cfg['haze']
    img = sbk.load_image(sbk.TEX_DIR + '/rock_atlas.jpg')
    rock = (0.80, 0.60, 0.50)
    grassc = (0.36, 0.42, 0.22)
    emit = mood_cfg.get('haze_emit', 0.9)
    objs = []
    # mid ground meadow strip between the diorama and the first hills
    m0 = haze_mat('bd_meadow', (0.40, 0.48, 0.22), haze, 0.18, emit=emit)
    objs.append(ridge('bd_meadow', 13.5, (-60, 60), 0.0, 0.9, 0.08, 16, 1, m0, nseg=60))
    # layer 1: close hill + chimneys (y ~ 26)
    m1 = haze_mat('bd_l1', (0.78, 0.6, 0.5), haze, 0.28, emit=emit)
    objs.append(ridge('bd_l1', 26.0, (-70, 70), 1.0, 4.5, 0.05, 10, 2, m1, spires=((-14, 4, 9), (22, 5, 10))))
    objs.append(chimney_cluster('bd_ch1', 24.0, [-26, -21, -12, 9, 15, 30, 36], m1, 1.0, seed=3))
    # layer 2: rock spires (y ~ 65)
    m2 = haze_mat('bd_l2', (0.74, 0.56, 0.52), haze, 0.5, emit=emit)
    objs.append(ridge('bd_l2', 65.0, (-120, 120), 3.0, 10.0, 0.03, 12, 3, m2, spires=((-40, 6, 22), (-30, 4, 17), (35, 8, 24), (52, 5, 18))))
    objs.append(chimney_cluster('bd_ch2', 62.0, [-55, -18, -8, 4, 24, 60, 70], m2, 1.8, seed=8))
    # layer 3: far plateau + volcano (y ~ 160 and 260)
    m3 = haze_mat('bd_l3', (0.70, 0.55, 0.58), haze, 0.72, emit=emit)
    objs.append(ridge('bd_l3', 160.0, (-260, 260), 8.0, 14.0, 0.015, 20, 4, m3))
    m4 = haze_mat('bd_l4', (0.66, 0.56, 0.66), haze, 0.86, emit=emit)
    vol = sbk.lathe('bd_volcano', [(120, 0), (70, 18), (30, 44), (12, 56), (9, 57), (0, 56.5)], segs=40, mat=m4, loc=(-70, 270, -4))
    sbk.wonk(vol, 2.0, 0.05, 5)
    objs.append(vol)
    objs.append(ridge('bd_l4', 250.0, (-400, 400), 6.0, 12.0, 0.01, 30, 6, m4))
    for o in objs:
        o.visible_shadow = o.name.startswith('bd_meadow') or o.name.startswith('bd_l1') or o.name.startswith('bd_ch1')
    return objs


def build_clouds(mood_cfg, seed=4):
    rng = random.Random(seed)
    objs = []
    tint = mood_cfg['cloud_tint']
    for k, (x, z, w) in enumerate([(-70, 52, 70), (10, 62, 55), (75, 48, 80), (-20, 40, 40), (120, 66, 50)]):
        import os
        p = os.path.join(sbk.TEX_DIR, f'cloud{k}.png')
        if not os.path.exists(p) or os.environ.get('SB_REPAINT'):
            tg.save(tg.cloud_card(seed=31 + k), f'cloud{k}.png')
        im = sbk.load_image(p)
        c = sbk.emissive_card(f'cloud{k}', (x, 380 + k * 10, z), (w, w * 0.5), tint, mood_cfg['cloud_emit'], image=im)
        # use the painted colour (multiply by tint) instead of flat colour
        nt = c.active_material.node_tree
        ti = [n for n in nt.nodes if n.type == 'TEX_IMAGE'][0]
        mul = nt.nodes.new('ShaderNodeMix'); mul.data_type = 'RGBA'; mul.blend_type = 'MULTIPLY'
        mul.inputs['Factor'].default_value = 1.0
        mul.inputs['B'].default_value = (*tint, 1)
        nt.links.new(ti.outputs['Color'], mul.inputs['A'])
        em = [n for n in nt.nodes if n.type == 'EMISSION'][0]
        nt.links.new(mul.outputs['Result'], em.inputs['Color'])
        objs.append(c)
    return objs


def build_moon(loc=(-55, 380, 50), r=5.0):
    import os
    objs = []
    p = os.path.join(sbk.TEX_DIR, 'glow.png')
    if not os.path.exists(p):
        tg.save(tg.soft_card(256, '#ffffff', 2.2), 'glow.png')
    glow = sbk.load_image(p)
    objs.append(sbk.emissive_card('moon_disc', loc, (r * 2, r * 2), (1.0, 0.97, 0.88), 6.0, image=_disc_img()))
    objs.append(sbk.emissive_card('moon_halo', (loc[0], loc[1] + 1, loc[2]), (r * 9, r * 9), (0.45, 0.55, 0.85), 0.5, image=glow))
    return objs


def _disc_img():
    import os
    p = os.path.join(sbk.TEX_DIR, 'moon.png')
    if not os.path.exists(p):
        s = 256
        ys, xs = np.mgrid[0:s, 0:s].astype(np.float32)
        d = np.sqrt((xs - s / 2) ** 2 + (ys - s / 2) ** 2) / (s / 2)
        a = np.clip((1 - d) * 30, 0, 1)
        rng = np.random.default_rng(3)
        n = tg.value_noise(s, s, 6, rng)
        col = np.stack([0.95 - 0.12 * n, 0.93 - 0.12 * n, 0.85 - 0.1 * n], -1)
        tg.save(np.concatenate([col, a[..., None]], -1), 'moon.png')
    return sbk.load_image(p)


def build_mist(mood_cfg):
    import os
    p = os.path.join(sbk.TEX_DIR, 'mist.png')
    if not os.path.exists(p):
        tg.save(tg.mist_card(), 'mist.png')
    im = sbk.load_image(p)
    objs = []
    s = mood_cfg['mist']
    if s <= 0:
        return objs
    col = mood_cfg['haze']
    for k, (y, z, w, h, st) in enumerate([(15, 1.0, 140, 2.6, 0.5), (19, 2.2, 140, 4, 0.45), (45, 4.5, 220, 9, 0.6), (100, 9, 400, 16, 0.7), (200, 16, 700, 30, 0.6)]):
        objs.append(sbk.emissive_card(f'mist{k}', (0, y, z), (w, h), col, st * s, image=im))
    return objs


def build_foreground(seed=12):
    """Dark out-of-focus clumps at y ~ -3 at the frame edges (rule 3: foreground silhouettes)."""
    objs = []
    dark = [('#121c22', '#1a2a2a'), ('#18282a', '#22382e'), ('#22382e', '#2e4a32'), ('#2e4a32', '#3e5a36')]
    for k, (x, y, r) in enumerate([(-5.3, -3.0, 0.95), (-4.3, -3.5, 0.6), (5.2, -2.9, 1.05), (4.2, -3.6, 0.55)]):
        b = A.build_bush(f'fg_bush{k}', seed=seed + k, radius=r, n_cards=180, card=0.5, pal=dark)
        sbk.move(b, loc=(x, y, ground_height(x, y) - 0.1))
        objs.append(b)
    m, _ = A.rock_mat()
    # dark fern / tall-grass clumps (alpha cards, same atlas as the tufts)
    gm = bpy.data.materials.get('grass.foliage')
    rng = random.Random(seed)
    cards = []
    for (cx, cy, n) in ((-3.9, -3.2, 14), (4.1, -3.4, 12), (-1.6, -4.6, 9), (1.4, -4.9, 8), (-5.2, -4.4, 9)):
        for i in range(n):
            x = cx + rng.gauss(0, 0.35); y = cy + rng.gauss(0, 0.2)
            hgt = rng.uniform(0.6, 1.0)
            cards.append(sbk.card_cross('fg', (x, y, ground_height(x, y) - 0.05), hgt, hgt * 1.1, gm, (0, 0.5, 0.5, 1),
                                        rot=rng.uniform(0, math.pi), n=2, tilt=rng.uniform(-0.3, 0.3), normal_up=0.3))
    if gm is not None:
        f = sbk.mesh_from_cards('fg_ferns', cards, gm)
        objs.append(f)
    return objs


def build_shadow_casters(seed=5):
    """Off-screen canopy blobs (invisible to camera) that throw soft dappled shadows across
    the foreground band - a classic stage-lighting 'cookie'. Same card technique as the tree."""
    mat = bpy.data.materials.get('tree_hero_foliage')
    objs = []
    for k, (x, y, z, r) in enumerate([(-11.0, -6.2, 2.4, 1.5), (-13.0, -4.6, 2.6, 1.4), (-10.0, -3.1, 2.3, 1.0), (-14.5, -7.8, 3.0, 1.8), (-9.5, -5.2, 2.0, 0.9)]):
        ob = sbk.foliage_cards(f'shadow_canopy{k}', [((x, y, z), r), ((x + 0.8, y + 0.4, z + 0.6), r * 0.7)], 160, 0.8, mat,
                               seed=seed + k, shell=(0.3, 1.0))
        ob.visible_camera = False
        ob.visible_diffuse = False; ob.visible_glossy = False
        objs.append(ob)
    return objs


def build_meadow_flowers(name='flowers', n=160, seed=17):
    """Little flower clusters as tiny crossed cards in drifts on the verges."""
    mat = bpy.data.materials.get('grass.foliage')
    rng = random.Random(seed)
    regs = [(0, 0, 0.5, 0.5), (0.5, 0, 1, 0.5)]
    cards = []
    for d in range(14):
        cx = rng.uniform(-9, 9); cy = path_center(cx) + rng.choice([-1, 1]) * rng.uniform(1.2, 4.5)
        for i in range(n // 14):
            x = cx + rng.gauss(0, 0.5); y = cy + rng.gauss(0, 0.3)
            if abs(y - path_center(x)) < 1.0:
                continue
            h = rng.uniform(0.18, 0.3)
            cards.append(sbk.card_cross('f', (x, y, ground_height(x, y) - 0.02), h, h, mat, regs[d % 2], rot=rng.uniform(0, 3), n=2,
                                        normal_up=0.95))
    ob = sbk.mesh_from_cards(name, cards, mat)
    ob.visible_shadow = False
    return ob


def build_stars(n=300, seed=3):
    """Star field as tiny emissive quads on a far plane (survives denoising; in-engine this is
    the sky-dome star texture)."""
    rng = random.Random(seed)
    m = bpy.data.materials.new('stars.glow')
    nt = m.node_tree
    for nd in list(nt.nodes):
        nt.nodes.remove(nd)
    out = nt.nodes.new('ShaderNodeOutputMaterial'); em = nt.nodes.new('ShaderNodeEmission')
    em.inputs['Color'].default_value = (0.85, 0.9, 1.0, 1); em.inputs['Strength'].default_value = 40.0
    nt.links.new(em.outputs[0], out.inputs[0])
    verts, faces = [], []
    for i in range(n):
        x = rng.uniform(-220, 220); z = rng.uniform(20, 95)
        s = rng.choice([0.12, 0.15, 0.2, 0.2, 0.28, 0.4])
        b = len(verts)
        verts += [(x - s, 520, z), (x + s, 520, z), (x + s, 520, z + s * 2), (x - s, 520, z + s * 2)]
        faces.append((b, b + 1, b + 2, b + 3))
    ob = sbk.obj_from_pydata('stars', verts, faces, mat=m, smooth=False)
    ob.visible_shadow = False
    return ob
