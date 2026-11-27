# PC round 8: the engine plays the maquette's scripted play-through (report)

Brief: `docs/handoff/briefs/demo1_pc_round8.md`. Owner's PC: Windows 11, UE 5.8.4, MSVC 14.44, RTX 3090.

## Result

- **Runs (a) and (b): `RESULT OK`.** All 10 marks are OK and all 71 events matched. The final digest is
  `a94078ac4b25c0dc` in both runs. Exit code 0 for both.
- **Run (b)** waited 0 frames for the controller and gave no key warning.
- **Pictures:** all five show what the table asks for.
- **Esc** quits in `-game` (twice, exit 0).
- **Tuning:** I recommend `glow.exposure_ev_night` **0.8** and `garden.lamps.cd` **4** (measured below). The
  file is restored and not committed.
- **Build, final:** HEAD **`abdfe0f` builds with 0 errors and 0 warnings**, with no local change, and
  **run (a) on it is `RESULT OK` again**: the same 10 digests, 71/71 events, exit 0
  (`replay_a_head_log.txt`).
- **Build history:**
  - At the round's commit, Core did not build (one MSVC error). The first runs therefore used Core of
    `da914c1`, locally, never committed.
  - Two later Linux commits each left a `.cpp` out for a while (section 1).

## 1. Build

**At the round's commit** (`Derle.bat`, Core as of `461ed72`): one error, in Core.

```
C:\Sunturn\Sunturn\Source\Sunturn\Core\st_world.cpp(32,12): error C2660: 'st::CameraDirector::fill': function does not take 1 arguments
```

- **Cause:** `st_camera.h` declares `void fill(CameraView& out, bool consume_cut);`, but `st_world.cpp:32`
  still called `camera.fill(out.camera);`.
- **What I did:** Core is not mine to change. I set the Core folder locally to `da914c1` (the last Core that
  compiled) and built: **0 errors, 0 warnings**. That build includes `Shell/Demo/st_demo_replay.cpp` (unity
  build) and every other round-8 shell file. Every run below used this binary.
- **Afterwards:** Core is back to HEAD (`git checkout HEAD -- Sunturn/Source/Sunturn/Core`), and none of it
  was committed.
- **Shell:** no shell changes this round, and no error or warning in `Shell/` or `Shell/Demo/`.

**Re-check on the current HEAD** (`d1b9cd7`, after the Linux snapshot `6d0a892`):
- `st_world.cpp` no longer has the call, and everything compiles, but **the link fails**:
  `UnrealEditor-Sunturn.dll : fatal error LNK1120: 14 unresolved externals`.
- The missing `st::World` members: `step_hour_field`, `init_flames`, `flame_of`, `held_flame`, `flame_point`,
  `flame_pool`, `snuff_flame`, `kindle_action`, `step_kneel`, `fire_tap`, `fire_hold`, `lokum_wicks`,
  `init_puppets`, `step_puppets`. The 15 lines verbatim are in `build_head_link_errors.txt`.
- `st_world.h:265` and `:364` name **`st_world_hour.cpp`**, and `st_world.cpp:4` names `st_world_frame.cpp`.
  Neither file was in git then.

**Re-check after my push** (`736b7ff`): the pull brought `629e296`, which adds both files.
- **Core now compiles and links**, with no compiler warning.
- One **shell** symbol is still missing:
  ```
  SunturnPlayerController.cpp.obj : error LNK2001: unresolved external symbol "protected: virtual void __cdecl ASunturnPlayerController::EndPlay(enum EEndPlayReason::Type)" (?EndPlay@ASunturnPlayerController@@MEAAXW4Type@EEndPlayReason@@@Z)
  C:\Sunturn\Sunturn\Binaries\Win64\UnrealEditor-Sunturn.dll : fatal error LNK1120: 1 unresolved externals
  ```
  The same `LNK2001` also comes from `Module.Sunturn.gen.cpp.obj`.
- **Cause:** `629e296` added 52 lines to `SunturnPlayerController.h` (the feel lab's input and motors,
  `EndPlay` at :97), but **`SunturnPlayerController.cpp` is not in that commit.** `SetMotorLevels`,
  `StopMotors`, `GetRumblePathName`, `SendMotors` and `StopMotorsBecause` have no definitions either. Only
  the virtual `EndPlay` shows up at link time, because the vtable references it.
