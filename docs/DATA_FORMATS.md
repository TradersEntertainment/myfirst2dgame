# SUNTURN — Data Formats

Everything a content author needs to build a chapter without reading C++. All files live in
`Sunturn/Content/Sunturn/Data/` and are read by the core through the platform's file loader.
Complete working examples: `chapters/sandbox.json` (every feature at least once, the hour-light
included), `chapters/sandbox_hour.json` (the Hour Garden, the readability slice),
`chapters/calibration.json`, `solutions/*.sol`, `rigs/stick.json`, `clips/stick.json`.
The hour-light mechanic is `docs/design/MECHANIC.md` (rules cited `R…`, kindness `K…`); what it
needs from the data is `docs/design/CORE_DELTA.md` §1. This document is the binding format.
Check your files with `make -C native sim` (strict JSON + script syntax) and, once the loader
exists, `native/build/st_sim --chapter <id> --validate` and `--solve`.

Sections: §1 conventions · §2 file map · §3 global files · §4 rigs and clips · §5 the chapter
file (§5.12 the hour-light, §5.13 the notebook) · §R rules reference · §6 validator · §7 save ·
§8 solution scripts · §9 dumps · Appendix A the vertical slice walked through the format ·
Appendix B departures from CORE_DELTA and findings for the designers.

> **UNDER REDESIGN — player movement** (`docs/design/ACTION.md`, when it exists): Lale's
> locomotion, the rail-only assumption for the PLAYER ("no falling, no physics"), the hop and the
> interaction-reach model (`radius` of interactables, slots, spots and flames measured along the
> rail) will change. Rails stay for Lokum and people. Hour-light data never depends on how Lale
> moves: only on her position and facing (CORE_ARCHITECTURE 7.4).

---

## 1. Conventions

- **JSON**: UTF-8, strict (no comments, no trailing commas, `.` decimal point, no NaN). Unknown
  keys are **errors** (typo protection). Every error is reported as `file:line:col: message`.
- **Ids**: lowercase ASCII `[a-z0-9_]+`. Within a chapter **all ids share one namespace**
  (nodes, segments, props, actors, items, variables, …): a bare name in an expression or action
  always means one thing. `lale` and `lokum` are reserved.
- **Units**: metres, seconds, degrees, hours (floats). Scene space S: +X right (direction of
  travel), +Y up, +Z into the screen (TECH_SPEC 3). Depth layers: `fore` z −7..−1.5, `play`
  −1.5..1.5, `close` 1.5..8, `mid` 8..60, `distant` 60..600.
- **Rotations**: `"yaw": deg` (positive turns an asset's front, which faces the camera, toward
  screen right), optional `"pitch"` (tips the top away from the camera) and `"roll"` (turns
  +X toward +Y, i.e. counter-clockwise as seen by the camera). Or `"rot": [x,y,z,w]` quaternion
  in S. Applied yaw · pitch · roll.
- **Scale**: number or `[x, y, z]`.
- **Colours**: `"#rrggbb"`/`"#rrggbbaa"` (sRGB, converted to linear by the loader) or
  `[r, g, b]` / `[r, g, b, a]` (already linear).
- **Hours**: `t` is continuous chapter time (may exceed 24 when the arc crosses midnight, e.g.
  Kuzey 22.5..25.5); `hour = t mod 24`. Every hour window test is wrap-aware:
  `between(hour, 22.5, 1.5)` and `between(hour, 22.5, 25.5)` are the same interval.
- **Text** is never in chapter files: use loc keys (§3.5). Text the player reads is rare.

### 1.1 Anchors (`"at"`, `"goal"`, `"look"`)
Everything that has a place uses one of these forms:

| Form | Meaning |
|---|---|
| `[x, y, z]` | a fixed scene position |
| `"node_id"` | on the rail at that node |
| `{"seg": "s1", "s": 3.2}` | on segment s1, 3.2 m from its start node `a` |
| `{"seg": "s1", "x": 12.0}` | on segment s1 at the first point whose x is 12.0 |
| … `"offset": [x, y, z]` | rail and node forms may add a world offset (e.g. a camera look point 1.2 m above the path) |
| `{"on": "entity", "socket": "name", "offset": [x,y,z]}` | attached to a prop, actor, item, `lale` or `lokum`, optionally at a rig/asset socket, with a local offset (moves with it) |
| `{"slot": "slot_id"}` | items only: inside that slot |
| `"hidden"` | items only: not in the world until `give` / `place_item` |

### 1.2 Expressions
Any field documented as *expr* takes a string in the rules language (§R.1) or a plain number /
boolean. Examples: `"latch_open"`, `"between(hour, 5.9, 6.6)"`, `"weight(plate_zone) >= 1"`.

### 1.3 Bindings (`"binds"`) — hour tracks and live parameters
Any numeric parameter of a prop, light, actor, particle emitter, sound, ambience layer or sky
field can be bound:
```json
"binds": [
  {"param": "intensity", "keys": [[4.75, 20], [5.9, 18], [6.4, 0], [12, 0]], "interp": "cubic"},
  {"param": "roll", "by": "-99.9 + m1_step * 22.5", "smooth": 0.25},
  {"param": "y", "by": "weight(plate_zone) >= 1", "keys": [[0, 3.2], [1, 4.4]], "smooth": 0.4, "mode": "set"}
]
```
| Key | Default | Meaning |
|---|---|---|
| `param` | — | parameter name (per owner kind, below) |
| `by` | `"hour"` | expression giving the curve input |
| `keys` | none | `[[input, value], ...]` strictly increasing inputs; absent → value = `by` itself |
| `interp` | `"cubic"` | `step`, `linear`, `cubic` (monotone, never overshoots) |
| `mode` | `"set"` | `set` replaces the authored value, `mul` multiplies, `add` adds |
| `smooth` | 0 (`here`: 0.6) | seconds of critically damped smoothing of the OUTPUT (0 = immediate) |
| `cycle` | 24 for `hour`/`here`, else none | period of the input in hours: the curve repeats every `cycle` (a minute hand: keys over `[0, 1]`, cycle 1; an hour hand: cycle 12) |
| `blink` | 0 | `here` bindings with `smooth: 0`: when the local hour jumps (a pool arrives or leaves) the owner hides for `blink` seconds and reappears at the new value — a clock's tick-blink (R6.6) |

**`"by": "here"`** reads the owner's **local hour** (R5.3): the hour of the flame whose pool owns
the owner's anchor, else the sky hour (§5.12). Legal only on objects authored `"of_place": true`.
R6.6: a here binding never sweeps through the hours between — the curve is evaluated at the new
hour and only the output is eased over `smooth` (default `hour_light.here_smooth_s` = 0.6 s);
clock hands use `"smooth": 0, "blink": 0.15`. Inside the `by` expression of any binding the
builtin `here` is that hour too (`"by": "here * 30"`).

When `by` is exactly `"hour"` (or `"here"`) the curve is **cyclic over 24 h** (or `cycle`): keys may run past midnight
(`[[22, 1], [23.5, 1], [0.5, 1], [6, 0]]` is invalid ordering — write them increasing within one
24 h span, e.g. `[[0.5, 1], [6, 0], [20, 0], [22, 1]]`; the segment from the last key to the first
key + 24 h is interpolated too). For any other `by` the curve clamps at its ends.

Parameters: **props** `x y z yaw pitch roll scale scale_x scale_y scale_z emissive visible
opacity`; **lights** `intensity r g b radius x y z`; **actors** `x y z yaw visible speed`
(offsets added to the schedule position); **particles** `rate size opacity emissive speed_x
speed_y`; **ambience / sound emitters** `gain pitch`; **sky** any mood field name (§3.4).
`visible` is true when the value is > 0.5.

---

## 2. File map

```
Data/
  game.json                 chapter order (dial), lenses, hour_light, rigs          §3.1
  assets.json               mesh catalogue (from asset sidecars)                    §3.2
  audio.json                sound catalogue                                         §3.3
  sky_presets.json          named moods                                             §3.4
  loc/tr.json, loc/en.json  strings                                                 §3.5
  rigs/<rig>.json           puppet skeleton + parts                                 §4.1
  clips/<set>.json          animation clips                                         §4.2
  chapters/<id>.json        one chapter                                             §5
  solutions/<id>.sol        solution script per chapter                             §8
  fonts/*.ttf               title / ui / hand
```

---

## 3. Global files

### 3.1 `game.json`
```json
{"format": 1, "first": "prologue", "finale": "finale",
 "player": {"rig": "stick", "outfit": {"hat": "straw"}},
 "companion": {"rig": "stick", "outfit": {}},
 "chapters": [{"id": "kapadokya", "numeral": "I", "map": [0.58, 0.40], "lens": "dawn", "playable": true}],
 "lenses": [{"id": "dawn", "hour": 6.0, "color": "#ffc89a", "name": "lens_dawn"}]}
```
`chapters` is the dial/journal order; `map` is the journal map position (0..1 page space);
`playable: false` shows "yet to come". `lenses[].name` is a loc key; `lenses[].note` the lens's
glass note (a sound id played when it kindles, MECHANIC 2.2). **A lens's colour must equal its
band's colour** (validator). The five lenses: Dawn 6.083 `#ffa8b8` C6 · Noon 12.0 `#fff2b0` D6 ·
Blue Hour 20.0 `#7ea2ff` E6 · Evening 22.0 `#ff5e3a` G6 · Midnight 0.0 `#8affc8` A6.

