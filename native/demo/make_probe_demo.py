#!/usr/bin/env python3
"""make_probe_demo.py - writes Sunturn/Content/Sunturn/Data/probe_demo.json, the white light maquette
("Saat Bahcesi") for the Unreal probe (-SunturnProbeFile=probe_demo).

The file holds:
  statics  the maquette's base, path, model trees, the tin of tapers and the post lamp (engine shapes,
           tinted chalk white / pale stone / brass through the tint material);
  kits     one cottage built from engine shapes, repeated at the garden's cottage x;
  looks    what each thing of the place looks like in each of its states, and the actors (Lale,
           Lokum, the taper), as engine-shape parts that the shell scales by the logic's weights;
  garden   every number of the logic (read by stdemo::read_config; equal to the compiled defaults,
           which native/demo's tests check) - tune these on the PC with F5;
  texts    the Turkish-first HUD words (prompts_en: the English line under each prompt).

Engine shapes have their pivot in the middle; the shell lifts them by half their height along their
own up axis (SunturnScenery::MakeTransform). So every part here is given by its CENTRE and converted
to the "pos" the shell expects (pos = centre - R * (0, h/2, 0)). Rotations: roll about +Z (turns +X
toward +Y), pitch about +X (turns +Y toward +Z), yaw about +Y (TECH_SPEC 3); q = yaw * pitch * roll.

Run:  python3 native/demo/make_probe_demo.py   (then: make -C native/demo test)
"""
import json
import math
import os

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
OUT = os.path.join(REPO, "Sunturn", "Content", "Sunturn", "Data", "probe_demo.json")

CHALK = "#ECE7DD"      # the brief: matte chalk white
CHALK_HI = "#F4F0E9"
CHALK_LO = "#DCD5C9"
STONE = "#D2CBBE"      # pale stone ground
PATH = "#E1DBCF"
TABLE = "#47433D"      # the table the maquette stands on
BRASS = "#A8864F"
GLASS_DIM = "#9C978E"  # unlit glass
SMOKE = "#D9D6D0"
FROST = "#F8FAFC"
CAT = "#E6E0D5"

NATIVE_Y = {"cube": 1.0, "sphere": 1.0, "cylinder": 1.0, "cone": 1.0, "plane": 0.0}


def r6(v):
    return round(v + 0.0, 4)


def rot_up(roll, pitch, yaw, h):
    """R * (0, h, 0) for q = yaw * pitch * roll (degrees)."""
    x, y, z = 0.0, h, 0.0
    a = math.radians(roll)            # about +Z
    x, y = x * math.cos(a) - y * math.sin(a), x * math.sin(a) + y * math.cos(a)
    b = math.radians(pitch)           # about +X
    y, z = y * math.cos(b) - z * math.sin(b), y * math.sin(b) + z * math.cos(b)
    c = math.radians(-yaw)            # yaw: positive turns the front (-Z) toward +X
    x, z = x * math.cos(c) + z * math.sin(c), -x * math.sin(c) + z * math.cos(c)
    return x, y, z


def part(shape, centre, scale, tint=None, roll=0.0, pitch=0.0, yaw=0.0, **extra):
    h = NATIVE_Y[shape] * scale[1]
    lx, ly, lz = rot_up(roll, pitch, yaw, h / 2.0)
    p = {"asset": "shape_" + shape,
         "pos": [r6(centre[0] - lx), r6(centre[1] - ly), r6(centre[2] - lz)],
         "scale": [r6(s) for s in scale]}
    if roll:
        p["roll"] = roll
    if pitch:
        p["pitch"] = pitch
    if yaw:
        p["yaw"] = yaw
    if tint:
        p["tint"] = tint
    p.update(extra)
    return p


def quad(centre, w, h, **extra):
    """A camera-facing quad (a plane pitched -90 degrees: it faces -Z) - for the glow material."""
    return part("plane", centre, [w, 1.0, h], pitch=-90.0, **extra)


def disc(centre, d, tint, **extra):
    return part("cylinder", centre, [d, 0.02, d], tint=tint, pitch=-90.0, **extra)


