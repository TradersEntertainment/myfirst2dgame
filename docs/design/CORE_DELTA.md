# Core delta — what the engineers build for Işığın Saati

Status: lead designer's engineering brief, 2026-11-27. Rules are cited from `MECHANIC.md` (`R…`,
`K…`); puzzles from `CHAPTERS_V2.md`. Shapes follow `docs/DATA_FORMATS.md` (strict JSON, one id
namespace, expressions in the rules language) and `docs/CORE_ARCHITECTURE.md` (pure data, no
chapter code, fixed step, FrameView contract). Nothing here needs a chapter-specific `if`.

Contents: §1 data · §2 the step, determinism, cost · §3 FrameView · §4 drawing it (shell, previz,
UI, audio) · §5 validator · §6 **the readability slice** · §7 staged build plan · §8 shared assets
and clips · §9 open questions and the test that settles each.

---

## 1. Data format additions

### 1.1 `game.json`: lens hours, colours, notes; the hour-light constants
```json
"lenses": [
  {"id": "dawn",      "hour": 6.083, "color": "#ffa8b8", "name": "lens_dawn",      "note": "tun_chime_glass_c6"},
  {"id": "noon",      "hour": 12.0,  "color": "#fff2b0", "name": "lens_noon",      "note": "tun_chime_glass_d6"},
  {"id": "blue_hour", "hour": 20.0,  "color": "#7ea2ff", "name": "lens_blue_hour", "note": "tun_chime_glass_e6"},
  {"id": "evening",   "hour": 22.0,  "color": "#ff5e3a", "name": "lens_evening",   "note": "tun_chime_glass_g6"},
  {"id": "midnight",  "hour": 0.0,   "color": "#8affc8", "name": "lens_midnight",  "note": "tun_chime_glass_a6"}],
"hour_light": {
  "bands": [
    {"id": "night",   "from": 23.0,  "to": 4.0,   "color": "#8affc8", "voice": "amb_hour_night"},
    {"id": "predawn", "from": 4.0,   "to": 5.75,  "color": "#b4a8f0", "voice": "amb_pro_town_hush"},
    {"id": "dawn",    "from": 5.75,  "to": 8.5,   "color": "#ffa8b8", "voice": "amb_kap_dawn_chorus"},
    {"id": "day",     "from": 8.5,   "to": 15.5,  "color": "#fff2b0", "voice": "amb_nil_palms_insects"},
    {"id": "sunset",  "from": 15.5,  "to": 19.5,  "color": "#ffb347", "voice": "amb_hour_sunset"},
    {"id": "blue",    "from": 19.5,  "to": 21.0,  "color": "#7ea2ff", "voice": "amb_prg_evening_city"},
    {"id": "evening", "from": 21.0,  "to": 23.0,  "color": "#ff5e3a", "voice": "amb_hour_evening"}],
  "quiet_h": 0.25,
  "lokum": {"walk_reach": 1.2, "settled_reach": 3.0, "bloom_s": 0.8, "shrink_s": 0.5, "kindle_range": 2.0},
  "exit_margin": 0.3, "switch_margin": 0.25, "actor_dwell_s": 0.5, "here_smooth_s": 0.6,
  "light_blend": 0.7, "motes": {"per_m": 6.5, "min": 8, "max": 24, "size": 0.025, "day_scale": 2.0, "day_lux": 6.0}}
```
Changes to existing data: Dawn `hour` 6.0 → 6.083 (06:05), Dawn colour `#ffc89a` → `#ffa8b8`,
Evening colour `#ffb36b` → `#ff5e3a` (MECHANIC R7.1). Validator: band ranges tile the 24 h circle
exactly; each lens colour equals its band colour; three new loops (`amb_hour_night`,
`amb_hour_sunset`, `amb_hour_evening`) exist in `audio.json`.

### 1.2 Chapter `start`: Lokum's candle
```json
"start": {"at": "n_start", "lokum": "follow", "lokum_flame": false}
"start": {"at": "n_start", "lokum": "follow", "lokum_flame": {"from": "sky"}}
```
`lokum_flame`: `false` (out), `true` (= `{"from": "sky"}`, kept for old files), `{"from": "sky"}`
(struck at the start hour), `{"from": {"lens": "dawn"}}`, `{"hour": 18.783}` (scripts and
tests). v1: P false (asleep), I false, IV false, IX false, X sky, XII sky, F false.

