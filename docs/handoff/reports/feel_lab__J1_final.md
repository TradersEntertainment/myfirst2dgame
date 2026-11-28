# Feel lab pass J-1: the tooling, then the jump and the run (final report)

2026-11-28, the J-1 agent. Brief: `docs/handoff/briefs/feel_lab_passJ.md` (J0-J3). Working copy `/home/user/wt/feel-j`.
PC brief: `docs/handoff/briefs/feel_lab_pc_roundJ.md`. Picture: `previews/feel_lab/jump_old_vs_new.png`.

**Sahip için (Türkçe):**
1. Zıplama ve koşu yeniden ayarlandı: koşu 4.8 m/s, koşarak zıplama 0.275 s'de 1.10 m, durarak zıplama 0.90 m, havada
   kontrol 0.85, iniş toparlanması 2 adım; ağır iniş artık ancak 1.6 m'lik düşüşte.
2. Lamba direğinin çubuğu (1.4 m), ağzı ve tepesi düz zıplamanın hâlâ dışında: yükseklik yine sırıkla geliyor.
3. Bilgisayarda henüz denenmedi: nasıl hissettirdiği sizin ellerinizde ölçülecek (PC turu J).

## 1. The numbers beside the rulings

| | ruling | built | note |
|---|---|---|---|
| run speed / walk | 4.8 / 1.5 m/s | 4.8 / 1.5 | |
| run-up | 0.09 s | 0.09 s (full speed on step 11) | |
| stop | 9 steps | 9 (a 0.10 m skid, unchanged) | |
| turn skid | 10 steps above 2.5 m/s | 10, `turn_skid_min_speed` 2.5 | |
| running jump apex | 1.10 m at step 33 | 1.10 m at step 33 (rise gravity 32.0 derived, v0 8.51) | |
| standing jump apex | 0.90 m | 0.90 m (v0 7.70) | |
| tap | 0.40 m | 0.40 m | **`release_min_steps` 6 -> 4** (below) |
| fall gravity | about 1.6 x the new rise (near 46) | **51.2 = 1.6 x 32.0** | below |
| terminal speed | 15 m/s | 15 | |
| air control | 0.85 | 0.85 | |
| light recovery | 2 steps | 2 | |
| hard landing | from about 1.6 m; the jump's own fall always light | `hard_landing_speed` 12.7 m/s = a free fall of 1.575 m at 51.2; falls up to 1.55 m light, the strip's 1.6 m drop hard; every jump lands at most 10.74 m/s (light) | |
| running jump length | stays about 2.5 m | **2.40 m** (-4 %, inside the 10 %) | 4.8 m/s x 60 steps of air |

