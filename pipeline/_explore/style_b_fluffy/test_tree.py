import sys, os, time, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy, sbk, look, assets
from mathutils import Vector
sbk.reset_scene()
t=time.time()
tree, lobes = assets.build_tree()
print('tree tris', sbk.tri_count(tree), time.time()-t)
g = sbk.box('ground', (30, 30, 0.2), loc=(0, 0, -0.1), bevel=0, mat=sbk.make_mat('g', color=(0.45,0.5,0.3)))
mood = sys.argv[-1] if sys.argv[-1] in look.MOODS else 'dawn'
look.setup_render((640, 640), 32)
look.world_sky(mood); look.add_sun(mood)
cam = look.game_camera(0, 0, dist=16, height=3.2, look_h=3.0, vfov=26, fstop=8)
look.render(f'/tmp/sunturn-style-b_fluffy/tree_{mood}.png')
print('render', time.time()-t)
