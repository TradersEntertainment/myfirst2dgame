# PC round brief, feel lab pass J-2: the first gap, the mannequin that moves, "light them all"; the friends' zip again

For the helper session on the owner's PC (Windows 11, UE 5.8.4, MSVC 14.44). Written 2026-11-28 by the J-2 agent.
Background (read only when a step needs it): `docs/handoff/reports/feel_lab__J2_final.md` (what changed and why),
`docs/handoff/briefs/feel_lab_pc_roundJ.md` (round J: the same steps with J-1's digests),
`docs/handoff/pc_runs/2026-11-28/m0f2/REPORT.md` (round M0-F2: how the friends' zip is made).
If round J has not run yet, run this brief instead of it: it covers everything J's did, with the new digests.

**Sahip için (Türkçe, önce bunu okuyun):**
1. Bu turda üç şey değişti: ilk boşluk daha dar (1.9 m, rahat geçilir), manken artık pozdan poza atlamıyor (pozlar akıyor,
   zıplarken basılıyor, inişte çöküyor, toz kalkıyor), ve 2. bölgede bir hedef var: altı lambanın hepsini yakmak.
2. Yardımcı önce oyunu derleyip kayıtları yeniden oynatacak, ekranın iki resmini çekecek, sonra arkadaşlar için zip'i
   yeniden hazırlayacak.
3. Sizden istenen: yeni zip hazır olunca bir tur oynayın ("Lambalar 2 / 6" satırını görün, altısını yakmayı deneyin) ve
   tek cümle yazın: "manken şimdi canlı mı, lambaları yakmak eğlenceli mi?"

**Nothing below has run in the engine.** Changes: the lab's portable code (`Shell/Demo/st_feel_lab.h/.cpp`: the strip,
the motion layer, the goal), three records, and two places in `Shell/SunturnProbeDemo.cpp` (listed in section 1). Linux:
the lab in five configurations, the mock compile and the whole gate are green (the report, sections 5 and 7).

## 1. What is new

| File | |
|---|---|
| `Shell/Demo/st_feel_lab.h/.cpp` | zone 1's west half 3 m further west, two gaps (1.9 m, 2.3 m); the motion layer (blends, squash, lean, yaw, dust, the phase A landing nudge); the goal (count, clock, end, E again, hint, dusk, bells); the record's `round` line |
| `Shell/SunturnProbeDemo.cpp` (**unverified**) | `DrawFeelLab`: the sky evaluated at `FeelLab.goal_sky_hour(Hour)`; `BuildFeelLabUi`: the goal lines under the title (48, 112) and the hint above its lamp |
| `Content/Sunturn/Data/probe_feel.json` | regenerated (the new zone 1 collision, `lab.strip.reach`) |
| `Content/Sunturn/Data/feel_playthrough_A_replay.txt`, `_B_replay.txt` | regenerated (section 3) |
| `Content/Sunturn/Data/feel_playthrough_goal_replay.txt` | new: the goal played to its end and E again |
| `native/**`, `docs/**`, `previews/feel_lab/**` | Linux side only |

A record written before this pull on zone 1 will not replay (the strip moved); records made only in zone 2 replay
except for their digests (the floor's segment index moved): both expected.

## 2. Pull and build
Close the editor. Pull. `Sunturn\Derle.bat`. Expected: **0 errors, 0 warnings**. Report every error and warning (text,
file, line); fix a compile error only with the smallest change and report it as a diff. Do not change a number, a rule
or a test to make something pass. The two new blocks in `SunturnProbeDemo.cpp` are the likeliest place for an error.

## 3. The replays (digest check at every mark)
From the project folder, as in round B:

```
(a) UnrealEditor.exe Sunturn.uproject -game -windowed -ResX=1920 -ResY=1080 -unattended -log
      -SunturnProbeFile=probe_feel -SunturnDemoReplay=feel_playthrough_A_replay.txt
(b) the same with -SunturnDemoReplayKeys
(c) ... -SunturnProbeFile=probe_feel -SunturnDemoReplay=feel_playthrough_B_replay.txt
(d) the same with -SunturnDemoReplayKeys
(e) ... -SunturnProbeFile=probe_feel -SunturnDemoReplay=feel_playthrough_goal_replay.txt
(f) the same with -SunturnDemoReplayKeys
```

Expected in `Saved/Logs/Sunturn.log`:
- A: `loaded ... 5564 steps, 17 marks, 137 events, 5 retunes`; ends `digest 687493cdf1204f21 expected 687493cdf1204f21
  RESULT OK`. Marks: `sec0_start 142f6fa12bddb7ad`, `sec1_run_stop_turn 2c76673f957eecf5`, `sec2_jumps 2e4bb325efcf2ff0`,
  `sec3_wall_steps 8b0e8eabcac67fea`, `sec4_ledge_mantle 0022318ad2531b81`, `sec5_gap_fall 32e808bdfb28999f`,
  `sec6_ceiling 6e93de17bde069b4`, `sec7_second_pass b5fed50119bba471`, `sec8_gap_jump f6d550f0b0481816`,
  `sec9_drop_roll 94b7357e0de02867`, `sec10_mantle_cancel a2fb0a3f458543e9`, `sec11_drop_hard 4a2c1f72bde9af6d`,
  `sec12_void_cut 8aa93ef24ba72fee`, `sec13_coyote 7329ef7654401cb3`, `sec14_buffer 7204d1d939c69ab4`,
  `sec15_choices 76196f762eff9bfc`, `sec16_end e0ea4f6d99b02f6f`.
- B: `loaded ... 4122 steps, 19 marks, 60 events, 0 retunes`; ends `events 95/95 matched, digest e8476e68a6db4556
  expected e8476e68a6db4556 RESULT OK`. Marks: `b0_start 18954420f9e03c3d`, `b1_copy f379f3fb2ab24a2d`,
  `b2_bounce_give d41decc8dcd1ed22`, `b3_take_younger 36462a6aeec6abc8`, `b4_iron aa189b49c0350fb7`,
  `b5_check_swing 989b6fb794299ad7`, `b6_give da77e43dd46794d6`, `b7_bell 3f8aee72bfde4c89`,
  `b8_overwrite a32f113ff2405803`, `b9_perfect_refused 169701b81e7411fa`, `b10_put_out 17a3e927ba9b8483`,
  `b11_cap ec0a58b832cde236`, `b12_dry_tock 5b1d33a884e21a68`, `b13_high_bell 44eb682eb3782cfc`,
  `b14_staircase 797201a307084aa1`, `b15_sign 1a194ae7f1e4655d`, `b16_seek 1202261a62eb66d3`,
  `b17_whiff b013e96a299700a2`, `b18_end f32b49d85979130b`.
- Goal: `loaded ... 2974 steps, 8 marks, 36 events, 0 retunes`; ends `events 50/50 matched` (36 body, 13 strike and
  the round), `digest 34c1bfed92fb8254 expected 34c1bfed92fb8254 RESULT OK`. Marks: `g0_start 18954420f9e03c3d`,
  `g1_copy f379f3fb2ab24a2d`, `g2_post2 d41decc8dcd1ed22`, `g3_post3 794f2c65677b1be6`, `g4_post6 bebb785982a43d27`,
  `g5_cap_copy c40d107309326301`, `g6_all_lit a3c336a3b7785a40`, `g7_again 5c612f36feb4da5c`.
- A build that prints J-1's ends (`3331b91321eefe32`, `97e4a100e475865a`) or older has not taken this pull.
- Runs (b), (d), (f) must log **no** `replay keys:` warning; if they do, report the first eight lines as they are.
- If a mark is MISMATCHED: report the first bad mark and the `replay event MISMATCH` lines around it; fix nothing.
- **The garden's keys regression:** `-SunturnDemo -SunturnDemoReplay=probe_demo_replay.txt -SunturnDemoReplayKeys`
  -> `replay: RESULT OK` (that record did not change).

## 4. Two stills of the HUD and the end, and `Hisset.bat` by hand
**Stills** (1920x1080 JPEG q90, into `docs/handoff/pc_runs/<date>/feel_lab_roundJ2/`), from run (e)'s
`replay_<nn>_<mark>.png`:
1. `04` (`g4_post6`): the line under the title must read `Lambalar 4 / 6 · Lamps 4 / 6 · 0:05`. Is it readable at a
   glance (yes / hard / no and why), does it cover anything?
2. `07` (`g7_again`): the end, 3 s after the last lamp: the sky at dusk, the lines `Hepsi yandı · 0:20`,
   `En iyi · Best 0:20`, `E: yeniden · E: again` in cream. Readable on that sky? Does the scene read as "evening"?

**By hand** (`Sunturn\Hisset.bat`, zone 2): strike post 1, watch her run and jump twice, then quit with Esc. Report in one
line each: does she still look like she snaps between poses (yes / a little / no); do you see dust at take-off and
landing; is the line `Lambalar` there and does its clock start at the strike. Then `Sunturn\Hisset.bat A` (zone 1): one
running jump over the first gap (1.9 m, after the 1.2 m ledge): cleared, and where she landed. Copy the session
record's `took_off` / `landed` lines of those jumps into the report. Do not try to finish the round by hand unless the
owner wants to.

## 5. The friends' zip again, exactly as round M0-F2 did it
Follow `docs/handoff/pc_runs/2026-11-28/m0f2/REPORT.md`, steps 3 to 7 (and keep step 8's state: the two NNE plugins
stay disabled in `Sunturn.uproject`):
1. Move `Content/Sunturn/Gen/Meshes` and the 11 `mus_*.uasset` out of Content (count the files on both sides: M0-F2
   counted 349 and 11).
2. `Paketle.bat arkadas` -> BASARILI, 0 errors, 0 warnings (report the cook, stage and BuildCookRun times).
3. Move them back (count again; Content is as before).
4. **The proof table** from the container listings (`UnrealPak.exe "<...>\Paks\<container>" -List` over
   `Sunturn-Windows.utoc`, `Sunturn-Windows.pak`, `global.utoc`; search `/Game/Characters` also as `Characters/`):
   `mus_` 0, `/Game/Characters` and `Characters/` 0, `Mannequin` 0, `T_UE_Logo` 0, `Gen/Exp` 0, `Gen/Meshes` 0,
   `Plugins/NNE` 0, `onnxruntime*` / `DirectML*` files 0. Check that `feel_playthrough_goal_replay.txt` and
   `probe_feel.json` are in the loose data files.
5. **Smoke test:** extract with Explorer into a fresh folder, start with no arguments: the lab opens in zone 2 with
   `Lambalar 2 / 6 · Lamps 2 / 6` under the title; Space jumps, J strikes (the clock starts); Esc quits. Check
   `OKU_BENI.txt` and `THIRD_PARTY.txt` as M0-F2 did (UTF-8, Turkish letters, `vc_redist.x64.exe`, both dialogs, no
   `[DOĞRULANACAK` / `[TO VERIFY` lines). Delete the test folder afterwards.
6. Report **the new zip's full path and its size** (MB and bytes) and the build id in its name.
7. **Rename every older zip** in `Saved\Builds\` to `GONDERME_<its old name>` (round J's and 498f270 included), so only
   the new one can be sent.

## 6. The report
`docs/handoff/pc_runs/<date>/feel_lab_roundJ2/REPORT.md`: **three Turkish lines for the owner first** (the zip to send
with its full path and size; whether the build and the replays were clean; what the owner should try: one round of
"light them all"), then the build card, the replay results (a)-(f) and the garden's, the two stills with their one-line
verdicts, the by-hand lines, the zip steps with the proof table, and every deviation from this brief.