# ------------------------------------------------------------------------------------------------
# One cottage (x relative to the cottage; the front wall at z 3.0)
# ------------------------------------------------------------------------------------------------
def cottage():
    p = []
    p.append(part("cube", [0.0, 1.3, 4.5], [3.6, 2.6, 3.0], CHALK))                      # body
    side = 3.6 / math.sqrt(2.0)
    p.append(part("cube", [0.0, 2.6, 4.5], [side, side, 2.98], CHALK, roll=45.0))        # gable (a diamond)
    p.append(part("cube", [-0.94, 3.54, 4.5], [2.9, 0.12, 3.35], CHALK_HI, roll=45.0))   # roof, left
    p.append(part("cube", [0.94, 3.54, 4.5], [2.9, 0.12, 3.35], CHALK_HI, roll=-45.0))   # roof, right
    p.append(part("cube", [1.0, 4.3, 5.0], [0.4, 1.4, 0.4], CHALK))                     # chimney
    p.append(part("cube", [1.0, 5.03, 5.0], [0.5, 0.06, 0.5], CHALK_HI))                # chimney cap
    p.append(part("cube", [0.0, 0.06, 3.0], [3.7, 0.12, 0.06], CHALK_LO))               # plinth course
    # door, frame, step
    p.append(part("cube", [-0.9, 0.95, 2.985], [0.8, 1.9, 0.04], CHALK_LO))
    p.append(part("cube", [-1.33, 1.0, 2.95], [0.08, 2.0, 0.12], CHALK_HI))
    p.append(part("cube", [-0.47, 1.0, 2.95], [0.08, 2.0, 0.12], CHALK_HI))
    p.append(part("cube", [-0.9, 2.03, 2.95], [0.94, 0.08, 0.14], CHALK_HI))
    p.append(part("cube", [-0.9, 0.08, 2.72], [1.1, 0.16, 0.5], CHALK_HI))               # step
    p.append(part("sphere", [-0.9, 1.0, 2.955], [0.06, 0.06, 0.04], BRASS))              # door knob
    # window: dim glass inset, mullions, sill, window box
    p.append(part("cube", [0.55, 1.45, 2.99], [0.8, 0.9, 0.04], GLASS_DIM))
    p.append(part("cube", [0.55, 1.45, 2.955], [0.04, 0.9, 0.03], CHALK_HI))
    p.append(part("cube", [0.55, 1.45, 2.955], [0.8, 0.04, 0.03], CHALK_HI))
    p.append(part("cube", [0.55, 1.93, 2.95], [0.92, 0.06, 0.1], CHALK_HI))
    p.append(part("cube", [0.55, 0.98, 2.92], [1.0, 0.06, 0.18], CHALK_HI))               # sill
    p.append(part("cube", [0.55, 0.86, 2.83], [0.9, 0.18, 0.2], CHALK))                  # window box
    # the door lamp: brass bracket, cap, base; unlit glass
    p.append(part("cube", [-0.3, 2.36, 2.7], [0.04, 0.04, 0.6], BRASS))
    p.append(part("cube", [-0.3, 2.27, 2.4], [0.24, 0.05, 0.24], BRASS))
    p.append(part("cube", [-0.3, 1.84, 2.4], [0.2, 0.04, 0.2], BRASS))
    p.append(part("cube", [-0.3, 2.05, 2.4], [0.16, 0.38, 0.16], GLASS_DIM, shadows=False))
    # house sign plaque over the door
    p.append(part("cube", [-0.9, 2.32, 2.96], [0.42, 0.3, 0.04], CHALK_HI))
    # laundry posts and line
    p.append(part("cylinder", [1.25, 0.875, 2.2], [0.06, 1.75, 0.06], CHALK))
    p.append(part("cylinder", [2.75, 0.875, 2.2], [0.06, 1.75, 0.06], CHALK))
    p.append(part("cube", [2.0, 1.72, 2.2], [1.5, 0.012, 0.012], CHALK_LO))
    # evening-flower stems by the step, the cat's bowl
    for i, x in enumerate([-1.78, -1.66, -1.54, -1.44]):
        p.append(part("cylinder", [x, 0.18 + 0.02 * (i % 2), 2.6 + 0.04 * (i % 2)], [0.025, 0.36 + 0.04 * (i % 2), 0.025], CHALK))
    p.append(part("cylinder", [0.98, 0.03, 2.5], [0.22, 0.06, 0.22], BRASS))
    return p