Why two differ:
- **Fall gravity 51.2, not 46.** The rise gravity the body derives WITH the apex hang is 32.0, not the hang-less
  2h/t^2 = 29.1 that "near 46" came from. I followed the rule (1.6 x the rise, the presets' own rule) over the estimate.
  At 46 the jump would be 2.44 m long instead of 2.40; nothing else changes class.
- **`release_min_steps` 4 (was 6).** At the new launch speed six steps of rise already lift her 0.38 m, so a tap that
  peaks at 0.40 m after a release on step 6 needs a cut gravity of 218 m/s^2 standing and 521 running (a visible snap).
  4 = the old 6 of 47 rise steps scaled to 33 (6 x 33 / 47 = 4.2); the cut gravities are 114 / 164 m/s^2 (3.6x / 5.1x the
  rise; the old were 1.8x / 5.7x). The tap still stops hard; the picture shows it (0.40 m at 0.083 s). The other way
  (keep 6, tap 0.44 m = +10 %) gives 147 / 267 m/s^2; I rejected it as the harder stop.

Derived (the brief: "re-derive only what depends on the changed numbers"):
- **standstill assist** 2.5 -> 3.3 m/s (the old 2.5 / 3.6 of run speed);
- **landing rumble** `feedback.landing_min_speed / landing_k_from / landing_k_span` 4 / 6 / 3.5 -> 6.03 / 9.05 / 5.28
  (x sqrt(51.2 / 22.5)): the same fall heights rumble the same (nothing below 0.36 m, full at 2.0 m);
- **the hitch** `strike.hitch_vy` 1.8 -> 2.8 m/s: under the new rise gravity 1.8 m/s would lift her 0.048 m instead
  of 0.115 m (the test `spring_R2_..._lands_light` caught it); 2.8 keeps the old lift height, so zone 2's reach
  checks (the high bell never in an ordinary arc, with real hitches) hold unchanged. This touches ACTION 2.5's hitch
  cell (a sentence that states a changed number); flagged here because it is outside the body table.
- unchanged on purpose: the vault and roll thresholds (2.6 m/s), the plant, the spring's absolute apex, coyote, the
  buffers, the hang, the mantle. The perfect plant's cap is max(4.4, run cap) in code, so it is 4.8 now by itself.

The five keys (J2): 1 = 0.09 s, 2 = 0.12 s; 3 / 4 / 5 = apex on step 29 / 33 / 38, all 1.10 m; fall gravity 1.6 x its
own rise gravity (65.62 / 51.2 / 39.11); terminal and the landing threshold x sqrt(fall / 51.2) (16.98 / 15 / 13.11 and
14.38 -> **14.2** / 12.7 / 11.10 -> **11.05**: the last two lowered so the 1.6 m drop still lands hard on the 120 Hz
step grid; a walk-off from 1.6 m lands at 14.22 / 12.80 / 11.08 m/s). **"About the same length" does not hold**: at one
run speed a quicker jump is a shorter one: 2.08 / 2.40 / 2.72 m (measured). The `about` lines say so. Start "1+4".

## 2. What in the strip or in ACTION had to move
- **No block, gap or post moved.** Checked against a 1.10 m apex: the plain jump reaches bollards (0.6 m) and never the
  bar (1.4), the port (2.2) or the crown (2.6) (the picture draws them); every gap the old jump cleared it clears.
- The strip's purposes shifted, and the scripts with them: a held standing jump (0.90 m) now clears the 0.6 m wall
  and step block S (a **tap** mantles them); a running jump (1.10 m) clears block H's 1.0 m (a **standing** jump
  mantles it); the terrace -> P running jump misses the lip by 0.10 m (was 0.25) and still mantles. Strip comments
  in `Shell/Demo/st_feel_lab.cpp` updated.
- **The 2.4 m gap is tighter**: the jump is 2.40 m long (was 2.55) at a higher speed, so the take-off window at P's lip
  is about 0.45 m = 11 steps (was about 0.6 m = 20 steps). Coyote time and the mantle catch late and short jumps;
  script A's crossing lands at x 40.95 (F starts at 41.0; the box overlaps). Watch the phase-A gate measure (falls
  into the gap after a jump) in round J.
