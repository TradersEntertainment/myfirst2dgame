# Generates the placeholder stick puppet rig + clips (scratch tool; output is committed data).
import json, math, sys
out = sys.argv[1]

def q_axis(ax, deg):
    r = math.radians(deg) / 2
    s = math.sin(r)
    return [round(ax[0]*s, 5), round(ax[1]*s, 5), round(ax[2]*s, 5), round(math.cos(r), 5)]
X = (1, 0, 0); Z = (0, 0, 1); Y = (0, 1, 0)

joints = [
    ("root", None, [0, 0, 0]), ("hips", "root", [0, 0.62, 0]), ("spine", "hips", [0, 0.2, 0]),
    ("neck", "spine", [0, 0.26, 0]), ("head", "neck", [0, 0.06, 0]),
    ("arm_l", "spine", [-0.17, 0.22, 0]), ("hand_l", "arm_l", [0, -0.42, 0]),
    ("arm_r", "spine", [0.17, 0.22, 0]), ("hand_r", "arm_r", [0, -0.42, 0]),
    ("leg_l", "hips", [-0.08, 0, 0]), ("foot_l", "leg_l", [0, -0.58, 0]),
    ("leg_r", "hips", [0.08, 0, 0]), ("foot_r", "leg_r", [0, -0.58, 0]),
    ("braid_1", "head", [0, 0.1, 0.14]), ("braid_2", "braid_1", [0, -0.14, 0]),
]
rig = {
    "format": 1, "id": "stick", "height": 1.25, "clips": "stick",
    "joints": [{"name": n, "parent": p, "pos": pos} for n, p, pos in joints],
    "parts": [
        {"name": "torso", "joint": "spine", "asset": "cal_cube", "pos": [0, 0.12, 0], "scale": [0.28, 0.34, 0.16]},
        {"name": "pelvis", "joint": "hips", "asset": "cal_cube", "pos": [0, 0.04, 0], "scale": [0.24, 0.12, 0.14]},
        {"name": "head", "joint": "head", "asset": "cal_cube", "pos": [0, 0.17, 0], "scale": [0.3, 0.32, 0.28]},
        {"name": "arm_l", "joint": "arm_l", "asset": "cal_cube", "pos": [0, -0.2, 0], "scale": [0.07, 0.4, 0.07]},
        {"name": "arm_r", "joint": "arm_r", "asset": "cal_cube", "pos": [0, -0.2, 0], "scale": [0.07, 0.4, 0.07]},
        {"name": "leg_l", "joint": "leg_l", "asset": "cal_cube", "pos": [0, -0.28, 0], "scale": [0.09, 0.56, 0.09]},
        {"name": "leg_r", "joint": "leg_r", "asset": "cal_cube", "pos": [0, -0.28, 0], "scale": [0.09, 0.56, 0.09]},
        {"name": "braid", "joint": "braid_1", "asset": "cal_cube", "pos": [0, -0.08, 0], "scale": [0.05, 0.2, 0.05]},
        {"name": "hat_straw", "joint": "head", "asset": "tmp_hat_straw", "pos": [0, 0.34, 0], "set": "hat", "variant": "straw"},
        {"name": "hat_cold", "joint": "head", "asset": "tmp_hat_cold", "pos": [0, 0.33, 0], "set": "hat", "variant": "cold"},
    ],
    "sockets": [
        {"name": "hand_r", "joint": "hand_r", "pos": [0, -0.04, -0.02]},
        {"name": "hand_l", "joint": "hand_l", "pos": [0, -0.04, -0.02]},
        {"name": "back", "joint": "spine", "pos": [0, 0.12, 0.16]},
        {"name": "head_top", "joint": "head", "pos": [0, 0.36, 0]},
        {"name": "lantern", "joint": "spine", "pos": [0, 0.32, 0.05]},
        {"name": "hip", "joint": "hips", "pos": [0.15, 0.0, -0.05]},
    ],
    "springs": [{"name": "braid", "joints": ["braid_1", "braid_2"], "stiffness": 60, "damping": 0.5,
                 "gravity": 1.0, "wind": 0.3, "limit": 45}],
    "look": {"head": "head", "neck": "neck", "max_yaw": 60, "max_pitch": 30, "neck_share": 0.35, "speed": 6},
    "breath": {"joint": "spine", "amplitude": 0.01, "rate": 0.25},
    "outfit": {"hat": "straw"},
}

def clip(name, frames, loop, tracks, events=(), root_speed=0.0):
    c = {"name": name, "frames": frames, "loop": loop}
    if root_speed: c["root_speed"] = root_speed
    c["tracks"] = [{"joint": j, "rot": [v for qq in rots for v in qq]} for j, rots in tracks]
    c["events"] = [{"frame": f, "name": n} for f, n in events]
    return c

def swing(frames, amp, phase=0.0, axis=X):
    return [q_axis(axis, amp * math.sin(2 * math.pi * (i / frames) + phase)) for i in range(frames)]

def hold(frames, deg, axis=X):
    return [q_axis(axis, deg) for _ in range(frames)]