# ------------------------------------------------------------------------------------------------
# The things in their states (x relative to the cottage). "grow": "scale" (the default: parts grow
# from their base with the state's weight), "hang" (from their top: laundry), "glow" (a glow quad
# whose colour and level come from the logic: the lit window).
# ------------------------------------------------------------------------------------------------
def looks():
    glories_x = [0.2, 0.37, 0.55, 0.73, 0.9]
    open_glories = [disc([x, 1.0 + 0.03 * (i % 2), 2.76], 0.15, CHALK_HI) for i, x in enumerate(glories_x)]
    closed_glories = [part("cone", [x, 1.0, 2.8], [0.05, 0.1, 0.05], CHALK) for x in glories_x]
    stems = [-1.78, -1.66, -1.54, -1.44]
    open_evening = [disc([x, 0.39 + 0.04 * (i % 2), 2.56 + 0.04 * (i % 2)], 0.17, CHALK_HI) for i, x in enumerate(stems)]
    closed_evening = [part("cone", [x, 0.4 + 0.04 * (i % 2), 2.6 + 0.04 * (i % 2)], [0.05, 0.11, 0.05], CHALK)
                      for i, x in enumerate(stems)]

    def sitting(x, z, head_dx):
        return [part("sphere", [x, 0.15, z], [0.2, 0.3, 0.18], CAT),
                part("sphere", [x + head_dx, 0.33, z - 0.02], [0.13, 0.12, 0.12], CAT),
                part("cone", [x + head_dx - 0.035, 0.41, z - 0.02], [0.035, 0.06, 0.035], CAT),
                part("cone", [x + head_dx + 0.035, 0.41, z - 0.02], [0.035, 0.06, 0.035], CAT),
                part("cylinder", [x - 0.12, 0.03, z], [0.03, 0.22, 0.03], CAT, roll=80.0)]

    cat_curled = [part("sphere", [-0.72, 0.23, 2.72], [0.36, 0.15, 0.3], CAT),
                  part("sphere", [-0.56, 0.24, 2.66], [0.13, 0.1, 0.12], CAT)]
    cat_door = sitting(-0.3, 2.62, 0.0)
    cat_stretched = [part("sphere", [0.25, 0.07, 2.15], [0.56, 0.12, 0.17], CAT),
                     part("sphere", [0.56, 0.08, 2.13], [0.13, 0.11, 0.12], CAT),
                     part("cylinder", [-0.15, 0.03, 2.16], [0.03, 0.3, 0.03], CAT, roll=90.0)]
    cat_bowl = [part("sphere", [0.78, 0.15, 2.5], [0.2, 0.3, 0.18], CAT),
                part("sphere", [0.9, 0.18, 2.49], [0.13, 0.12, 0.12], CAT),
                part("cylinder", [0.62, 0.03, 2.5], [0.03, 0.22, 0.03], CAT, roll=80.0)]

    frost = [part("plane", [0.0, 0.014, 2.0], [2.6, 1.0, 1.2], FROST),
             part("plane", [-1.6, 0.012, 1.7], [1.0, 1.0, 0.6], FROST),
             part("plane", [1.5, 0.012, 1.8], [1.1, 1.0, 0.7], FROST)]

    laundry = [part("cube", [1.55, 1.43, 2.2], [0.44, 0.56, 0.02], CHALK_HI, grow="hang"),
               part("cube", [2.02, 1.48, 2.2], [0.36, 0.46, 0.02], CHALK_HI, grow="hang"),
               part("cube", [2.45, 1.38, 2.2], [0.38, 0.66, 0.02], CHALK_HI, grow="hang")]

    smoke = [part("sphere", [1.02, 5.28, 5.0], [0.26, 0.24, 0.26], SMOKE),
             part("sphere", [1.12, 5.62, 5.0], [0.34, 0.3, 0.34], SMOKE),
             part("sphere", [1.27, 6.02, 5.0], [0.44, 0.38, 0.44], SMOKE)]

    sun = [disc([-0.9, 2.32, 2.93], 0.17, BRASS)]
    moon = [disc([-0.9, 2.32, 2.93], 0.17, BRASS),
            disc([-0.85, 2.35, 2.92], 0.15, CHALK_HI)]

    window_lit = [quad([0.55, 1.45, 2.965], 0.78, 0.88, grow="glow")]

    return {
        "window": [[], window_lit],
        "morning_glory": [closed_glories, open_glories],
        "evening_flower": [closed_evening, open_evening],
        "cat": [cat_curled, cat_door, cat_stretched, cat_bowl],
        "frost": [[], frost],
        "laundry": [[], laundry],
        "smoke": [[], smoke],
        "sign": [moon, sun],
    }


