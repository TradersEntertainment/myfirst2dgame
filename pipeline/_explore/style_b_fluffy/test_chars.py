import sys, os, time, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy, sbk, look, characters as C
sbk.reset_scene()
t=time.time()
res = C.place_characters((0.0, 0.0), (-0.75, -0.15), lambda x, y: 0.0)
print('built', time.time()-t, sum(sbk.tri_count(o) for o in bpy.data.objects if o.name.startswith('chr_lale')), sum(sbk.tri_count(o) for o in bpy.data.objects if o.name.startswith('chr_lokum')))
g = sbk.box('ground', (30, 30, 0.2), loc=(0, 0, -0.1), bevel=0, mat=sbk.make_mat('g', color=(0.55,0.5,0.4)))
look.setup_render((800, 600), 32, exposure=0.1)
look.world_sky('dawn'); look.add_sun('dawn')
look.point_light('candle', res['candle'], (1,0.6,0.25), 3, 0.02)
look.game_camera(-0.35, 0, dist=4.2, height=0.9, look_h=0.6, vfov=24.7, fstop=4)
look.render('/tmp/sunturn-style-b_fluffy/chars.png')
print('render', time.time()-t)
