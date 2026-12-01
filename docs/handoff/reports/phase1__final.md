# Phase 1 of the rework, records and finish: final report (not signed)

Brief: the director's brief of 2026-12-01 evening (items 1-5). Working copy `/home/user/wt/feel1` (branch `wt/feel1`, base
`86eb6ff`). Step by step: `docs/handoff/reports/phase1__PROGRESS.md`, section "Records and finish".

**Sahip için (Türkçe):**
Laboratuvarın dört kaydı yeni hareketle (6 m/s koşu, 2,4 m zıplama, atılma) baştan yazıldı; dört özet bir kez yeniden sabitlendi ve beş derleme ayarında da birebir aynı oynuyor.
Kırmızı testlerin hepsi yeşil: figür yeni hıza uyarlandı (duruş, dönüş, sırıkla sıçrama), atılmanın kendi pozu var; dönüşteki “direk” pozu bu hızda tutmadığı için şimdilik kapalı.
Arka plan kartları geniş kamerada kenar göstermesin diye büyütüldü (beş bölümde de en az 0,89 m pay); kartların gerçek boyuna, görünüşüne ve lamba ışıklarına PC'de bakmak gerekiyor.

## 1. What changed

**The four records (item 1).** `native/demo/feel_script.cpp` (A) and `feel_script_b.cpp` (B, the goal, the showpiece)
re-authored for the rework's numbers on today's strip (`default_strip()` with its two chasms); records and texts
written by the lab's own tool (`make -C native/demo feel_playthrough`). All four see every verb they saw before, and A
gains section 15 (the double jump, the dash on the floor and in the air). Details per record: PROGRESS 16:50.
The high bell is 0.28 m lower (G+4.97): ruling 3's 1.076 m shoulder had put it out of every arc (PROGRESS 16:30); the
kit's two high-bell pieces moved with it by data (`pipeline/playkit/out/lab_kit.json`, `manifest.json`,
`play_line_table.json`).

**What the generator owns (item 2).** `Data/probe_lab.json` (new) is the generator's whole file, the lab's own strip
the records replay on (`make -C native/demo probe_lab`). Chapter I's `probe_feel.json` is the owner's chapter data; the
generator owns only its `version`, `demo`, `looks` and `strike`, and `feel_tool probe-owned` compares exactly those four
in `make test`. The help lines (the generator's and the five chapters') say what the keys do now (Shift dashes, Space or
W jumps, once more in the air; the camera key gone) and keep the owner's glyph rule (no × and no en dash).

