# Feel lab pass M, stage M-1: the rules (the breath, the vault, the records, the showpiece)

Brief: `docs/handoff/briefs/feel_lab_passM_breath.md` (stage M-1 only; M-2 draws, M-3 verifies). Law: `docs/design/ACTION.md`
§2.3, §2.5, A2.6, A4, A7, §6.1, §6.3.

**Kısaca (sahibine):** "Tek nefes" artık oyunun kuralı: her farklı demire, fenere, çana dokunuş nefesi uzatıyor, koşu
hızı 4,8'den 5,7 m/s'ye çıkıyor, iniş 24 adım içinde yeniden zıplanırsa nefes sürüyor. Sırıkla atlama (koşarken S+J)
çalışıyor; şeridin doğu ucuna 3,0 m'lik bir atlama boşluğu eklendi. Gösteri kaydında tek nefeste on altı farklı şey var.

## What was built

| Piece | Where |
|---|---|
| The breath (A7.1-A7.6, A7.10, A7.12) | `Sunturn/Source/Sunturn/Core/st_breath.{h,cpp}` (new) |
| The vault (A4, 2.5) | `Core/st_strike.{h,cpp}`: `StrikePhase::Vault`, `strike_filter_input`, `vault_headroom_clear`, `vault_path_has_living`, a `step_strike` overload with the collision; events `VaultPlant`, `VaultTick`, `VaultRelease`, `VaultPlainJump` (`st_strike_events.h`); their 6.1/6.2/6.3 rows in `st_feedback.cpp` |
| Every number in feel.json (A1.2) | `Core/st_feel.{h,cpp}` + `Content/Sunturn/Data/feel.json` "strike": `vault_*` (11) and `breath_*`, `ribbon_*` (6), appended |
| The lab | `Shell/Demo/st_feel_lab.{h,cpp}`: the vault's input filter before `step_body` and `hold_body`; `step_breath` after `step_strike`; 6.1's link bonus (`ctx.links`) and the exhale pulse (3 links or more); E ends the breath (A7.5 hands); the breath and the vault folded into both digests only when not at rest; F1 line `nefes / breath`; breath log lines; measures; the ribbon stand-in |
| Tests | `native/tests/test_breath.cpp` (24 tests, named by rule); `native/demo` Makefile checks for the showpiece |
| Showpiece | `feel_tool play-breath` (`native/demo/feel_script_b.cpp` `PlaythroughB::play_breath`, `flow`), `native/demo/feel_playthrough_breath.txt`, `Content/Sunturn/Data/feel_playthrough_breath_replay.txt` |

