import json, os, sys
out = sys.argv[1]
D = "https://json-schema.org/draft/2020-12/schema"
num = {"type": "number"}
id_ = {"type": "string", "pattern": "^[a-z0-9_]+$"}
dotted = {"type": "string", "pattern": "^[a-z_][a-z0-9_]*(\\.[a-z0-9_]+)*$"}
vec2 = {"type": "array", "items": num, "minItems": 2, "maxItems": 2}
vec3 = {"type": "array", "items": num, "minItems": 3, "maxItems": 3}
quat = {"type": "array", "items": num, "minItems": 4, "maxItems": 4}
color = {"oneOf": [{"type": "string", "pattern": "^#([0-9a-fA-F]{6}|[0-9a-fA-F]{8})$"},
                   {"type": "array", "items": num, "minItems": 3, "maxItems": 4}]}
expr = {"oneOf": [{"type": "string", "minLength": 1}, num, {"type": "boolean"}]}
def obj(props, req=(), extra=False):
    o = {"type": "object", "properties": props, "additionalProperties": extra}
    if req: o["required"] = list(req)
    return o
def write(name, schema):
    schema = {"$schema": D, "$id": f"sunturn/{name}", **schema}
    with open(os.path.join(out, name), "w") as f:
        json.dump(schema, f, indent=1); f.write("\n")

bands = ["night", "predawn", "dawn", "day", "sunset", "blue", "evening"]
ease = {"enum": ["linear", "in_quad", "out_quad", "in_out_quad", "in_cubic", "out_cubic", "in_out_cubic", "in_quart",
                 "out_quart", "in_out_quart", "in_sine", "out_sine", "in_out_sine", "in_expo", "out_expo", "in_out_expo",
                 "in_back", "out_back", "in_out_back", "out_bounce", "smooth", "step"]}
anchor = {"anyOf": [vec3, id_, obj({"seg": id_, "s": num, "offset": vec3}, ["seg", "s"]),
                    obj({"seg": id_, "x": num, "offset": vec3}, ["seg", "x"]),
                    obj({"on": id_, "socket": id_, "offset": vec3}, ["on"]), obj({"slot": id_}, ["slot"]),
                    {"const": "hidden"}]}
scale = {"oneOf": [num, vec3]}
binding = obj({"param": id_, "by": expr, "keys": {"type": "array", "items": vec2, "minItems": 1},
               "interp": {"enum": ["step", "linear", "cubic"]}, "mode": {"enum": ["set", "mul", "add"]},
               "smooth": num, "cycle": num, "blink": num}, ["param"])
binds = {"type": "array", "items": binding}
placement = {"at": anchor, "yaw": num, "pitch": num, "roll": num, "rot": quat, "scale": scale}
# hour-light (CORE_DELTA 1; DATA_FORMATS 5.12)
place = {"of_place": {"type": "boolean"}, "hour_anchor": vec3, "lale_shade": {"type": "boolean"}}
flame_from = {"oneOf": [{"const": "sky"}, obj({"lens": id_}, ["lens"])]}
flame_init = {"oneOf": [{"type": "boolean"}, obj({"from": flame_from}, ["from"]), obj({"hour": num}, ["hour"])]}

verbs = ["wait", "wait_until", "parallel", "run", "stop", "set", "add", "tween_var", "give", "take", "place_item",
         "seq_push", "seq_reset", "pose", "show", "hide", "actor_go", "actor_play", "actor_face", "actor_show",
         "actor_hide", "actor_resume", "bubble", "lokum_come", "lokum_stay", "lokum_go", "lokum_sleep", "lokum_wake",
         "lokum_play", "lale_play", "lale_face", "lale_go", "sound", "music", "shot", "shot_end", "lock_input",
         "unlock_input", "fade", "teleport", "ride", "title", "caption", "burst", "checkpoint", "hint", "hint_clear",
         "lens", "journal", "hour_to", "complete", "credits",
         "kindle", "snuff", "flame_reach", "time_unlock", "reset", "notebook"]
