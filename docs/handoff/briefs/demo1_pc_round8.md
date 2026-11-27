# PC round 8 brief: the engine plays the maquette's scripted play-through by itself

For the helper session on the owner's PC (Windows 11, UE 5.8.4, MSVC 14.44, RTX 3090). Written 2026-11-27
(night) by the gameplay / tools programmer. Background: `docs/handoff/briefs/demo1_replay.md` (why),
`native/demo/README.md` (the replay record), `native/demo/playthrough.txt` (what the play-through does, step by
step, with its marks), round 6: `docs/handoff/pc_runs/2026-11-27/demo1/REPORT.md`.

Until now nobody has played the light maquette in the engine: unattended runs press no keys, so the path
"key → rules → picture" has never run there. This round makes the engine play the same scripted
play-through that the Linux tests play, unattended, and check itself against it, bit for bit, at ten marks.

Everything Unreal-side below **compiles against the stubs (`bash native/mock_compile.sh`: all passed) and is
otherwise unverified**. The portable parts (`Shell/Demo/*`) are tested natively in five configurations
(gcc/clang, C++17/20, ASan + UBSan).

## 1. What changed

| File | Change |
|---|---|
| `Shell/Demo/st_demo_replay.h/.cpp` | **new**, portable C++ (no Unreal headers): reads a replay record, hands out each update's dt and input, the state digest, the event comparison |
| `Shell/Demo/st_demo.h`, `st_demo_game.cpp`, `st_demo_rules.cpp` | new prompt `RekindleLokum`: at a lit Lokum E says "E — Lokum'un fenerini yeniden yak" when his hour differs from the sky's, and offers nothing when it is the sky's |
| `Shell/SunturnProbe.h`, `SunturnProbeDemo.cpp` | the replay driver (`LoadDemoReplay`, `StartDemoReplay`, `StepDemoReplay`, `FinishDemoReplay`, the log lines); the prompt line shows a small English line under the Turkish one (`texts.prompts_en`) |
| `Shell/SunturnDirector.h/.cpp`, `SunturnDirectorDemo.cpp` | `-SunturnDemoReplay=<file>`, `-SunturnDemoReplayKeys`, `-SunturnDemoReplayDelay=<s>`; still picture + capture at every mark; the quit at the end; Esc quits (`QuitThroughEngine`, the same `QuitGame` call as `-SunturnShotQuit`) |
| `Shell/SunturnPlayerController.h/.cpp` | Esc (`ConsumeEscape`); the replay-keys hook in `PollInput` (`SetReplayKeys`) |
| `Content/Sunturn/Data/probe_demo_replay.txt` | **new**: the record (2339 updates, 10 marks, 71 events) |
| `Content/Sunturn/Data/probe_demo.json` | `rekindle_lokum` prompt, `prompts_en`, help lines with "Esc — çıkış" / "Esc quit". **The `garden` and `glow` numbers are unchanged** |

Engine API: nothing new beyond the facts table. First uses in the shell: `EKeys::Escape` (KNOWN),
`FFileHelper::LoadFileToArray` in `SunturnProbeDemo.cpp` (KNOWN; already used in `SunturnFiles.cpp`).
Everything else (`FPaths::FileExists`, `IFileManager::Copy`, `ExecuteConsoleCommand("shot showui")`,
`QuitGame`, `FParse::Value/Param`, `FString::Contains`) is already used by the shell.

## 2. Pull and build

Close the editor. Pull. `Sunturn\Derle.bat`. Expected: **0 errors, 0 warnings**. `Shell/Demo/st_demo_replay.cpp`
is plain C++ compiled by UBT like the other demo files.

You may fix a shell compile error with the **smallest change** that makes it compile. Report **every** error
and warning you saw (text, file, line) and every change you made (diff). In `Shell/Demo/*` no Unreal header may
be added (TECH_SPEC 4.1: no macros, no exceptions, snake_case). Do not change any number in the record.

## 3. Run (a): the replay with direct input

One line (from the project folder):

