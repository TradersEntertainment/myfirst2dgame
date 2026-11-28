"""lale-body close-out (2026-11-28): the cloth keys re-authored after the blind round failed.
- landing: the hem is UP at contact (32 deg summed down the back tails) and comes down over 4 frames at 60 Hz
  (contact 32 -> +2.4 f 22 -> +3.9 f 10 -> +5.7 f slap -6), the fall pose already lifts it (22);
- run: the front panels' bell halved and the side flare (z) cut to a third ("a stiff skirt", 4/5 strangers); the back
  tails carry the trail (cut 15 % only).
Writes pipeline/charmotion/poses/cloth_v2_*.json (scaled copies, every value rounded to 0.1 deg)."""
import json, os
P = "/home/user/myfirst2dgame/pipeline/charmotion/poses"

def load(n):
    return json.load(open(os.path.join(P, n + ".json")))

def save(d):
    with open(os.path.join(P, d["name"] + ".json"), "w") as f:
        json.dump(d, f, indent=1)

def scaled(src, name, about, coat=1.0, fronts=None, tails=None, z=None, braid=1.0, tz=None):
    d = load(src)
    out = {"format": "charmotion-pose/1", "name": name, "about": about, "fk": {}}
    for j, v in d["fk"].items():
        s = coat
        if j.startswith(("coat_fl", "coat_fr")) and fronts is not None: s = fronts
        if j.startswith(("coat_bl", "coat_br")) and tails is not None: s = tails
        if j.startswith("braid"): s = braid
        zs = z if (z is not None and j.startswith("coat")) else s
        if tz is not None and j.startswith(("coat_bl", "coat_br")): zs = tz
        out["fk"][j] = [round(v[0] * s, 1), round(v[1] * s, 1), round(v[2] * zs, 1)]
    return out

ORIG = {}
for n in ("cloth_v2_jump_fall", "cloth_v2_jump_land", "cloth_v2_jump_land_late", "cloth_v2_run_up"):
    bak = os.path.join(os.path.dirname(os.path.abspath(__file__)), "cloth_v2_orig", n + ".json")
    os.makedirs(os.path.dirname(bak), exist_ok=True)
    if not os.path.exists(bak):
        json.dump(load(n), open(bak, "w"), indent=1)
    ORIG[n] = bak

def from_orig(n):
    return json.load(open(ORIG[n]))

def scaled_o(n, name, about, **kw):
    d = from_orig(n)
    tmp = os.path.join(P, "_tmp_" + name + ".json")
    json.dump(d, open(tmp, "w"))
    out = scaled("_tmp_" + name, name, about, **kw)
    os.remove(tmp)
    return out

T = " (lale-body v3 close-out, 2026-11-28; springs add lag on top; hem angles summed down the chain)"
save(scaled_o("cloth_v2_jump_fall", "cloth_v2_jump_fall", "Fall: the hem rides UP round the knees (22 deg): the air lifts it as she drops" + T, coat=22 / 16, braid=1.0))
save(scaled_o("cloth_v2_jump_land", "cloth_v2_jump_land", "Touch-down (contact +0): the feet are down, the hem still up and back (32 deg) and splayed out round the calves (z x3: the tails went into the right calf at x1)" + T, coat=32 / 18, tz=3 * 32 / 18, braid=1.0))
save(scaled_o("cloth_v2_jump_land_late", "cloth_v2_jump_land_late", "Contact +3.3 frames (60 Hz): the hem coming down, 28 deg, splayed round the calves" + T, coat=2.8, tz=3 * 2.8, braid=1.0))
save(scaled_o("cloth_v2_jump_land_late", "cloth_v2_jump_land_late2", "Contact +4.8 frames (60 Hz): the hem nearly down, 14 deg; the slap follows" + T, coat=1.4, tz=3 * 1.4, braid=0.6))
save(scaled_o("cloth_v2_run_up", "cloth_v2_run_up", "Run flight: the LEFT front opens round the driving thigh, HALF the old bell (14 deg summed), side flare cut to a third; the back tails carry the trail (-15 %)" + T, coat=1.0, fronts=0.5, tails=0.85, z=1 / 3.0))
save(scaled("cloth_run_contact", "cloth_v2_run_contact", "Run contact (right heel strike): the draft's key with the right front's bell halved and the side flare cut to a third; the tails keep the trail (-15 %)" + T, fronts=0.5, tails=0.85, z=1 / 3.0))
print("ok")