action = obj({"do": {"enum": verbs}, "time": num, "if": expr, "lists": {"type": "array", "items": {"$ref": "#/$defs/list"}},
              "script": id_, "async": {"type": "boolean"}, "var": dotted, "value": expr, "mod": num, "to": expr,
              "ease": ease, "item": id_, "at": anchor, "puzzle": id_, "token": id_, "prop": id_, "pose": id_,
              "target": id_, "actor": id_, "speed": num, "clip": id_, "loop": {"type": "boolean"}, "yaw": num,
              "who": {"type": "string"}, "icons": {"type": "array", "items": id_}, "dir": num, "sound": id_,
              "gain": num, "pitch": num, "state": id_, "shot": id_, "color": color, "ride": id_, "text": id_,
              "emitter": id_, "count": num, "id": id_, "lens": id_, "sketch": id_, "postcard": {"type": "boolean"},
              "open": {"enum": ["map", "sketches", "postcards", "lenses"]},
              "from": {"oneOf": [id_, obj({"lens": id_}, ["lens"]), obj({"hour": num}, ["hour"])]},
              "mode": {"enum": ["arc", "loop"]}, "arc": vec2, "page": id_}, ["do"])
alist = {"type": "array", "items": {"$ref": "#/$defs/action"}}
flame = obj({"point": vec3, "reach": num, "lit": {"type": "boolean"}, "hour": num, "from": flame_from,
             "fixed": {"type": "boolean"}, "snuff_if": expr, "light_by": {"type": "array", "items": id_},
             "catch_if": expr, "snuff": {"enum": ["hold", "never"]}, "glass": {"type": "boolean"}, "cd": num,
             "radius": num, "do_lit": alist, "do_refused": alist, "do_snuffed": alist})
pose = obj({"pos": vec3, "yaw": num, "pitch": num, "roll": num, "rot": quat, "scale": scale, "emissive": num,
            "visible": {"type": "boolean"}, "opacity": num})
mood_names = ["sun_lux", "sun_color", "sun_disc_scale", "moon_lux", "moon_color", "zenith_color", "horizon_color", "sky_light",
              "sky_light_tint", "fog_density", "fog_falloff", "fog_base_height", "fog_start", "fog_color", "fog_volumetric",
              "fog_albedo", "cloud_coverage", "cloud_density", "cloud_color", "cloud_speed", "stars", "aurora", "aurora_a",
              "aurora_b", "wind", "gust", "exposure", "temperature", "tint", "saturation", "contrast", "gain", "shadow_tint",
              "highlight_tint", "bloom", "bloom_threshold", "vignette", "grain"]
mood = obj({n: (color if n.endswith(("_color", "_tint", "_albedo", "aurora_a", "aurora_b")) or n == "gain" else num)
            for n in mood_names})
body = obj({"rise": num, "set": num, "peak_elev": num, "az_rise": num, "az_set": num, "night_depth": num})
camparams = obj({k: num for k in ["distance", "height", "look_height", "fov", "lookahead", "smooth", "offset_x",
                                  "aperture", "sensor", "focus_offset", "letterbox", "x_lo", "x_hi"]})
box = {"type": "array", "items": vec3, "minItems": 2, "maxItems": 2}