```
UnrealEditor.exe Sunturn.uproject -game -windowed -ResX=1920 -ResY=1080 -unattended -log
  -SunturnDemo -SunturnDemoReplay=probe_demo_replay.txt
```

It ends by itself: 10 s for the level to settle (`-SunturnDemoReplayDelay=<s>` changes it; use 25 if the first
picture is still compiling shaders), then one recorded update per rendered frame (2339 updates: about 40 s at
60 fps; a slower frame rate only takes longer, it does not change the result), a still picture of 1.5 s at each
of the five mark moments, then the quit. Total about 70 s.

`Saved/Logs/Sunturn.log` must contain, in this order (`grep "LogSunturn: replay"`; the `replay capture: ...` lines,
one or more after each mark moment, come in between):

```
LogSunturn: replay: probe_demo_replay.txt loaded: 2339 updates, 10 marks, 71 events, start state start
LogSunturn: replay started: 2339 updates, 10 marks (one recorded update per rendered frame, recorded dt)
LogSunturn: replay mark sec0_start digest fc8e3c3ac0a577e1 expected fc8e3c3ac0a577e1 OK (after 0 updates)
LogSunturn: replay mark street0_start digest fc8e3c3ac0a577e1 expected fc8e3c3ac0a577e1 OK (after 0 updates)
LogSunturn: replay mark sec1_kindle_lokum digest fc8e3c3ac0a577e1 expected fc8e3c3ac0a577e1 OK (after 0 updates)
LogSunturn: replay mark street1_lokum_settled digest 21bc6982d28ef58b expected 21bc6982d28ef58b OK (after 486 updates)
LogSunturn: replay mark sec2_turn_the_sky digest 21bc6982d28ef58b expected 21bc6982d28ef58b OK (after 486 updates)
LogSunturn: replay mark street2_sky_at_0700 digest 9b079b1f1b529fd3 expected 9b079b1f1b529fd3 OK (after 957 updates)
LogSunturn: replay mark sec3_carry_the_fire digest 9b079b1f1b529fd3 expected 9b079b1f1b529fd3 OK (after 957 updates)
LogSunturn: replay mark street3_lamp3_keeps_1845 digest 1eb47a5aebed42df expected 1eb47a5aebed42df OK (after 1619 updates)
LogSunturn: replay mark sec4_a_third_hour digest 1eb47a5aebed42df expected 1eb47a5aebed42df OK (after 1619 updates)
LogSunturn: replay mark street4_three_hours digest a94078ac4b25c0dc expected a94078ac4b25c0dc OK (after 2339 updates)
LogSunturn: replay marks: 10 OK, 0 MISMATCH; event mismatches: 0
LogSunturn: replay finished: 2339 updates, 10 marks, events 71/71 matched, digest a94078ac4b25c0dc expected a94078ac4b25c0dc RESULT OK
LogSunturn: replay: 2339 updates in <s> s of real time (<f> per second, the still pictures included)
LogSunturn: replay: RESULT OK
LogSunturn: replay finished (OK): ending the game
```

and between them the usual action lines (`LogSunturn: demo <t>s: kindled ...`, `guide item done`, `sky turn
starts / stops`): their times (printed with one decimal) must match the first column of `native/demo/playthrough.txt`
within 0.1 s (Lokum kindled at 6.55 s, guide 2 at 9.62 s, taper taken at 17.95 s, lamp 3 kindled at 25.48 s, Lokum
rekindled at 33.75 s, guide complete at 34.38 s), because the game runs on the recorded dt, not on the clock.

**Exit code.** The quit is `UKismetSystemLibrary::QuitGame`, which carries no exit code: the process ends with
0 even when the result is FAILED. **The result is the `replay finished: ... RESULT OK|FAILED` line.** (Write down
the exit code you see anyway.)

**Pictures.** At each mark the shell takes a capture through the F9 path (`shot showui`) and copies the engine's
`ScreenShotNNNNN.png` to `Saved/Screenshots/Windows/replay_<nn>_<mark>.png` (log: `replay capture: <path> (from
<ScreenShot file>)`). Marks that fall on the same update share one picture, so there are five different pictures:

