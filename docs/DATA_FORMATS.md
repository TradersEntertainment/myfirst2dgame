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
  **In `loop` mode `t` itself wraps into [0, 24)** (as implemented; measured by the review): there is
  no "next day" and no built-in day counter. A `sky_forward` integrator does count across
  midnight (it is the only way to build a day count today, and turning back never lowers it). A
  day concept for the town (a `day` built-in, `t = day·24 + hour`) is a design question (review,
  2026-11-27), not part of v1.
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
| `cycle` | 24 for `hour`/`here`, else none | period of the input in hours: the curve repeats every `cycle` (a minute hand: keys over `[0, 1]`, cycle 1; an hour hand: cycle 12). Keys that span less than one cycle wrap from the last key to the first + `cycle`; keys that span EXACTLY one cycle (`[[0, 0], [1, -360]]`) are one full turn: the input is wrapped into the keys' span and the curve itself does not wrap (M1) |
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
transforms (`pos`, `yaw`/`rot`), light sockets carry `color`, `cd`, `radius`; a `flame` socket is
the default gameplay flame point of a flame prop (§5.12). Optional `tags` (ids): `open_flame`
marks a mesh that shows a visible open flame — only a flame prop may use it (validator V16). Ids
starting with `cal_` are the calibration set; `tmp_` ids are placeholders (missing entries are
allowed for `tmp_` and drawn as 0.5 m boxes; any other unknown id is a load WARNING — drawn as a
placeholder box — so a chapter can be played before its art exists; the validator lists them).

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
Both files must have the same keys (`test_loc` checks the shipped tables and every key the UI
draws). Turkish first: a key missing in the current language falls back to Turkish, then to any
other table, then shows `[key]` (logged once). Text is written in its final letter case; the only
case change the core makes is the arrival card's capitals, done with an explicit table
(`utf8_to_upper`, `st_loc.h`): in Turkish i → İ and ı → I, never with locale functions. Placeholders
are `{name}` (`{{` / `}}` are literal braces); both languages must use the same placeholders. Keys are
ids. (M4, 2026-11-27.)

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
The core sends these joints in the FrameView (`puppets[].joints`, world transforms, rig order) and
the joint names once per rig (`rigs`); see CORE_ARCHITECTURE 4.9 and §9 D. People and animals
are skinned (DIRECTION_V2 §4); rigid parts stay for mechanisms and props such as Lokum's lantern.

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
**Slots** hold one item (pegs, hooks, pedestals; the initial content is the item whose
`"at": {"slot": id}` names the slot; `slot.item` may repeat that id or be `null`, and naming an item
that its own `"at"` places elsewhere is an error): put (holding an accepted item, slot empty),
take (hands empty), swap (both). `lock_if` freezes the content. `holds(slot, item)` tests them.
**Interactables**: prompt shown when in `radius` and `if` holds (and not used up when `once`).
With `needs`, pressing while holding that item (and `needs_if` true) runs `do` and consumes the
item unless `keep`; otherwise `do_missing` runs (a gesture or a sound: no picture bubbles). `mode: hold`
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

### 5.12 The hour-light: flames, things of the place, rooms (MECHANIC; CORE_DELTA 1)