### 1.3 `flame` blocks on props and items
```json
"props": [
  {"id": "grandpa_lantern", "asset": "sat_door_lantern", "at": [104.6, 0.0, 0.9],
   "flame": {"socket": "flame", "reach": 1.5, "lit": true, "hour": 18.783, "fixed": true}},
  {"id": "gas_lamp_1", "asset": "prg_gas_lamp", "at": [131.0, 0.0, 0.8],
   "flame": {"socket": "flame", "reach": 2.5, "lit": false, "light_by": ["pole"],
             "catch_if": "between(kindle_hour, 19.25, 5.0)", "snuff": "hold",
             "do_lit": [{"do": "set", "var": "lamp_1", "value": 1}],
             "do_refused": [{"do": "bubble", "who": "lale", "icons": ["moon"], "time": 2}]}},
  {"id": "burner", "asset": "kap_burner", "at": [163.0, 0.4, 0.6],
   "flame": {"socket": "flame", "reach": 0, "lit": false, "light_by": ["taper"], "snuff": "never"}}],
"items": [
  {"id": "taper", "asset": "cmn_taper", "icon": "taper", "at": {"slot": "taper_tin"}, "carry": "hand",
   "flame": {"socket": "wick", "reach": 0.8}},
  {"id": "pole", "asset": "prg_pole", "icon": "pole", "at": {"on": "lamplighter", "socket": "hand_r"},
   "carry": "both", "flame": {"socket": "tip", "reach": 1.0}}]
```
| Key | Default | Meaning |
|---|---|---|
| `socket` | `"flame"` | the flame point on the asset (sidecar socket) |
| `reach` | 1.5 (props), 0.8 (items) | pool radius, m (R2.2); 0 = light only, no hour |
| `lit`, `hour` | false, — | initial state; `hour` required when `lit` and not `from` |
| `from` | — | instead of `hour`: `"sky"` (start hour) or `{"lens": id}` |
| `fixed` | false | never put out, never rekindled (R1.6) |
| `light_by` | `["taper", "pole", "lokum"]` | what may light it (`lokum` = companion interactable at its socket) |
| `catch_if` | true | expression; `kindle_hour` is the hour the new flame would take |
| `snuff` | `"hold"` | `hold` (hold Interact 0.6 s, empty hands) or `never` |
| `do_lit`, `do_refused`, `do_snuffed` | — | action lists |
| `glass` | `true` | the shell swaps the glass part to the band's variant (`<asset>_glass_<band>`) |

Items with a `flame` replace `flammable: true` (still accepted, meaning `flame: {}`). An item
flame burns only in Lale's hand: leaving her hand puts it out (R1.5). The world creates the
light / take / snuff interactions natively (R9.2: what Lale holds gives its flame); chapters do
not author them.

### 1.4 Opting in: `of_place`, anchors, `here`, actor `clock`
```json
{"id": "shop_clock_hour", "asset": "sat_clock_hand_h", "at": {"on": "shop_clock", "socket": "hub"},
 "of_place": true, "hour_anchor": [105.2, 2.5, 1.0],
 "binds": [{"param": "roll", "by": "here", "keys": [[0, 0], [12, -360], [23.999, -719.97]], "interp": "linear"}]},
{"id": "four_oclocks_s_open", "asset": "sat_aksam_sefasi_open", "at": [104.0, 0.0, 0.7], "of_place": true,
 "binds": [{"param": "visible", "by": "here", "keys": [[2.0, 0], [16.5, 1]], "interp": "step"}]},
{"id": "four_oclocks_s_shut", "asset": "sat_aksam_sefasi_shut", "at": [104.0, 0.0, 0.7], "of_place": true,
 "binds": [{"param": "visible", "by": "here", "keys": [[2.0, 1], [16.5, 0]], "interp": "step"}]}
```
- `of_place: true` on props, lights, particle emitters, audio emitters and actors. Default false.
- `hour_anchor` (anchor form, §1.1 of DATA_FORMATS): where the object is tested; default its
  base position (actors: the schedule anchor below).
- In `binds`, `by: "here"` is the owner's local hour, **cyclic over 24 h exactly like `"hour"`**.
  Inside any `by` expression of an `of_place` owner the name `here` is available. Bindings with
  `here` smooth their **output** (default `here_smooth_s`, 0.6 s) and never their input (R6.6).
  (The clock-hand keys above stop at 23.999 to avoid a 720° unwind; a `"wrap": 360` key option
  that unwinds angles the short way is a small M1 addition.)
- Actors: `"clock": "here"` and `"anchor"` (default the base `at`):
```json
{"id": "cat_pot", "rig": "cmn_cat", "at": [108.4, 0.4, 0.6], "of_place": true, "clock": "here",
 "anchor": [108.4, 0.75, 0.6], "preview": "stretch",
 "schedule": [{"from": 18.0, "to": 20.5, "at": [99.5, 0.0, 2.0], "state": "supper", "transition": "walk", "idle": ["eat", "sit"]},
              {"from": 20.5, "to": 18.0, "at": [108.4, 0.4, 0.6], "state": "on_pot", "idle": ["sleep"]}]}
```
  The schedule entry is chosen from the local hour at `anchor` after it has held `actor_dwell_s`
  (R6.5). `preview` names the stir clip played when only a hint preview changes its hour (§1.10).
- Validator lint: an `of_place` owner whose keys or schedule have no change at any hour this
  chapter can deliver (arc ∪ owned lens hours ∪ fixed flames) is flagged as useless; an owner
  in the path of a puzzle with keys only inside the arc is flagged as incomplete (24 h coverage
  is required only for objects someone can reach with a lens).

### 1.5 Rooms, occluders, Lale's shade
```json
"zones": [{"id": "workshop_room", "box": [[96, -1, 3.5], [116, 6, 9]], "room": true}],
"occluders": [{"id": "basin_shade", "a": [176.6, 0.0], "b": [176.6, 1.1], "z": [-0.5, 1.6],
               "caster": "jpn_wash_basin", "if": "true"}],
"props": [{"id": "monkey_mother", "...": "...", "of_place": true, "lale_shade": true}]
```
- `room: true` zones partition hour-light (R3.1). Rooms may not overlap (validator error).
- Occluders reuse the beam blocker shape (`a`, `b` in the x/y plane, optional `if`) plus a `z`
  band. `caster` names the prop or static asset whose shadow it stands for; the validator warns
  when the segment lies outside that mesh's bounds by more than 0.15 m.