chapter = {
 "title": "Sunturn chapter (docs/DATA_FORMATS.md §5)",
 "$defs": {"action": action, "list": alist, "anchor": anchor},
 **obj({
  "format": {"const": 1}, "id": id_, "solution": {"type": "string"},
  "meta": obj({"title": id_, "place": id_, "numeral": {"type": "string"}, "hour_label": {"type": "string"},
               "lens": {"type": "string"}, "next": {"type": "string"}, "outfit": {"type": "object", "additionalProperties": id_}}),
  "time": obj({"mode": {"enum": ["fixed", "arc", "loop"]}, "arc": vec2, "start": num, "goal": num, "turn_rate": num,
               "inertia": num, "astrolabe": {"type": "boolean"}}, ["mode", "start"]),
  "sky": obj({"sun": body, "moon": body, "moon_phase": num, "gust_rate": num, "binds": binds,
              "keys": {"type": "array", "items": obj({"hour": num, "preset": id_, "set": mood}, ["hour"])}}),
  "rail": obj({"nodes": {"type": "array", "items": obj({"id": id_, "pos": vec3}, ["id", "pos"])},
               "segments": {"type": "array", "items": obj({"id": id_, "a": id_, "b": id_,
                   "via": {"type": "array", "items": vec3}, "who": {"enum": ["both", "player", "companion"]},
                   "kind": {"enum": ["walk", "stairs", "ladder", "ride", "hidden"]}, "open_if": expr, "speed": num,
                   "priority": {"type": "integer"}, "drop": {"type": "boolean"}, "surface": id_,
                   "follow": {"type": "boolean"}}, ["id", "a", "b"])}},
              ["nodes", "segments"]),
  "portals": {"type": "array", "items": obj({"id": id_, "at": anchor, "to": id_, "fade": num, "open_if": expr,
              "key": {"enum": ["interact", "up", "down", "companion"]}, "icon": id_, "do": alist}, ["id", "at", "to"])},
  "rides": {"type": "array", "items": obj({"id": id_, "path": {"type": "array", "items": id_, "minItems": 1},
            "who": {"enum": ["both", "player", "companion"]}, "vehicle": id_, "seat": vec3, "lokum_seat": vec3, "speed": num,
            "ease": ease, "lale_clip": id_, "lokum_clip": id_, "shot": id_, "do_end": alist}, ["id", "path"])},
  "start": obj({"at": anchor, "facing": num, "lokum": {"enum": ["follow", "asleep", "absent"]}, "lokum_at": anchor,
                "lokum_flame": flame_init, "matches": {"type": "boolean"}, "holding": id_}, ["at"]),
  "static": {"type": "array", "items": obj({"asset": id_, **placement, "layer": {"enum": ["fore", "play", "close", "mid", "distant"]},
             "shadows": {"type": "boolean"}, "scatter": {"type": "array", "items": {"type": "array", "items": num,
             "minItems": 5, "maxItems": 5}}}, ["asset"])},
  "props": {"type": "array", "items": obj({"id": id_, "asset": id_, **placement, "emissive": num, "visible": {"type": "boolean"},
            "shadows": {"type": "boolean"}, "pose": id_, "poses": {"type": "object", "additionalProperties": pose},
            "binds": binds, "flame": flame, **place}, ["id", "at"])},
  "lights": {"type": "array", "items": obj({"id": id_, "kind": {"enum": ["point", "spot"]}, "at": anchor, "dir": vec3,
             "color": color, "cd": num, "radius": num, "cone": vec2, "source_radius": num, "shadows": {"type": "boolean"},
             "flicker": num, "binds": binds, **place}, ["id", "at"])},
  "actors": {"type": "array", "items": obj({"id": id_, "rig": id_, **placement, "speed": num,
             "outfit": {"type": "object", "additionalProperties": id_}, "idle": {"type": "array", "items": id_},
             "bubble_offset": vec3, "weight": num, "visible": {"type": "boolean"}, "binds": binds,
             "of_place": {"type": "boolean"}, "anchor": vec3, "lale_shade": {"type": "boolean"},
             "clock": {"enum": ["sky", "here"]},
             "schedule": {"type": "array", "items": obj({"from": num, "to": num, "if": expr, "at": anchor, "yaw": num,
                          "clip": {"type": "string"}, "idle": {"type": "array", "items": id_},
                          "transition": {"enum": ["walk", "fade", "snap"]}, "state": id_})},
             "reactions": {"type": "array", "items": obj({"kind": {"enum": ["look_at", "scatter", "hide"]}, "radius": num,
                           "offset": vec3, "time": num, "return_after": num, "clip": id_, "sound": id_}, ["kind"])}},
             ["id", "rig", "at"])},
  "items": {"type": "array", "items": obj({"id": id_, "asset": id_, "icon": id_, "at": anchor, "weight": num,
            "carry": {"enum": ["hand", "both", "back"]}, "flammable": {"type": "boolean"}, "flame": flame,
            "consume": {"enum": ["gone", "return_home"]}, "home_on_swap": {"type": "boolean"}}, ["id", "asset", "at"])},
  "slots": {"type": "array", "items": obj({"id": id_, "at": anchor, "yaw": num, "accepts": {"type": "array", "items": id_},
            "item": {"oneOf": [id_, {"type": "null"}]}, "radius": num, "icon": id_, "if": expr, "lock_if": expr,
            "do_put": alist, "do_take": alist}, ["id", "at"])},
  "interactables": {"type": "array", "items": obj({"id": id_, "at": anchor, "radius": num, "icon": id_,
                    "key": {"enum": ["interact", "up", "down", "companion"]}, "if": expr, "needs": id_, "keep": {"type": "boolean"},
                    "needs_if": expr, "who": {"enum": ["player", "companion"]}, "mode": {"enum": ["press", "hold"]},
                    "hold_time": num, "once": {"type": "boolean"}, "clip": id_, "do": alist, "do_hold": alist,
                    "do_missing": alist}, ["id", "at"])},
  "spots": {"type": "array", "items": obj({"id": id_, "kind": {"enum": ["send", "stay"]}, "at": anchor, "goal": anchor,
            "radius": num, "if": expr, "icon": id_}, ["id", "kind", "at", "goal"])},
  "zones": {"type": "array", "items": obj({"id": id_, "box": box, "room": {"type": "boolean"}}, ["id", "box"])},
  "vars": {"type": "object", "propertyNames": dotted, "additionalProperties": num},
  "computed": {"type": "object", "propertyNames": dotted, "additionalProperties": {"oneOf": [expr,
               obj({"expr": expr, "hold": {"enum": ["max", "min"]}}, ["expr"])]}},
  "integrators": {"type": "object", "propertyNames": dotted, "additionalProperties": obj({"rate": expr, "min": num,
                  "max": num, "initial": num, "per": {"enum": ["second", "sky_forward"]}, "while": expr}, ["rate"])},
  "triggers": {"type": "array", "items": obj({"id": id_, "when": expr, "do": alist, "rearm": {"type": "boolean"},
               "delay": num, "cosmetic": {"type": "boolean"}}, ["id", "when", "do"])},
  "scripts": {"type": "object", "propertyNames": {"pattern": "^[a-z0-9_]+$"}, "additionalProperties": alist},
  "hints": {"type": "array", "items": obj({"if": expr, "target": id_, "spot": id_, "hour": num, "lens": id_},
            ["if", "target"])},
  "puzzles": {"type": "array", "items": {"oneOf": [
     obj({"id": id_, "kind": {"const": "shadow"}, "gnomon": anchor, "plane": obj({"point": vec3, "normal": vec3}, ["point", "normal"]),
          "target": vec3, "tolerance": num, "light": id_}, ["id", "kind", "gnomon", "plane", "target"]),
     obj({"id": id_, "kind": {"const": "beam"}, "plane_z": num, "plane": {"enum": ["xy", "xz"]}, "plane_y": num,
          "hour": obj({"from": id_, "half_width": num, "spread": num}, ["from"]),
          "source": obj({"pos": vec2, "dir": {"oneOf": [{"const": "sun"}, num]}, "dir_var": dotted, "step": num,
                         "accept": vec2, "if": expr}, ["pos", "dir"]),
          "mirrors": {"type": "array", "items": obj({"id": id_, "pos": vec2, "length": num, "angle0": num, "step": num,
                      "steps": {"type": "integer"}, "var": dotted, "two_sided": {"type": "boolean"}}, ["id", "pos", "var"])},
          "blockers": {"type": "array", "items": obj({"a": vec2, "b": vec2, "if": expr}, ["a", "b"])},
          "targets": {"type": "array", "items": obj({"id": id_, "pos": vec2, "radius": num}, ["id", "pos"])},
          "max_bounces": {"type": "integer", "maximum": 8}, "max_length": num,
          "color": {"oneOf": [color, {"const": "band"}]}, "width": num,
          "intensity": num}, ["id", "kind", "source", "targets"]),
     obj({"id": id_, "kind": {"const": "sequence"}, "tokens": {"type": "array", "items": id_, "minItems": 1},
          "reset_on_wrong": {"type": "boolean"}}, ["id", "kind", "tokens"]),
     obj({"id": id_, "kind": {"const": "gears"}, "plane_z": num, "module": num, "tolerance": num, "speed": expr,
          "pegs": {"type": "array", "items": obj({"id": id_, "slot": id_, "pos": vec2, "teeth": {"type": "integer"}}, ["id", "pos"])},
          "gears": {"type": "object", "additionalProperties": {"type": "integer"}}, "drive": id_, "output": id_},
         ["id", "kind", "pegs", "gears", "drive", "output"])]}},
  "camera": obj({"defaults": camparams,
                 "zones": {"type": "array", "items": obj({"zone": id_, "box": box, "set": camparams, "blend": num,
                           "priority": {"type": "integer"}}, ["set"])},
                 "shots": {"type": "array", "items": obj({"id": id_, "pos": vec3, "look": anchor, "follow": id_, "fov": num,
                           "aperture": num, "focus": num, "letterbox": num, "blend": num}, ["id", "pos", "look"])}}),
  "audio": obj({"music": obj({"default": id_, "states": {"type": "object", "additionalProperties": obj({"sound": id_,
                "gap": vec2, "gain": num, "fade": num})}}),
                "ambience": {"type": "array", "items": obj({"sound": id_, "gain": num, "binds": binds, "zone": id_, "if": expr,
                             "smooth": num}, ["sound"])},
                "emitters": {"type": "array", "items": obj({"id": id_, "sound": id_, "at": anchor, "radius": num, "gain": num,
                             "pitch": num, "if": expr, "binds": binds, **place}, ["id", "sound", "at"])}}),
  "particles": {"type": "array", "items": obj({"id": id_, "kind": id_, "at": anchor, "box": vec3, "rate": num, "life": num,
                "particle_size": num, "color": color, "emissive": num, "velocity": vec3, "wind": num, "if": expr,
                "binds": binds, **place}, ["id", "kind", "at"])},
  "postcard": obj({"shot": id_, "hour": num, "caption": id_}, ["shot"]),
  "hour_light": obj({"voices": {"type": "array", "items": obj({"band": {"enum": bands}, "sound": id_, "gain": num},
                                                               ["band", "sound"])}}),
  "notebook": obj({"open": id_, "pages": {"type": "array", "items": obj({"id": id_, "hand": {"enum": ["grandpa", "lale"]},
                   "sketch": id_, "lines": {"type": "array", "minItems": 1, "items": obj({"text": id_, "voice": id_,
                   "at": num, "ink": num}, ["text", "at"])}, "hold": num, "close": {"enum": ["input", "auto"]},
                   "duck": num}, ["id", "lines"])}}, ["pages"]),
 }, ["format", "id", "meta", "time", "sky", "rail", "start"])}