**`hour_light`** — the tuning of the mechanic (every key optional; defaults = CORE_DELTA 1.1):
```json
"hour_light": {
  "bands": [{"id": "night", "from": 23.0, "to": 4.0, "color": "#8affc8", "drift": "hang", "voice": "amb_hour_night"},
            {"id": "predawn", "from": 4.0, "to": 5.75, "color": "#b4a8f0", "drift": "settle", "voice": "amb_pro_town_hush"},
            {"id": "dawn", "from": 5.75, "to": 8.5, "color": "#ffa8b8", "drift": "rise", "voice": "amb_kap_dawn_chorus"},
            {"id": "day", "from": 8.5, "to": 15.5, "color": "#fff2b0", "drift": "shimmer", "voice": "amb_nil_palms_insects"},
            {"id": "sunset", "from": 15.5, "to": 19.5, "color": "#ffb347", "drift": "sideways", "voice": "amb_hour_sunset"},
            {"id": "blue", "from": 19.5, "to": 21.0, "color": "#7ea2ff", "drift": "spiral", "voice": "amb_prg_evening_city"},
            {"id": "evening", "from": 21.0, "to": 23.0, "color": "#ff5e3a", "drift": "sink", "voice": "amb_hour_evening"}],
  "quiet_h": 0.25, "exit_margin": 0.3, "switch_margin": 0.25, "actor_dwell_s": 0.5, "here_smooth_s": 0.6,
  "hand_flame_point": [0.25, 1.0], "hand_reach": 0.8, "prop_reach": 1.5,
  "lokum": {"walk_reach": 1.2, "settled_reach": 3.0, "walk_y": 0.45, "settled_y": 0.55, "bloom_s": 0.8,
            "shrink_s": 0.5, "kindle_range": 2.0},
  "light": {"blend": 0.7, "max_shadowed": 3, "candle_warm": "#ffb46b", "lokum_cd": 12, "taper_cd": 4, "lamp_cd": 20,
            "attenuation": 1.5},
  "motes": {"per_m": 6.5, "min": 8, "max": 24, "max_total": 256, "size_night": 0.03, "size_day": 0.09,
            "day_lux": [4.0, 8.0], "faint": 0.3, "intensity_night": 3.0, "intensity_day": 10.0},
  "sounds": {"knee": "sfx_cmn_putdown", "match": "sfx_cmn_match_strike", "catch": "sfx_cmn_candle_catch",
             "shimmer": "tun_band_shimmer", "settle": "sfx_cmn_tortoise_settle", "taper_catch": "sfx_cmn_taper_fwip",
             "lamp_catch": "sfx_prg_gas_lamp_ignite", "refusal": "tun_clock_tock", "snuff": "sfx_cmn_snuff"},
  "budget": {"lit_flames": 24, "anchors": 400, "rooms": 6}}
```
| Key | Meaning |
|---|---|
| `bands` | the seven bands (R7.1) in this order; `[from, to)` on the 24 h circle, `from > to` wraps midnight; they must tile the circle exactly (validator). `color` sRGB; `drift` = how its motes move (`hang settle rise shimmer sideways spiral sink`); `voice` = the band's hour-voice loop |
| `quiet_h` | a pool within this many hours of the sky hour is **quiet** (R5.2) |
| `exit_margin` | an anchor leaves its owner's pool only beyond reach + this (R3.5) |
| `switch_margin` | an anchor changes flame only when another is this much nearer (R5.2) |
| `actor_dwell_s` | actors react after the hour at their anchor held this long (R6.5) |
| `here_smooth_s` | default output smoothing of `by: "here"` bindings (R6.6) |
| `hand_flame_point` | the flame in Lale's hand is at her root + `[forward along her facing, up]` (R3.1) |
| `hand_reach`, `prop_reach` | default reach of item flames and of flame props |
| `lokum` | his two reaches (walking / settled), flame point heights, the bloom / shrink times (R3.2) and the distance within which E kindles him (R10) |
| `light` | pool lights (MECHANIC 4 layer 3): colour `lerp(candle_warm, band, blend)`, candela by kind, radius `reach × attenuation`, at most `max_shadowed` shadowed |
| `motes` | count `clamp(round(per_m × reach), min, max)` per pool, `max_total` per frame; size and intensity blend from night to day with `smoothstep(day_lux)` on the sun's lux; `faint` = strength where nothing answers |
| `sounds` | one-shots of the world-native flame interactions |
| `budget` | validator V13 limits |

### 3.2 `assets.json`
```json
{"format": 1, "assets": {
  "tmp_lamp": {"bounds": [[-0.15, 0, -0.15], [0.15, 2.3, 0.15]], "category": "placeholder",
               "layer": "play", "tris": 120, "materials": ["opaque", "emit_lamp"], "sway": "none",
               "sockets": {"light": {"pos": [0, 2.1, 0], "color": "#ffc070", "cd": 20, "radius": 8},
                           "hang": {"pos": [0.3, 1.8, 0], "yaw": 0}}}}}
```
Generated from asset sidecars (TECH_SPEC 6.1). `bounds` in S metres relative to the origin;
`layer` default for placements; `sway` none/canopy/tuft/cloth; `sockets` named local
transforms (`pos`, `yaw`/`rot`), light sockets carry `color`, `cd`, `radius`. Ids starting with
`cal_` are the calibration set; `tmp_` ids are placeholders (missing entries are allowed for
`tmp_` and drawn as 0.5 m boxes; any other unknown id is a load error).

### 3.3 `audio.json`
```json
{"format": 1, "sounds": {
  "kap_rooster": {"file": "audio/sfx/kap_rooster.wav", "category": "sfx", "loop": false, "gain": 0.9,
                  "pitch_var": 0.03, "positional": true, "radius": 40, "length": 2.1}}}
```
`category` music/ambience/sfx/ui/voice (selects the bus; `voice` = the notebook's voice-over,
ids `<stem>_tr` / `<stem>_en`); `gain` linear; `pitch_var` ± relative
random pitch per play; `length` seconds (needed for music gaps). Files are relative to
`SourceAssets/`.

### 3.4 `sky_presets.json` and mood fields
```json
{"format": 1, "presets": {"dawn_warm": {"sun_lux": 3.5, "sun_color": "#ffb47a", "fog_density": 0.045}}}
```
A preset is a complete mood; omitted fields take defaults. Fields (colours are 3 values):

| Field | Default | Unit | | Field | Default | Unit |
|---|---|---|---|---|---|---|
| `sun_lux` | 10 | stylised lux | | `cloud_coverage` | 0.3 | 0..1 |
| `sun_color` | (1, .95, .88) | linear | | `cloud_density` | 0.5 | 0..1 |
| `sun_disc_scale` | 1 | × | | `cloud_color` | white | |
| `moon_lux` | 0 | lux (0.15–0.3 at night) | | `cloud_speed` | 1 | m/s |
| `moon_color` | (.7, .8, 1) | | | `stars` | 0 | 0..1 |
| `zenith_color` | (.25, .45, .85) | | | `aurora` | 0 | 0..1 |
| `horizon_color` | (.75, .8, .9) | | | `aurora_a`, `aurora_b` | green, violet | |
| `sky_light` | 1 | × | | `wind` | 0.5 | m/s along +X |
| `sky_light_tint` | white | | | `gust` | 0.3 | 0..1 |
| `fog_density` | 0.02 | /m | | `exposure` | 0 | EV |
| `fog_falloff` | 0.2 | /m | | `temperature` | 6500 | K |
| `fog_base_height` | 0 | m | | `tint` | 0 | −1..1 |
| `fog_start` | 0 | m | | `saturation`, `contrast` | 1, 1 | × |
| `fog_color` | (.7, .75, .85) | | | `gain` | white | × |
| `fog_volumetric` | 0 | 0..1 | | `shadow_tint`, `highlight_tint` | black | additive |
| `fog_albedo` | (.9, .9, .9) | | | `bloom`, `bloom_threshold`, `vignette`, `grain` | .5, 1, .3, 0 | |

**Sun and moon paths (frozen formula; puzzles depend on it).** For a body with
`rise`, `set`, `peak_elev`, `az_rise`, `az_set`, `night_depth` and hour `h`:
`day = wrap(set − rise, 24)`. If `wrap(h − rise, 24) < day`: `p = wrap(h − rise, 24) / day`,
elevation `e = peak_elev · sin(π p)`, azimuth `az = lerp(az_rise, az_set, p)`. Otherwise
`q = wrap(h − set, 24) / (24 − day)`, `e = −night_depth · sin(π q)`, `az = lerp(az_set, az_rise, q)`.
Direction toward the body: `d = (cos e · sin az, sin e, cos e · cos az)`. With `|az| < 90` the
body is behind the scene, so shadows fall along the path and slightly toward the camera.

