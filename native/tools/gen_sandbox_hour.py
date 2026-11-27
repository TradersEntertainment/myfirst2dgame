"""gen_sandbox_hour.py - writes chapters/sandbox_hour.json: "Saat Bahcesi / Hour Garden", the
readability slice of docs/design/CORE_DELTA.md 6 as chapter data (time mode loop).

Four identical cottages at X = 3, 9, 15, 21 (fronts at z 3.0) with the same kit of things of the
place, each a function of its LOCAL hour; a bracket lamp per door at (X - 0.3, 2.0, 2.4), reach 2.8;
a paw mark per cottage where a settled Lokum sits at (X, 0, 0.8); a tin of tapers on a post in
front of cottage 2; a plain foil lamp in front of the path at (12, 2.0, -1.2). Lale stands at x 6
for every frame. Asset ids and sizes: docs/design/SLICE_ASSETS.md. The frames are produced by
st_sim from solutions/sandbox_hour.sol (dump lines foil t0d t1 t2 t0n t3 t4).

usage: python3 gen_sandbox_hour.py <out.json>
"""
import os
import sys

T, F = True, False
XS = [3.0, 9.0, 15.0, 21.0]


def r(v):
    return round(v, 3)


def kit(n, x):
    """Props, actor, emitter of cottage n at x. Anchor offsets match test_hourlight.cpp."""
    c = "c%d" % n
    props = [
        {"id": c + "_house", "asset": "sbx_cottage", "at": [x, 0, 3.0]},
        {"id": c + "_window", "asset": "sbx_window_glow", "at": [r(x - 0.8), 1.5, 3.04], "of_place": T,
         "hour_anchor": [r(x - 0.8), 1.5, 3.0],
         "binds": [{"param": "emissive", "by": "here",
                    "keys": [[4.9, 0], [5.0, 1], [6.65, 1], [6.75, 0], [18.4, 0], [18.5, 1], [22.9, 1], [23.0, 0]],
                    "interp": "linear"}]},
        {"id": c + "_window_box", "asset": "sbx_window_box", "at": [r(x - 0.8), 0.95, 2.85]},
        {"id": c + "_glories", "asset": "sbx_morning_glory", "at": {"on": c + "_window_box", "socket": "blooms"},
         "of_place": T, "hour_anchor": [r(x - 0.8), 1.0, 2.85],
         "binds": [{"param": "scale", "by": "here", "keys": [[5.6, 0.25], [5.75, 1.0], [11.5, 1.0], [11.65, 0.25]],
                    "interp": "linear"}]},
        {"id": c + "_clump", "asset": "sbx_evening_flower_clump", "at": [r(x + 0.6), 0, 2.7]},
        {"id": c + "_evening_flowers", "asset": "sbx_evening_flower", "at": {"on": c + "_clump", "socket": "blooms"},
         "of_place": T, "hour_anchor": [r(x + 0.6), 0.2, 2.7],
         "binds": [{"param": "scale", "by": "here", "keys": [[1.9, 1.0], [2.05, 0.25], [16.35, 0.25], [16.5, 1.0]],
                    "interp": "linear"}]},
        {"id": c + "_frost", "asset": "sbx_frost_patch", "at": [x, 0.01, 2.0], "of_place": T,
         "hour_anchor": [x, 0.02, 2.0],
         "binds": [{"param": "opacity", "by": "here", "keys": [[2.9, 0], [3.0, 1], [6.65, 1], [6.75, 0]],
                    "interp": "linear"},
                   {"param": "visible", "by": "here", "keys": [[2.9, 0], [3.0, 1], [6.7, 1], [6.75, 0]], "interp": "step"}]},
        {"id": c + "_line", "asset": "sbx_laundry_line", "at": [r(x + 1.8), 0, 2.6]},
        {"id": c + "_laundry", "asset": "sbx_laundry_cloth", "at": {"on": c + "_line", "socket": "line"},
         "of_place": T, "hour_anchor": [r(x + 1.5), 1.0, 2.6],
         "binds": [{"param": "visible", "by": "here", "keys": [[8.4, 0], [8.5, 1], [17.5, 1], [17.6, 0]], "interp": "step"}]},
        {"id": c + "_sign", "asset": "sbx_house_sign", "at": [r(x + 0.4), 2.3, 2.92]},
        {"id": c + "_sign_disc", "asset": "sbx_sign_disc", "at": {"on": c + "_sign", "socket": "disc"},
         "of_place": T, "hour_anchor": [r(x + 0.4), 2.3, 2.9],
         "binds": [{"param": "roll", "by": "here", "keys": [[5.9, 180], [6.0, 0], [18.4, 0], [18.5, 180]],
                    "interp": "linear", "smooth": 0, "blink": 0.15}]},
        {"id": c + "_lamp", "asset": "sbx_bracket_lamp", "at": [r(x - 0.3), 2.0, 2.5],
         "flame": {"point": [0, 0, -0.1], "reach": 2.8, "cd": 30, "radius": 0.8}},
        {"id": c + "_paw", "asset": "sbx_paw_mark", "at": [x, 0.005, 0.8]},
        {"id": c + "_bowl", "asset": "sbx_cat_bowl", "at": [r(x + 1.1), 0, 2.5]},
    ]
    actor = {
        "id": c + "_cat", "rig": "sbx_cat", "at": [r(x + 0.5), 0.4, 2.6], "yaw": 0, "speed": 0.5,
        "of_place": T, "clock": "here", "anchor": [r(x + 0.5), 0.4, 2.6], "idle": ["curl"],
        "schedule": [
            {"from": 22.0, "to": 5.0, "at": [r(x + 0.5), 0.4, 2.6], "clip": "curl", "state": "curled", "transition": "fade"},
            {"from": 5.0, "to": 8.5, "at": [r(x + 0.15), 0, 2.75], "yaw": 0, "clip": "sit_door", "state": "at_door"},
            {"from": 11.0, "to": 15.5, "at": [r(x + 1.0), 0, 2.2], "yaw": -90, "clip": "belly_up", "state": "sprawled"},
            {"from": 18.0, "to": 20.5, "at": [r(x + 1.1), 0, 2.35], "yaw": 180, "clip": "eat", "state": "supper"},
            {"from": 0, "to": 24, "at": [r(x + 0.5), 0.4, 2.6], "clip": "curl", "state": "curled", "transition": "fade"}]}
    smoke = {"id": c + "_smoke", "kind": "smoke", "at": [r(x + 1.0), 4.4, 3.4], "box": [0.1, 0.1, 0.1], "rate": 0,
             "life": 4.0, "particle_size": 0.12, "color": "#cfc9c0a0", "velocity": [0.05, 0.35, 0], "wind": 0.8,
             "of_place": T, "hour_anchor": [r(x + 1.0), 1.2, 3.0],
             "binds": [{"param": "rate", "by": "here",
                        "keys": [[5.1, 0], [5.25, 5], [7.9, 5], [8.0, 0], [17.9, 0], [18.0, 5], [20.4, 5], [20.5, 0]],
                        "interp": "linear"}]}
    return props, actor, smoke


