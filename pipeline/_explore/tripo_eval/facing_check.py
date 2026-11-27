"""After tcommon.load_asset every model should look at the camera from -Y. Renders each one
from -Y and from -X (profile, face should point left... i.e. toward -Y = image right? no: see sheet)."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
from PIL import Image, ImageDraw
import tcommon as T
out = sys.argv[-1]
pairs = [tuple(a.split(':')) for a in sys.argv[1:-1]] or [('tortoise', 'text'), ('tortoise', 'lowpoly'), ('tortoise', 'image'), ('rooster', 'text'), ('rooster', 'lowpoly'),
         ('cat_loaf', 'text'), ('cat_loaf', 'lowpoly'), ('donkey', 'text'), ('donkey', 'lowpoly'), ('chimney_house', 'text'), ('chimney_house', 'lowpoly')]
C = 200
sheet = Image.new('RGB', (C * len(pairs), C * 2), (40, 40, 40)); d = ImageDraw.Draw(sheet)
for i, (a, v) in enumerate(pairs):
    for j, loc in enumerate(((0, -4, 0.5), (4, 0, 0.5))):
        bpy.ops.wm.read_factory_settings(use_empty=True)
        ob = T.load_asset(a, v); lo, hi = T.bounds(ob); h = float(max(hi - lo))
        ob.scale = (1 / h,) * 3
        T.set_look(ob, 'flat'); T.studio_world(1.0, (0.3, 0.3, 0.3)); T.cycles((C, C), 4)
        T.camera(loc, (0, 0, 0.35), ortho=1.3)
        p = f'/tmp/sunturn-tripo-eval2/work/fc_{i}_{j}.png'; T.render(p)
        sheet.paste(Image.open(p).convert('RGB'), (i * C, j * C))
    d.text((i * C + 4, 4), f'{a[:8]} {v}', fill=(255, 255, 0))
d.text((4, C + 4), 'row 2: from +X (face should point right)', fill=(255, 255, 255))
sheet.save(out, quality=88)