- **I did not stub it.** It is the feel lab's new code, not round 8's, and an empty `EndPlay` would hide
  "the motors stop on quit". The file arrived with the next pull (see the final re-check below).
- Both attempts are in `build_head_link_errors.txt`, verbatim.

The round-8 DLL (built 23:29) stayed in `Binaries/` through both failed links, because a failed link does not
replace it. The game kept starting: I checked with the second Esc test.

**Final re-check** (`abdfe0f`, after the next pull brought `SunturnPlayerController.cpp` with `EndPlay` at
:277):
- `Derle.bat`: **`Result: Succeeded`, 0 errors, 0 warnings, no local change.**
- Then **run (a) once more on this real Core**, with the command of section 2:
  ```
  LogSunturn: replay marks: 10 OK, 0 MISMATCH; event mismatches: 0
  LogSunturn: replay finished: 2339 updates, 10 marks, events 71/71 matched, digest a94078ac4b25c0dc expected a94078ac4b25c0dc RESULT OK
  LogSunturn: replay: 2339 updates in 27.0 s of real time (87 per second, the still pictures included)
  ```
  Exit code 0 in 59 s, and the same action times.
- The log now also shows the `sky turn starts / stops` lines: 8.1 s → 14.4 s (18.78 h → 7.00 h) and
  34.3 s → 37.0 s (7.03 h → 12.00 h). There is also a `put out (flame 1)` line at 30.6 s.
- The lines are in `replay_a_head_log.txt`. **So the round holds on the real Core**, not only on the
  `da914c1` stand-in.

## 2. Run (a): the replay with direct input

```
UnrealEditor.exe Sunturn.uproject -game -windowed -ResX=1920 -ResY=1080 -unattended -log
  -SunturnDemo -SunturnDemoReplay=probe_demo_replay.txt
```

- **Log:** every expected line in order (`replay_a_log.txt`).
  - Loaded: 2339 updates, 10 marks, 71 events, start state `start`.
  - Marks: `sec0`, `street0`, `sec1` after 0 updates; `street1` and `sec2` after 486; `street2` and `sec3`
    after 957; `street3` and `sec4` after 1619; `street4` after 2339. Every digest equals the expected one.
  - Then:

```
LogSunturn: replay marks: 10 OK, 0 MISMATCH; event mismatches: 0
LogSunturn: replay finished: 2339 updates, 10 marks, events 71/71 matched, digest a94078ac4b25c0dc expected a94078ac4b25c0dc RESULT OK
LogSunturn: replay: 2339 updates in 27.1 s of real time (86 per second, the still pictures included)
LogSunturn: replay: RESULT OK
LogSunturn: replay finished (OK): ending the game
```

- **Exit code 0.** About 60 s from start to exit.
- **Action times** match `playthrough.txt` within 0.1 s:

  | action | expected | log |
  |---|---:|---:|
  | Lokum kindled | 6.55 | 6.6 |
  | guide 2 | 9.62 | 9.6 |
  | taper taken | 17.95 | 17.9 |
  | lamp 3 kindled | 25.48 | 25.5 |
  | Lokum rekindled | 33.75 | 33.7 |
  | guide complete | 34.38 | 34.4 |

  The other lines also appear: `Lokum stays (Q)` 7.1, `kindled flame 1` (the taper) 19.9, `taper returned` 30.6.
- **Captures:** one `replay capture:` line per mark. There was no `no new ScreenShot file` line. The three
  marks at update 0 share one picture, as do the two at 486, 957 and 1619.
  - The copies go to **`Saved/Screenshots/WindowsEditor/`**, not `Windows/`, because the game runs through
    `UnrealEditor.exe`. The shell found them there by itself.

## 3. Run (b): the keyboard path (`-SunturnDemoReplayKeys`)

The same log as (a): the same 10 digests, 71/71 events, `RESULT OK`, and the same action times.

```
LogSunturn: replay: 2339 updates in 26.7 s of real time (88 per second, the still pictures included)
LogSunturn: replay keys: 0 frames waited for the controller to read the levels
```

