# PC round brief, feel lab pass J-1: the new jump and run, then the friends' zip again

For the helper session on the owner's PC (Windows 11, UE 5.8.4, MSVC 14.44). Written 2026-11-28 by the J-1 agent.
Background (read only when a step needs it): `docs/handoff/reports/feel_lab__J1_final.md` (what changed and why),
`docs/handoff/briefs/feel_lab_pc_roundB.md` (the same runs with the old digests),
`docs/handoff/pc_runs/2026-11-28/m0f2/REPORT.md` (round M0-F2: how the friends' zip was made).

**Sahip için (Türkçe, önce bunu okuyun):**
1. Bu turda zıplama ve koşu yenilendi: daha hızlı koşu (4.8 m/s), daha çabuk ve daha yüksek zıplama (1.10 m), durarak
   zıplama artık 0.90 m, havada yön değiştirmek kolay. Sırıkla yükselme aynı kaldı.
2. Yardımcı önce oyunu derleyip kayıtları yeniden oynatacak, sonra `Hisset.bat` ile kısa bir deneme yapacak ve
   arkadaşlar için zip'i yeniden hazırlayacak.
3. Sizden istenen tek şey: yeni zip hazır olunca bir kez zıplayıp koşun ve "zıplamalar şimdi nasıl?" sorusuna bir cümle yazın.

**Nothing below has run in the engine.** The changes are numbers (`feel.json`, `Core/st_feel.h`), re-derived tests,
two re-authored scripts and their records, comments, and the stub generator of the Linux gate. The only shell file
touched is a comment (`Shell/SunturnPlayerController.cpp`). Linux: the core in six configurations and the lab in five
pass; the gate's table is in the report, section 7.

## 1. What is new

| File | |
|---|---|
| `Content/Sunturn/Data/feel.json`, `Core/st_feel.h` | the body's numbers (run 4.8, apex 1.10 at step 33, standing 0.90, tap 0.40, fall 51.2, terminal 15, air 0.85, hard 12.7, light recovery 2, ...), the presets 1-5, `strike.hitch_vy` 2.8, three landing-rumble speeds |
| `Content/Sunturn/Data/feel_playthrough_A_replay.txt`, `feel_playthrough_B_replay.txt` | regenerated: every digest is new (section 3) |
| `Shell/Demo/st_feel_lab.h/.cpp` | the F1 overlay's choice names and comments only |
| `Shell/SunturnPlayerController.cpp` | a comment only |
| `native/**`, `docs/design/ACTION.md`, `previews/feel_lab/**` | Linux side only |

A record written before this pull still parses, but it will not replay against the new numbers: that is expected.

## 2. Pull and build
Close the editor. Pull. `Sunturn\Derle.bat`. Expected: **0 errors, 0 warnings**. Report every error and warning (text,
file, line); fix a compile error only with the smallest change and report it as a diff. Do not change a number, a rule
or a test to make something pass.

## 3. The replays (digest check at every mark)
Run each from the project folder, as in round B:

```
(a) UnrealEditor.exe Sunturn.uproject -game -windowed -ResX=1920 -ResY=1080 -unattended -log
      -SunturnProbeFile=probe_feel -SunturnDemoReplay=feel_playthrough_A_replay.txt   (a format-1 record: the new layer stays off)
(b) the same with -SunturnDemoReplayKeys
(c) UnrealEditor.exe Sunturn.uproject -game -windowed -ResX=1920 -ResY=1080 -unattended -log
      -SunturnProbeFile=probe_feel -SunturnDemoReplay=feel_playthrough_B_replay.txt
(d) the same with -SunturnDemoReplayKeys
```

Expected in `Saved/Logs/Sunturn.log`:
- A: `loaded ... 5174 steps, 17 marks, 130 events, 5 retunes`; ends `digest 3331b91321eefe32 expected 3331b91321eefe32 RESULT OK`.
  Marks: `sec0_start 25e7657dcca02de1`, `sec1_run_stop_turn 658036ee492621e1`, `sec2_jumps 6b66b6d218d6b69f`,
  `sec3_wall_steps 741a8865a76014aa`, `sec4_ledge_mantle 462490e6b8e875a1`, `sec5_gap_fall fdc6addbdfba6e0a`,
  `sec6_ceiling b81072a730f6e508`, `sec7_second_pass cb12e6107dad6bc8`, `sec8_gap_jump b06e7077ffcd90d8`,
  `sec9_drop_roll d503fc485b8779e5`, `sec10_mantle_cancel 8f324ba4e5af95a7`, `sec11_drop_hard c2504e78d58a75cf`,
  `sec12_void_cut ad02e6b98cd0350e`, `sec13_coyote 846cee405ec33cc3`, `sec14_buffer 167cf1159f47ce01`,
  `sec15_choices 423f29a0e84a9207`, `sec16_end 5b371c9aee0b7e19`.
- B: `loaded ... 4122 steps, 19 marks, 60 events, 0 retunes`; ends `events 95/95 matched, digest 97e4a100e475865a
  expected 97e4a100e475865a RESULT OK`. Marks: `b0_start cb00bc080ce596a1`, `b1_copy 052c0a19ab7cf5c1`,
  `b2_bounce_give 768a29478bc26c56`, `b3_take_younger 2b6e59e842efc834`, `b4_iron 7cfdfe9bd49e45d3`,
  `b5_check_swing cc3063b29ced111b`, `b6_give 3621f0d1854069da`, `b7_bell 494005b105af1d55`,
  `b8_overwrite 3280266e7b7044d7`, `b9_perfect_refused c0d53c91f2234bb6`, `b10_put_out 50f471d3bdc609ef`,
  `b11_cap deae18167a928c42`, `b12_dry_tock e4e66cea7be866ac`, `b13_high_bell d0764e3fcb3cada0`,
  `b14_staircase 61bf7dd12864a1f5`, `b15_sign b49f031f8f019af9`, `b16_seek 3383104adb3f1a77`,
  `b17_whiff 67498a26b3b307fe`, `b18_end 343393b6fd6ad32f`.
- A build that prints the old ends (`e06ff4bfe487ebf8`, `cbc7a8223cfa5e66`) has not taken this pull.
- Runs (b) and (d) must log **no** `replay keys:` warning; if they do, report the first eight lines as they are.
- If a mark is MISMATCHED: report the first bad mark and the `replay event MISMATCH` lines around it; fix nothing.
- **The garden's keys regression:** `-SunturnDemo -SunturnDemoReplay=probe_demo_replay.txt -SunturnDemoReplayKeys`
  -> `replay: RESULT OK` (that record did not change).

## 4. `Hisset.bat`: three things by hand
1. `Sunturn\Hisset.bat A` (zone 1): **one jump from a standstill** at the start (it should rise about half her
   height, 0.90 m), then **one running jump over the first gap** (the 2.4 m gap after the 1.2 m ledge: run up the
   garden steps, jump to the ledge, then jump the gap at a run). Say whether she cleared it and where she landed.
2. `Sunturn\Hisset.bat` (zone 2): **one strike** at post 1 (J or pad X): the pole takes the flame.
3. Quit with Esc. Copy from the session record the lines of those three moments (`took_off`, `landed`, the strike
   event) into the report.

**Two stills** (1920x1080 JPEG q90, into `docs/handoff/pc_runs/<date>/feel_lab_roundJ/`): the replay pictures of run
(a)'s `08` (`sec8_gap_jump`) and run (c)'s `13` (`b13_high_bell`), from `replay_<nn>_<mark>.png`. For each: is she
visible and does the jump read at the 21 m camera (yes / hard / no, and why)?

## 5. The friends' zip again, exactly as round M0-F2 did it
Follow `docs/handoff/pc_runs/2026-11-28/m0f2/REPORT.md`, steps 3 to 7:
1. Move `Content/Sunturn/Gen/Meshes` and the 11 `mus_*.uasset` out of Content (count the files on both sides).
2. `Paketle.bat arkadas` -> BASARILI, 0 errors, 0 warnings (report the times).
3. Move them back (count again; Content is as before).
4. **The proof table** from the container listings (`UnrealPak.exe "<...>\Paks\<container>" -List` over
   `Sunturn-Windows.utoc`, `Sunturn-Windows.pak`, `global.utoc`): `mus_` 0, `/Game/Characters` and `Characters/` 0,
   `Mannequin` 0, `T_UE_Logo` 0, `Gen/Exp` 0, `Gen/Meshes` 0, `Plugins/NNE` 0, `onnxruntime*` / `DirectML*` files 0.
5. **Smoke test:** extract into a fresh folder, start with no arguments: the lab opens; Space jumps, J strikes; Esc
   quits. Check `OKU_BENI.txt` and `THIRD_PARTY.txt` as M0-F2 did.
6. Report **the new zip's full path and its size** (MB and bytes).
7. **Rename every older zip** in `Saved\Builds\` to `GONDERME_<its old name>` (the 498f270 zip included), so only the
   new one can be sent.

## 6. The report
`docs/handoff/pc_runs/<date>/feel_lab_roundJ/REPORT.md`: **three Turkish lines for the owner first** (the zip to send
with its full path and size; whether the build and the replays were clean; what the owner should try), then the build
card, the replay results (a)-(d) and the garden's, the `Hisset.bat` lines, the two stills with their one-line
verdicts, the zip steps with the proof table, and every deviation from this brief.
