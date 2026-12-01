# Phase 1 of the rework (camera, scale, feel, the staff in her hand) - progress, a section per engineer

Working copy `/home/user/wt/feel1` (base `824a49b`). Each engineer keeps their own section current after every step.

## Body and grip (SunturnBody, the staff's ingest, -SunturnMacroHand)

Scope: design §4 last paragraph, §3.4, rulings 3 and 17. Files: `Shell/SunturnBody.{h,cpp}`, `Shell/SunturnDirector.cpp`
(only `-SunturnMacroHand`), `SunturnProbeDemo.cpp` (only the lights that follow her), the staff's road in
`pipeline/cozykit`, `docs/ue_api_facts.json`.

- [started] read REWORK_2026_12.md §0-4 and §15, the code map (camera, body/staff/scale, movement core), SunturnBody.cpp,
  the director's ApplyBody / MacroHand, the probe's body block, the kit's road (cozykit/kit.py, the setup's KIT_SETS).
- [done] **The staff through the pipeline** (`pipeline/cozykit/staff.py`, new): `python -m cozykit.staff build --preview`
  (from `pipeline/`, the venv's python) ingests `pipeline/_explore/lale_round3/r3_staff/model_retry.glb` (fig4-s-2, the
  chosen try) by the kit's road: `Sunturn/SourceAssets/meshes/kit/pk_staff_r3.glb` + `.asset.json` (the setup imports
  the kit folder into `/Game/Sunturn/Gen/Kit/pk_staff_r3/`, cooked; the shell's id is kept). One uniform scale to 1.80 m
  (x 1.8 of the generator's unit: the head keeps the proportions the owner chose), the shaft's axis (fitted, 0.40 deg off)
  turned onto +Y, the clock's face on +X, origin = the grip 0.80 m above the butt; Unreal local +Z grip -> lantern,
  local +X out of the face. 19 844 triangles (kit profile gains category `hero_prop` 20 000), pictures 2048 px (normal
  as JPEG), 2.10 MB. Sidecar `grip` block: axis, face, length 1.8, butt -0.80, top +1.00, **tip (lantern) +0.802**,
  clock centre +0.604 (27.9 cm across), shaft radius 1.94 cm, shaft top +0.28, picture_scale 0.78 (noted from
  Data/body.json). Socket `light_lantern` = the tip. Byte copy for the game:
  `Sunturn/Content/Sunturn/Data/body/pk_staff_r3.asset.json` (the shell reads the tip there). assets.json: +1 entry.
  `cozykit/kit.py` no longer deletes a kit-folder asset whose sidecar names another generator (`foreign`).
  `cozykit.staff check`: ok. `cozykit.validate` on all meshes: 159 files, 0 failed. Preview LOOKED at:
  `previews/assets/kit/pk_staff_r3.jpg`, `previews/character/staff/pk_staff_r3_sheet.jpg` (the dial still has the
  generator's marks and a hand: to be repainted blank, as the round-3b reading said).
  Pre-existing, not mine: `python -m cozykit.validate --selftest` raises KeyError 'prop_small' for the `backdrop`
  (and at HEAD the `kit`) profile; it is not in the gate.
- [done] `Data/body.json` gains `"picture"` (scale 0.78, clip ground speeds 2.2 / 4.6 / 5.8 m/s **to be confirmed on the
  PC**, thresholds, squash / stretch, the staff's carry per clip); `cozykit/body.py ship` keeps that block.
- [done, mock-compiled] **`Shell/SunturnBody.{h,cpp}`** (presentation only: nothing here reaches a rule, record or digest):
  - picture: `Data/body.json` "picture" read once (`LoadBodyPicture`; `SunturnBody::PictureScale()` for the probe);
    `SetRelativeScale3D(S)` on the poseable mesh and on the staff (uniform, never squashed); x S on the feet anchor
    (clip path), the pelvis anchor (procedural), the palms and the staff's axis (through the body's scale), the tip.
  - run 1:1: Walk / Run / Sprint chosen below `below x S`, rate `|vx| / (ground_speed x S)`, no clamp; walk, run and
    sprint hand over keeping their stride's phase. `MeasureClipGroundSpeeds` logs each clip's own ground speed from
    its planted ball bone at the first pose ("body anims: ... ground speed measured"): the PC confirms the data.
  - squash 0.92 for 4 steps (+4 to ease back) on a hard landing or a roll, stretch up to 1.06 with the rising speed;
    a non-uniform scale on the body only; the palm and the axis go through it, the staff keeps S.
  - cancels show: the strike clip starts with each press (a re-armed sweep too), its time is the core's step in the
    sweep (feel.json's 3 + 8 + 14, a hit-stop holds it) and it ends when the core leaves the sweep; the landing clip
    holds through the core's recovery and roll and ends at once on a jump, a strike, a plant, or (once the core is
    done) a run.
  - grip (ruling 17): the right fist's own frame is read (bore pinky_01 -> index_01, palm hollow); the hand is turned
    FULLY onto the aim (no 72-degree clamp; the turn's twist shared by the two forearm twist bones); the staff's axis
    and origin are read back from the turned fist. Aim: clips = the per-clip carry of body.json blended with the
    hand's own bore by its share (the v1.0 vectors are the defaults, no longer the only source), the forearm for a
    strike, the lab's pole for plant / vault; lab solve = the lab's pole line. Plant / vault (clips) and the lab's
    two-handed grips: the right fist is placed before her chest and the left fist on the shaft's point nearest its
    shoulder, both exactly (turn, remember, bend the arm, give the rotation back), eased in and out at 14 / s. A numpy
    copy of this math on r3_e's rest skeleton: axis error 0, left palm 0.000 cm off the shaft, bore error 0.000 deg
    (with the right fist left at her side the left falls 18-31 cm short: hence the chest placement).
  - the lantern (tip) is read from `Data/body/<staff id>.asset.json` "grip" "tip" (92 cm only as the fallback).
- [done, mock-compiled] `SunturnProbeDemo.cpp`: one include and the three light lines (key light from her feet
  1.41 m x S up, 0.35 / 1.40 x S; the path light 1.15 x S up; the seam's key 1.35 x S).
- [done, mock-compiled] `SunturnDirector.cpp` `-SunturnMacroHand`: facing-aware (the camera on her fist's own side of
  her body: the far side when she faces left), lengths x S, a soft fill light 5199 from the camera's side;
  `-SunturnMacroHandPose=idle,run,jump,strike` (implies the macro camera) takes `macro_hand_<moment>.png` the first
  time each moment shows (idle 0.6 s, run 0.3 s at 85 % of her run speed, rising > 2 m/s, the sweep's fifth step),
  through the replay's capture path, gives a moment up after 120 s, then ends the game.
- [done] `docs/ue_api_facts.json`: notes on `FMath::Sqrt` (first shell use: unverified until the PC builds it) and
  `USceneComponent::SetRelativeScale3D` (the new call sites); no new Unreal name otherwise (every other call form the
  new code uses was already compiled by a PC build). `check_evidence.py`: rc 0.
- [done] tests: `pipeline/tests/test_cozykit_staff.py` (new, 7 tests, OK in 2.3 s: the shipped staff checks, the grip
  block the shell reads, the game's byte copy, kit.foreign, the picture block, `body.ship` keeps "picture", and the
  staff's rebuild byte for byte into a temporary root). `pipeline/tests/test_cozykit.py`: 4 failures, all four
  present at HEAD as well (checked on a `git archive HEAD` extract: the selftest's 'prop_small' KeyError for the
  backdrop / kit profiles, the profile list, the stale catalogue fragment); none is mine.
- [done] the procedural path (no clips, `-SunturnBodyProcedural`, `-SunturnBodyRest`): the lab's own figure is still drawn
  at her full size (st_lab_figure from the rest file: ruling 3's "the figure" is not in these files), so the shell
  brings the lab's pelvis about her feet to her picture's scale by `picture.lab_figure_scale` (1.0 today): set it to
  the lab's scale on the day the lab draws its figure at 0.78. The three PC test switches of SunturnBody.cpp
  (`-SunturnBodyYaw`, `-SunturnBodyRest`, `-SunturnBodyProcedural`) are now inside `#if !UE_BUILD_SHIPPING`.
- [checked] `bash native/mock_compile.sh` in the working copy: exit 0, all 25 files PASS in every run, uht_lint
  0 errors / 12 warnings (the known set), facts-evidence 108 sites 0 false. Shipping side by hand (clang++ and g++,
  `-DUE_BUILD_SHIPPING=1 -Wunused-function`): SunturnBody.cpp, SunturnDirector.cpp, SunturnProbeDemo.cpp PASS.
- [checked, final sources 2026-12-01] `bash native/mock_compile.sh` again on the final working copy (with the movement
  engineer's files as they stood): `mock_compile: all passed`, rc 0. `bash native/mock_compile.sh --selftest`:
  baseline all passed, **`selftest: 70 / 70 injected errors caught`**, rc 0 (the first run on the rewrite caught 66 / 70:
  four of the selftest's text anchors in SunturnBody.cpp had gone with the rewrite; the four lines are back in the new
  code, word for word, and doing their work there: the knuckles' mid point, the turn's angle, the staff's smoothing,
  the zero-aim guard; `native/selftest.sh` untouched). `pipeline/tests/test_cozykit_staff.py` again: 7 / 7 OK.
- **Only the PC can verify** (one silent round): (1) the build (first shell use of `FMath::Sqrt`; non-uniform
  `SetRelativeScale3D` on the poseable mesh); (2) the setup's import of `SourceAssets/meshes/kit/pk_staff_r3.glb` into
  `/Game/Sunturn/Gen/Kit/pk_staff_r3/` and `gen_manifest.json` "meshes" "pk_staff_r3" pointing there (remove the
  sprint's hand-made pk_staff_r3 if it sits elsewhere); (3) the log lines "body picture: scale 0.78", "body staff:
  pk_staff_r3 grip from .../Data/body/pk_staff_r3.asset.json: lantern (tip) 80.2 cm", "body anims: N/10" and the three
  "ground speed measured" lines (put the measured values into `Data/body.json` picture.clips if they differ: until
  then the run is 1:1 only with the v1.0 guesses 2.2 / 4.6 / 5.8); (4) the stills:
  `-SunturnMacroHandPose=idle,run,jump,strike` with a replay that runs, jumps and strikes, `-SunturnNoHud -windowed
  -RenderOffScreen -nosound` (silent path) -> `macro_hand_<moment>.png` (one of them is §14's
  `verify_hand_grip_macro.png`), then once facing left (the far-side camera); (5) on screen: her height at 0.78, feet
  on the ground in both paths, the clock's face toward the camera, the flame in the lantern, the squash and stretch,
  no foot sliding in the run, a jump out of a strike or a landing shows at once, the left fist on the shaft in a plant
  and a vault, wrists that do not look broken (else raise the clip's hand share in `staff_carry`).





## Movement (the feel of §4; rulings 1-3, 5-8; the body's side of combat)

Scope: design §4, rulings 1-3, 5-8 (12 in part). Files: `Core/st_feel.{h,cpp}`, `Core/st_body.{h,cpp}`,
`Content/Sunturn/Data/feel.json`, the lab's input path in `Shell/Demo/st_feel_lab.{h,cpp}` (LabInput, record letters
and format, same_input, body_input, lab_digest, the probe's `lab.combat` flag), the core tests that pin movement
numbers (`native/tests/test_body.cpp`, `test_feel.cpp`, `test_strike.cpp`, `test_breath.cpp`), lab tests of the new
input and digest rules. NOT touched: the four lab records and their pins (the records stage re-pins them).

- [13:40 UTC] read §0-4, §15, the code map's movement/camera/body parts, st_body, st_feel, feel.json, the lab's input
  path, records and lab_digest, the combat world's `st_combat.h` (read only). Base state measured: the core suite
  (gcc20) is red at `824a49b`: **397 tests, 39 failed** (all on v1.0 vs pass-J movement pins). The lab suite at base:
  feel_tests 54 tests / 60 failures (records, camera, strip texts), feel_b_tests aborts (an out_of_range in a script):
  the records stage's and the camera's, not touched here.
- [14:45 UTC] **code written** (compiles under the strict flags, core + lab + native tools):
  - `st_feel.h/.cpp`, `feel.json`: the §4 numbers (run-up 0.04 s, stop 4 steps / 0.045 m, turn skid only from 6.0 m/s,
    jump 2.4 m standing and running with the apex step 36 -> rise gravity 57.6, tap 0.9 m with release_min_steps 1,
    hang x0.6 below 1.0 m/s, fall 107 = 1.86 x, terminal 18, double jump 1.6, coyote 13, buffer 14, roll cancel 1,
    the box 0.351 x 1.326, strides and pelvis drop x0.78); new keys `jump_near_ground` 0.35, `hard_landing_drop` 2.5,
    `dash_steps` 15, `dash_speed` 18, `dash_cooldown_steps` 50, `max_air_dashes` 1, `dash_buffer_steps` 8; strike
    `shoulder_height` 1.076, `hitch_vy` 3.8 (0.115 m under the new rise); the landing rumble 8.6 / 13.1 / 4.9; the
    retired presets re-centred (1/2 run-up 0.04/0.065; 3/4/5 apex step 32/36/40).
  - `st_body`: the turn bonus after the sign flip (`turn_dir`), the skid only when a turn begins at >= 6.0, ruling 8
    (`jump_buffer_ground`), ruling 7 (`BodyMotion::combat`: only down + strike locks the arc), the hard landing by
    depth below the ground she left (`hard_landing_drop`), `BodyPhase::Dash` (+ Dashed / DashEnded events, cooldown,
    air dashes, buffer), `impulse_body`, `lock_body_control`, `launch_body` restoring the air dash.
  - `st_strike.cpp` (one predicate): a double jump and a dash also end a sweep's recovery. `st_breath.cpp` (one
    helper): a dash along the ground is standable.
  - the lab: LabInput up/dash, letters `U u A`, record format 4 (1-3 still read; U/u/A refused before 4), latching,
    `Strip::combat` from probe `lab.combat`, `FeelLab::combat()/set_combat()` (replays force it off), the frozen
    `lab_digest` key list, the dash in the pose switches.
- [16:20 UTC] **the core suite on the new numbers: `make -C native test` green, 410 tests, 0 failed in all six
  configurations** (gcc17, gcc20, clang17, clang20, asan, libcxx; lint 84 files / 0 findings; the 44 headers alone).
  Pins that check a rule now read the tuning; pins of a design value carry the §4 number. New tests: the reverse in
  <= 6 steps with the bonus after the flip, no skid pose below full speed, ruling 7 (combat: only down + strike locks
  the arc), ruling 8 (0.30 m above: ground jump; 0.60 m: double jump; 0 turns it off), coyote 13 (press 13 a coyote
  jump, 14 the double jump), buffer 14 (14 honoured, 15 not), the dash (15 steps x 18 m/s = 2.25 m, no gravity, one in
  the air until a landing or a bounce, cooldown 50 with the 8-step buffer, cancels a landing recovery and a roll, a
  wall ends it, an edge does not), the control lock, the impulse (knock-back, recoil, carry), the bounce restoring the
  double jump and the air dash, the digest folding the rework's state only away from rest, a double jump / dash ending
  a sweep's recovery from its first step. Re-derived for the new gravities: `hitch_vy` 3.8, the landing rumble
  8.6 / 13.1 / 4.9, the vault apexes 2.08 / 2.40 (they clear 3.34 / 3.70 m; pass M's 1.60 / 1.85 would clear only
  2.98 / 3.32 m under the new fall, short of the 3.0 m gap and the 3.6 m landing).
  New pins (identical in every configuration): feel bits of presets 1+4, 2+4, 1+3, 1+5; the feedback traces; the
  strike determinism hash.
- [17:30 UTC] **`feel_tool feel-targets`** (new, `native/demo/feel_tool_feel.cpp`; two lines in `feel_tool.cpp`, the
  link line and a step in `run-<config>` of `native/demo/Makefile`): every §4 target measured through the lab
  (`FeelLab::step` with `LabInput`) on strips of its own, feel.json's base values: **35 lines, every target met**
  (accel 5 steps; stop 4 steps / 0.045 m; reverse 5; no skid from 5 m/s; 2.40 m held standing and running, apex step
  35; tap 0.90 m; hang 4 steps; release cut on the release step; fall 107 / 57.56 = 1.86 x; terminal 18; double jump
  +1.60; coyote 13; buffer 14; ruling 8 line between 0.343 and 0.353 m; 2.4 m drop light, 2.6 m hard; rumble 8.65 /
  13.11 m/s; hitch 0.115 m; jump / dash out of a hard landing, a roll and a sweep's recovery on step 1; dash 15 steps
  2.25 m ending at 6.0, cooldown 50 start to start, no height change in the air, no second air dash, back after the
  landing; ruling 7: an air slash in combat 1.65 m, a down strike 2.40 m, any strike outside combat 2.40 m).
- [17:30 UTC] the lab: session records are format 4 (`test_feel_b.cpp`'s two format checks read the constant);
  phase A's format 1 may hold U u A too (a `-SunturnFeelPhase=A` session has no later format; formats 2 and 3 refuse
  them; the record's comment names them only when used, so record A's text is unchanged); `lab_digest`'s numbers fold
  through `lab_detail::fold_body_numbers` with a test seam `lab_digest_body_numbers(body, frozen)` (same digest).
  New lab test `rework_input` (34 checks, ok): the letters, the latch of up and dash presses, a format-4 session with U
  u A that replays byte for byte, a format-3 copy refused, a phase A record holding A, `"combat": true` in the probe,
  `set_combat`, a replay forcing it off, the frozen list (all 69 keys in table order; a later field folded only away
  from its default, checked against an independent FNV copy).
  The lab suite against base `824a49b` (gcc20): feel_tests 55 tests / 67 failing checks (base 54 / 60). New failures
  are the figure's under the crisper movement (presentation, not touched): `figure_feet_plant` (a 4-step stop no longer
  slides the feet), `figure_pivot` (pelvis 0.094 m in a step > 0.075), `figure_stop_chosen` (trunk 0.031 / 0.032 m in
  a step > 0.03), `figure_holds_and_aims` (pass L's figure, style off, needs ~10 latched steps for the second hand; a
  plant latch now lasts 5-14). `figure_spring` and the plant in `figure_holds_and_aims` re-timed (press when the iron
  is in the capsule, a part-held jump): the spring passes. `gap_windows` passes now (it failed at base).
- [18:10 UTC] feel_b_tests, test by test against base `824a49b` built in a scratch tree (the binary aborts in
  `goal_light_them_all` at base and now: a script's `replace` at npos, the records stage's). Same as base: 18 of 24.
  Better: `freeze_holds_camera_and_coat`, `kit_assets`, `kit_rule_points` (causes not traced; the kit data also
  changed in this working copy). Worse: `measures` (+1: no first bounce) and `spring_landings_light_and_under_the_spring` (+1: no spring
  landing) - the phase B play-through script no longer plants under the new jump (the records stage re-authors it);
  `zone2_layout` (new): **the high bell is out of a perfect spring's reach** off post 5's bar - ruling 3 put the sweep's
  centre 0.30 m lower (shoulder 1.076) and kept the radii; measured with the test's own springs, lowering the bell
  0.25-0.45 m (to y 4.54-4.34) restores it (35-45 of 50 perfect springs ring it, 0 of 4200 ordinary springs bring it
  into the arc; at 0.50 m 16 ordinary ones do): the strip's layout, not touched here. `playthrough_b_records`: its
  format check reads the constant now (the other three are the records'). `test_feel_b.cpp`'s format pins read
  `feel_record_format`; the parser's messages say "format 2 or later" / "format 3 or later".
- [18:10 UTC] `bash native/mock_compile.sh`: all passed, rc 0 (uht_lint 0 errors / 12 known warnings, facts-evidence 108
  sites 0 false); `--selftest`: baseline all passed, **70 / 70 injected errors caught**, rc 0. `make -C native/demo
  lint`: 17 files, 0 findings. No Unreal call added (no shell file touched by this part).
- [18:40 UTC] clang20 and asan builds of `feel_tool`, `feel_tests`, `feel_b_tests` (clang's -Wdouble-promotion caught
  one helper of the new tool: fixed): `feel_tool feel-targets` prints byte-identical reports under gcc20, clang20 and
  asan, every target met, no sanitizer report; `rework_input` passes under all three; `figure_spring` and
  `record_keeps_the_stick` pass under clang20.
- **Done (this part).** Left for others, in order of need: (1) the records stage: re-author the four play-through
  scripts (phase B's plants no longer land under the new jump: `measures`, `spring_landings...`, the committed records)
  and re-pin the four digests; (2) the strip: lower the high bell ~0.30 m (measured above) and re-check zone 2's
  reaches under the 1.076 m shoulder; (3) the figure (ruling 31): a dash pose (`st_lab_figure` `read_situation` sees
  `BodyPhase::Dash` as its mode 4, the void cut's; the lab's own poses use `shown_phase`), and the four figure tests
  above under the crisper stop and reverse; (4) the integration: Left Shift -> `LabInput::dash_pressed` and W ->
  `up_held` / `up_pressed` in combat chapters, the shell's grounded flag and clip choice for `BodyPhase::Dash`, the
  hurt through `impulse_body` + `lock_body_control` (the combat draft's hurt uses `launch_body`, which now also gives
  the air dash back), the Ember Cloak's x0.7 cooldown by the tuning or `dash_cooldown_left`, combat.json's own dash
  numbers dropped for the body's.

## Records and finish (the four lab records, every red lab test, the cards at the wider camera, the checks)

Scope: the director's brief of 2026-12-01 evening (items 1-5). Files: `native/demo/feel_script*.{h,cpp}`, the four records
and texts, `native/demo/Makefile`, `native/demo/test_*.cpp`, `Shell/Demo/st_feel_lab.{h,cpp}`, `Shell/Demo/st_lab_figure.*`,
the five chapter files, `Shell/SunturnProbeDemo.cpp` (the cards only), the playkit's two high-bell placements.

- [16:20 UTC] base measured (gcc20): feel_tests 55 tests / 57 failing checks; feel_b_tests aborted at
  `test_feel_b.cpp:842` (a replace at npos). **Fixed the abort**: the check now fails as a check ("the record has no
  round's result to break"); the binary then reported 24 tests / 32 failing checks (13 red tests).
- [16:30 UTC] **the high bell is 0.28 m lower** (`default_strip()` world, G+5.25 -> G+4.97): ruling 3's 1.076 m shoulder
  put it out of every arc, so finding 25's "a perfect spring off post 5's bar rings it" was false (0 of 50). Measured with
  zone2_layout's own springs (a scratch copy of the test, every height): G+5.03 .. G+4.91 keep both halves (no ordinary
  spring, sweep or ideal hitch reaches it: 0 of 37 620; a perfect spring rings it: 30-39 of 50); G+4.97 is the middle.
  The kit's two high-bell pieces moved with it by data (`pipeline/playkit/out/lab_kit.json` and `manifest.json`: the bell
  0.28 m lower, the gallows' foot sunk 0.28 m into the lane so its arm stays over the bell; a later playkit rebuild refits
  the gallows to the new arm height).
- [16:50 UTC] **the four scripts re-authored** (`feel_script.cpp`, `feel_script_b.cpp`), all four now see every verb:
  - A: the tap (0.90 m) clears the 0.6 m blocks, so the three mantles are a hop at P (from the terrace) and two taps at
    block H from S (one cancelled from step 8); the drops of this strip are all light now (hard only deeper than 2.5 m
    below the ground she left: none on today's strip is, so the hard landing and the roll left A's verb list); new
    section 15: the double jump (+1.60 m) and the dash on the floor and in the air; the buffered press is under 0.35 m
    (ruling 8); the blind choices' labels follow feel.json (run-up 0.04 / 0.065 s, apex step 32 / 36 / 40).
  - B: the plants' take-offs planned on silent copies of the play (B: 53.75 / 63.65 / 63.35 / 66.4 m), the presses
    whose moment the new arcs made narrow found the same way (`plant_when`, `sweep_when`: a fluent player's timing);
    she waits for the pigeon before post 3 (ruling 3's shoulder brings its walk into her arc) and stands inside post 5's
    arc (x 65.9 - 67.0) for the refusal and the dry tock; the high bell rings from a perfect spring off post 5's bar.
  - the goal: the same two stands (post 3 after the pigeon, post 5 inside its arc).
  - the showpiece: the vault onto post 2's bar planned (press at x 53.4), the upper route by the bracket; the long line
    decides its take-offs and presses by trial on silent copies (13 links in one breath; pass J's line had 16: under
    the 2.4 m jump bollards 2 and 3 come too soon after a landing to be planted at a run); the stick held forward
    through the vault's flight (v1.0's air control drags her to a stop when it is let go); back over the east chasm
    from the lower landing's lip (the v1.0 strip has no street under the gap); the stills' steps come from the play's
    own events now (the first contact + 2 / 8 / 16, the vault's plant + 20, a bollard's resolve + 2, the line's landing
    + 2 / 10 / 30).
- [16:52 UTC] records and texts written (`make -C native/demo feel_playthrough`), the four digests pinned once with the
  reason beside them (`native/demo/Makefile` DIGEST_*, `test_wear.cpp`): A `d7c27cca8c3a693b` (5568 steps), B
  `49e19c47460284cd` (3942), the goal `3b3a1a6e86e4e6de` (2774), the showpiece `a497135f402f0e0f` (3102).
- [17:05 UTC] **what the generator owns** (item 2): `probe_lab.json` (new) is the generator's whole file, the lab's own
  strip the four records replay on (`make -C native/demo probe_lab`; `probe_feel` is its old name); chapter I's
  `probe_feel.json` is the owner's chapter data, and of it the generator owns only `version`, `demo`, `looks` and
  `strike`: `feel_tool probe-owned <generated> <chapter file>` compares exactly those four (run in `make test`). The
  generator tests of `test_feel_b.cpp` read `probe_lab.json`.
- [17:15 UTC] **the cards at the wider camera** (item 3): a card takes `"scale": [x, y]` (about its bottom-centre origin)
  and `"offset": [x, y]` (scene metres) from the probe; the lab reads and checks them (a bad value is reported and left
  out) and hands them to the shell in the card's static (pos + offset, scale per facing); the shell adds one line,
  `Placement.Xform.Scale = ToS(Card.scale)`, the kit's own pattern two blocks above it. Values set in the five chapter
  files; `test_backdrop_cards_cover` (feel_b_tests) checks every chapter's rows at 19, 21 and 22 m, 16:9 and 21:9, on
  its own camera clamp and the framed height's band (-2.0 .. 2.8 m): least margin 0.89 m (chapter I's and II's near
  row, 22 m, 16:9). The probe's width / height are taken as the meshes' sizes.
- [17:45 UTC] **every red lab test** (item 2): feel_tests 55 / 55, feel_b_tests 25 / 25. Decided one by one (the reason
  is beside each changed limit in the test files): code where the figure was wrong for the rework's body (the stop's
  skid swings 2 / 3 steps and its dust at the braking foot; the pivot's lean 0.20 with the drive's over 13 steps, the dip
  over 11, the brake's arms over 5, no bounce held through a brake, the braking foot 0.18 m ahead and let go at a 3 cm
  sink; the plant's left hand in a half-life of 0.017 s); the test where it measured pass L's slower body (the turn's
  end taken from the way she ran, the stop's sprint stroke 0.033, the hard landing and the roll on a 3.5 m test roof,
  the strip's chasms, the v1.0 lamp lights and marks). The pivot's post is switched off and its wide square stance
  restated: at 6 m/s the body passes the post and leaves the braking foot's reach before she is square (written in
  `test_figure_pivot_beats` and `st_lab_figure.cpp`; for the animation pass). Ruling 31: `PoseKind::Dash`, the dash as
  a state and a pose of its own in the living figure and the Mannequin style (it fell into the void cut's key 4).
- [17:50 UTC] `feel_tool figure-measures` was red since the v1.0 sprint (hidden while the records did not replay): the
  lamps' flames reached 3.12 under the gain, the marks 1.80, the pole's flame and the ribbon 1.68, over pass O's 1.5;
  `add_glow` now hands no level above `lab_glow_top` 1.5 (REWORK 12, no cheap lights). The pops' ceilings counted again on
  the new records (`pops_ceiling.awk`, reason inside): A 28 / 5, B 37 / 8, goal 4 / 0, the showpiece 17 / 9. The motion
  sheets' strip 4 plant re-timed (a part-held jump, pressed in the capsule); it resolves again.
- [18:55 UTC] **finished.** `make -C native/demo test JOBS=2` green in all five configurations; `lint_core.py` 0 findings;
  the gate (working-tree mode, HEAD f5667a7) green on every step (core 6 configurations x 410 tests, mock all passed,
  mock self-test 70 / 70). Final report: `docs/handoff/reports/phase1__final.md`; the figure's open gaps logged in
  `docs/quality/GAP_PLAN.md`.