- `lale_shade: true` makes Lale's 0.45 × 1.25 m box an occluder for that object only. Error if
  the object's state is read by any trigger, interactable `if`, gate or `complete` path.

### 1.6 Actions
| Verb | Fields | |
|---|---|---|
| `kindle` | `target` (`lokum`, an item, a flame prop), `from`: `"sky"`, `{"lens": id}`, a flame id (`lokum`, item, prop), or `{"hour": h}` (scripts) | runs `do_lit` / `do_refused` |
| `snuff` | `target` | ignored on fixed flames |
| `flame_reach` | `target`, `to`, `time`, `ease` | ⏱ scripted reach change (finale shutters close = `to: 0`) |
| `time_unlock` | `mode`: `"loop"` or `"arc"`, `arc` | finale: the fixed 05:17 becomes the full day |
| `hint` | as today, plus optional `hour` / `lens` / `spot` (§1.10) | |

World-native (no data needed): astrolabe + Q kindles Lokum from the rim choice; hold Q puts him
out; Interact with a taper/pole/lamp/Lokum applies R9.2; hold Interact snuffs. `set lokum.flame
1` remains legal and means `kindle lokum from sky`; `set lokum.flame 0` means `snuff lokum`.

### 1.7 Expressions
| Function / name | Value |
|---|---|
| `local_hour(e)` | the hour e lives by (true hour: hint previews ignored) |
| `hour_at(e, a, b)` | `between(local_hour(e), a, b)`, wrap-aware |
| `in_sky(e)` | 1 if e lives by the sky's hour |
| `lit_by(e, f)` | 1 if e's hour comes from flame f (`lokum`, an item, a flame prop, a beam puzzle id) |
| `lit(f)`, `flame_hour(f)` | burning; stored hour (−1 when out) |
| `kept(f)` | lit and not quiet (more than `quiet_h` from the sky on the circle) |
| `band(h)` | 0..6 |
| `lens_hour(id)` | the lens hour from game.json |
| `here` | inside `by` and schedules of `of_place` owners: the owner's (display) local hour |
| `kindle_hour` | inside `catch_if` only |

Automatic variables: `lokum.flame` (0/1, writable as above), `lokum.flame_hour` (−1 when out),
`lokum.settled` (0/1), `<f>.lit`, `<f>.hour` for every flame prop and flame item, `<beam>.hour`
for beams with a payload. `state(lokum, …)` keeps its states.

### 1.8 Counters that run only on the sky
```json
"integrators": {"ember": {"rate": "if(incense_lit, 1.0, 0)", "per": "sky_forward",
                          "while": "in_sky(incense_tray)", "min": 0, "max": 1, "initial": 0}}
```
`per: "sky_forward"`: `value += rate · max(0, Δt)` where Δt is the change of continuous chapter
time `t` this step (hours), counted only while `while` holds. Real seconds never count. A counter
in any flame's light therefore holds still (R6.7) and a lens light never makes it jump.

### 1.9 Beams that carry an hour (XII)
```json
{"id": "sweep", "kind": "beam", "plane": "xz", "plane_y": 18.0,
 "source": {"pos": [196.0, 2.0], "dir_var": "wheel_step", "dir0": 52.0, "step": 11.25, "if": "lamp_lit && rhythm.done"},
 "hour": {"from": "lighthouse_lamp", "half_width": 0.5, "spread": 0.035},
 "mirrors": [], "blockers": [], "targets": [{"id": "boat", "pos": [236.0, 95.0], "radius": 6.0}],
 "max_length": 140, "color": "band", "width": 0.6, "intensity": 14}
```
- `plane: "xz"` (new) runs the 2D ray in the horizontal plane at `y = plane_y` (coordinates are
  `[x, z]`); the default stays `"xy"` at `plane_z`.
- `hour.from` names a flame; the beam exists only while that flame is lit and carries its hour.
  Anchors within `half_width + spread · d` of a drawn segment are in its light (R4). `color:
  "band"` tints the BeamView by the band.

### 1.10 Hints that preview an hour
```json
"hints": [{"if": "!has_key", "target": "large_pot", "spot": "paw_pots", "hour": 18.783},
          {"if": "!door_open && has_lens(dawn)", "target": "farmer", "spot": "paw_hole", "lens": "dawn"}]
```
L1 (20 s): crane + glass flicker in the band of `hour`/`lens`. L2 (45 s): hint walk to `spot`,
then a 5 s **preview source** at Lokum with that hour (display only): bindings show it; actors
whose true schedule state would change play their `preview` clip instead (stir) and stay; rules,
triggers, gates and counters read true hours only. L3: rim socket pulse / arc notch when the
astrolabe is raised within 6 m of `target`.

### 1.11 Save snapshot additions
```json
"snapshot": {"lokum": {"mode": "stay", "seg": "s_door", "s": 4.1, "flame": {"hour": 18.783, "band": 4}},
             "flames": {"grandpa_lantern": {"hour": 18.783}, "lamp_70": {"hour": 6.083}, "gas_lamp_3": null},
             "items": {"taper": {"where": "held", "flame": {"hour": 18.783}}}}
```
`null` = out. Unknown ids are dropped as today.

