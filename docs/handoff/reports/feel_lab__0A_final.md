# Feel lab, phases 0 and A — the close-out (final report)

2026-11-27 (night), updated 2026-11-28 after the independent verifier's two open items (sections 2, 3, 4,
5). Close-out engineer of the feel lab's phases 0 (rumble) and A (the body). Inputs: the brief
`docs/handoff/briefs/feel_lab.md`, the design `docs/design/ACTION.md` (revision 2), the three builders' reports
(`feel_lab__0A_core-body.md`, `feel_lab__0A_rumble-input.md`, `feel_lab__0A_lab-strip.md`), the 40 review findings
(`feel_lab__0A_review_findings.json`) and the director's nine decisions on them, plus three maquette items from PC
round 8 (`docs/handoff/pc_runs/2026-11-27/replay1/REPORT.md`).

**Kısaca (Türkçe):** His laboratuvarı sahibin eline gitmeye hazır. 40 bulgunun hiçbiri açık kalmadı: 27'sini
duran düzeltme mühendisi kapatmıştı (ağaçta tek tek doğrulandı), 6'sını bu tur kapattı (biri bu raporun çekirdek
ekibi listesi), 5'i tasarımcının sorusuydu ve yönetmenin kararıyla uygulandı, 2'si kusur değil. Kör seçim artık iki ayrı seçim:
1 ve 2 koşuya kalkışı, 3, 4 ve 5 zıplamanın uzunluğunu değiştiriyor. Ekranda, Hisset.bat'ta ve KURULUM'da bedenin
ne yapabildiğini söyleyen tek söz yok. Koşarken dokunulan zıplama da 0,35 m'de kalıyor. Boşluğa düşünce kenardan
geri çekilmiş güvenli yere dönülüyor: kenarı ne yaparsa yapsın (zeminin sonu, zeminin üstündeki bir boşluk, güvenli
taşın yanındaki güvensiz zemin) en az 0,75 m geride; basılı tutulan çubuk onu bir daha boşluğa yürütmüyor (bırakıp
yeniden basınca yürüyor) ve dönüş yeri her düşüşte birkaç milimetre kaymıyor (2026-11-28 doğrulayıcı turu). Oturum kaydı çıkışta da yazılıyor. Bahçe maketinin gece değerleri 0,8 EV ve
4 cd oldu; üç ipucu artık panele sığıyor. Bu ekibin kapıları yeşil (satırlar aşağıda); 28 Kasım'daki mock derleme, başka ekiplerin 00:23'te gelen
dosyalarında (KF1, gökyüzü, iskelet denemesi) kırık, his laboratuvarının dosyalarında değil. Unreal tarafında hiçbir şey
denenmedi.

## 1. The lab as the owner will meet it

- **Start:** build with `Sunturn\Derle.bat`, then double-click `Sunturn\Hisset.bat` (full screen, no editor
  window; `-game -fullscreen -SunturnProbeFile=probe_feel`). Its window says, in Turkish then English, that this
  is a movement test rig and not the game's picture, and lists the keys. **Esc quits.**
- **What the owner sees:** a white strip, a white mannequin with a darker coat tail and a brass-tipped pole, the
  real game camera (21 m). The HUD's top left: the rig's title and "Bir deneme düzeneği; oyunun görüntüsü
  değildir." Bottom right, keys only:
  - "A / D koş · Shift yürü · Boşluk zıpla · Esc çıkış"
  - "1 2 · 3 4 5 ayar · E başa dön · Yukarı ok kamera · T titreşim sayfası · F1 sayılar · F5 feel.json"
  - Nowhere (HUD, `Hisset.bat`, KURULUM section 13) does the lab say what the body can do.
- **Keys:**
  - A / D or the left stick: move. The stick goes through ACTION 2.2's circular 0.30 deadzone, the length clamp
    and the 3-step blowback filter; the pad walks below 0.6 deflection, the keyboard with Shift.
  - Space / pad A: jump.
  - Esc: quit.
  - The rig's keys, for the helper:
    - 1 / 2: the run-up choice (0.11 / 0.14 s).
    - 3 / 4 / 5: the jump-length choice (2.25 / 2.5 / 2.8 m).
    - E / pad B: back to the start.
    - Up arrow / d-pad up: camera 21 m / 15 m.
    - T / pad View: the rumble test page.
    - F1: live numbers; the only place that names the active choices.
    - F5: reload `feel.json`.
- **Records:** every session is written to `Saved\SunturnFeel_<date>.txt`:
  - every 10 s;
  - on F5;
  - in `QuitThroughEngine` (Esc, `-SunturnShotQuit`, a finished replay);
  - in `EndPlay` (window close).

  The record stores both blind choices at the start (`preset 1+4`) and every switch with its step
  (`retune <step> 2+4 ...`).
  - `native/demo` `feel_tool replay <file>` replays a session within 2 mm.
  - It prints the gate's measures: first input to first jump, gap falls (after a jump / walked in), landings by
    class, time per choice, pad vs keyboard.
