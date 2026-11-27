"""Orthographic vertex-density silhouettes (side, top, front) of a GLB, no rendering.
Run: python project_views.py <model.glb> <out.png> [--length-m 0.38]
Scales the long horizontal axis of the carapace to --length-m and draws a 1 cm grid, so the shell's height,
the plastron clearance and the leg scales can be read off in metres."""
import sys, argparse
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
import numpy as np
import bpy
from PIL import Image, ImageDraw
from character import common

ap = argparse.ArgumentParser(); ap.add_argument('glb'); ap.add_argument('out')
ap.add_argument('--length-m', type=float, default=None, help='scale so the measured shell length equals this')
ap.add_argument('--px-per-m', type=float, default=1600)
a = ap.parse_args()
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(common.decode(a.glb)))
V = []; F = []
off = 0
for o in bpy.context.scene.objects:
    if o.type != 'MESH':
        continue
    m = o.data
    v = np.array([o.matrix_world @ p.co for p in m.vertices]); V.append(v)
    for p in m.polygons:
        F.append([i + off for i in p.vertices[:3]])
    off += len(v)
V = np.concatenate(V); F = np.array(F)
V -= V.min(0)
scale = 1.0
if a.length_m:
    # shell length: X extent of vertices above 45 % of height (excludes legs and a lowered head)
    z = V[:, 2]; sel = z > 0.45 * z.max()
    shell_len = np.ptp(V[sel, 0])
    scale = a.length_m / shell_len
    print('shell length (file units, above 45 %% height): %.3f -> scale %.4f' % (shell_len, scale))
V *= scale
ppm = a.px_per_m

def view(ix, iy, flip_y=True):
    P = V[:, [ix, iy]]
    w = int(np.ceil(P[:, 0].max() * ppm)) + 20; h = int(np.ceil(P[:, 1].max() * ppm)) + 20
    im = Image.new('L', (w, h), 255); d = ImageDraw.Draw(im)
    for tri in F:
        pts = [(10 + P[i, 0] * ppm, (h - 10 - P[i, 1] * ppm) if flip_y else 10 + P[i, 1] * ppm) for i in tri]
        d.polygon(pts, fill=60)
    for k in range(0, int(max(w, h) / ppm * 100) + 1):
        x = 10 + k * ppm / 100
        c = 150 if k % 10 else 0
        d.line([(x, 0), (x, h)], fill=c if k % 10 == 0 else 200)
        d.line([(0, h - x), (w, h - x)], fill=c if k % 10 == 0 else 200)
    return im
side = view(0, 2); top = view(0, 1, flip_y=False); front = view(1, 2)
W = side.width + front.width + 30; H = side.height + top.height + 30
sheet = Image.new('L', (W, H), 255)
sheet.paste(side, (10, 10)); sheet.paste(front, (side.width + 20, 10)); sheet.paste(top, (10, side.height + 20))
sheet.convert('RGB').save(a.out, quality=90)
ext = np.ptp(V, 0)
print('extent m (x,y,z):', ext.round(3))
z = V[:, 2]; sel = z > 0.45 * z.max()
print('shell length m: %.3f, total height m: %.3f, ratio total height / shell length: %.3f' % (np.ptp(V[sel, 0]), z.max(), z.max() / np.ptp(V[sel, 0])))