**Flames** (R1). A flame is a lit thing that can light another flame: Lokum's candle (always
there, `start.lokum_flame`), and every prop or item with a `"flame"` block. Every visible open
flame in a chapter must be a flame (V16): embers, ovens behind doors, electric lamps and windows
are ordinary props. A lit flame stores ONE hour; it never changes while it burns (R1.2).
```json
{"id": "grandpa_lantern", "asset": "sat_door_lantern", "at": [104.6, 0.0, 0.9],
 "flame": {"point": [0.0, 1.7, 0.0], "reach": 1.5, "lit": true, "hour": 18.783, "fixed": true,
           "snuff_if": "lamps_ok"}},
{"id": "gas_lamp_1", "asset": "prg_gas_lamp", "at": [131.0, 0.0, 0.8],
 "flame": {"reach": 2.5, "light_by": ["pole"], "catch_if": "between(kindle_hour, 19.5, 4.0)",
           "do_lit": [{"do": "set", "var": "lamp_1", "value": 1}],
           "do_refused": [{"do": "sound", "sound": "tun_clock_tock"},
                          {"do": "pose", "prop": "gas_lamp_1_dial", "pose": "pulse", "time": 0.6}]}},
"items": [{"id": "taper", "asset": "cmn_taper", "at": {"slot": "taper_tin"}, "carry": "hand",
           "consume": "return_home", "home_on_swap": true, "flame": {"reach": 0.8}},
          {"id": "pole", "asset": "prg_pole", "at": {"on": "lamplighter", "socket": "hand_r"}, "carry": "both",
           "home_on_swap": true, "flame": {"reach": 0.0}}]
```
| Key | Default | Meaning |
|---|---|---|
| `point` | the asset's `flame` socket, else the top centre of its bounds | the **gameplay** flame point, an offset in scene axes from the prop's position (R3.1; sockets only draw). Items: always the hand flame point (`hour_light.hand_flame_point`) |
| `reach` | `prop_reach` 1.5 (props), `hand_reach` 0.8 (items) | pool radius in metres; 0 = it carries or lights only (the pole, a balloon burner) |
| `lit`, `hour` / `from` | false | initial state: `"lit": true` with `"hour": h`, or `"from": "sky"` / `{"lens": id}` |
| `fixed` | false | never takes another hour; cannot be put out (R1.6) … |
| `snuff_if` | — | … except while this holds (Grandpa's lantern in F2: `lamps_ok`) |
| `light_by` | every flame item of the chapter, and `"lokum"` | who may meet it: flame item ids, and `"lokum"` = Lokum lights it himself when he reaches its wick (a companion interaction, repeatable) |
| `catch_if` | true | expression over **`kindle_hour`** (the hour it would take); false → it refuses: the wick spits, `do_refused` runs, it stays as it was |
| `snuff` | `"hold"` | `"hold"`: hold E 0.6 s puts it out; `"never"`: only a younger flame can change it (needs a non-empty `light_by`: V3) |
| `glass` | true | the platform tints the asset's `glass` slot with the band colour (R7.2) |
| `cd` | `light.lamp_cd` (props), `taper_cd` (items) | candela of its pool light |
| `radius` | 0.8 | meet / put-out focus: Lale within this distance along x of the flame point (*UNDER REDESIGN*) |
| `do_lit`, `do_refused`, `do_snuffed` | — | action lists: it took an hour / refused / went out |

Automatic variables per flame: `<id>.lit` (0/1; `set` 1 = kindle from the sky, 0 = put out) and
`<id>.hour` (−1 when out); for Lokum `lokum.flame`, `lokum.flame_hour`, `lokum.settled`. Every
flame also has a hidden **kindle serial** (saved) for R2.2.

**What the world does by itself** (R10; chapters never author it):
| Interaction | Input | Effect |
|---|---|---|
| **kindle Lokum** | Strike (pad X, J) or E at Lokum (within `lokum.kindle_range`) | astrolabe lowered and `lale.matches`: a match, his flame takes the SKY hour; raised: the chosen light — Gök (the sky) or an owned lens, chosen with W/S (resets to Gök on each raise). The kneel beat ≈ 1.4 s, input locked, the sky stops (MECHANIC 2.2). Works with an item in hand (it stays lit and held). Matches and lenses kindle ONLY Lokum (R2.3) |
| **flames meet** (R2) | Strike or E holding a hand flame at Lokum or at a flame prop in focus; or Lokum reaching a prop's wick when its `light_by` has `"lokum"` | one unlit → it takes the other's hour; both lit → the one kindled more recently (larger serial) gives; a fixed flame never takes; the taking prop's `catch_if` may refuse. The giving flame blooms |
| **put out** | the Cap (pad LB, K, F) held 0.6 s within 1.2 m of Lokum or a lit flame prop, or keyboard E held 0.6 s; a Cap tap (or a hold) with no lit flame in focus pinches the held taper / pole. The Strike never puts out | obeys `snuff` / `fixed` / `snuff_if`; `do_snuffed` |
| **a hand flame goes out** | it leaves Lale's hand (put back, swapped, consumed) | R1.5 |

**Inputs as implemented (integrator, 2026-11-27; MECHANIC R10 as marked [action] and ACTION.md 2.2
are binding).** The fire acts (kindle, meet) are **Strike** (pad X, keyboard J / left mouse) and act
**on press**; the Strike never puts anything out. Keyboard **E** (Interact) keeps the old table: hands
first, and with no hand target in focus a tap is the fire act and a 0.6 s hold puts out (tap and hold
told apart on release). **Cap** (pad LB while the astrolabe is lowered, K, F, right mouse): a tap
pinches the held taper when no lit flame is in focus (K3); held 0.6 s standing within 1.2 m of a lit
lamp or Lokum it puts that flame out (with nothing lit in focus the hold pinches the hand flame). The
hand interactions (pick up, put back, use an interactable, a slot) are **Hands** (pad B) and keyboard
E. So on the pad X never picks anything up and B never kindles. The book (Journal) is N / View. Menus
confirm with E or pad A (`menu_confirm`: Interact or Jump), go back with Esc / Backspace / pad B (the
shell sends Back for pad B in addition to Hands). Jump (pad A / Space, the rail body's cosmetic hop)
and Strike-held are polled and read by the action layer (M3b). **R3.1 [action]:** a hand flame's
pool counts only while Lale is grounded (the rail body is airborne during its hop). Kindling, meeting and putting out need her standing (A13: grounded, slower than
0.5 m/s); raising the astrolabe while moving brakes her first. Lokum in Lale's pack can be kindled
(he is on her back). **Focus:** Lokum is a fire target within `kindle_range` (3D, root to root); a
flame prop when `|x(hand) − x(wick)| ≤ flame.radius` and the wick is at most 2.6 m above her feet; the
nearer of the two along x (from her hand) wins - except that **a Lokum riding in the pack**
(distance 0, always "nearest") yields to a wick her hand flame may meet, so a lamp on a player-only
way (a ladder, where he never hops off) can be met. A prop is a meet target only while she holds a hand
flame named in its `light_by`, else a put-out target while it burns. **Prompts:** the kindle prompt
(Strike glyph; Cap glyph for put out) shows whenever a fire focus exists, beside the hands / Up /
companion prompt if there is one (different buttons since ACTION 2.2). The 2.6 m height cap holds
for every item today (a per-item vertical reach for the pole is a design question, F1 of Part 3). **Lokum at a wick:** settled
(sent and arrived, staying, riding) with his flame point within 1.0 m of a `light_by: "lokum"` wick,
R2 applies once per change of either flame (repeatable with a different hour).

**Things of the place** (R6). Only objects authored `"of_place": true` follow a local hour: props,
lights, particle emitters, sound emitters and actors (with `"anchor"`). Each is tested at ONE
point, its **anchor** (R3.4): `"hour_anchor": [x, y, z]` (absolute, fixed for the chapter),
default the base placement; actors: `"anchor"` = their home spot, people at chest height — never
where they walk. `"lale_shade": true` lets Lale's body (a 0.45 × 1.25 m box on her position,
tested in the screen plane x/y) block hour-light for that object, except the flame in her own
hand; such objects may never be read by progress (V10).
```json
{"id": "shop_clock_minute", "asset": "sat_clock_hand_m", "at": {"on": "shop_clock", "socket": "hub"},
 "of_place": true, "hour_anchor": [105.2, 2.5, 1.0],
 "binds": [{"param": "roll", "by": "here", "keys": [[0, 0], [1, -360]], "cycle": 1, "interp": "linear",
            "smooth": 0, "blink": 0.15}]},
{"id": "cat", "rig": "cmn_cat", "at": [108.4, 0.4, 0.6], "of_place": true, "clock": "here",
 "anchor": [108.4, 0.75, 0.6],
 "schedule": [{"from": 15.5, "to": 19.5, "at": [99.5, 0.0, 2.0], "state": "supper", "transition": "walk", "idle": ["eat", "sit"]},
              {"from": 19.5, "to": 15.5, "at": [108.4, 0.4, 0.6], "state": "on_pot", "idle": ["sleep"]}]}
```
Never touched by any hour: the sky and everything in `SkyView`, the tide, the sea, global wind
and ambience, Lale, Lokum, items, slots, latches, the astrolabe, the sun direction of shadow and
beam puzzles, lens catching (R6.1, R6.2). **A pool only adds light** (R6.4): an hour table should
change states and emissives, never darken.

**Which hour an object lives by** — exactly what `Core/st_hourlight` computes:
1. The candidates are the lit flames with a reach > 0 (Lokum: 1.2 m walking, 3.0 m settled,
   animated; on a hint walk 0) whose flame point is within reach of the anchor (≤ reach), in the
   same room (outdoors = one room), and — for a `lale_shade` object — not behind Lale. In XII the
   lighthouse beam is a candidate where the anchor lies within `half_width + spread · d` of a
   drawn segment, measured in the x/z plane (R9.1).
2. The flame that owned the anchor last time stays a candidate up to reach + `exit_margin` (R3.5).
3. A non-quiet pool beats a quiet one; then a point pool beats the beam; then the nearest; exact
   ties: authored order (Lokum, the hand flame, props in file order, beams). The owner keeps the
   anchor unless another candidate of the same class is more than `switch_margin` nearer (R5.2).
4. No candidate: the sky hour. Otherwise the owner's hour — the **local hour** (R5.3). Hours
   never mix.
5. Results are recomputed every 4th step and at once after any kindle, meet, put-out, settle or
   room change. On load and checkpoint the memory is cleared and resolved fresh (K2).

What a local hour drives: `by: "here"` bindings (§1.3), `clock: "here"` schedules (§5.5),
`local_hour()` / `hour_at()` / `in_sky()` / `lit_by()` in expressions (§R.1), counters
`per: "sky_forward"` (§5.7). Results must **latch** through triggers (R6.8, V2) and rail gates that
read a local hour are tested on entry only (R6.9, V11).

**What a pool looks and sounds like** (R7, MECHANIC §4) — the core decides, the data tunes:
motes in the band's colour and drift (non-quiet pools only), a pool light, the band's hour voice,
the glass tint of the flame. A chapter may add a place voice to a band:
`"hour_light": {"voices": [{"band": "evening", "sound": "x_temple_chime", "gain": 0.5}]}`.

**Lenses** (R8) live in `game.json`; owning one is progress (`has_lens`). With the astrolabe
raised W/S chooses Gök or an owned lens; E at Lokum kindles him with that lens's hour.

### 5.13 The notebook (DIRECTION_V2 §3) — the only words of the game
```json
"notebook": {"open": "p_open",
  "pages": [{"id": "p_open", "hand": "grandpa", "sketch": "sketch_sat_lantern",
             "lines": [{"text": "nb_sat_1", "voice": "vo_sat_1", "at": 0.8, "ink": 2.0},
                       {"text": "nb_sat_2", "voice": "vo_sat_2", "at": 5.6, "ink": 2.2}],
             "hold": 3.0, "close": "input", "duck": 0.5},
            {"id": "p_close", "hand": "lale", "lines": [{"text": "nb_sat_end", "voice": "vo_sat_end_lale", "at": 0.6}],
             "close": "auto", "hold": 2.5}]}
```
A page opens after the arrival title card (`open`) or with the action `{"do": "notebook", "page":
"p_close"}` (it blocks its list until the page closes, unless `async`). Its `lines` appear one
after another at `at` seconds, written in handwriting over `ink` seconds (font `hand`); each
line's voice-over starts with it: the sound `<voice>_<voice_language>`, falling back to
`<voice>_tr` (Turkish first); a missing sound keeps the timing silently. The handwriting is in the
VOICE language (what is heard is what is written); when that differs from the text language
(`Settings.language`) and subtitles are on, the line appears as a quiet subtitle in the text
language under the page. `hand`: `grandpa` (his pages) or `lale` (her closing line). `hold`:
seconds after the last line before the page may close; `close`: `input` (Interact closes it)
or `auto`. `duck`: music and ambience gain while it is open. Text keys live in `loc/*.json`;
voices in `audio.json` (category `voice`). People in the world are never subtitled.
UI side (M4, `st_ui.h`): Game hands `UiInput::notebook` EVERY line of the open page (ink 0 for the
ones not yet written) so the page is laid out once and nothing moves as lines appear; ink comes from
`notebook_line_ink(page_t, at, ink)`, the subtitle's fade from `notebook_subtitle_alpha`, whether
there is one from `notebook_needs_subtitle(settings)`, the voice id from `notebook_voice_sound`.
Grandfather's lines are set in font `hand`, Lale's in `hand_lale`; a line may instead name a
hand-lettered image (ART_DIRECTION 10), drawn only when the platform has it. The page's ledger
heading (`Yer · Saat · Kim`, NOTEBOOK.md) and sketch image are optional.

---

## R. Rules reference (the two pages)

### R.1 Expressions
Grammar: numbers (`3`, `0.5`, `.5`, `1e-3`), `true`/`false`, names (`calm`, `relay.disc`,
`taper.lit`), calls `f(a, b)`, parentheses; operators low→high: `||`/`or`, `&&`/`and`,
comparisons `< <= > >= == !=` (not chainable), `+ -`, `* / %`, unary `- ! not`. All values are
numbers; comparisons and logic give 0/1; non-zero is true; `x / 0` and `x % 0` give 0. Every name
must exist; errors point at the offending character.

**Built-ins**: `hour` [0,24) the SKY hour · `t` continuous hours · `sun_elev`, `moon_elev`
(degrees) · `sun_x`, `sun_y` (unit 2D direction toward the sun in the x/y plane) · `pi` ·
**`here`** the owner's local hour (only inside `binds` and in schedules / `if`s of an `of_place`
owner) · **`kindle_hour`** the hour a flame is about to take (only inside `catch_if`).

**Automatic variables**: `lokum.flame` (writable: 1 = kindle from the sky, 0 = put out) ·
`lokum.flame_hour` (−1 when out) · `lokum.settled` · `lale.matches` (writable) · `<flame>.lit`
(writable like `lokum.flame`) · `<flame>.hour` · `<ride>.progress`, `<ride>.active` · puzzle
outputs (§R.4; beams: `<beam>.<target>`).

**Functions** (entity arguments are bare ids; `who` defaults to `lale` and may be `lokum` or an
actor / item; `e` = an `of_place` object; `f` = a flame: `lokum`, a flame prop or flame item):

| Function | Value |
|---|---|
| `between(x, a, b)` | 1 if a ≤ x ≤ b (inclusive); if a > b the interval wraps (`between(hour, 22.5, 1.5)`) |
| `hour_in(a, b)` | `between(hour, a, b)` on the 24 h circle (b − a ≥ 24 = all day) |
| `clamp`, `min`, `max`, `abs`, `floor`, `ceil`, `round`, `frac`, `sign`, `mod` (sign of b), `sin`, `cos` (radians), `lerp`, `smooth` (smoothstep), `step(edge, x)`, `wave(x, period)` (0.5 − 0.5 cos 2πx/period), `if(c, a, b)` | arithmetic |
| `holding(item)` / `holding()` | Lale holds that item / anything |
| `holds(slot, item)` / `holds(slot)` | the slot contains that item / anything |
| `at(place [, who])` | who is at a node (±0.5 m), spot, interactable, slot, prop, actor (their radius, default 0.75 m) or inside a zone |
| `in_zone(zone [, who])`, `weight(zone)`, `on(segment [, who])` | inside the box · summed weight (Lale 1, Lokum 1, items and actors by `weight`) · on that segment |
| `dist(a [, b])`, `pos_x(e)`, `pos_y(e)` | metres between entities (b = Lale) · world position |
| `state(entity, name)` | actor → schedule `state` / `scripted` / `hidden`; prop → pose; item → `hidden world held slot used`; `lokum` → `follow pack sent at_goal stay asleep ride scripted hint_walk absent`; `lale` → `walk astrolabe interact hold portal ride scripted kneel` |
| `done(e)`, `count(e)` | trigger fired / interactable used / script finished / ride completed; how many times |
| `has_lens(id)`, `lens_hour(id)` | the lens is owned · its hour (game.json) |
| `locked()` | player input is locked (a cutscene, the kneel beat, a notebook page) |
| **`local_hour(e)`** | the hour e lives by (R5.3) |
| **`hour_at(e, a, b)`** | `local_hour(e)` in the **half-open** window `[a, b)` on the 24 h circle (wraps when a > b) — written on band edges it agrees with the glass colour (V15) |
| **`in_sky(e)`** | no flame's light reaches e (it lives by the sky) |
| **`lit_by(e, f)`** | e's hour comes from flame f (or from beam puzzle f) |
| **`lit(f)`, `flame_hour(f)`, `kept(f)`** | burns · its hour (−1 out) · burns and is not quiet |
| **`band(h)`** | the band of an hour: 0 night, 1 before dawn, 2 dawn, 3 day, 4 sunset, 5 blue, 6 evening |