- **What the two PC rounds must prove first:**
  - **Round 0** (`feel_lab_pc_round0.md`, section 8):
    1. Which force-feedback branch compiled, with the real declarations of `PlayDynamicForceFeedback`,
       `EDynamicForceFeedbackAction` and `SetForceFeedbackChannelValues`.
    2. The owner's two answers word for word, with the shortest felt pulse on each motor as delivered
       milliseconds.
    3. Whether the pad stops at quit.
  - **Round A** (`feel_lab_pc_roundA.md`, section 7):
    1. A clean build, and both engine replays of the play-through `RESULT OK`, with the digests in its section 3.
    2. The owner's session records, the last one written at quit.
    3. The owner's answers word for word, the two blind-choice questions included.
    4. The keyboard layout (Turkish Q or F) and the pad used.

## 2. Every finding (index in the JSON: status — evidence)

0. Void-cut foothold at the brink — **fixed**.
   - The foothold is the start of the last stretch of at least 6 safe steps. That part was done by the stopped
     engineer, with test `body_A14_2_foothold_is_the_landing_not_the_brink`: one cut in 6 s.
   - This round added the set-back: box_width + `foothold_setback` (0.30, new in `feel.json`) inside the ends of
     its ground. Flat safe segments that continue it count as the same ground.
   - Test `body_A14_2_foothold_set_back_from_the_brink`.
   - Strip: section 12 of the play-through stands 0.97 m from the brink (x 50.43).
   - **2026-11-28, the verifier's three open cases, closed** (test `body_A14_2_foothold_set_back_from_every_brink`,
     written first; the first run of it failed on case (b), the 2 mm creep, before the fix was complete):
     - (a) a void box over continuous floor (floor -10..10, void x 0..1.2 covering the floor): the void's edge is
       now a brink; a landing at -0.30 gives the foothold -0.75 (was -0.30, 7.5 cm from the void's edge);
     - the creep (-0.300 to -0.230, -6.000 to -5.998): the place where she is put down (`place_body`, the respawn)
       begins the next safe stretch itself (`seed_stretch`), so the foothold stays bit-equal over five cuts;
     - (c) a 1.2 m safe slab beside unsafe ground: unsafe ground she can stand on is not a brink, so the foothold
       keeps 0.75 m from the void side with the box on the slab (was the slab's middle, 0.375 m from the brink); a
       0.6 m slab gives the end farthest from the void, box on the slab;
     - (d) a wall at the end of the ground is not a brink either;
     - and the held stick: after a respawn the move held through the cut is ignored until it is released
       (`BodyMotion::move_latched`, hashed in the state digest). In each case 15 s with the stick held at 0.5
       toward the void gives exactly **1 cut** (the verifier measured 33, 1 and 9); released and pushed again,
       she walks in each time and comes back to the same foothold.
1. Step-up headroom and an overlapping ceiling — **already fixed**: `headroom_clear` / `find_ceiling` in
   `st_body.cpp`; tests `body_edge_step_up_needs_headroom`, `body_edge_overlapping_ceiling_stops_the_rise`.
2. Presets mix the two blind choices — **for the designer**: decision 2 implemented (section 3).
3. A running tap rose 0.63 m — **for the designer**: decision 1 implemented, with a running cut gravity. Test
   `body_A1_4_running_tap_min_jump_0_35`; the play-through shows "running tap at 3.60 m/s: apex 0.350 m".
4. `--trace feel` missing — **already fixed**: `feel_tool play|replay --trace feel <file>`. The `make -C
   native/demo test` gate prints "[cfg] --trace feel: the play-through twice and its record replayed give
   byte-equal body traces"; test `trace_determinism`.
5. Roll boundary not tested — **already fixed**: `body_2_3_roll_boundary_2_6_m_s_ground_speed` (2.59 is hard,
   2.60 rolls).
6. Preset falls not asserted — **already fixed**: the stopped engineer added the 1.15 m light and 1.6 m hard
   asserts. This round's `feel_blind_choices_runup_and_length` keeps them for every length choice, in both
   run-ups.
7. Run-up reaches 3.6 m/s on step 14 — **not a defect**: 13 ± 1 is the binding outcome (decision 1); 0.11 s is
   13.2 steps. Said in `feel.json`'s `about`; tests `body_2_3_run_accel_13_steps` and
   `feel_blind_choices_runup_and_length` (12..14).
8. Zero-tolerance replay of PC sessions — **already fixed**:
   - `feel_tool replay` compares within `--tolerance`. The default is `lab_engine_tolerance` (2 mm) for a session
     and 0 for the script record.
   - The byte-for-byte rewrite is information only for a session.
   - The round A brief says "within 2 mm".
9. `std::lround` returns long — **already fixed**: `Fnv::milli` / `tenk` cast `std::round` to `std::int64_t`
   (`st_feel_lab.cpp:61-62`).
10. `double` in Shell/Demo — **fixed**:
    - The step accumulators are integer ticks (by the stopped engineer).
    - This round made the frame-time conversions in `StickShaper` and `FeelLab::update` float, and those in
      `RumblePage::update` too.
    - What remains is the digest's rounding to mm and 1/10000, and the calls to the core's own
      `st::fmt_fixed(double)`: serialising and formatting, as the core itself does.
11. Unbounded reserve on a hand-edited `counts` line — **already fixed**: `record_reserve_cap` 65536; the
    `record_corrupt` check "a counts line claiming 1e8 events is refused".
12. `FeelFieldInfo` without initialisers — **already fixed** (`st_feel.h:145-147`).
13. Missing `<cstddef>` / `<cstdint>` — **already fixed**: both are included in `feel_tool.cpp`,
    `test_feel_lab.cpp`, `test_rumble_page.cpp` and `test_feel.cpp`.
14. 0 / 0 rumble frames above 120 fps — **already fixed**: `RumblePage::update` holds the level of the coming
    step; test `no_gaps_above_120_fps`.
15. Pulse lengths are whole frames — **already fixed** (the alternative fix):
    - The page measures every delivered pulse; test `pulse_delivered`.
    - The shell logs "rumble page: delivered low|high <ms> ms (<frames> frames) at <fps> fps".
    - Round 0 records the owner's floor as delivered milliseconds.
16. Owner-facing text teaches the mechanics — **fixed** (decision 3):
    - The HUD help, `Hisset.bat` and KURULUM 13 were rewritten.
    - Test `no_teaching_text` reads the three of them and refuses 23 words of verbs and obstacles.
    - 2026-11-28: `Hisset.bat` still said "hareket ve vurus denemesi" / "a movement and striking test rig" (the
      verifier). Now "hareket denemesi" / "a movement test rig"; its comment header too. The banned list gained the
      later phases' words (vuruş, vurus, vurma, strik, çakma, sıçra, bounce, pole, iron, demir), which also caught
      the HUD's zone label "Bölge 2 (demir)" / "Zone 2 (iron)": now "Bölge 2" / "Zone 2" (feel_tool, probe_feel.json
      regenerated).
17. The rumble page names later verbs — **fixed** (decision 3):
    - Every pattern is "Desen N · ağır en çok … · ince en çok … · … s", with its envelope as numbers.
    - The names and ACTION 6.1's notation go to the log only.
    - Test `later_phase_names_hidden`: 38 patterns as numbers, 26 ladder / pulse rows named, no verb word on any
      page line.
18. `--trace feel` (completeness) — **already fixed**: as finding 4.
19. The "capsules" diagram — **for the designer**: decision 8. The phase A set is strip, arcs (per length choice,
    plus a running tap), landings and route; `boxes.png` was removed; the README says nothing is missing for A.
20. Circular deadzone and blowback filter — **already fixed**: `stdemo::StickShaper` (`st_feel_lab.cpp`); test
    `stick_shaper`; the shell feeds it the raw stick (`LabStickX/Y`). Decision 4 is satisfied: the garden still
    reads `MoveX` with its 0.2 per-axis cut.
21. The F5 knob table cuts off zone 1 — **already fixed**: round A's knob row says "never below 0.90", with the
    reason.
22. ACTION 2.3's numbers contradict each other — **for the designer**: decision 1 (see "For the designer").
23. The blind choice and the gap gate cannot be measured as written — **for the designer**:
    - (a) Decision 2.
    - (b) and (c) are not decided. The lab now measures both readings: `gap_falls` and `gap_falls_after_jump`,
      and "first input to first jump" (test `measures`). The designer chooses the gate's reading.
24. KURULUM: a wrong figure and two confusing lines — **already fixed**:
    - The tree had "çeyrek saniyede (en geç yarım saniyede)", "Editör penceresi açılmaz" and "kuklanın kutusu".
    - This round's rewrite for decision 3 keeps the last two and drops the void-cut sentence altogether.
25. The rumble page's Turkish — **already fixed**:
    - "Ağır motor" / "İnce motor".
    - Decimal commas: `fixed2(..., true)`; test `text_and_names` ("ağır 0,20", "Taban 0,12").
    - The shape line is now numbers only, Turkish then English.
26. The "↑" glyph is not in the HUD font — **already fixed**: "Yukarı ok" in the help, "yukarı ok: 21 / 15 m" in
    the overlay.
27. HUD tone slips — **already fixed**: "zıpla", "kayıt oynatılıyor — dokunma", "ayar seçildi".
28. Round A lacks the follow-up question and the keyboard layout — **already fixed**: section 6 item 2's
    follow-up, section 4's "Türkçe Q or Türkçe F".
29. Phase 0's floors have nowhere to go — **not a defect** for phase A:
    - The round 0 brief says plainly that phase B adds `rumble.pulse_floor_low_ms`, `pulse_floor_high_ms` and
      `level_floor` with the mixer.
    - Until then the page's floor 0.12 is a compiled constant.
    - Repeated in section 6 below.
30. The core-team edit list is missing — **fixed by this report** (section 6).
31. The session record is not flushed on quit — **fixed**:
    - `EndPlay` calls `Probe.FlushFeelSession()` (already done). This round also calls it at the top of
      `QuitThroughEngine`, which covers Esc and `-SunturnShotQuit` before the engine's quit.
    - Test `ten_second_session`: a 10 s session's record, and a 4.5 s one, parse and replay to their end digest.
32. The pad stick reaches the body unfiltered (shell) — **already fixed**: as finding 20 (`FeelToLabInput` gets
    `FeelStick.shape(LabStickX, LabStickY, Dt)`).
33. Stop at `EndPlay` may not reach the pad — **already fixed** as the finding asked: round 0's header table item
    15 and the numbered "Stop at quit" step in section 4 (unverifiable here).
34. No gate run declares both candidates — **already fixed**: `mock_compile.sh` mode `cand_ab`; selftest case
    `rumble-both-prefers-a`.
35. The fallback still needs `EDynamicForceFeedbackAction` — **already fixed**: the round 0 brief, section 2, says
    the name is used inside the requires expression and needs declaring; no "outside the requires" comment remains.
36. `ApplicationCore` warned for every file — **already fixed**: `uht_lint.py` downgrades only includes inside a
    `__has_include` block (`has_include_guarded_lines`).
37. The round 0 brief was stale — **already fixed**: section 0 now reads "Where the page is"; "four extra
    configurations" lists four; the always-last question is in section 6.
38. The unattended still leaves an idle session file — **already fixed**: round A, section 4: bring back only the
    files later than the owner's start, and keep the idle one apart.
39. KURULUM inaccuracies (shell) — **already fixed**: as finding 24.

Totals:
- **Fixed this round (or finished this round):** 6. These are 0, 10, 16, 17, 30 and 31.
- **Already fixed by the stopped engineer, verified in the tree:** 27. These are 1, 4, 5, 6, 8, 9, 11, 12, 13, 14,
  15, 18, 20, 21, 24, 25, 26, 27, 28, 32, 33, 34, 35, 36, 37, 38 and 39.
- **For the designer, implemented by decision:** 5. These are 2, 3, 19, 22 and 23; 23 (b) and (c) are measured
  both ways and left to the designer.
- **Not a defect:** 2. These are 7 and 29.
- **Open:** none.

## 3. The director's decisions as implemented

1. **ACTION 2.3: the outcomes bind, the derived constants do not.** The built numbers:
   - running jump apex 0.95 m at step 47 (play-through: step 46–47, sampled every frame), length 2.55 m;
   - standing jump 0.50 m;
   - **minimum jump 0.35 m for a standing AND a running jump** released at step 6 (or at once). The core derives
     a second cut gravity, `g_cut_run` (81.5 m/s², against 25.6 standing); a jump's cut is lerped by
     |vx| / run_speed, as its launch speed is (`jump_cut_gravity`, `BodyMotion::cut_gravity`);
   - 0 to run in 14 steps (inside 13 ± 1); stop in 14 steps with a 0.100 m skid;
   - the landing classes, coyote, buffers, mantle, roll and void cut as the brief's tests state them; all of them
     are in `test_body.cpp`, which now has 46 tests.
2. **Two independent blind choices.**
   - `feel.json`'s presets carry a `group`:
     - "1" `runup`: the base 0.11 s;
     - "2" `runup`: `run_accel_time` 0.14 and nothing else;
     - "3" `length`: 2.25 m; `jump_apex_steps` 42, fall 27.81, terminal 10.56, hard 8.1;
     - "4" `length`: the base, 2.55 m;
     - "5" `length`: 2.8 m; `jump_apex_steps` 52, fall 18.62, terminal 8.64, hard 6.63.
   - Each length keeps the 0.95 m apex and the base ratio of fall gravity to rise gravity (22.5 / 14.34, "the
     fall weight rule"). Terminal speed and the hard-landing threshold scale by the square root, the threshold
     rounded up 1 %, so a 1.15 m fall stays light and a 1.6 m fall hard.
   - `st::parse_feel` takes "1+4": the listed presets in order, at most one per group, never a field set twice;
     each case is a load error.
   - Keys 1–5 switch one choice and keep the other; the lab starts on 1 + 4.
   - Nothing on screen names the choice except the F1 line "kör seçim / blind choice: run-up 1 (0.11 s) ·
     length 4 (2.5 m)".
   - The record stores `preset 1+4` and every `retune <step> <choices>`. The measures print the time per choice.
   - Tests: `feel_blind_choices_runup_and_length`, `presets_and_reload`, `record_round_trip`.
   - Shell: `EKeys::Four` / `Five` (KNOWN, added to the facts and the stubs); the log line names the choices.
   - Play-through section 15 runs keys 2, 1, 3, 5 and 4:
     - run-up 18 steps at 0.14 s, 14 at 0.11 s, the length unchanged;
     - lengths 2.28 / 2.58 / 2.82 m, the apex 0.95 m each time.
3. **No teaching text.**
   - HUD, `Hisset.bat` and KURULUM 13 as in section 1.
   - The rumble page shows patterns as numbers with motor levels and durations.
   - The names, the later phases' verbs among them, go to the log only.
   - Tests: `no_teaching_text`, `later_phase_names_hidden`.
4. **The pad stick:** `stdemo::StickShaper` applies the circular 0.30 deadzone, the length clamp and the 3-step
   blowback filter. It is portable and tested in `stick_shaper`. The garden's `MoveX` is unchanged.
5. **The void cut:** the last safe foothold is the start of a safe stretch held for at least 6 steps, set back
   0.75 m (box 0.45 + 0.30) from every brink: the end of the ground, the edge of a void standing on it; not from
   unsafe ground she can stand on or a wall. Where she is put down begins the next stretch (no creep), and the
   stick held through the cut moves her no more until released. Three tests (finding 0).
6. **The session record:** flushed every 10 s, on F5, at `QuitThroughEngine` and at `EndPlay`. Test
   `ten_second_session` shows that a 10 s session leaves a whole record.
7. **`--trace feel`:**
   - `feel_tool play|replay --trace feel <file>` writes one `st::append_body_trace` line per step.
   - `make -C native/demo test` runs the play-through twice and its record once, in every configuration, and
     requires byte-equal traces.
8. **The diagrams of phase A:**
   - `previews/feel_lab/strip.png`: the strip with its collision.
   - `arcs.png`: the running jump of keys 3 / 4 / 5 and a running tap, with the 0.35 m line.
   - `landings.png`: the landing classes on the strip's drops.
   - `route.png`: the play-through, its zone-2 panel widened to x 81 so that the five jumps of section 15 show.
   - I looked at all four. `boxes.png` is removed; the README states the set.
9. **No `std::pow` / `std::tan` in the body's derivation:**
   - The stop curve's r^n is a product loop.
   - The floor slope is data: `max_floor_slope_tan` 1.0 replaces `max_floor_slope_deg` 45 in `feel.json` and
     `FeelBody`.
   - Test `feel_derived_constants_pinned_as_bits` pins the bit patterns of `run_accel`, `g_up`, `g_cut`,
     `g_cut_run`, `v0_run`, `v0_stand`, `stop_mult`, `stop_sub`, `floor_slope_tan` and `apex_table_max_vy`,
     plus an FNV-1a hash of the 256-entry apex table.
   - It does so for 1+4 (= the compiled defaults), 2+4, 1+3 and 1+5.
   - It passes in all six core configurations, libc++ included.
   - `std::sqrt` stays: IEEE 754 requires it correctly rounded.

**The maquette (PC round 8):**
- **A.** `garden.lamps.cd` 4 and `glow.exposure_ev_night` 0.8 are set in four places together:
  - `st_demo.h` (`lamp_cd`);
  - `SunturnProbeDemo.cpp` (the `exposure_ev_night` default);
  - `make_probe_demo.py`;
  - the regenerated `probe_demo.json`, where the diff is exactly those two values.

  The replay record and every replay digest did not change: `probe_demo_replay.txt` is byte-identical, and the
  replay digest stays `a94078ac4b25c0dc`. One line of the garden's `playthrough.txt` changed, its frame digest
  (`ac69463c7858b247` became `2cd0056550d5f487`), because the frame digest includes light values; it was
  regenerated.
- **B.** The prompt row:
  - `stdemo::prompt_layout` (`st_demo.h`) sizes the panel to its words, from 800 to 1240 px. A row that cannot
    fit wraps, and the panel grows upward; its bottom stays at y 906, above the help panel.
  - `SunturnProbeDemo.cpp` draws through it.
  - Test `prompt_row_fits` uses the real texts of `probe_demo.json`:
    - the round-8 row is 81 characters, and 866 px plus padding fits;
    - every combination of three prompts fits on the canvas;
    - one prompt keeps the old 800 × 60 panel at (560, 846);
    - long prompts wrap.
- **C.** Nothing else of the garden changed. Its 30 unit tests (`prompt_row_fits` included) pass. The
  play-through matches except for that frame-digest line. The replay record and its 7 round-trip tests pass
  unchanged (gate below).

## 4. Gates (the last lines, as printed)

**Rerun 2026-11-28 after the verifier's two open items** (private build directories, `nice`, JOBS=2):

- `nice -n 5 make -C native JOBS=2 BUILD=/tmp/sunturn-feel/core test`: "lint: 77 files, 0 findings";
  "[gcc20] 297 tests, 0 failed" and the same 297 in gcc17, clang20, clang17, asan, libcxx; **"all 6
  configurations passed: gcc17 gcc20 clang17 clang20 asan libcxx"** (one new test).
- `nice -n 10 make -C native/demo JOBS=2 BUILD=/tmp/sunturn-feel/demo test`: "lint: 9 files, 0 findings"; per
  configuration "PASS: 30 tests, 525 checks", "replay PASS: 7 tests, 275 checks", "rumble page: 14 tests, 18800
  checks", "feel lab PASS: 20 tests, 255 checks, 0 failures", "play-through: ... identical to playthrough.txt",
  "replay record: identical to Content/Sunturn/Data/probe_demo_replay.txt", "feel play-through ... identical",
  "feel record: identical ..., replays byte for byte", "--trace feel: ... byte-equal body traces",
  "probe_feel.json: identical to what feel_tool writes"; **"demo: all configurations passed (gcc17 gcc20 clang17
  clang20 asan)"**. The garden's `playthrough.txt` and `probe_demo_replay.txt` were not regenerated and `cmp`
  equal to their state before this round.
- Regenerated with `make -C native/demo feel_playthrough probe_feel feel_previews`: `feel_playthrough_A.txt`
  (section 13 on: the frame that holds the respawn no longer walks on with the held stick, so later times move by
  up to 0.04 s; 6132 steps, 129 events; end digest `e06ff4bfe487ebf8`), its record, `probe_feel.json` (the zone 2
  label), the four diagrams (route.png viewed). The round A brief's step count, event count and mark / end digests
  were updated from the new record.
- `bash native/mock_compile.sh`: **FAILED this time, not in this team's files**: "uht_lint: 1 error(s), 11
  warning(s)" — `[ascii] SunturnProbeKf1.cpp:515: non-ASCII byte` — and compile failures in
  `SunturnProbeKf1.cpp`, `SunturnScenery.cpp`, `SunturnSkelTest.cpp`, `SunturnSkyRig.cpp` and
  `SunturnDirector.cpp:397` (`TArray<FString>{ CaptureName }`, inside the SkelTest experiment's block). All of
  them came with commit 2b52c1e / 19dccc9 (00:23, other teams' work in progress: KF1, sky, the skeleton test).
  The feel lab's shell files (`SunturnProbeDemo.cpp`, `SunturnPlayerController.cpp`) PASS in all eight modes;
  this round changed no shell file. I may not edit those files; their owners must.
- `bash native/mock_compile.sh --selftest`: **"selftest: 27 / 27 injected errors caught"**.
- `/opt/sunturn/venv/bin/python pipeline/tests/test_setup.py`: **"Ran 70 tests in 14.805s" / "OK"**.

The earlier run (2026-11-27), as printed then:


- `nice -n 5 make -C /home/user/myfirst2dgame/native JOBS=2 test`, in the shared build:
  - "lint self-test: 59/59 passed"
  - "lint: 77 files, 0 findings"
  - "[headers] 40 core headers compile on their own"
  - "[libcxx] 296 tests, 0 failed", "[asan] 296 tests, 0 failed", with the same count in gcc17, gcc20, clang17
    and clang20
  - **"all 6 configurations passed: gcc17 gcc20 clang17 clang20 asan libcxx"**
- `nice -n 10 make -C /home/user/myfirst2dgame/native/demo test JOBS=2`:
  - "lint: 9 files, 0 findings"
  - per configuration:
    - "PASS: 30 tests, 525 checks, 0 failures" (the garden);
    - "replay PASS: 7 tests, 275 checks, 0 failures";
    - "rumble page: 14 tests, 18800 checks, 0 failed";
    - "feel lab PASS: 20 tests, 216 checks, 0 failures";
    - "play-through: all four guide items, identical to playthrough.txt";
    - "replay record: identical to Content/Sunturn/Data/probe_demo_replay.txt";
    - "feel record: identical to Content/Sunturn/Data/feel_playthrough_A_replay.txt, replays byte for byte";
    - "--trace feel: the play-through twice and its record replayed give byte-equal body traces";
  - **"demo: all configurations passed (gcc17 gcc20 clang17 clang20 asan)"**
  - The first run failed on one line of the garden's `playthrough.txt`: its *frame* digest includes light values,
    and `lamp_cd` changed. Its *replay* digest `a94078ac4b25c0dc` did not change, and the regenerated
    `probe_demo_replay.txt` was byte-identical (`cmp`). I regenerated `playthrough.txt` (that one line) and ran
    the gate again: it passed.
- `bash /home/user/myfirst2dgame/native/mock_compile.sh`:
  - "uht_lint: 0 error(s), 11 warning(s)" (the same 11 as before this round);
  - **"mock_compile: all passed"**.
- `bash /home/user/myfirst2dgame/native/mock_compile.sh --selftest`: **"selftest: 27 / 27 injected errors caught"**
- `/opt/sunturn/venv/bin/python /home/user/myfirst2dgame/pipeline/tests/test_setup.py`: **"Ran 70 tests in
  16.541s" / "OK"**

## 5. For the designer

- **ACTION 2.3 is over-determined.** Its gravities and launch speeds were computed without the apex hang
  (× 0.65 while |vy| < 0.8), so they contradict its own outcomes once the hang exists.
  - Built: rise gravity 14.34 (not 12.49), running launch speed 5.25 (not 4.87), standing 3.81 (not 3.53).
  - The stop "30 m/s²" cannot give both 14 steps and a 0.10 m skid. The build uses a curve,
    speed' = 0.798 · speed − 0.032.
  - "Hands within 0.30 m below a lip" with a 1.70 m box would mantle every 1.2 m wall from standing; the build
    measures at the feet.
  - The release cut "g_cut 33.9 → 0.35 m" holds only for one unstated launch speed.

  **The reading built:**
  - the outcomes of the director's decision 1 are the spec; every gravity and speed is derived from them at load;
  - the minimum jump applies to every jump, standing or running, so there are two cut gravities (25.6 standing,
    81.5 running), lerped by take-off speed;
  - a running tap therefore stops hard: about 6 steps of strong deceleration after step 6. Please confirm that
    this is the feel wanted.

  Suggested text for ACTION 2.3: state the jump as an apex and its step, with the hang included; the stop as
  "14 steps, 0.10 m skid"; the mantle "at the feet"; the minimum jump "0.35 m for every jump released by step 6".
- **The length choice and fall weight.** "Same fall weight rule" is built as the same ratio of fall gravity to
  rise gravity. A 2.25 m jump therefore falls 24 % heavier and a 2.8 m jump 17 % lighter. If the owner picks 3 or
  5, a later round may want to separate air time from fall weight.
- **The gap gate (brief, phase A).** "No more than two falls into the 2.4 m gap" counts any landing on the lower
  path from the lips. The lab now also counts falls whose airborne stretch began with a jump (missed jumps). The
  scripted walk-off in section 5 is one fall and zero missed jumps. Which count is the gate?
- **"Within 10 s without instructions."** The lab measures from the first input (`first input to first jump`),
  not from the load. Please confirm.
- **The brief's question "Bu üç ayardan (1, 2, 3) hangisi daha iyi?"** became two questions in the round A brief:
  "Bu iki ayardan (1, 2) hangisi daha iyi?" and "Bu üç ayardan (3, 4, 5) hangisi daha iyi?".
- **"Capsules":** the body is a box (A1.1), and the brief's diagram is phase B's. Please change the brief's
  wording to "body boxes" when phase B is briefed.
- **The void-cut set-back** (0.75 m from every brink) is a [lab] number (`foothold_setback` 0.30 plus the box
  width). **Added beyond the reviewer's fix, please confirm:** after a respawn the stick held through the cut is
  ignored until it is let go (the reading of "she must not walk straight back in"). Without it she walks back in
  after about 0.5 s. A player who keeps the stick pushed through the 0.25 s cut stands still until they let go;
  many games do this, some do not.
- **"Brink" as built:** an end of the safe ground with nothing to stand on beyond it at the same height, or the
  edge of a void volume standing on the floor. Unsafe ground beside safe ground is not a brink (she may stand
  there; it only is no foothold), nor is a wall taller than a step.

## 6. The edits the core team must make (brief: "files you may not touch")

- `st_frame.h`:
  - A `RumbleView { float low, high; }` per frame, or move the shell's `FSunturnRumbleState` into the core,
    before phase B. Today `FeedbackKind` has only Rumble / RumbleLow / RumbleHigh with a duration.
  - A `BreathView` for phase C.
- `st_player.h`: the clip contract for the body's phases (`BodyPhase`, `LandingClass`, `PoseKind`). It already
  names `st::BodyInput`, `hold_body` and the `Landed` event; nothing in it changes for phase A.
- `st_rail.h`: the withdrawn player contract, for phase D (no change for A).
- **Phase B adds to `feel.json`** (this phase does not):
  - `rumble.pulse_floor_low_ms`, `pulse_floor_high_ms` and `level_floor`, filled from round 0's answers (delivered
    ms);
  - the rumble mixer that reads them.
- `native/lint_core.py` (core team): if TECH_SPEC 4.1's "double only inside the JSON number parser" is to be
  enforced in Shell/Demo, the lint needs the rule. Today the core itself uses `double` for formatting.

## 7. Unverified in the real engine (nothing Unreal-side has run)

- The MSVC build of the changed portable files:
  - the new `st_feel` combination parser;
  - the `st_body` cut gravity and foothold;
  - the `inline` layout in `st_demo.h`;
  - the float conversions in `StickShaper`, `FeelLab::update` and `RumblePage`.
- Whether MSVC's float arithmetic gives the pinned bit patterns of `feel_derived_constants_pinned_as_bits`. The
  test runs only natively; a session recorded on the PC after an F5 retune replays here within 2 mm either way.
- `EKeys::Four` / `Five` at run time.
- That `QuitThroughEngine` and `EndPlay` both run before the process ends, and that `SaveStringToFile` finishes
  in time.
- The stick shaper on a real pad (deflection ranges, the blowback a real stick produces).
- The rumble page's numbered labels and envelope lines at 20 / 15 px in `ui.ttf` (the `·` and `→` glyphs).
- The prompt panel's width estimate (0.52 em) against the real font. The engine measured 0.45 em for the round-8
  row.
- The garden at EV 0.8 / 4 cd: the helper's own measurement, now the default.
- Everything in the two PC briefs: the force-feedback branch, the motors, the stop at quit, the owner's feel.

## 8. Files changed this round

- **Core** (feel lab files):
  - `Sunturn/Source/Sunturn/Core/st_feel.h`, `st_feel.cpp`: `max_floor_slope_tan`, `foothold_setback`, preset
    groups and "a+b" combinations.
  - `st_body.h`, `st_body.cpp`: `g_cut_run`, `jump_cut_gravity`, `BodyMotion::cut_gravity`, the foothold
    set-back, no `pow` / `tan`; 2026-11-28: brinks from voids, unsafe ground and walls (`extend_flat`,
    `cut_by_voids`, `wall_rises_at`), `seed_stretch`, `BodyMotion::move_latched`.
- **Data:**
  - `Sunturn/Content/Sunturn/Data/feel.json`;
  - `probe_feel.json`, regenerated;
  - `feel_playthrough_A_replay.txt`, regenerated;
  - `probe_demo.json`, regenerated (item A only).
- **Shell/Demo:**
  - `st_feel_lab.h/.cpp`: the choices, the measures, the overlay line, float conversions;
  - `st_rumble_page.h/.cpp`: numbered patterns, the numbers-only shape line, the log name with its shape;
  - `st_demo.h`: `lamp_cd` 4, `prompt_layout`.
- **Shell:**
  - `SunturnPlayerController.cpp`: keys 4 and 5;
  - `SunturnFrame.h`: comment;
  - `SunturnDirector.cpp`: flush in `QuitThroughEngine`;
  - `SunturnProbeDemo.cpp`: start choices, log line, EV default, the prompt row.
- **Facts:** `docs/ue_api_facts.json`, `docs/UE_API_FACTS.md` (`EKeys::Four` / `Five`).
- **Tests and tools:**
  - `native/tests/test_body.cpp`: running tap, foothold set-back; 2026-11-28 `body_A14_2_foothold_set_back_from_every_brink`;
  - `native/tests/test_feel.cpp`: blind choices, bit pins;
  - `native/demo/test_feel_lab.cpp`: choices, ten-second session, no teaching text, missed-jump measure;
  - `native/demo/test_rumble_page.cpp`;
  - `native/demo/test_demo.cpp`: `prompt_row_fits`;
  - `native/demo/feel_script.cpp`: the running tap, section 15;
  - `native/demo/feel_tool.cpp`: texts, `dump-arcs`;
  - `native/demo/draw_feel.py`;
  - `native/demo/make_probe_demo.py`;
  - `native/demo/feel_playthrough_A.txt`;
  - `native/demo/playthrough.txt`: the frame-digest line only;
  - `native/demo/README.md`.
- **Pictures:** `previews/feel_lab/*.png`, redrawn; `boxes.png` removed.
- **Text:**
  - `Sunturn/Hisset.bat` (ASCII, CRLF kept; 2026-11-28 "vurus" / "striking" removed);
  - `docs/KURULUM.md` section 13;
  - `docs/SHELL_PROBE_STATUS.md` sections 9 and 10;
  - `docs/handoff/briefs/feel_lab_pc_round0.md`, `feel_lab_pc_roundA.md`.
- No git command that changes state was run.
