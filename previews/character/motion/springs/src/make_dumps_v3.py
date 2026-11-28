"""lale-body close-out: every dump the v3 strips, the judge sheet and the blind rounds use (scratch layout <lb>)."""
import json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import springlab as L
HERE = os.path.dirname(os.path.abspath(__file__))
V2CLIPS = "/tmp/sunturn-charmotion/lale_v2/v2/data/clips/lale_v2.json"
def go(cfgname, tag, script, clips, wind="-0.6,0,0", extra=None, gust=0.0):
    cfg = json.load(open(os.path.join(HERE, cfgname)))
    data = L.write_data(cfg, tag, clips)
    wd = os.path.join(L.LB, "dumps", "strip3", tag); os.makedirs(wd, exist_ok=True)
    out = os.path.join(wd, "d.json")
    js = L.dump(cfg, data, open(os.path.join(HERE, script)).read(), out, fps=120, wind=wind, gust=gust)
    print(tag, len(js["samples"]), flush=True)
    return out
want = sys.argv[1:] or ["after_seq", "after_stop", "after_turn", "before_turn", "after_kneel", "before_kneel", "after_wind", "before_wind"]
J = {"after_seq": ("AFTER3.json", "seq_keyed.txt", V2CLIPS), "after_stop": ("AFTER3.json", "stop_keyed.txt", V2CLIPS),
     "after_turn": ("AFTER3.json", "seq_turn.txt", V2CLIPS), "before_turn": ("BEFORE.json", "seq_turn.txt", V2CLIPS),
     "after_kneel": ("AFTER3.json", "seq_kneel.txt", V2CLIPS), "before_kneel": ("BEFORE.json", "seq_kneel.txt", V2CLIPS),
     "after_wind": ("AFTER3.json", "wind.txt", V2CLIPS), "before_wind": ("BEFORE.json", "wind.txt", None)}
for w in want:
    c, s, cl = J[w]
    go(c, w, s, cl, wind=("-3.0,0,0" if "wind" in w else "-0.6,0,0"), gust=(1.0 if "wind" in w else 0.0))