### R.2 Actions
An action list is a JSON array of `{"do": "<verb>", ...}` run in order. **Timed** actions (⏱)
block the list until they finish unless `"async": true`. `at` is an anchor (§1.1), `time`
seconds, `ease` an easing name (`linear`, `in_/out_/in_out_` × `quad cubic quart sine expo back`,
`out_bounce`, `smooth`, `step`; default `in_out_sine`).

| Verb | Fields | |
|---|---|---|
| `wait` · `wait_until` | `time` · `if` | ⏱ |
| `parallel` | `lists: [[...], [...]]` | ⏱ until every list finished |
| `run` / `stop` | `script` | ⏱ run / stop a named script |
| `set` / `add` | `var`, `value` (expr); `add`: optional `mod` | a flame variable → kindle-from-sky / put out |
| `reset` | `var`, optional `value` (default its initial) | only non-latch values (V1): retries |
| `tween_var` | `var`, `to`, `time`, `ease` | ⏱ |
| `give` / `take` / `place_item` | `item` (+ `at` / `{"slot"}`) | into her hands (held one dropped) · gone for good (or home, `consume`) · appears there |
| `seq_push` / `seq_reset` | `puzzle`, `token` | sequence input |
| `pose` · `show` / `hide` | `prop`, `pose`, `time`, `ease` · `target` | ⏱ tween a prop · props, lights, emitters |
| `actor_go` / `actor_play` / `actor_face` / `actor_show` / `actor_hide` / `actor_resume` | `actor` + `at`, `speed` / `clip`, `loop` / `target` or `yaw` / `time` | ⏱ go, play (unless loop), show, hide; resume = back to the schedule |
| `bubble` | `who`, `icons`, `time` | kept as a mechanism; nothing is designed around it |
| `lokum_come` / `lokum_stay` / `lokum_go` / `lokum_sleep` / `lokum_wake` / `lokum_play` | `at` / `clip` | ⏱ `go` |
| `lale_play` / `lale_face` / `lale_go` | `clip` / `dir` or `target` / `at` | ⏱ play, go |
| `kindle` | `target` (flame), `from`: `"sky"` \| `{"lens": id}` \| a flame id \| `{"hour": h}` | scripts and tests; obeys `fixed` and `catch_if` |
| `snuff` | `target` (flame) | puts it out (scripts may put out a fixed flame) |
| `flame_reach` | `target`, `to` (m), `time`, `ease` | ⏱ the pool grows / shrinks (F's shutters: `to` 0) |
| `time_unlock` | `mode`: `"loop"` \| `"arc"` (+ `arc`) | F2: the astrolabe now turns the sky |
| `notebook` | `page` | ⏱ show a notebook page (§5.13) |
| `sound` · `music` | `sound`, `at`, `gain`, `pitch` · `state` | one-shot · music state |
| `shot` / `shot_end` · `fade` | `shot`, `time` · `to`, `time`, `color` | ⏱ |
| `lock_input` / `unlock_input` · `teleport` | · `at`, `who` | cutscene control · camera cuts |
| `ride` · `title` · `caption` · `burst` | `ride` · — · `text`, `time` · `emitter`, `count` | ⏱ ride; `caption` is for tests only (no words in the game but the notebook) |
| `checkpoint` | `id` | waits for other lists, then saves (it waits while another list — not one that waits on it — runs a world task, a tween or a parallel block; after 10 s it saves anyway and logs it) |
| `hint` / `hint_clear` | `target` | override Lokum's hint target |
| `lens` · `journal` | `lens` · `sketch` / `postcard` / `open` | grant a lens · journal |
| `hour_to` · `credits` · `complete` | `to`, `time`, `ease` · — · — | ⏱ move the sky (counts as forward sky) · ⏱ · chapter done |

### R.3 Patterns
- *Latch every result* into a plain variable with a trigger (`"when": "relay.disc", "do": [{"do":
  "set", "var": "beam_done", "value": 1}]`). Later logic reads the latch (K1, V1, V2).
- *Hour logic* on the sky: `hour_in(a, b)`, computed variables, keyed bindings — never
  `hour == x`. On a local hour: `hour_at(e, a, b)` with windows on band edges (V15).
- *Companion work*: a `send` spot + a companion-only segment + a `who: companion` interactable.
- *Weight*: a `stay` spot + `weight(zone)`.
- *An hour at a place*: a paw mark (`stay` spot) whose settled 3 m pool covers the anchor; a lamp
  (flame prop) lit by a taper; Lokum walking (1.2 m); the hand flame (0.8 m).
- *Something that may be done with full hands or not*: two interactables at one spot with
  exclusive `if`s (`!holding()` / `holding()`).

### R.4 Puzzle evaluators
**shadow** — `{"id", "kind": "shadow", "gnomon", "plane": {"point", "normal"}, "target",
"tolerance", "light": "sun" | "moon" | light_id}` → `<id>.x .y .z .dist .on`.

**beam** — `{"id", "kind": "beam", "plane": "xy" | "xz", "plane_z" | "plane_y", "source": {"pos",
"dir": "sun" | degrees, "dir_var", "step", "accept", "if"}, "mirrors": [...], "blockers": [...],
"targets": [{"id", "pos", "radius"}], "max_bounces", "max_length", "color": colour | "band",
"width", "intensity", "hour": {"from": flame_prop, "half_width", "spread"}}`. In the upright plane
(`xy`, default) positions are (x, y), angles 0 = +x, 90 = up. In the horizontal plane (`xz`: XII's
sweep over the sea) positions are (x, z) at height `plane_y`, angles 0 = +x, 90 = +z (away from the
camera). Direction = `dir + step · dir_var`. With `"dir": "sun"` the ray travels along sunlight
inside `accept`. Mirrors reflect; blockers stop while their `if` holds; the first target hit ends
it. With `"hour"` the beam carries that flame's hour while it burns (R9): each drawn segment —
the one hitting a target extended to the target's far edge — is a band of half width
`half_width + spread · d` (d = path length) for the hour field (a point pool beats it, R9.2), and
a target counts as lit exactly when hit. An `"hour"` payload needs `"plane": "xz"` (the band is
measured in the x/z plane). Outputs `<id>.<target>` (1 for the target hit), `<id>.<mirror>` (1 when the
beam touched it), `<id>.bounces` (reflections), `<id>.lit` (the source emits: its `if` holds and, for
sunlight, the sun is up and inside `accept`; an aimed direction is compared after wrapping to
(−180, 180]). Mirrors are two-sided unless `"two_sided": false`: then the side the mirror's normal
(its direction a→b turned +90°) points to reflects and the back blocks. After `max_bounces`
reflections the next mirror stops the beam.

**sequence** — `{"id", "kind": "sequence", "tokens", "reset_on_wrong"}` → `.progress .done .errors`. A wrong token
counts an error and (with `reset_on_wrong`) restarts the progress — at 1 when the wrong token is the
first token. `.done` is a latch: once solved, pushes and `seq_reset` change nothing (K1).

**gears** — `{"id", "kind": "gears", "plane_z", "module", "tolerance", "speed", "pegs", "gears",
"drive", "output"}` → `.connected .ratio .speed .<peg>.angle .<peg>.teeth`. A peg is either a slot or a
fixed gear with `teeth`. Two mounted gears mesh when their distance is `(t1 + t2) · module / 2` within
`tolerance`; a loop of meshing gears that cannot turn consistently (three in a triangle) jams: nothing
turns and `.connected` is 0. The drive turns at `speed` turns per second whenever nothing jams, and
every gear it reaches turns with it (`.angle`, degrees); `.ratio` is output / drive (negative = the
other way round).

---

## 6. Validator (st_validate + st_sim)

### 6.1 Structure (unchanged)
Errors (the chapter does not load): JSON / shape errors; unknown or duplicate ids; unresolved
references; expression compile errors (including `here` / `kindle_hour` outside their contexts);
computed-variable cycles; actions writing non-plain variables (flame variables excepted); portals not paired; ride paths not consecutive; an invalid `time` arc; a needed item
with no source; nodes unreachable with all gates open; no reachable `complete`. Warnings: unknown
asset / sound ids (`tmp_` allowed); `between(hour, …)` bounds outside 0..24; a state gate that can
close again separating needed things ("possible strand"); a consumed item needed twice;
`needs` without `do_missing`; an `of_place` owner that changes at no producible hour, or one a
lens can reach without keys for the whole circle (CORE_DELTA 1.4).
**References (R1–R3, warnings while placeholders are allowed; `check_chapter_references`, run by
`st_sim --validate` and `st_validate_data`):** R1 every rig (the player's, the companion's, every
actor's) can be read; R2 every clip named by `actor_play` / `lale_play` / `lokum_play`, a schedule
entry's `clip` and `idle`, an actor's `idle`, a reaction's `clip`, an interactable's `clip` and a
ride's `lale_clip` / `lokum_clip` exists in that rig's clip set (a missing clip falls back to `idle`
at runtime); R3 `meta.title`, `meta.place`, captions and notebook lines exist in `loc/tr.json`.
`st_sim --validate` prints the loader's warnings, the validator's and the references', and counts
all three.

### 6.2 Hour-light obligations (CORE_DELTA 5; a hard gate before any v2 chapter is data)
Definitions used by the checks. **Stand set S** — where Lale can stand: today every point of
every segment she may use, sampled every 0.25 m, split by gate class; *it is an input supplied by
the movement model and will be recomputed by ACTION.md's physics (UNDER REDESIGN)*. **Producible
hours H** of a chapter: the arc sampled every 5 min ∪ the hours of lenses caught in EARLIER
chapters (game.json order) ∪ the hours of fixed flames. **Deliveries** of an anchor: the sky; a
paw mark whose settled pool (root + 0.55 m, 3.0 m) covers it; a lightable flame prop's pool; a
point of S where the hand flame point (R3.1 offsets) is within 0.8 m; same room. **Progress** =
everything read by gates, by the `if` of progress interactables and by `complete` chains.

| # | Proves | How |
|---|---|---|
| V1 | latches only move forward (K1) | vars read by progress are latches; no action lowers one; `reset` / retry scripts touch only non-latches |
| V2 | local-hour results latch | triggers whose `when` reads `local_hour`/`hour_at`/`in_sky`/`lit_by`/`here` (directly or through computed vars) or a `clock: here` state have `rearm: false` and write a latch, unless `cosmetic` |
| V3 | every player flame can be put out or rekindled (K3) | per carrier: Lokum (E / hold-E; `lale.matches` reachable), lamps (`snuff: hold` or a lighter in `light_by`), taper and pole (pinch): its interaction is reachable in S from every place reachable after it can first be lit |
| V4 | fixed flames never block | no progress anchor within a fixed flame's reach + 0.3 m unless the fixed hour satisfies it |
| V5 | Lokum is recallable and rekindlable | nothing disables *come*; a matchbox is owned (`lale.matches` or a source that sets it) |
| V6 | witness hours exist | per progress hour condition: a witness hour in H per conjunct |
| V7 | witness placements exist | per progress anchor: a delivery (definitions above) with the witness hour |
| V8 | conjunctions are separable | two anchors needing different hours have deliveries that do not cover both |
| V9 | lens order | witnesses use only lenses caught earlier |
| V10 | toys never decide | `lale_shade` objects absent from progress |
| V11 | the rail is kind | hour gates are entry-tested `open_if` only (*the stand set's gates under ACTION.md*); **error:** a segment Lale may walk (`who` player or both) whose `open_if` reads an hour (sky or local) — R6.2 as marked: no hour changes collision; portals keep entry-tested hour gates; a constant `open_if` is not a gate |
| V12 | rooms are sane | rooms do not overlap; no portal joins two places of one room |
| V13 | budget | ≤ 24 lit flames, ≤ 400 anchors, ≤ 6 rooms; per camera zone ≤ 12 local lights, ≤ 3 shadowed |
| V14 | canonical reset per puzzle (K4) | a small search per puzzle: state = (band or out for each relevant flame, Lokum's place among its paw marks / following / pack, the held item, the puzzle's latches); actions = kindle (sky by band reachable on the arc, owned lenses), meet with R2.2's serial order, put out by each carrier's rights, send / call, pick up / put back, turn the sky by band; anchor coverage from V7's table. Every witness configuration is reachable from every reachable state; < 10⁴ states per puzzle |
| V15 | the glass tells the truth | for every progress window W and band B: the producible hours in B are all inside W or all outside |
| V16 | the rule is never visibly false | every mesh tagged `open_flame` belongs to a flame prop |
| V17 | beams hit | every progress beam target is hit at some reachable wheel step, and every progress band anchor lies in the band then |
| V18 | no edge jitter | progress and teaching anchors are not within 0.2 m of any reach (+ margin) edge of a delivery |

Messages start with the code (`"V7: ..."`). Each check has a positive and a negative test file
(`native/tests/fixtures/validate/vNN_{pass,fail}.json`, written by `native/tools/gen_validate_fixtures.py`).
Run it all with `pipeline/validate_data.py` (the schemas, then `native/build/st_validate_data`: the
core's loader and validator over every chapter).

**How the checks read the data (M1, `Core/st_validate.cpp`).**
- *Progress* is found by a fixpoint: a list is a progress list when it contains `complete`, writes a
  progress variable, or gives / places a needed item; the condition that starts it (trigger `when`,
  interactable `if` / `needs_if`, slot `if`) and every gate `open_if` are progress conditions; the
  variables they read (through computed ones) are progress variables. Puzzle outputs are results: the
  trigger that latches `relay.disc` is progress, the mirror steps are not.
- *Hour conditions* are `hour_at(e, a, b)` with constant bounds (`!hour_at` = the complement),
  `in_sky(e)` and `lit_by(e, f)` inside progress conditions (also through computed variables).
- *Producible hours H*: the arc every 5 minutes (a fixed chapter: its start hour; a loop: the day), the
  lenses of EARLIER chapters in game.json order and lenses granted by a `lens` action in this chapter
  (none without the astrolabe), fixed and initial flame hours. Lokum can carry the sky's, the lenses'
  and the initial hours, and fixed hours when a hand flame exists to fetch them.
- *Deliveries* per anchor: the sky (arc hours); every paw mark (`send` or `stay` spot goal + `settled_y`,
  reach `settled_reach`); every flame prop whose pool reaches it (its `catch_if` evaluated per hour;
  a fixed one only its hour); the hand flame at the stand point (both facings) whose flame point is
  nearest, if within the item's reach; same room only.
- V3 uses the stand set's `region_kept` (re-closable state gates closed): a lamp must be reachable in
  the start's kept region. V11 reads "hour gates" as: every time-only `open_if` opens at some hour of
  the arc, and no interactable or spot is available only under a local hour (latch it first, R6.9).
- **Known gap (review, 2026-11-27), pending the director's P2 decision:** V2 / V11 trace local-hour
  reads through computed variables, `local_hour` / `hour_at` / `here` and `state()` of a `clock:
  here` actor, but NOT through an integrator's `rate` nor through positional queries (`in_zone`,
  `at`, `dist`, `pos_x/y`) of a `clock: here` actor, whose position is a function of its local hour.
  Such chapters validate today (the IV2 shaduf is written with an integrator on purpose). Whether
  they are allowed (an availability gate is not a progress result) or traced is decided together
  with P2 below; until then do not rely on either reading.
- V14 is the abstract search of CORE_DELTA 5 per progress condition: state = band or out of Lokum, of
  up to three lamps that reach its anchors and of the hand flame, Lokum's place (following or one of up
  to six paw marks that reach them), the sky's band; actions = kindle Lokum (sky bands, owned lenses,
  fetched fixed hours), meet (any lit flame can be made the younger by rekindling it, so either may
  give), put out (hold / pinch; `snuff: never` lamps cannot), send / call, turn the sky to any band of
  the arc; the local band follows R5 (non-quiet beats quiet — "quiet" read as "the sky's band" — then
  the nearest). More than 10⁴ states is reported as a WARNING ("not proven"), never silently passed.
- V18 covers progress anchors and teaching anchors (hint targets): within 0.2 m inside the reach or
  within 0.2 m of reach + `exit_margin`, and within 0.2 m OUTSIDE a paw mark's settled reach.
- V13 per camera zone counts the authored lights placed inside the zone's x range, the flame props
  there and Lokum's pool light (≤ 12), and the authored shadowed lights (≤ `light.max_shadowed`).
- *The stand set* (`st::StandSet`): points where Lale's root can be, each with a region under "every
  gate open" and under "re-closable gates closed". Today `rail_stand_set()` samples every segment she
  may walk every 0.25 m (portals and rides join their ends); a platforming movement model (ACTION.md)
  supplies its own and calls `validate_chapter(chapter, catalog, stand)`.

### 6.3 Dynamic proof (st_sim)
| # | Proves | How |
|---|---|---|
| D1 | completable | `st_sim --solve`: one witness per ★ puzzle and the ending |
| D2 | robust | `--soak N [--recover]`: random input incl. raise / select / kindle / meet / put-out / send tokens: no crash, no NaN, no needed item behind a closed state gate; the named trap seeds (CORE_DELTA 1.12) followed by the `.sol` complete |
| D3 | second answers stay right | `solutions/<id>_alt.sol` per listed second answer |
| D4 | recovery | one `.sol` per ★ puzzle from a canonical checkpoint after a scripted wrong setup |
| D5 | save / load | byte-equal dumps across a save and load mid-puzzle |

*Once Lale can jump (ACTION.md) these need rework:* the stand set S and everything defined on it
(V3, V7, V8, V14, V18), V11 (gates vs collision), the soak's random tokens (D2), and `goto` in
scripts (§8).

---

## 7. Save file (`Saved/SunturnSave.json`, written by the platform, made by the core)
```json
{"format": 1,
 "settings": {"language": "tr", "voice_language": "tr", "subtitles": true, "quality": 3,
              "volume": {"master": 1, "music": 0.8, "sfx": 1, "ambience": 0.9, "voice": 1}, "on_twos": false},
 "progress": {"completed": ["prologue", "kapadokya"], "lenses": ["dawn"], "postcards": ["kapadokya"],
              "sketches": ["kap_burner"]},
 "current": {"chapter": "nil", "checkpoint": "cp_ferry",
             "snapshot": {"t": 10.4, "vars": {"ferry_side": 1}, "fired": {"crow": 1}, "used": {"perch_use": 1},
                          "scripts_done": ["intro"], "lale": {"seg": "s_pier", "s": 3.1, "facing": 1, "holding": "taper"},
                          "lokum": {"mode": "follow", "seg": "s_pier", "s": 1.9, "flame": {"hour": 18.783, "serial": 412}},
                          "flames": {"grandpa_lantern": {"hour": 18.783, "serial": 0, "reach": 1.5}, "lamp_70": null},
                          "items": {"taper": {"where": "held", "flame": {"hour": 18.783, "serial": 410}}},
                          "slots": {"peg_a": "gear_small"}, "poses": {"gate": "open"},
                          "actors": {"boatman": {"mode": "schedule"}}}}}
```
Per flame: hour, serial, current reach (scripts change it); `null` = out. Also read and written
(M4, `ChapterSnapshot` in `st_save.h`): top-level `"language_chosen"` (the first-run choice was made),
`progress.crossed` (chapters whose Söz Lale crossed through), `lale.pos` `[x, y, z]` (a free position
for the action layer, optional), `lokum.spot` (the paw mark he was sent to), an item written as a bare
string (`"taper": "held"`), a slot as `null` when empty. Hours are wrapped into [0, 24), serials are
integers ≥ 0 (below 2^53), out-of-range settings are clamped; a damaged file keeps the `settings`
object if it can still be cut out and parsed; a file of a newer format keeps only its settings. Never saved: the
hysteresis memory, actor dwell, binding smoothing, the rim selection, a hint walk, an open
notebook page — on load and checkpoint they are cleared and resolved fresh (K2). Unknown fields
are ignored; a damaged file is reported and replaced (settings kept if readable). Snapshot keys
are ids. (`"lokum": {"flame": true}` of format 1 files is read as a flame struck at the snapshot's
hour.)

---

## 8. Solution scripts (`solutions/<id>.sol`)

Line based, `#` comments. Commands run in order; each waits until done or fails the run with the
line number. Inputs are synthesised exactly like a player's.

| Command | Meaning |
|---|---|
| `chapter <id>` · `seed <n>` · `hour <h>` | required first · rng seed · override the start time |
| `walk left\|right [hurry] until <expr> [timeout <s>]` | hold the direction until the expression is true (*UNDER REDESIGN*) |
| `goto <entity> [timeout <s>]` | path-find to a node / segment / interactable / item / slot / portal / spot / prop / actor and walk there with real inputs (*UNDER REDESIGN*) |
| `press <button>…` · `hold <button>… for <s>` | buttons: `left right up down hurry hop interact companion astrolabe turn_back turn_forward journal pause back jump strike cap hands` |
| `turn_to <hour> [timeout <s>]` | raise the astrolabe and turn until `|hour − h| < 0.03` (lowered afterwards) |
| **`select sky\|<lens>`** | raise the astrolabe and choose the kindling light (W/S); stays raised |
| **`kindle sky\|<lens> [timeout <s>]`** | walk to within kindle range of Lokum, (`sky` without the astrolabe = a match; else raise, select), Strike at Lokum, wait until the kneel beat ended |
| **`meet <flame> [timeout <s>]`** | walk to `lokum` or a flame prop and press Strike with the hand flame held (R2) |
| **`put_out <flame> [timeout <s>]`** | walk until the flame is in focus within 1.1 m, hold the Cap 0.75 s; `put_out taper` (the held item) pinches it |
| `wait <s>` · `wait_until <expr> [timeout <s>]` · `expect <expr>` | let time pass · default timeout 30 s · fail unless true now |
| `dump <name>` · `teleport <entity>` · `end` | FrameView JSON (`--dump-dir`) · debug only (rejected with `--strict`) · required last: the chapter is complete |

**As implemented (M3; runner `native/sim/st_sol.h`, shared by `st_sim` and the unit tests).** One
update of 1/60 s per frame. Buttons also `jump strike cap hands`. `press` first waits (≤ 3 s) for a
door fade or an interaction clip to end, unless a notebook page is open (the press closes it), then
sends one frame with the edge and waits for the short interaction lock - **not** for a timed
action list the press started (a pose with a time, a wait): test its result with `wait_until`,
not `expect`. `turn_to` finishes within
0.004 h with the dial at rest (or when a cutscene takes the sky over on the way). `kindle sky` uses a
match when no hand flame is held, else the astrolabe's Gök; `kindle`, `meet` and `put_out` walk until
the target is the fire focus (see §5.12, inputs); `kindle` and `meet` press **Strike**, `put_out` holds
the **Cap** (and walks on until the focus is within 1.1 m); `put_out <held item>` pinches where
she stands (send Lokum away first if he is within reach: he is the nearer fire target). `end` waits
up to 180 s for the chapter to complete. Expressions may use `state(lokum | lale | <item>, word)` for
every mode word (`load_chapter_json` interns those words in every chapter).

**Soak** (`st_sim --soak <seconds> [--seed n] [--recover]`): random tokens (walk, hurry, hop,
interact, hold-interact, companion, raise + turn, select + strike, strike, hold strike) with the
invariants checked every frame (finite time in [0, 24), finite positions, camera, pools, motes,
dynamics; ≤ 256 motes). `--recover`: the soaked save keeps its progress and settings, the chapter
restarts from its beginning and the `.sol` must reach `end` (the replay of the solution from the soaked
state itself was cut, MECHANIC 11.16). Named trap seeds (CORE_DELTA 1.12) live in
`solutions/<id>.traps`: blocks headed `# trap <name>`, each a script fragment played first, then the
`.sol`. No sample chapter ships a `.traps` file yet.
**Other st_sim modes:** `--dump-at T1,T2 --dump-dir D` (idle, sim seconds), `--dump-every FPS --from S
--to S` (with `--solve`), `--layers both` (every dump also as `<name>_l1.json`, layer 1 only:
no motes, pool lights, pool voices, glass tints, dressing; pools and debug anchors stay as data),
`--debug-anchors` (fills `hour_anchors`), `--validate`, `--check-clips`, `--bench N` (timing of
update(1/60 s) + frame(), and the heap allocations in the timed frames, counted by st_sim's own
global operator new), `--strict`. `make -C native sim-asan` builds `build/st_sim_asan` (ASan + UBSan)
for soak runs.

---

## 9. Dumps

### D. FrameView dump (`st_sim` `dump`, Blender previz input)
One compact JSON object per frame; every FrameView field (CORE_ARCHITECTURE §4) with short keys:
```json
{"format": 1, "frame": 812, "chapter": "sandbox", "t": 6.5, "hour": 6.5, "paused": false,
 "names_revision": 3, "names": ["cal_board", "tmp_ground", "..."],
 "static_revision": 1, "statics": [{"a": 0, "p": [x,y,z], "q": [x,y,z,w], "s": [x,y,z], "l": "close", "sh": true}],
 "dynamics": [{"id": 7, "a": 4, "p": [...], "q": [...], "s": [...], "v": true, "e": 1, "o": 1, "sh": true,
               "tint": [r,g,b], "dr": true}],
 "puppets": [{"id": 1, "rig": 9, "v": true, "root": [...],
              "parts": [{"a": 2, "p": [...], "q": [...], "s": [...], "v": true, "e": 1, "tint": [r,g,b]}],
              "joints": [[px, py, pz, qx, qy, qz, qw], "..."]}],
 "rigs": [{"rig": 9, "joints": [12, 13, "...name ids"], "parents": [-1, 0, "..."]}],
 "lights": [{"id": 5001, "kind": "point", "p": [...], "d": [...], "c": [r,g,b], "cd": 12, "r": 4.5, "cone": [20, 35],
             "src": 0.05, "sh": true, "pool": 1, "dr": false}],
 "sky": {"hour": 6.5, "sun_dir": [...], "sun_lux": 3.9, "...every SkyView field by its C++ name": 0},
 "camera": {"p": [...], "t": [...], "fov": 24.7, "focus": 16.1, "fstop": 5.6, "sensor": 36, "letterbox": 0, "clip": 0.1, "cut": false},
 "emitters": [{"id": 1, "kind": 5, "c": [...], "h": [...], "rate": 12, "life": 6, "size": 0.015, "color": [r,g,b,a], "em": 0, "vel": [...], "wind": 0.6, "burst": 0}],
 "particles": [[emitter, x, y, z, size, r, g, b, a]],
 "beams": [{"id": 1000, "a": [...], "b": [...], "w": 0.12, "c": [r,g,b], "i": 12}],
 "pools": [{"id": 1, "kind": "lantern", "c": [x,y,z], "r": 3.0, "h": 6.083, "band": 2, "tint": [r,g,b],
            "str": 1, "ans": 1, "quiet": false},
           {"id": 900, "kind": "beam", "c": [...], "r": 0, "h": 20.0, "band": 5, "tint": [...], "str": 1, "ans": 1,
            "quiet": false, "b": [x,y,z]}],
 "mote_asset": 41, "motes": [[pool, band, x, y, z, scale, intensity]],
 "hour_anchors": [{"e": 17, "p": [x,y,z], "o": 1, "h": 6.083, "band": 2}],
 "feedback": [{"kind": 0, "s": 0.6, "d": 0.2, "p": [x,y,z], "src": 0}],
 "audio": {"music": 3, "serial": 1, "gain": 0.9, "loops": [{"id": 7001, "s": 5, "bus": "ambience", "pos3d": false, "p": [...], "r": 15, "g": 0.6, "pitch": 1}],
           "bus": [master, music, ambience, sfx, voice], "listener": [...]},
 "ui": {"cmds": [...]},
 "debug": ["..."]}
```
`a`, `rig`, `kind` (emitters), `music`, `s`, `mote_asset`, `rigs[].joints[]`, `hour_anchors[].e`
are indices into `names`. `tint` and `dr` appear only when set; `joints` only for puppets with
joint output. `feedback[].kind`: 0 rumble, 1 rumble low, 2 rumble high, 3 camera shake, 4 hit-stop.
`hour_anchors` is filled only with the debug layer on. Positions and rotations are scene space.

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
Colours sRGB 0..1 straight alpha; angles in degrees (0 = +x, clockwise on screen). Arcs and circle
outlines are centred on the radius. Text: `x` is the left edge / centre / right edge by `align`; `y`
is the top of the line box and the baseline is 0.8 × `size` below it; `ls` is extra space between
glyphs. Fonts: `title`, `ui`, `hand`, `hand_lale` (Lale's hand; a platform without it uses `hand`).
Rasteriser: `pipeline/ui/raster.py`; every screen: `pipeline/ui/render_previews.py` → `previews/ui/`.

---

---

## Appendix A — the vertical slice walked through the format

The proof that the format can say the game: the two rule puzzles of the vertical slice (P2 and
I3 of `docs/design/CHAPTERS_V2.md`) with their wrong tries and second answers, and the Hour
Garden, as complete data fragments. Geometry is scene space; the rail is assumed at z = 0 in
front of the doors (to be confirmed by the chapter builder). Every distance claimed below is
replayed through the real resolver in `native/tests/test_hourlight.cpp`
(`hourlight_proof_p2_cats_supper`, `hourlight_proof_i3_the_calm`,
`hourlight_proof_hour_garden_pools_cover_their_own_cottage_only`). Findings for the designers
are numbered F1… and collected in appendix B.

### Sandbox (the reference implementation of every feature)
`chapters/sandbox.json` (generated by `native/tools/gen_sandbox.py`), solved by
`solutions/sandbox.sol`. Rail 0–60 m + an interior room at x 200–210 behind a door. Besides the
original puzzles (rooster, sundial, gears, code, tunnel, mirrors, balloon) it now holds every
hour-light feature: Lokum's candle struck from the sky at the start (`lokum_flame`), the Dawn
lens granted by `lens_case` and used to kindle him (`kindle dawn`), the taper as a hand flame
(`flame`, `consume: return_home`, `home_on_swap`) carried down to him because a following Lokum
waits at the stair foot (`follow: false`), a **lamp with `catch_if`** (`dawn_lamp`: only a
dawn-band flame; `do_refused` pulses its dial), the brazier as a flame prop lit by the taper or by
Lokum (`light_by`), the incense ember counting forward sky only while `in_sky(incense)`
(`per: sky_forward`, `while`) with a `reset` retry, an `of_place` flower box with a `by: "here"`
binding, clock hands with `cycle`, `smooth: 0`, `blink`, the cat with `clock: "here"`, the
interior as a `room`, a fixed lantern with `snuff_if`, a cosmetic trigger on `hour_at`, hints with
`hour`, `lens` and `spot`, a beam in the x/z plane carrying the dawn lamp's hour to a far buoy
(`plane: "xz"`, `hour`, `color: "band"`), a chapter place voice (`hour_light.voices`), the
notebook (an opening page in Grandpa's hand, a closing line in Lale's), and the new actions
`kindle`, `snuff`, `flame_reach`, `time_unlock`, `reset`, `notebook`.

### P2 · Kedinin Akşam Yemeği / The Cat's Supper (Saatli, fixed 05:17) ★
```json
"time": {"mode": "fixed", "start": 5.283, "goal": 5.283, "astrolabe": false},
"start": {"at": "n_doorstep", "lokum": "asleep", "lokum_at": {"seg": "s_z0", "x": 4.0},
          "lokum_flame": false, "matches": false},
"props": [
  {"id": "grandpa_lantern", "asset": "sat_door_lantern", "at": [104.6, 0.0, 0.9],
   "flame": {"point": [0.0, 1.7, 0.0], "reach": 1.5, "lit": true, "hour": 18.783, "fixed": true}},
  {"id": "shop_clock", "asset": "sat_shop_clock", "at": [105.2, 2.5, 1.0]},
  {"id": "shop_clock_hour", "asset": "sat_clock_hand_h", "at": {"on": "shop_clock", "socket": "hub"},
   "of_place": true, "hour_anchor": [105.2, 2.5, 1.0],
   "binds": [{"param": "roll", "by": "here", "keys": [[0, 0], [12, -360]], "cycle": 12, "interp": "linear",
              "smooth": 0, "blink": 0.15}]},
  {"id": "shop_clock_minute", "asset": "sat_clock_hand_m", "at": {"on": "shop_clock", "socket": "hub"},
   "of_place": true, "hour_anchor": [105.2, 2.5, 1.0],
   "binds": [{"param": "roll", "by": "here", "keys": [[0, 0], [1, -360]], "cycle": 1, "interp": "linear",
              "smooth": 0, "blink": 0.15}]},
  {"id": "shop_clock_disc", "asset": "sat_clock_aperture", "at": {"on": "shop_clock", "socket": "aperture"},
   "of_place": true, "hour_anchor": [105.2, 2.5, 1.0],
   "binds": [{"param": "roll", "by": "here", "keys": [[0, 0], [24, -360]], "interp": "linear", "smooth": 0, "blink": 0.15}]},
  {"id": "small_pot_flowers", "asset": "cmn_evening_flower", "at": [104.0, 1.0, 0.9], "of_place": true,
   "binds": [{"param": "scale", "by": "here", "keys": [[1.9, 1.0], [2.05, 0.25], [16.35, 0.25], [16.5, 1.0]], "interp": "linear"}]},
  {"id": "neighbour_shutters", "asset": "sat_shutters", "at": [104.8, 2.9, 1.25], "of_place": true,
   "hour_anchor": [104.8, 2.9, 1.2],
   "binds": [{"param": "yaw", "by": "here", "keys": [[15.4, 0], [15.5, 100], [19.4, 100], [19.5, 0]], "interp": "linear"}]},
  {"id": "large_pot", "asset": "sat_pot_large", "at": [108.4, 0.0, 0.6]}],
"actors": [
  {"id": "neighbour", "rig": "chr_townswoman", "at": [104.8, 2.45, 1.9], "of_place": true, "clock": "here",
   "anchor": [104.8, 2.9, 1.2], "outfit": {"look": "home"},
   "schedule": [{"from": 15.5, "to": 19.5, "at": [104.8, 2.45, 1.45], "clip": "window_tea_watering", "state": "at_window",
                 "transition": "fade"},
                {"from": 0, "to": 24, "at": [104.8, 2.45, 2.4], "clip": "idle", "state": "away", "transition": "fade"}]},
  {"id": "cat", "rig": "cmn_cat", "at": [108.4, 0.4, 0.6], "of_place": true, "clock": "here",
   "anchor": [108.4, 0.85, 0.45],
   "schedule": [{"from": 15.5, "to": 19.5, "at": [99.5, 0.0, 2.0], "state": "supper", "transition": "walk", "idle": ["eat", "sit"]},
                {"from": 19.5, "to": 15.5, "at": [108.4, 0.4, 0.6], "state": "on_pot", "idle": ["sleep"]}]},
  {"id": "baker", "rig": "chr_townsman", "at": [98.6, 0.0, 2.6], "outfit": {"look": "baker"}, "idle": ["knead"]}],
"items": [{"id": "taper", "asset": "cmn_taper", "icon": "taper", "at": {"slot": "taper_tin"}, "flame": {"reach": 0.8},
           "consume": "return_home", "home_on_swap": true},
          {"id": "key", "asset": "sat_key", "icon": "key", "at": "hidden"}],
"slots": [{"id": "taper_tin", "at": [104.2, 1.0, 0.9], "accepts": ["taper"], "radius": 0.6, "icon": "taper"}],
"spots": [{"id": "paw_step", "kind": "stay", "at": {"seg": "s_z4", "x": 110.2}, "goal": "n_paw_step", "radius": 0.8, "icon": "paw"}],
"interactables": [
  {"id": "matchbox", "at": {"seg": "s_z0", "x": 5.2}, "radius": 0.8, "icon": "hand", "clip": "reach_high",
   "do": [{"do": "set", "var": "lale.matches", "value": 1}, {"do": "hide", "target": "matchbox_prop"}]},
  {"id": "lift_pot", "at": {"seg": "s_z4", "x": 108.9}, "radius": 0.8, "icon": "hand", "clip": "reach_low",
   "if": "state(cat, supper) && !holding() && !has_key",
   "do": [{"do": "pose", "prop": "large_pot", "pose": "tilted", "time": 0.6}, {"do": "give", "item": "key"},
          {"do": "set", "var": "has_key", "value": 1}, {"do": "checkpoint", "id": "cp_key"}]},
  {"id": "lift_pot_full", "at": {"seg": "s_z4", "x": 108.9}, "radius": 0.8, "once": false, "clip": "shake_head",
   "if": "state(cat, supper) && holding() && !has_key", "do": [{"do": "sound", "sound": "sfx_cmn_pottery_clink"}]},
  {"id": "pot_with_cat", "at": {"seg": "s_z4", "x": 108.9}, "radius": 0.8, "once": false, "clip": "reach_low",
   "if": "!state(cat, supper) && !has_key", "do": [{"do": "actor_play", "actor": "cat", "clip": "ears_flat"}]},
  {"id": "door_lock", "at": "n_door", "radius": 0.7, "icon": "key", "needs": "key", "keep": false,
   "do": [{"do": "set", "var": "door_open", "value": 1}, {"do": "sound", "sound": "sfx_cmn_key_turn"}],
   "do_missing": [{"do": "lale_play", "clip": "point"}, {"do": "actor_face", "actor": "cat", "target": "lale"}]}],
"portals": [{"id": "door_out", "at": "n_door", "to": "door_in", "open_if": "door_open", "key": "up", "icon": "door"}],
"vars": {"lokum_awake": 0, "has_key": 0, "door_open": 0},
"triggers": [
  {"id": "woke", "when": "lokum.flame", "do": [{"do": "lokum_wake"}, {"do": "lokum_play", "clip": "stretch"},
   {"do": "set", "var": "lokum_awake", "value": 1}]},
  {"id": "crust", "when": "state(cat, supper)", "rearm": true, "cosmetic": true, "delay": 4.0,
   "do": [{"do": "actor_play", "actor": "baker", "clip": "toss_crust"}]}],
"hints": [{"if": "!has_key", "target": "grandpa_lantern", "spot": "paw_step"}]
```
*On arrival:* the lantern's 1.5 m pool (non-quiet: 18:47 against 05:17) owns the shop clock
(1.01 m: hands at 6:47, the aperture's sun sinking into the sea), the small pot (0.92 m: open), the
neighbour's shutters and her anchor (1.25 m: open, she sits with tea; sunset band 15:30–19:30). The
cat (3.98 m) lives by the sky: asleep on the pot.
*Wake Lokum (P1):* the matchbox sets `lale.matches`; E at Lokum strikes a match: his flame takes
05:17 (lavender glass) and `woke` runs. His walking 1.2 m pool is quiet: nothing changes.
*Try plain Lokum:* Q at `paw_step` → settled at (110.2, 0, 0.9), flame point 0.55 m up, 3 m pool:
it reaches the cat (1.88 m) but is quiet (05:17); the cat sleeps. It does not reach the lantern's
objects (5.4 m), and even where pools overlapped, the non-quiet lantern would win (R5.2).
*Try the taper:* take it from the tin, E at the lantern → meet: the taper is unlit, it takes
18:47 (the lantern is fixed and gives). Held by the pot (Lale at x 108.15 facing right, the hand
flame point at 108.4, 1.0, 0) it owns the cat's anchor (0.47 m at the proposed anchor, F1): after
0.5 s (R6.5) she walks to supper at the bakery step, the baker tosses a crust (`crust`, cosmetic).
`lift_pot_full` answers with a shake of the head: hands full. Put the taper back → out (R1.5) →
after 0.5 s she walks home.
*Solution:* taper lit at the lantern, E at Lokum → meet: Lokum's 05:17 flame was kindled before
the taper's, so the younger flame gives (R2.2): Lokum takes 18:47, honey glass. Put the taper
back (hands free), Q at the paw mark: the settled pool owns the cat (1.88 m; ≤ 2.8 m with the V18
margin): supper; `lift_pot` → key (`has_key`, latched) → door.
```
# solutions/prologue.sol (P2 part)
goto matchbox
press interact
kindle sky                       # a match: no astrolabe in P
goto taper_tin
press interact
meet grandpa_lantern
expect band(flame_hour(taper)) == 4
meet lokum
expect band(lokum.flame_hour) == 4
goto taper_tin
press interact
goto paw_step
press companion
wait_until lokum.settled && state(cat, supper) timeout 20
goto lift_pot
press interact
wait_until has_key timeout 2     # lift_pot plays a timed pose first (0.6 s): not set on the press
goto door_lock
press interact
expect door_open
# solutions/prologue_alt.sol (second answer: Lokum following with 18:47 at the pot)
#   ... as above until the taper is back in the tin, then:
walk right until pos_x(lale) > 109.3 timeout 10
wait_until state(cat, supper) timeout 10   # Lokum trails 1.2 m behind her: at the pot
goto lift_pot
press interact
wait_until has_key timeout 2
```
Second answer geometry: Lale stands at 108.9–109.7 (the `lift_pot` spot, F3); a following Lokum
trails `follow_gap` 1.2 m behind her, root at 107.7–108.5: his walking flame point is 0.61–0.92 m
from the cat's anchor (reach 1.2, V18 margin kept).

### I3 · Durgun Hava / The Calm (Kapadokya, arc 04:45–07:15, start 05:10) ★
```json
"time": {"mode": "arc", "arc": [4.75, 7.25], "start": 5.167, "goal": 6.083, "turn_rate": 0.6, "astrolabe": true},
"start": {"at": "n_village", "lokum": "follow", "lokum_flame": false},
"sky": {"binds": [{"param": "wind", "by": "hour", "keys": [[5.6, 0.2], [5.75, 3.0], [7.25, 3.0]], "interp": "linear"}]},
"props": [
  {"id": "burner", "asset": "kap_burner", "at": [165.0, 1.6, 0.4],
   "flame": {"point": [0, 0.3, 0], "reach": 0, "light_by": ["taper"], "snuff": "never", "cd": 0,
             "do_lit": [{"do": "set", "var": "burner_lit", "value": 1}, {"do": "run", "script": "fill_envelope"}]}},
  {"id": "windsock", "asset": "kap_windsock", "at": [173.0, 0.0, 0.9], "of_place": true, "hour_anchor": [173.0, 0.9, 0.4],
   "binds": [{"param": "roll", "by": "here", "keys": [[5.6, -80], [5.75, -10], [22.85, -10], [23.0, -80]], "interp": "linear"}]},
  {"id": "pennant", "asset": "kap_pennant", "at": [173.4, 2.4, 0.9], "of_place": true, "hour_anchor": [173.0, 0.9, 0.4],
   "binds": [{"param": "scale_x", "by": "here", "keys": [[5.6, 0.3], [5.75, 1.0], [22.85, 1.0], [23.0, 0.3]], "interp": "linear"}]}],
"particles": [
  {"id": "tea_steam", "kind": "steam", "at": [173.6, 0.7, 0.5], "box": [0.03, 0.03, 0.03], "rate": 4, "life": 2.0,
   "particle_size": 0.02, "color": "#ffffff90", "velocity": [0, 0.25, 0], "wind": 1.0, "of_place": true,
   "hour_anchor": [173.0, 0.9, 0.4],
   "binds": [{"param": "speed_x", "by": "here", "keys": [[5.6, 0], [5.75, 0.6], [22.85, 0.6], [23.0, 0]], "interp": "linear"}]}],
"actors": [
  {"id": "pilot", "rig": "chr_pilot", "at": [150.0, 0, 3.0], "of_place": true, "clock": "here", "anchor": [161.0, 1.0, 0.6],
   "schedule": [{"from": 5.75, "to": 23.0, "if": "pilot_awake", "at": [161.0, 0, 0.6], "clip": "stand_ready", "state": "ready"},
                {"from": 23.0, "to": 5.75, "if": "pilot_awake", "at": [161.0, 0, 0.6], "clip": "doze", "state": "dozing"},
                {"from": 0, "to": 24, "at": [150.0, 0, 3.0], "clip": "sleep", "state": "asleep"}]}],
"spots": [{"id": "paw_bench", "kind": "stay", "at": {"seg": "s_field", "x": 161.6}, "goal": {"seg": "s_field", "x": 161.6}, "icon": "paw"},
          {"id": "paw_sock", "kind": "stay", "at": {"seg": "s_field", "x": 172.4}, "goal": {"seg": "s_field", "x": 172.4}, "icon": "paw"}],
"computed": {"light_at_pilot": "hour_at(pilot, 5.75, 23.0)", "calm_at_sock": "hour_at(windsock, 23.0, 5.75)"},
"triggers": [
  {"id": "go", "when": "pilot_awake && light_at_pilot && calm_at_sock", "delay": 0.6,
   "do": [{"do": "actor_play", "actor": "pilot", "clip": "thumbs_up"}, {"do": "set", "var": "pilot_go", "value": 1},
          {"do": "checkpoint", "id": "cp_calm"}]}],
"interactables": [{"id": "basket", "at": {"seg": "s_field", "x": 165.0}, "radius": 1.0, "icon": "balloon",
   "if": "rope_a && rope_b && burner_lit && stage >= 3 && pilot_go", "do": [{"do": "run", "script": "board"}]}],
"hints": [{"if": "!pilot_go", "target": "windsock", "spot": "paw_sock", "hour": 5.5}]
```
*Why the sky alone cannot:* both anchors read the same sky hour; `[05:45, 23:00)` and
`[23:00, 05:45)` are disjoint (half-open, V15), so no hour on the arc satisfies both (the proof
test samples the arc every 5 minutes). The global wind and every other cloth follow the sky.
*Answer B (hinted):* turn before 05:45, kindle Lokum from the sky (lavender, predawn), Q at
`paw_sock`: his 3 m pool owns the sock's anchor (0.80 m at the proposed anchor, F2) and not the
pilot (11.4 m; the pools of the two paw marks never touch). Turn to daylight: the pilot is up in
the sky's dawn, the sock hangs limp in its lavender island → `go` (latched; V2: rearm false,
writes a latch).
*Answer A:* a daylight-kindled Lokum (the I2 flame, or kindle at ≥ 05:45) on `paw_bench` (0.96 m
from the pilot's chest); turn the sky back before dawn: the valley sinks into predawn, the pilot
stands in his rose island and the sock hangs limp in the sky's stillness.
*Answer C:* the taper with the right hour held at either anchor while the sky gives the other
(the hand flame point 0.6 m from the pilot; at the sock 0.72 m from the authored anchor — F2).
*Wrong tries:* a lavender Lokum at the bench under a dark sky: a lavender pool and a dozing pilot;
a rose Lokum at the sock in daylight: the sock flaps in its rose pool of breeze. Both are proved
false in the test.
```
# solutions/kapadokya.sol (I3 part, answer B)
turn_to 5.4
kindle sky
expect band(lokum.flame_hour) == 1
goto paw_sock
press companion
wait_until lokum.settled timeout 20
turn_to 6.3
wait_until pilot_go timeout 5
# kapadokya_alt.sol (answer A): kindle at 6.1, paw_bench, turn_to 5.1, wait_until pilot_go
# kapadokya_alt2.sol (answer C): taper from a 05:20 Lokum, turn_to 6.3, goto the sock, hold still
```

### The Hour Garden (`chapters/sandbox_hour.json`, `solutions/sandbox_hour.sol`)
Generated by `native/tools/gen_sandbox_hour.py`; assets in `docs/design/SLICE_ASSETS.md`. Four
identical cottages at X = 3, 9, 15, 21, each with the same kit authored `of_place` (anchors
relative to X): window light (−0.8, 1.5, 3.0; lit 05:00–06:45 and 18:30–23:00), morning glories
(−0.8, 1.0, 2.85; open 05:45–11:30), evening flowers (0.6, 0.2, 2.7; open 16:30–02:00), the cat
(0.5, 0.4, 2.6; curled 22–05, at the door 05–08:30, belly-up 11–15:30, at her bowl 18–20:30,
curled otherwise), frost (0, 0.02, 2.0; 03:00–06:45), laundry (1.5, 1.0, 2.6; 08:30–17:30), chimney
smoke (anchored at the stove 1.0, 1.2, 3.0; 05:15–08:00 and 18:00–20:30), the sun/moon sign
(0.4, 2.3, 2.9; sun 06:00–18:30). A bracket lamp per door with its flame point at (X − 0.3, 2.0,
2.4), reach 2.8; a paw mark per cottage where Lokum settles at (X, 0, 0.8); a taper tin on a post
at x 9.8; a plain foil lamp in front of the path at (12, 2.0, −1.2). Every kit anchor of a cottage
lies inside its own Lokum pool and lamp pool with the V18 margin, and outside every other
cottage's pools with the exit margin (proved in the test). Time mode `loop`, `turn_rate` 2 h/s;
the camera is the fixed `street` shot; Lale stands at x 6 for every frame. The arrival trigger
grants Dawn and Noon (a test chapter). The script produces seven frames:

| Dump | Sky | State | Must read (CORE_DELTA 6.1) |
|---|---|---|---|
| `foil` | 20:00 | the foil lamp lit from a sky-kindled Lokum: quiet, no kit inside | not another hour |
| `t0d` | 12:00 | Lokum (sky) settled at cottage 2, lamp 3 lit from him: quiet pools only | no difference |
| `t1` | 12:00 | Lokum kindled through Dawn at cottage 2 | cottage 2 is morning |
| `t2` | 12:00 | the taper carried his Dawn to lamp 3 (the younger gives); Lokum called away | cottage 3 is morning, the lamp brought it |
| `t0n` | 20:00 | lamp 3 put out; Lokum (sky) settled at cottage 2 | no difference |
| `t3` | 20:00 | Lokum kindled with Noon at cottage 2 | cottage 2 is midday |
| `t4` | 20:00 | lamp 1 Dawn, Lokum Noon at 2, cottage 3 the sky's blue hour, lamp 4 Evening (22:00) | a street of hours |

T6 (the decoy: incoherent states), the P2 and IX2 frames, X-sun and the lamp-height frames are
hand-placed S0 stills: the rules cannot (and must not) produce an incoherent state. `st_sim
--dump-dir` writes the frames; `--layers 1` variants are a previz option on the same dumps.

### Chapters still to be rewritten from CHAPTERS_V2
The walk-throughs below are **to be rewritten from CHAPTERS_V2** by the chapter builders; the
format features each needs are already in this document:
- **IV Nil (IV2 the Dawn Shaduf):** a lens kindling (`kindle` through Dawn), a paw mark whose
  weight plugs the leak AND delivers the hour (`stay` spot + `weight(zone)` + the farmer
  `clock: "here"`), `channel` rate `if(state(farmer, work), 0.12, 0) - if(lokum_on_hole, 0, 0.08)`.
- **IX Prag (IX1, IX2):** `catch_if: "between(kindle_hour, 19.5, 4.0)"` on the gas lamps with
  `light_by: ["pole"]` and `do_refused` (the valve's dial), the pole as a hand flame with reach 0,
  four houses × one kit with `by: "here"` tables for every band a lens can reach (V7, lint).
- **X Japonya (X2, X3):** `per: "sky_forward"` with `while: "incense_lit && in_sky(tray)"`, the hall
  as a `room`, segment `follow: false` at the veranda steps, `reset ember 0`, `consume:
  "return_home"` for the spent taper, `lale_shade` for the snow cat toy.
- **XII Kuzey (XII2, XII3):** a beam with `plane: "xz"` and `hour: {"from": "lighthouse_lamp"}`,
  `light_by` including `"lokum"` for the great lamp (repeatable), the keeper's fixed lantern,
  `<beam>.<target>` and `hour_at(boat, 19.5, 21.0)`.
- **F Saatli finale (F1, F2):** `snuff_if: "lamps_ok"` on Grandpa's fixed lantern, `time_unlock`,
  `flame_reach` to 0 for the shutters (triggers on `hour_in` per lamp), five lamps with `do_lit`
  latches per corner, the fountain garden as a `room` reached through a companion gap, and the
  closing `notebook` page in Lale's hand.

---

## Appendix B — departures from CORE_DELTA.md, and findings for the designers

**Departures** (the format above is binding; each item says why):
1. **No `st_slice` tool.** The slice frames are seven `dump` lines of `solutions/sandbox_hour.sol`
   played by `st_sim` (director's decision). Frame set `foil t0d t1 t2 t0n t3 t4`: the revised
   CORE_DELTA has no T5, and T6 / P2 / IX2 / X-sun / lamp height are hand-placed only.
2. **`hour_at(e, a, b)` is half-open `[a, b)`**, like a band; `between()` stays inclusive. With
   inclusive windows the sky alone would solve I3 at exactly 05:45 (both "≥ 05:45" and "≤ 05:45").
3. **Ranking when R5.2 and R9.2 meet:** non-quiet beats quiet first, then a point pool beats the
   beam. A quiet point pool therefore does not erase a kept beam hour (R9.2 read literally would).
4. **Hysteresis memory = the owner only** (the precise reading of R3.5): the owner keeps an
   anchor up to reach + 0.3 m; any other pool needs ≤ reach to compete. Cheap, stable, tested.
5. **Clock hands jump with `"smooth": 0, "blink": 0.15`**, not `"interp": "step"`: on the
   CORE_DELTA example (minute hand, keys `[[0,0],[1,-360]]`, cycle 1) a step curve would move the
   hand once an hour. `interp` keeps its meaning; `cycle` (undefined in CORE_DELTA) is the input's
   period in hours.
6. **Beam source keeps `"dir"`** (CORE_DELTA wrote `dir0`), and the x/z plane is `"plane": "xz"`
   with positions (x, z) and angles 0 = +x, 90 = +z.
7. **No `tween` action** (CORE_DELTA's `do_refused` example uses one): a refused lamp pulses its
   dial with `pose`. The action set stays small.
8. **`light_by` names flame ITEM ids plus `"lokum"`**; the default is every flame item of the
   chapter plus Lokum (CORE_DELTA's literal default `["taper","pole","lokum"]` would name ids a
   chapter may not have).
9. **`start.matches` and the automatic `lale.matches`** are new: V5 requires an owned matchbox
   and P1 has Lale pocket it.
10. **`flame.radius`** (meet / put-out focus, measured along x) is new and *UNDER REDESIGN*.
11. **Lale's shade is tested in the screen plane (x/y)**: what the player sees between the flame
    and the object; her box has no depth.
12. **One mote mesh `cmn_mote`** (MECHANIC 11.16 cut mote shapes); my brief's `cmn_mote_<band>` is
    not used. Bands differ by colour and drift.
13. **No general occluders** (R4.3, CORE_DELTA 1.5); my brief listed "occluders" for the sandbox:
    not built. Rooms and Lale's box are the only blockers.
14. **Glass is a tint** on the asset's `glass` slot (DynamicInstance / PuppetPart `tint`); the
    stick rig's seven-band `glass` part set (M2) remains a fallback, not the contract.
15. **Integrators: `"per": "second"` (default) | `"sky_forward"`**, rate per HOUR of sky.
16. **`band(h)` and `lens_hour(id)` are world queries** (they read game.json), not constant-folded.
17. **The pool voice gain** uses Lale's distance to the pool's sphere (0 inside), not "along the
    path" (MECHANIC 4 layer 4): the same everywhere and independent of the movement model.
18. **`time.mode: "fixed"` with `"astrolabe": true`** = raise to choose a light, the sky does not
    turn (F before the lantern); `time_unlock` with `mode` changes it.
19. **The notebook** (pages, timed lines, voice per line, subtitles, `notebook` action,
    `AudioBus::Voice`) and **the feedback-event channel** are new (DIRECTION_V2, director).
20. **Camera DOF defaults** f/5.6 on a 36 mm sensor (film camera), and `on_twos` defaults to off.
21. **Validator obligations are phrased over a stand set S** supplied by the movement model, so
    they survive ACTION.md; V1–V18 and D1–D5 of the revised CORE_DELTA replace "V1..V13, D1..D3".

22. **(M3) Prop bindings on yaw / pitch / roll rotate the prop in its pose frame** (the extra
    rotation starts at 0, `set` replaces it); `scale` multiplies the pose scale, `scale_x/y/z`
    replace its components; x / y / z replace the pose position (absolute for `[x, y, z]` props,
    relative to the anchor for rail / entity props). Particle emitter bindings are not smoothed.
23. **(M3) Schedules use half-open windows `[from, to)`** on the 24 h circle, like bands
    (`to - from >= 24` = all day), for the sky clock and for `clock: "here"` alike.
24. **(M3) The arrival title card is data:** it shows when a `title` action runs (5 s); the
    notebook's `open` page follows it, or opens 0.5 s after the load in a chapter with no `title`
    action. A restored checkpoint skips the opening page.
25. **(M3) Equal kindle serials** (two flames lit at load) meet as "the other flame gives": the
    flame Lale acts with (or the prop Lokum reaches) takes. Every kindling at run time gets a
    larger serial (step index x 16 + order in the step), so this only matters for load-lit pairs.
26. **(M3) The slice frames** (CORE_DELTA 6.3, S5) are written by
    `st_sim --chapter sandbox_hour --solve --dump-dir Content/Sunturn/Data/slice --layers both
    --debug-anchors`: `foil t0d t1 t2 t0n t3 t4` and the `_l1` (layer 1 only) variants.
27. **(M3) `sandbox.sol` corrections** (the script had never run): it now closes the opening
    notebook page with Interact, waits for `has_lens(dawn)` (the `lens` action follows a timed
    `lale_play`), expects the Dawn lamp's pool to be quiet at 06:00 (06:05 is within `quiet_h`),
    and gives the finale 60 s (the cat's 50 m `actor_go` is timed).
28. **(integrator) The action marks applied to what the core already did:** the Strike acts on
    press and never puts out; put out is the Cap held 0.6 s within 1.2 m (or keyboard E held);
    a Cap tap pinches the taper (K3); a hand flame's pool counts only while Lale is grounded
    (R3.1). The slice frames were regenerated (the kneel starts one frame earlier, on press).
29. **(integrator) Emitter bindings now smooth** (R6.6) like every other binding, and every
    smoothed binding settles exactly once the remaining ease is below 1e-6 (no denormal tails);
    the slice frames' particle lists changed accordingly.
30. **(integrator) Validator, V11 warning:** a segment Lale may use whose `open_if` reads an hour
    (sky or local) is warned about: no hour changes collision (R6.2 [action]); gate a portal or
    latch the hour through a trigger. It becomes an error with M3b's free body.
31. **(integrator) The 22:00 lens is "Yatsı"** in Turkish (`loc/tr.json` `lens_evening`; DIRECTOR_NOTES 7).
32. **(review fixes) V11's hour gate on Lale's ways is an error now** (item 30 superseded): the
    `[action, 2026-11-27]` mark of R6.2 is binding. A constant `open_if` is not a gate.
33. **(review fixes) Kindle serials** are a monotonic counter continued after a restore (R2.2
    holds after a reload); **a packed Lokum yields the fire focus** to a wick the hand flame may
    meet; **the rail body's `navigate` climbs a ladder** at its node (Up / Down, the junction
    rule of §5.2), so `goto` / `meet` cross ladders; **the kindle prompt** shows beside a hands /
    Up / companion prompt; **references** R1–R3 (§6.1).
34. **(review) Appendix A's P2 does not validate as written** (V2 on `lift_pot`, V11 on the three
    pot interactables: their availability reads `state(cat, supper)`, a `clock: here` actor);
    every variant that validates (latching "the cat went to supper", or `in_zone(pot_zone, cat)`)
    lets the taper wrong-try yield the key. P2 needs a director decision (an availability gate
    exempt from V2 / V11 like a cosmetic trigger, or a redesign that latches only at the
    solution); the appendix stays as the design intent until then.

**Findings for the designers** (from walking P2 and I3 through the resolver):
- **F1 · P2, the taper try is on the edge.** At the authored cat anchor (108.4, 0.75, 0.6) the
  hand flame point comes no closer than 0.65 m (reach 0.8): 0.15 m from the edge, V18 would fail
  and the teaching beat could flicker. Proposed anchor **(108.4, 0.85, 0.45)** (0.47 m); used above.
- **F2 · I3, answer C at the sock is on the edge.** The authored anchor (173.0, 0.6, 0.6) is
  0.72 m from the nearest hand flame point. Proposed **(173.0, 0.9, 0.4)** (0.41 m), used above;
  or cut answer C at the sock (answer C at the pilot has 0.6 m).
- **F3 · P2, the second answer depends on where Lale stands.** A following Lokum stays 1.2 m
  behind her, so he is at the pot only when she stands past it. Put `lift_pot` at x 108.9 (Lale
  lifts from the right; Lokum then stands at the pot): 0.61–0.92 m from the anchor.
- **F4 · P, rail depth.** The walk-through assumes the rail at z 0 in front of the door and the
  paw mark on the step at z 0.9 (like Lokum's basket in Z0). Confirm, or the distances change.
- **F5 · P2, "hands full"** needs no new feature: a second interactable at the pot with
  `holding()` in its `if`.
- **F6 · I3, the pilot's schedule** needs `if: pilot_awake` on both daylight and dozing entries
  and a default entry for before I1; the dozing entry is the "waving at the dark sky" staging.
- **F7 · I2, "a taper at Lokum does nothing (both cold)"** holds as written: two unlit flames
  meeting change nothing; the prompt then shows the match (`lale.matches`).
