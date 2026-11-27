# SUNTURN — Core Architecture

Binding for everyone who writes code in `Sunturn/Source/Sunturn/Core/` (namespace `st`), in the
Unreal shell, in `native/`, or in the Blender previz. Companion documents: `docs/TECH_SPEC.md`
(the hard rules, §4.1 above all), `docs/DATA_FORMATS.md` (every file format and the rules
reference). When this document and a header disagree, the header is wrong — fix it and log the
change in `native/INTEGRATION_NOTES.md`.

---

## 1. Principles

1. **The core is the game.** Every decision (movement, puzzles, time, sky, animation, camera,
   UI layout, what sounds) is made in portable C++17 that compiles unchanged with g++, clang,
   libc++ and MSVC. The platforms only *show* the `FrameView` and *obey* events.
2. **Data, not code, makes chapters.** A chapter is a JSON file. No chapter-specific C++ exists
   anywhere. New mechanics become a new action kind (cheap), a new expression function (cheap)
   or, rarely, a new puzzle evaluator — never a chapter `if`.
3. **Few concepts.** Everything that changes during play is one of: a *variable* (a float),
   an *item location*, a *prop pose*, an *actor/companion/player state*, or *time `t`*.
   Everything that reacts is a *binding* (a declarative function of variables and the hour) or
   an *action list* started by a *trigger*, an *interactable*, a *slot*, a *portal* or a *ride*.
4. **Determinism.** Fixed 1/120 s sub-steps, seeded `st::Rng` streams, no wall clock, no
   threads. Same inputs → same frames, bit for bit on one compiler.
5. **No dynamic allocation in steady state** where practical: tables are sized at chapter load,
   `FrameView` vectors are cleared and refilled (capacity kept), fibers come from a fixed pool.
6. **Fail soft.** Bad data is rejected at load with `file:line:col` messages; at runtime nothing
   asserts or aborts — unknown clips fall back to `idle`, missing assets become boxes, missing
   loc keys show `[key]`, and each problem is logged once.

---

## 2. Module map

Owner tags: **ARCH** (core architect), **M1** (data + expressions + rules + puzzles),
**M2** (sky + puppet animation), **M3** (world: rail, player, companion, actors, props, items,
camera, audio director, particles, Game facade, st_sim), **M4** (UI, localisation, save, UI
rasteriser). The full per-file table is §10.

**Foundations — `st_math`, `st_coords`, `st_str`, `st_rng`, `st_log`, `st_json`, `st_curve` (ARCH).**
Plain value types (`Vec2`, `Vec3`, `Quat`, `Mat3`, `Xform`, `Color`), wrap-aware hour helpers
(`hour_of`, `hour_between`, `hour_delta`), and the only scene→Unreal / scene→Blender conversions
(`to_ue_pos`, `to_ue_quat`, `to_blender_quat` …, unit-tested against the matrix form). Locale-free
ASCII helpers and number parse/format (never `strtod`/`printf`), UTF-8 helpers, PCG32 `Rng` and
value noise, a `Log` that forwards to the platform's `LogSink`. A strict JSON DOM parser
(iterative, depth-limited, line/column on every value, duplicate keys rejected) with a writer, a
streaming writer, and `json::Fields`/`json::Diag` — the field reader every loader uses so unknown
keys are reported as typos. Curves: easing set, `Track` (step / linear / monotone cubic, cyclic
period for hour tracks that wrap midnight), `ColorTrack`, arc-length `Polyline`,
`smooth_damp` (critically damped) and springs.

**Shared vocabulary — `st_types`, `st_platform`, `st_frame`, `st_frame_dump` (ARCH).**
`EntityRef`/`Index`/`StrId`/`ExprId`/`ListId`/`VarId`, `RailPos`, `Who`, `PromptKey`.
The platform contract: `FileLoader`, `LogSink`, `TextMeasure`, `InputState` (+`Button`),
`Settings`, `LaunchOptions`, `AudioCmd`, `PlatformCmd`. `FrameView` (§4) and its JSON dumps for
the previz and the UI rasteriser.

**Data — `st_catalog`, `st_chapter` (+`st_chapter_load.cpp`), `st_mood` (M1, M2 for mood).**
`Catalog` loads `assets.json`, `audio.json`, `game.json`, `sky_presets.json`. `Chapter` is the
immutable, fully resolved in-memory chapter: every id is turned into an index at load, every
expression is compiled, every action is a flat `Action` record. One id namespace per chapter.
`st_mood` names the keyframable sky fields (a data contract) and default values.

