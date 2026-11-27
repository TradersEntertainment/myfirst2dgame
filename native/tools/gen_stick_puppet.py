#!/usr/bin/env python3
"""Generates the placeholder stick puppet: Data/rigs/stick.json and Data/clips/stick.json.
Owner: M2. Supersedes native/tools/gen_stick.py (ARCH's first scratch version) for these two
files; the clip names of that version are all kept.

The stick puppet exists to exercise every feature of the puppet runtime (st_rig / st_anim):
two spring chains (braid, hanging lantern), a part set with two variants (hat) and one with
seven (the lantern glass shows the band of the flame's hour, MECHANIC R7.2), every socket the
code uses, look-at, breathing, lean, an upper-body layer root, clips with position tracks
(hip bob, hop), one-shots with events, and every clip name of the clip contract
(CORE_ARCHITECTURE 8 + the new kindling clips of docs/design/CORE_DELTA.md, M2).

    python3 native/tools/gen_stick_puppet.py [Sunturn/Content/Sunturn/Data]
"""
import json
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_OUT = os.path.join(HERE, "..", "..", "Sunturn", "Content", "Sunturn", "Data")
X, Y, Z = (1, 0, 0), (0, 1, 0), (0, 0, 1)
BANDS = ["night", "predawn", "dawn", "day", "sunset", "blue", "evening"]


def r5(v):
    return round(v, 5) + 0.0  # + 0.0 turns -0.0 into 0.0


def q_axis(ax, deg):
    h = math.radians(deg) / 2
    s = math.sin(h)
    return [r5(ax[0] * s), r5(ax[1] * s), r5(ax[2] * s), r5(math.cos(h))]


JOINTS = [
    ("root", None, [0, 0, 0]), ("hips", "root", [0, 0.62, 0]), ("spine", "hips", [0, 0.2, 0]),
    ("neck", "spine", [0, 0.26, 0]), ("head", "neck", [0, 0.06, 0]),
    ("arm_l", "spine", [-0.17, 0.22, 0]), ("hand_l", "arm_l", [0, -0.42, 0]),
    ("arm_r", "spine", [0.17, 0.22, 0]), ("hand_r", "arm_r", [0, -0.42, 0]),
    ("leg_l", "hips", [-0.08, 0, 0]), ("foot_l", "leg_l", [0, -0.58, 0]),
    ("leg_r", "hips", [0.08, 0, 0]), ("foot_r", "leg_r", [0, -0.58, 0]),
    ("braid_1", "head", [0, 0.1, 0.14]), ("braid_2", "braid_1", [0, -0.14, 0]),
    # a lantern hanging from the left hand: a two-joint spring chain
    ("lantern_hook", "hand_l", [0, -0.05, -0.03]), ("lantern_body", "lantern_hook", [0, -0.1, 0]),
]

PARTS = [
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
    {"name": "lantern_frame", "joint": "lantern_body", "asset": "tmp_lantern", "pos": [0, -0.08, 0],
     "scale": [0.12, 0.16, 0.12]},
] + [
    {"name": f"glass_{b}", "joint": "lantern_body", "asset": f"tmp_lantern_glass_{b}", "pos": [0, -0.08, 0],
     "scale": [0.1, 0.12, 0.1], "set": "glass", "variant": b} for b in BANDS
] + [
    {"name": "flame", "joint": "lantern_body", "asset": "tmp_flame", "pos": [0, -0.08, 0], "scale": [0.03, 0.05, 0.03]},
]

RIG = {
    "format": 1, "id": "stick", "height": 1.25, "clips": "stick",
    "outfit": {"hat": "straw", "glass": "dawn"},
    "joints": [{"name": n, "parent": p, "pos": pos} for n, p, pos in JOINTS],
    "parts": PARTS,
    "sockets": [
        {"name": "hand_r", "joint": "hand_r", "pos": [0, -0.04, -0.02]},
        {"name": "hand_l", "joint": "hand_l", "pos": [0, -0.04, -0.02]},
        {"name": "back", "joint": "spine", "pos": [0, 0.12, 0.16]},
        {"name": "head_top", "joint": "head", "pos": [0, 0.36, 0]},
        {"name": "lantern", "joint": "lantern_body", "pos": [0, -0.08, 0]},
        {"name": "hip", "joint": "hips", "pos": [0.15, 0.0, -0.05]},
    ],
    "springs": [
        {"name": "braid", "joints": ["braid_1", "braid_2"], "stiffness": 60, "damping": 0.5,
         "gravity": 1.0, "wind": 0.3, "limit": 45},
        {"name": "lantern", "joints": ["lantern_hook", "lantern_body"], "stiffness": 40, "damping": 0.35,
         "gravity": 1.5, "wind": 0.2, "limit": 70},
    ],
    "look": {"head": "head", "neck": "neck", "max_yaw": 60, "max_pitch": 30, "neck_share": 0.35, "speed": 6},
    "breath": {"joint": "spine", "amplitude": 0.01, "rate": 0.25},
    "lean": {"joint": "spine", "max": 10},
    "upper": "spine",
}