### 3.5 Localisation `loc/tr.json`, `loc/en.json`
```json
{"format": 1, "lang": "tr", "strings": {"ch_kapadokya_title": "Balonların Vadisi"}}
```
Both files must have the same keys. Turkish first. Text is written in its final letter case
(the core never upper-cases: dotted/dotless i). Keys are ids.

---

## 4. Puppets

### 4.1 Rig `rigs/<rig>.json`
```json
{"format": 1, "id": "stick", "height": 1.25, "clips": "stick", "outfit": {"hat": "straw"},
 "joints": [{"name": "root", "parent": null, "pos": [0, 0, 0]},
            {"name": "hips", "parent": "root", "pos": [0, 0.62, 0], "rot": [0, 0, 0, 1]}],
 "parts": [{"name": "torso", "joint": "spine", "asset": "chr_lale_torso", "pos": [0, 0.12, 0], "scale": [1, 1, 1]},
           {"name": "hat_straw", "joint": "head", "asset": "chr_lale_hat_straw", "set": "hat", "variant": "straw"}],
 "sockets": [{"name": "hand_r", "joint": "hand_r", "pos": [0, -0.04, -0.02]}],
 "springs": [{"name": "braid", "joints": ["braid_1", "braid_2"], "stiffness": 60, "damping": 0.5,
              "gravity": 1.0, "wind": 0.3, "limit": 45}],
 "look": {"head": "head", "neck": "neck", "max_yaw": 60, "max_pitch": 30, "neck_share": 0.35, "speed": 6},
 "breath": {"joint": "spine", "amplitude": 0.01, "rate": 0.25}}
```
Joints: parents before children, rest transform local to the parent (scene axes; the puppet
faces −Z, the camera, at yaw 0). Parts: rigid meshes on joints (`pos`, `rot`/`yaw`, `scale`).
**Part swaps**: parts with the same `set` are alternatives; the active `variant` comes from the
rig's `outfit`, overridden by `game.json` and by a chapter's `meta.outfit`. **Sockets**:
attachment points (code uses `hand_r`, `hand_l`, `back`, `head_top`, `lantern`, `hip`; data may
use any). **Springs**: chains of joints that lag behind the animated pose (braid, poncho hem,
tail, lantern). Required clip names: CORE_ARCHITECTURE §8.
Also (M2): `"lean": {"joint": "spine", "max": 12}` (forward lean in degrees from the code's
acceleration input) and `"upper": "spine"` (root joint of the upper-body layer mask; default the
joint named `spine`). `parts` is optional: a rig may have no rigid parts at all.
Validation is strict (unknown keys are errors; messages carry `file:line:col` and a JSON path such
as `clips[3] "walk".tracks[1].rot`). A rig that cannot be loaded degrades to a one-box placeholder
(`tmp_puppet`), clips that cannot be loaded to the rest pose — the game never stops on bad puppet
data. Placeholder rig and clips: `native/tools/gen_stick_puppet.py` writes `rigs/stick.json` and
`clips/stick.json` (two spring chains, the `hat` and the 7-band `glass` part sets, every contract clip).
**Skinned meshes.** Besides one transform per part, the runtime outputs every joint's transform
each frame (`Puppet::emit_joints`): world (scene space S, root and facing applied) and
parent-relative, in the rig's `joints` order (stable while the rig is loaded; index 0 = root),
whether or not a part hangs on the joint. A platform driving a skinned mesh maps each skeleton bone
to a joint by name once at load, then sets the bones from that list every frame. The mesh must be
bound in the rig's rest pose with the character facing −Z (the camera); convert with `to_ue_*`.

### 4.2 Clips `clips/<set>.json`
```json
{"format": 1, "id": "stick", "rig": "stick", "fps": 30,
 "clips": [{"name": "walk", "frames": 30, "loop": true, "root_speed": 2.4,
            "tracks": [{"joint": "leg_l", "rot": [x,y,z,w, x,y,z,w, ...], "pos": [x,y,z, ...]}],
            "events": [{"frame": 0, "name": "footstep_l"}, {"frame": 15, "name": "footstep_r"}]}]}
```
`rot` holds `frames` quaternions flattened (local rotation replacing the rest rotation); `pos`
optional (`frames` × 3). `root_speed` lets the code sync walk playback speed to movement. Baked by
cozykit from real Blender keyframes; the core can quantise playback to 12 fps ("on twos").
Variants: a clip named `walk_cold` replaces `walk` when the chapter outfit variant is `cold`.

---

## 5. The chapter file `chapters/<id>.json`

Top-level keys (only `format`, `id`, `meta`, `time`, `sky`, `rail`, `start` are required):
`format, id, meta, time, sky, rail, portals, rides, start, static, props, lights, actors, items,
slots, interactables, spots, zones, vars, computed, integrators, triggers, scripts, hints,
puzzles, camera, audio, particles, postcard, solution, hour_light, notebook`.

