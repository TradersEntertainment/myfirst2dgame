# SUNTURN — Core Architecture

Binding for everyone who writes code in `Sunturn/Source/Sunturn/Core/` (namespace `st`), in the
Unreal shell, in `native/`, or in the Blender previz. Companion documents: `docs/TECH_SPEC.md`
(the hard rules, §4.1 above all), `docs/DATA_FORMATS.md` (every file format and the rules
reference), `docs/design/MECHANIC.md` (the rules of the hour-light, cited `R…`/`K…`),
`docs/design/CORE_DELTA.md` (what the hour-light needs from the core). When this document and a
header disagree, the header is wrong — fix it and log the change in `native/INTEGRATION_NOTES.md`.

Revision 2 (2026-11-27, the hour-light delta). What changed since revision 1: the module
`st_hourlight` (§2), the step order (§3), the FrameView additions — pools, motes, pool lights,
glass tint, dressing, skinned joints, feedback events (§4) —, the platform guide for them (§5),
the save snapshot (§8), the clip contract (§9), the notebook (§2, §4.5, §7), the ownership table
(§11) and the risks (§13).

> **UNDER REDESIGN — player movement.** The owner asked for an action layer (jumping,
> bouncing, striking, combos, rumble). Its design (`docs/design/ACTION.md`, when it exists) will
> redefine how Lale moves: free platformer physics in the play plane with authored 2D
> collision, while Lokum and people may stay on rails. Everything in this document about the
> **player's locomotion, the rail-only assumption ("no falling, no physics"), the hop, and the
> interaction-reach model** is marked *UNDER REDESIGN* and must not be frozen further. The
> hour-light never depends on HOW Lale moves: it reads a plain position and facing (§7.4).

---

## 1. Principles

1. **The core is the game.** Every decision (movement, puzzles, time, sky, the hour field,
   animation, camera, UI layout, what sounds) is made in portable C++17 that compiles unchanged
   with g++, clang, libc++ and MSVC. The platforms only *show* the `FrameView` and *obey* events.
2. **Data, not code, makes chapters.** A chapter is a JSON file. No chapter-specific C++ exists
   anywhere. New mechanics become a new action kind (cheap), a new expression function (cheap)
   or, rarely, a new puzzle evaluator — never a chapter `if`. The hour-light is one generic
   resolver plus data (`flame` blocks, `of_place`, `by: "here"`).