def clip(name, frames, loop, tracks, events=(), root_speed=0.0, pos_tracks=()):
    c = {"name": name, "frames": frames, "loop": loop}
    if root_speed:
        c["root_speed"] = root_speed
    by_joint = {}
    for j, rots in tracks:
        assert len(rots) == frames, (name, j)
        by_joint.setdefault(j, {"joint": j})["rot"] = [v for q in rots for v in q]
    for j, poss in pos_tracks:
        assert len(poss) == frames, (name, j)
        by_joint.setdefault(j, {"joint": j})["pos"] = [r5(v) for p in poss for v in p]
    c["tracks"] = list(by_joint.values())
    c["events"] = [{"frame": f, "name": n} for f, n in events]
    return c


def swing(frames, amp, phase=0.0, axis=X):
    return [q_axis(axis, amp * math.sin(2 * math.pi * (i / frames) + phase)) for i in range(frames)]


# Sign convention: rotations about X follow quat_from_pitch_deg (+ turns +Y toward +Z). The
# puppet faces -Z (the camera) at yaw 0, so a limb hanging along -Y swings FORWARD with a
# POSITIVE angle (reach, carry, sit) and a head tips its face down with a NEGATIVE one.
def hold(frames, deg, axis=X):
    return [q_axis(axis, deg) for _ in range(frames)]


def arc(frames, deg, axis=X):
    """0 -> deg -> 0 over a one-shot (sin bump)."""
    return [q_axis(axis, deg * math.sin(math.pi * i / (frames - 1))) for i in range(frames)]


def ramp(frames, d0, d1, axis=X):
    return [q_axis(axis, d0 + (d1 - d0) * i / (frames - 1)) for i in range(frames)]


def bob(frames, amp, base=0.62, cycles=2):
    """Hip height bob for walk cycles (a position track: changes the root->hips bone length)."""
    return [[0, base + amp * math.cos(2 * math.pi * cycles * i / frames), 0] for i in range(frames)]