### 5.1 `meta`, `time`, `sky`
```json
"meta": {"title": "ch_kapadokya_title", "place": "ch_kapadokya_place", "numeral": "I",
         "hour_label": "06:05", "lens": "dawn", "next": "nil", "outfit": {"hat": "straw"}},
"time": {"mode": "arc", "arc": [4.75, 7.25], "start": 5.0, "goal": 6.08, "turn_rate": 0.6,
         "inertia": 0.35, "astrolabe": true},
"sky": {"sun": {"rise": 5.5, "set": 19.5, "peak_elev": 62, "az_rise": -70, "az_set": 70, "night_depth": 30},
        "moon": {"rise": 18, "set": 6.2, "peak_elev": 45, "az_rise": 60, "az_set": -60, "night_depth": 20},
        "moon_phase": 0.45,
        "keys": [{"hour": 4.75, "preset": "night_blue"},
                 {"hour": 5.5, "preset": "blue_hour", "set": {"fog_density": 0.05}}],
        "binds": [{"param": "wind", "by": "calm", "keys": [[0, 3.0], [1, 0.3]], "smooth": 1.5}],
        "gust_rate": 0.25}
```
`time.mode`: `fixed` (prologue: t = start; with `"astrolabe": true` she can raise it to CHOOSE
a kindling light, but the sky does not turn — the finale before Grandpa's lantern is out), `arc`
(t clamped to `arc`, soft ends), `loop` (free 24 h). The `time_unlock` action changes the mode at
run time (F2). `arc[1]` may exceed 24. `goal` is the chapter's hour
(continuous like `t`). `turn_rate` hours/second at full input; `inertia` seconds of smoothing.
Sky `keys` are cyclic over 24 h: write keys for the whole day you care about; each field is
interpolated with a monotone cubic through the keys. `set` overrides preset fields at that key.

### 5.2 `rail`, `portals`, `rides`
```json
"rail": {"nodes": [{"id": "n_a", "pos": [10, 0, 0]}, {"id": "n_up", "pos": [14, 2.4, 0.6]}],
         "segments": [{"id": "s_stairs", "a": "n_a", "b": "n_up", "via": [[12, 1.2, 0.3]],
                       "who": "both", "kind": "stairs", "open_if": "expr", "speed": 1.0,
                       "priority": 0, "drop": true, "surface": "kap_step_stone", "follow": true}]},
"portals": [{"id": "door_out", "at": "n_b", "to": "door_in", "fade": 0.4, "key": "up", "icon": "door",
             "open_if": "door_unlocked", "do": [...]}],
"rides": [{"id": "balloon_ride", "path": ["s_ride"], "who": "both", "vehicle": "balloon",
           "seat": [0, 0.3, 0], "lokum_seat": [0.35, 0.3, 0.1], "speed": 1.2, "ease": "in_out_sine",
           "lale_clip": "ride_stand", "lokum_clip": "ride_sit", "shot": "ride_shot", "do_end": [...]}]
```
`follow: false` (default true): a FOLLOWING Lokum stops at the segment's start and waits; a
sent Lokum passes (X3's hall: the veranda steps). Segments are polylines `a → via… → b`. `who`: `both` | `player` | `companion` (low tunnels,
cupboard gaps) | `player` only (ladders Lokum cannot climb — he rides in the pack). `kind`:
`walk`, `stairs`, `ladder`, `ride` (only rides move along it), `hidden`. `open_if` is checked
when someone **enters** the segment; nobody is ever stranded on a segment that closes.
`priority` breaks ties at junctions. `drop: false` sends dropped items home.
**Junctions**: at a node the input direction picks the next segment: Up/Down take segments that
rise/fall or lead away from/toward the camera; otherwise the walk continues horizontally,
preferring higher `priority`, then the straightest continuation.
**Portals** (doors) come in pairs; pressing `key` at the node fades out, moves Lale (and a
following Lokum) to the paired portal's node, fades in, snaps the camera.
**Rides** move a `vehicle` prop along consecutive `ride` segments carrying Lale and/or Lokum
(`who: companion` makes a companion-only lift); variables `<ride>.progress` (0..1) and
`<ride>.active` exist automatically; `do_end` runs on arrival. The astrolabe can be used while
riding.

### 5.3 `start`
```json
"start": {"at": "n_start", "facing": 1, "lokum": "follow" | "asleep" | "absent",
          "lokum_at": {"seg": "s0", "x": 2.0}, "lokum_flame": false, "matches": true, "holding": "item_id"}
```
`lokum_flame` (R11.1): `false` (out; the default) · `{"from": "sky"}` (struck at the start hour;
`true` is read as this) · `{"from": {"lens": "dawn"}}` · `{"hour": 18.783}` (tests). v1: P, I, IV,
IX, F `false`; X, XII `{"from": "sky"}`. `matches` (default true): Lale has her matchbox
(automatic variable `lale.matches`; P starts `false` and P1's matchbox sets it).

### 5.4 Scene: `static`, `props`, `lights`, `particles`
```json
"static": [{"asset": "kap_chimney_a", "at": [6, 0, 4], "yaw": -5, "scale": 1.2, "layer": "close", "shadows": true},
           {"asset": "kap_grass_tuft", "scatter": [[x, y, z, yaw, scale], ...], "layer": "play"}],
"props": [{"id": "gate", "asset": "kap_gate", "at": [31, 0, 0], "yaw": 0, "scale": 1, "emissive": 1,
           "visible": true, "shadows": true, "pose": "closed",
           "poses": {"closed": {"yaw": 0}, "open": {"yaw": 95, "pos": [31, 0, 0.2], "emissive": 0, "visible": true}},
           "binds": [...]}],
"lights": [{"id": "lamp_light", "kind": "point" | "spot", "at": {"on": "lamp", "socket": "light"},
            "dir": [0, -1, 0], "color": "#ffc070", "cd": 20, "radius": 8, "cone": [20, 35],
            "source_radius": 0.05, "shadows": false, "flicker": 0.1, "binds": [...]}],
"particles": [{"id": "embers", "kind": "embers", "at": {"on": "brazier", "socket": "emit"}, "box": [0.2, 0.2, 0.2],
               "rate": 6, "life": 1.5, "particle_size": 0.01, "color": "#ffa040", "emissive": 8,
               "velocity": [0, 0.6, 0], "wind": 0.3, "if": "brazier_lit", "binds": [...]}]
```
Props, lights, particle emitters and sound emitters also take the hour-light keys of §5.12:
`"flame"` (props only), `"of_place"`, `"hour_anchor"`, `"lale_shade"`.
Statics never move (one instanced mesh per asset). Props move: a pose sets any of `pos`, `yaw`,
`pitch`, `roll`, `rot`, `scale`, `emissive`, `visible`, `opacity`; omitted fields keep the base
values; `pose` names the initial pose; the base placement is the pose `base`. Props may hang off
other props/actors with an entity anchor. Lights with `flicker` get deterministic noise. Particle
`kind` is a name the platforms know (dust, snow, embers, steam, mist, petals, leaves, fireflies,
moths, smoke, sparks, rain, birds); `rate` 0 makes a burst-only emitter.

### 5.5 Actors
```json
"actors": [{"id": "rooster", "rig": "kap_rooster", "at": [24, 0, 3], "yaw": -90, "speed": 1.0,
            "outfit": {}, "idle": ["peck", "idle"], "bubble_offset": [0, 0.6, 0], "weight": 0, "visible": true,
            "schedule": [{"from": 0, "to": 24, "if": "corn_placed", "at": [8, 1.0, 0.8], "yaw": 0,
                          "idle": ["idle", "blink"], "clip": "", "transition": "walk", "state": "perched"}],
            "reactions": [{"kind": "look_at", "radius": 3.5},
                          {"kind": "scatter", "radius": 2.5, "offset": [3, 4, 3], "time": 1.2,
                           "return_after": 6, "clip": "fly", "sound": "kap_pigeons"},
                          {"kind": "hide", "radius": 1.5, "clip": "hide"}],
            "binds": [...]}]
```
Actors may be `"of_place": true` with `"anchor": [x, y, z]` (their home spot, people at chest
height; default `at`) and `"clock": "here"`: then the schedule windows read the actor's LOCAL hour
at that anchor, after it held `actor_dwell_s` (R6.5) — a cat sent to supper by a pool at her pot
stays at supper while her pot is lit, wherever she walks. `"clock": "sky"` (default) reads the sky.
The **first** schedule entry whose hour window (`from`..`to`, wrap-aware) and `if` hold is
active; with none active the actor is at its base `at`. On a change it `walk`s (at `speed`),
`fade`s or `snap`s to the new place. `state` names the entry for `state(actor, name)`.
Scripted actor actions override the schedule until `actor_resume`.

### 5.6 Items, slots, interactables, spots, zones
```json
"items": [{"id": "taper", "asset": "cmn_taper", "icon": "taper", "at": {"slot": "taper_tin"},
           "weight": 0.2, "carry": "hand" | "both" | "back", "flame": {"reach": 0.8},
           "consume": "gone" | "return_home", "home_on_swap": true}],
"slots": [{"id": "peg_a", "at": [201.5, 1.5, 1.0], "yaw": 0, "accepts": ["gear_small", "gear_big"], "item": null,
           "radius": 0.9, "icon": "gear", "if": "expr", "lock_if": "train.connected",
           "do_put": [...], "do_take": [...]}],
"interactables": [{"id": "perch_use", "at": {"seg": "s0", "x": 8}, "radius": 1.0, "icon": "hand",
                   "key": "interact", "if": "expr", "needs": "corn", "keep": false, "needs_if": "expr",
                   "who": "player", "mode": "press", "hold_time": 0.8, "once": true, "clip": "reach",
                   "do": [...], "do_hold": [...], "do_missing": [...]}],
"spots": [{"id": "paw", "kind": "send", "at": {"seg": "s_bc", "x": 29.5}, "goal": "n_tunnel", "radius": 0.8,
           "if": "!latch_open", "icon": "paw"}],
"zones": [{"id": "plate_zone", "box": [[37, -0.5, -0.6], [38, 1, 0.6]]},
          {"id": "workshop", "box": [[100, -1, 3.5], [112, 5, 9]], "room": true}]
```
**Items**: Lale carries one; picking up while holding swaps (the held item goes where the new
one was; with `home_on_swap: true` it goes home instead). Items are never lost: dropped on a
`drop: false` segment, a ride, a companion-only or unreachable place, they return to their home.
Items with a `"flame"` block are **hand flames** (taper, the lamplighter's pole; §5.12): they burn
only in Lale's hand and go out when they leave it (put back, swapped, spent). `consume:
"return_home"`: when an interactable consumes it (`keep: false`) it goes back to its home, out,
instead of being gone (a spent taper returns to its bundle, K8). `"flammable": true` is read as
`"flame": {}`.
**Slots** hold one item (pegs, hooks, pedestals; initial content either `slot.item` or the
item's `"at": {"slot": id}` — not both): put (holding an accepted item, slot empty),
take (hands empty), swap (both). `lock_if` freezes the content. `holds(slot, item)` tests them.
**Interactables**: prompt shown when in `radius` and `if` holds (and not used up when `once`).
With `needs`, pressing while holding that item (and `needs_if` true) runs `do` and consumes the
item unless `keep`; otherwise `do_missing` runs (typically a thought bubble). `mode: hold`
requires holding the key `hold_time` seconds; with `mode: press` and a `do_hold`, a long press
runs `do_hold` instead of `do` (rhythm puzzles). `who: companion` interactables have no prompt:
Lokum triggers them when he arrives within `radius`. `key`: `interact` (E), `up` (W), `down`,
`companion` (Q).
**Spots** are where Q means something: `send` (Lokum walks to `goal` over segments he may use,
operates companion interactables there and waits) and `stay` (he walks to `goal` and sits —
his weight counts in zones). Q elsewhere calls him back ("come").
**Zones** are axis-aligned boxes for `in_zone`, `weight`, camera and audio. `"room": true`
makes a zone a **room** of the hour-light (R4.1): light reaches an anchor only in the flame's own
room; everything outside every room is one room, outdoors. Rooms may not overlap; light never
passes a portal (V12). Walls cost nothing to author.

### 5.7 Rules: `vars`, `computed`, `integrators`, `triggers`, `scripts`, `hints`
```json
"vars": {"corn_placed": 0, "m1_step": 0},
"computed": {"calm": "between(hour, 5.9, 6.6)",
             "ember": {"expr": "if(incense_lit, clamp((t - lit_at) / 1.5, 0, 1), 0)", "hold": "max"}},
"integrators": {"vessel": {"rate": "min(channel, 0.3) - if(weight(hole) >= 1, 0, 0.1)", "min": 0, "max": 1, "initial": 0},
                "ember": {"rate": "1.0", "per": "sky_forward", "while": "incense_lit && in_sky(tray)", "min": 0, "max": 1}},
"triggers": [{"id": "crow", "when": "state(rooster, perched) && hour_in(5.9, 7.25)", "delay": 0, "rearm": false,
              "cosmetic": false, "do": [...]}],
"scripts": {"finale": [...]},
"hints": [{"if": "!corn_placed && !holding(corn)", "target": "corn"},
          {"if": "!door_open", "target": "farmer", "spot": "paw_hole", "lens": "dawn"}]
```
**vars**: plain numbers (booleans are 0/1), written only by actions. **computed**: re-evaluated
every step in dependency order (cycles are a load error); `hold: max|min` keeps the extreme ever
reached (embers that only advance). **integrators**: `value += rate · dt` each step (`"per": "second"`, the default), clamped (water
levels, leaks, kettles); with **`"per": "sky_forward"`** (R6.7): `value += rate · max(0, Δt)`
where Δt is the change of the chapter time `t` in HOURS this step, and only while `"while"`
holds — real seconds never count, turning the sky back never counts, jumps on load / checkpoint
never count, and a counter whose `while` includes `in_sky(e)` holds still in any flame's light
(the X incense ember: `rate` 1.0 = one hour of forward sky burns it). **triggers** fire on the rising edge of `when` (after it stayed
true `delay` seconds); `rearm: true` fires again after it went false; `cosmetic: true` marks a trigger that only
changes looks (it may read local hours without latching: V2). **scripts** are named action lists
for `run`/`stop`. **hints** (R11.3): the first entry whose `if` holds names Lokum's look target
(overridden by the `hint` action). L1: he looks at it, after 20 s without progress near it he
cranes; L2: after 45 s, only while following, the hint walk (to the target, his pool off, 5 s,
back); L3: afterwards, with the astrolabe raised within 6 m of the target, the `lens` socket
pulses or a notch glows on the arc at `hour`. `spot` names the paw mark that delivers the needed
hour (the validator's witness, V7). There is no preview of any kind.

### 5.8 `puzzles`
See §R.4. Each puzzle has an `id` and `kind`: `shadow`, `beam`, `sequence`, `gears`.

### 5.9 `camera`
```json
"camera": {"defaults": {"distance": 16, "height": 2.6, "look_height": 1.6, "fov": 24.7, "lookahead": 1.2,
                        "smooth": 0.6, "offset_x": 0, "aperture": 5.6, "sensor": 36, "focus_offset": 0,
                        "letterbox": 0, "x_lo": 2, "x_hi": 258},
           "zones": [{"zone": "room_zone" | "box": [[..],[..]], "set": {"distance": 9}, "blend": 1.0, "priority": 0}],
           "shots": [{"id": "finale_shot", "pos": [56, 7, -9], "look": anchor, "follow": "entity",
                      "fov": 22, "aperture": 2.0, "focus": 0, "letterbox": 1.0, "blend": 1.5}]}
```
Defaults are TECH_SPEC 8, except depth of field: **a film camera, not a miniature**
(DIRECTION_V2 §4.5) — the defaults are f/5.6 on a 36 mm sensor (the far layers soften, nothing
looks like a toy on a table); set shallower focus per zone or shot where a scene wants it. The camera sits `distance` in front of (−Z from) the followed rail
point, `height` above it, looking at `look_height` above it plus `lookahead` in the facing
direction, smoothed critically damped; `x_lo/x_hi` clamp its x. Zones override fields while Lale
is inside (highest priority wins, blended over `blend` s). Shots are authored camera poses used
by the `shot` action and by rides/postcards (`follow` keeps the offset to a moving entity).

### 5.10 `audio`
```json
"audio": {"music": {"default": "theme", "states": {"silence": {},
                    "theme": {"sound": "kap_theme", "gap": [20, 60], "gain": 0.9, "fade": 2.0}}},
          "ambience": [{"sound": "kap_amb_dawn", "gain": 1, "binds": [{"param": "gain", "keys": [[5.2, 0], [6, 1]]}],
                        "zone": "zone_id", "if": "expr", "smooth": 2}],
          "emitters": [{"id": "fire_snd", "sound": "kap_fire_loop", "at": {"on": "brazier"}, "radius": 10,
                        "gain": 1, "pitch": 1, "if": "brazier_lit", "binds": [...]}]}
```
Music plays the state's track once, then `gap` seconds of silence (random in range, seeded),
then again — silence between plays is part of the score. Ambience layers follow the hour through
their gain binding and fade in/out with zones and `if` (time constant `smooth`). Emitters are
positional loops. Footsteps come from segment `surface` sound ids.

### 5.11 `postcard`, `solution`
`"postcard": {"shot": "postcard_shot", "hour": 6.08, "caption": "pc_kapadokya"}` — the view Lale
paints into the journal (the previz renders it for the postcard image). `"solution":
"solutions/kapadokya.sol"`.

---

## R. Rules reference (the two pages)

### R.1 Expressions
Grammar: numbers (`3`, `0.5`, `.5`, `1e-3`), `true`/`false`, names (`calm`, `relay.disc`,
`taper.lit`), calls `f(a, b)`, parentheses; operators by precedence low→high: `||`/`or`,
`&&`/`and`, comparisons `< <= > >= == !=` (not chainable), `+ -`, `* / %`, unary `- ! not`.
All values are numbers; comparisons and logic give 0/1; non-zero is true; `x / 0` and `x % 0`
give 0. Every name must exist (variable, built-in, or an entity where a function expects one);
errors point at the offending character.

**Built-ins**: `hour` [0,24) · `t` continuous hours · `sun_elev`, `moon_elev` (degrees) ·
`sun_x`, `sun_y` (unit 2D direction toward the sun in the x/y play plane) · `pi`.

**Automatic variables**: `lokum.flame` (writable) · `<item>.lit` for flammable items (writable)
· `<ride>.progress`, `<ride>.active` · puzzle outputs (§R.4).

**Functions** (entity arguments are bare ids; `who` defaults to `lale` and may be `lokum` or an
actor/item id):

| Function | Value |
|---|---|
| `between(x, a, b)` | 1 if a ≤ x ≤ b; if a > b the interval wraps (hours: `between(hour, 22.5, 1.5)`) |
| `hour_in(a, b)` | `between(hour, a, b)` on the 24 h circle (b − a ≥ 24 = all day) |
| `clamp(x, lo, hi)`, `min(a, b)`, `max(a, b)`, `abs`, `floor`, `ceil`, `round`, `frac`, `sign` | arithmetic |
| `mod(a, b)` | a mod b with the sign of b |
| `sin(x)`, `cos(x)` | radians |
| `lerp(a, b, k)`, `smooth(e0, e1, x)`, `step(edge, x)` | interpolation / smoothstep / threshold |
| `wave(x, period)` | 0.5 − 0.5·cos(2πx/period): 0 at x = 0, 1 at half period (tides) |
| `if(c, a, b)` | a if c else b |
| `holding(item)` / `holding()` | Lale holds that item / anything |
| `holds(slot, item)` / `holds(slot)` | the slot contains that item / anything |
| `at(place [, who])` | who is at a node (±0.5 m along the rail), spot, interactable, slot, prop, actor (their radius, default 0.75 m) or inside a zone |
| `in_zone(zone [, who])` | who is inside the box |
| `weight(zone)` | summed weight inside: Lale 1, Lokum 1, items and actors by their `weight` |
| `on(segment [, who])` | who is on that segment |
| `dist(a [, b])` | metres between two entities (b defaults to Lale) |
| `pos_x(e)`, `pos_y(e)` | world position components |
| `state(entity, name)` | 1 if in that state: actor → schedule `state` name or `scripted`, `hidden`; prop → pose name; item → `hidden`, `world`, `held`, `slot`, `used`; `lokum` → `follow`, `pack`, `sent`, `at_goal`, `stay`, `asleep`, `ride`, `scripted`, `hint_walk`, `absent`; `lale` → `walk`, `astrolabe`, `interact`, `hold`, `portal`, `ride`, `scripted` |
| `done(e)`, `count(e)` | trigger fired / interactable used / script finished / ride completed; how many times |
| `has_lens(id)` | the lens is in the player's collection (finale, journal) |
| `locked()` | player input is locked (cutscene) |

### R.2 Actions
An action list is a JSON array of objects `{"do": "<verb>", ...}` run in order. **Timed**
actions (marked ⏱) block the list until they finish unless `"async": true`. `at` is an anchor
(§1.1), `time` seconds, `ease` an easing name (`linear`, `in_quad`, `out_quad`, `in_out_quad`,
`in_cubic`, `out_cubic`, `in_out_cubic`, `in_quart`, `out_quart`, `in_out_quart`, `in_sine`,
`out_sine`, `in_out_sine` (default), `in_expo`, `out_expo`, `in_out_expo`, `in_back`,
`out_back`, `in_out_back`, `out_bounce`, `smooth`, `step`).

| Verb | Fields | |
|---|---|---|
| `wait` | `time` | ⏱ |
| `wait_until` | `if` | ⏱ until the expression is true |
| `parallel` | `lists: [[...], [...]]` | ⏱ until every list finished |
| `run` / `stop` | `script` (+`async`) | ⏱ run a named script / stop a running one |
| `set` / `add` | `var`, `value` (expr), `add`: optional `mod` (wraps the result to 0..mod−1) | |
| `tween_var` | `var`, `to` (expr), `time`, `ease` | ⏱ |
| `give` | `item` | puts the item in Lale's hands (the held one is dropped) |
| `take` | `item` | removes the item from her hands for good |
| `place_item` | `item`, `at` (anchor or `{"slot": id}`) | makes an item appear somewhere |
| `seq_push` / `seq_reset` | `puzzle`, `token` | sequence input |
| `pose` | `prop`, `pose`, `time`, `ease` | ⏱ tween a prop |
| `show` / `hide` | `target` (prop, light, particle emitter) | |
| `actor_go` | `actor`, `at`, `speed` | ⏱ walk there |
| `actor_play` | `actor`, `clip`, `loop` | ⏱ unless loop |
| `actor_face` | `actor`, `target` (entity) or `yaw` | |
| `actor_show` / `actor_hide` | `actor`, `time` | ⏱ fade |
| `actor_resume` | `actor` | back to the schedule |
| `bubble` | `who` (actor, `lale`, `lokum`), `icons: [...]`, `time` | picture bubble |
| `lokum_come` / `lokum_stay` / `lokum_go` | `go`: `at`; `stay`: optional `at` | ⏱ `go` |
| `lokum_sleep` / `lokum_wake` / `lokum_play` | `play`: `clip` | |
| `lale_play` / `lale_face` / `lale_go` | `clip` / `dir` (±1) or `target` / `at` | ⏱ play, go |
| `sound` | `sound`, optional `at`, `gain`, `pitch` | one-shot |
| `music` | `state` | switch music state |
| `shot` / `shot_end` | `shot`, `time` (blend) | ⏱ blend |
| `lock_input` / `unlock_input` | | cutscene control |
| `fade` | `to` (0 clear .. 1 covered), `time`, `color` | ⏱ |
| `teleport` | `at`, `who`: `lale` / `lokum` / `both` | camera cuts |
| `ride` | `ride` | ⏱ until arrival |
| `title` | | the chapter title card |
| `caption` | `text` (loc key), `time` | |
| `burst` | `emitter`, `count` | particles |
| `checkpoint` | `id` | waits for other lists to finish, then saves |
| `hint` / `hint_clear` | `target` | override Lokum's hint target |
| `lens` | `lens` | grant a lens (glass-harmonica swell, astrolabe glow) |
| `journal` | `sketch` / `postcard: true` / `open: "map" \| "sketches" \| "postcards" \| "lenses"` | |
| `hour_to` | `to`, `time`, `ease` | ⏱ move the sky (cutscenes; respects the arc) |
| `credits` | | ⏱ credits over the collected postcards |
| `complete` | | chapter done: save, journal route to `meta.next` |

### R.3 Triggers, interactables, scripts — patterns
- *Latch every puzzle result* into a plain variable with a trigger (`"when": "relay.disc", "do":
  [{"do": "set", "var": "beam_done", "value": 1}]`). Later logic reads the latch, so turning time
  away afterwards never undoes progress.
- *Hour logic* uses `hour_in(a, b)`, computed variables, or keyed bindings — never `hour == x`.
- *Companion work*: a `send` spot + a companion-only segment + a `who: companion` interactable.
- *Weight*: a `stay` spot + `weight(zone)` (Lokum and Lale both weigh 1; use positions far from
  Lale's path when Lokum must do it).

### R.4 Puzzle evaluators
**shadow** — `{"id", "kind": "shadow", "gnomon": anchor of the tip, "plane": {"point", "normal"},
"target": [x,y,z], "tolerance": 0.3, "light": "sun" | "moon" | light_id}`. Shadow point
`s = tip − L·((tip − P)·n / (L·n))` with L toward the light (point lights: L = light − tip).
Outputs `<id>.x .y .z` (shadow point), `<id>.dist`, `<id>.on` (1 when within tolerance, the light
is above the plane and, for the sun/moon, above the horizon).

**beam** — `{"id", "kind": "beam", "plane_z", "source": {"pos": [x,y], "dir": "sun" | degrees,
"dir_var": var, "step": deg, "accept": [lo, hi], "if": expr}, "mirrors": [{"id", "pos": [x,y],
"length", "angle0", "step", "steps", "var", "two_sided"}], "blockers": [{"a", "b", "if"}],
"targets": [{"id", "pos", "radius"}], "max_bounces": 8, "max_length": 60, "color", "width",
"intensity"}`. A 2D ray in the plane z = `plane_z` (angles in degrees, 0 = +x, 90 = up). With
`"dir": "sun"` the ray travels along sunlight: direction = −(sun_x, sun_y) normalised; the beam
exists only while that direction lies in `accept` (a slit) and the sun is up. Mirror *line*
angle = `angle0 + step · (var mod steps)`; reflection is specular; blockers stop the ray while
their `if` holds (absent = always); the first target circle hit ends it. Outputs
`<id>.<target>` (0/1), `<id>.<mirror>` (lit 0/1), `<id>.bounces`, `<id>.lit`. The beam is drawn
as `BeamView` segments.

**sequence** — `{"id", "kind": "sequence", "tokens": ["sun", "star", "moon"], "reset_on_wrong":
true}`. `seq_push` with the expected next token advances; a wrong one counts an error and (with
reset) restarts — a wrong token equal to the first token counts as the first step. Outputs
`<id>.progress`, `<id>.done` (stays 1), `<id>.errors`.

**gears** — `{"id", "kind": "gears", "plane_z", "module": 0.05, "tolerance": 0.04, "speed": expr,
"pegs": [{"id": "drive", "pos": [x,y], "teeth": 12} | {"id": "pa", "slot": "peg_a", "pos": [x,y]}],
"gears": {"gear_small": 8, "gear_big": 16}, "drive": "drive", "output": "out"}`. A gear item in a
peg's slot mounts it (radius = teeth · module / 2). Two mounted gears mesh when the peg distance
equals r₁ + r₂ within tolerance. Connected = a mesh path from drive to output. Ratio = output
turns per drive turn, sign alternating per mesh. `speed` is drive turns per second. Outputs
`<id>.connected`, `<id>.ratio`, `<id>.speed`, `<id>.<peg>.angle` (degrees, bind props' `roll`
to it), `<id>.<peg>.teeth`. Placed gears are drawn by the evaluator at their pegs.

---

## 6. Validator (st_validate + st_sim)

Errors (chapter does not load): JSON/shape errors; unknown or duplicate ids; unresolved
references; expression compile errors; computed-variable cycles; actions writing non-plain
variables; unknown clip names for actors; portals not paired; ride paths not consecutive;
`time` arc invalid (`arc[0] < arc[1] ≤ arc[0] + 24`, `start`/`goal` inside); a needed item with no
source; nodes unreachable from the start with all gates open; no reachable `complete`.
Warnings: asset ids missing from `assets.json` (`tmp_` ids allowed); `between(hour, …)` bounds
outside 0..24; a state-dependent gate that can close again separating needed things from the
start ("possible strand"); a consumed item needed in two places; interactables with `needs` but
no `do_missing`. Dynamic proof: `st_sim --solve` must reach `complete`; `st_sim --soak 600`
(random input) must never crash, produce NaN, or leave a state where a needed item lies behind a
closed state gate with no way to reopen it.

---

## 7. Save file (`Saved/SunturnSave.json`, written by the platform, made by the core)
```json
{"format": 1,
 "settings": {"language": "tr", "quality": 3, "volume": {"master": 1, "music": 0.8, "sfx": 1, "ambience": 0.9},
              "on_twos": true},
 "progress": {"completed": ["prologue", "kapadokya"], "lenses": ["dawn"], "postcards": ["kapadokya"],
              "sketches": ["kap_burner"]},
 "current": {"chapter": "nil", "checkpoint": "cp_ferry",
             "snapshot": {"t": 10.4, "vars": {"ferry_side": 1}, "fired": {"crow": 1}, "used": {"perch_use": 1},
                          "scripts_done": ["intro"], "lale": {"seg": "s_pier", "s": 3.1, "facing": 1, "holding": ""},
                          "lokum": {"mode": "follow", "seg": "s_pier", "s": 1.9, "flame": true},
                          "items": {"taper": {"where": "world", "seg": "s_pier", "s": 2.0}},
                          "slots": {"peg_a": "gear_small"}, "poses": {"gate": "open"},
                          "actors": {"boatman": {"mode": "schedule"}}}}}
```
Unknown fields are ignored; a damaged file is reported and replaced (settings kept if readable).
Snapshot keys are ids, so a chapter edit that renames things drops only the renamed parts.

---

## 8. Solution scripts (`solutions/<id>.sol`)

Line based, `#` comments. Commands run in order; each waits until done or fails the run with
the line number. Inputs are synthesised exactly like a player's, so a passing script proves the
chapter is completable with real controls.

| Command | Meaning |
|---|---|
| `chapter <id>` | required first command |
| `seed <n>` | rng seed (default 1) |
| `hour <h>` | override the start time |
| `walk left\|right [hurry] until <expr> [timeout <s>]` | hold the direction until the expression is true |
| `goto <entity> [timeout <s>]` | path-find on the rail to a node / segment / interactable / item / slot / portal / spot / prop / actor and walk there with real inputs |
| `press <button> [<button>…]` | press for one frame; buttons: `left right up down hurry hop interact companion astrolabe turn_back turn_forward journal pause back` |
| `hold <button>… for <s>` | hold buttons |
| `turn_to <hour> [timeout <s>]` | raise the astrolabe and turn until `|hour − h| < 0.03` |
| `wait <s>` | let time pass |
| `wait_until <expr> [timeout <s>]` | default timeout 30 s |
| `expect <expr>` | fail unless true now |
| `dump <name>` | write the FrameView JSON (`--dump-dir`) |
| `teleport <entity>` | debug only (rejected with `--strict`) |
| `end` | required last command: expects the chapter to be complete |

---

## 9. Dumps

### D. FrameView dump (`st_sim` `dump`, Blender previz input)
One compact JSON object per frame; every FrameView field (CORE_ARCHITECTURE §4) with short keys:
```json
{"format": 1, "frame": 812, "chapter": "sandbox", "t": 6.5, "hour": 6.5, "paused": false,
 "names_revision": 3, "names": ["cal_board", "tmp_ground", "..."],
 "static_revision": 1, "statics": [{"a": 0, "p": [x,y,z], "q": [x,y,z,w], "s": [x,y,z], "l": "close", "sh": true}],
 "dynamics": [{"id": 7, "a": 4, "p": [...], "q": [...], "s": [...], "v": true, "e": 1, "o": 1, "sh": true}],
 "puppets": [{"id": 1, "rig": 9, "v": true, "root": [...], "parts": [{"a": 2, "p": [...], "q": [...], "s": [...], "v": true, "e": 1}]}],
 "lights": [{"id": 1, "kind": "point", "p": [...], "d": [...], "c": [r,g,b], "cd": 20, "r": 8, "cone": [20, 35], "src": 0.05, "sh": true}],
 "sky": {"hour": 6.5, "sun_dir": [...], "sun_lux": 3.9, "...every SkyView field by its C++ name": 0},
 "camera": {"p": [...], "t": [...], "fov": 24.7, "focus": 16.1, "fstop": 2.8, "sensor": 64, "letterbox": 0, "clip": 0.1, "cut": false},
 "emitters": [{"id": 1, "kind": 5, "c": [...], "h": [...], "rate": 12, "life": 6, "size": 0.015, "color": [r,g,b,a], "em": 0, "vel": [...], "wind": 0.6, "burst": 0}],
 "particles": [[emitter, x, y, z, size, r, g, b, a]],
 "beams": [{"id": 1000, "a": [...], "b": [...], "w": 0.12, "c": [r,g,b], "i": 12}],
 "audio": {"music": 3, "serial": 1, "gain": 0.9, "loops": [{"id": 1, "s": 5, "bus": "ambience", "pos3d": false, "p": [...], "r": 15, "g": 0.6, "pitch": 1}], "bus": [master, music, ambience, sfx], "listener": [...]},
 "ui": {"cmds": [...]},
 "debug": ["..."]}
```
`a`, `rig`, `kind`, `music`, `s` are indices into `names`. Positions/rotations are scene space.

### P. Puppet dump (`native/build/st_puppet_dump`, M2; Blender frame strips of clips)
Plays one clip on a puppet with the real runtime and writes every frame:
`st_puppet_dump --rig stick --clip walk [--upper astrolabe_hold] [--seconds 2] [--fps 30] [--yaw 90]
[--move 2.4] [--on-twos] [--outfit glass=night] [--wind 2] [--look x,y,z] [--joints] [--data DIR] [--out FILE]`
(`--move` walks the root along its facing at that speed and syncs the clip to it). Exit 0 ok,
1 data problems (dump still written with the placeholder / rest pose), 2 usage or I/O.
```json
{"format": 1, "kind": "puppet_dump", "rig": "stick", "clip": "walk", "upper": "", "fps": 30, "on_twos": false, "yaw": 90,
 "parts": [{"name": "torso", "asset": "cal_cube", "joint": "spine"}],
 "joints": [{"name": "root", "parent": -1}, {"name": "hips", "parent": 0}],
 "frames": 60,
 "samples": [{"t": 0.0, "events": ["footstep_l"], "root": [x, y, z],
              "p": [[px, py, pz, qx, qy, qz, qw, sx, sy, sz, visible, emissive]],
              "j": [[px, py, pz, qx, qy, qz, qw, sx, sy, sz]]}]}
```
`p` has one row per entry of `parts` (same order; scene-space world transform of the part mesh,
`visible` 0/1 — hidden part-set variants stay in the list); `j` (only with `--joints`) one world
transform per entry of `joints`. `t` is seconds from the clip start; `events` are the clip events
crossed during the step that ended at `t`.

### U. UI draw-list dump (M4 rasteriser input)
```json
{"format": 1, "canvas": [1920, 1080], "cmds": [
  {"k": "rect", "x": 0, "y": 0, "w": 1920, "h": 1080, "th": 0, "c": [r, g, b, a]},
  {"k": "round_rect", "x": .., "y": .., "w": .., "h": .., "r": 12, "th": 2, "c": [...]},
  {"k": "line", "x": .., "y": .., "x2": .., "y2": .., "th": 2, "c": [...]},
  {"k": "arc", "x": cx, "y": cy, "r": 300, "a0": 200, "a1": 340, "th": 3, "c": [...]},
  {"k": "circle", "x": cx, "y": cy, "r": 20, "th": 0, "c": [...]},
  {"k": "image", "img": "glyph_kb_e", "x": .., "y": .., "w": 48, "h": 48, "ang": 0, "c": [...]},
  {"k": "text", "s": "Balonların Vadisi", "font": "title", "size": 72, "x": 960, "y": 400, "align": "center", "ls": 8, "c": [...]},
  {"k": "clip_push", "x": .., "y": .., "w": .., "h": ..}, {"k": "clip_pop"}]}
```
Colours sRGB 0..1 straight alpha; angles in degrees (0 = +x, clockwise on screen).

---

## Appendix A — the v1 chapters walked through the format

Each brief from GAME_BIBLE §6, expressed as data only. "→" means an action list. Design gaps
found during this walk are marked **[fix]** and are already in the format above.

### Sandbox (the reference implementation of this appendix)
Rail 0–60 m + an interior at x 200–210 behind a door. Lokum starts asleep (`bell` →
`lokum_wake`). Corn → perch (`needs: corn, keep: false`) → rooster schedule entry `if:
corn_placed` → trigger `state(rooster, perched) && hour_in(5.9, 7.25)` → crow → `crowed`.
Stairs branch to a terrace: taper (flammable) lit at Lokum → brazier (`needs_if: taper.lit`)
→ light/emissive bindings, `kettle` integrator → steam binding. Shadow: gnomon tip
(16, 0.6, 0.8), ground plane; with the sun path of §3.4 at 06:30 (e ≈ 13.8°, az ≈ −60°,
d ≈ (−0.841, 0.239, 0.486)) the tip's shadow falls at ≈ (18.12, 0, −0.42): target
(18.1, 0, −0.4) ± 0.3 → `place_item gear_small`. Door portal → gears (12-tooth drive at x 201,
peg_a needs the 8-tooth gear at 0.5 m, peg_b the 16-tooth at 0.6 m, 12-tooth output at 0.7 m;
ratio −1) and a three-button sequence (sun, star, moon) → `give ticket`. Send spot + tunnel
(companion-only) + companion interactable → `latch_open` → gate segment opens. Stay spot on a
plate; beam from a slit at (40, 3.5) accepting travel directions −25°..−8° (sunlight at 06:30
travels ≈ −15.8°); mirror 1 at (42, 2.93) needs line angle −32.4° (`angle0` −99.9 + 3 steps of
22.5°), mirror 2 at (43.5, 1.2) needs −6.6° (`angle0` −51.6 + 2 steps); the shutter blocker is
open while `weight(plate_zone) >= 1`; target disc at (46, 3) → `beam_done`. Balloon basket
(`needs: ticket`, `if` all done) → ride to a ledge → turn to 06:05 → finale script using every
remaining action. Solution: `solutions/sandbox.sol`.

### P — Saatli "Duran Saat" (fixed 05:17)
`time: {"mode": "fixed", "start": 5.283, "astrolabe": false}`; `start.lokum: "asleep"`,
`"lokum_flame": false`. Sky keys only around 05:17 (blue pre-dawn), windows lit by binds.
1. *Key under the pot*: item `fish` at the fountain; actor `cat` (schedule default on the right
   pot, reaction `look_at`); interactable `offer_fish` anchored `{"on": "cat"}`, `needs: fish,
   keep: false` → `actor_go cat` to a wall, `actor_play eat`, `place_item key` at the pot;
   interactable `workshop_lock` `needs: key, keep: false` → `set door_unlocked`; portal
   `open_if: door_unlocked`.
2. *Wake Lokum*: item `matches` on the desk; interactable `{"on": "lokum"}` `needs: matches,
   keep: false` → `set lokum.flame 1`, `lokum_wake`, `lokum_play stretch`. **[fix]** Lokum's
   candle needed to be data: automatic variable `lokum.flame`, `start.lokum_flame`.
3. *Under the stairs*: send spot + companion segment into the cupboard + companion
   interactable → `latch_open`; stair segment `open_if: latch_open`.
4. *Clock room*: interactable `pedestal` → script: `shot`, `pose` astrolabe onto pedestal,
   `burst`, `sound`, `journal open: map` **[fix: `journal open`]**, `complete`.
Life: cats (`look_at`), moth particles (`kind: moths`) at a lamp, laundry props with wind
bindings, snoring window (emitter loop).

### I — Kapadokya (arc 04:45–07:15, goal 06:05)
1. *Rooster*: as in the sandbox; balloonist actor schedule: default asleep in the rock house
   (`clip: snore`, emitter loop `if: !crowed`), entry `if: crowed` at the launch field with
   `transition: walk`.
2. *Burner*: send spot → low rock tunnel (companion-only) → companion interactable opens the pad
   gate. Taper lit at Lokum; burner interactable `needs: taper, needs_if: taper.lit, keep: true`
   → `tween_var envelope` to 0.33, `wait`, 0.66, `wait`, 1.0 with `burst` and `sound`;
   envelope prop `binds scale` by `envelope`.
3. *Calm*: computed `calm = between(hour, 5.83, 6.67)`; windsock `binds roll` by `calm`; sky
   `binds wind` by `calm`. Rope 1: interactable `mode: hold` → `set rope1`. Rope 2: cart prop;
   interactable `mode: hold, clip: push` → `pose cart moved`, `set cart_moved`; rope 2
   interactable `if: cart_moved`. Basket interactable `if: rope1 && rope2 && burner_lit && calm`
   → `ride`.
Set piece: ride; dozens of balloon props `binds y` by `balloon_ride.progress` with different
key curves **[fix: `<ride>.progress`]**; at the apex (`ride do_end` sets `landed`) the player
turns to 06:05: trigger `landed && hour_in(6.0, 6.17)` → `shot`, `lens dawn`, postcard,
`complete`. Life: pigeons (`scatter`), steaming tea glasses (steam emitter), potter actor
(idle clip), horse, apricot props.

### IV — Nil (arc 10:00–14:00, goal 12:00)
1. *Ferry*: boatman schedule `from 9.5 to 11.0 state awake` at the boat, `from 11.0 to 14.0
   state asleep` under the palm; computed `breeze = 1 - smooth(11, 12, hour)` drives the sail
   `binds scale_x`. Ferry interactable `if: state(boatman, awake)` → `actor_go boatman` aboard,
   `ride ferry_east`; a return ride from the far pier with `if: state(boatman, awake)`; a
   variable `ferry_side` selects the boatman's schedule entries (`if: ferry_side == 1`).
2. *Water clock*: shaduf interactable (`once: false`, clip `crank`) → `add channel 0.25`;
   integrators `channel: rate "-min(channel, 0.3)"`, `vessel: rate "min(channel, 0.3) - if(weight(hole_zone) >= 1, 0, 0.12)"`;
   stay spot over the hole (Lokum plugs it); trigger `vessel > 0.95` → `set door_open`, `pose`
   door; door prop also `binds y` by `vessel` for the counterweight motion.
3. *Light relay*: beam with `dir: sun` through a high slit (`accept` window around the noon
   direction), three mirrors (`var` each, rotated by interactables with `add … mod 8`), a
   sanctuary disc target; trigger `relay.disc` (delay 0.5) → `beam_done`. Turning time to noon
   is part of the solution because the slit only accepts the noon-ish direction.
Set piece: `light_caught` script: gold disc `emissive` bind, hall lights `binds intensity` by
`beam_done` with smoothing, dust motes burst, columns' `emissive` → `lens noon`.

### IX — Prag (arc 18:30–21:30, goal 20:00)
1. *Lamplighter*: interactable on the lamplighter actor → `give pole`. Five lamp interactables
   `needs: pole, keep: true, needs_if: "hour_in(19.6, 21.5)"` (too early → `do_missing` bubble
   with a moon icon) → `set lamp_n`; lamp lights `binds intensity` by `lamp_n`; house sign props
   `binds visible` by `lamp_n`. Tower door code: `sequence` puzzle with symbol-button
   interactables (`seq_push`); trigger `code.done` → portal opens.
2. *Marionettes*: three marionette items; three hook slots (`accepts` all three); computed
   `hooks_ok = holds(hook1, puppet_big) && holds(hook2, puppet_mid) && holds(hook3, puppet_small)`;
   shadow silhouettes are props; trigger `hooks_ok` → puppeteer `bubble`, `give rooster_fig`.
3. *Gear train*: `gears` puzzle with three loose gear items and slots on pegs; stay spot in the
   treadwheel; `speed: "if(at(wheel_spot, lokum), 0.3, 0)"`; integrator `wound: rate
   "if(train.connected, abs(train.speed), 0) * 0.2"`; slot `rooster_slot` accepts `rooster_fig`.
Set piece: trigger `wound >= 1 && holds(rooster_slot) && hour_in(19.95, 20.1)` → figures
(`pose` tweens in `parallel`), rooster `actor_play crow`, dial `emissive` → `lens blue_hour`.

### X — Japonya (arc 20:00–23:30, goal 22:00, outfit `{"hat": "cold"}`)
1. *Monkeys*: yuzu tree interactable `mode: hold, clip: push` → `pose` fruit props falling and
   floating; monkey actors `actor_go` to the fruit, `bubble`, then `place_item incense_box` at the
   pool edge.
2. *Stone lanterns*: five interactables `needs: taper, needs_if: taper.lit, keep: true` → `set
   lantern_n`; snow patch props `binds opacity` by `lantern_n` (smooth 2 s) reveal carved marks.
3. *Incense and bell*: three seal items and three slots on the incense clock; computed
   `seals_ok`; interactable `if: seals_ok`, `needs: taper, needs_if: taper.lit` → `set lit_at` to
   `t`, `set incense_lit 1`; computed `ember = if(incense_lit, clamp((t - lit_at) / 1.5, 0, 1), 0)`
   with `hold: max` (turning time forward advances the ember, turning back never undoes it);
   triggers at `ember >= 0.33/0.66/1` play tuned chimes; bell log interactable `mode: hold`,
   `if: ember >= 1`.
Set piece: script: bell sound, roof snow props `pose` slide (parallel), window emissives `binds`
by `bell_rung` (smooth), `hour_to 22.0` (moon out) → `lens evening`.

### XII — Kuzey (arc 22:30–01:30, goal 00:00 — crosses midnight)
1. *Tide*: computed `tide = wave(t - 18.3, 12.42)` (continuous `t`, so no wrap seam); causeway
   segment `open_if: "tide < 0.35"` (time-only gate: the validator knows the player can always
   reopen it by turning time); water prop `binds y` by `tide`.
2. *The lamp*: bucket lift = ride with `who: companion` started by a crank interactable
   (`mode: hold`); at the top a `who: companion` interactable lights the wick (`if: lokum.flame`)
   → `set lamp_lit`. Lens wiping: interactable on the gallery (ladder segment `who: player`; Lokum
   waits below). Shutter rhythm: one interactable with `do` → `seq_push rhythm short` and
   `do_hold` → `seq_push rhythm long`; `sequence` tokens `["long", "short", "short"]`.
3. *Lost boat*: lens angle variable rotated by an interactable (`add … mod 12`); boat actor
   schedule entry `if: lens_step == 7 && lamp_lit && rhythm.done` sails home (`transition:
   walk`, slow `speed`); trigger `state(boat, home)` → `set boat_home`.
Set piece: trigger `boat_home && hour_in(23.9, 0.1)` (wrap-aware) → sky `binds aurora` by
`boat_home` (smooth), shot, `lens midnight`.

### F — Saatli "Gündöndü" (loop, full day)
`time.mode: loop`; the astrolabe set into the clock (interactable) → clock hands props `binds
roll` by `hour * 30` and `hour * 360`; the town wakes through actor schedules (shutters `pose` by
binds on hour, simit seller schedule, children, cats `stretch` at sunrise), bunting `binds scale`
by `smooth(6, 7, hour)`; the clock tick loop emitter `if: clock_running`. Ending: trigger
`clock_running && hour_in(5.25, 5.35)` → `credits` **[fix: `credits` action]** → `complete`.

### Findings fixed in the format during this walk
`lokum.flame` + `start.lokum_flame` (Lokum's candle can start unlit); `<ride>.progress` /
`<ride>.active` (set pieces during rides); `journal open` (prologue map); `credits` (finale);
`locked()` (solution scripts wait for cutscenes); `add … mod` (stepped mirrors, lens angles);
`hold: max` on computed variables (embers that only advance); `do_hold` on press interactables
(long/short rhythm); `needs_if` reused for hour-dependent use (lamps only catch at dusk).
