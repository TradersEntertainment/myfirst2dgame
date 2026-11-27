# CORE_STATUS — what the core is tonight, and how to drive it

*Integrator, 2026-11-27 (night); review fixes the same night (§1a). Türkçe özet en altta.* This page is written for the engineer who
wires the Unreal shell to `st::Game` next, from this page alone, and for whoever builds M3b (the
platform body). Binding companions: `docs/TECH_SPEC.md`, `docs/CORE_ARCHITECTURE.md` (step order,
FrameView contract §4), `docs/DATA_FORMATS.md` (data, scripts, dumps), `docs/design/MECHANIC.md`
(rules R1–R15, with the dated `[action, 2026-11-27]` marks), `docs/design/ACTION.md` §2.2 (inputs).

---

## 1. What works (each item was run tonight; see §9 for the exact commands and results)

- **The whole core builds and tests** in six configurations (gcc 17/20, clang 17/20, ASan+UBSan,
  libc++): 289 tests (280 + 9 review regressions tonight), lint clean (self-test 59/59, 77 files,
  0 findings), every core header compiles on its own.
- **Three chapters play to the end headlessly** through `Game` and `InputState` only:
  `calibration`, `sandbox` (the old mechanics sandbox), `sandbox_hour` (the Hour Garden, the
  readability slice). The seven slice frames (and their layer-1 variants) are byte-identical run to
  run and are committed under `Content/Sunturn/Data/slice/`.
- **The hour-light** (MECHANIC R1–R11): flames with hours and kindle serials, the younger gives, fixed
  flames, catch_if / snuff_if, pools with hysteresis, quiet pools, rooms, Lokum's walk/settled reach,
  hint walk, binding smoothing (props, lights and now particle emitters), actors' dwell, motes, pool
  lights, glass tints, pool voices, the debug anchor layer.
- **The action marks that touch what the core already did** (checked tonight, fixed where needed):
  R1.4 the taker of a meeting is kindled on that step (it gets the newest serial); R2.2 the giver
  blooms on the contact step; R3.1 a hand flame's pool counts only while Lale is grounded (new);
  R6.2 no hour changes collision (true in the data; the validator's V11 makes any hour gate on a
  way Lale may walk an **error**, a constant `open_if` excepted; portals keep entry-tested gates); R10 inputs: the Strike acts on press and never puts out, the Cap held 0.6 s within
  1.2 m puts out, a Cap tap pinches the taper (new); K3 holds.
- **UI model, localisation, save, notebook page, journal, astrolabe** (M4), with the glyph table of
  ACTION 2.2 (pad A confirm, X strike, B hands, LB cap; keyboard E hands, J strike, K cap, N book).
- **Sky, mood, rigs, clips, puppets with joint output** (M2): every person and animal is posed by the
  core, the shell only skins.
- **The seam for the action layer** (M3, kept intact): `PlayerBody` (replaceable body), named step
  slots 4a–4d, `Game::request_hold` (hit-stop of N sub-steps), `Game::set_body_factory`,
  `FrameView::feedback` (declared, empty today).

## 1a. The review fixes (2026-11-27, night)

Three reviewers (portability, logic, authoring) attacked the integrated core; every confirmed
defect is fixed with a regression test in `native/tests/test_review_fixes.cpp`:

- **Kindle serials are a monotonic counter** (`World::next_serial_`), continued after the largest
  restored serial on every snapshot restore: after a reload the younger flame still gives (R2.2),
  and any number of kindlings in one step stay ordered.
- **A ride or scripted walk started by the kneel's kindle keeps its mode** when the kneel beat
  ends (it froze Lale in mid-air for good before).
- **The cap held at a lit flame in focus but beyond 1.2 m does nothing** (it pinched the taper).
- **The body guard** (§7): no NaN / inf from a body reaches the camera, Lokum, the hour field or
  the save.
- **A packed Lokum yields the fire focus to a wick her hand flame may meet**: a lamp up a
  player-only ladder can be met (it soft-locked); the rail body's `navigate` climbs a ladder at
  its foot (Up / Down at the node), so `goto` and `meet` cross ladders.