write("chapter.schema.json", chapter)

write("game.schema.json", {"title": "game.json", **obj({"format": {"const": 1}, "first": id_, "finale": id_,
  "player": obj({"rig": id_, "outfit": {"type": "object"}}, ["rig"]), "companion": obj({"rig": id_, "outfit": {"type": "object"}}, ["rig"]),
  "chapters": {"type": "array", "items": obj({"id": id_, "numeral": {"type": "string"}, "map": vec2, "lens": {"type": "string"},
               "playable": {"type": "boolean"}}, ["id", "numeral"])},
  "lenses": {"type": "array", "items": obj({"id": id_, "hour": num, "color": color, "note": id_, "name": id_},
             ["id", "hour"])},
  "hour_light": obj({
    "bands": {"type": "array", "minItems": 7, "maxItems": 7, "items": obj({"id": {"enum": bands}, "from": num, "to": num,
              "color": color, "drift": {"enum": ["hang", "settle", "rise", "shimmer", "sideways", "spiral", "sink"]},
              "voice": id_}, ["id", "from", "to", "color"])},
    "quiet_h": num, "exit_margin": num, "switch_margin": num, "actor_dwell_s": num, "here_smooth_s": num,
    "hand_flame_point": vec2, "hand_reach": num, "prop_reach": num,
    "lokum": obj({k: num for k in ["walk_reach", "settled_reach", "walk_y", "settled_y", "bloom_s", "shrink_s",
                                   "kindle_range"]}),
    "light": obj({"blend": num, "max_shadowed": {"type": "integer"}, "candle_warm": color, "lokum_cd": num,
                  "taper_cd": num, "lamp_cd": num, "attenuation": num}),
    "motes": obj({"per_m": num, "min": {"type": "integer"}, "max": {"type": "integer"}, "max_total": {"type": "integer"},
                  "size_night": num, "size_day": num, "day_lux": vec2, "faint": num, "intensity_night": num,
                  "intensity_day": num}),
    "sounds": obj({k: id_ for k in ["knee", "match", "catch", "shimmer", "settle", "taper_catch", "lamp_catch",
                                    "refusal", "snuff"]}),
    "budget": obj({"lit_flames": {"type": "integer"}, "anchors": {"type": "integer"}, "rooms": {"type": "integer"}})})},
  ["format", "first", "chapters", "lenses", "player", "companion"])})