| keep as (in `docs/handoff/pc_runs/2026-11-27/replay1/`) | from | must show (HUD on) |
|---|---|---|
| `a_00_start.jpg` | `replay_00_sec0_start.png` | 18:45, as round 6's `d1_start`: Lale at x 6, Lokum unlit beside her. Prompt "E — Lokum'un fenerini yak · Q — Lokum: kal", guide item 1 only |
| `a_03_lokum_settled.jpg` | `replay_03_street1_lokum_settled.png` | 18:45, Lale at cottage 1 (x 4.1), Lokum settled at x 3.03, his glass lit (quiet pool: no motes), guide item 1 ticked. Prompt: **no E prompt** (his hour is the sky's), "E'yi basılı tut — söndür", "Q — Lokum: gel" |
| `a_05_sky_0700.jpg` | `replay_05_street2_sky_at_0700.png` | the sky at 07:00 (morning) while cottage 1 stays at 18:45 inside Lokum's pool (window lit, cat at the bowl, evening flowers open, moon sign), motes; cottage 2 at morning. Prompt "**E — Lokum'un fenerini yeniden yak**", hold "söndür", "Q — Lokum: gel"; guide items 1-2 ticked |
| `a_07_lamp3_1845.jpg` | `replay_07_street3_lamp3_keeps_1845.png` | 07:00, the camera at cottage 3 (Lale x 14.7, lit taper in her hand): cottage 3 lives at 18:45 by its lamp (window lit, cat at the bowl, moon sign) between morning neighbours; guide items 1-3 ticked. Prompt "E — mumu fenere tut", "Q — Lokum: gel" |
| `a_09_three_hours.jpg` | `replay_09_street4_three_hours.png` | 12:00, the camera at cottage 1 (Lale x 4.1): cottage 1 at 07:00 by Lokum (rose glass), the noon street around; the closing line "Ateş, yakıldığı saati unutmaz." (all four ticked). Prompt "E — Lokum'un fenerini yeniden yak", hold "söndür" |

1920x1080 JPEG q90, as in earlier rounds. Also keep the `LogSunturn: replay` and `LogSunturn: demo` lines of
the run as `replay_a_log.txt`. (The captures take only the picture, no F9 report: its on-screen notice would
show in the next picture.)

If a capture line says `replay capture: no new ScreenShot file ...`, the naming guess failed: keep the five
newest `ScreenShot*.png` in time order instead and tell us their numbers (see section 8).

## 4. Run (b): once through the keyboard path

The same command with `-SunturnDemoReplayKeys` added. Now the recorded levels are put
into the player controller's key reading (`PollInput`, where `IsInputKeyDown` results are turned into the
pending input), so everything after the key read is the real path: the pending input, the latch, the turn
mapping (Tab + A/D), `ConsumeInput`, the director, the probe's input mapping. (Injecting OS key events is out of
scope.) The log must say the same as in (a), with the same digests and `RESULT OK`, plus

```
LogSunturn: replay keys: <n> frames waited for the controller to read the levels
```

and **no** `replay keys: update <k> got [...], the record has [...]` warning. Keep only
`b_09_three_hours.jpg` and the log lines (`replay_b_log.txt`); say whether the pictures look like (a)'s.

## 5. If anything says MISMATCH or FAILED

Do **not** "fix" it: do not edit the record, do not regenerate it, do not change the expected values or the
rules. Report:

- the **first** `replay mark ... MISMATCH` line (its mark and update count) and the marks before it (OK?);
- every `replay event MISMATCH at update <u> (expected event #<i>): expected <...>, got <...>` line (they are
  listed in the log with their index; the first is the one that matters), and the `demo <t>s: ...` lines
  around it;
- any `replay keys:` warning (run b);
- the frame rate during the run (the `replay: ... per second` line; one update is one rendered frame), and the full `Sunturn.log` as
  `replay_<a|b>_full.log`.

