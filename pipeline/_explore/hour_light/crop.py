"""Inspection helper: crop the cottage band of a render and enlarge it 2x."""
import sys
from PIL import Image
src, dst = sys.argv[1], sys.argv[2]
box = tuple(float(v) for v in (sys.argv[3].split(',') if len(sys.argv) > 3 else '0,0.28,1,0.72'.split(',')))
im = Image.open(src)
W, H = im.size
c = im.crop((int(box[0] * W), int(box[1] * H), int(box[2] * W), int(box[3] * H)))
c = c.resize((c.width * 2, c.height * 2), Image.LANCZOS) if c.width < 1200 else c
c.save(dst)
