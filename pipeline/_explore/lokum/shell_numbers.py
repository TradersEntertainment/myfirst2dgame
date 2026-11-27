"""Shell numbers of a generated tortoise (file axes after glTF import: +X long axis, head toward +X, +Z up).
Carapace length = X extent of the vertices whose Z is above the plastron line plus 60 % of the body height,
excluding the head (the head is found as the forward part whose Y half-width is under 30 % of the body's).
Prints carapace length, width, shell height (top minus plastron underside in the middle third), ratios."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
import numpy as np, bpy
from character import common
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(common.decode(sys.argv[1])))
V = np.concatenate([np.array([o.matrix_world @ p.co for p in o.data.vertices]) for o in bpy.context.scene.objects if o.type == 'MESH'])
V -= V.min(0)
x, y, z = V.T
yc = (y.max() + y.min()) / 2
# half-width profile along X
xs = np.linspace(0, x.max(), 101)
hw = np.array([np.abs(y[(x >= xs[i]) & (x < xs[i + 1])] - yc).max() if ((x >= xs[i]) & (x < xs[i + 1])).sum() else 0 for i in range(100)])
body = hw.max()
# from the front, walk back while the slice is narrower than 45 % of the body: that is the head and neck
i = 99
while i > 0 and hw[i] < 0.45 * body:
    i -= 1
front_x = xs[i + 1]
mid = (x > 0.35 * front_x) & (x < 0.65 * front_x) & (np.abs(y - yc) < 0.25 * body)
plastron = z[mid].min()
top = z[x < front_x].max()
shell = (x < front_x) & (z > plastron + 0.15 * (top - plastron))
L = np.ptp(x[shell]); W = np.ptp(y[shell]); H = top - plastron
print(f'head/neck starts at x = {front_x:.3f} of {x.max():.3f} (file units)')
print(f'carapace length {L:.3f}, width {W:.3f}, shell height {H:.3f}, plastron clearance {plastron:.3f}')
print(f'shell height / length = {H/L:.3f}; width / length = {W/L:.3f}; clearance / length = {plastron/L:.3f}')
s = 0.38 / L
print(f'at 0.38 m: height {H*s:.3f} m, width {W*s:.3f} m, clearance {plastron*s:.3f} m, standing top {top*s:.3f} m, total length incl. head {x.max()*s:.3f} m')