If the record cannot be read the log says `replay: probe_demo_replay.txt line <n>: <why>`: report that line.

## 6. The round-6 tuning you proposed

Only after (a) and (b). In `Content/Sunturn/Data/probe_demo.json`: `glow.exposure_ev_night` 0.0 → **0.4** and
`garden.lamps.cd` 6 → **5** (no rebuild). Re-shoot `start`, `t0n` and `t3` exactly as in round 6
(`-SunturnDemoState=<state> -SunturnShot=25 -SunturnShotName=r8_<state> -SunturnShotQuit`), keep them as
`r8_<state>.jpg` beside round 6's, and judge them against `d1_start`, `d1_t0n`, `d1_t3`: is the dusk chalk
white now without lifting the nights too far? Try one more step if needed and say which values you end with.

The replay digest leaves light values out, so the record stays valid with any candela or exposure.
**Do not commit `probe_demo.json`**: the Linux test requires its `garden` to equal the compiled defaults, so the
values you choose go into your report and the Linux side moves them into `native/demo/make_probe_demo.py` and
`st_demo.h` together. Restore the file afterwards (`git checkout -- Sunturn/Content/Sunturn/Data/probe_demo.json`).

## 7. Esc quits

Start the maquette by hand (`Sunturn\Oyna.bat`, or the command of section 3 without the replay switches) and press
**Esc**. Expected: the window closes within a second; the log ends with `LogSunturn: Esc: ending the game`. The help
panel (bottom right) shows "… · Esc — çıkış" and "… · Esc quit". Note: in Play-in-Editor Esc already stops PIE by
itself (the editor's own binding); test it in `-game`.

If the owner plays: at a lit Lokum the prompt must now read "E — Lokum'un fenerini yeniden yak" (under it, small:
"E: rekindle Lokum's lantern (a fresh flame at the sky's hour)") when the sky has turned away from his hour, and
show no E prompt at all right after he was kindled.

## 8. Facts to record for the Linux gate

Write them in the report with the evidence (header file and line, or what the run showed):

1. `EKeys::Escape` with `WasInputKeyJustPressed` in `-game`: does it arrive (section 7)? → the facts entry can go
   from KNOWN to VERIFIED.
2. The `shot` command's file naming: which number did the first capture of a fresh run get (`ScreenShot00000`
   or `00001`, or the next after existing files)? Does it reuse a gap? How long after the request did the PNG
   appear (the log's capture line comes about 1 s after the file appeared)? The engine source:
   `FFileHelper::GenerateNextBitmapFilename` (file and line, and its loop start).
3. `UKismetSystemLibrary::QuitGame` exit code of runs (a) and (b) (expected 0). And for a later change: the exact
   5.8.4 declaration and line of `FPlatformMisc::RequestExitWithStatus` (or whatever carries a process exit code),
   **not** used in code.
4. Whether `PlayerTick` ran before the director's `Tick` on every frame of run (b) (the "frames waited" count; a
   large number means the order is not as the shell assumes).
5. Any MSVC message about `Shell/Demo/st_demo_replay.cpp` (unity build included).

## 9. Report

`docs/handoff/pc_runs/2026-11-27/replay1/REPORT.md`: build result (every error / warning, every fix); runs (a)
and (b): the `replay finished` lines, the exit codes, the frame rate, how long they took; the six pictures with
one line each (matches the table above / differs, how); the tuning values and verdict; Esc; the facts of
section 8; anything that crashed or hung (`-unattended` writes `Saved/Crashes`).

## 10. What to tell the owner (Turkish), when it works

> Işık maketi artık kendi kendine de oynanabiliyor: motor, Linux'ta test edilen aynı oyunu baştan sona
> oynadı ve her adımda sonucu kontrol etti — hepsi tuttu. Sen de `Oyna.bat` ile açıp kendin dene. Yeni:
> **Esc** maketi kapatır. Lokum'un feneri yanarken E artık "fenerini yeniden yak" der: yeni kibrit,
> göğün o anki saatini verir.