**Expressions — `st_expr` (M1).** The rules language (DATA_FORMATS §R): compiled once to a
postfix program with resolved variable ids and entity references; evaluated with a fixed small
stack, no allocation. World-dependent functions (`at`, `holding`, `weight`, `dist`, `state` …)
are answered by a `WorldQuery` interface the world implements.

**Rules — `st_rules`, `st_bind` (M1).** The variable table (plain, computed in topological
order, integrators, evaluator outputs, item flags, automatic variables), triggers (rising-edge,
optional delay and re-arm), interactable bookkeeping (availability, needs, once), hints, and the
**action runner**: a fixed pool of fibers running action lists with waits and parallel blocks —
it is also the cutscene system. Flow/variable actions run inside rules; every other action goes
to the world through `RuleHost::start_action`, which returns a task handle the fiber waits on.
`st_bind` evaluates *bindings* — "any numeric parameter bound to a curve over the hour or over an
expression", with optional smoothing — for every module that has bindable parameters.

**Puzzles — `st_puzzle` (M1).** Evaluators that turn world state into output variables:
shadow (gnomon tip + light → shadow point on a plane, on-target), beam (2D ray in the play
cross-section, sun-bound sources with an acceptance window, stepped mirrors, conditional blockers,
targets, ≤ 8 bounces; emits `BeamView`s), sequence (ordered tokens, reset on wrong), gears
(pegs = slots, tooth counts, mesh test, drive→output ratio and angles). Weight plates and zones
are expression functions; water, embers, tides and wind are variables + bindings + integrators.

**Validation — `st_validate` (M1).** Static softlock proof: reachability, portals, ride paths,
item sources and consumers, gate classification (time-only vs state), completion reachable. The
dynamic half is `st_sim` (solution playthrough + random soak).

**Sky — `st_sky` (M2).** Sun/moon direction from the chapter's `BodyPath` (side-view friendly
arc), every mood field from preset+override keys as cyclic monotone-cubic tracks, wind = base +
gust noise, then sky bindings. Fills `SkyView`. The shadow and beam evaluators use the same
`body_direction()` so puzzles and lighting can never disagree.

**Puppets — `st_rig`, `st_anim` (M2).** Rig and clip formats (rigid parts on joints, part sets
with variants, sockets, spring chains, per-clip events) and the `Puppet` runtime: base layer
cross-fades, upper-body layer, look-at, breathing, lean, springs with wind, 12 fps quantisation,
one world transform per part.

**World — `st_rail`, `st_player`, `st_companion`, `st_actors`, `st_props`, `st_items`,
`st_camera`, `st_audio`, `st_particles`, `st_world` (M3).** `World` owns all runtime state of a
loaded chapter and implements `RuleHost`. Rail graph queries, movement, junction choice and
path-finding; Lale's locomotion state machine (code, clip contract §8); Lokum (follow trail,
pack, send/stay spots, flame, hint walking); actors (hour schedules, scripted commands,
reactions); props (poses, tweens, parenting, bindings) and lights; items and slots (one in hand,
never lost); interaction focus; camera director; audio director; particle emitters + CPU
fallback particles.

**Facade — `st_game` (M3).** `Game` — the only class the platform talks to (TECH_SPEC 4.2),
pimpl so the shell includes one header. Owns `Catalog`, `Loc`, `SaveData`, `Ui`, the `World`,
the fixed-step accumulator and the `FrameView`.

**UI — `st_ui`, `st_text`, `st_loc`, `st_save` (M4).** UI widgets and menus into the draw list
(virtual 1920×1080), text measurement (platform callback or deterministic approximation) and
wrapping, localisation tables with fallbacks, the save file text format. The PIL rasteriser
(`pipeline/ui/`) is M4's tool that renders `dump_ui_json` output.

**Harness — `native/` (ARCH; `sim/` M3).** Makefile (6 configurations), lint, unit tests,
`st_sim`.

Dependency direction (no cycles; a header never includes a `.cpp`-private header):

```
foundations  ←  types/platform/frame  ←  mood, expr  ←  chapter, catalog  ←  bind, rules, puzzle,
validate, sky, rig  ←  anim  ←  rail, camera, particles  ←  world  ←  game ;  loc, text ← ui ;
json ← save
```

