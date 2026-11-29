# Feel lab pass M — progress (stage M-1, the rules)

Read first by whoever continues. Brief: docs/handoff/briefs/feel_lab_passM_breath.md. Stage M-1 only.

## Steps
- [x] 0. Read brief, ACTION §2.3/§2.5/A1-A4/A7/A8/§6.1/§6.3, feel_lab.md Phase C.
- [x] 1. Read the lab code (st_feel_lab, st_body, st_strike, feel_tool, Makefiles).
- [~] 2. Core/st_breath.{h,cpp} written (compiles). Vault in st_strike (StrikePhase::Vault, strike_filter_input,
      vault events, feedback rows) written. feel.json/st_feel: vault_* and breath_* strike fields appended.
      step_strike no longer resets hitched on grounded steps (breath ends it). native/tests/test_breath.cpp written: 21 tests green (gcc20).
      test_strike determinism pin updated (digest only; trace same; reason in the comment). NEXT: wire into st_feel_lab (filter before step_body/hold_body, step_breath after step_strike, ctx.links,
      exhale rumble, E ends breath, digest), demo Makefile core list += st_breath.cpp.
- [x] 2b. Lab wired (st_feel_lab: filter, step_breath, ctx.links, exhale rumble, E ends breath, digests fold breath
      only when not at rest, F1 line, ribbon stand-in glows kind Ribbon, measures, lab_breath_event_text). Demo
      Makefile core list += st_breath.cpp.
- [~] 3. Vault gap in the strip: blocks appended (terrace 81-85 top 0.14, lower landing 88-88.6 top -0.21, upper
      88.6-90.4 top 0.14), Strip::vault_* fields; probe_feel.json regenerated. (First put at 75-79: moved record A,
      whose jump-length run reaches x 79.5; moved east.) Checked: A and goal records change only the feel hash line;
      B text changes only rumble levels (link bonus) + exhale + pass M measures; B marks move from b3.
      Vault gap moved east: terrace 81-85, lower 88-88.6, upper 88.6-90.4. Rule fix: a vault whose plant/pivot runs
      off a lip launches at once (no drop into the gap; without it a deep pit gave 5 m clears). Clears measured
      (test vault_2_5_clears...): 3.32 / 3.71 m lip to lip at 4.8 m/s; 3.86 / 4.29 at 5.7; written into ACTION 2.5.
- [x] 3b. Iron added beyond the posts (x 76.8-80.8: bollard_5, sign_3, bollard_6, lane_bell, sign_4), appended.
- [~] 5. Showpiece: PlaythroughB::play_breath + feel_tool play-breath written; returns 0: beginner 1 link, vault ->
      post_2 bar -> crown, long line 16 links (answers 4/8/12/16), gap ordinary->lower, perfect->upper.
      Vault gap finally at the strip's EAST END (east wall moved 93 -> 103; terrace 93.5-97.5, lower 100.5-101.1,
      upper 101.1-103; camera_x_hi 87 -> 97; zone3_x1 103): the 81-90 placement broke pass L's figure tests, which
      run on the 38 m flat floor 54.4-92.4. set_run_cap_bonus now a held floor under the breath's bonus.
      Makefile: play-breath in feel_playthrough and in the test (compare, replay, trace x2 per hit-stop, figure-
      measures with final digest 8425b391d40eb753). test_feel_b zone counts split zone 2 / beyond (pass M iron).
      Key legend: "koşarken S+J" / "S+J while running". Records regenerated. gcc20 demo config GREEN.
- [x] 6. make -C native test JOBS=3 green (6 configs, 397 tests); make -C native/demo test JOBS=3 green (all 5
      configs); bash native/mock_compile.sh green. Report written: docs/handoff/reports/feel_lab__M1_rules.md.
      STAGE M-1 DONE. Stage M-2 (another person) starts from the report's "stand-ins" section.
- [ ] 4. Records re-made; digests.
- [ ] 5. Showpiece record play-breath.
- [ ] 6. Report feel_lab__M1_rules.md; all tests green; mock_compile.

## Notes
- ACTION A7.6 says "at most 4.5 m/s"; §2.3 (pass J run 4.8) says +0.9 → 5.7 m/s. Growth +0.9 on top of present cap.