sock = obj({"pos": vec3, "yaw": num, "rot": quat, "color": color, "cd": num, "radius": num})
write("assets.schema.json", {"title": "assets.json", **obj({"format": {"const": 1}, "assets": {"type": "object",
  "propertyNames": {"pattern": "^[a-z0-9_]+$"}, "additionalProperties": obj({"bounds": box, "category": {"type": "string"},
  "layer": {"enum": ["fore", "play", "close", "mid", "distant"]}, "tris": {"type": "integer"},
  "materials": {"type": "array", "items": {"type": "string", "pattern": "^((opaque|foliage|glass|water|glow)(_[a-z0-9]+)?|emit_[a-z0-9_]+)$"}},
  "sway": {"enum": ["none", "canopy", "tuft", "cloth"]}, "sockets": {"type": "object", "additionalProperties": sock},
  "preview": {"type": "string"}, "tags": {"type": "array", "items": id_}}, ["bounds"])}}, ["format", "assets"])})
write("audio.schema.json", {"title": "audio.json", **obj({"format": {"const": 1}, "sounds": {"type": "object",
  "propertyNames": {"pattern": "^[a-z0-9_]+$"}, "additionalProperties": obj({"file": {"type": "string"},
  "category": {"enum": ["music", "ambience", "sfx", "ui", "voice"]}, "loop": {"type": "boolean"}, "gain": num, "pitch_var": num,
  "positional": {"type": "boolean"}, "radius": num, "length": num}, ["file", "category"])}}, ["format", "sounds"])})