### 1.12 Solution scripts and soak
New `.sol` commands: `select sky|<lens>` (with the astrolabe raised), `kindle sky|<lens>`
(raise, select, press companion, wait for the kindling), `blow_out`, `snuff <flame>`,
`skip_if <expr>` (guards the following block up to a blank line; used by recovery runs, §5).
`--soak` adds random tokens: raise/select/kindle/blow_out, Interact-hold, send/come at random
paw marks. `--soak N --recover`: every 60 s of soak, snapshot, apply the canonical reset (K4),
run the chapter's `.sol` with its `skip_if` guards, expect `complete`, restore and continue.

---

## 2. The fixed step, determinism, cost

### 2.1 Order inside `World::step(1/120)` (CORE_ARCHITECTURE §3, new parts in bold)
1. time — astrolabe raise / turn; **rim selection (up/down), kindle and blow-out requests are
   queued as world interactions** (they act in step 9 with the kneel clip).
2. sky.
3. gates (`open_if` on entry; may read `local_hour` values from the previous step).
4. player.
5. companion — follow / pack / sent / stay; **settled flag; reach animation (bloom / shrink)**.
6. **hour field** — gather sources: Lokum's candle (lantern socket, current reach), the flame item
   in Lale's hand (socket), lit flame props, **beam payload segments from the previous step's
   puzzle update**, the hint preview source (display only). Resolve every `of_place` anchor
   (R2–R5) into `true_hour[i]`, `true_src[i]`, `display_hour[i]`. Recompute on steps where
   `step_index % 4 == 0` and on any step after a kindle, snuff, settle or room change event;
   otherwise keep the last result. All loops run in authored order; ties by index.
7. actors — schedules with `clock: here` use `true_hour` at the anchor with the dwell timer;
   preview clip when only `display_hour` would change the state.
8. props — tweens.
9. rules — computed (local-hour functions read `true_hour`), integrators (`sky_forward` uses
   this step's Δt and `in_sky`), puzzles (beam payload segments stored for step 6 of the next
   step), triggers, fibers (`kindle` / `snuff` act immediately and raise the recompute event).
10. focus and interactions (R9.2 world-native kindling; the kneel clip blocks Lale ≈ 1.4 s).
11. camera, audio director (pool voices), particles; **motes** (deterministic: per pool an
    `st::Rng` stream seeded by chapter seed and pool id; positions from phase + time).

`Game::frame()`: bindings of `of_place` owners evaluate `display_hour` with output smoothing;
`HourPoolView` / `MoteView` / pool `LightView`s / glass part variants are emitted (§3).

### 2.2 Determinism
Pure functions of state; fixed iteration order; no hash-map iteration; floats only, as the rest
of the core; RNG only through seeded streams. Two runs with the same inputs produce byte-equal
dumps (existing test pattern, extended to the slice dumps).

### 2.3 Cost
Limits (validator errors above them): 24 flames lit at once, 400 `of_place` anchors, 64
occluders, 6 rooms. Per recompute: 400 × 24 squared distances (≈ 10 k multiply-adds), then
occluder tests only for anchors with a candidate within reach + 0.3 m (typically < 40 anchors ×
≤ 2 candidates × 64 segments). Estimate under 0.05 ms per recompute on a desktop CPU, recomputed
at 30 Hz: well inside the 0.5 ms budget. Motes: ≤ 24 per pool, ≤ 256 total. Memory: fixed
arrays sized at chapter load.

---

## 3. FrameView additions (`st_frame.h`)

```cpp
enum class HourSourceKind : std::uint8_t { Lantern, Hand, Prop, Beam, Preview };

struct HourPoolView {
    std::uint32_t id;           // stable: 1 Lokum, 2 hand flame, 100 + prop index, 900 + beam index, 999 preview
    HourSourceKind kind;
    Vec3 center;                // m, scene space: the flame point (beam: segment start)
    float reach_m;              // current animated reach (beam: 0)
    float hour;                 // [0, 24)
    std::uint8_t band;          // 0..6 (game.json hour_light.bands order)
    Color tint;                 // linear, the band colour
    float strength;             // 0..1: fade in/out; 0 when quiet
    bool differs;               // not quiet
    Vec3 beam_b;                // kind Beam: segment end
    float beam_half_width_m;    // kind Beam: at the far end
};

struct MoteView {               // at most 256
    std::uint32_t pool;         // HourPoolView id
    std::uint8_t band;          // picks the mesh cmn_mote_<band>
    Vec3 pos;                   // m
    float scale;                // 0.6..2.8 (twinkle × day scale)
};
// LightView gains:  bool dressing;   // optional "little sun" (night chapters); the shell may skip it
// DynamicInstance / PuppetPart: the asset id of a stable id may change between frames (glass swap)
```

Pool lights are ordinary `LightView`s (ids 5000 + pool id): point light at `center`, colour
`lerp(candle_warm, tint, light_blend)`, intensity from the flame (Lokum 12 cd, taper 4 cd,
lamps 20–30 cd as authored), attenuation `reach × 1.5`, shadows on for settled Lokum and props.