props, actors, particles = [], [], []
for i, x in enumerate(XS):
    p, a, s = kit(i + 1, x)
    props += p
    actors.append(a)
    particles.append(s)
props += [
    {"id": "ground", "asset": "sbx_garden_ground", "at": [12, 0, 1.5]},
    {"id": "taper_post", "asset": "sbx_taper_tin", "at": [9.8, 0, 0.5]},
    {"id": "foil_lamp", "asset": "sbx_post_lamp", "at": [12.0, 0, -1.2],
     "flame": {"point": [0, 2.0, 0], "reach": 2.8, "cd": 30, "radius": 0.8}},
]

rail_nodes = [{"id": "n_w", "pos": [-2, 0, 0]}, {"id": "n_c1", "pos": [3, 0, 0]}, {"id": "n_view", "pos": [6, 0, 0]},
              {"id": "n_c2", "pos": [9, 0, 0]}, {"id": "n_foil", "pos": [12, 0, 0]}, {"id": "n_c3", "pos": [15, 0, 0]},
              {"id": "n_c4", "pos": [21, 0, 0]}, {"id": "n_e", "pos": [26, 0, 0]}]
segs = [("s_w", "n_w", "n_c1"), ("s_1v", "n_c1", "n_view"), ("s_v2", "n_view", "n_c2"), ("s_2f", "n_c2", "n_foil"),
        ("s_f3", "n_foil", "n_c3"), ("s_34", "n_c3", "n_c4"), ("s_4e", "n_c4", "n_e")]