3. **Few concepts.** Everything that changes during play is one of: a *variable* (a float), an
   *item location*, a *prop pose*, an *actor/companion/player state*, a *flame* (lit, hour,
   kindle serial, reach), or *time `t`*. Everything that reacts is a *binding* (a declarative
   function of variables, the sky hour or the owner's local hour) or an *action list* started by
   a *trigger*, an *interactable*, a *slot*, a *portal*, a *ride* or a *flame event*.
4. **Determinism.** Fixed 1/120 s sub-steps, seeded `st::Rng` streams, no wall clock, no
   threads, no hash-map iteration. Same inputs → same frames, bit for bit on one compiler; and
   byte-equal dumps across a save and load (D5).
5. **No dynamic allocation in steady state** where practical: tables are sized at chapter load,
   `FrameView` vectors are cleared and refilled (capacity kept), fibers come from a fixed pool,
   the hour field's arrays are reserved at load.
6. **Fail soft.** Bad data is rejected at load with `file:line:col` messages; at runtime nothing
   asserts or aborts — unknown clips fall back to `idle`, missing assets become boxes, missing
   loc keys show `[key]`, a missing voice-over keeps its timing silently, and each problem is
   logged once.

---

## 2. Module map

Owner tags: **ARCH** (core architect), **M1** (data, expressions, rules, bindings, puzzles,
validator), **M2** (sky and puppet animation), **M3** (world: rail, player, companion, actors,
props, items, the hour field in the step, camera, audio director, particles, Game facade,
st_sim), **M4** (UI, localisation, save, UI rasteriser). The per-file table is §11.

**Foundations — `st_math`, `st_coords`, `st_str`, `st_rng`, `st_log`, `st_json`, `st_curve` (ARCH).**
Plain value types (`Vec2`, `Vec3`, `Quat`, `Mat3`, `Xform`, `Color`), wrap-aware hour helpers
(`hour_of`, `hour_between`, `hour_delta`), the only scene→Unreal / scene→Blender conversions,
locale-free ASCII helpers and number parse/format, PCG32 `Rng` and value noise, a `Log`, a strict
JSON DOM parser with writers and `json::Fields`/`json::Diag`, easing, tracks (step / linear /
monotone cubic, cyclic), polylines, `smooth_damp`, springs. The Unreal shell and the light
maquette (`Shell/Demo/`) include `st_math.h`, `st_str.h`, `st_json.h`: their signatures are frozen.

**Shared vocabulary — `st_types`, `st_platform`, `st_frame`, `st_frame_dump` (ARCH).**
`EntityRef`/`Index`/`StrId`/`ExprId`/`ListId`/`VarId`, `RailPos`, `Who`, `PromptKey`. The
platform contract: `FileLoader`, `LogSink`, `TextMeasure`, `InputState`, `Settings` (with the
voice language and subtitles), `LaunchOptions`, `AudioCmd` (bus `Voice` added), `PlatformCmd`.
`FrameView` (§4) and its JSON dumps.

**Hour-light — `st_hourlight` (ARCH, new).** The pure resolver of MECHANIC R3–R5, R7.1, R9:
sources (flames with a reach, beams with an hour), anchors (one test point per `of_place`
object), rooms, Lale's shade box, reach with the exit margin, non-quiet-beats-quiet, nearest wins
with the switch margin, ties by authored order, the beam band in the x/z plane; the hysteresis
memory (one owner per anchor) and the actor dwell (`HourDwell`); band and tint helpers
(`hour_band`, `hour_band_color`, `pool_light_color`, `hour_in_window`, `hour_is_quiet`); flame
points (`lokum_flame_point`, `hand_flame_point`), Lokum's reach animation (`lokum_reach_at`),
pool views and deterministic motes (`make_pool_view`, `emit_pool_motes`); the game.json
parameters (`HourParams`, `default_hour_params`). It knows nothing of chapters or the world:
the world gathers inputs, calls it, and distributes the results. Implemented and tested
(`native/tests/test_hourlight.cpp`, rule by rule, plus the P2 / I3 / Hour Garden proofs).

**Data — `st_catalog`, `st_chapter` (+`st_chapter_load.cpp`), `st_mood` (M1; M2 for mood).**
`Catalog` loads `assets.json`, `audio.json`, `game.json` (now with `hour_light` and lens notes),
`sky_presets.json`. `Chapter` is the immutable, fully resolved chapter, now with flame blocks,
places, rooms, the flame table (`Chapter::flames`: Lokum, flame props, flame items), the place
table (`Chapter::places`: the hour field's anchors), sky-forward integrators, the new actions,
hints with hour / lens / spot, beams in the x/z plane with an hour, and the notebook.

**Expressions — `st_expr` (M1).** The rules language, compiled once to a postfix program. New:
`local_hour`, `hour_at`, `in_sky`, `lit_by`, `lit`, `flame_hour`, `kept`, `band`, `lens_hour`
(world queries) and the context builtins `here` (bindings and schedules) and `kindle_hour`
(`catch_if`). `Program` records `reads_local_hour`, `reads_here`, `reads_kindle_hour` for the
loader's context checks and the validator (V2).

**Rules — `st_rules`, `st_bind` (M1).** Variables (plain, computed, integrators — per second or
per **forward sky hour** with a `while` —, outputs, flame variables), triggers (with `cosmetic`),
interactables, hints, and the action runner (fibers; also the cutscene system). `reset` is a rules
action; `kindle`, `snuff`, `flame_reach`, `time_unlock`, `notebook` go to the world. `st_bind`
evaluates bindings over the sky hour, the owner's **local hour** (`here`, output smoothing 0.6 s,
the clock blink) or an expression.

**Puzzles — `st_puzzle` (M1).** Shadow, beam (now also in the horizontal x/z plane, with an hour
payload whose band segments feed the hour field), sequence, gears.

**Validation — `st_validate` (M1).** The static softlock proof plus the hour-light obligations
V1–V18 (DATA_FORMATS §6). The dynamic half is `st_sim` (D1–D5).

**Sky — `st_sky` (M2, done).** Immutable `SkyModel` + pure functions (`sample_mood`,
`body_direction`, `fill_sky_view`, … for any hour, no allocation) and the thin stateful `Sky`.

**Puppets — `st_rig`, `st_anim` (M2, done).** Rigs, clips, the `Puppet` runtime (layers, look-at,
breathing, lean, springs, optional 12 fps), one transform per rigid part **and one per joint**
(`emit_joints`: skinned characters, §4.9). Rigid parts stay possible (Lokum's lantern, mechanisms).

**World — `st_rail`, `st_player`, `st_companion`, `st_actors`, `st_props`, `st_items`,
`st_camera`, `st_audio`, `st_particles`, `st_world` (M3).** `World` owns all runtime state of a
chapter and implements `RuleHost`. New: the flame states (`World::flames`), the hour field
(`World::hours`, an `HourField`), per-place dwell, the astrolabe rim selection (`RimState`), the
world-native kindle / meet / put-out interactions with the kneel beat, Lokum's settled flag and
reach animation, motes, pool lights with the shadow cap, pool voices, the notebook page state.
*UNDER REDESIGN:* rail-only player locomotion, the hop, the interaction-reach model.

**Facade — `st_game` (M3).** `Game` — the only class the platform talks to (pimpl). Owns
`Catalog`, `Loc`, `SaveData`, `Ui`, the `World`, the fixed-step accumulator and the `FrameView`.

**UI — `st_ui`, `st_text`, `st_loc`, `st_save` (M4).** Widgets into the draw list: the title card,
prompts (now also the kindle prompt: a match or a tinted lens), **the astrolabe of the hour-light**
(rim ring, sockets, Lokum's flame glyph, selector, L3 pulses), **the notebook page** (timed lines
in handwriting, subtitles), the journal (with the hour legend), the pause menu, captions, fades.
The bubble widget may stay as a minimal mechanism; nothing is designed around it (DIRECTOR_NOTES 3).

**Harness — `native/` (ARCH; `sim/` M3).** Makefile (6 configurations), lint, unit tests,
`st_sim`, `st_puppet_dump` (M2), data generators and schema tools.

Dependency direction (no cycles; a header never includes a `.cpp`-private header):

```
foundations ← types/platform/frame ← hourlight, mood, expr ← chapter, catalog ← bind, rules,
puzzle, validate, sky, rig ← anim ← rail, camera, particles ← world ← game ;
loc, text ← ui ; json ← save
```

---

## 3. Frame lifecycle

```
Game::init(hooks, settings, save_text, launch)
  Catalog::load (assets, audio, game incl. hour_light, sky presets) · Loc::load (tr, en) ·
  save_from_text · Ui::init
Game::load_chapter(id)                 ("" = save checkpoint or game.json "first")
  read chapters/<id>.json → load_chapter_json → validate_chapter (errors block) →
  World::init: RailGraph, Rules, Puzzles, Sky, actors/props/items/slots, flames (start state:
  start.lokum_flame, flame "lit"), places → HourField anchors (rooms resolved once), Puppets,
  Camera, Audio, Particles → restore checkpoint snapshot if continuing (flames restored; the
  hysteresis memory, dwell and binding smoothing CLEARED and resolved fresh, actors snapped:
  K2) → Rules::reset_sky_clock(t) → FrameView: names reset, rigs' joint names rebuilt,
  statics rebuilt, camera.cut = true
Game::update(dt, input)                once per rendered frame
  dt = clamp(dt, 0, 0.25); accumulator += dt
  UI first: menus (pause / journal / an open notebook page) consume input; a menu freezes the world
  while accumulator >= 1/120:          (input edges only on the first sub-step)
    World::step(1/120)                 CORE_DELTA 2, in this order:
       1  time      astrolabe raise / turn / RIM SELECTION (W/S while raised; resets to the sky on
                    each raise) → t (inertia, arc clamp; fixed / arc / loop; time_unlock);
                    hour = t mod 24. The fire inputs (R10 as marked [action]: Strike on press = kindle /
                    meet; Cap held 0.6 s within 1.2 m = put out, Cap tap = pinch; keyboard E = hands
                    first, else tap = fire act / hold = put out) are read in step 10
       2  sky       Sky::update; builtins (hour, t, sun_elev, sun_x/y, moon_elev)
       3  gates     segment open_if, tested on ENTRY only (may read the previous step's local hours)
       4  player    locomotion (UNDER REDESIGN), rides, portals. Lale's movement is a replaceable
                    PlayerBody (st_player.h: position, velocity, grounded, facing, stand state,
                    step(intent, dt), place, attach, navigate, hold); today the RailBody. Named,
                    empty slots for the action layer (M3b), in this order inside step 4:
          4a body     the body steps (M3b: st_body's kinematic platformer body behind PlayerBody)
          4b strike   M3b: strike resolution (sweep / plant / vault / hook / socket targets); a flame
                      meeting on the contact step goes through step 10's R2 code (World::meet_flames)
          4c breath   M3b: the breath tracker (links, visited set, exhale class)
          4d feedback M3b: hit-stop requests (World::request_hold / Game::request_hold), camera
                      kicks, the two rumble motor levels; FrameView::feedback events
                    A HOLD of N steps (hit-stop) is real now: those sub-steps run hold_step - the
                    simulation (actors, rules, tweens, the sky, the body, Lokum, particles,
                    step_index) stands still, the flame flicker clock and the UI move, input edges
                    wait for the first real step - Game::update keeps them pending (World keeps
                    none; a direct World caller must do the same) (tested: afterwards the run
                    equals the run without the hold, shifted by N steps). Every body sits in a
                    GuardedBody: what the World reads from it is always finite (a non-finite
                    position puts it back at the last good one; facing reads ±1)
       5  companion follow / pack / sent / stay / hint walk; the SETTLED flag; his reach animation
                    (1.2 ↔ 3.0 m, R3.2); hint walk → his pool off (reach 0, R3.3)
       6  HOUR FIELD sources = Lokum (unless on a hint walk), the flame in Lale's hand (taper 0.8,
                    pole 0; only while the body is grounded, R3.1 [action]: landing or leaving the
                    ground marks the field dirty), lit flame props, beam band segments from the PREVIOUS step's beam
                    evaluator; resolve every place (st_hourlight) when step_index % 4 == 0 or
                    hours_dirty (any kindle, meet, put out, settle / rise, room change, load);
                    loops in authored order, ties by index → local hour + owner per place;
                    flame variables (<f>.lit, <f>.hour, lokum.flame_hour, lokum.settled) written
       7  actors    schedules (clock "here": the place's dwelled hour, R6.5), scripted moves, reactions
       8  props     tweens; then items / slots resolve positions
       9  rules     update_variables (computed → integrators; sky_forward uses this step's Δt and
                    in_sky) → Puzzles::update (beam hour payload kept for step 6 of the next step)
                    → update_triggers → run_fibers (actions → RuleHost::start_action)
      10  focus and interactions  nearest available interactable / item / slot / portal / spot /
                    Lokum (kindle prompt within kindle_range) / flame prop (meet, put out);
                    KINDLE (the kneel beat ≈ 1.4 s, input locked, the sky stops), MEET (R2: an unlit
                    flame takes; both burning: the younger gives; a fixed flame never takes;
                    catch_if; do_lit / do_refused; the taker is kindled on that step, R1.4 [action]),
                    PUT OUT (Cap or E held 0.6 s; snuff / snuff_if; the Strike never puts out)
      11  camera, audio director (pool voices: gain from Lale's distance to each non-quiet pool),
          particles, MOTES (per pool, seeded by chapter seed and pool id: emit_pool_motes),
          the notebook page clock (line voices as AudioCmd on the Voice bus)
    accumulator -= 1/120; step_index += 1
Game::frame()                          builds FrameView (no simulation)
  bindings applied (sky hour, here = the place's local hour, expressions) · puppets sampled and
  emitted (parts and joints) · glass tints from flame bands · hour_pools, motes, pool lights
  (≤ max_shadowed shadowed: settled Lokum + the two prop flames nearest the frame centre; the
  cap covers POOL lights only - authored lights with shadows come on top, limited per camera
  zone by V13) ·
  beams / gears · debug lines (the UI draw list is built in update(), projected with the
  World camera as it stands then, so frame() stays free of side effects) ·
  feedback events raised since the last frame
Game::drain_events(audio, platform)    one-shots and platform commands accumulated since last drain
```

Order matters and is fixed: anything written in step *n* is visible to steps > *n* in the same
sub-step and to everything in the next sub-step. Gates (3) and actors (7) read local hours
resolved in step 6 of the same or the previous recompute; triggers (9) read them in the same
sub-step. Actions started by a trigger take effect in the world on the same sub-step
(`start_action` is immediate); their completion is seen by the fiber on the next sub-step.

**Kindle serial.** Every kindling (match, lens, meet, `kindle` action) stores the next value of a
monotonic 64-bit kindle counter (1, 2, 3 ...) on the flame that took the hour; flames lit at load
carry 0. R2.2 compares serials: larger = younger = gives. Serials are saved, the counter is not:
a snapshot restore sets it to the largest restored serial + 1, so a flame kindled after a reload
is younger than every restored flame (the earlier `step_index × 16 + n` formula inverted R2.2
after a reload, because `step_index` restarts at 0, and aliased 16+ kindlings in one step).

**Cost.** Per recompute ≤ 400 anchors × 24 sources distance tests (CORE_DELTA 2) at 30 Hz;
≤ 256 motes; everything sized at load. The 0.5 ms budget for update + frame (TECH_SPEC 4.1) is
measured by `st_sim --bench` (M3).

---

## 4. The FrameView contract

All of `st_frame.h`. Scene space S (metres, +X right, +Y up, +Z into the screen). Colours linear
RGB except UI (sRGB, straight alpha). Consumers: **U** = Unreal shell, **B** = Blender previz
(reads the JSON dump), **R** = UI rasteriser (PIL), **S** = st_sim / tests.

### 4.1 Header fields
| Field | Type / units | Meaning | Consumers |
|---|---|---|---|
| `frame_index` | uint64 | increments per `update` | U B S |
| `chapter` | id | loaded chapter, "" before any | U B S |
| `t` | hours | continuous chapter time (may exceed 24) | B S |
| `hour` | [0,24) | the SKY hour, `t mod 24` | U (overlay) B S |
| `paused` | bool | a menu is open, world frozen | U |
| `names_revision`, `names` | uint32, string[] | NameId table (asset, sound, image, emitter kind, rig and joint names). Append-only within a chapter. | U B R |
| `static_revision`, `statics[]` | | rebuild static meshes only when the revision changes | U B |
| `debug[]` | UTF-8 lines | F1 overlay text | U |

### 4.2 Scene
| Field | Contents |
|---|---|
| `StaticPlacement` | `asset` · `xform` · `layer` · `cast_shadows`. U: one instanced static mesh component per asset. |
| `DynamicInstance` | stable `id` · `asset` · `xform` · `visible` · `emissive` · `opacity` · `cast_shadows` · **`tint`, `has_tint`** (glass, §4.8) · **`dressing`** (§4.8). **The asset of an id may change between frames** (a part set or pose that swaps a mesh): compare the NameId every frame and swap the mesh on the existing component. |
| `PuppetView` + parts + joints | stable `id` (player 1, companion 2, actors 100 + index) · `rig` · `visible` · `root` · parts `[first_part, +part_count)` in `puppet_parts` (each `asset`, world `xform`, `visible`, `emissive`, **`tint`/`has_tint`**) · **joints `[first_joint, +joint_count)` in `puppet_joints`** (§4.9). `part_count`/`joint_count` constant while the chapter is loaded. |
| `LightView` | stable `id` · `kind` · `pos` · `dir` · `color` · `intensity_cd` · `radius_m` · cones · `source_radius_m` · `shadows` · **`pool`** (≠ 0: the light of hour pool `pool`, id 5000 + pool) · **`dressing`**. |
| `BeamView` | `id` · `a`,`b` · `width_m` · `color` (band-tinted when the beam carries an hour) · `intensity`. |
| `EmitterView`, `CpuParticle` | unchanged (revision 1). |
| **`HourPoolView`** | §4.8 |
| **`MoteView`**, `mote_asset` | §4.8 |
| **`HourAnchorView`** | debug only, §4.8 |
| **`FeedbackEvent`** | §4.10 |

### 4.3 Sky (`SkyView`, TECH_SPEC 7) — unchanged
Sun / moon directions, lux and colours; sky tints; sky light; height and volumetric fog; clouds;
stars; aurora; wind and gust; exposure; grade; bloom; vignette; grain. The sky is ALWAYS the
sky's hour (R6.1): no field of `SkyView` ever reads a local hour.

### 4.4 Camera (`CameraView`)
`pos`, `target`, `fov_v_deg`, `focus_distance_m`, `aperture_fstop`, `sensor_width_mm`,
`letterbox`, `clip_start_m`, `cut`. **A film camera, not a miniature** (DIRECTION_V2 §4.5): the
defaults are now f/5.6 on a 36 mm sensor (DATA_FORMATS 5.9); chapters set DOF per zone and shot.
Camera shake from feedback events is already applied by the core.

### 4.5 UI (`UiList`)
Virtual canvas 1920×1080, origin top-left, +y down; commands `Rect`, `RoundRect`, `Line`, `Arc`,
`Circle`, `Image`, `Text`, `ClipPush`/`ClipPop` (unchanged). New widgets are drawn with the same
commands: the astrolabe's rim ring, sockets and flame glyph (images `ui_flame`, `ui_match`,
`ui_lens`, `astrolabe_rim`, `astrolabe_socket`, `astrolabe_selector`, `glyph_updown`), the kindle
prompt, and the notebook page (font `hand`, image `notebook_page`, optional `sketch_<id>`). No
text is drawn by the hour-light widgets; the notebook is the only source of words (§7.6).

### 4.6 Audio (`AudioView` + `AudioCmd`)
`music`, `music_serial`, `music_gain`; `loops[]` (stable `id`, `sound`, `bus`, `positional`,
`pos`, `radius_m`, `gain`, `pitch`) — the platform diffs by id; bus volumes `bus_master`,
`bus_music`, `bus_ambience`, `bus_sfx`, **`bus_voice`**; `listener`. **Pool voices** are loops with
ids 7000 + pool id, non-positional, gain computed by the core from Lale's distance to the pool.
One-shots arrive as `AudioCmd`; the notebook voice-over uses `AudioBus::Voice` (a sound class the
platform does not duck with ambience; the core ducks music and ambience itself while a page is open).

### 4.7 Events (`drain_events`)
`AudioCmd` and `PlatformCmd`: `WriteSave`, `ApplyQuality`, `Quit`, `ChapterLoaded`, `Diagnostics`.

### 4.8 Hour-light (MECHANIC §4 cue stack; CORE_DELTA 3)
| Field | Contents | Cue layer |
|---|---|---|
| `hour_pools[]` | per LIT flame with a pool (quiet ones included), ascending id: `id` (1 Lokum, 2 the flame in Lale's hand, 100 + prop index, 900 + beam puzzle index), `kind` (Lantern / Hand / Prop / Beam), `center` (gameplay flame point; beam: start), `reach_m` (animated; beam 0), `hour`, `band` (0 night … 6 evening), `tint` (linear band colour), `strength` (0..1 fade; targets 0 while quiet), `answer` (1 when an of_place anchor is inside, else `faint`), `quiet`, `beam_b` | data for 2–4 |
| `motes[]`, `mote_asset` | ≤ 256 `MoteView`: `pool`, `band`, `pos`, `scale` (diameter m), `intensity` (glow scene value). All drawn with ONE dust mesh, `mote_asset` (= `cmn_mote`), additive glow material in the pool's tint. Deterministic. Never outside the reach; no ring, no edge. | 2 |
| `lights[]` with `pool != 0` | pool lights: id 5000 + pool, colour `lerp(candle_warm, tint, 0.7)`, intensity by kind (Lokum 12 cd, taper 4 cd, lamps from data), radius `reach × 1.5`; `shadows` on at most `max_shadowed` (3) per camera zone: a settled Lokum and the two prop flames nearest the frame centre; walking Lokum and hand flames never | 3 |
| `audio.loops` 7000 + pool | pool voices (the band's hour voice, plus a chapter's extra place voice), non-quiet pools only | 4 |
| `tint`/`has_tint` on dynamics and puppet parts | the glass of a flame (Lokum's panes, a lamp's chimney, a taper's collar, the pole's hood) shows its band (R7.2): the platform sets the colour of the asset's `glass` slot(s). No mesh variants. | 5 |
| `dressing` on dynamics and lights | optional cues (layer 6: the `cmn_hour_disc` ground glow, the "little sun" if it ever earns its place). Never decisive; skipped in safe mode. | 6 |
| `hour_anchors[]` | debug layer (previz `--debug`, F1): per place its anchor, owner pool id (0 = sky), local hour, band | — |

Layer 1 (state changes) needs no new field: it is ordinary props, puppets, particles and lights
driven by `by: "here"` bindings and `clock: "here"` schedules. `-SunturnSafe` and previz
`--layers 1` draw layer 1 only, and nothing about the game changes.

### 4.9 Skinned characters (joint output)
People and animals are skinned meshes posed from the core's joints (DIRECTION_V2 §4; M2's
`Puppet::emit_joints`). Per frame `puppet_joints` holds one WORLD transform (scene space,
`Xform`) per rig joint, in the rig's joint order (index 0 = root), for every puppet whose
`joint_count > 0`. Names come once per rig: `rigs[]` (`RigJointsView`: `rig` NameId, a range in
`rig_joint_names` / `rig_joint_parents`), rebuilt only when `names_revision` changes. A platform
maps each skeleton bone to a joint index by name once per rig, then sets bone world transforms
every frame (convert with `to_ue_pos` / `to_ue_quat`). The mesh must be bound in the rig's rest
pose facing −Z. A puppet may have parts and joints at the same time (a skinned tortoise with a
rigid lantern on its shell). Unmapped bones keep their reference pose; unmatched joints are ignored.

### 4.10 Feedback events (generic channel)
`feedback[]`: events raised since the previous frame (usually empty): `kind` (`Rumble`,
`RumbleLow`, `RumbleHigh`, `CameraShake`, `Hitstop`), `strength` 0..1, `duration_s`, `pos` (scene
position of the cause), `source` (stable id or 0). Emitted by the core, obeyed by the platform
(controller rumble; shake is already in `CameraView`; hit-stop has already frozen the core's
simulation and is informative). Declared now for the action layer (`docs/design/ACTION.md`);
nobody produces events yet; an empty list must be accepted.

---

## 5. Platform integration guide

### 5.1 Unreal shell (`Sunturn/Source/Sunturn/Shell/`)
Implement exactly this, nothing more:
1. **Boot.** Locate `Content/Sunturn/Data`; `PlatformHooks` (`load_file`, `log`, optional
   `measure_text`); read `Saved/SunturnSave.json` → `Game::init`. Command line → `LaunchOptions`.
   `Game::load_chapter(launch chapter or "")`.
2. **Tick.** Poll keys into `InputState` by the table of ACTION.md 2.2 (the exact key-to-Button
   mapping is in `docs/CORE_STATUS.md`, "Input"): Tab/LT raise, A/D/wheel/LB/RB turn, W/S or stick
   ↑/↓ choose the kindling light while raised, **Strike (pad X, J, LMB) = kindle or meet on
   press**, **Cap (pad LB, K, F, RMB) held 0.6 s = put out, tap = pinch**, **Hands (pad B) / E =
   the hands** (E also does the standing fire acts: tap = fire act, hold = put out), Q/Y come / go,
   N/View the book. `Game::update(DeltaSeconds, input)`.
3. **Apply `FrameView`.** Names on `names_revision` change (assets → manifest; missing →
   placeholder box + one log line); statics on `static_revision`; dynamics / puppet parts /
   lights / beams by stable id, **swapping a component's mesh when its asset NameId changed**;
   transforms via `to_ue_*` only. Then the hour-light (CORE_DELTA 4.1, verified features only):
   - **glass**: `has_tint` → `CreateDynamicMaterialInstance` + `SetVectorParameterValue` on the
     `glass` slot (verified on 5.8.4 in `ApplyTint`); no mesh swaps;
   - **motes**: one `UInstancedStaticMeshComponent` per band over the `mote_asset` mesh, each
     with a dynamic instance of `M_Sunturn_Glow` (`Color` = the band tint, `Intensity` per
     instance via scale or per-band average); instance scale = `scale`; fallback without the
     material: the glTF emissive. Shell risk 12 (emissive renders at a scene value ≈ 1–2 whatever
     its strength) must be fixed first or motes cannot carry by day;
   - **pool lights**: ordinary `LightView`s (point lights, candela), shadows only where flagged;
   - **pool voices**: ordinary loops; **beams**: `BeamView`, already tinted;
   - **dressing**: draw unless safe mode; `cmn_hour_disc` uses the glow material;
   - **skinned puppets** (§4.9): a skeletal mesh component per puppet whose `joint_count > 0`,
     bones set from `puppet_joints` (pose with a poseable mesh component or equivalent API that
     the facts list verifies — the shell team decides, under TECH_SPEC 9.6);
   - **feedback**: rumble through the player controller's force-feedback API if verified, else
     ignore; never crash on an unknown kind.
   Sky rig, post process, camera (§4.3–4.4); particles; HUD from `ui` with Canvas.
4. **Audio.** Music, one component per loop id, one-shots per `AudioCmd`; the `Voice` bus is the
   notebook's voice-over (its own volume from `bus_voice`).
5. **Events.** `drain_events`: write saves, apply quality, quit.
6. **Shell keys.** F1 overlay (also turns on the hour debug layer), F2 quality, F5 reload, F9
   diagnostics.
7. **Never** decide gameplay, never parse chapter JSON, never compute sun angles or hours.

### 5.2 Blender previz (`pipeline/previz/`)
Input: `st_sim --chapter <id> --dump-at <t,...> --dump-dir <dir>` or a solution script's `dump`
lines → one JSON per frame (DATA_FORMATS §9 D). Build the scene from `statics`, `dynamics`,
`puppets` (parts as object instances; joints as an armature when the rig has a skinned mesh, else
small bones for debugging), `lights` (W = cd × 4π / 683 × the shared global factor), sun/moon,
world colour, mist, camera, beams, CPU particles. Hour-light (CORE_DELTA 4.2): `pools`
(informative), `motes` as small soft discs with emission in the band colour at `intensity`,
pool lights as ordinary lights, `tint` on the `glass` material, `dr` (dressing) objects only with
`--layers all`; `--layers 1` draws layer 1 only. **Debug layer** (`--debug`): per entry of
`hour_anchors`, a small label beside the anchor with its owning pool id and local hour (authors
need it for every chapter). Convert with `B = (x, z, y)`, `q_B = (−x, −z, −y, w)`.

### 5.3 st_sim
`native/build/st_sim` — `--check-data` (implemented: strict JSON and solution-script syntax
including the hour-light commands), `--validate`, `--solve`, `--solve-all`, `--soak [--recover]`,
`--dump-at`, `--dump-dir`, `--check-clips`, `--bench` (M3). The script interpreter drives `Game`
through `InputState` only (plus `navigate_input` for `goto`, `eval` for expectations), so a
script that passes in the sim passes with real input. The readability slice's frames come from
`chapters/sandbox_hour.json` + `solutions/sandbox_hour.sol` (dumps `foil t0d t1 t2 t0n t3 t4`);
there is no separate `st_slice` tool (director's decision).

---

## 6. Memory and ownership rules

- `Game` owns everything through `GameImpl`. `World` owns all runtime state of one chapter and is
  rebuilt on `load_chapter`. The `Chapter` is immutable after load and outlives the `World`.
- Modules hold `const Chapter*` / `const Catalog*`; cross-references are `Index` into chapter
  tables (`Chapter::flames`, `Chapter::places` included). No string lookups at runtime.
- Plain structs with public state, behaviour in free functions or small classes. No inheritance
  except `WorldQuery`/`RuleHost`, `SymbolResolver` (at load) and **`PlayerBody`** (Lale's
  replaceable body: `RailBody` today, M3b's `PlatformBody` next; one virtual call per sub-step).
  `std::unique_ptr` only for pimpl, **the body** (made by `WorldConfig::body_factory` /
  `Game::set_body_factory`, owned by the World) and **`GameImpl`'s Chapter and World**.
  *Integrator's decision (2026-11-27) on M3's departures:* the body interface is the seam the
  action layer needs (DIRECTOR_NOTES 10) and stays; the Chapter and World are held by
  `unique_ptr` so that `load_chapter` builds the new pair completely and swaps it in only when
  both succeeded (a failed load keeps the previous chapter), and so that the World's
  `const Chapter*` stays valid without a move. The third departure is fixed in code: the engine's
  state words of Lokum, Lale and items are interned by `load_chapter_json` itself, so the
  Chapter is now truly immutable after load (Game no longer edits its copy).
- No file-scope objects with dynamic initialisation; `constexpr` tables only.
- Steady state does not allocate: `FrameView` vectors keep capacity; fibers are a pool of 64; CPU
  particles ≤ 512; motes ≤ 256; `HourField` reserved for the chapter's places and ≤ 24 sources.
  `Game` keeps its `UiInput` between frames and rebuilds its lists in place. Measured by
  `st_sim --bench` (its own counting operator new, 2026-11-27): 0.07 / 0.05 / 0.01 heap
  allocations per frame on sandbox_hour / sandbox / calibration; what remains is a one-shot
  `AudioCmd::sound` id longer than the small-string buffer (footsteps, ~2 per second) and rare
  transitions (a bubble or a notebook page opening).
- Callbacks into the platform are synchronous and must not call back into `Game`.
- Pointers into vectors are never kept across a step that may resize them.

---

## 7. Rules and the world (the division of labour)

### 7.1 Variables, actions, queries, interaction, progress
- **Variables** (`Rules`) are the single source of puzzle truth. Plain variables are written only
  by actions; computed / integrator / output / flame variables only by their evaluators or the
  world. A `set`/`add` on a flame variable (`lokum.flame`, `<f>.lit`) is forwarded to the world
  as kindle-from-sky (≠ 0) / snuff (0).
- **Actions** run in `Rules::run_fibers`. Flow and variable actions (including `reset`) stay in
  rules; every other action goes to `World::start_action` (0 = done or a task handle).
- **Queries** (`at`, `holding`, `state`, `local_hour`, `hour_at`, `in_sky`, `lit_by`, `lit`,
  `flame_hour`, `kept`, `band`, `lens_hour` …) go to `World::query`.
- **Interaction**: the World picks the focus, the UI shows the prompt, on press the World calls
  `Rules::use_interactable`; items, slots, portals, spots and the three flame interactions
  (kindle, meet, put out) are world-native. *UNDER REDESIGN: how the focus is chosen (reach).*
- **Progress** (`Rules::progress_serial`) feeds Lokum's hint timers (20 s crane, 45 s walk).

### 7.2 Flames (MECHANIC R1, R2, R10)
- `World::flames` follows `Chapter::flames`: [0] Lokum, then flame props, then flame items.
  A `FlameState` holds `lit`, `hour`, `serial`, the reach animation and the presentation fade.
- **Kindle** (E at Lokum within `kindle_range`, nothing pending, works with an item in hand):
  astrolabe lowered = a match (the sky hour); raised = the chosen light (the sky or an owned
  lens). The kneel beat locks input ≈ 1.4 s and stops the sky; the flame takes the hour at the
  beat's 0.7 s mark; bloom at 1.1 s. Matches and lenses kindle ONLY Lokum (R2.3).
- **Meet** (E holding a lit or unlit hand flame at Lokum or a flame prop in focus; Lokum at a
  prop's wick as a companion interaction when `light_by` contains `lokum`): if one is unlit it
  takes the other's hour; both lit: the larger serial gives; a fixed flame never takes; the
  taking prop's `catch_if` (over `kindle_hour`) may refuse → `do_refused`; success → `do_lit`
  (props) and the giving flame blooms.
- **Put out** (hold E 0.6 s at Lokum / a flame prop, or with nothing in focus: pinch the held
  taper or pole; the Cap held 0.6 s puts out only within 1.2 m of the focused flame and does
  nothing when a lit flame is in focus beyond that; a packed Lokum yields the fire focus to a
  wick the hand flame may meet): `snuff: never` refuses; a fixed flame only while `snuff_if`; `do_snuffed`.
  A hand flame also goes out when it leaves the hand (put back, swapped, spent: R1.5).
- Item flames burn only in Lale's hand; a spent item with `consume: return_home` returns home, out.

### 7.3 The hour field
Built by the world (step 6), resolved by `st_hourlight` (§2). Places are fixed for the chapter
(anchors from `hour_anchor` / actor `anchor` / base placement; rooms resolved once). Sources are
rebuilt each recompute in ascending pool id. Results feed: actors (`clock: "here"`, through
`HourDwell`, 0.5 s), bindings (`by: "here"`, output smoothing 0.6 s, clock blink), rules
queries, the integrators' `in_sky`, and the FrameView (pools, motes, lights, voices, tints).

### 7.4 What the hour-light needs from the player (survives the movement redesign)
Only a **position** (Lale's root, scene space) and a **facing** (±1 along x): the hand flame
point is `root + facing·0.25 x̂ + 1.0 ŷ` (R3.1), Lale's shade box is 0.45 × 1.25 m standing on
the root (R4.2), the kindle prompt needs Lokum within `kindle_range` of the root, a flame prop is
in meet / put-out focus when `|x(root) − x(flame point)| ≤ radius`. Whatever ACTION.md decides,
it supplies these two values; the resolver and the flame interactions do not change. (While
jumping or striking, the core may simply not offer kindle / meet / put-out.)

### 7.5 Checkpoints
Snapshot Rules (variables, trigger / interactable counters, finished scripts) plus World (player /
companion position and mode, item locations, slot contents, prop poses, actor overrides, `t`,
**flames: hour, serial, current reach; the rim selection is not saved**). A checkpoint is taken
only between action lists. On restore the hysteresis memory, the dwell and binding smoothing are
cleared and resolved fresh with entry thresholds, actors snapped, a hint walk cancelled (K2).

### 7.6 The notebook (DIRECTION_V2 §3; DATA_FORMATS 5.13)
Chapter data (`notebook.pages`); the `notebook` action (and `notebook.open` after the title card)
opens a page; the world advances `Presentation::notebook_t`, starts each line's voice-over as an
`AudioCmd` on the `Voice` bus (`<voice>_<voice_language>`, falling back to `<voice>_tr`; missing
→ silent, timing kept), ducks music and ambience by the page's `duck`, and ends the action's task
when the page closes (Interact after `hold`, or `close: "auto"`). Game turns the state into
`UiInput::notebook` (lines in the voice language, ink progress, subtitles in the text language
when they differ); M4 draws it in the `hand` font.

---

## 8. Save snapshot (DATA_FORMATS §7)
Settings (with `voice_language`, `subtitles`, `volume.voice`), progress (completed chapters,
lenses, postcards, sketches) and the current chapter's checkpoint snapshot. The snapshot gains
`flames` (per flame prop: `{"hour", "serial", "reach"}` or `null` when out), Lokum's `flame`
(same shape or `null`), each item's `flame`; never the hysteresis memory, the dwell, binding
smoothing, the rim selection or a hint walk. Snapshot keys are ids (renames drop only the renamed
parts). `format` stays 1; unknown fields are ignored, missing ones take defaults.

---

## 9. Clip contract

Code-driven puppets request clips by name (missing → `idle`, logged once; `st_sim --check-clips`
lists gaps). Variant lookup `<name>_<variant>` first, then `<name>`.

**Lale (`player_clip_names`, st_player.h; UNDER REDESIGN for locomotion):** idle, idle_hum,
idle_look, walk, hurry, turn, start, stop, hop, carry_idle, carry_walk, carry_hurry, carry2_idle,
carry2_walk, reach, reach_low, reach_high, pick_up, put_down, give, push, pull_hold, crank,
astrolabe_raise, astrolabe_hold, astrolabe_turn, astrolabe_lower, stairs_up, stairs_down, ladder,
door_enter, sit, ride_stand, ride_sit, call, point, light_taper, wave, nod, shake_head, cheer,
paint; **hour-light (M3 adds them to the list): kneel_kindle_match, kneel_kindle_lens,
blow_lantern, pinch_taper, reach_up_lamp**.

**Lokum (`companion_clip_names`):** idle, walk, trot, turn, hide, hidden, unhide, crane, sleep,
wake, stretch, sit, push, pack_ride, hop_off, ride_sit, light_offer; **hour-light: settle_bloom,
rise_lower, flame_sneeze, crane_flicker** (crane_flicker is no longer used for hints: hints are
attention only, DIRECTOR_NOTES; it may stay as an idle).

**Clip events:** `footstep_l`, `footstep_r`, `land`, `contact`, `chime`, `ratchet`, `bell`,
`call`; **new: `strike` (the match or lens beat, 0.3 s), `catch` (the wick catches, 0.7 s),
`bloom` (1.1 s)** — when present they time the kindling beat's sounds, else the beat's fixed
times are used. Other names are forwarded as `<rig>_<event>` one-shots if such a sound exists.

**Rig sockets:** `hand_r`, `hand_l`, `back`, `head_top`, `lantern`, `hip` (drawing only: gameplay
flame points are fixed offsets, R3.1). **Part sets:** `hat` (`straw`, `cold`); `glass` on the stick
rig (seven band variants) is a fallback for platforms without tint; the contract is the tint.

Actors use any clip names their data references (the validator checks them).

---

## 10. UI image ids

`glyph_kb_<key>` / `glyph_pad_<button>`, `icon_<name>`, `astrolabe_ring`, `astrolabe_sun`,
`astrolabe_moon`, `astrolabe_tick`, **`astrolabe_rim`, `astrolabe_socket`, `astrolabe_selector`,
`glyph_updown`, `ui_flame`, `ui_match`, `ui_lens`**, `bubble_frame`, `thought_frame`,
`journal_page`, `journal_map`, `map_dot_<chapter>`, `postcard_<chapter>`, `sketch_<id>`,
`lens_<id>`, `lens_empty`, `title_ornament`, **`notebook_page`, `notebook_continue`**. M4 keeps the
list in `st_ui.h`; missing images are labelled boxes.

---

## 11. File ownership table

Every file has exactly one owner. Owners edit freely; anyone else proposes changes in
`native/INTEGRATION_NOTES.md` (or makes the smallest additive change and records it there).
Headers are contracts: a public signature change is logged there **before** others depend on it.

| File | Owner | State (2026-11-27, after the delta) |
|---|---|---|
| `Core/st_math`, `st_coords`, `st_str`, `st_rng`, `st_log`, `st_json`, `st_curve` (.h/.cpp) | ARCH | implemented; frozen signatures (shell, maquette) |
| `Core/st_types.h`, `Core/st_platform.h` | ARCH | contract (`EntityKind::Page`, `AudioBus::Voice`, Settings voice fields) |
| `Core/st_frame.h` | ARCH | contract (pools, motes, tint, dressing, joints, feedback) |
| `Core/st_frame_dump.h/.cpp` | ARCH | implemented (all new fields) |
| **`Core/st_hourlight.h/.cpp`** | **ARCH** | **implemented, 26 tests** |
| `Core/st_expr.h/.cpp` | M1 | name tables and signatures by ARCH (new functions/builtins); compiler/evaluator M1 |
| `Core/st_chapter.h` | M1 | contract written by ARCH |
| `Core/st_chapter_load.cpp` | M1 | lookups, `find_flame`, `find_place`, `flame_pool_id`, action names by ARCH; loader stub |
| `Core/st_catalog.h/.cpp` | M1 | contract (lens notes, `hour_light`); stub |
| `Core/st_rules.h/.cpp`, `st_bind.h/.cpp`, `st_puzzle.h/.cpp`, `st_validate.h/.cpp` | M1 | contract updated; stubs |
| `Core/st_mood`, `st_sky`, `st_rig`, `st_anim` | M2 | done |
| `Core/st_rail`, `st_player.h`, `st_companion.h`, `st_actors.h`, `st_props.h`, `st_items.h`, `st_camera`, `st_audio.h`, `st_particles`, `st_world`, `st_game` | M3 | contract (`World`, `Game`) updated; stubs. `st_rail`/`st_player` UNDER REDESIGN |
| `Core/st_ui.h/.cpp`, `st_text`, `st_loc`, `st_save` | M4 | contract (`UiInput` astrolabe, prompt, notebook) updated; stubs / helpers |
| `native/Makefile`, `native/lint_core.py`, `native/tests/st_test.h`, `test_main.cpp` | ARCH | |
| `native/tests/test_{math,str,rng,json,curve,contracts,data,hourlight}.cpp` | ARCH | |
| `native/tests/test_expr.cpp` | M1 | |
| `native/tests/test_{mood,sky,rig,anim}.cpp` | M2 | |
| `native/tests/test_<module>.cpp` (new) | module owner | one file per module |
| `native/sim/st_sim.cpp` | M3 | script parser and `--check-data` by ARCH (new verbs) |
| `native/tools/gen_{sandbox,sandbox_hour,calibration,schemas}.py`, `jsonfmt.py`, `validate_schemas.py`, `puzzle_reference.py` | ARCH | `gen_stick.py` retired (stale; kept as history) |
| `native/tools/gen_stick_puppet.py`, `st_puppet_dump.cpp` | M2 | |
| `native/INTEGRATION_NOTES.md` | everyone | append-only |
| `docs/CORE_ARCHITECTURE.md`, `docs/DATA_FORMATS.md`, `docs/design/SLICE_ASSETS.md` | ARCH | others propose via notes |
| `Content/Sunturn/Data/{game,assets,audio,sky_presets}.json` | ARCH (samples) | content teams extend; cozykit merges its own ids into assets.json |
| `Content/Sunturn/Data/chapters/{sandbox,sandbox_hour,calibration}.json`, `solutions/*` | ARCH | generated by `native/tools/gen_*.py` |
| `Content/Sunturn/Data/loc/*.json` | M4 (format), content (strings) | |
| `Content/Sunturn/Data/rigs/stick.json`, `clips/stick.json` | M2 | |
| `pipeline/schemas/*` | ARCH | generated by `gen_schemas.py` |
| `pipeline/ui/` | M4 | |

New files: a module owner may add `.cpp` files for their module and private headers named
`st_<module>_impl.h` that no other module includes.

---

## 12. Working rules for module engineers

- `make -C native JOBS=2 test` must pass in all configurations before you hand over (lint runs
  first). On this shared machine use `JOBS=2` and `nice -n 5`.
- Every public function you implement gets a test; every MECHANIC rule you implement gets a test
  that names it (R4.2, K3 …).
- Include every std header you use directly; explicit casts at every narrowing; no shadowing;
  `st::min_of/max_of`; numbers via `st_str.h`; no ALL_CAPS identifiers (enumerators included:
  `BeamPlane::Upright`, not `XY`).
- Log once per problem, never per frame.
- If you need a contract change: append to `native/INTEGRATION_NOTES.md`, make it compile for
  everyone (update stubs), keep the tree green.

---

## 13. Design risks (for the director)

1. **Unreal compile of untested code.** MSVC with warnings as errors may still reject what g++,
   clang and libc++ accept. Lint and six configurations reduce, not remove, the risk.
2. **Puzzle numbers depend on the sun model** (frozen formula, DATA_FORMATS 3.4).
3. **The movement redesign (ACTION.md) reaches into the validator.** V3, V7, V11 and the rail
   reachability under V14/V18 assume "where Lale can stand" = points on rail segments. They are
   phrased against a *stand set* supplied by the movement model (DATA_FORMATS 6.2); once Lale can
   jump, the stand set becomes "reachable ground under the platformer physics", which needs its
   own reachability search (jump arcs, bounce chains) — the single biggest rework of the delta.
4. **Hour-light readability is unproven** until S0 passes (CORE_DELTA 6). The core design does
   not depend on its outcome, but chapter data does.
5. **Edge jitter.** Two authored anchors of the vertical slice sit within 0.2 m of a delivery's
   edge (DATA_FORMATS appendix B, items 9–10); V18 will flag them; the designers must move them.
6. **Hysteresis is per owner only.** A non-owner pool must satisfy the entry threshold to take
   over; this is stable and cheap but means two overlapping equal pools hand an anchor over at
   the switch margin, not at an edge. Tested; watch it in play.
7. **Quiet flips with the sky.** A pool's quietness has no hysteresis: turning the sky slowly
   across `pool hour ± 0.25 h` switches motes and voice at once. Presentation fades
   (`strength`) hide it; the rules are unaffected (results latch).
8. **Checkpoint completeness.** Restoring mid-cutscene is not supported; checkpoints only between
   action lists. A notebook page open at a checkpoint is closed on restore.
9. **Text approximation vs real fonts**; layouts need 15 % slack; the notebook's handwriting font
   must cover Turkish (the `hand` font does: `fonts/FONTS.txt`).
10. **Performance budget** unmeasured until M3 lands (`st_sim --bench`); the resolver alone is
    ≤ 9 600 distance tests per recompute.
11. **The S0 / slice pictures are in the old look** (CORE_DELTA 9.7): they test the cue, not the look.