- No `replay keys: update <k> got [...]` warning.
- Exit code 0, about 60 s.
- `b_09_three_hours.jpg` looks identical to `a_09` to the eye, down to the positions of the motes.
- Log: `replay_b_log.txt`.

## 4. The pictures (HUD on, 1920x1080, JPEG q90)

| file | verdict |
|---|---|
| `a_00_start.jpg` | **Matches.** 18:45 *alacakaranlık*; Lale by Lokum, unlit; prompt "E — Lokum'un fenerini yak · Q — Lokum: kal"; guide item 1 only. |
| `a_03_lokum_settled.jpg` | **Matches.** 18:45; Lale at cottage 1, Lokum settled, his glass lit in a quiet pool (no motes); item 1 ticked; prompt shows **no E prompt**, only "E'yi basılı tut — söndür · Q — Lokum: gel". |
| `a_05_sky_0700.jpg` | **Matches.** 07:00 *şafak*. Cottage 1 stays at evening in Lokum's pool (window lit, moon sign), with motes; cottage 2 at morning (sun sign, window dark). Items 1–2 ticked. Prompt "E — Lokum'un fenerini yeniden yak · E'yi basılı tut — söndür · Q — Lokum: gel". **The three prompts overflow the panel** (text from x ≈ 527 to 1393; the panel is about 560–1360). The cat at the bowl is too small to identify. |
| `a_07_lamp3_1845.jpg` | **Matches.** 07:00; camera at cottage 3, Lale holding a lit taper; cottage 3 lit (window, moon sign) between morning neighbours (sun signs, dark windows); items 1–3 ticked; prompt "E — mumu fenere tut · Q — Lokum: gel". |
| `a_09_three_hours.jpg` | **Matches.** 12:00; camera at cottage 1, Lokum's glass rose with rose motes, the noon street; closing line "Ateş, yakıldığı saati unutmaz." with the English under it; all four ticked; prompt "E — Lokum'un fenerini yeniden yak · E'yi basılı tut — söndür · Q — Lokum: gel" (**same overflow**). The dial's label at 12:00 reads **"sabah"**: is that intended, rather than *öğle*? |
| `b_09_three_hours.jpg` | **Same as `a_09`.** |

## 5. Tuning (report only; `probe_demo.json` restored, not committed)

The pictures are in `../demo1/`:
- `r8_<state>_ev04_cd5.jpg`: exposure_ev_night 0.4, lamps 5.
- `r8_<state>_ev10_cd5.jpg`: 1.0 and 5.
- `r8_<state>_ev08_cd4.jpg`: 0.8 and 4.
- `r8_tuning_compare.jpg`: round 6, 1.0/5 and 0.8/4 side by side.

All are next to round 6's `d1_<state>.jpg`. Lokum stays at 8 cd throughout. The command is round 6's:
`-SunturnProbeFile=probe_demo -SunturnDemoState=<state> -SunturnShot=25 -SunturnShotName=… -SunturnShotQuit`.

Mean 8-bit value and the share of clipped pixels (all channels ≥ 250) in fixed regions of the 1920x1080
frames:

| region | round 6 (0.0 / 6) | 1.0 / 5 | **0.8 / 4** |
|---|---|---|---|
| `start`, sky band (y < 330) | 88 | 132 | 123 |
| `start`, street and houses | 44 | 66 | 61 |
| `t0n`, lamp-lit facade on the right | 73, 0 % clipped | 96, **0.3 % clipped** | 86, 0 % clipped |
| `t3`, the lit cottage | 118 | 156, 0.1 % | 149, 0.1 % |

**Verdict.**
- **0.4 / 5:** barely visible against round 6.
- **1.0 / 5:** makes the dusk chalkier, but the lamp-lit facade at `t0n` starts to clip again.
- **0.8 / 4:** keeps about 80 % of that dusk lift (street +17 of 22, sky +35 of 44) while lifting the lit
  night facade only about half as much (+13 against +23), with nothing clipped.
- **Recommended: `glow.exposure_ev_night` 0.8, `garden.lamps.cd` 4.0.**
- **What exposure cannot fix:** the dusk stays **lavender** at every setting. Exposure only changes
  brightness; the mauve comes from the sky's colour. "Chalk white" needs a change in the dusk sky or fog
  colour, not exposure.

