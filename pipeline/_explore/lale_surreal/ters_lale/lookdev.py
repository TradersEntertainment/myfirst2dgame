"""Quick look-dev: every pose in the atelier, side view (the game camera's side) and three-quarter, small,
few samples. Writes previews/character/surreal/ters_lale/lookdev/<name>.jpg.

    nice -n 10 /opt/sunturn/venv/bin/python -m ters_lale.lookdev --name v2 --poses stand,run,jump,strike,kneel,turn
"""
import argparse
import math
import sys
from pathlib import Path

import bpy
from mathutils import Vector

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
from kit import frames  # noqa: E402
from ters_lale import build as B  # noqa: E402


def shot(pose, yaw, path, res=(420, 560), spp=10, hour='sunset', night=False):
    B.FLAME['hour'] = hour
    F = frames.call_build(B.build, pose)
    F.root.rotation_euler.z = math.radians(yaw)
    if night:
        frames.street()
        frames.night_sky(0.5)
        frames.moon(0.4)
        exp = 0.8
    else:
        frames.atelier()
        exp = 0.0
    cam = frames.camera()
    cd = cam.data
    cd.type = 'ORTHO'
    cd.ortho_scale = 2.3
    cam.location = (0.15, -12, 1.0)
    cam.rotation_euler = (math.radians(90), 0, 0)
    frames.render(str(path), res, spp, exposure=exp)


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument('--name', default='v')
    ap.add_argument('--poses', default='stand,run,jump,strike,kneel,turn')
    ap.add_argument('--yaw', default='0')
    ap.add_argument('--night', action='store_true')
    ap.add_argument('--spp', type=int, default=10)
    a = ap.parse_args(argv)
    from PIL import Image
    out = B.OUT / 'lookdev'
    (out / 'parts').mkdir(parents=True, exist_ok=True)
    tiles = []
    for yaw in [float(y) for y in a.yaw.split(',')]:
        for pose in a.poses.split(','):
            p = out / 'parts' / ('%s_%s_%d.png' % (a.name, pose, yaw))
            shot(pose, yaw, p, spp=a.spp, night=a.night)
            tiles.append(Image.open(p).convert('RGB'))
    w, h = tiles[0].size
    cols = len(a.poses.split(','))
    rows = (len(tiles) + cols - 1) // cols
    sheet = Image.new('RGB', (w * cols, h * rows))
    for i, t in enumerate(tiles):
        sheet.paste(t, ((i % cols) * w, (i // cols) * h))
    sp = out / ('%s.jpg' % a.name)
    sheet.save(sp, quality=90)
    print('LOOKDEV', sp)


if __name__ == '__main__':
    main(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else None)
