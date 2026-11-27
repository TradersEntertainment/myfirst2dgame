import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy, sbk, look, characters as C
sbk.reset_scene()
res = C.place_characters((0.0, 0.0), (-0.6, -0.25), lambda x, y: 0.0)
sbk.box('ground', (30, 30, 0.2), loc=(0, 0, -0.1), bevel=0, mat=sbk.make_mat('g', color=(0.62,0.55,0.45)))
look.setup_render((800, 800), 32, exposure=0.2)
look.world_sky('dawn'); look.add_sun('dawn')
look.point_light('candle', res['candle'], (1,0.6,0.25), 3, 0.02)
look.game_camera(0.05, 0, dist=2.6, height=0.95, look_h=0.75, vfov=22, fstop=8)
look.render(sys.argv[-1])