**Every red lab test (item 2).** feel_tests 55 of 55, feel_b_tests 25 of 25 (the abort at `test_feel_b.cpp:842` now
fails as a check). Each was decided on its own, the reason written beside every changed limit:
- the figure changed (presentation only, `Shell/Demo/st_lab_figure.cpp`):
  - the stop: the skid's swings in 2 and 3 steps (pass L: 5 and 6), the dust at the braking foot, the release itself
    counted as stopping, the lean on the staff ending at step 96 (the rework's stop is over in 4 steps, pass L's in 9);
  - the turn at a run: the lean into the new way 0.20 (pass L2: 0.36), the drive's lean over 13 steps (9.5), the dip
    over 11 (8), the brake's arms over 5 (3), no running bounce held through a brake (its low point followed the
    body's speed and dropped her hips 5 cm in a step), the braking foot 0.18 m ahead (0.30) and let go at a 3 cm sink
    (6), the pole carried on in its old plane through a pivot's first 4 steps. Her hips now cover at most 0.073 m
    in a step and a hand changes pace by at most 0.097 m: pass L2's limits (0.075, 0.10) hold unchanged;
  - the pivot's post is SWITCHED OFF: it is dug in at a point of the ground, and the rework's body is round in 4 steps
    and away at 6 m/s, so it stood 1.2 m behind her or under her feet before she was square; the pole is carried over
    the top as in any other turn (the post's code is kept for the animation pass);
  - the plant: her left hand takes the pole in a half-life of 0.017 s (0.035): the rework's fall brings her onto the
    iron within 8 latched steps;
  - ruling 31: `PoseKind::Dash` (appended, the earlier kinds keep their numbers). The dash is a state (5) and a pose of
    its own in the living figure (low and long: trunk 30 degrees over, the front knee through, the back leg long, the
    pole trailing level, quicker blend in) and in the Mannequin style; before, it fell into the void cut's key 4.
    Looked at: a drawn strip of the two dashes of `test_pose_kinds` (scratch only).
- the tests changed where they measured pass L's slower body: the turn's end is measured from the way she ran (0 or
  pi), not from the first step's hips, which carry the run's 13-degree twist; the stop out of a sprint may move the
  trunk 0.033 m in a step (7.2 m/s stopped in 4 steps); the hard landing and the roll on a 3.5 m test roof (no drop of
  today's strip is deeper than 2.5 m); the strip's measures with its chasms; the v1.0 lamp lights and marks; the pivot's
  wide stance measured as she comes round (4 steps in a row; while square it cannot be: see 7), the post's check
  dropped with the post.

**A check that was red unseen.** `feel_tool figure-measures` had been red since the v1.0 sprint (hidden while the
records did not replay): the lamps' flames reached level 3.12 under the gain, their marks 1.80, the pole's flame and
the ribbon 1.68, over pass O's ceiling of 1.5. `add_glow` (`st_feel_lab.cpp`) now hands no level above
`lab_glow_top` = 1.5 (REWORK 12, no cheap lights). The single-step pops were counted again on the new records and the
ceilings re-pinned with the reason (`pops_ceiling.awk`): A 28 / 5, B 37 / 8, the goal 4 / 0, the showpiece 17 / 9 (pass
N's: 14 / 0, 26 / 3, 0 / 0, 49 / 14). The motion sheets' plant (strip 4) re-timed: it resolves again.

**The cards (item 3).** A card takes `"scale": [x, y]` (about its bottom-centre origin, along its width and height) and
`"offset": [x, y]` (scene metres) from the probe. The lab reads and checks them (`LabCard`, a bad value is reported and
left out), applies them in `backdrop_frame_statics` (pos + offset, the scale on the card's own axes per facing) and the
shell takes the static's scale. Values are set in the five chapter files (section 3).

## 2. Section 4, measured (`feel_tool feel-targets`, every configuration)

| | measured | target |
|---|---|---|
| ground acceleration 0 -> run | 5 steps | 4-5 |
| run speed | 6.0 m/s | 6.0 |
| stop on release | 4 steps, 0.045 m | <= 4, <= 0.05 m |
| full reverse +6 -> -6 m/s | 5 steps | <= 6 |
| skid pose at 5 m/s / at full speed | none / 6 steps | none below full speed |
| full hold (running, standing) | 2.40 m on step 35 | ~2.4 m |
| tap (running, standing) | 0.90 m | ~0.9 m |
| apex hang (|vy| < 1) | 4 steps | <= 5 |
| release cut | the release step | immediate |
| fall / rise gravity | 107 / 57.56 = 1.86 | >= 1.8 |
| terminal speed | 18 m/s | 18 |
| double jump | +1.60 m, back after a landing | ~1.6 m |
| coyote / buffer | 13 / 14 steps | 13 / 14 |
| near-ground press (ruling 8) | ground jump to 0.343 m, double from 0.353 m | the line at 0.35 m |
| landing from 2.4 m / 2.6 m below | light / hard | light / hard |
| cancels (hard landing, roll, sweep recovery) | jump and dash on step 1 | step 1 |
| dash | 15 steps, 2.25 m, ends at 6 m/s; cooldown 50; in the air no height change, one per stretch | 15, 2.25 m, 6.0 |

## 3. The camera

- One camera at 19 m, fov_v 25 (chapters III-V 25.4), no key changes it; the breath's dolly adds at most 4 %.
- Her 0.78 figure (1.295 m) is 15.4 % of the screen's height (8.42 m seen at her plane; 15.1 % in chapters III-V;
  14.8 % at the dolly's furthest). Her feet stand a quarter from the bottom (target 2.11 m above the framed ground,
  the camera 2.59 m).
- Dead zone in the air: the frame holds while her feet stay within +2.3 / -0.4 m of the framed ground.
- **Cards.** At camera distance D the plane z metres behind hers is D + z away: half its seen height is
  hh = (D + z) tan(fov_v / 2), half its width hw = hh x aspect; the view's centre there is
  height + (target - height)(D + z) / D above the framed ground. No edge shows when the row's span reaches past
  [camera_x_lo - hw, camera_x_hi + hw] and past [-2.0 + centre - hh, 2.8 + centre + hh] (the framed ground stays
  between -2.0 m, where the code holds it, and 2.8 m). Checked at D 19, 21 and 22 m (21: the arena distance read but
  not used yet; 22: margin), 16:9 and 21:9, every chapter on its own clamp (`test_backdrop_cards_cover`). The probe's
  width and height are taken as the meshes' sizes.

| chapter | row (depth) | cards (as built, scale, offset) | span drawn | least margin |
|---|---|---|---|---|
| I | 17.8 m | 3 x 32 x 18 m, x 1.35, x -11.2 / 0 / +11.2, y -3.09 | x 0.2 .. 129.8, y -9.99 .. 14.31 | 0.89 m (bottom, 22 m) |
| I | 78 m | 160 x 90, x 1.12 | x -24.6 .. 154.6, y -30.0 .. 70.8 | 5.37 m (right, 22 m, 21:9) |
| II | 17.8 m | 3 x 34 x 19, x 1.28, x -9.52 / 0 / +9.52, y -2.69 | x 2.72 .. 133.28, y -9.99 .. 14.33 | 0.89 m (bottom, 22 m) |
| II | 82 m | 170 x 96, x 1.11 | x -26.35 .. 162.35, y -32.0 .. 74.56 | 6.05 m (left, 22 m, 21:9) |
| III | 74 m | 195 x 115, x 1 | x -31.5 .. 163.5, y -40 .. 75 | 12.52 m (right, 22 m, 21:9) |
| IV | 17.8 m | 3 x 34 x 19, x 1.30, x -10.2 / 0 / +10.2, y -2.91 | x 1.70 .. 134.30, y -10.11 .. 14.59 | 0.90 m (bottom, 22 m) |
| IV | 80 m | 195 x 112, x 1 | x -29.5 .. 165.5, y -34 .. 78 | 9.42 m (bottom, 22 m) |
| V | 17.8 m | as IV | as IV | 0.90 m (bottom, 22 m) |
| V | 82 m | 195 x 115, x 1 | x -29.5 .. 165.5, y -34 .. 81 | 8.92 m (bottom, 22 m) |

Worked example, chapter I's near row at 22 m, 16:9: D + z = 39.8 m, hh = 39.8 x tan 12.5 = 8.82, hw = 15.69, the
centre 2.59 - 0.48 x 39.8 / 22 = 1.72 m above the framed ground; it needs x <= 33.0 - 15.69 = 17.31 (it starts at 0.2),
x >= 97.5 + 15.69 = 113.19 (it ends at 129.8), y <= -2.0 + 1.72 - 8.82 = -9.10 (its foot is at -9.99), y >= 2.8 + 1.72
+ 8.82 = 13.34 (its top is at 14.31).

## 4. The four digests (pinned once: `native/demo/Makefile` DIGEST_*, `test_wear.cpp`)

| record | digest | steps | pass J's |
|---|---|---:|---|
| A | `d7c27cca8c3a693b` | 5568 | `687493cdf1204f21` |
| B | `49e19c47460284cd` | 3942 | `e8476e68a6db4556` |
| the goal | `3b3a1a6e86e4e6de` | 2774 | `34c1bfed92fb8254` |
| the showpiece | `a497135f402f0e0f` | 3102 | `8425b391d40eb753` |

Why: the v1.0 sprint's ungated body change (32 body defaults, two body fields, the double jump, the void cut that
falls, the ledge pop, air control, the strip's two chasms) and the rework's movement pass (section 4) left pass J's
records unplayable; the scripts were re-authored and the records written again. Nothing after the pin moved them:
the figure, the glows and the cards are presentation (every configuration replays the four to these digests, breath
style on and off, with and without her measures).

## 5. Unreal calls added

One line, no new engine name: `SunturnProbeDemo.cpp` `PlaceFeelBackdrop`, `Placement.Xform.Scale = ToS(Card.scale);`,
the pattern of the kit's pieces two blocks above (`Placement.Xform.Scale = ToS(Piece.scale);`). Mock-compiled only.

## 6. What only the PC can verify

- The card meshes' true sizes against the probe's width and height (the scale assumes they match), the scaled cards'
  look (the three near cards meet without a seam at 1.28-1.35 x; their pictures' resolution so enlarged), and that no
  card edge shows at 19 m in 16:9 and 21:9 while she runs each chapter end to end.
- The four records replayed in the editor on the lab's strip: `-SunturnProbeFile=probe_lab -SunturnDemoReplay=<record>`
  (the comment in `SunturnDirectorDemo.cpp` still names probe_feel, not mine to change).
- The lamps' flames, the pole's flame, the marks and the ribbon at level 1.5 under the gain (dimmer than the v1.0
  sprint's lamps): do the hours still read?
- The high bell 0.28 m lower and its gallows' foot sunk 0.28 m into the lane until the playkit refits it.
- The dash pose and the turn without its post, seen at 60 frames a second.

## 7. What is weak

- The turn's middle beat is not what pass L2 drew: no post, and both feet are down wide only as she comes round (4-5
  steps), not while she stands square. At 6 m/s the body crosses 0.6 m in that beat; it needs a new design (a turn
  about a pole planted where she will be, or a skid-turn) from the animation pass.
- The pops' ceilings went up for A, B and the goal (new records, new verbs). The worst: B step 3290, her right hand
  1.10 m (style off; a chained plant latching post 6's bar right after bollard 4's: the pole is put on the iron at a
  stroke); A step 2697, her right foot 0.40 m (the tap's mantle from S onto H); the showpiece step 2845, the coat's
  tail 0.50 m. They are for the animation pass; from here the ceilings only come down.
- The dash pose is a first procedural pose (ruling 31 leaves its polish to the animation pass with the blind jury); in
  a dash along the floor her feet are off it (her ankles 0.1-0.2 m up). Logged with the turn and the pops in
  `docs/quality/GAP_PLAN.md`.
- `probe_lab.json`'s camera carries the code's lens (f/2, 64 mm) and chapter I's the owner's (f/0.85, 138 mm): the
  records replay alike, only the depth of field differs.
- Not regenerated: the motion sheets and the feel and street previews (`make motion_sheets`, `feel_previews`,
  `street_previews`); `draw_street.py` does not draw the cards' scale and offset yet. The five chapter files still
  carry the unread "camera_zone" text ("15 m").

## 8. The checks (2026-12-01, all under `nice -n 10`, two jobs)

- `make -C native/demo test JOBS=2`: green in all five configurations (gcc17, gcc20, clang17, clang20, asan). Each:
  demo 30 tests / 525 checks, replay 7 / 275, rumble page 14 / 18 800, feel-targets every target met, feel lab 55 /
  1010, phase B 25 / 278, the four records and texts identical to the committed files and replaying byte for byte,
  `--trace feel` byte-equal (A, B, and the showpiece under each hit-stop setting), probe_lab.json identical to the
  generator's and probe_feel.json's owned keys equal, the living body's measures replaying to the four digests (breath
  style on and off, with her measures too), pops under their ceilings, body 8 / 135, wear 6 / 86; and phase B's trace
  byte-equal across the five configurations.
- `/opt/sunturn/venv/bin/python native/lint_core.py`: 84 files, 0 findings (self-test 59 / 59); the demo's lint 17 files,
  0 findings.
- `GATE_JOBS=2 GATE_TMP=/tmp/feel1_gate_175322 bash tools/ci/gate.sh` (working-tree mode, HEAD f5667a7, the backup
  loop's snapshot 10 holding every Source and native change): **green**, every step: tree, snapshot, core (lint + six
  configurations, 410 tests each: this is `make -C native test` with the gate's build folder), mock (`mock_compile.sh`:
  all passed), mock-selftest (70 / 70 injected errors caught), setup, data, sim-check, sim-clips, solve, assets,
  toolchain. Logs: `/tmp/feel1_gate_175322/sunturn-gate-run.prLUqg/gate-logs`.