Dump keys (DATA_FORMATS §9 D):
```json
"pools": [{"id": 1, "k": "lantern", "c": [110.2, 0.38, 0.3], "r": 3.0, "h": 18.783, "b": 4,
           "tint": [1.0, 0.45, 0.06], "s": 1.0, "d": true}],
"motes": [[1, 4, 111.6, 0.05, 1.9, 1.1]],
"lights": [{"id": 5001, "kind": "point", "p": [110.2, 0.45, 0.3], "c": [1.0, 0.55, 0.2], "cd": 12, "r": 4.5, "sh": true, "dress": false}]
```

---

## 4. Drawing it

### 4.1 Unreal shell — layer 1 always works (verified features only)
| Cue | How | Needs |
|---|---|---|
| state changes | already mirrored: dynamic props (poses, visibility, emissive), puppets, particles | nothing new |
| pool light | `LightView` → point light component (exists) | nothing new |
| motes | seven `UInstancedStaticMeshComponent`s, one per band asset `cmn_mote_<band>` (emissive baked into the glTF), instances cleared and re-added or updated per frame from `MoteView` | ISM (in use for scenery) |
| glass | asset swap on a stable dynamic/puppet id (`SetStaticMesh` when the asset id differs) | one call, verify in UE_API_FACTS |
| hour voice | `AudioView.loops` (exists) | three new loops in audio.json |
| beam (XII) | `BeamView` (exists), tinted | nothing new |