def walk(name, frames, amp, arm, speed, events=True, hip=0.012):
    t = [("leg_l", swing(frames, amp)), ("leg_r", swing(frames, amp, math.pi)),
         ("arm_l", swing(frames, arm, math.pi)), ("arm_r", swing(frames, arm))]
    ev = [(0, "footstep_l"), (frames // 2, "footstep_r")] if events else []
    return clip(name, frames, True, t, ev, speed, [("hips", bob(frames, hip))] if hip else ())


def build_clips():
    clips = []
    clips.append(clip("idle", 60, True, [("spine", swing(60, 2.0, 0, X)), ("head", swing(60, 3.0, 0.5, Y))]))
    clips.append(clip("idle_hum", 60, True, [("head", swing(60, 6.0, 0, Z))]))
    clips.append(clip("idle_look", 90, False, [("head", swing(90, 35.0, 0, Y))]))
    clips.append(walk("walk", 30, 28, 22, 2.4))
    clips.append(walk("hurry", 20, 40, 35, 4.6, hip=0.02))
    clips.append(walk("walk_cold", 30, 22, 12, 2.4, hip=0.008))
    clips.append(clip("turn", 8, False, [("spine", [q_axis(Y, 180 * i / 7) for i in range(8)])]))
    clips.append(clip("start", 6, False, [("spine", hold(6, -8))]))
    clips.append(clip("stop", 6, False, [("spine", hold(6, 5))]))
    hop_h = [[0, 0.62 + 0.25 * math.sin(math.pi * i / 13), 0] for i in range(14)]
    clips.append(clip("hop", 14, False, [("leg_l", hold(14, 30)), ("leg_r", hold(14, -20))], [(13, "land")],
                      pos_tracks=[("hips", hop_h)]))
    for nm, cw in [("carry_idle", None), ("carry_walk", 30), ("carry_hurry", 20), ("carry2_idle", None), ("carry2_walk", 30)]:
        n = cw or 30
        arms = [("arm_r", hold(n, 70)), ("arm_l", hold(n, 70 if nm.startswith("carry2") else -10))]
        legs = [("leg_l", swing(cw, 28)), ("leg_r", swing(cw, 28, math.pi))] if cw else []
        clips.append(clip(nm, n, True, arms + legs, [(0, "footstep_l"), (n // 2, "footstep_r")] if cw else []))
    for nm, deg in [("reach", 80), ("reach_low", 30), ("reach_high", 160), ("pick_up", 40), ("put_down", 40),
                    ("give", 85), ("light_taper", 75), ("point", 90), ("wave", 150)]:
        clips.append(clip(nm, 18, False, [("arm_r", arc(18, deg))], [(9, "contact")]))
    for nm in ["push", "pull_hold", "crank"]:
        clips.append(clip(nm, 30, True, [("arm_r", swing(30, 25)), ("arm_l", swing(30, 25)), ("spine", hold(30, -12))]))
    clips.append(clip("astrolabe_raise", 12, False, [("arm_r", ramp(12, 0, 100))], [(11, "chime")]))
    clips.append(clip("astrolabe_hold", 30, True, [("arm_r", hold(30, 100)), ("head", hold(30, -15))]))
    clips.append(clip("astrolabe_turn", 20, True, [("arm_r", hold(20, 100)), ("hand_r", swing(20, 25, 0, Z))],
                      [(0, "ratchet"), (10, "ratchet")]))
    clips.append(clip("astrolabe_lower", 12, False, [("arm_r", ramp(12, 100, 0))]))
    clips.append(walk("stairs_up", 30, 40, 18, 1.7))
    clips.append(walk("stairs_down", 30, 30, 18, 1.7))
    clips.append(clip("ladder", 30, True, [("arm_l", swing(30, 40)), ("arm_r", swing(30, 40, math.pi))]))
    clips.append(clip("door_enter", 20, False, [("arm_r", hold(20, 60))]))
    for nm in ["sit", "ride_sit"]:
        clips.append(clip(nm, 30, True, [("leg_l", hold(30, 90)), ("leg_r", hold(30, 90))]))
    clips.append(clip("ride_stand", 30, True, [("spine", swing(30, 2))]))
    clips.append(clip("call", 24, False, [("arm_r", hold(24, 45)), ("head", hold(24, 15, Y))], [(6, "call")]))
    for nm, axis, amp in [("nod", X, 15), ("shake_head", Y, 25)]:
        clips.append(clip(nm, 24, False, [("head", swing(24, amp, 0, axis))]))
    clips.append(clip("cheer", 24, False, [("arm_l", hold(24, 170)), ("arm_r", hold(24, 170))]))
    clips.append(clip("paint", 60, True, [("arm_r", swing(60, 15, 0, Z))]))
    # "The hour in the light" (CORE_DELTA M2): Lale's kindling clips. Full-body one-shots
    # (kneeling lowers the hips with a position track); contact = the frame the flame catches.
    kneel = [[0, 0.62 - 0.22 * math.sin(math.pi * i / 41), 0] for i in range(42)]
    for nm, arm in [("kneel_kindle_match", 70), ("kneel_kindle_lens", 110)]:
        clips.append(clip(nm, 42, False, [("leg_l", arc(42, 80)), ("leg_r", arc(42, 20)), ("arm_r", arc(42, arm)),
                                          ("head", arc(42, -20))], [(24, "contact")], pos_tracks=[("hips", kneel)]))
    clips.append(clip("blow_lantern", 30, False, [("arm_l", arc(30, 60)), ("head", arc(30, -18)), ("spine", arc(30, -8))],
                      [(16, "contact")]))
    clips.append(clip("pinch_taper", 18, False, [("arm_r", arc(18, 75)), ("hand_r", arc(18, 30, Z))], [(10, "contact")]))
    clips.append(clip("reach_up_lamp", 24, False, [("arm_r", arc(24, 165)), ("head", arc(24, 25))], [(13, "contact")]))
    # companion / animal set (same skeleton, so Lokum and actors can share the stick rig)
    for nm in ["trot", "hide", "hidden", "unhide", "crane", "sleep", "wake", "stretch", "pack_ride", "hop_off",
               "light_offer", "peck", "crow", "fly", "blink", "sit_idle", "snore"]:
        if nm == "trot":
            clips.append(walk(nm, 16, 30, 0, 1.6, hip=0.0))
        else:
            clips.append(clip(nm, 24, nm in ("hidden", "sleep", "pack_ride", "sit_idle", "snore", "peck"),
                              [("neck", swing(24, 20, 0, X))], [(12, nm)] if nm in ("crow", "peck") else []))
    # Lokum's kindling clips (CORE_DELTA M2): settle_bloom = the flame stands up as he settles.
    clips.append(clip("settle_bloom", 24, False, [("neck", arc(24, -15)), ("spine", arc(24, 6))], [(12, "bloom")]))
    clips.append(clip("rise_lower", 24, False, [("neck", arc(24, 12))]))
    clips.append(clip("flame_sneeze", 20, False, [("neck", arc(20, 25)), ("head", arc(20, -20))], [(10, "sneeze")]))
    clips.append(clip("crane_flicker", 36, False, [("neck", arc(36, -30)), ("head", swing(36, 10, 0, Y))]))
    names = [c["name"] for c in clips]
    assert len(names) == len(set(names)), "duplicate clip names"
    return clips


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_OUT
    clips = build_clips()
    clipset = {"format": 1, "id": "stick", "rig": "stick", "fps": 30, "clips": clips}
    with open(os.path.join(out, "rigs", "stick.json"), "w", encoding="utf-8") as f:
        json.dump(RIG, f, indent=1, ensure_ascii=False)
        f.write("\n")
    with open(os.path.join(out, "clips", "stick.json"), "w", encoding="utf-8") as f:
        json.dump(clipset, f, separators=(",", ":"), ensure_ascii=False)
        f.write("\n")
    print(len(clips), "clips,", len(RIG["joints"]), "joints,", len(PARTS), "parts")


if __name__ == "__main__":
    main()