def actors():
    # Relative to the actor's root; x is mirrored by the facing. The flame glass is drawn by the
    # shell at the logic's flame point ("glass").
    lale = [part("cylinder", [0.0, 0.62, 0.0], [0.3, 1.24, 0.24], CHALK_HI, kneel=True),
            part("sphere", [0.0, 1.22, 0.0], [0.38, 0.2, 0.26], CHALK_HI, kneel=True),
            part("sphere", [0.0, 1.47, 0.0], [0.2, 0.25, 0.21], CHALK_HI, kneel=True),
            part("cylinder", [0.17, 1.0, -0.02], [0.06, 0.46, 0.06], CHALK_HI, roll=-25.0, kneel=True)]
    taper = [part("cylinder", [0.25, 0.86, -0.02], [0.025, 0.26, 0.025], CHALK_HI),
             part("cylinder", [0.25, 0.94, -0.02], [0.05, 0.02, 0.05], CHALK)]
    lokum = [part("sphere", [0.0, 0.14, 0.0], [0.5, 0.28, 0.4], CHALK),
             part("sphere", [0.0, 0.05, 0.0], [0.56, 0.08, 0.44], CHALK_LO),
             part("sphere", [0.3, 0.1, 0.0], [0.13, 0.1, 0.11], CHALK_LO),
             part("cube", [0.0, 0.29, 0.0], [0.11, 0.025, 0.11], BRASS),
             part("cube", [0.0, 0.38, 0.0], [0.08, 0.16, 0.08], GLASS_DIM),
             part("cube", [0.0, 0.47, 0.0], [0.11, 0.025, 0.11], BRASS)]
    return {"lale": lale, "taper": taper, "lokum": lokum,
            "glass": {"lokum": 0.24, "taper": 0.14, "lamp": 0.44}}


def statics():
    s = []
    s.append(part("plane", [12.0, -0.6, 30.0], [400.0, 1.0, 300.0], TABLE, shadows=False))   # the table
    s.append(part("cube", [12.0, -0.3, 3.5], [34.0, 0.6, 13.0], STONE))                      # the maquette's base
    s.append(part("cube", [12.0, 0.004, 0.0], [30.0, 0.008, 1.5], PATH, shadows=False))      # the path
    for x in [0.0, 6.0, 12.0, 18.0, 24.0]:                                                  # model trees
        s.append(part("cylinder", [x, 0.8, 8.2], [0.06, 1.6, 0.06], CHALK))
        s.append(part("sphere", [x, 2.25, 8.2], [1.3, 1.5, 1.3], CHALK))
    # the tin of tapers on cottage 2's wall (x 9 - 1.6)
    s.append(part("cube", [7.4, 0.95, 2.97], [0.16, 0.04, 0.06], BRASS))
    s.append(part("cylinder", [7.4, 1.1, 2.9], [0.14, 0.24, 0.14], BRASS))
    for dx in [-0.03, 0.0, 0.03]:
        s.append(part("cylinder", [7.4 + dx, 1.28, 2.9], [0.018, 0.2, 0.018], CHALK_HI))
    # the plain post lamp (the foil): post, brass housing, dim glass
    s.append(part("cylinder", [-1.0, 1.0, 1.0], [0.07, 2.0, 0.07], CHALK))
    s.append(part("cube", [-1.0, 2.0, 1.0], [0.2, 0.04, 0.2], BRASS))
    s.append(part("cube", [-1.0, 2.2, 1.0], [0.16, 0.36, 0.16], GLASS_DIM, shadows=False))
    s.append(part("cube", [-1.0, 2.41, 1.0], [0.24, 0.05, 0.24], BRASS))
    return s