# Stage M-2 — the spectacle (animator), round 1
- [~] 0. Started 2026-11-29. Read brief + M1 report. Next: read the draw path (st_lab_figure, draw_street.py, feel_tool).
- [x] 0b. Plan: Shell/Demo/st_breath_show.{h,cpp} (BreathShow: ribbon motes with their hour, sparks, answers, exhale
      swell, heat, vault bend, camera dolly/apex); FeelLab::set_breath_style(Off|On) + set_breath_camera; figure gets
      FigureFrame heat/vault/exhale (all 0 under Off = pass L's body exactly); feel_tool dump-breath; draw_breath.py
      (jury strips over the dusk backdrop, same crop both styles: the camera's breath moves are NOT in the strips).
      Notes (A7.8 audio) deferred to after the strips in round 1.
- [x] 1. Written: st_breath_show.{h,cpp}; FeelLab set_breath_style/set_breath_camera, show stepped at the end of step(),
      world_view (motes, sparks, pigeons, answer swings, lamp swell), camera dolly/apex; figure FigureFrame heat/vault/
      exhale (lean, stride, arm swing, cloth gust, pole trailing, vault branch strike_phase 4 + pole_plant to the vault
      point + lift, bend drawn as two halves, exhale poses, long exhale's wheel). feel_tool replay/figure-measures
      --breath-style off|on. gcc20 feel_tool builds. All four records replay to M-1 digests under BOTH styles.
- [~] 2. Jury strips rendering: draw_breath.py /tmp/mv_m1 (Q=on, P=off)
- [x] 2. Jury strips made: /tmp/mv_m1/{Q1..Q4 (On), P1..P4 (Off)} by native/demo/draw_breath.py (crops: S1 52-212, S2 268-556,
      S3 1196-1580, S4 1716-1996 steps, every 8th). All 8 opened. Replay digests unchanged both styles (8425b391d40eb753 etc.).
      figure-measures on showpiece: planted-foot slide 0.00000 both styles; pops 85 (off) -> 99 (on).
- [~] 3. make -C native test / native/demo test running. Not done round 1: notes (A7.8 audio), clips to previews/, measures file.
- [x] 3. make -C native test JOBS=3 green (6 configs); make -C native/demo test JOBS=3 green (5 configs, lint 0 after
      include/unused fixes); mock_compile run. ROUND 1 handed to the jury: /tmp/mv_m1.
      NEXT (round 2 / remaining): notes A7.8 (synth), clips previews/feel_lab/breath/, measures file, lamp swell visible
      in S4 (her chain's lamps are off the S4 crop), vault plant/pivot silhouettes stronger, pops 85->99.

# Stage M-2, round 2 (jury round 1 scored On 7/7, 7/7, 7/6: not 8)
Jury (all three): S1 has no hook (trail barely there); end of chain fades instead of paying off (want a burst/flash
at the landing, lamps answering); S4's long walk-out drags; embers too faint; growth per link should read (brighter/
thicker per link). Hand-over this round: /tmp/mv_m2, P = On, Q = Off (labels swapped vs round 1 on purpose).
- [~] R2.0 Started. Reading st_breath_show + draw_breath.py.
- [x] R2.1 Written (visual only): st_breath_show ribbon brighter/thicker per link (glow_links_), head flare + spark spit
      on each Link, exhale payoff (flash pool on the stone exhale_glow(), light wave down the hanging ribbon, burst
      from the tip at >=3 links), embers bigger/brighter, glow on stone 0.5 s; show_max_sparks 96; lab_max_glows 256;
      st_feel_lab draws exhale_glow. draw_breath.py: S1 92-260 (idle cut), S4 1716-1900 (walk-out cut).
- [~] R2.2 Build feel_tool gcc20, replay digests both styles, render /tmp/mv_m2 (P=On, Q=Off).
- [~] R2.3 Tuned (ribbon no longer a blob). Strips rendered to scratchpad r2; tests running (logs /tmp/claude-0/.../scratchpad/t_*.log).
- [x] R2.4 /tmp/mv_m2 written (P=On, Q=Off; S1 116-260, S2 268-556, S3 1196-1580, S4 1716-1900, every 8th step); all 8 opened. Replays of A/B/goal/breath OK under --breath-style off and on (byte for byte).
- [x] R2.5 make -C native test JOBS=3 green; make -C native/demo test JOBS=3 green (after the round-2 code). figure-measures
      showpiece: planted-foot slide 0.00000 m under both styles; final digest 8425b391d40eb753 both. ROUND 2 handed over: /tmp/mv_m2.
      Weak still: S1 (one link) differs from Off only by a short ribbon + a few sparks; the curled hanging ribbon in S4
      reads as a bright knot; lamp swell of her chain is still off the S4 crop; notes (A7.8), clips, measures file not done.