---

## 3. Frame lifecycle

```
Game::init(hooks, settings, save_text, launch)
  Catalog::load (assets, audio, game, sky presets) · Loc::load (tr, en) · save_from_text
  · Ui::init · rigs/clips for player and companion are loaded lazily per chapter
Game::load_chapter(id)                 ("" = save checkpoint or game.json "first")
  read chapters/<id>.json → load_chapter_json → validate_chapter (errors block) →
  World::init: RailGraph, Rules (variables), Puzzles, Sky, actors/props/items/slots state,
  Puppets (rigs+clips), Camera, Audio, Particles → restore checkpoint snapshot if continuing →
  FrameView: names reset (names_revision++), statics rebuilt (static_revision++), camera.cut = true
Game::update(dt, input)                once per rendered frame
  dt = clamp(dt, 0, 0.25); accumulator += dt
  UI first: menus (pause/journal) consume input; if a menu is open the world does not step
  while accumulator >= 1/120:          (input edges only on the first sub-step)
    World::step(1/120):
      1  time      astrolabe raise/turn → t (inertia, arc clamp; fixed/loop modes); hour = t mod 24
      2  sky       Sky::update; sun/moon directions; builtins (hour, t, sun_elev, sun_x/y …)
      3  gates     segment_open[] from open_if expressions
      4  player    locomotion state machine (input unless locked); rides; portals; hop arc
      5  companion follow/pack/sent/stay/hint; companion interactables on arrival
      6  actors    schedules, scripted moves, reactions
      7  props     tweens; then items/slots resolve positions
      8  rules     update_variables (computed → integrators) → Puzzles::update (outputs)
                   → update_triggers → run_fibers (actions → RuleHost::start_action)
      9  focus     nearest available interactable / item / slot / portal / spot / Lokum
     10  camera, audio director, particles (deterministic, seeded)
    accumulator -= 1/120
Game::frame()                          builds FrameView (no simulation)
  bindings applied to props/lights/emitters/sky/actors with the current values · puppets
  sampled and emitted · beams/gears from puzzles · UI draw list from UiInput · debug lines
Game::drain_events(audio, platform)    one-shots and platform commands accumulated since last drain
```

Order matters and is fixed: anything written in step *n* is visible to steps > *n* in the same
sub-step and to everything in the next sub-step. Actions started by a trigger in step 8 take
effect in the world on the same sub-step (start_action is immediate), their *completion* is seen
by the fiber on the next sub-step.

---

## 4. The FrameView contract

All of `st_frame.h`. Scene space S (metres, +X right, +Y up, +Z into the screen). Colours linear
RGB except UI (sRGB, straight alpha). "Consumers": **U** = Unreal shell, **B** = Blender previz
(reads the JSON dump), **R** = UI rasteriser (PIL), **S** = st_sim/tests.

### 4.1 Header fields
| Field | Type / units | Meaning | Consumers |
|---|---|---|---|
| `frame_index` | uint64 | increments per `update` | U B S |
| `chapter` | id | loaded chapter, "" before any | U B S |
| `t` | hours | continuous chapter time (may exceed 24) | B S |
| `hour` | [0,24) | `t mod 24` | U (overlay) B S |
| `paused` | bool | a menu is open, world frozen | U (pause audio ducking optional) |
| `names_revision`, `names` | uint32, string[] | NameId table (asset ids, sound ids, image ids, emitter kinds, rig ids). Append-only within a chapter; revision changes when appended or reset. | U B R |
| `static_revision`, `statics[]` | | rebuild static meshes only when the revision changes | U B |
| `debug[]` | UTF-8 lines | F1 overlay text (empty unless enabled) | U |