## 6. Esc quits

Two runs of `-game -windowed … -SunturnDemo -SunturnProbeFile=probe_demo`. Each time, after 30 s, the window
was brought to the front, and Windows sent it a real Esc key press (`WScript.Shell.SendKeys('{ESC}')`).

- The process ended **1.9 s** after the key both times, with **exit code 0**. I did not time the window's
  closing on its own; the 1.9 s includes the engine's shutdown.
- The log:

```
LogSunturn: Esc: ending the game
LogWindows: FPlatformMisc::RequestExit(0, UGameEngine::HandleExitCommand)
LogWindows: FPlatformMisc::RequestExitWithStatus(0, 0, UGameEngine::HandleExitCommand)
LogCore: Engine exit requested (reason: Win RequestExit)
```

- **The help panel:** "… · Q: Lokum kal / gel · Esc — çıkış" and "… · Q stay / come · Esc quit" (every
  picture).
- **The rekindle prompt:** seen with its small English line in `a_05` and `a_09` ("E: rekindle Lokum's lantern
  (a fresh flame at the sky's hour)"). There is no E prompt right after he was kindled (`a_03`).

## 7. Facts for the Linux gate

1. **`EKeys::Escape` with `WasInputKeyJustPressed` in `-game`: VERIFIED.** An OS key event reached it twice
   (section 6).
2. **Screenshot naming:**
   - The first capture of a fresh run got **`ScreenShot00059`**, the next number after the existing
     `00000`–`00058` (there was no gap to reuse).
   - Engine source: `FFileHelper::GenerateNextBitmapFilename`, `Runtime/Core/Private/Misc/FileHelper.cpp:861`
     (declared `Public/Misc/FileHelper.h:237`).
   - The loop: `static int32 LastScreenShotIndex = 0;` (:873). If `<pattern><LastScreenShotIndex>` exists
     the search starts at `LastScreenShotIndex+1`, otherwise at 0 (:876-881). Then
     `for (TestBitmapIndex = SearchIndex; < 100000; ++)` takes the first name that does not exist (:883-893).
   - So a **fresh process reuses the lowest gap** (from 00000, or from 00001 if 00000 exists). Within one
     process it continues above the last number it used.
   - Timing in run (a): the PNG appeared **about 1.4 s** after the mark line (1.8 s for the first capture of
     the run). The log's `replay capture:` line came **about 1.0 s** after the file appeared, at all five
     marks.
3. **Exit codes:** `QuitGame` ended runs (a) and (b) with **0 / 0**. Esc also gave 0.
   - The exit-code carrier, for later, not used in code: `static CORE_API void RequestExitWithStatus(bool Force,
     uint8 ReturnCode, const TCHAR* CallSite = nullptr);`
   - Declared in `Runtime/Core/Public/GenericPlatform/GenericPlatformMisc.h:1096`; the generic
     implementation ignores the code (`GenericPlatformMisc.cpp:1167-1170`, it logs a warning).
   - Windows: `Public/Windows/WindowsPlatformMisc.h:166`, implemented at `Private/Windows/WindowsPlatformMisc.cpp:1474`.
   - `RequestExit(Force, CallSite)` (:1458) forwards with code 0, or 3 when forced after a critical error
     (:1466-1470).
4. **`PlayerTick` before the director's `Tick`:** run (b) logged **0 frames waited**, so the order is as the
   shell assumes.
5. **MSVC on `Shell/Demo/st_demo_replay.cpp`** (unity build included): **no message.**

## 8. Crashes, hangs

None in this round. Nothing hung, and no new folder appeared in `Saved/Crashes`. The two folders from earlier
today (19:17, a GPU crash dump; 21:46, an `ensure` in GLTFCore) are round 6's and round 7's, already reported.

## 9. State left behind

- `Sunturn/Source/Sunturn/Core` and `probe_demo.json`: equal to HEAD.
- `Binaries`: the build of HEAD `abdfe0f` (real Core, 0 / 0), which works with `Oyna.bat`.
- Not committed: the full logs `replay_a_full.log` / `replay_b_full.log` (kept on this PC, as nothing failed).