def walk(name, frames, amp, arm, speed, events=True):
    t = [("leg_l", swing(frames, amp)), ("leg_r", swing(frames, amp, math.pi)),
         ("arm_l", swing(frames, arm, math.pi)), ("arm_r", swing(frames, arm))]
    ev = [(0, "footstep_l"), (frames // 2, "footstep_r")] if events else []
    return clip(name, frames, True, t, ev, speed)

clips = []
clips.append(clip("idle", 60, True, [("spine", swing(60, 2.0, 0, X)), ("head", swing(60, 3.0, 0.5, Y))]))
clips.append(clip("idle_hum", 60, True, [("head", swing(60, 6.0, 0, Z))]))
clips.append(clip("idle_look", 90, False, [("head", swing(90, 35.0, 0, Y))]))
clips.append(walk("walk", 30, 28, 22, 2.4))
clips.append(walk("hurry", 20, 40, 35, 4.6))
clips.append(walk("walk_cold", 30, 22, 12, 2.4))
clips.append(clip("turn", 8, False, [("spine", [q_axis(Y, 180 * i / 7) for i in range(8)])]))
clips.append(clip("start", 6, False, [("spine", hold(6, 8))]))
clips.append(clip("stop", 6, False, [("spine", hold(6, -5))]))
clips.append(clip("hop", 14, False, [("leg_l", hold(14, -30)), ("leg_r", hold(14, 20))], [(13, "land")]))
for nm, cw in [("carry_idle", None), ("carry_walk", 30), ("carry_hurry", 20), ("carry2_idle", None), ("carry2_walk", 30)]:
    arms = [("arm_r", hold(cw or 30, -70)), ("arm_l", hold(cw or 30, -70 if nm.startswith("carry2") else 10))]
    legs = [("leg_l", swing(cw, 28)), ("leg_r", swing(cw, 28, math.pi))] if cw else []
    clips.append(clip(nm, cw or 30, True, arms + legs, [(0, "footstep_l"), ((cw or 30) // 2, "footstep_r")] if cw else []))
for nm, deg in [("reach", -80), ("reach_low", -30), ("reach_high", -160), ("pick_up", -40), ("put_down", -40), ("give", -85),
                ("light_taper", -75), ("point", -90), ("wave", -150)]:
    clips.append(clip(nm, 18, False, [("arm_r", [q_axis(X, deg * math.sin(math.pi * i / 17)) for i in range(18)])],
                      [(9, "contact")]))
for nm in ["push", "pull_hold", "crank"]:
    clips.append(clip(nm, 30, True, [("arm_r", swing(30, 25)), ("arm_l", swing(30, 25)), ("spine", hold(30, 12))]))
clips.append(clip("astrolabe_raise", 12, False, [("arm_r", [q_axis(X, -100 * i / 11) for i in range(12)])], [(11, "chime")]))
clips.append(clip("astrolabe_hold", 30, True, [("arm_r", hold(30, -100)), ("head", hold(30, -15))]))
clips.append(clip("astrolabe_turn", 20, True, [("arm_r", hold(20, -100)), ("hand_r", swing(20, 25, 0, Z))], [(0, "ratchet"), (10, "ratchet")]))
clips.append(clip("astrolabe_lower", 12, False, [("arm_r", [q_axis(X, -100 * (1 - i / 11)) for i in range(12)])]))
clips.append(walk("stairs_up", 30, 40, 18, 1.7))
clips.append(walk("stairs_down", 30, 30, 18, 1.7))
clips.append(clip("ladder", 30, True, [("arm_l", swing(30, 40)), ("arm_r", swing(30, 40, math.pi))]))
clips.append(clip("door_enter", 20, False, [("arm_r", hold(20, -60))]))
for nm in ["sit", "ride_sit"]:
    clips.append(clip(nm, 30, True, [("leg_l", hold(30, -90)), ("leg_r", hold(30, -90))]))
clips.append(clip("ride_stand", 30, True, [("spine", swing(30, 2))]))
clips.append(clip("call", 24, False, [("arm_r", hold(24, -45)), ("head", hold(24, 15, Y))], [(6, "call")]))
for nm, axis, amp in [("nod", X, 15), ("shake_head", Y, 25)]:
    clips.append(clip(nm, 24, False, [("head", swing(24, amp, 0, axis))]))
clips.append(clip("cheer", 24, False, [("arm_l", hold(24, -170)), ("arm_r", hold(24, -170))]))
clips.append(clip("paint", 60, True, [("arm_r", swing(60, 15, 0, Z))]))
# companion / animal set (same skeleton, so Lokum and actors can share the stick rig)
for nm in ["trot", "hide", "hidden", "unhide", "crane", "sleep", "wake", "stretch", "pack_ride", "hop_off", "light_offer",
           "peck", "crow", "fly", "blink", "sit_idle", "snore"]:
    if nm in ("trot",):
        clips.append(walk(nm, 16, 30, 0, 1.6))
    else:
        clips.append(clip(nm, 24, nm in ("hidden", "sleep", "pack_ride", "sit_idle", "snore", "peck"),
                          [("neck", swing(24, 20, 0, X))], [(12, nm)] if nm in ("crow", "peck") else []))

clipset = {"format": 1, "id": "stick", "rig": "stick", "fps": 30, "clips": clips}
with open(f"{out}/rigs/stick.json", "w") as f:
    json.dump(rig, f, indent=1, ensure_ascii=False); f.write("\n")
with open(f"{out}/clips/stick.json", "w") as f:
    json.dump(clipset, f, separators=(",", ":"), ensure_ascii=False); f.write("\n")
names = sorted(c["name"] for c in clips)
print(len(clips), "clips")
