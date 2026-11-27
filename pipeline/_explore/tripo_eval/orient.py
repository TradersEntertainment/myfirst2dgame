"""Four-side flat renders of every decoded Tripo file, to read off which way each one faces.
usage: python -I orient.py <out.jpg>"""
import glob, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
from PIL import Image, ImageDraw
import tcommon as T

out = sys.argv[-1]
pattern = sys.argv[-2] if len(sys.argv) > 2 else '*.glb'
tmp = '/tmp/sunturn-tripo-eval2/work/orient'
os.makedirs(tmp, exist_ok=True)
files = sorted(glob.glob(os.path.join(T.DEC, pattern)))
views = [('from -Y (our camera)', (0, -4, 0.5)), ('from +X', (4, 0, 0.5)), ('from +Y', (0, 4, 0.5)), ('top, -Y down', (0, -0.001, 4))]
C = 220
sheet = Image.new('RGB', (C * 4 + 200, C * len(files)), (40, 40, 40))
d = ImageDraw.Draw(sheet)
for r, f in enumerate(files):
    name = os.path.basename(f)[:-4]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    ob = T.import_plain(f)
    T.normalise(ob, 0, 'height', 1.0)
    T.set_look(ob, 'flat')
    T.studio_world(1.0, (0.3, 0.3, 0.3))
    T.cycles((C, C), 4)
    d.text((5, r * C + 5), name, fill=(255, 255, 0))
    for c, (lab, loc) in enumerate(views):
        cam = T.camera(loc, (0, 0, 0.5), ortho=1.6)
        p = f'{tmp}/{name}_{c}.png'
        T.render(p)
        sheet.paste(Image.open(p).convert('RGB'), (200 + c * C, r * C))
        if r == 0:
            d.text((200 + c * C + 5, 5), lab, fill=(255, 255, 255))
sheet.save(out, quality=88)
print('wrote', out)
