"""Place decoded Tripo models at true size in the style-B diorama (or in a neutral stage) and
render named shots. Only parses the Tripo files; nothing from them is executed.

usage: python -I scene_eval.py <job> [WxH] [samples]
Jobs are defined in JOBS below; renders go to /tmp/sunturn-tripo-eval2/render/<job>_<shot>.png
and a placement list to <job>.json (for labelling the sheets).
"""
import json
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SB = os.path.normpath(os.path.join(HERE, '..', 'style_b_fluffy'))
sys.path.insert(0, HERE)
sys.path.insert(0, SB)
import bpy
from mathutils import Vector

import tcommon as T
import look
import scene as S
import environment as E

OUT = '/tmp/sunturn-tripo-eval2/render'
LOOKS = {'as': 'as_is', 'mat': 'matte'}


def pc(x, dy=0.0):
    return E.path_center(x) + dy


# placement: (asset, variant, look, x, y, yaw, label)
JOBS = {
    'tortoise': dict(
        layout={'lale': (-3.2, 0.05)},
        place=[('tortoise', v, l, x, pc(x, -0.15), 72, f'{v}/{l}') for (v, l, x) in
               [('text', 'as', -0.85), ('text', 'mat', -0.4), ('lowpoly', 'as', 0.05), ('lowpoly', 'mat', 0.5),
                ('image', 'as', 0.95), ('image', 'mat', 1.4)]],
        shots={'game': dict(target_x=0.0), 'close': dict(target_x=0.0, path_y=0.0, dist=4.0, height=0.75, look_h=0.2, fstop=5.6)}),
    'rooster': dict(
        place=[('rooster', v, l, x, pc(x, -0.2), 60, f'{v}/{l}') for (v, l, x) in
               [('text', 'as', 0.5), ('text', 'mat', 1.1), ('lowpoly', 'as', 1.7), ('lowpoly', 'mat', 2.3)]],
        shots={'game': dict(target_x=0.0), 'close': dict(target_x=1.0, path_y=0.0, dist=4.5, height=0.9, look_h=0.45, fstop=5.6)}),
    'cat_loaf': dict(
        place=[('cat_loaf', v, l, x, pc(x, -0.35), 25, f'{v}/{l}') for (v, l, x) in
               [('text', 'as', 0.9), ('text', 'mat', 1.5), ('lowpoly', 'as', 2.1), ('lowpoly', 'mat', 2.7)]],
        shots={'game': dict(target_x=0.0), 'close': dict(target_x=1.3, path_y=0.3, dist=4.5, height=0.9, look_h=0.35, fstop=5.6)}),
    'donkey': dict(
        place=[('donkey', v, l, x, pc(x, 0.45), 65, f'{v}/{l}') for (v, l, x) in
               [('text', 'mat', -5.0), ('lowpoly', 'mat', -2.6), ('text', 'as', 1.4), ('lowpoly', 'as', 3.9)]],
        shots={'game': dict(target_x=-0.4), 'close_l': dict(target_x=-3.6, path_y=0.3, dist=9.0, height=1.6, look_h=1.0, fstop=4.0),
               'close_r': dict(target_x=2.4, path_y=0.3, dist=9.0, height=1.6, look_h=1.0, fstop=4.0)}),
    'chimney_as': dict(
        remove=('tree_hero', 'tree_small'),
        place=[('chimney_house', 'text', 'as', -4.4, 7.6, 0, 'text/as'), ('chimney_house', 'lowpoly', 'as', 6.3, 7.4, 0, 'lowpoly/as')],
        shots={'game': dict(target_x=0.4), 'close_l': dict(target_x=-4.4, path_y=7.6, dist=17.0, height=4.0, look_h=4.4, fstop=8.0, focus_y=7.6),
               'close_r': dict(target_x=6.3, path_y=7.4, dist=17.0, height=4.0, look_h=4.4, fstop=8.0, focus_y=7.4)}),
    'chimney_mat': dict(
        remove=('tree_hero', 'tree_small'),
        place=[('chimney_house', 'text', 'mat', -4.4, 7.6, 0, 'text/matte'), ('chimney_house', 'lowpoly', 'mat', 6.3, 7.4, 0, 'lowpoly/matte')],
        shots={'game': dict(target_x=0.4)}),
    # every asset together: raw Tripo model (as generated) next to its ingested contract file
    'all': dict(
        layout={'lale': (1.75, 0.05)},
        remove=('tree_hero', 'tree_small', 'boulder', 'bush1'),
        place=[('donkey', 'text', 'as', -5.4, pc(-5.4, 0.5), 62, 'raw'), ('ingested', 'tpo_donkey_a', '', -3.3, pc(-3.3, 0.5), 62, 'ing'),
               ('tortoise', 'image', 'as', -0.95, pc(-0.95, -0.15), 72, 'raw'), ('ingested', 'tpo_tortoise_a', '', -0.5, pc(-0.5, -0.15), 72, 'ing'),
               ('rooster', 'lowpoly', 'as', 0.15, pc(0.15, -0.2), 60, 'raw'), ('ingested', 'tpo_rooster_a', '', 0.6, pc(0.6, -0.2), 60, 'ing'),
               ('ingested', 'tpo_rooster_b', '', 1.05, pc(1.05, -0.2), 60, 'ing'),
               ('cat_loaf', 'lowpoly', 'as', 2.3, pc(2.3, -0.35), 25, 'raw'), ('ingested', 'tpo_cat_a', '', 2.8, pc(2.8, -0.35), 25, 'ing'),
               ('ingested', 'tpo_cat_b', '', 3.3, pc(3.3, -0.35), 25, 'ing'),
               ('fountain', 'text', 'as', 4.6, pc(4.6, 1.0), 0, 'raw'), ('ingested', 'tpo_fountain_a', '', 5.9, pc(5.9, 1.0), 0, 'ing'),
               ('chimney_house', 'text', 'as', -4.4, 7.6, 0, 'raw'), ('ingested', 'tpo_chimney_a', '', 6.3, 7.4, 0, 'ing')],
        shots={'game': dict(target_x=0.0),
               'close_l': dict(target_x=-2.6, path_y=0.2, dist=8.0, height=1.4, look_h=0.8, fstop=5.6),
               'close_m': dict(target_x=1.2, path_y=0.0, dist=4.6, height=0.85, look_h=0.3, fstop=5.6),
               'close_r': dict(target_x=5.25, path_y=0.9, dist=6.0, height=1.4, look_h=1.0, fstop=5.6)}),
}