Rules as built (readings marked R):
- **A7.1** starts on any step from standable (Grounded, Roll, Mantle) to airborne: a jump, a walk-off, a vault's flight, a launch.
- **A7.2/A7.3** links: a sweep `Contact` on a port (give, copy, take, dry tock), iron, bell, sign, a right-hour lift; a `Refuse`; a `PlantResolve`.
  Never a vault, cap, whiff, check-swing, wrong-hour pass or a hitch event by itself. R: the visited set is keyed **by strike point**, so a post's port,
  bar, bracket and crown are four things (the hitch memory was already per point). A ground sweep while a breath is alive (inside the step's window) links too.
- **A7.4** a landing after a stretch that added a link opens a window: she must leave the ground on one of the next 24 steps (a take-off 24 steps after the
  landing step keeps it, 25 ends it and starts a new one). R: **a roll keeps the breath whatever the stretch held**, for the roll and 24 steps after it;
  a mantle after a linked stretch is treated like the roll (kept through the climb, then 24). R (A4.3): a vault **pressed** inside the window bridges the landing
  (its flight comes 32 steps later).
- **A7.5** ends when she lands and does not step, on E (her hands), on a void cut. The astrolabe, Lokum and people do not exist in the lab.
- **A2.6** the hitch memory now ends with the breath (`strike_end_breath` is called by st_breath, never by `step_strike` on grounded steps).
- **A7.6** run cap: `run_cap_bonus_for_links` (+0.15 to link 4, +0.075 to link 8, at most +0.9) on top of the body's 4.8 m/s, returned linearly over 72 steps
  (0.6 s) after the exhale. The ribbon's length (0.35 m per link, 2.5 m cap) is kept in the state for drawing and hangs 72 steps after the exhale.
- **A7.7** an `Answer` event at every completed 4th link, each once (a log line until M-2).
- **A7.12** st_breath is given no world, flags or triggers; its only outside writes are the body's run-cap bonus and the strike's hitch memory (test).
- **A4.1** grounded, free, down + X, |vx| >= 2.6, outside `no_vault`, with 2.4 m of headroom over the path (R: a segment wholly above her head and below
  2.4 m over [her feet, the ground covered in 32 steps + 3.3 m]). Plant 8, pivot 24, she leaves the ground on vault step 32 with apex = planted ground +
  1.60 m (perfect 1.85), her plant speed kept (perfect + 0.3 m/s). Through the plant and the pivot her forward speed is held (2.5 "forward speed kept").
  **R (rule fix found by the measurement):** if she runs off a lip during the plant or the pivot the vault launches on that step (the pole carries her);
  without this a deep pit let her fall first and then launch 1.6 m above the ground she left: 5 m clears.
- **A4.2** a jump pressed during the vault never reaches the body (`strike_filter_input`, also in a hit-stop); the first press is held and judged at the
  vertical (vault step 20): perfect within +-5 (steps 15-25). Later presses do not change the grade.
- **A4.3** no link. **A4.4** slower than 2.6 m/s: an ordinary sweep (no socket). **A4.5** a living thing within 1.0 m of the path: a plain jump (the running
  jump's 1.10 m apex as a fixed arc, her speed kept), tested against a pigeon stand-in.
- Feedback (6.1/6.2/6.3): vault plant L 0.25 + a 4-step hit-stop; the vertical's tick H 0.15; the release kick 2 cm back; a perfect release H 0.30.
  The link bonus and the exhale pulse are now fed (they were coded in st_feedback and waited for st_breath).

## Measured numbers

| Quantity | Value | Source |
|---|---|---|
| Run cap per link | 4.95 / 5.10 / 5.25 / 5.40 / 5.475 / 5.55 / 5.625 / **5.70 m/s** (link 1-8), 5.70 after | `breath_A7_6_run_cap_growth_per_link_and_ceiling`, `breath_A7_6_the_body_runs_at_the_grown_cap` |
| The step | a take-off 24 steps after the landing keeps the breath; 25 ends it | `breath_A7_4_landing_survives_rejump_at_24_dies_at_25` |
| Roll | kept through the roll (38 steps) + 24; ends on the 25th | `breath_A7_4_a_roll_keeps_the_breath` |
| Ribbon | 0.35 m per link, 2.45 m at 7, 2.50 from 8; hangs 72 steps | `breath_A7_6_ribbon_length_per_link_and_cap` |
| Vault | plant on step 1, tick on 20, leaves the ground on 32; apex 1.60 / 1.85 m +-0.01 | `vault_A4_1_...`, `vault_A4_2_perfect_window_pm5_at_the_vertical` |
| **Vault clear, lip to lip** | **3.32 m ordinary, 3.71 m perfect** at 4.8 m/s; 3.86 / 4.29 m at the grown cap 5.7 m/s | `vault_2_5_clears_lip_to_lip_3_0_ordinary_3_6_only_perfect` (written into ACTION §2.5's [D] cell, that cell only) |
| The strip's gap | ordinary: left at the lip + 0.00, down at 100.46 on the lower landing (far lip 100.5); perfect: left at the lip + 0.16, down at 100.89 on the upper landing (edge 101.1) | showpiece §4 |
| Top speed | 5.639 m/s in the showpiece's long line (4.8 in every record before it) | showpiece measures |

The showpiece's breaths (those that ended with a link; `feel_playthrough_breath.txt`):

| Breath | Links | Top speed | Time |
|---|---|---|---|
| beginner: one jump, post 1's port in the air, a landing | 1 | 0.0 m/s (a standing jump) | 0.93-1.55 s |
| the vault over bollard 1, post 2's bar (perfect), braked in the air, its crown (perfect, apex 3.49 m) | 2 | 4.80 m/s | 2.74-4.48 s |
| **the long line**: post 1, 2, 3 ports, the bell, post 4 port, bollard 3, post 5 port (refused), bollard 4, post 6 port, post 6 bar, sign 1, sign 2, sign 3, bollard 6, lane bell, sign 4; answers at 4, 8, 12, 16; four landings bridged (one a roll) | **16** | **5.639 m/s** | 8.52-14.88 s (6.4 s) |

The longest breath is sixteen: **sixteen was reached** (with the iron added below). Marks for stills: `s0_start s1_beginner s1_struck s1_exhale s2_vault
s2_vault_plant s2_vault_release s2_bar s2_crown s2_upper_apex s3_long_line s3_answer_4 s3_answer_8 s3_answer_12 s3_answer_16 s3_exhale s4_vault_gap
s4_ordinary_plant s4_perfect_plant s4_upper_landing s9_end`. The start is the phase B start (zone 2's west end, x 53.3; read as "the friends' start",
where the friends' build begins). Zone 2 alone gives eleven links to this line: its bars lie 1.15 m past bollards whose bounce clears them, so a
fluent line passes over them.

## Records (old digest -> new digest, the rule that moved it)

| Record | Old | New | Why |
|---|---|---|---|
| A (`feel_playthrough_A_replay.txt`) | end 687493cdf1204f21; header `feel cd29be44d1a30551` | end **687493cdf1204f21** (same); header `feel 8ad66e329df63af0` | only the header's feel.json hash: feel.json gained the vault's and the breath's numbers (A1.2). Every mark, event and the text are byte-identical. (A first placement of the vault terrace at x 75-79 moved A's jump-length run; it was moved east.) |
| B (`feel_playthrough_B_replay.txt`) | end e8476e68a6db4556; marks b3 36462a6aeec6abc8, b6 da77e43dd46794d6, b14 797201a307084aa1, b15 1a194ae7f1e4655d, b17 b013e96a299700a2, b18 f32b49d85979130b | end **e8476e68a6db4556** (same); b3 a90c3a36dcded227, b6 fad99f9bb3bf1c77, b14 52d6fcc3ea7d9549, b15 75b63da162a98a0d, b17 b06c6f455333da8e, b18 882cf7c23e97e5bd; feel header as A | A7.2/A7.6: a breath with a link now folds its rule state into the digest at those marks; 6.1: the link bonus raises later contacts' pulses by 0.02 H / 0.016 L per link and a 3-link breath ends with the exhale pulse. No input, move, contact, landing, lamp or hour changed (the text differs only in motor levels, the exhale line and the pass-M measures; exact native digest 9551a4aa4ddd1a98 -> 8dd94f1a6b4c1563) |
| goal (`feel_playthrough_goal_replay.txt`) | end 34c1bfed92fb8254 | end **34c1bfed92fb8254** (same); every mark the same | **did not move** (ground sweeps only: no breath ever links). Only the feel header line, and the native exact digest printed in the text (d37e207892a0f00f -> df91e5731091e8a9): the strike state's per-point arrays now cover the five iron points added beyond the posts |
| showpiece (`feel_playthrough_breath_replay.txt`, new) | - | end **8425b391d40eb753** (exact 5435b631f907e658), 3726 steps | new |

All four replay byte for byte; the showpiece traces byte-equal twice per hit-stop setting (on, reduced, off) and from its record; the living body's
`figure-measures` replays all four to their final digests (now checked in `make -C native/demo test`).

## What the strip gained (probe_feel.json regenerated)

1. **The vault gap** at the strip's east end, on the way to no lamp: the east wall moved from x 93 to x 103 and the street goes on to it; a 0.6 m terrace
   x 93.5-97.5 (lip 97.5), the 3.0 m gap whose floor is the street (the lower path), a lower landing x 100.5-101.1 (0.35 m under the terrace, so an
   ordinary vault that lands there never mantles up), the upper landing x 101.1-103 at the terrace's height, 3.6 m from the lip. `camera_x_hi` 87 -> 97,
   `zone3_x1` 93 -> 103. Why there: east of every lamp, east of the 38 m of flat floor (x 54.4-92.4) the living body's tests run on, east of record A's
   jump-length run (to x 79.5); nobody is ever stopped (0.25 m and 0.6 m blocks are hopped). Blocks appended last: no older segment changed index.
   `Strip::vault_lip_x / far_x / upper_x / top_y / low_y` name it (defaults, not read from the file).
2. **Iron beyond the posts** (x 76.8-80.8, appended to the strike world, every older point keeps its index): `bollard_5` 76.8, `sign_3` (77.9, 1.85 m),
   `bollard_6` 78.9, `lane_bell` (80.0, 2.45 m; the bell hangs before the last sign because a bell outranks iron in the choice, A2.2), `sign_4` (80.8,
   2.05 m). Reason: one breath of sixteen different things (zone 2 gives eleven to a fluent line). East of every phase B and goal record's reach.
3. **The key legend** (`probe_feel.json` "help", written by `feel_tool probe-json`): "... J · K · S · **koşarken S+J** · Esc çıkış" / "... **S+J while
   running** ..." (bare, like the other keys: decision 3, no teaching text).

## The stand-ins for stage M-2

- The ribbon: `LabGlowKind::Ribbon` beads every 0.2 m from the pole's tip against her motion, `BreathState::ribbon` long; the flame's hour colour when
  lit, faint grey when capped. The shell draws it as any glow (no shell line added).
- The answers and the exhale: log lines (`breath answer 4 (the place answers)`, `breath exhale 16 links (landed)`) in the play-throughs.
- Everything M-2 needs to draw is readable without touching a rule: `FeelLab::breath()` (links, ribbon, hang, alive), `breath_event_at` (Link with the
  point, Answer, Kept, End with links and why), the strike's `phase == Vault` and `phase_steps` (plant 1-8, pivot 9-32, the vertical on 20), `vault_jump`.

## Where the code and the design disagree (the design won unless said)

1. **A7.6 "at most 4.5 m/s"** vs §2.3 "+0.9 (5.7 m/s)": §2.3 was re-ruled by pass J (run 4.8 m/s, DIRECTOR_NOTES 32), so the later ruling wins: +0.9 on
   top of the 4.8 run, 5.7 m/s. A7.6's 4.5 is the pre-pass-J number.
2. **§2.5 vault clears "≈ 3.3 to ≈ 3.8 m"**: measured 3.32 / 3.71 m; written into the cell.
3. **The vault's walk-off** (my rule fix above) is not written in A4; A4 says she leaves the ground on step 32. On flat ground she still does.
4. **`strike_end_breath`'s TODO** in `st_strike.h` asked exactly this: done, and its test is `breath_A2_6_hitch_memory_ends_with_the_breath`.
5. Code that had to follow the rule (not weakened): `strike_determinism_same_inputs_same_trace_and_digest`'s pinned digest moved (trace unchanged) because
   the hitch memory is no longer cleared on grounded steps (comment in the test); `test_feel_b` zone counts now count zone 2 and the iron beyond it
   apart (zone 2's numbers unchanged); `set_run_cap_bonus` (the figure's sprint tool) is a floor under the breath's bonus.

## Tests and commands

- `make -C native test JOBS=3`: all 6 configurations, 397 tests, 0 failed.
- `make -C native/demo test JOBS=3`: all configurations passed (gcc17 gcc20 clang17 clang20 asan).
- `bash native/mock_compile.sh`: all passed. No engine call was added; no Unreal-side line changed (the shell draws the ribbon beads as glows it
  already draws; everything else is in the portable lab). Unverified until the PC round: nothing new on the Unreal side beyond that.
- `test_breath.cpp`: `breath_A7_2_links_count_only_different_things`, `breath_A7_3_repeated_target_adds_none`, `breath_A7_7_answer_at_4_8_12_16_only`,
  `breath_A7_4_landing_survives_rejump_at_24_dies_at_25`, `breath_A7_4_without_a_link_it_dies_at_once`, `breath_A7_5_ends_when_she_lands_and_does_not_step`,
  `breath_A7_5_her_hands_end_it`, `breath_A7_4_a_roll_keeps_the_breath`, `breath_A7_4_a_roll_cancelled_by_a_jump_keeps_the_breath`,
  `breath_A2_6_hitch_memory_ends_with_the_breath`, `breath_A7_6_run_cap_growth_per_link_and_ceiling`, `breath_A7_6_the_body_runs_at_the_grown_cap`,
  `breath_A7_6_ribbon_length_per_link_and_cap`, `breath_A7_12_writes_no_trigger`, `vault_A4_1_running_down_x_vaults_and_leaves_on_step_32`,
  `vault_A4_2_jump_during_plant_or_pivot_never_cancels`, `vault_A4_2_perfect_window_pm5_at_the_vertical`, `vault_A4_2_only_the_first_press_is_judged`,
  `vault_A4_4_slower_than_2_6_is_an_ordinary_sweep`, `vault_A4_1_no_vault_volume_and_2_5_headroom`, `vault_A4_5_a_living_thing_near_the_path_makes_a_plain_jump`,
  `vault_A4_3_adds_no_link_and_bridges_a_landing`, `vault_2_5_clears_lip_to_lip_3_0_ordinary_3_6_only_perfect`, `vault_A4_1_running_off_a_lip_during_the_pivot_leaves_at_once`.
  Trace equality per hit-stop setting: the demo Makefile (the showpiece twice per setting, and its record replayed).

## What is weak

- **The body under the breath (for M-2):** `figure-measures` on the showpiece reports 85 single-step pops of her body parts (largest 1.149 m, the right
  hand at step 1669, in the long line) and 14 of her cloth: the living body has no pose for the vault, the plant chains and the braked air; every other
  record still has none of this. The planted-foot slide stays 0.
- **The upper route needs air braking** (stick back right after the bar resolve): the bar, the bracket and the crown sit within 0.45 m of each other, and
  a bounce at run speed carries her past them. It is a skill, not a gift; M-2's camera and body should make the brake read.
- **The perfect window to the upper landing is narrow** at 4.8 m/s (the perfect clears 3.71 m against the 3.6 m it must reach: about 0.11 m of plant
  placement, wider at the grown cap). The ordinary clears the 3.0 m gap with 0.32 m to spare.
- **Four links per post** (port, bar, bracket, crown are separate things by the point-keyed reading); if the designer reads "fixture" as the whole post,
  `breath_detail::link_key` is the one place to change.
- The showpiece's player is a script with a fluent rhythm; whether hands find a sixteen is for the jury and the owner.
- Not done here (the brief's "not in this pass"): sockets, awning arms, hush volumes, the "his round" line, recorded breath sounds, the hook; their
  GAP_PLAN lines are left to stage M-3 with the pass's close-out.