segments = [{"id": i, "a": a, "b": b, "surface": "sfx_cmn_step_stone_01", "priority": 1} for i, a, b in segs]
spots = []
for i, x in enumerate(XS):
    n = i + 1
    rail_nodes.append({"id": "n_p%d" % n, "pos": [x, 0, 0.8]})
    segments.append({"id": "s_p%d" % n, "a": "n_c%d" % n, "b": "n_p%d" % n, "who": "companion", "drop": F, "speed": 0.8})
    spots.append({"id": "paw_%d" % n, "kind": "stay", "at": "n_c%d" % n, "goal": "n_p%d" % n, "radius": 0.8,
                  "icon": "paw"})

chapter = {
    "format": 1,
    "id": "sandbox_hour",
    "meta": {"title": "ch_sandbox_hour_title", "place": "ch_sandbox_hour_place", "numeral": "H", "hour_label": "20:00",
             "lens": "", "next": ""},
    "time": {"mode": "loop", "arc": [0, 24], "start": 20.0, "goal": 20.0, "turn_rate": 2.0, "inertia": 0.25,
             "astrolabe": T},
    "sky": {
        "sun": {"rise": 5.75, "set": 19.5, "peak_elev": 60, "az_rise": -70, "az_set": 70, "night_depth": 30},
        "moon": {"rise": 19.0, "set": 6.5, "peak_elev": 45, "az_rise": 60, "az_set": -60, "night_depth": 20},
        "moon_phase": 0.5,
        "keys": [{"hour": 0.0, "preset": "night_blue"}, {"hour": 5.0, "preset": "night_blue"},
                 {"hour": 5.75, "preset": "blue_hour"}, {"hour": 6.5, "preset": "dawn_warm"},
                 {"hour": 9.0, "preset": "morning_clear"}, {"hour": 12.0, "preset": "noon_clear"},
                 {"hour": 18.0, "preset": "dawn_warm"}, {"hour": 19.75, "preset": "blue_hour"},
                 {"hour": 21.5, "preset": "night_blue"}],
        "gust_rate": 0.2},
    "rail": {"nodes": rail_nodes, "segments": segments},
    "start": {"at": "n_view", "facing": 1, "lokum": "follow", "lokum_at": {"seg": "s_1v", "x": 4.8}, "lokum_flame": F},
    "static": [{"asset": "sbx_hedge", "scatter": [[x, 0, 4.6, 0, 1.0] for x in (0.0, 6.0, 12.0, 18.0, 24.0)],
                "layer": "close"}],
    "props": props,
    "actors": actors,
    "items": [{"id": "taper", "asset": "cmn_taper", "icon": "taper", "at": {"slot": "taper_tin"},
               "flame": {"reach": 0.8}, "consume": "return_home", "home_on_swap": T}],
    "slots": [{"id": "taper_tin", "at": [9.8, 0.95, 0.5], "accepts": ["taper"], "radius": 0.8, "icon": "taper"}],
    "spots": spots,
    "vars": {"arrived": 0, "street_ready": 0},
    "triggers": [
        {"id": "arrive", "when": "t >= 0", "do": [
            {"do": "lens", "lens": "dawn"}, {"do": "lens", "lens": "noon"},
            {"do": "shot", "shot": "street", "time": 0}, {"do": "set", "var": "arrived", "value": 1}]},
        # T4 (a street of hours) latches, then the slice is complete (st_sim "end")
        {"id": "street_done", "when": "hour_at(c1_window, 5.75, 8.5) && hour_at(c2_window, 8.5, 15.5) && "
                                 "hour_at(c3_window, 19.5, 21.0) && hour_at(c4_window, 21.0, 23.0)",
         "do": [{"do": "set", "var": "street_ready", "value": 1}, {"do": "wait", "time": 4.0}, {"do": "complete"}]}],
    "camera": {
        "defaults": {"distance": 22, "height": 3.0, "look_height": 1.8, "fov": 24.7, "lookahead": 0, "smooth": 0.6,
                     "aperture": 5.6, "sensor": 36, "x_lo": 12, "x_hi": 12},
        "shots": [{"id": "street", "pos": [12, 3.2, -19], "look": [12, 1.6, 3.0], "fov": 24.7, "aperture": 5.6,
                   "blend": 0}]},
    "audio": {"music": {"default": "silence", "states": {"silence": {}}},
              "ambience": [{"sound": "amb_pro_town_hush", "gain": 0.5}]},
    "particles": particles,
    "solution": "solutions/sandbox_hour.sol",
}

sys.path.insert(0, os.path.dirname(__file__))
from jsonfmt import dumps  # noqa: E402

with open(sys.argv[1], "w", encoding="utf-8") as f:
    f.write(dumps(chapter))
