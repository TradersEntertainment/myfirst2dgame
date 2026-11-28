"""charmotion.render with the POLE HIDDEN (lale-body close-out): the strangers read the lance carry as "a warrior
charging" 5/5 and judged the cloth on a body that reads as combat; the spring strips are shown without the prop.
Same arguments as `python -m charmotion.render`; add --show-pole to keep it."""
import sys
sys.path.insert(0, "/home/user/myfirst2dgame/pipeline")
from charmotion import render as R
_orig = R.set_visibility
SHOW = "--show-pole" in sys.argv
def set_visibility(*a, **k):
    _orig(*a, **k)
    if SHOW:
        return
    for o in R.figure_objects():
        if "pole" in o.name.lower():
            o.hide_render = True
            o.hide_viewport = True
R.set_visibility = set_visibility
if __name__ == "__main__":
    R.main([x for x in sys.argv[1:] if x != "--show-pole"])
