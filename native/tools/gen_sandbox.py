import json, sys
out = sys.argv[1]
T = True; F = False

def seg(id, a, b, via=None, **kw):
    d = {"id": id, "a": a, "b": b}
    if via: d["via"] = via
    d.update(kw); return d

chapter = {
 "format": 1,
 "id": "sandbox",
 "meta": {"title": "ch_sandbox_title", "place": "ch_sandbox_place", "numeral": "0", "hour_label": "06:05",
          "lens": "test", "next": "", "outfit": {"hat": "straw"}},
 "time": {"mode": "arc", "arc": [4.75, 7.25], "start": 5.0, "goal": 6.08, "turn_rate": 0.6, "inertia": 0.35, "astrolabe": T},
 "sky": {
   "sun": {"rise": 5.5, "set": 19.5, "peak_elev": 62, "az_rise": -70, "az_set": 70, "night_depth": 30},
   "moon": {"rise": 18.0, "set": 6.2, "peak_elev": 45, "az_rise": 60, "az_set": -60, "night_depth": 20},
   "moon_phase": 0.45,
   "keys": [
     {"hour": 4.75, "preset": "night_blue"},
     {"hour": 5.5, "preset": "blue_hour", "set": {"fog_density": 0.05}},
     {"hour": 6.1, "preset": "dawn_warm"},
     {"hour": 7.25, "preset": "morning_clear"},
     {"hour": 13.0, "preset": "noon_clear"}
   ],
   "binds": [{"param": "wind", "by": "calm", "keys": [[0, 3.0], [1, 0.3]], "interp": "linear", "smooth": 1.5}],
   "gust_rate": 0.25
 },
 "rail": {
   "nodes": [
     {"id": "n_start", "pos": [0, 0, 0]}, {"id": "n_a", "pos": [10, 0, 0]}, {"id": "n_up", "pos": [14, 2.4, 0.6]},
     {"id": "n_up_end", "pos": [19, 2.4, 0.6]}, {"id": "n_b", "pos": [20, 0, 0]}, {"id": "n_c", "pos": [30, 0, 0]},
     {"id": "n_tunnel", "pos": [31.5, 0, 2.5]}, {"id": "n_d", "pos": [34, 0, 0]}, {"id": "n_e", "pos": [48, 0, 0]},
     {"id": "n_top", "pos": [58, 6, 0]}, {"id": "n_top_end", "pos": [60, 6, 0]},
     {"id": "n_in0", "pos": [200, 0, 0]}, {"id": "n_in1", "pos": [210, 0, 0]}
   ],
   "segments": [
     seg("s_start", "n_start", "n_a", surface="tmp_step_stone", priority=1),
     seg("s_stairs", "n_a", "n_up", via=[[12, 1.2, 0.3]], kind="stairs", surface="tmp_step_wood", follow=F),
     seg("s_terrace", "n_up", "n_up_end", surface="tmp_step_wood"),
     seg("s_ab", "n_a", "n_b", surface="tmp_step_stone", priority=1),
     seg("s_bc", "n_b", "n_c", surface="tmp_step_stone", priority=1),
     seg("s_tunnel", "n_c", "n_tunnel", via=[[30.8, 0, 1.2]], who="companion", drop=F, speed=0.8),
     seg("s_gate", "n_c", "n_d", open_if="latch_open", surface="tmp_step_stone", priority=1),
     seg("s_de", "n_d", "n_e", surface="tmp_step_stone", priority=1),
     seg("s_ride", "n_e", "n_top", via=[[52, 2.5, 0.5], [55, 5, 0.3]], kind="ride", drop=F),
     seg("s_top", "n_top", "n_top_end", surface="tmp_step_wood"),
     seg("s_room", "n_in0", "n_in1", surface="tmp_step_wood")
   ]
 },
 "portals": [
   {"id": "door_out", "at": "n_b", "to": "door_in", "fade": 0.4, "key": "up", "icon": "door"},
   {"id": "door_in", "at": "n_in0", "to": "door_out", "fade": 0.4, "key": "up", "icon": "door",
    "do": [{"do": "sound", "sound": "tmp_click"}]}
 ],
 "rides": [
   {"id": "balloon_ride", "path": ["s_ride"], "who": "both", "vehicle": "balloon", "seat": [0, 0.3, 0],
    "lokum_seat": [0.35, 0.3, 0.1], "speed": 1.2, "ease": "in_out_sine", "lale_clip": "ride_stand",
    "lokum_clip": "ride_sit", "shot": "ride_shot",
    "do_end": [{"do": "set", "var": "landed", "value": 1}, {"do": "checkpoint", "id": "cp_top"}]}
 ],
 "start": {"at": "n_start", "facing": 1, "lokum": "asleep", "lokum_at": {"seg": "s_start", "x": 2.0},
           "lokum_flame": {"from": "sky"}},
 "static": [
   {"asset": "cal_board", "at": [-4, 0, 3], "yaw": 0, "layer": "close"},
   {"asset": "tmp_ground", "scatter": [[x, 0, 0, 0, 1] for x in range(-5, 66, 10)], "layer": "play"},
   {"asset": "tmp_house", "at": [6, 0, 4], "yaw": -5, "layer": "close"},
   {"asset": "tmp_house", "at": [24, 0, 5], "yaw": 8, "scale": 1.2, "layer": "close"},
   {"asset": "tmp_tree", "at": [-1, 0, -3], "layer": "fore", "shadows": F},
   {"asset": "tmp_tree", "at": [39, 0, 6], "scale": 1.4, "layer": "close"},
   {"asset": "tmp_hill", "at": [30, 0, 120], "scale": 3, "layer": "distant", "shadows": F},
   {"asset": "tmp_grass", "scatter": [[1.2, 0, 0.7, 10, 1.0], [3.4, 0, 0.9, 40, 0.8], [7.7, 0, 0.8, 75, 1.1],
                                       [15.1, 0, 0.9, 5, 0.9], [26.3, 0, 0.6, 120, 1.2], [44.9, 0, 0.8, 60, 1.0]]},
   {"asset": "tmp_room", "at": [205, 0, 0], "layer": "close"}
 ],
 "props": [
   {"id": "basket_bed", "asset": "tmp_basket_bed", "at": {"seg": "s_start", "x": 2.0}},
   {"id": "bell_prop", "asset": "tmp_bell", "at": [2.6, 1.0, 0.7]},
   {"id": "perch", "asset": "tmp_perch", "at": [8, 0, 0.8]},
   {"id": "windsock", "asset": "tmp_windsock", "at": [9, 0, 1.6],
    "binds": [{"param": "roll", "by": "calm", "keys": [[0, -80], [1, -10]], "interp": "linear", "smooth": 1.0}]},
   {"id": "brazier", "asset": "tmp_brazier", "at": [17, 2.4, 1.0],
    "flame": {"point": [0, 0.8, 0], "reach": 1.5, "light_by": ["taper", "lokum"], "cd": 14,
              "do_lit": [{"do": "set", "var": "brazier_lit", "value": 1}, {"do": "burst", "emitter": "embers", "count": 30},
                         {"do": "sound", "sound": "tmp_chime"}]},
    "binds": [{"param": "emissive", "by": "brazier.lit", "keys": [[0, 0], [1, 6]], "smooth": 0.5}]},
   {"id": "incense", "asset": "tmp_kettle", "at": [19.0, 2.4, 1.0], "of_place": T, "hour_anchor": [19.0, 2.6, 1.0],
    "binds": [{"param": "emissive", "by": "ember", "keys": [[0, 1], [1, 0]], "smooth": 0.3}]},
   {"id": "dawn_lamp", "asset": "tmp_lamp", "at": [12.0, 0, 0.9],
    "flame": {"point": [0, 2.1, 0], "reach": 2.0, "light_by": ["taper"], "glass": T, "radius": 0.8,
              "catch_if": "between(kindle_hour, 5.75, 8.5)",
              "do_lit": [{"do": "set", "var": "dawn_lamp_lit", "value": 1}],
              "do_refused": [{"do": "sound", "sound": "tun_clock_tock", "at": [12.0, 2.1, 0.9]},
                             {"do": "pose", "prop": "dawn_lamp_dial", "pose": "pulse", "time": 0.3},
                             {"do": "pose", "prop": "dawn_lamp_dial", "pose": "base", "time": 0.3}],
              "do_snuffed": [{"do": "sound", "sound": "sfx_cmn_snuff", "at": [12.0, 2.1, 0.9]}]}},
   {"id": "dawn_lamp_dial", "asset": "tmp_disc", "at": {"on": "dawn_lamp", "offset": [0, 1.6, -0.2]}, "scale": 0.3,
    "poses": {"pulse": {"scale": 0.36, "emissive": 4}}},
   {"id": "flower_box", "asset": "tmp_plate", "at": [12.8, 0.9, 1.0], "of_place": T, "hour_anchor": [12.8, 1.0, 1.0],
    "binds": [{"param": "scale_y", "by": "here", "keys": [[5.5, 0.2], [5.75, 1.0], [11.5, 1.0], [11.75, 0.2]],
               "interp": "linear"}]},
   {"id": "garden_clock_hand", "asset": "tmp_clock_hand", "at": [12.4, 2.6, 1.0], "of_place": T,
    "hour_anchor": [12.4, 2.4, 1.0],
    "binds": [{"param": "roll", "by": "here", "keys": [[0, 0], [12, -360]], "cycle": 12, "interp": "linear",
               "smooth": 0, "blink": 0.15}]},
   {"id": "old_lantern", "asset": "tmp_lamp", "at": [26.0, 0, 1.2],
    "flame": {"point": [0, 2.1, 0], "reach": 1.5, "lit": T, "hour": 18.783, "fixed": T, "snuff_if": "finale_started",
              "light_by": []}},
   {"id": "old_sign", "asset": "tmp_disc", "at": [26.6, 1.6, 1.3], "of_place": T,
    "binds": [{"param": "emissive", "by": "here", "keys": [[6, 0], [18, 0], [18.5, 4], [23, 4]], "interp": "linear"}]},
   {"id": "buoy", "asset": "tmp_disc", "at": [50, 0, 30], "of_place": T,
    "binds": [{"param": "y", "by": "here", "keys": [[5.6, 0], [5.75, 0.6], [8.5, 0.6], [8.6, 0]], "interp": "linear"}]},
   {"id": "room_clock_hand", "asset": "tmp_clock_hand", "at": [205.5, 2.5, 1.0], "of_place": T,
    "binds": [{"param": "roll", "by": "here", "keys": [[0, 0], [12, -360]], "cycle": 12, "interp": "linear", "smooth": 0,
               "blink": 0.15}]},
   {"id": "kettle", "asset": "tmp_kettle", "at": {"on": "brazier", "socket": "emit", "offset": [0, 0, 0]}},
   {"id": "gnomon", "asset": "tmp_gnomon", "at": [16, 0, 0.8]},
   {"id": "door_prop", "asset": "tmp_door", "at": [20, 0, 0.4]},
   {"id": "gate", "asset": "tmp_gate", "at": [31, 0, 0], "pose": "closed",
    "poses": {"closed": {"yaw": 0}, "open": {"yaw": 95}}},
   {"id": "latch_prop", "asset": "tmp_latch", "at": [31.5, 0.3, 2.7]},
   {"id": "plate", "asset": "tmp_plate", "at": [37.5, 0, 0],
    "binds": [{"param": "y", "by": "weight(plate_zone) >= 1", "keys": [[0, 0], [1, -0.04]], "smooth": 0.15}]},
   {"id": "shutter", "asset": "tmp_shutter", "at": [41, 3.2, 0],
    "binds": [{"param": "y", "by": "weight(plate_zone) >= 1", "keys": [[0, 3.2], [1, 4.4]], "smooth": 0.4}]},
   {"id": "mirror1", "asset": "tmp_mirror", "at": [42, 2.93, 0],
    "binds": [{"param": "roll", "by": "-99.9 + m1_step * 22.5", "smooth": 0.25}]},
   {"id": "mirror2", "asset": "tmp_mirror", "at": [43.5, 1.2, 0],
    "binds": [{"param": "roll", "by": "-51.6 + m2_step * 22.5", "smooth": 0.25}]},
   {"id": "disc", "asset": "tmp_disc", "at": [46, 3.0, 0],
    "binds": [{"param": "emissive", "by": "relay.disc", "keys": [[0, 0.2], [1, 8]], "smooth": 0.3}]},
   {"id": "balloon", "asset": "tmp_balloon", "at": {"seg": "s_de", "x": 48.0},
    "binds": [{"param": "scale_y", "by": "balloon_fill", "keys": [[0, 0.4], [1, 1.0]], "smooth": 0.3}]},
   {"id": "lamp", "asset": "tmp_lamp", "at": [22, 0, 0.9],
    "binds": [{"param": "emissive", "keys": [[4.75, 1], [5.9, 1], [6.4, 0], [12, 0]], "interp": "linear"}]},
   {"id": "gear_drive", "asset": "tmp_gear_fixed", "at": [201, 1.5, 1.0],
    "binds": [{"param": "roll", "by": "train.drive.angle"}]},
   {"id": "gear_out", "asset": "tmp_gear_fixed", "at": [202.8, 1.5, 1.0],
    "binds": [{"param": "roll", "by": "train.out.angle"}]},
   {"id": "clock_hand", "asset": "tmp_clock_hand", "at": [204, 2.5, 1.0],
    "binds": [{"param": "roll", "by": "train.out.angle * 0.25"}]},
   {"id": "btn_sun", "asset": "tmp_button", "at": [206, 1.2, 0.9], "pose": "up",
    "poses": {"up": {}, "down": {"pos": [206, 1.15, 0.95]}}},
   {"id": "btn_moon", "asset": "tmp_button", "at": [207, 1.2, 0.9]},
   {"id": "btn_star", "asset": "tmp_button", "at": [208, 1.2, 0.9]},
   {"id": "chest_lid", "asset": "cal_cube", "at": [209.5, 0.5, 1.0], "scale": [0.6, 0.1, 0.4], "pose": "shut",
    "poses": {"shut": {}, "open": {"pos": [209.5, 0.7, 1.2], "pitch": -70}}}
 ],
 "lights": [
   {"id": "lamp_light", "kind": "point", "at": {"on": "lamp", "socket": "light"}, "color": "#ffc070", "cd": 20,
    "radius": 8, "shadows": T,
    "binds": [{"param": "intensity", "keys": [[4.75, 20], [5.9, 18], [6.4, 0], [12, 0]], "interp": "cubic"}]},
   {"id": "brazier_light", "kind": "point", "at": {"on": "brazier", "socket": "emit", "offset": [0, 0.2, 0]},
    "color": "#ff9a50", "cd": 0, "radius": 6, "flicker": 0.15,
    "binds": [{"param": "intensity", "by": "brazier_lit", "keys": [[0, 0], [1, 14]], "smooth": 0.6}]},
   {"id": "room_spot", "kind": "spot", "at": [205, 3.8, -1.0], "dir": [0, -0.8, 0.6], "color": "#fff0dd", "cd": 30,
    "radius": 12, "cone": [25, 40], "shadows": T}
 ],
 "actors": [
   {"id": "rooster", "rig": "stick", "at": [24, 0, 3], "yaw": -90, "speed": 1.0, "idle": ["peck", "idle"],
    "schedule": [
      {"from": 0, "to": 24, "if": "corn_placed", "at": [8, 1.0, 0.8], "yaw": 0, "idle": ["idle", "blink"],
       "transition": "walk", "state": "perched"},
      {"from": 0, "to": 24, "at": [24, 0, 3], "yaw": -90, "idle": ["peck"], "state": "pecking"}
    ]},
   {"id": "cat", "rig": "stick", "at": [6.5, 1.1, 1.2], "yaw": 20, "idle": ["sit_idle", "blink"],
    "of_place": T, "clock": "here", "anchor": [6.5, 1.2, 1.2],
    "reactions": [{"kind": "look_at", "radius": 3.5}],
    "schedule": [{"from": 5.75, "to": 8.5, "at": [5.0, 0, 1.4], "clip": "stretch", "transition": "fade", "state": "awake"},
                 {"from": 8.5, "to": 5.75, "at": [6.5, 1.1, 1.2], "clip": "snore", "state": "asleep"}]},
   {"id": "pigeons", "rig": "stick", "at": [27, 0, 1.0], "idle": ["peck"],
    "reactions": [{"kind": "scatter", "radius": 2.5, "offset": [3, 4, 3], "time": 1.2, "return_after": 6,
                   "clip": "fly", "sound": "tmp_pigeons"}]}
 ],
 "items": [
   {"id": "corn", "asset": "tmp_corn", "icon": "corn", "at": {"seg": "s_start", "x": 4.0}, "weight": 0.2},
   {"id": "taper", "asset": "tmp_taper", "icon": "taper", "at": {"seg": "s_terrace", "x": 15.0},
    "flame": {"reach": 0.8}, "consume": "return_home", "home_on_swap": T},
   {"id": "gear_small", "asset": "tmp_gear_small", "icon": "gear_small", "at": "hidden", "weight": 0.5},
   {"id": "gear_big", "asset": "tmp_gear_big", "icon": "gear_big", "at": {"seg": "s_room", "x": 205.0}, "weight": 1.0,
    "carry": "both"},
   {"id": "ticket", "asset": "tmp_ticket", "icon": "ticket", "at": "hidden"}
 ],
 "slots": [
   {"id": "peg_a", "at": [201.5, 1.5, 1.0], "accepts": ["gear_small", "gear_big"], "radius": 0.9, "icon": "gear",
    "lock_if": "train.connected", "do_put": [{"do": "sound", "sound": "tmp_click", "at": [201.5, 1.5, 1.0]}]},
   {"id": "peg_b", "at": [202.1, 1.5, 1.0], "accepts": ["gear_small", "gear_big"], "radius": 0.9, "icon": "gear",
    "lock_if": "train.connected", "do_take": [{"do": "sound", "sound": "tmp_click", "at": [202.1, 1.5, 1.0]}]}
 ],
 "interactables": [
   {"id": "bell", "at": {"seg": "s_start", "x": 2.6}, "radius": 1.0, "icon": "bell", "if": "!lokum_awake",
    "do": [{"do": "sound", "sound": "tmp_bell", "at": [2.6, 1.0, 0.7]},
           {"do": "lokum_wake"}, {"do": "set", "var": "lokum_awake", "value": 1},
           {"do": "lokum_play", "clip": "stretch"}, {"do": "hint_clear"}]},
   {"id": "perch_use", "at": {"seg": "s_start", "x": 8.0}, "radius": 1.0, "icon": "hand", "needs": "corn", "keep": F,
    "do": [{"do": "lale_play", "clip": "put_down"}, {"do": "set", "var": "corn_placed", "value": 1},
           {"do": "bubble", "who": "lale", "icons": ["corn", "rooster"], "time": 2.5}],
    "do_missing": [{"do": "bubble", "who": "lale", "icons": ["corn", "question"], "time": 2.0}]},
   {"id": "lens_case", "at": {"seg": "s_start", "x": 6.0}, "radius": 0.8, "icon": "lens",
    "do": [{"do": "lale_play", "clip": "pick_up"}, {"do": "lens", "lens": "dawn"}]},
   {"id": "incense_use", "at": {"seg": "s_terrace", "x": 19.0}, "radius": 0.8, "icon": "flame", "needs": "taper",
    "needs_if": "taper.lit", "keep": F, "if": "!incense_lit",
    "do": [{"do": "set", "var": "incense_lit", "value": 1}, {"do": "sound", "sound": "sfx_cmn_candle_catch"}]},
   {"id": "fresh_incense", "at": {"seg": "s_terrace", "x": 18.4}, "radius": 0.5, "icon": "hand", "once": F,
    "if": "ember >= 1",
    "do": [{"do": "reset", "var": "ember", "value": 0}, {"do": "set", "var": "incense_lit", "value": 0}]},
   {"id": "sweep_turn", "at": {"seg": "s_de", "x": 45.0}, "radius": 0.6, "icon": "rotate", "once": F,
    "do": [{"do": "add", "var": "sweep_step", "value": 1, "mod": 8}]},
   {"id": "latch", "at": "n_tunnel", "radius": 0.6, "who": "companion",
    "do": [{"do": "set", "var": "latch_open", "value": 1}, {"do": "pose", "prop": "gate", "pose": "open", "time": 1.2,
            "ease": "out_back"}, {"do": "sound", "sound": "tmp_gate_open", "at": [31, 0.5, 0]},
           {"do": "lokum_play", "clip": "push"}]},
   {"id": "m1_turn", "at": {"seg": "s_de", "x": 42.0}, "radius": 0.9, "icon": "rotate", "once": F,
    "do": [{"do": "add", "var": "m1_step", "value": 1, "mod": 8}, {"do": "sound", "sound": "tmp_click", "pitch": 1.1}]},
   {"id": "m2_turn", "at": {"seg": "s_de", "x": 43.5}, "radius": 0.9, "icon": "rotate", "once": F,
    "do": [{"do": "add", "var": "m2_step", "value": 1, "mod": 8}, {"do": "sound", "sound": "tmp_click", "pitch": 0.9}]},
   {"id": "press_sun", "at": {"seg": "s_room", "x": 206.0}, "radius": 0.5, "icon": "sun", "once": F,
    "do": [{"do": "seq_push", "puzzle": "code", "token": "sun"},
           {"do": "pose", "prop": "btn_sun", "pose": "down", "time": 0.1, "ease": "out_quad"},
           {"do": "pose", "prop": "btn_sun", "pose": "up", "time": 0.2}]},
   {"id": "press_moon", "at": {"seg": "s_room", "x": 207.0}, "radius": 0.5, "icon": "moon", "once": F,
    "do": [{"do": "seq_push", "puzzle": "code", "token": "moon"}, {"do": "sound", "sound": "tmp_click"}]},
   {"id": "press_star", "at": {"seg": "s_room", "x": 208.0}, "radius": 0.5, "icon": "star", "once": F,
    "do": [{"do": "seq_push", "puzzle": "code", "token": "star"}, {"do": "sound", "sound": "tmp_click"}]},
   {"id": "reset_lever", "at": {"seg": "s_room", "x": 209.0}, "radius": 0.5, "icon": "lever", "once": F,
    "mode": "hold", "hold_time": 0.8, "clip": "pull_hold",
    "do": [{"do": "seq_reset", "puzzle": "code"}, {"do": "sound", "sound": "tmp_click", "pitch": 0.7}]},
   {"id": "basket", "at": {"seg": "s_de", "x": 47.5}, "radius": 1.0, "icon": "balloon", "needs": "ticket", "keep": T,
    "if": "beam_done && gears_done && code.done && crowed && dawn_lamp_lit",
    "do": [{"do": "run", "script": "board_balloon"}],
    "do_missing": [{"do": "bubble", "who": "lokum", "icons": ["ticket"], "time": 2.0}]}
 ],
 "spots": [
   {"id": "paw", "kind": "send", "at": {"seg": "s_bc", "x": 29.5}, "goal": "n_tunnel", "radius": 0.8, "icon": "paw",
    "if": "!latch_open"},
   {"id": "plate_spot", "kind": "stay", "at": {"seg": "s_de", "x": 36.5}, "goal": {"seg": "s_de", "x": 37.5},
    "radius": 0.8, "icon": "paw_stay"}
 ],
 "zones": [
   {"id": "plate_zone", "box": [[37.0, -0.5, -0.6], [38.0, 1.0, 0.6]]},
   {"id": "room_zone", "box": [[195, -1, -3], [215, 6, 4]], "room": T},
   {"id": "terrace_zone", "box": [[13.5, 1.8, -1], [19.5, 5, 2]]}
 ],
 "vars": {"lokum_awake": 0, "corn_placed": 0, "crowed": 0, "brazier_lit": 0, "latch_open": 0, "m1_step": 0,
          "m2_step": 0, "beam_done": 0, "gears_done": 0, "landed": 0, "finale_started": 0, "balloon_fill": 0,
          "dawn_lamp_lit": 0, "incense_lit": 0, "ember_rung": 0, "sweep_step": 3, "flowers_seen": 0},
 "computed": {
   "calm": "between(hour, 5.9, 6.6)",
   "dawn_light": {"expr": "smooth(5.6, 6.2, hour)", "hold": "max"}
 },
 "integrators": {
   "kettle_heat": {"rate": "if(brazier_lit, 0.25, -0.05)", "min": 0, "max": 1, "initial": 0},
   "ember": {"rate": "2.0", "per": "sky_forward", "while": "incense_lit && in_sky(incense)", "min": 0, "max": 1,
             "initial": 0}
 },
 "triggers": [
   {"id": "arrive", "when": "t >= 0", "do": [
     {"do": "lock_input"}, {"do": "fade", "to": 0, "time": 1.5, "color": "#0a0c18"}, {"do": "title"},
     {"do": "music", "state": "theme"}, {"do": "run", "script": "pigeon_life", "async": T},
     {"do": "wait", "time": 2.0}, {"do": "caption", "text": "cap_sandbox_hello", "time": 4},
     {"do": "hint", "target": "bell"}, {"do": "unlock_input"}, {"do": "checkpoint", "id": "cp_start"}]},
   {"id": "crow", "when": "state(rooster, perched) && hour_in(5.9, 7.25)", "do": [
     {"do": "actor_face", "actor": "rooster", "target": "lale"},
     {"do": "actor_play", "actor": "rooster", "clip": "crow"},
     {"do": "sound", "sound": "tmp_rooster", "at": [8, 1.5, 0.8]},
     {"do": "set", "var": "crowed", "value": 1}, {"do": "checkpoint", "id": "cp_crow"}]},
   {"id": "sundial_done", "when": "sundial.on", "do": [
     {"do": "place_item", "item": "gear_small", "at": {"seg": "s_ab", "x": 18.1}},
     {"do": "burst", "emitter": "sparkle", "count": 12}, {"do": "sound", "sound": "tmp_chime"}]},
   {"id": "beam", "when": "relay.disc", "delay": 0.5, "do": [
     {"do": "set", "var": "beam_done", "value": 1}, {"do": "sound", "sound": "tmp_light_caught"},
     {"do": "journal", "sketch": "sandbox_mirrors"}]},
   {"id": "gears", "when": "train.connected", "do": [
     {"do": "set", "var": "gears_done", "value": 1}, {"do": "sound", "sound": "tmp_chime"}]},
   {"id": "code_solved", "when": "code.done", "do": [
     {"do": "pose", "prop": "chest_lid", "pose": "open", "time": 0.8, "ease": "out_back"},
     {"do": "give", "item": "ticket"}, {"do": "checkpoint", "id": "cp_ticket"}]},
   {"id": "kettle_boil", "when": "kettle_heat > 0.9", "rearm": T, "do": [{"do": "burst", "emitter": "steam", "count": 15}]},
   {"id": "light_caught", "when": "landed && hour_in(6.0, 6.2)", "do": [{"do": "run", "script": "finale"}]},
   {"id": "ember_done", "when": "ember >= 1", "do": [{"do": "set", "var": "ember_rung", "value": 1},
     {"do": "sound", "sound": "tmp_chime", "pitch": 1.5}]},
   {"id": "flowers_open", "when": "hour_at(flower_box, 5.75, 8.5)", "cosmetic": T, "do": [
     {"do": "set", "var": "flowers_seen", "value": 1}]}
 ],
 "scripts": {
   "pigeon_life": [
     {"do": "wait", "time": 8},
     {"do": "actor_play", "actor": "pigeons", "clip": "peck", "loop": T},
     {"do": "wait_until", "if": "dist(pigeons) < 4"},
     {"do": "bubble", "who": "pigeons", "icons": ["note"], "time": 1.5}
   ],
   "board_balloon": [
     {"do": "take", "item": "ticket"}, {"do": "lock_input"},
     {"do": "lokum_come"},
     {"do": "tween_var", "var": "balloon_fill", "to": 1, "time": 2.0, "ease": "in_out_sine"},
     {"do": "ride", "ride": "balloon_ride"},
     {"do": "unlock_input"}
   ],
   "finale": [
     {"do": "set", "var": "finale_started", "value": 1},
     {"do": "lock_input"}, {"do": "stop", "script": "pigeon_life"},
     {"do": "shot", "shot": "finale_shot", "time": 1.5},
     {"do": "parallel", "lists": [
       [{"do": "lale_go", "at": {"seg": "s_top", "x": 59.0}}, {"do": "lale_face", "dir": -1},
        {"do": "lale_play", "clip": "astrolabe_hold"}],
       [{"do": "lokum_go", "at": {"seg": "s_top", "x": 58.4}}, {"do": "lokum_stay"}],
       [{"do": "hour_to", "to": 6.1, "time": 2.5, "ease": "in_out_sine"}]
     ]},
     {"do": "sound", "sound": "tmp_light_caught"}, {"do": "burst", "emitter": "petals", "count": 60},
     {"do": "lens", "lens": "test"}, {"do": "caption", "text": "cap_sandbox_light", "time": 3},
     {"do": "music", "state": "finale"},
     {"do": "actor_hide", "actor": "pigeons", "time": 0.5},
          {"do": "actor_show", "actor": "pigeons", "time": 0.5},
     {"do": "actor_go", "actor": "cat", "at": [56, 6, 0.8], "speed": 1.5},
     {"do": "actor_resume", "actor": "cat"},
     {"do": "show", "target": "lamp"}, {"do": "hide", "target": "gnomon"},
     {"do": "lokum_sleep"},
     {"do": "kindle", "target": "dawn_lamp", "from": "sky"},
     {"do": "flame_reach", "target": "dawn_lamp", "to": 0, "time": 1.0, "ease": "in_out_sine"},
     {"do": "snuff", "target": "old_lantern"},
     {"do": "snuff", "target": "brazier"},
     {"do": "time_unlock", "mode": "loop"},
     {"do": "notebook", "page": "nb_close"},
     {"do": "wait", "time": 2.0},
     {"do": "shot_end", "time": 1.0},
     {"do": "fade", "to": 1, "time": 1.0, "color": "#fff4e0"},
     {"do": "teleport", "at": "n_start", "who": "both"},
     {"do": "journal", "postcard": T},
     {"do": "journal", "open": "postcards"},
     {"do": "credits"},
     {"do": "complete"}
   ]
 },
 "hints": [
   {"if": "!lokum_awake", "target": "bell"},
   {"if": "!corn_placed && !holding(corn)", "target": "corn"},
   {"if": "!corn_placed", "target": "perch_use"},
   {"if": "!crowed", "target": "windsock", "hour": 6.0},
   {"if": "!dawn_lamp_lit", "target": "dawn_lamp", "lens": "dawn"},
   {"if": "!holding(gear_small) && !holds(peg_a) && !holds(peg_b)", "target": "gnomon"},
   {"if": "!latch_open", "target": "paw", "spot": "paw"},
   {"if": "!beam_done", "target": "plate_spot"},
   {"if": "!landed", "target": "basket"}
 ],
 "puzzles": [
   {"id": "sundial", "kind": "shadow", "gnomon": {"on": "gnomon", "offset": [0, 0.6, 0]},
    "plane": {"point": [0, 0, 0], "normal": [0, 1, 0]}, "target": [18.1, 0, -0.4], "tolerance": 0.3, "light": "sun"},
   {"id": "relay", "kind": "beam", "plane_z": 0,
    "source": {"pos": [40, 3.5], "dir": "sun", "accept": [-25, -8]},
    "mirrors": [
      {"id": "m1", "pos": [42, 2.93], "length": 0.8, "angle0": -99.9, "step": 22.5, "steps": 8, "var": "m1_step"},
      {"id": "m2", "pos": [43.5, 1.2], "length": 0.8, "angle0": -51.6, "step": 22.5, "steps": 8, "var": "m2_step"}],
    "blockers": [{"a": [41, 2.6], "b": [41, 3.8], "if": "weight(plate_zone) < 1"}],
    "targets": [{"id": "disc", "pos": [46, 3.0], "radius": 0.35}],
    "max_bounces": 8, "color": "#fff0c0", "width": 0.12, "intensity": 12},
   {"id": "sweep", "kind": "beam", "plane": "xz", "plane_y": 4.0,
    "source": {"pos": [50, 2], "dir": 45, "dir_var": "sweep_step", "step": 15, "if": "dawn_lamp_lit"},
    "hour": {"from": "dawn_lamp", "half_width": 0.5, "spread": 0.035},
    "targets": [{"id": "buoy", "pos": [50, 30], "radius": 2.0}], "max_length": 60, "color": "band", "width": 0.3,
    "intensity": 8},
   {"id": "code", "kind": "sequence", "tokens": ["sun", "star", "moon"], "reset_on_wrong": T},
   {"id": "train", "kind": "gears", "plane_z": 1.0, "module": 0.05, "tolerance": 0.04, "speed": "0.25",
    "pegs": [{"id": "drive", "pos": [201, 1.5], "teeth": 12},
             {"id": "pa", "slot": "peg_a", "pos": [201.5, 1.5]},
             {"id": "pb", "slot": "peg_b", "pos": [202.1, 1.5]},
             {"id": "out", "pos": [202.8, 1.5], "teeth": 12}],
    "gears": {"gear_small": 8, "gear_big": 16}, "drive": "drive", "output": "out"}
 ],
 "camera": {
   "defaults": {"distance": 16, "height": 2.6, "look_height": 1.6, "fov": 24.7, "lookahead": 1.2, "smooth": 0.6,
                "aperture": 2.8, "sensor": 64, "x_lo": 2, "x_hi": 58},
   "zones": [
     {"zone": "room_zone", "set": {"distance": 9, "height": 1.8, "x_lo": 202, "x_hi": 208}, "blend": 0.0, "priority": 2},
     {"zone": "terrace_zone", "set": {"height": 3.2, "look_height": 1.9}, "blend": 1.2, "priority": 1},
     {"box": [[38, -1, -2], [47, 6, 2]], "set": {"distance": 18, "look_height": 2.2, "letterbox": 0.0}, "blend": 1.5}
   ],
   "shots": [
     {"id": "ride_shot", "pos": [50, 5, -20], "look": "balloon", "follow": "balloon", "fov": 30, "blend": 2.0,
      "letterbox": 0.6},
     {"id": "finale_shot", "pos": [56, 7, -9], "look": {"seg": "s_top", "x": 59.0, "offset": [0, 1.2, 0]}, "fov": 22,
      "aperture": 2.0, "blend": 1.5, "letterbox": 1.0},
     {"id": "postcard_shot", "pos": [30, 5, -24], "look": [34, 2, 4], "fov": 32, "aperture": 4.0, "blend": 0}
   ]
 },
 "audio": {
   "music": {"default": "silence", "states": {
     "silence": {},
     "theme": {"sound": "tmp_theme", "gap": [20, 60], "gain": 0.9, "fade": 2.0},
     "finale": {"sound": "tmp_finale_theme", "gap": [0, 0], "gain": 1.0, "fade": 1.0}}},
   "ambience": [
     {"sound": "tmp_amb_night", "gain": 1.0, "binds": [{"param": "gain", "keys": [[4.75, 1], [5.8, 0.6], [6.4, 0], [12, 0]]}]},
     {"sound": "tmp_amb_dawn", "gain": 1.0, "binds": [{"param": "gain", "keys": [[5.2, 0], [6.0, 1], [7.25, 0.8], [12, 0]]}]},
     {"sound": "tmp_amb_wind", "gain": 0.8, "binds": [{"param": "gain", "by": "calm", "keys": [[0, 1], [1, 0.15]]}],
      "smooth": 3.0},
     {"sound": "tmp_amb_room", "gain": 1.0, "zone": "room_zone", "smooth": 0.5}
   ],
   "emitters": [
     {"id": "fire_snd", "sound": "tmp_fire_loop", "at": {"on": "brazier"}, "radius": 10, "gain": 1.0, "if": "brazier.lit"},
     {"id": "kettle_snd", "sound": "tmp_kettle_loop", "at": {"on": "kettle"}, "radius": 6,
      "binds": [{"param": "gain", "by": "kettle_heat", "keys": [[0.3, 0], [1, 1]]}]}
   ]
 },
 "particles": [
   {"id": "dust", "kind": "dust", "at": [30, 2, 1], "box": [32, 2, 3], "rate": 12, "life": 6, "particle_size": 0.015,
    "color": "#fff2dd", "velocity": [0.05, 0.02, 0], "wind": 0.6,
    "binds": [{"param": "rate", "by": "dawn_light", "keys": [[0, 2], [1, 14]]}]},
   {"id": "embers", "kind": "embers", "at": {"on": "brazier", "socket": "emit"}, "box": [0.2, 0.2, 0.2], "rate": 6,
    "life": 1.5, "particle_size": 0.01, "color": "#ffa040", "emissive": 8, "velocity": [0, 0.6, 0], "wind": 0.3,
    "if": "brazier_lit"},
   {"id": "steam", "kind": "steam", "at": {"on": "kettle", "offset": [0, 0.25, 0]}, "box": [0.05, 0.05, 0.05],
    "rate": 0, "life": 2.5, "particle_size": 0.06, "color": "#ffffffaa", "velocity": [0, 0.3, 0], "wind": 1.0,
    "binds": [{"param": "rate", "by": "kettle_heat", "keys": [[0.4, 0], [1, 10]]}]},
   {"id": "incense_smoke", "kind": "smoke", "at": {"on": "incense", "offset": [0, 0.2, 0]}, "box": [0.04, 0.04, 0.04],
    "rate": 0, "life": 3.0, "particle_size": 0.03, "color": "#d8d4cc80", "velocity": [0, 0.25, 0], "wind": 0.2,
    "of_place": T, "hour_anchor": [19.0, 2.6, 1.0],
    "binds": [{"param": "rate", "by": "incense_lit * (1 - ember)", "keys": [[0, 0], [1, 6]]}]},
   {"id": "sparkle", "kind": "sparks", "at": [18.1, 0.2, 0], "box": [0.3, 0.2, 0.3], "rate": 0, "life": 1.0,
    "particle_size": 0.01, "color": "#fff6c0", "emissive": 6},
   {"id": "petals", "kind": "petals", "at": [58, 7, 0], "box": [4, 1, 2], "rate": 0, "life": 5, "particle_size": 0.03,
    "color": "#ffd0e0", "velocity": [0.3, -0.4, 0], "wind": 1.0}
 ],
 "postcard": {"shot": "postcard_shot", "hour": 6.08, "caption": "pc_sandbox"},
 "hour_light": {"voices": [{"band": "dawn", "sound": "tmp_amb_dawn", "gain": 0.4}]},
 "notebook": {"open": "nb_open", "pages": [
   {"id": "nb_open", "hand": "grandpa", "sketch": "sketch_sandbox", "lines": [
      {"text": "nb_sbx_open_1", "voice": "vo_sbx_open_1", "at": 0.8, "ink": 2.0},
      {"text": "nb_sbx_open_2", "voice": "vo_sbx_open_2", "at": 5.2, "ink": 2.0}],
    "hold": 2.5, "close": "input", "duck": 0.5},
   {"id": "nb_close", "hand": "lale", "lines": [{"text": "nb_sbx_close_1", "voice": "vo_sbx_close_1", "at": 0.6, "ink": 2.4}],
    "hold": 2.0, "close": "auto", "duck": 0.4}]},
 "solution": "solutions/sandbox.sol"
}

sys.path.insert(0, __import__("os").path.dirname(__file__))
from jsonfmt import dumps
with open(out, "w", encoding="utf-8") as f:
    f.write(dumps(chapter))