- **The kindle prompt shows beside a hands / Up / companion prompt** (X / J vs B / E are different
  buttons since ACTION 2.2); **UI prompts are projected with the world's own camera** in
  `update()`, not the last `frame()`'s (prompts were at −1000 in st_sim dumps; the `foil` slice
  frame changed only by that).
- **R6.2 as marked is an error** (V11), not a warning.
- **References** (`check_chapter_references`, R1–R3): actor / player / companion rigs, every clip
  named by actions, schedules, reactions, interactables and rides, and the loc keys of the title,
  captions and notebook lines, reported by `st_sim --validate` and `st_validate_data` (warnings).
  `st_sim --validate` now also prints the loader's own warnings (unknown assets, sounds, surfaces).
- **`PlatformHooks::has_image`** installs the UI's image query (§4).
- **Lint** catches unqualified std algorithm / `<cmath>` calls (`adl-std`), `if ((x = y))`
  (`assign-in-cond`, MSVC C4706) and unary minus on unsigned (`unsigned-neg`, C4146).
- **Snapshot hygiene**: `make -C native snapshot-check` (0 s) and `make -C native committed`
  (builds and solves HEAD's own tree) before any commit that names a PC round; `make unity`
  documents why unity builds stay off.
- World's dead hold-edge buffer is gone (Game keeps the edges; §7).

## 2. What is deliberately not done (and who does it)

| Not done | Why / who |
|---|---|
| The platformer body, strike, breath, feedback, karaltı | The feel lab writes `st_body`, `st_feel` (tonight), `st_strike`, `st_breath`, `st_feedback`, `st_karalti` (later) as new core files; plugging them in is **M3b** (§8). Never edited by the core team. |
| MSVC build of the final M3 + tonight's changes | Next PC round. The PC built `abdfe0f` clean; everything after that is unverified on MSVC. |
| Anything seen in the real engine | The shell is wired next, from this page. |
| Sample actor rigs (`sbx_cat`) | Content: the actors fall back to a one-joint placeholder rig and log their missing clips once. |
| A lane graph for actors | They walk straight lines (fine for the sandboxes). |
| `--recover` replaying the solution from the soaked state | Cut (MECHANIC 11.16): it restarts the chapter with the soaked save. |
| `.traps` files | The format is implemented (`solutions/<id>.traps`); no chapter ships one yet. |
| `AudioCmd::sound` as a NameId | One-shot ids are `std::string`: ids longer than 15 bytes allocate (footsteps). Kept: changing it is a platform contract change; do it together with the shell wiring if wanted. |
| Fonts copied into `Data/fonts` | A pending **shell** item (§6). |

## 3. How to drive `st::Game` (the shell's call sequence)

Include `st_game.h` (it brings `st_frame.h`, `st_platform.h`); use `st_coords.h` for every
conversion. One `st::Game` per process.

```
// boot
st::PlatformHooks hooks;
hooks.load_file   = [](std::string_view rel, std::string& out) { ... read Content/Sunturn/Data/<rel> ... };
hooks.log         = ...;                 // optional: forward to UE_LOG
hooks.measure_text = ...;                // optional: FSlateFontMeasure; empty = the core's approximation
hooks.has_image   = ...;                 // optional: does the shell have this UI image? (§4 ui)
st::Settings defaults;                   // the core overrides them from the save
st::LaunchOptions launch;                // -SunturnChapter=, -SunturnHour=, seed 1, skip_title
std::string save = read("Saved/SunturnSave.json") or "";
if (!game.init(hooks, defaults, save, launch)) show "data missing" and stop;
game.load_chapter(launch.chapter);       // "" = the save's checkpoint, else game.json "first"

// every rendered frame (Tick)
st::InputState in = poll();              // §5
game.update(DeltaSeconds, in);           // fixed 1/120 s sub-steps inside; dt clamped to 0.25 s
const st::FrameView& f = game.frame();   // valid until the next update()/load_chapter()
apply(f);                                // §4
game.drain_events(audio_cmds, platform_cmds);   // vectors owned by the shell, cleared by you
play(audio_cmds); obey(platform_cmds);   // WriteSave (atomic write of text), ApplyQuality(value 1..4),
                                         // Quit, ChapterLoaded(text = id), Diagnostics(text)
```

Rules: never call back into `Game` from a hook; never keep pointers into `FrameView` vectors
across `update`; `frame()` has no side effects (call it once per frame; `update()` builds the UI
with the world's own camera, so skipping a `frame()` call changes nothing - tested).

**Chapter changes (load_chapter, a chapter's `complete` with auto-next, F5).** Ids are per
chapter: after a change the same puppet / dynamic / light / emitter / loop id may name a
different thing (another rig, another part count). The shell detects the change **before
applying the frame** by `FrameView::chapter` (a new id) or `names_revision` / `static_revision`
jumping (Game offsets them per load, so they always change): then destroy every id-keyed
component and every skeletal-mesh binding and rebuild from this frame. The `ChapterLoaded`
platform command arrives in the `drain_events` after that first frame; treat it as informative
(save, title), never as the signal to rebuild. Shell keys stay in the
shell: F1 toggles `Settings::debug_overlay` (also fills `hour_anchors`), F2 quality, F5
`game.reload_data()`, F9 `game.diagnostics()`. `-SunturnSafe` → `Settings::safe_mode` (layers 2–6
off; the game itself does not change).

**Tools the shell may use but does not need:** `probe()`, `eval()`, `debug_teleport()`,
`navigate_input()`, `set_hour_debug()`, `set_safe_layers()`, `set_auto_next()`, `save_text()`,
`compile_watch()/eval_watch()` (st_sim and tests use them).

## 4. Every FrameView field, and what the shell does with it

Scene space S: metres, +X right, +Y up, +Z into the screen. Unreal = `to_ue_pos` (= 100·(x, −z, y)),
`to_ue_quat`, `to_ue_scale` (= (x, z, y)), `to_ue_dir`. Colours linear RGB except `ui` (sRGB,
straight alpha). Strings that repeat are `NameId` indices into `names`.

| Field | Shell must |
|---|---|
| `frame_index`, `chapter`, `t`, `hour`, `paused` | informative (window title, diagnostics); `paused` = menus/journal open, the world is frozen |
| `names_revision`, `names` | when the revision changes: re-resolve every cached NameId (assets → manifest; sounds; clip/image ids). A missing asset = placeholder box + one log line. `names` only grows within a chapter |
| `static_revision`, `statics[]` (`asset`, `xform`, `layer`, `cast_shadows`) | rebuild all static meshes only when the revision changes |
| `dynamics[]` (`id`, `asset`, `xform`, `visible`, `emissive`, `opacity`, `cast_shadows`, `tint`/`has_tint`, `dressing`) | one component per stable `id`; **swap the mesh on the existing component when `asset` changed**; `emissive` multiplies the authored emit strength; `opacity < 0.5` may be treated as hidden; `has_tint` → set the colour of the material slot(s) named `glass` (dynamic material instance, verified API `ApplyTint`); `dressing` → skip in safe mode |
| `puppets[]` (`id`, `rig`, `first_part`/`part_count`, `first_joint`/`joint_count`, `visible`, `root`) | ids: 1 Lale, 2 Lokum, 100 + actor index. Parts: `puppet_parts[first_part .. +part_count]` (`asset`, `xform`, `visible`, `emissive`, `tint`/`has_tint`), rigid meshes, mesh swap as dynamics. Joints: see §4.1 |
| `puppet_joints[]` | WORLD transforms (S) of the joints of every puppet with `joint_count > 0`, in its rig's joint order |
| `rigs[]`, `rig_joint_names[]`, `rig_joint_parents[]` | per rig: the joint names (NameIds) and parents (−1 = root), rebuilt only with `names_revision`. Map bone → joint index by name once per rig |
| `lights[]` (`id`, `kind`, `pos`, `dir`, `color`, `intensity_cd`, `radius_m`, cones, `source_radius_m`, `shadows`, `pool`, `dressing`) | point / spot lights by stable id; candela; `intensity_cd == 0` may hide; `pool != 0` = the light of hour pool `pool` (id 5000 + pool): ordinary light, shadows only where flagged; `dressing` skipped in safe mode. **Shadow budget:** the `max_shadowed` cap (3) covers the pool lights only; authored lights with `shadows` come on top (V13 limits them per camera zone), so budget for pool cap + authored (4 were seen on the sandbox) |
| `sky` (SkyView: sun/moon direction, elevation, lux, colours, phase; zenith/horizon; sky light; fog incl. volumetric; clouds; stars; aurora; wind, gust; exposure, grade, bloom, vignette, grain) | drive the sky rig and post process. Never compute sun angles or hours in the shell |
| `camera` (`pos`, `target` (up = +Y), `fov_v_deg`, `focus_distance_m`, `aperture_fstop`, `sensor_width_mm`, `letterbox`, `clip_start_m`, `cut`) | cine camera; `cut` = reset temporal effects (TAA, motion blur) this frame; letterbox bars are already in `ui` |
| `emitters[]` (`id`, `kind` NameId, `center`, `half_extent`, `rate`, `lifetime_s`, `size_m`, `color`, `emissive`, `velocity`, `wind_response`, `burst`) | Niagara (or equivalent) systems by id; `rate == 0` inactive; `burst` = extra particles this frame |
| `particles[]` (`emitter`, `pos`, `size_m`, `color`) | the deterministic CPU list for the fallback renderer and previz; the shell may ignore it if it uses `emitters` |
| `beams[]` (`id`, `a`, `b`, `width_m`, `color`, `intensity`) | emissive beam meshes, already tinted |
| `hour_pools[]` (`id`, `kind`, `center`, `reach_m`, `hour`, `band`, `tint`, `strength`, `answer`, `quiet`, `beam_b`) | data for the cue layers 2–4 (ids: 1 Lokum, 2 the hand flame, 100 + prop, 900 + beam). Usually nothing to draw directly; useful for debug |
| `motes[]` (`pool`, `band`, `pos`, `scale`, `intensity`), `mote_asset` | ≤ 256 dust motes: ONE mesh (`mote_asset` = `cmn_mote`) with the additive glow material; colour = the band tint, emissive = `intensity`, uniform scale = `scale`. One instanced component per band is enough. Skip in safe mode |
| `hour_anchors[]` | debug only (F1): label per anchor with owner pool id and local hour |
| `feedback[]` (`kind` Rumble / RumbleLow / RumbleHigh / CameraShake / Hitstop, `strength`, `duration_s`, `pos`, `source`) | rumble through the force-feedback API if verified, else ignore; shake is already in `camera`; hit-stop is informative. **Always empty today; never crash on an unknown kind** |
| `ui` (`cmds[]`, `text`) | the HUD: draw every command in order on a virtual 1920×1080 canvas (Rect, RoundRect, Line, Arc, Circle, Image, Text, ClipPush/Pop). Fonts by `FontId` (§6). An `Image` id is never sent when the shell's `PlatformHooks::has_image` says it does not exist (installed as the UI's image query at `init`); with no hook every image is sent and a missing one is the shell's to handle (no labelled box from the core) |
| `audio` (`music`, `music_serial`, `music_gain`, `loops[]` (`id`, `sound`, `bus`, `positional`, `pos`, `radius_m`, `gain`, `pitch`), bus gains, `listener`) | music restarts when `music_serial` changes; one audio component per loop id, ramp gains over ~0.1 s; pool voices are loops 7000 + pool id (skip in safe mode); the `Voice` bus is the notebook voice-over |
| `debug[]` | overlay lines when the overlay is on |

### 4.1 Skinned people: joints in stable order
Per puppet with `joint_count > 0`: `puppet_joints[first_joint + k]` is the world transform of joint
`k` of rig `rig`; the names of joint `k` are `rig_joint_names[rigs[r].first + k]`. The order never
changes while the rig is loaded. Bind each skeletal mesh in the rig's rest pose facing −Z; map
bones by name; unmapped bones keep their reference pose; unmatched joints are ignored. Today:

- **`stick`** (Lale and Lokum, `game.json` `player.rig` / `companion.rig`), 17 joints in this
  order: `root, hips, spine, neck, head, arm_l, hand_l, arm_r, hand_r, leg_l, foot_l, leg_r,
  foot_r, braid_1, braid_2, lantern_hook, lantern_body` (parents `-1,0,1,2,3,2,5,2,7,1,9,1,11,4,13,6,15`).
  Lale and Lokum also carry 19 rigid parts each (the stick puppet).
- **`sbx_cat`** (the Hour Garden's actors): a one-joint placeholder (`root`) until a real rig exists.
- **`lale_draft`** (the animator's 111-joint humanoid with braid, strands, fingers and twist
  bones, `Data/rigs/lale_draft.json`) is NOT wired yet; when `game.json` `player.rig` switches to it,
  only `rigs[]` changes — the shell's by-name mapping absorbs it.

## 5. Input (ACTION.md 2.2; MECHANIC R10 as marked)

The shell fills `InputState` once per rendered frame: `move_x`, `move_y` (stick or digital), `turn`
(analog astrolabe turn while raised), `turn_notches` (mouse wheel since last update), `down` (bits
held now), `pressed` (bits that went down since the last update, even if released again),
`device` (last used: selects glyphs), `pointer_x/y` (virtual canvas px, < 0 = none) and
`pointer_click` (menus).

| Button | Gamepad | Keyboard / mouse | Read by the core today |
|---|---|---|---|
| `Left`/`Right`/`Up`/`Down` | stick / D-pad | A / D / W / S, arrows | yes (Up = doors, stairs, menu up) |
| `Hurry` | RT | Left Shift | yes (rail body: hurry). See §8 item 6 |
| `Jump` | **A** | **Space** | yes: the rail body's hop; also **menu confirm** |
| `Hop` | — | — | legacy alias of Jump; do not send |
| `Interact` | — (not on the pad) | **E**, Enter in menus | yes: hands first, else the standing fire act (tap) / put out (hold 0.6 s); menu confirm; closes a notebook page |
| `Hands` | **B** | E (send Interact instead) | yes: pick up, put back, use, slots; closes a notebook page |
| `Strike` | **X** | **J**, left mouse | yes: kindle / meet **on press**; never puts out. Held: read by M3b |
| `Cap` | **LB** (only while the astrolabe is lowered) | **K**, **F**, right mouse | yes: tap = pinch the hand flame; held 0.6 s within 1.2 m = put out |
| `Companion` | Y | Q | yes |
| `Astrolabe` | LT (hold) | Tab (hold) | yes |
| `TurnBack` / `TurnForward` | LB / RB while raised | wheel, A / D while raised | yes |
| `Journal` | View | **N** | yes |
| `Pause` | Menu | Esc | yes (also menu back) |
| `Back` | **B** (send it together with Hands) | Backspace | yes, menus only |
| `DebugOverlay` | — | F1 | yes |

**Exist but unused until M3b:** `Strike` held (sockets, the lantern's cup-and-breathe), `Cap`
pressed with the pole (unconditional cap), the down cone with the strike (plant, vault),
`Jump` held (variable height), the walk modifier (§8 item 6).

**Pad LB and keyboard A / D need no astrolabe state in the shell** (the FrameView does not carry
it): for pad LB send `Cap` **and** `TurnBack` together, for RB `TurnForward`; the core reads
`TurnBack` / `TurnForward` only while the astrolabe is raised and starts no cap act while it is
raised, so whichever does not apply is ignored (tested: `review_pad_lb_sends_cap_and_turn_back_...`).
Keyboard A / D are always `move_x` (or `Left` / `Right`): the core turns the sky with them while
raised and walks with them while lowered.
Bind keys by physical position if the engine allows it (Turkish F keyboards).

## 6. Pending shell items (decided, not done in the core)

1. **Fonts.** Adopted: EB Garamond (`FontId::Title`/`Ui`), Cedarville Cursive (`Hand`,
   grandfather), Caveat (`HandLale`, Lale's closing lines). The files and OFL licences are in
   `pipeline/ui/fonts/` (`title.ttf`, `ui.ttf`, `hand.ttf`, `hand_lale.ttf`); `Data/fonts/` still
   holds the retired Nunito / Patrick Hand / Cormorant set. The copy into `Data/fonts` and the
   shell's font table change together in the shell step, followed by a PC round.
2. **`hand_lale` font index:** `FontId::HandLale` = 3. The shell's font table needs a fourth entry
   (a platform with fewer fonts maps it to `Hand`).
3. **Pointer fields:** fill `InputState::pointer_x/y` (virtual 1920×1080 canvas, < 0 hidden) and
   `pointer_click` (primary button went down) for the menus.
4. **Pad and keyboard mapping** exactly as §5: pad X → Strike; pad B → Hands + Back; pad A → Jump
   (menus confirm with it); keyboard E → Interact; J / LMB → Strike; K / F / RMB → Cap; N → Journal.
5. **Feedback**: accept `FrameView::feedback` (empty today) — rumble only through a verified API.
6. **Saves**: `WriteSave` text is the whole file; write it atomically (temp + rename).
7. **`bUseUnity` stays `false`** in `Sunturn.Build.cs` (TECH_SPEC 9.6). Core `.cpp` files keep
   file-local helpers in anonymous namespaces whose names repeat across files (`fmt_f`,
   `finite_in`, `text_w`, `polar`, `in_box`, ...): compiled as one unity blob the core does not
   build (9 redefinition errors, `make -C native unity`). A developer `BuildConfiguration`
   override that turns unity on breaks the core on the PC.
8. **The MSVC floating-point model is unrecorded**: the next PC round copies the `/fp:` and
   `/arch:` switches from a core `.obj`'s UBT response file into its report. Under `/fp:fast` the
   core's NaN guards (`is_finite`) and cross-compiler replay digests are not safe; the fix would
   be a per-module override for the core files (decide after the report).
9. **`PlatformHooks::has_image`** (new, optional): answer whether a UI image id exists, so the
   core never sends one the shell lacks.

## 7. The seam for the action layer (keep it intact)

- **The guard**: the World wraps every body (the factory's or the rail body) in a `GuardedBody`:
  a non-finite or absurd position is put back at the last good one, a bad velocity reads zero,
  facing reads ±1; the first fault is logged once. A good body passes through bit for bit
  (tested). M3b's body needs no NaN care of its own to keep the camera, Lokum and the save sane.
- **`PlayerBody`** (`st_player.h`): `init`, `place`, `place_rail`, `step(intent, dt, open)`,
  `attach`/`detach`, `navigate`, `hold`, `position`, `velocity`, `grounded`, `facing`, `stand`,
  `rail_pos`, `lift`, `landing_speed`. Nothing outside `st_player`/`st_rail` knows about the rail.
  `BodyIntent` carries move, hurry/walk, jump (+held), down, strike and cap (pressed/held), brake,
  speed_scale. Today's body is `RailBody`.
- **The body factory**: `Game::set_body_factory(GameBodyFactory)` (a
  `std::function<std::unique_ptr<PlayerBody>(const Chapter&)>`) takes effect on the next
  `load_chapter`; empty = the rail body. A test body that teleports between the validator's stand
  points plays the whole sandbox (readiness test in `test_world`).
- **Named step slots** inside step 4 of `World::step`: 4a body, 4b strike, 4c breath, 4d
  feedback (CORE_ARCHITECTURE §3).
- **The hold**: `Game::request_hold(n)` / `World::request_hold` freezes the simulation for n fixed
  sub-steps (flicker and UI move); `Game::update` keeps the input edges that arrive during the
  hold and delivers them on the first real step (World keeps none of its own: a lab that drives
  World directly must do the same); afterwards the run equals the unheld run shifted by n steps
  (tested).
- **Meetings from contact**: `World::meet_flames(a, b)` is the one R2 path; a strike contact on a
  lamp must call it on the contact step.

*Decisions on M3's departures from CORE_ARCHITECTURE §6 (integrator):* the virtual `PlayerBody`
in a `unique_ptr` **stays** (it is the seam) and the document now allows it; `GameImpl`'s Chapter
and World by `unique_ptr` **stay** (transactional load: the new pair is built completely before it
replaces the old; the World's `const Chapter*` stays valid) and the document now says so; Game's
interning of mode words into its own copy of the chapter is **fixed in code** (the loader interns
them; the Chapter is immutable after load).

## 8. Measurements (gcc 20 -O2, this machine, shared with render jobs)

`st_sim --bench 3000` (update(1/60 s) = 2 sub-steps, plus `frame()`), after the allocation fixes:

| Chapter | mean | median | p99 | heap allocations per frame |
|---|---|---|---|---|
| sandbox_hour | 77.8 µs | 72.4 µs | 141.4 µs | 0.07 (205 in 102 of 3000 frames) |
| sandbox | 108.4 µs | 92.2 µs | 196.6 µs | 0.05 (162 in 9 frames) |
| calibration | 55.1 µs | 19.6 µs | 43.2 µs | 0.01 (28 in 1 frame) |

Budget 500 µs. Before the fixes: 18–24 allocations per frame (the UI input rebuilt from scratch
every frame, and a default `HourParams` with strings built on every hour-field resolve). The p99
swings to ~4 ms when the machine is overloaded (load average 8–10 tonight, other agents building):
scheduling noise, not the core — the medians do not move.

## 9. Exact commands (run from the repository root)

```
nice -n 5 make -C native JOBS=2 test        # lint + headers + 6 configurations
make -C native test-one CONFIG=gcc20 [FILTER=world]
make -C native sim                          # builds native/build/st_sim, --check-data
D=Sunturn/Content/Sunturn/Data
native/build/st_sim --data $D --solve-all
native/build/st_sim --data $D --check-clips
native/build/st_sim --data $D --chapter sandbox_hour --solve --dump-dir $D/slice --layers both --debug-anchors
native/build/st_sim --data $D --chapter sandbox --bench 3000
make -C native sim-asan && native/build/st_sim_asan --data $D --chapter sandbox --soak 600 --seed 1 --recover
/opt/sunturn/venv/bin/python pipeline/ui/raster.py <dump.json> -o out.png --backdrop night
make -C native schemas                      # JSON schemas (Blender venv)
native/build/st_sim --data $D --chapter sandbox_hour --validate   # loader + V1-V18 + R1-R3
make -C native snapshot-check               # before a commit for the PC: nothing untracked/modified
make -C native committed                    # HEAD's own tree: gcc20 tests + --solve-all (~100 s)
```

## 10. How to add a chapter

1. Write `Content/Sunturn/Data/chapters/<id>.json` (DATA_FORMATS §5; the slice in Appendix A is the
   worked example) and add `{"id": ..., "numeral": ..., "map": [...], "lens": ..., "playable": true}`
   to `game.json` `chapters`.
2. Loc keys in `loc/tr.json` (first) and `loc/en.json`.
3. `st_sim --data $D --chapter <id> --validate` until no errors (loader, V1–V18, and the R1–R3
   reference warnings: rigs, clip names, loc keys); `native/build/st_validate_data --data $D --all`
   gives the same per file.
4. Write `solutions/<id>.sol` (DATA_FORMATS §8) and run `--chapter <id> --solve` to the `end`.
5. Soak it: `--soak 600 --seed n --recover` for a few seeds under `st_sim_asan`.
6. Dump frames (`dump` lines or `--dump-at`) and look at them (previz, `raster.py`).
7. `make -C native JOBS=2 test` (the sample-chapter tests only cover the three samples).

## 11. The Blender previz

Input = the FrameView JSON dump (DATA_FORMATS §9 D) from `st_sim` (`--dump-at`, `--dump-dir`,
`dump` lines, `--layers both` for the layer-1 variant). Build statics, dynamics, puppets (parts as
instances; joints as an armature when the rig has a skinned mesh), lights (W = cd × 4π / 683 × the
shared factor), sun, moon, world, mist, camera, beams, CPU particles; motes as small emissive discs
in the band colour; `tint` on the `glass` material; `dressing` only with `--layers all`. Convert with
`B = (x, z, y)`, `q_B = (−x, −z, −y, w)` (`to_blender_*`). No `pipeline/previz/render_frame.py`
exists in the repository tonight (only `pipeline/previz/kf1/`), so no slice frame was rendered by
the integrator.

## 12. What M3b needs (a list of work, not done)

1. **`PlatformBody : PlayerBody`** in a new file (`st_platform_body.{h,cpp}` or inside the feel
   lab's files by agreement): owns st_body's `BodyMotion`, `Collision`, `BodyTuning`; maps every
   `BodyIntent` field onto st_body's `BodyInput` each step (no state copied); `step` → `step_body`,
   `hold` → `hold_body`, `place` → `place_body`, `landing_speed` from the Landed event, `navigate`
   the default straight walk (then a real search). Plug in with `WorldConfig::body_factory` /
   `Game::set_body_factory`; decide the default (game.json flag or chapter field).
2. **Fill step slots 4b–4d** in `World::step_player`: 4b st_strike (sweep / plant / vault / socket;
   a lamp contact → `World::meet_flames` on the contact step; the pole's collar takes its band on
   that step; 2 s of joint breathing), 4c st_breath, 4d st_feedback (hit-stop via `request_hold`,
   camera kick, the two motor levels → `FrameView::feedback`).
3. **Chapter collision data**: a format for the play plane's ground, walls, ledges, one-way
   platforms, sockets and strike points per space (DATA_FORMATS + schema + loader + validator);
   Lokum's rail generated from the ground collision (MECHANIC R6.9 mark); portals as the only depth
   changes.
4. **The validator's stand set for the free body**: `rail_stand_set` today samples the rail; M3b
   needs the reachable footholds of the platform body (jump arcs, K9 two lines, K11 Lokum reachable,
   V20 the walk back under 20 s, V22–V25); V11's hour gate on Lale's ways is already an error.
5. **Solution scripts with route bots**: `goto` today uses the body's `navigate`; a platform body
   needs a route bot (a planner over the stand set issuing jump/strike inputs) so `.sol` files keep
   driving the game through `InputState` only; new verbs (`jump`, `strike_at`, `plant`, `vault`).
6. **The walk/run modifier**: ACTION 2.2 runs by default and walks with Left Shift (stick deflection
   < 0.6 walks); the rail era's `Hurry` (Shift/RT) inverts that. Decide the Button (rename `Hurry`
   to `Walk` or add one) and update `BodyIntent::walk` (today `walk = !hurry`).
7. **The pole as an item**: the pole's unconditional cap (a tap always puts its wick out), its
   0-reach carry and the 1.5 m planted pool (R3.1 table, R15), the lantern's cup-and-breathe after
   `lamps_ok` (R1.6 mark; Strike held ≥ 1.2 s), and grandfather's lantern as a port (takes from no one).
8. **Karaltılar** (R6.5a, R3.6, R12 once signed): st_karalti, morning-side pools as walls, wrapped
   lamps, the seam (only after R12 is signed).
9. **Tests**: every number of ACTION §2.3–2.5 natively tested (the feel lab's rule), the readiness
   tests rerun with the platform body, the slice re-solved, the soak with the new tokens (jump,
   strike, cap), the bench with the body (budget 500 µs).
10. **MSVC**: a PC round after the plug-in, before the owner plays it.

---

## Türkçe özet

Çekirdek bu gece tek parça: altı yapılandırmada 280 test geçiyor, üç bölüm baştan sona kendi
kendine oynanıyor, dilim kareleri her koşuda aynı. Bu gece düzeltilenler: vuruş (X / J) artık
basıldığı anda yakıyor ve hiçbir şeyi söndürmüyor; söndürmek kapağın (LB / K) 0,6 sn
basılı tutulmasıyla, 1,2 m içinde; kapağa dokunmak elindeki mumu söndürüyor; elindeki alev yalnız
yere bastığında saat taşıyor; parçacık bağları da yumuşuyor; her karede yapılan bellek ayırmaları
20'den 0,1'in altına indi; 22:00 merceği "Yatsı". Kabuk ekibi motoru bu belgeden bağlayacak;
yazı tiplerinin kopyalanması kabuk adımında. M3b (platform bedeni) ayrı bir iş, listesi §12'de.

İnceleme düzeltmeleri (aynı gece): kayıttan dönünce "genç alev verir" artık ters işlemiyor; diz
çökme anında başlayan bir yolculuk Lale'yi havada dondurmuyor; kapak 1,2 m'nin ötesinde mumu
söndürmüyor; bozuk bir beden (NaN) kameraya ve kayda ulaşamıyor; Lokum sırttayken merdivendeki
fenere ulaşılıyor ve `goto` merdiven çıkabiliyor; yakma işareti pati yerinin yanında da görünüyor
ve ekran konumu doğru kamerayla hesaplanıyor; saat kapıları Lale'nin yolunda artık hata; doğrulayıcı
iskeletleri, klip adlarını ve çeviri anahtarlarını da denetliyor; PC turundan önce `make
snapshot-check` ve `make committed` çalıştırılacak.