### 4.2 Scene
| Field | Contents |
|---|---|
| `StaticPlacement` | `asset` NameId · `xform` (pos m, rot quat, scale) · `layer` (Fore/Play/Close/Mid/Distant) · `cast_shadows`. U: one instanced static mesh component per asset, instances per placement. |
| `DynamicInstance` | stable `id` · `asset` · `xform` · `visible` · `emissive` (multiplier of the asset's `emit_*` material strength, 0 = dark) · `opacity` 0..1 (no translucency → treat < 0.5 as hidden) · `cast_shadows`. U: one static mesh component per id, kept across frames. |
| `PuppetView` + `puppet_parts[first_part .. +part_count]` | stable `id` (player 1, companion 2, actors 100+index) · `rig` · `visible` · `root` (world pos). Each `PuppetPart`: `asset`, world `xform`, `visible`, `emissive`. `part_count` is constant while the chapter is loaded (hidden variants have `visible=false`), so components can be created once. |
| `LightView` | stable `id` · `kind` Point/Spot · `pos` · `dir` (unit, spot axis) · `color` (linear, unit brightness) · `intensity_cd` (candela; 0 = off) · `radius_m` (attenuation) · `inner/outer_cone_deg` (half angles) · `source_radius_m` · `shadows`. U: point/spot light components with intensity units set to candelas. |
| `BeamView` | `id` · `a`,`b` segment ends · `width_m` · `color` · `intensity` (nits). U: a scaled cylinder with an unlit emissive material (or the glow enhancement). |
| `EmitterView` | `id` · `kind` (NameId of a kind string: dust, snow, embers, steam, mist, petals, leaves, fireflies, moths, smoke, sparks, rain, birds) · axis-aligned box `center`/`half_extent` · `rate` (/s) · `lifetime_s` · `size_m` · `color` (alpha = opacity) · `emissive` (nits) · `velocity` · `wind_response` (× `sky.wind`) · `burst` (extra particles this frame). U: GPU sprites when the enhancement exists. |
| `CpuParticle` | `emitter` id, `pos`, `size_m`, `color` — at most 512, deterministic; U draws them with instanced spheres/quads when GPU particles are unavailable; B renders them. |

### 4.3 Sky (`SkyView`, TECH_SPEC 7)
| Field | Units | Unreal mapping (suggested) |
|---|---|---|
| `sun_dir`, `moon_dir` | unit vector *toward* the body | directional light rotation: light travels along `-dir` (convert with `to_ue_dir`) |
| `sun_elevation_deg`, `moon_elevation_deg` | degrees | hide a light below −5° |
| `sun_lux`, `moon_lux` | stylised lux (noon 10) | directional light intensity (lux), scaled by the shell's global factor |
| `sun_color`, `moon_color` | linear | light colour |
| `sun_disc_scale` | × | sky atmosphere sun disc |
| `moon_phase` | 0 new, 0.5 full | moon material / disc |
| `zenith_color`, `horizon_color` | linear | sky dome tint / atmosphere scattering tint |
| `sky_light_intensity`, `sky_light_tint` | ×, linear | SkyLight intensity and colour (real-time capture) |
| `fog_density`, `fog_height_falloff`, `fog_base_height_m`, `fog_start_m`, `fog_color` | /m, /m, m, m, linear | ExponentialHeightFog |
| `fog_volumetric`, `fog_albedo` | 0..1, linear | volumetric fog scattering distribution / albedo |
| `cloud_coverage`, `cloud_density`, `cloud_color`, `cloud_speed` | 0..1, 0..1, linear, m/s | volumetric cloud (optional) or dome |
| `star_visibility`, `aurora`, `aurora_color_a/b` | 0..1 | sky dome enhancement |
| `wind`, `gust` | m/s vector, 0..1 | foliage sway material parameter, particles |
| `exposure_bias_ev` | EV | post-process exposure compensation (auto exposure clamp narrow) |
| `grade_temperature_k`, `grade_tint`, `grade_saturation`, `grade_contrast`, `grade_gain`, `grade_shadow_tint`, `grade_highlight_tint` | K, −1..1, ×, ×, ×, add, add | post-process white balance + colour grading |
| `bloom_intensity`, `bloom_threshold`, `vignette`, `grain` | | post-process |

### 4.4 Camera (`CameraView`)
`pos`, `target` (look-at; up = +Y), `fov_v_deg` (vertical; Unreal's FOV is horizontal:
`h = 2·atan(tan(v/2)·aspect)`), `focus_distance_m`, `aperture_fstop`, `sensor_width_mm`
(DOF: large virtual sensor = miniature look), `letterbox` (bars are drawn by the UI list),
`clip_start_m`, `cut` (true on jumps: reset temporal AA / motion blur / eye adaptation).

### 4.5 UI (`UiList`)
Virtual canvas 1920×1080, origin top-left, +y down. The platform scales uniformly to fit the
window (letterboxing the remainder) and draws commands in order:
`Rect` (filled if `thickness`=0 else outline) · `RoundRect` (+`radius`) · `Line` (`x,y→x2,y2`) ·
`Arc` (centre `x,y`, `radius`, `a0..a1` degrees, 0 = +x, clockwise on screen) · `Circle` ·
`Image` (`image` NameId in rect `x,y,w,h`, rotated `angle_deg` about its centre, tinted by
`color`) · `Text` (UTF-8 at `text_offset/length` in `UiList::text`, `font` Title/Ui/Hand,
`size_px` em size, `align` Left/Center/Right relative to `x`, `y` = top of the line box,
`letter_spacing_px`, `color`) · `ClipPush`/`ClipPop`. Colours sRGB straight alpha. Missing images
→ a tinted box with the id written in it. Fonts: `Data/fonts/{title,ui,hand}.ttf`.

### 4.6 Audio (`AudioView` + `AudioCmd` events)
`music` (NameId, −1 = silence), `music_serial` (when it changes start the track from the top),
`music_gain`; `loops[]` (stable `id`, `sound`, `bus`, `positional`, `pos`, `radius_m`, `gain`,
`pitch`) — the platform diffs by id: start new ids, stop missing ids, ramp gain over ~0.1 s;
bus volumes (`bus_master` × `bus_music|ambience|sfx`); `listener` position. One-shots arrive as
`AudioCmd` from `drain_events` with catalogue gain and pitch variance already applied. The core
never asks the platform to cross-fade by name: it ramps `gain` itself.

### 4.7 Events (`drain_events`)
`AudioCmd` (above) and `PlatformCmd`: `WriteSave` (text = whole save file; write atomically to
`Saved/SunturnSave.json`), `ApplyQuality` (1..4), `Quit`, `ChapterLoaded` (id), `Diagnostics`.

---

## 5. Platform integration guide

### 5.1 Unreal shell (`Sunturn/Source/Sunturn/Shell/`)
Implement exactly this, nothing more:
1. **Boot.** Locate `Content/Sunturn/Data`; build `PlatformHooks`: `load_file` reads
   `<data>/<path>` as bytes (`FFileHelper::LoadFileToArray`), `log` → `UE_LOG`, `measure_text`
   via Slate font measure (optional). Read `Saved/SunturnSave.json` (may be missing) → `Game::init`.
   Command line → `LaunchOptions` (`-SunturnChapter=`, `-SunturnHour=`, `-SunturnSafe`).
   `Game::load_chapter(launch chapter or "")`.
2. **Tick.** Poll keys (GAME_BIBLE 4 table) into `InputState`: `down` = held now, `pressed` =
   went down since the previous poll; `move_x/move_y` from A/D/W/S/arrows/left stick;
   `turn` from A/D or stick while Tab/LT is held; `turn_notches` from the mouse wheel; `device`
   = last used. `Game::update(DeltaSeconds, input)`.
3. **Apply `FrameView`.** Names: on `names_revision` change resolve new NameIds through
   `gen_manifest.json` (asset id → mesh path; sound id → sound path; image id → texture path),
   missing → placeholder cube scaled to `assets.json` bounds (or 0.5 m) + one log line.
   Statics on `static_revision` change. Dynamics/puppet parts/lights/beams by stable id.
   Transforms: `to_ue_pos`, `to_ue_quat`, `to_ue_scale` — never re-derive. Sky rig, post
   process, camera (§4.3–4.4). Particles: GPU sprites if the enhancement compiled, else
   `particles[]` as instanced spheres. HUD: draw `ui` with Canvas (§4.5).
4. **Audio.** Music component (restart on `music_serial`), one component per loop id, one-shot
   `PlaySoundAtLocation`/`PlaySound2D` per `AudioCmd`, bus volumes from `AudioView`.
5. **Events.** `drain_events`: write saves, apply quality (scalability + Lumen), quit.
6. **Shell keys.** F1 toggles `Settings::debug_overlay` (core draws), F2 quality, F5
   `Game::reload_data()`, F9 writes `Game::diagnostics()` + shell facts to
   `Saved/SunturnDiagnostics.txt`.
7. **Never** decide gameplay, never parse chapter JSON, never compute sun angles.

### 5.2 Blender previz (`pipeline/previz/`)
Input: `st_sim --chapter <id> --dump-at <t,...> --dump-dir <dir>` (or the solution script's
`dump` lines) → one JSON per frame (DATA_FORMATS §D). Build the scene from `statics`,
`dynamics`, `puppets` (each part an object instance of `<asset>.glb`), `lights` (point/spot with
power converted from candela consistently with Unreal: W = cd × 4π / 683 × the shared global
factor), sun/moon (`sun_dir` → sun lamp rotation, strength from lux), world colour from
`zenith/horizon_color`, mist from fog fields, camera from `camera` (vertical FOV, DOF from focus
and f-stop with the given sensor width), beams as emissive cylinders, CPU particles as small
spheres. Convert with `to_blender_*` semantics: `B = (x, z, y)`, `q_B = (−x, −z, −y, w)`.
Render the UI dump on top with the M4 rasteriser when a UI preview is wanted.

### 5.3 st_sim
`native/build/st_sim` — `--check-data` (implemented), `--solve`, `--solve-all`, `--soak`,
`--dump-at` (M3). The solution-script interpreter drives `Game` through `InputState` only (plus
`Game::navigate_input` for `goto` and `Game::eval` for expectations), so a script that passes in
the sim passes with real input.

---

## 6. Memory and ownership rules

- `Game` owns everything through `GameImpl` (pimpl). `World` owns all runtime state of one
  chapter; it is destroyed and rebuilt on `load_chapter`. The `Chapter` is immutable after
  load and outlives the `World` built from it.
- Modules hold `const Chapter*` / `const Catalog*` pointers set at init; never strings or ids
  that need lookup at runtime. Cross-references are `Index` into chapter tables.
- Plain structs, public data for state (`PropState`, `ActorState` …) owned in `std::vector`s
  sized at load; behaviour in free functions or small classes. No inheritance except the two
  interfaces `WorldQuery`/`RuleHost` (and `SymbolResolver` at load). No `new`/`delete`;
  `std::unique_ptr` only for the pimpl.
- No file-scope objects with dynamic initialisation; `constexpr` tables only.
- Steady state does not allocate: `FrameView` vectors keep capacity; fibers are a fixed pool of
  64; CPU particles reserved to 512; strings appear only at load, in logs and in the UI text pool.
- Callbacks into the platform (`load_file`, `log`, `measure_text`) are synchronous and must not
  call back into `Game`.
- Pointers into vectors are never kept across a step that may resize them.

---

## 7. Rules and the world (the division of labour)

- **Variables** (`Rules`) are the single source of puzzle truth. Plain variables are written
  only by actions; computed/integrator/output variables only by their evaluators.
- **Actions** (`Action` records in `Chapter::actions`) are executed by `Rules::run_fibers`.
  Flow and variable actions run inside rules; all others go to `World::start_action`, which
  returns 0 (done) or a task handle; the fiber waits on it unless `"async": true`.
- **Queries** (`at`, `holding`, `weight`, `state`, `dist`, `done` …) go to `World::query`.
- **Interaction**: the World picks the focus (nearest available target in front of Lale within
  its radius; interactables via `Rules::interactable_available`), shows the prompt via UI input,
  and on press calls `Rules::use_interactable`; it consumes items when `keep` is false; items,
  slots, portals, spots and lighting a taper at Lokum are world-native interactions.
- **Progress** (`Rules::progress_serial`) feeds Lokum's 45 s hint timer.
- **Checkpoints** snapshot Rules (variables, trigger/interactable counters, finished scripts)
  plus World (player/companion rail position and mode, item locations, slot contents, prop
  poses, actor overrides, `t`). A checkpoint is only taken when no other fiber is mid-list
  (the action waits for that), so the snapshot is complete.

---

## 8. Clip contract

Code-driven puppets request clips by name; rig/clip authors must provide them (missing → the
code falls back to `idle` and logs once; `st_sim --check-clips` lists gaps). Variant lookup:
`<name>_<variant>` first (variant `cold` in snow chapters), then `<name>`.

**Lale (`player_clip_names` in `st_player.h`):** idle, idle_hum, idle_look, walk, hurry, turn,
start, stop, hop, carry_idle, carry_walk, carry_hurry, carry2_idle, carry2_walk, reach,
reach_low, reach_high, pick_up, put_down, give, push, pull_hold, crank, astrolabe_raise,
astrolabe_hold, astrolabe_turn, astrolabe_lower, stairs_up, stairs_down, ladder, door_enter,
sit, ride_stand, ride_sit, call, point, light_taper, wave, nod, shake_head, cheer, paint.

**Lokum (`companion_clip_names` in `st_player.h`):** idle, walk, trot, turn, hide, hidden,
unhide, crane, sleep, wake, stretch, sit, push, pack_ride, hop_off, ride_sit, light_offer.

**Clip events** the code listens to: `footstep_l`, `footstep_r` (footstep sound from the
segment's `surface`), `land`, `contact` (interaction actions fire at this frame if present,
else after `interact_lock`), `chime`, `ratchet` (astrolabe sounds), `bell` (Lokum's bell),
`call`. Other event names are forwarded to the audio director as `<rig>_<event>` one-shots if
such a sound id exists.

**Rig sockets** the code uses: `hand_r` (held item), `hand_l`, `back` (pack: Lokum rides here,
`carry: back` items), `head_top`, `lantern` (Lokum's candle light and flame), `hip` (astrolabe).
**Part sets**: `hat` (variants `straw`, `cold`); chapters choose with `meta.outfit`.

Actors use any clip names their data references (validator checks they exist in the clip set).

---

## 9. UI image ids

`glyph_kb_<key>` / `glyph_pad_<button>` (keys: e, q, w, s, tab, space, shift, esc, j; pad:
x, y, a, b, lt, rb, lb, start, view), `icon_<name>` for every `icon` used in data (prompts,
bubbles, items), `astrolabe_ring`, `astrolabe_sun`, `astrolabe_moon`, `astrolabe_tick`,
`bubble_frame`, `thought_frame`, `journal_page`, `journal_map`, `map_dot_<chapter>`,
`postcard_<chapter>`, `sketch_<id>`, `lens_<id>`, `lens_empty`, `title_ornament`. The UI emits
them; M4 keeps the list in `st_ui.h`; the asset team provides PNGs; missing ones are boxes.

---

## 10. File ownership table

Every file has exactly one owner. Owners edit freely; anyone else proposes changes in
`native/INTEGRATION_NOTES.md`. Headers are contracts: an owner changing a public signature logs
it there **before** others depend on it.

| File | Owner | Notes |
|---|---|---|
| `Core/st_math.h/.cpp` | ARCH | implemented |
| `Core/st_coords.h/.cpp` | ARCH | implemented, tested vs matrix form |
| `Core/st_str.h/.cpp` | ARCH | implemented |
| `Core/st_rng.h/.cpp` | ARCH | implemented (PCG32 reference values tested) |
| `Core/st_log.h/.cpp` | ARCH | implemented |
| `Core/st_json.h/.cpp` | ARCH | implemented |
| `Core/st_curve.h/.cpp` | ARCH | implemented |
| `Core/st_types.h` | ARCH | |
| `Core/st_platform.h` | ARCH | platform contract |
| `Core/st_frame.h` | ARCH | FrameView contract |
| `Core/st_frame_dump.h/.cpp` | ARCH | implemented (also defines `name_of`) |
| `Core/st_expr.h/.cpp` | M1 | name tables final (ARCH); compiler/evaluator stubbed |
| `Core/st_chapter.h` | M1 | contract written by ARCH |
| `Core/st_chapter_load.cpp` | M1 | lookups + action names final; loader stubbed |
| `Core/st_catalog.h/.cpp` | M1 | stub |
| `Core/st_rules.h/.cpp` | M1 | stub |
| `Core/st_bind.h/.cpp` | M1 | stub |
| `Core/st_puzzle.h/.cpp` | M1 | stub |
| `Core/st_validate.h/.cpp` | M1 | stub |
| `Core/st_mood.h/.cpp` | M2 | field-name table final (ARCH) |
| `Core/st_sky.h/.cpp` | M2 | stub |
| `Core/st_rig.h/.cpp` | M2 | lookups implemented; parsers stubbed |
| `Core/st_anim.h/.cpp` | M2 | stub |
| `Core/st_rail.h/.cpp` | M3 | stub (geometry queries work) |
| `Core/st_player.h` (+ `.cpp` when added) | M3 | clip contract lists |
| `Core/st_companion.h` (+ `.cpp`) | M3 | |
| `Core/st_actors.h` (+ `.cpp`) | M3 | |
| `Core/st_props.h` (+ `.cpp`) | M3 | |
| `Core/st_items.h` (+ `.cpp`) | M3 | |
| `Core/st_camera.h/.cpp` | M3 | `default_camera_view` implemented |
| `Core/st_audio.h` (+ `.cpp`) | M3 | |
| `Core/st_particles.h/.cpp` | M3 | stub |
| `Core/st_world.h/.cpp` | M3 | stub |
| `Core/st_game.h/.cpp` | M3 | stub boots and returns an empty frame |
| `Core/st_ui.h/.cpp` | M4 | primitive helpers implemented |
| `Core/st_text.h/.cpp` | M4 | stub approximation |
| `Core/st_loc.h/.cpp` | M4 | stub |
| `Core/st_save.h/.cpp` | M4 | stub |
| `native/Makefile`, `native/lint_core.py` | ARCH | |
| `native/tests/st_test.h`, `test_main.cpp` | ARCH | |
| `native/tests/test_{math,str,rng,json,curve,contracts,data}.cpp` | ARCH | |
| `native/tests/test_<module>.cpp` (new) | module owner | one file per module, e.g. `test_rules.cpp` |
| `native/sim/st_sim.cpp` | M3 | `--check-data` + script parser by ARCH |
| `native/tools/*` | ARCH | data generators for sample chapters |
| `native/INTEGRATION_NOTES.md` | everyone | append-only |
| `docs/CORE_ARCHITECTURE.md`, `docs/DATA_FORMATS.md` | ARCH | others propose via notes |
| `Content/Sunturn/Data/{game,assets,audio,sky_presets}.json` | ARCH (samples) | content teams extend; schema owned by ARCH |
| `Content/Sunturn/Data/chapters/{sandbox,calibration}.json`, `solutions/*` | ARCH | |
| `Content/Sunturn/Data/loc/*.json` | M4 (format), content (strings) | |
| `Content/Sunturn/Data/rigs/stick.json`, `clips/stick.json` | ARCH placeholder → M2 | |
| `pipeline/schemas/*` | ARCH | |
| `pipeline/ui/` (rasteriser) | M4 | |

New files: a module owner may add `.cpp` files for their module (e.g. `st_player.cpp`) and
private headers named `st_<module>_impl.h` that no other module includes.

---

## 11. Working rules for module engineers

- `make -C native test` must pass in all configurations before you hand over (lint runs first).
- Every public function you implement gets a test in `native/tests/test_<module>.cpp`.
- Include every std header you use directly (lint `iwyu`); explicit casts for every
  narrowing conversion; no shadowing; `st::min_of/max_of`; numbers via `st_str.h`.
- Log once per problem (`Log::warn`), never per frame.
- If you need a contract change: append to `native/INTEGRATION_NOTES.md` (who, what, why),
  make the change compile for everyone (update stubs), and keep the tree green.

---

## 12. Design risks (for the director)

1. **Unreal compile of untested code.** MSVC warnings-as-errors may still find things g++,
   clang and libc++ accept (e.g. C4244/C4267 variants, C4456 shadowing in nested lambdas). The
   lint and six configurations reduce, not remove, this risk; the shell mock-compile cannot
   compile the core with MSVC semantics.
2. **Puzzle numbers depend on the sun model.** Shadow and beam solutions are computed from
   `BodyPath`; if M2 changes the formula, every chapter's puzzle constants move. The formula is
   frozen in DATA_FORMATS §3.4 and in a test; change only with re-validation of all chapters.
3. **Rail junction ambiguity.** Choosing branches by input direction can surprise players at
   three-way nodes; the `priority` field and the "up = away from camera" rule must be tuned on
   the owner's machine. `st_sim goto` uses the same rules, so solutions stay honest.
4. **Softlock proof is partial.** The static validator cannot decide arbitrary expressions; the
   soak test covers the rest probabilistically. Authors should latch puzzle results into
   variables with triggers (the pattern used throughout the walkthroughs).
5. **Single item in hand + swap.** Puzzles that need several items (marionettes, seals) cost
   walking. Acceptable for cozy pacing; watch it in playtests.
6. **Checkpoint completeness.** Restoring mid-cutscene is not supported; checkpoints are only
   taken between action lists. Long cutscenes should end with a checkpoint.
7. **Text approximation vs real fonts.** The deterministic width fallback differs from the real
   fonts; layouts must leave 15 % slack (M4) and the shell should supply `measure_text`.
8. **Performance budget** (< 0.5 ms update+frame for 300 m chapters) is plausible with indexed
   tables and fixed pools but unmeasured until M3 lands; `st_sim --bench` should be added.