def garden():
    """Exactly the compiled-in defaults of stdemo::Config (st_demo.h); tune on the PC with F5."""
    return {
        "cottage_x": [3.0, 9.0, 15.0, 21.0],
        "front_z": 3.0,
        "path_x": [-2.0, 26.0],
        "anchors": {"window": [0.55, 1.45, 3.0], "morning_glory": [0.55, 0.95, 2.85],
                    "evening_flower": [-1.6, 0.2, 2.6], "cat": [0.2, 0.2, 2.3], "frost": [0.0, 0.0, 2.1],
                    "laundry": [1.8, 1.3, 2.2], "smoke": [1.0, 0.8, 3.4], "sign": [-0.9, 1.0, 2.9]},
        "hours": {"window_lit": [[5.0, 6.75], [18.5, 23.0]], "glory_open": [5.75, 11.5],
                  "evening_open": [16.5, 2.0], "cat_curled": [22.0, 5.0], "cat_door": [5.0, 8.5],
                  "cat_stretched": [11.0, 15.5], "cat_bowl": [18.0, 20.5], "frost": [3.0, 6.75],
                  "laundry_out": [8.5, 17.5], "smoke": [[5.25, 8.0], [18.0, 20.5]], "sign_sun": [6.0, 18.5]},
        "lamps": {"offset": [-0.3, 2.0, 2.4], "reach": 2.8, "grow_s": 0.8, "cd": 4.0,
                  "post": [-1.0, 2.2, 1.0], "post_reach": 2.8, "post_cd": 6.0},
        "tin": {"cottage": 1, "offset": [-1.6, 1.1, 2.9]},
        "lokum": {"z": 0.8, "speed": 0.6, "follow_gap": 1.1, "walk_reach": 1.2, "settled_reach": 3.0,
                  "walk_y": 0.45, "settled_y": 0.55, "bloom_s": 0.8, "shrink_s": 0.5, "kindle_range": 2.0,
                  "cd": 8.0},
        "lale": {"walk": 2.4, "hurry": 4.6, "accel": 12.0, "hand_forward": 0.25, "hand_up": 1.0,
                 "taper_reach": 0.8, "taper_cd": 4.0, "interact_dx": 0.9, "start_x": 6.0},
        "rules": {"quiet_h": 0.25, "exit_margin": 0.3, "switch_margin": 0.25, "actor_dwell_s": 0.5,
                  "smooth_s": 0.6, "hold_s": 0.6, "kindle_beat_s": 1.4, "kindle_strike_s": 1.1,
                  "flame_bloom_s": 0.6, "taker_delay_s": 0.3},
        "sky": {"turn_rate_h": 2.0, "notch_h": 0.25, "start_hour": 18.75},
        "light": {"blend": 0.7, "candle_warm": "#ffcf98", "attenuation_k": 1.5, "max_shadowed": 3,
                  "glass_nits": 6.0, "window_nits": 5.0, "window_color": "#ffc282"},
        "motes": {"per_m": 6.5, "min": 8, "max": 24, "size_night": 0.03, "size_day": 0.09, "day_lux0": 4.0,
                  "day_lux1": 8.0, "faint": 0.3, "intensity_night": 4.0, "intensity_day": 10.0, "pool_fade_s": 0.5},
        "bands": {"from": [23.0, 4.0, 5.75, 8.5, 15.5, 19.5, 21.0],
                  "colors": ["#8affc8", "#b4a8f0", "#ffa8b8", "#fff2b0", "#ffb347", "#7ea2ff", "#ff5e3a"]},
        "camera": {"distance": 16.0, "height": 2.6, "target_y": 1.6, "fov_v": 24.7, "fstop": 8.0,
                   "look_ahead": 1.4, "omega": 2.5},
    }