- ACTION.md: 2.3 (the amendment's outcomes, the table, the forgiveness rows, the pelvis drop /15), the dated line,
  2.5 (hitch +2.8; bounce timings 0.47 s / 0.54 s from the integrator), 2.6 (a running jump: feet <= 1.10 m, never
  the bar), A1.4 (4 steps, 0.40 m, test apex 1.10), 6.1's landing row and 6.3's hard-landing kick threshold (12.7).
  The dated line cites DIRECTOR_NOTES section 32, which does not exist yet.
- Lab text: the F1 overlay and the session summary name the choices "run-up 1 (0.09 s)", "length 3 (2.1 m)" etc.

## 3. Digests, old -> new
Play-through A (`native/demo/feel_playthrough_A.txt`, record `feel_playthrough_A_replay.txt`): 6132 -> 5174 steps,
17 marks, 129 -> 130 events, 5 retunes; end **e06ff4bfe487ebf8 -> 3331b91321eefe32** (exact 30b76c1a62680d5c ->
2ad50e258201528b). Play-through B: 4784 -> 4122 steps, 19 marks, 63 -> 60 body events, 34 -> 35 strike events; end
**cbc7a8223cfa5e66 -> 97e4a100e475865a** (exact aed18399310ce889 -> f06f895fce37a9e3). Both records' `feel` hash
4d6ca1564a585ba7 -> cd29be44d1a30551. `probe_feel.json`: unchanged (regenerated byte-equal).

| A mark | old | new | B mark | old | new |
|---|---|---|---|---|---|
| sec0_start | efa5ee5a60f9ba33 | 25e7657dcca02de1 | b0_start | e9f6199f00361917 | cb00bc080ce596a1 |
| sec1_run_stop_turn | 2f3ebfcadd7fae33 | 658036ee492621e1 | b1_copy | e97d9ea2bad2be67 | 052c0a19ab7cf5c1 |
| sec2_jumps | cb4dbf3cf187141e | 6b66b6d218d6b69f | b2_bounce_give | 25283cb1541e9118 | 768a29478bc26c56 |
| sec3_wall_steps | 7b5070996c799728 | 741a8865a76014aa | b3_take_younger | 39592aa99373f9c8 | 2b6e59e842efc834 |
| sec4_ledge_mantle | 4a29620887f8eacc | 462490e6b8e875a1 | b4_iron | fa423c6b1a188daf | 7cfdfe9bd49e45d3 |
| sec5_gap_fall | 51b52dc5138f3de1 | fdc6addbdfba6e0a | b5_check_swing | b733b37a1f62b6bf | cc3063b29ced111b |
| sec6_ceiling | d6de3e47037a8538 | b81072a730f6e508 | b6_give | c9c1fc45c4c793e3 | 3621f0d1854069da |
| sec7_second_pass | eaca99fd3192aa10 | cb12e6107dad6bc8 | b7_bell | 300672e613851ced | 494005b105af1d55 |
| sec8_gap_jump | 26b585aeed8244f4 | b06e7077ffcd90d8 | b8_overwrite | 86ce5852bb17ecff | 3280266e7b7044d7 |
| sec9_drop_roll | e342464037dbf7ab | d503fc485b8779e5 | b9_perfect_refused | d86f7623734521f2 | c0d53c91f2234bb6 |
| sec10_mantle_cancel | 5e8e41e3f375e9c7 | 8f324ba4e5af95a7 | b10_put_out | 85735d033816cfb2 | 50f471d3bdc609ef |
| sec11_drop_hard | f092be79c64f2e19 | c2504e78d58a75cf | b11_cap | e2925f97c443f35d | deae18167a928c42 |
| sec12_void_cut | 9c4b60da860b3692 | ad02e6b98cd0350e | b12_dry_tock | 6a6125ae8398f19a | e4e66cea7be866ac |
| sec13_coyote | c93e4e5f44134297 | 846cee405ec33cc3 | b13_high_bell | b1537aa8ea2c966d | d0764e3fcb3cada0 |
| sec14_buffer | 776f232d7cd6dfa2 | 167cf1159f47ce01 | b14_staircase | 2f6e16e03ae82c68 | 61bf7dd12864a1f5 |
| sec15_choices | f4f421d704c97555 | 423f29a0e84a9207 | b15_sign | 02f66425c145c44b | b49f031f8f019af9 |
| sec16_end | c4607b5f1d3b7506 | 5b371c9aee0b7e19 | b16_seek | 92b4226a7d4f975a | 3383104adb3f1a77 |
| | | | b17_whiff | 1cb8f8818577b457 | 67498a26b3b307fe |
| | | | b18_end | befe884550c83cc6 | 343393b6fd6ad32f |

Pinned test hashes: `feel_derived_constants_pinned_as_bits` (all four rows, new bits in the test), the strike trace
d3c37c8aefa2cc6a / ae7d7d0b7438bfab -> 787a163b726e3e46 / 142f1c49e0443290, the feedback traces 6c813e703bc0d458 /
b9f1a9a81b3bc973 / dc2c3619f9b00de8 -> 8083a84e5c72d97b / a81f6e5733e7f428 / 530e44421ac03027 (equal in every
configuration).

Script inputs re-authored (every mark name kept, each still proves its verb): A sec3 and sec10 a tap toward the 0.6 m
block mantles it (sec10's cancel jump goes straight up so she stays on S), sec11 a standing jump mantles H, sec15 the
jump held 0.34 s (the old 0.6 s outlasted the air, so every key printed 2.88 m); B sec9 the jump held 0.3 s, sec13 the
high bell pressed on a 6-step look-ahead (`in_air_arc_ahead`: the faster spring carries the bell through the arc in
under the sweep's 4-step startup), sec14 the bar pressed while rising (`wait_for_apex(..., 2.0)`) so it stays
ordinary. Side effect: B's section 6 now lights post 3 as its heading says (the old run met the pigeon there instead).

## 4. B-025: what the two repaired self-test cases prove
`native/ue_stubs/gen_stubs.py` lists `APlayerController::PlayDynamicForceFeedback` (the handle overload) and
`IInputInterface::SetForceFeedbackChannelValues` under `REQUIRES_GUARDED`, so the mock compile's `fallback` run
(`-DSTUB_FALLBACK_BRANCHES`) hides both and compiles the silent fallback again (TECH_SPEC 9.6).
- `rumble-neither-falls-back` now looks in `*.clang++.fallback.log` (it looked in the g++ format log, where (a) is
  always declared): it proves that with neither entry point declared, `SelectPath` returns `EPath::None` and the
  fallback branch of every send compiles.
- `rumble-candidate-b-selected`: no stub mode hides (a) but keeps (b), and a new mode would be a new mechanism, so
  it is re-modelled inside the case: `SelectPath` is asked about a controller type without the native overload,
  with the real (b) types, in the normal clang run, and must return `EPath::InputInterface`. It proves the order
  "(b) when (a) is missing" on the stubs' real IInputInterface/FSlateApplicationBase declarations; it no longer
  proves it for a whole engine build without (a). The reason is written above the cases in `selftest.sh`.
- `SunturnPlayerController.cpp`: comment-only edit (both paths are VERIFIED; the requires-check stays by TECH_SPEC 9.6).
- Result: `mock` green, `mock-selftest` 51 / 51 caught (it was 48 / 50 plus the facts case).

## 5. Verification (Linux)
- `make -C native test JOBS=3`: 6 configurations, 373 tests, 0 failed.
- `make -C native/demo test`: all 5 configurations (unit, replay, rumble page, feel lab 20 tests, phase B 15 tests,
  both play-throughs and records byte-equal and replaying, `--trace feel` byte-equal across configurations).
- The gate: see section 7.
- Previews regenerated (`make -C native/demo feel_previews`; `draw_feel.py`'s fixed labels moved to the new numbers;
  `feel_tool dump-landings`' label 1.10 m). New: `native/tools/st_jump_arcs.cpp` (dumps the body's real arcs) and
  `native/tools/draw_jump_old_vs_new.py` (builds it, takes the old feel.json from git `91cc586`, draws the picture).
  I looked at it: the new running jump rises faster and higher, stays 0.30 m under the bar, lands at 0.50 s instead
  of 0.71 s; the arc is asymmetric (the fall is quicker than the rise); the tap is a short spike.

## 6. NOT verified
- Everything in the engine: nothing ran in Unreal (the shell's only edit is a comment); the PC round J replays the new
  records and builds the friends' zip.
- **How it feels.** The rulings' targets are met in numbers; whether 4.8 m/s, a 0.275 s rise, a 51.2 fall and a hard
  tap read as "good jumps" to the first player is for the owner's and the friend's hands. Specific risks to watch:
  the tap's hard stop (cut gravity 3.6-5.1x the rise), the narrower take-off window at the 2.4 m gap, the shorter
  hang time of a hitch (same height, less time: 0.09 s rise instead of 0.15 s), and footsteps (`footstep_run_stride`
  1.25 m was not retuned: at 4.8 m/s that is 3.8 steps a second).
- The hard-landing threshold on the 120 Hz grid: in keys 3 and 5 the boundary sits between 1.5 / 1.55 m and 1.55 /
  1.6 m (measured by walk-offs), not exactly 1.6.

## 7. The gate
`GATE_JOBS=3 bash tools/ci/gate.sh` (working-tree mode, from the working copy, HEAD f86d6a9 with every Source and
native file of this pass committed by the snapshot committer). A first run 10 minutes earlier was red only in
`snapshot` (files not yet committed), every other step green. The gate has no step for `native/demo`; that suite
was run on its own (section 5).

| step | result | seconds | what |
|---|---|---:|---|
| tree | green | 0 | needed files in HEAD |
| snapshot | green | 1 | Source+native == HEAD |
| core | green | 221 | lint + 6 configs |
| mock | green | 12 | shell vs stubs |
| mock-selftest | green | 59 | mutations caught |
| setup | green | 3 | editor setup tests |
| data | green | 2 | schemas + V1..V18 |
| sim-check | green | 4 | st_sim --check-data |
| sim-clips | green | 1 | st_sim --check-clips |
| solve | green | 1 | st_sim --solve-all |
| assets | green | 0 | cozykit validate |
| toolchain | green | 1 | pins vs PC report |
| **total** | **green** | 305 | mode worktree, HEAD f86d6a9 |