write("sky_presets.schema.json", {"title": "sky_presets.json", **obj({"format": {"const": 1},
  "presets": {"type": "object", "additionalProperties": mood}}, ["format", "presets"])})
write("loc.schema.json", {"title": "loc/<lang>.json", **obj({"format": {"const": 1}, "lang": {"enum": ["tr", "en"]},
  "strings": {"type": "object", "propertyNames": {"pattern": "^[a-z0-9_]+$"}, "additionalProperties": {"type": "string"}}},
  ["format", "lang", "strings"])})
write("rig.schema.json", {"title": "rigs/<id>.json", **obj({"format": {"const": 1}, "id": id_, "height": num, "clips": id_,
  "outfit": {"type": "object", "additionalProperties": id_},
  "joints": {"type": "array", "items": obj({"name": id_, "parent": {"oneOf": [id_, {"type": "null"}]}, "pos": vec3, "rot": quat},
             ["name", "parent"])},
  "parts": {"type": "array", "items": obj({"name": id_, "joint": id_, "asset": id_, "pos": vec3, "rot": quat, "yaw": num,
            "scale": scale, "set": id_, "variant": id_}, ["name", "joint", "asset"])},
  "sockets": {"type": "array", "items": obj({"name": id_, "joint": id_, "pos": vec3, "rot": quat}, ["name", "joint"])},
  "springs": {"type": "array", "items": obj({"name": id_, "joints": {"type": "array", "items": id_}, "stiffness": num,
              "damping": num, "gravity": num, "wind": num, "limit": num}, ["name", "joints"])},
  "look": obj({"head": id_, "neck": id_, "max_yaw": num, "max_pitch": num, "neck_share": num, "speed": num}),
  "breath": obj({"joint": id_, "amplitude": num, "rate": num}),
  "lean": obj({"joint": id_, "max": num}), "upper": id_}, ["format", "id", "joints"])})
write("clips.schema.json", {"title": "clips/<id>.json", **obj({"format": {"const": 1}, "id": id_, "rig": id_, "fps": num,
  "clips": {"type": "array", "items": obj({"name": id_, "frames": {"type": "integer", "minimum": 1}, "loop": {"type": "boolean"},
            "root_speed": num, "tracks": {"type": "array", "items": obj({"joint": id_, "rot": {"type": "array", "items": num},
            "pos": {"type": "array", "items": num}}, ["joint"])},
            "events": {"type": "array", "items": obj({"frame": {"type": "integer"}, "name": id_}, ["frame", "name"])}},
            ["name", "frames", "tracks"])}}, ["format", "rig", "clips"])})
print("schemas written")