### 4.2 Optional layers (fail soft)
- **Ground disc.** For each `HourPoolView` with `differs`, a flat disc mesh `cmn_hour_disc` at the
  ground below `center`, scaled to `reach_m`, with `M_HourGlow` (additive, radial falloff baked in
  the mesh's vertex colour or UVs, one vector parameter `Tint`, one scalar `Strength`) built by the
  editor script, set through a dynamic material instance. Night strength 0.35, day 0.15. If the
  material is missing in the manifest, no disc is drawn. Never modulate: it would darken (R6.4).
- **Little sun** (`LightView.dressing`): a spot light emitted by the core only in chapters with
  `sky.hour_sun: true` (IX, X, XII, F before sunrise), only for pools in the dawn/day/sunset
  bands, placed 8 m from the pool centre along that hour's sun direction (`st_sky` body path at
  the pool's hour), cone 12° / 16°, 60 cd, shadows on. Skipped by `-SunturnSafe` and quality 1–2.
- **Volumetric fog** scatters pool lights for free in misty chapters; bonus only.
- `-SunturnSafe` draws layer 1 only.

### 4.3 Blender previz
The dump reader adds: motes as small icospheres with emission in the band colour (strength 8 at
night, 25 when `sun_lux > 6`); pool lights from `lights`; the optional disc as an emissive circle
with a radial alpha ramp. `--layers 1` renders layer 1 only, `--layers all` everything, so the
previz mirrors the shell's safe and full modes.

### 4.4 UI: the astrolabe rim (M4, draw list only)
- **Rim ring:** a 24 h circle (360° = 24 h) concentric with the existing arc, radius = arc radius
  + 26 px, 2 px, brass at 35 % alpha. The chapter arc is exactly its bright segment, so the sun or
  moon on the arc sits at its hour on the ring. The ring is rotated so the arc's middle is at the
  top.
- **Sockets:** 12 circles (r 9 px) at the chapter hours of the dial (06:05, 08, 10, 12, 14, 16, 18,
  19, 20, 22, 23, 00): owned ones filled with the lens colour, the rest dim brass outlines.
- **Lokum's flame glyph:** image `ui_flame` (14 × 18 px) on the ring at `lokum.flame_hour`, tinted
  by its band; outline-only when out; a faint trail while the sky hand moves away from it.
- **Selector:** a brass ring (r 15 px) around the sky hand or one owned socket; ↑/↓ glyph beside
  the arc until first used in a chapter that offers two or more choices.
- **Prompt over Lokum** (world-space, existing prompt system): companion glyph + `ui_match` or
  `ui_lens` tinted by the chosen lens.
- **Hints:** socket pulse (1.2 s period) or an arc notch at a kept sky hour (L3).
- **Journal lenses page** gains an hour legend: each lens with the band colour and two pictograms
  of its nature (MECHANIC §3).

### 4.5 Audio
One positional loop per non-quiet pool: id 7000 + pool id, the band's `voice`, bus ambience,
radius reach + 1 m, gain `0.8 · strength`; the core ramps gain (0.4 s out, 1.2 s in on kindling).
Kindling one-shots: `sfx_cmn_match_strike`, `sfx_cmn_candle_catch`, the lens `note`, a band
shimmer; settle thump; lamp `fwump`; refusal tock (`sfx_cmn_wood_tock`).

---

## 5. Validator obligations

Structural checks first (fast, always on, in `st_validate`), then lints, then the dynamic proof.
Each item says what it proves and how.

| # | Obligation (rule) | How |
|---|---|---|
| V1 | Latches only move forward (K1) | every variable read by a gate, an interactable `if` on the progress path or a `complete` trigger is a latch: written only by `set` / `add` with values ≥ its current maximum; `retry` scripts may write only non-latch variables (error) |
| V2 | Local-hour conditions latch (R6.8) | a trigger whose `when` reads `local_hour` / `hour_at` / `in_sky` / a `clock: here` actor state must have `rearm: false` and write a latch (error otherwise), unless it is marked `"cosmetic": true` |
| V3 | Every player flame is reversible (K3) | for each non-fixed flame prop: `snuff != never` or `light_by` non-empty; its interactable node is reachable from every node reachable after it can first be lit, with all time-only gates openable (existing reachability with gate classes) |
| V4 | Fixed flames never block (K3) | for each fixed flame, no progress-critical `of_place` anchor lies within its reach + exit margin unless the fixed hour satisfies that anchor's condition (lint error) |
| V5 | Lokum is recallable and rekindlable (K4) | static: no chapter data disables *come*; the astrolabe is owned (`time.astrolabe`) or the chapter provides an inexhaustible match item and taper source |
| V6 | Witness hours exist (K5) | for every progress condition reading a local hour: compute H = arc samples every 5 min ∪ lens hours owned before this chapter in `game.json` order ∪ fixed flame hours; at least one hour in H satisfies each conjunct. Report the witness |
| V7 | Witness placements exist (K5) | for every progress-critical anchor, at least one delivery: the sky; a `send`/`stay` spot whose settled reach (3.0 m) contains it in the same room with no occluder; a lightable flame prop whose reach contains it; or a rail point Lale can stand on within taper reach (0.8 m + hand height 0.9 m) |
| V8 | Conjunctions are separable | for conditions needing two anchors at different hours at once (I3, IX2), V7 deliveries must exist that do not cover both anchors with the same pool (geometric check of the two deliveries' reaches) |
| V9 | Lens order (R8.3) | lens hours used in V6 witnesses come only from chapters earlier on the dial |
| V10 | Toys never decide (K7) | `lale_shade` objects absent from progress conditions; preview never visible to rules (unit test in M1/M3, not data) |
| V11 | Rail (K6) | gates reading local hours are `open_if` (entry-tested) only; reuse the existing "possible strand" warning |
| V12 | Rooms and occluders sane | rooms do not overlap; every occluder's `caster` exists and its bounds agree within 0.15 m; no occluder inside a room boundary wall twice |
| V13 | Budget | ≤ 24 simultaneously litable flames, ≤ 400 anchors, ≤ 64 occluders |
| D1 | Completable | `st_sim --solve` (the `.sol` uses one witness per puzzle; P2, I3, IV2, IX2, X2, X3, XII3, F2 each covered) |
| D2 | No softlock (K4) | `st_sim --soak 600 --recover`: random play including kindle / blow-out / lens / snuff / send tokens; every 60 s the canonical reset plus the guarded `.sol` must reach `complete` |
| D3 | Second answers stay right | each chapter's `solutions/<id>_alt.sol` replays the second right answer (where `CHAPTERS_V2.md` lists one) |

A bucketed state search (the "BFS" of the contest entries) is **not** built in v1. Add it only for
a chapter where V1–V13 plus D1–D3 miss a real failure found in play.

---

## 6. The readability slice — the cheapest experiment that proves or kills the idea

**The question a stranger must answer from the pictures, with no text and no sound:**
*"Is part of this picture at another time of day? Which part, and roughly what time is it there?"*
And for the inheritance pictures: *"What brought that hour there?"*

### 6.1 Why it is not "just the sandbox"
The sandbox's arc (04:45–07:15) cannot show noon and its solution depends on that arc, so the
slice is a sibling chapter in the sandbox family, `chapters/sandbox_hour.json`, with
`time.mode: "loop"`. And because `st::Game` (M3) and the core-wired shell do not exist yet, the
slice is produced by a small tool and a replay mode (§7, stage S) instead of waiting for them.

### 6.2 The scene: "Saat Bahçesi / Hour Garden" (18 m)
Flat path x 0–18. Three identical cottages at X = 3, 9, 15 (fronts at z 3.0). Per cottage, at
offsets from X (all `of_place`, every one appearing three times so each picture is a comparison):

| Object | Position | Track (by `here`) |
|---|---|---|
| window (emissive) | (X, 1.6, 2.9) | lit 05:00–06:45 and 18:30–23:00 |
| window box of morning glories (sabah sefası) | (X, 1.0, 2.7) | open 05:45–11:30 |
| akşam sefası clump by the step | (X−0.6, 0.0, 1.6) | open 16:30–02:00 |
| akşam sefası pot right of the door | (X+1.0, 0.0, 2.2) | open 16:30–02:00 |
| cat (four static poses, swapped by visibility) | (X−0.9, 0.3, 2.2) | curled 22:00–05:00 · sitting at the door 05:00–08:30 · sprawled belly-up 11:00–15:30 · eating at a bowl 18:00–20:30 · curled otherwise |
| frost crust on the grass | (X, 0.0, 1.2) | visible 03:00–06:45 |
| laundry line with sheets | (X+2.2, 1.8, 2.0) | out 08:30–17:30 |
| stovepipe smoke (emitter) | (X+0.9, 2.2, 2.6) | 05:15–08:00 and 18:00–20:30 |

Sources: Lokum at a paw mark (X, 0, 0.8) of the chosen cottage (settled, 3.0 m: reaches every
object above of its own cottage and none of a neighbour's, 6 m away); one bracket lamp
(reach 2.5 m) beside each door at (X−0.3, 2.0, 2.4), unlit unless stated. One low stone wall
(occluder, mesh `sbx_low_wall`) at x X+0.5 from y 0 to 1.0, z band 1.0–2.6, present only in T5,
between the paw mark and the right-hand pot. Lale stands at x 6 in every frame, idle. Camera zone:
distance 20 m, centred on x 9 (about 15.6 m visible), height 2.6, look height 1.4.

### 6.3 Frames (dumped by the slice tool, rendered by previz and by Unreal)
| Frame | Sky | Sources | What must read |
|---|---|---|---|
| T0d control | 12:00 | Lokum at cottage 2, kindled from the sky (quiet) | nothing differs (baseline) |
| **T1** day, dawn pool | 12:00 | Lokum at cottage 2 with **Dawn** | cottage 2 at dawn (window lit, morning glories open, frost, smoke, cat at the door, no laundry) between two noon cottages |
| **T2** day, inherited | 12:00 | lamp of cottage 3 lit from a Dawn Lokum; Lokum now following Lale at x 6 | cottage 3 at dawn by its lamp; Lokum's walking pool small and away |
| T0n control | 20:00 | Lokum at cottage 2, quiet | baseline |
| **T3** night, noon pool | 20:00 | Lokum at cottage 2 with **Noon** | cottage 2 at midday (window dark, laundry out, cat sprawled, akşam sefası shut, no smoke) between two evening cottages |
| **T4** night, three hours | 20:00 | lamp 1 Dawn, Lokum at cottage 2 Noon, cottage 3 sky | a street of three hours (the Street of Four Hours in small) |
| **T5** night, shade | 20:00 | as T3 plus the low wall | inside the noon pool, the pot behind the wall still shows the evening (open flowers) |

Every frame is dumped twice: full and `--layers 1`. Optional: a 6 s previz clip of Lokum walking
from cottage 1 to cottage 2 with Dawn and settling (960 × 540, 24 fps), to judge the bloom.

### 6.4 Exact Unreal captures (owner's PC, helper session, unattended)
Copy the dumps to `Content/Sunturn/Data/slice/`. For each frame name `T1 T2 T3 T4 T5 T0d T0n`:
```
UnrealEditor.exe Sunturn.uproject -game -windowed -ResX=1920 -ResY=1080
  -SunturnReplay=slice/<frame>.json -SunturnShot=25 -SunturnShotName=slice_<frame> -SunturnShotQuit -log
```
plus `-SunturnSafe` runs of T1 and T3 (`slice_T1_safe`, `slice_T3_safe`). Nine runs, about 50 s
each. The helper copies each newest `Saved/Screenshots/WindowsEditor/ScreenShot*.png` to
`docs/handoff/pc_runs/<date>/slice/<frame>.png` with the diagnostics files.

### 6.5 The test and its pass / fail criteria
- **Testers:** at least three people who have never seen the game, at least one adult who does not
  play games and, if possible, one child of 8–12. The owner shows the pictures; nobody explains.
- **Material:** the five Unreal stills T1–T5 (previz stills if the PC run is blocked), no sound, no
  text, 10 s each, order T3, T1, T4, T2, T5.
- **Q1** (open): "Bu resimde ne görüyorsun, ne oluyor?" **Q2:** "Resmin bir bölümü günün başka bir
  saatinde mi? Neresi, orada saat kaç olabilir?" **Q3** (T2 and T4): "O farklı saati oraya ne
  getirdi?"
- A **Q2 hit**: points at the right cottage and names the right time class (morning / midday /
  evening / night).
- **PASS** if all of: every tester has Q2 hits on at least 3 of 5 stills, including at least one
  day still (T1 or T2); at least 2 testers name the lamp or the tortoise's light in Q3 for T2 or
  T4; at least one tester mentions a time difference unprompted in Q1.
- **ITERATE ONCE** if night stills hit and day stills miss: apply the day ladder (mote day scale
  2 → 3, add the ground disc at day strength 0.25, add a figure at the window as a third change),
  re-render, new testers.
- **FAIL** if after that one iteration fewer than two of three testers reach 3 hits: stop the
  chapter rewrite; the director chooses between (a) hour pools only at night and around people
  by day, (b) the little sun as a day layer (fragile), (c) a new concept.
- **Pre-check (free, not a substitute):** a fresh vision-capable agent sees only the five images
  and Q1–Q3; if it fails the night stills, fix those before bothering people.
- **Also checked:** T0d and T0n must show *no* difference (no false pools); `-SunturnSafe` stills
  must still pass Q2 for T3 (layer 1 alone at night).

---

## 7. Staged build plan

### Stage S — the readability slice (before M3; about 4 agents + 1 PC round)
| Step | Owner | Builds | Done when |
|---|---|---|---|
| S1 | ARCH + M1 | `Core/st_hourlight.{h,cpp}`: the pure resolver (sources, anchors, rooms, occluders, hysteresis state, nearest wins, quiet, beam bands) and band/tint helpers; unit tests for R2–R5 (enter/exit margins, switch margin, ties, room isolation, occluder z band, beam band, quiet); `HourPoolView`, `MoteView`, `LightView.dressing` in `st_frame` + dump keys; `native/tools/st_slice` that reads `sandbox_hour.json` plus a frame list and writes FrameView dumps using `st_bind` for `here` bindings and `st_sky` (or a minimal preset sampler if M2 is not ready) | `make -C native test` green in 6 configurations; dumps byte-identical across two runs |
| S2 | assets (cozykit seed from style B) | cottage front, window (emissive), window box ×2 states, akşam sefası clump and pot ×2 states, frost crust, laundry line, cat ×4 poses, bracket lamp with flame socket and 7 glass variants, low wall, ground strip, `cmn_mote_<band>` ×7, `cmn_hour_disc`, Lokum and Lale static poses | each asset rendered and looked at (ART_DIRECTION §6) |
| S3 | previz | `pipeline/previz/render_frameview.py` (statics, dynamics, lights, sky colours and sun, fog, motes, disc, `--layers`) through the game camera | 14 renders (7 frames × 2 layer modes) looked at |
| S4 | shell | `-SunturnReplay=<file>`: read a dump with `st_json`; statics and dynamics via the existing instancing; lights; motes ISMs; sky fields onto the existing sky rig; camera; optional disc material in the editor script (fail soft) | `native/mock_compile.sh` PASS; PC helper builds and takes the 9 captures |
| S5 | owner | the stranger test (§6.5) | PASS, or the director's decision |

The replay mode is not throwaway: applying a FrameView to the scene is exactly what the wired
shell does every frame.

### M1 — data, expressions, rules, puzzles, validator
Load `flame` blocks, `of_place`, `hour_anchor`, `here` bindings (output smoothing), actor
`clock`/`anchor`/`preview`, rooms, occluders, `lale_shade`, `start.lokum_flame`, game.json
`hour_light` and lens fields; expression functions and automatic variables (§1.7); actions
`kindle`, `snuff`, `flame_reach`, `time_unlock`; integrators `per: sky_forward` / `while`; beam
`plane: xz` and `hour` payload; hint `hour`/`lens`/`spot`; validator V1–V13; `.sol` `select`,
`kindle`, `blow_out`, `snuff`, `skip_if`. Unit tests for every rule in MECHANIC §1 by number.

### M2 — sky and puppets
`body_direction(hour)` exposed for the little sun; band and tint helpers if not in S1; Lokum rig:
lantern glass part set with 7 band variants + the flame part's bloom scale curve; Lale clips
`kneel_kindle_match`, `kneel_kindle_lens`, `blow_lantern`, `pinch_taper`, `reach_up_lamp`;
Lokum clips `settle_bloom`, `rise_lower`, `flame_sneeze`, `crane_flicker` (clip contract §8 of
CORE_ARCHITECTURE).

### M3 — world
Source gathering, settle state and reach animation, the hour field step (§2.1), schedules with
`clock: here` and dwell, preview sources in the hint walk, astrolabe selection / kindle / blow
inputs, world-native kindling (R9.2) with item flames going out when they leave the hand, motes,
pool lights, glass swaps, pool voices, FrameView fields, save snapshot fields, `st_sim` commands
and soak tokens with `--recover`.

### M4 — UI
The rim ring, sockets, flame glyph, selector, ↑/↓ glyph, prompts, L3 hint pulses, the journal's
hour legend, Turkish-first strings (`ui_kindle` etc. are pictograms; no new text is required).

### After M1–M4
Vertical slice chapters P and I per `CHAPTERS_V2.md`, with `.sol` and `_alt.sol`; then the shell
wiring (motes ISMs, glass swap and disc already exist from S4); then IV, IX, X, XII and F.

---

## 8. Shared assets and clips (cost, about 2 days)
- `cmn_mote_<band>` ×7 (2.5 cm icospheres with baked emissive), `cmn_hour_disc` (one mesh, radial
  vertex alpha), `M_HourGlow` (editor script, additive, fail soft).
- Lokum lantern glass ×7 (part variants), lamp glass variants per lamp asset ×7 (generated by
  cozykit from one template), `cmn_taper` with a paper collar (band tint as 7 variants).
- Clips listed under M2.
- Audio: `amb_hour_night`, `amb_hour_sunset`, `amb_hour_evening` (new 20–30 s seamless loops);
  four reused loops; five lens glass notes from the existing tuned glass set.

---

## 9. Open questions, and the test that settles each
1. **Day readability (IV noon).** Settled only by §6. Until then no chapter is rewritten as data.
2. **Walking 1.2 m vs settled 3.0 m.** Will players notice the bloom and accept the small walking
   pool? Test: in the P/I vertical slice, watch three first-time players at P2 and I3; if more
   than one sends a plain Lokum and never tries the taper, or never settles him, raise the walking
   reach to 1.5 m and add a stronger bloom (scale 1.4).
3. **Lokum's kept island near sky puzzles.** I, IV and IX start with his candle out to avoid it;
   X and XII start lit. Test: `--soak` counts how often a sky-only trigger target sits in a
   non-quiet Lokum pool when the player turns into its window; playtest X1 and XII1 for confusion.
4. **"Hand gives" at Lokum.** Will players expect a lit taper to take Lokum's hour? Test: the I2/IV2
   playtest; fallback: a lit taper at Lokum with the astrolabe raised *takes*, without it *gives*.
5. **IX1's valve.** A pole lit before dusk is refused after the sky is turned. Test: IX playtest;
   fallback: the lamplighter's bubble shows the pole with a blue collar.
6. **Authoring scope.** `of_place` objects need hour keys at lens hours; the V6/V7 lints list every
   gap. Track the count per chapter; above ~60 opted-in objects in one chapter, cut delights first.
