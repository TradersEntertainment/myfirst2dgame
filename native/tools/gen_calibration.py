import sys, os
sys.path.insert(0, os.path.dirname(__file__))
from jsonfmt import dumps
out = sys.argv[1]
cubes = [{"asset": "cal_cube", "at": [2.5, 0, z], "layer": layer} for z, layer in
         [(-3, "fore"), (0, "play"), (4, "close"), (12, "mid"), (40, "mid")]]
chapter = {
  "format": 1,
  "id": "calibration",
  "meta": {"title": "ch_calibration_title", "place": "ch_calibration_place", "numeral": "C", "hour_label": "12:00",
           "lens": "", "next": ""},
  "time": {"mode": "fixed", "arc": [12.0, 12.0], "start": 12.0, "goal": 12.0, "astrolabe": False},
  "sky": {
    "sun": {"rise": 6.0, "set": 18.0, "peak_elev": 55, "az_rise": -60, "az_set": 60, "night_depth": 30},
    "moon": {"rise": 18.0, "set": 6.0, "peak_elev": 40, "az_rise": 60, "az_set": -60, "night_depth": 20},
    "keys": [{"hour": 12.0, "preset": "calibration_flat"}]
  },
  "rail": {
    "nodes": [{"id": "c_left", "pos": [-6, 0, 0]}, {"id": "c_right", "pos": [6, 0, 0]}],
    "segments": [{"id": "c_path", "a": "c_left", "b": "c_right"}]
  },
  "start": {"at": {"seg": "c_path", "x": -4.0}, "facing": 1, "lokum": "absent"},
  "static": [
    {"asset": "cal_board", "at": [0, 0, 3], "yaw": 0, "layer": "close"},
    {"asset": "cal_axes", "at": [-2.5, 0, 0], "yaw": 0, "layer": "play"}
  ] + cubes,
  "lights": [
    {"id": "cal_point", "kind": "point", "at": [0, 2.0, 1.0], "color": [1.0, 1.0, 1.0], "cd": 20, "radius": 8,
     "shadows": True}
  ],
  "triggers": [
    {"id": "cal_done", "when": "pos_x(lale) >= 5", "do": [{"do": "complete"}]}
  ],
  "camera": {"defaults": {"distance": 16, "height": 2.6, "look_height": 1.6, "fov": 24.7, "lookahead": 0,
                          "smooth": 0.0, "aperture": 2.8, "sensor": 64, "x_lo": 0, "x_hi": 0}},
  "solution": "solutions/calibration.sol"
}
with open(out, "w", encoding="utf-8") as f:
    f.write(dumps(chapter))
