"""Style B 'Yol Kenari' test diorama: build_scene(mood) + render entry point.

usage: python scene.py <mood> <out.png> [WxH] [samples] [shot]
  mood in dawn|night|noon, shot in game|closeup
"""
import math
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
from mathutils import Vector

import sbk
import look
import assets as A
import environment as E

try:
    import characters as C
except Exception as e:  # characters are optional while iterating
    print('characters not available:', e)
    C = None

LAYOUT = dict(
    cottage=(-4.45, 2.75, 0.0),
    bench=(-3.1, 1.32, 0.0),
    fpots=[(-6.2, 1.05, 0.18, (6, 7)), (-5.8, 0.92, 0.13, (7, 14)), (-4.0, 0.95, 0.15, (6, 14))],
    lantern=(-1.35, 1.25, 0.0),
    crate=(0.55, 1.45, 0.25),
    pots=[(1.38, 1.3, 0.72, 0.27, 0), (1.88, 1.55, 0.5, 0.2, 1), (1.62, 0.98, 0.3, 0.15, 2)],
    tree=(4.7, 4.0, 0.0),
    bushes=[(2.75, 1.85, 0.75), (6.55, 1.6, 0.85), (-7.3, 1.6, 0.6)],
    boulder=(3.45, 1.25, 0.3),
    chimney=(1.2, 9.5, 0.0),
    tree2=(-0.9, 7.8, 0.0),
    wall=(5.5, 6.3, 0.0),
    lale=(-0.25, 0.05),
    lokum=(-1.35, -0.25),
)


def place(ob, xyz, yaw=0.0, z=None):
    x, y, r = xyz[0], xyz[1], (xyz[2] if len(xyz) > 2 else 0.0)
    zz = E.ground_height(x, y) if z is None else z
    sbk.move(ob, rot=(0, 0, r + yaw))
    sbk.move(ob, loc=(x, y, zz))
    return ob


def build_scene(mood='dawn', with_chars=True):
    t0 = time.time()
    sbk.reset_scene()
    m = look.MOODS[mood]
    L = LAYOUT
    objs = {}
    E.build_ground()
    cot = A.build_cottage()
    place(cot, L['cottage'], z=E.ground_height(*L['cottage'][:2]) - 0.08)
    objs['cottage'] = cot
    place(A.build_bench(), L['bench'])
    for i, (x, y, r, cols) in enumerate(L['fpots']):
        place(A.build_flowerpot(f'fpot{i}', seed=i, r=r, colors=cols), (x, y, i * 0.7))
    lp, lantern_local = A.build_lantern_post()
    place(lp, L['lantern'])
    lantern_world = Vector(L['lantern'][:2] + (E.ground_height(*L['lantern'][:2]),)) + lantern_local
    cr = A.build_crate()
    place(cr, L['crate'])
    cat = A.build_cat()
    place(cat, L['crate'], z=E.ground_height(*L['crate'][:2]) + 0.52)
    for i, (x, y, h, r, k) in enumerate(L['pots']):
        place(A.build_pot(f'pot{i}', h=h, r=r, seed=i, kind=k), (x, y, i * 1.3))
    tree, _ = A.build_tree(height=5.6)
    place(tree, L['tree'], z=E.ground_height(*L['tree'][:2]) - 0.05)
    for i, (x, y, r) in enumerate(L['bushes']):
        b = A.build_bush(f'bush{i}', seed=20 + i, radius=r, n_cards=int(260 * r), card=0.45)
        place(b, (x, y), z=E.ground_height(x, y) - 0.15)
    place(A.build_boulder(), L['boulder'])
    place(A.build_fairy_chimney(), L['chimney'])
    t2, _ = A.build_tree('tree_small', seed=9, height=4.2, n_cards=650, card=0.7, pal=A.LEAF_PAL_OLIVE)
    place(t2, L['tree2'])
    place(A.build_stone_wall(length=7.0), L['wall'])
    w2 = A.build_stone_wall('stone_wall_b', length=4.0, seed=8)
    place(w2, (-8.4, 5.0, 0.2))
    E.build_pebbles()
    avoid = [(L['cottage'][0], L['cottage'][1], 2.4), (L['tree'][0], L['tree'][1], 0.5), (L['crate'][0], L['crate'][1], 0.5)]
    E.build_grass(avoid=avoid)
    E.build_meadow_flowers()
    if mood != 'night':
        E.build_shadow_casters()
    E.build_backdrop(m)
    E.build_clouds(m)
    E.build_mist(m)
    for o in E.build_foreground():
        pass
    if m['moon']:
        E.build_moon(loc=(-18, 440, 54))
        E.build_stars()
    # characters
    chars = {}
    if with_chars and C is not None:
        chars = C.place_characters(L['lale'], L['lokum'], E.ground_height)
    # lights
    look.world_sky(mood, stars=m['stars'])
    look.add_sun(mood)
    # practicals: lantern, window, candle (warm), scaled by mood
    warm = (1.0, 0.62, 0.28)
    if m['lantern'] > 0:
        look.point_light('lantern_light', lantern_world, warm, 60 * m['lantern'], radius=0.06)
    for mat in bpy.data.materials:
        if mat.name.endswith('emit_lamp'):
            sbk.set_emission(mat, 6.0 * m['lantern'] + 0.2, (1.0, 0.7, 0.35))
        if mat.name.endswith('emit_window'):
            sbk.set_emission(mat, m['window'], (1.0, 0.68, 0.32))
    if m['window'] > 0:
        cx, cy = L['cottage'][:2]
        look.area_light('window_spill', (cx + 1.05, cy - 1.95, 1.55 + E.ground_height(cx, cy)), (math.radians(-90), 0, 0), 1.0, warm,
                        40 * m['window'])
    if chars.get('candle') is not None and m['candle'] > 0:
        look.point_light('candle_light', chars['candle'], (1.0, 0.6, 0.25), 6 * m['candle'], radius=0.02)
    print(f'scene built in {time.time() - t0:.1f}s, objects={len(bpy.data.objects)}')
    return objs


def total_tris():
    return sum(sbk.tri_count(o) for o in bpy.data.objects if o.type == 'MESH')


def main():
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
    mood = argv[0] if argv else 'dawn'
    out = argv[1] if len(argv) > 1 else f'/tmp/sunturn-style-b_fluffy/{mood}.png'
    res = tuple(int(v) for v in argv[2].split('x')) if len(argv) > 2 else (800, 450)
    samples = int(argv[3]) if len(argv) > 3 else 32
    shot = argv[4] if len(argv) > 4 else 'game'
    for k, v in os.environ.items():   # quick look-dev overrides: SBM_sun_dir="-0.9,0.1,0.2"
        if k.startswith('SBM_'):
            key = k[4:]
            look.MOODS[mood][key] = tuple(float(x) for x in v.split(',')) if ',' in v else (float(v) if v[0].isdigit() or v[0] == '-' else v)
    build_scene(mood)
    look.setup_render(res, samples, exposure=look.MOODS[mood]['exposure'], look=look.MOODS[mood].get('look', 'AgX - Medium High Contrast'))
    if shot == 'closeup':
        lx, ly = LAYOUT['lale']
        # ~5 m wide view of Lale and Lokum: same camera language, closer
        look.game_camera(target_x=lx - 0.5, path_y=ly, dist=6.4, height=1.35, look_h=0.75, fstop=2.0)
    else:
        look.game_camera(0.0, 0.0)
    print('tris', total_tris())
    t = time.time()
    look.render(out)
    print(f'render {time.time() - t:.1f}s -> {out}')


if __name__ == '__main__':
    main()