def texts():
    return {
        "title": "Saat Bahçesi · ışık maketi",
        "help": [
            "Işık maketi: mekaniğin deneme düzeneği; oyunun görüntüsü değildir.",
            "A / D yürü · Shift acele · Tab + A / D ya da tekerlek: göğü çevir",
            "E: yak, al, tut · E basılı: söndür · Q: Lokum kal / gel · Esc — çıkış",
            "Test rig, not the look of the game · A/D walk · Tab+A/D or wheel: sky · E use (hold: put out) · Q stay / come · Esc quit",
        ],
        "prompts": {
            "kindle_lokum": "E — Lokum'un fenerini yak",
            "rekindle_lokum": "E — Lokum'un fenerini yeniden yak",
            "take_taper": "E — bir mum al",
            "return_taper": "E — mumu yerine koy",
            "taper_to_lokum": "E — mumu Lokum'un fenerine tut",
            "taper_to_lamp": "E — mumu fenere tut",
            "put_out_lokum": "E'yi basılı tut — söndür",
            "put_out_lamp": "E'yi basılı tut — söndür",
            "pinch_taper": "E'yi basılı tut — mumu söndür",
            "lokum_stay": "Q — Lokum: kal",
            "lokum_come": "Q — Lokum: gel",
        },
        "prompts_en": {
            "kindle_lokum": "E: kindle Lokum's lantern",
            "rekindle_lokum": "E: rekindle Lokum's lantern (a fresh flame at the sky's hour)",
            "take_taper": "E: take a taper",
            "return_taper": "E: put the taper back",
            "taper_to_lokum": "E: hold the taper to Lokum's lantern",
            "taper_to_lamp": "E: hold the taper to the lamp",
            "put_out_lokum": "hold E: put out",
            "put_out_lamp": "hold E: put out",
            "pinch_taper": "hold E: pinch the taper out",
            "lokum_stay": "Q: Lokum, stay",
            "lokum_come": "Q: Lokum, come",
        },
        "guide": [
            "Lokum'un fenerini yak",
            "Göğü çevir; onun ışığı kendi saatinde kalsın",
            "Ateşi bir mumla bir kapı fenerine taşı",
            "Sokakta üç ayrı saat yaşat",
        ],
        "guide_en": [
            "Kindle Lokum's lantern",
            "Turn the sky; his light keeps its hour",
            "Carry the fire to a door lamp with a taper",
            "Keep three different hours alive on the street",
        ],
        "closing": "Ateş, yakıldığı saati unutmaz.",
        "closing_en": "Fire does not forget the hour it was lit.",
    }


def main():
    doc = {
        "version": 1,
        "about": ("Saat Bahcesi - the white light maquette (a test rig for the mechanic, not the look of the game). "
                  "Generated by native/demo/make_probe_demo.py; loaded with -SunturnProbeFile=probe_demo. "
                  "Scene space S: metres, +X right, +Y up, +Z into the screen. 'garden' holds the logic's numbers "
                  "(stdemo::read_config); F5 reloads them."),
        "demo": "hour_garden",
        "start_hour": 18.75,
        "texts": texts(),
        "statics": statics(),
        "kits": [{"at_x": [3.0, 9.0, 15.0, 21.0], "parts": cottage()}],
        "looks": looks(),
        "actors": actors(),
        "glow": {"window_scale": 1.0, "glass_scale": 1.0, "mote_scale": 1.0, "exposure_ev_day": 0.0,
                 "exposure_ev_night": 0.8},   # garden.lamps.cd 4 and EV 0.8: measured in the real engine (PC round 8)
        "ambience": {"day": "amb_kap_dawn_chorus", "night": "amb_pro_crickets"},
        "garden": garden(),
    }
    text = json.dumps(doc, ensure_ascii=False, indent=1)
    with open(OUT, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(text + "\n")
    print("wrote %s (%d bytes)" % (os.path.relpath(OUT, REPO), len(text.encode("utf-8"))))


if __name__ == "__main__":
    main()
