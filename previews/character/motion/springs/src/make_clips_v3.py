"""lale-body close-out: lale_v2_clips.json gets (1) the landing's fourth hem key (contact +3.9 frames at 60 Hz),
(2) the run's contact cloth from cloth_v2_run_contact (bell halved), (3) two TEST clips so the springs can be shown
on a turn and a kneel (bake-time only; part C authors the real clips): turn_skid_test, kneel_test."""
import json
P = "/home/user/myfirst2dgame/pipeline/charmotion/specs/lale_v2_clips.json"
c = json.load(open(P))
by = {x["name"]: x for x in c["clips"]}
j = by["jump_keyed"]
keys = [k for k in j["keys"] if k.get("cloth") != "cloth_v2_jump_land_late2"]
new = {"t": 0.755, "pose": "jump_land", "set": {}, "curve": "ease", "cloth": "cloth_v2_jump_land_late2",
       "about": "cloth-only key, contact +4.8 frames (60 Hz): the hem nearly down (14 deg); the slap follows"}
i = [k["t"] for k in keys].index(0.775)
keys.insert(i, new)
j["keys"] = keys
for k in keys:
    if k.get("cloth") == "cloth_v2_jump_land_late":
        k["t"] = 0.73
for k in by["run_keyed"]["keys"]:
    if k.get("cloth") == "cloth_run_contact":
        k["cloth"] = "cloth_v2_run_contact"
c["clips"] = [x for x in c["clips"] if x["name"] not in ("turn_skid_test", "kneel_test")]
c["clips"].append({"name": "turn_skid_test", "frames": 60, "loop": False, "root_speed": 0.0, "curve": "spline",
    "about": "TEST only (lale-body close-out): run -> skid -> run back, body keys borrowed from the stop and the run; the facing turns in the test script (yaw), so the skirt and the loop answer a real 180 deg turn",
    "keys": [{"t": 0.0, "pose": "run_contact", "mirror": True, "arms": "run_arms_back", "cloth": "cloth_v2_run_contact",
              "set": {"leg.r.ankle": [-0.08, 0.22, 0.4], "leg.r.pitch": 45}},
             {"t": 0.12, "pose": "stop_brake", "curve": "ease", "cloth": "cloth_rest"},
             {"t": 0.3, "pose": "stop_settle", "curve": "ease", "cloth": "cloth_rest"},
             {"t": 0.5, "pose": "run_contact", "arms": "run_arms_fwd", "cloth": "cloth_v2_run_contact"}],
    "events": []})
c["clips"].append({"name": "kneel_test", "frames": 240, "loop": False, "root_speed": 0.0, "curve": "spline",
    "about": "TEST only (lale-body close-out): from the ready stance down onto the right knee and held; the back tails fall to the ground (R5 ground) and the left front drapes over the raised thigh (R4 capsules)",
    "keys": [{"t": 0.0, "pose": "stop_settle", "cloth": "cloth_rest"},
             {"t": 0.6, "pose": "kneel_r_v2", "curve": "ease", "cloth": "cloth_rest"},
             {"t": 2.0, "pose": "kneel_r_v2", "cloth": "cloth_rest"}],
    "events": []})
json.dump(c, open(P, "w"), indent=1)
print([x["name"] for x in c["clips"]])