def place_model(asset, variant, lk, x, y, yaw, sink=0.0):
    if asset == 'ingested':   # a contract file written by ingest.py: already at true size, origin on the ground
        ob = T.import_plain(os.path.join(HERE, 'ingested', variant + '.glb'), variant)
    else:
        ob = T.load_asset(asset, variant, name=f'tripo_{asset}_{variant}_{lk}')
        T.set_look(ob, LOOKS.get(lk, lk))
    z = E.ground_height(x, y)
    if asset == 'chimney_house' or variant.startswith('tpo_chimney'):
        lo, hi = T.bounds(ob)
        # stand the broad base on the lowest ground point under its footprint
        z = min(E.ground_height(x + dx, y + dy) for dx in (lo[0], 0, hi[0]) for dy in (lo[1], 0, hi[1])) - 0.05
    ob.rotation_euler = (0, 0, math.radians(yaw))
    ob.location = (x, y, z - sink)
    return ob


def camera(shot):
    kw = dict(shot)
    if 'dist' not in kw:
        return look.game_camera(kw.get('target_x', 0.0), 0.0)
    tx = kw.pop('target_x'); py = kw.pop('path_y', 0.0)
    return look.game_camera(tx, py, **kw)


def run(job, res, samples, mood='dawn', shots=None):
    cfg = JOBS[job]
    S.LAYOUT.update(cfg.get('layout', {}))
    S.build_scene(mood)
    for n in tuple(cfg.get('remove', ())) + tuple(x for x in os.environ.get('TE_REMOVE', '').split(',') if x):
        for o in [o for o in bpy.data.objects if o.name.startswith(n)]:
            bpy.data.objects.remove(o, do_unlink=True)
    for (a, v, l, x, y, yaw, lab) in cfg['place']:
        place_model(a, v, l, x, y, yaw)
    m = look.MOODS[mood]
    look.setup_render(res, samples, exposure=m['exposure'], look=m['look'])
    os.makedirs(OUT, exist_ok=True)
    json.dump(dict(job=job, place=cfg['place']), open(f'{OUT}/{job}.json', 'w'))
    for name, shot in cfg['shots'].items():
        if shots and name not in shots:
            continue
        camera(shot)
        look.render(f'{OUT}/{job}_{mood}_{name}.png' if mood != 'dawn' else f'{OUT}/{job}_{name}.png')
        print('rendered', job, name)


if __name__ == '__main__':
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
    job = argv[0]
    res = tuple(int(v) for v in argv[1].split('x')) if len(argv) > 1 else (960, 540)
    samples = int(argv[2]) if len(argv) > 2 else 32
    mood = argv[3] if len(argv) > 3 else 'dawn'
    shots = argv[4].split(',') if len(argv) > 4 else None
    run(job, res, samples, mood, shots)
