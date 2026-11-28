# PC round brief, feel lab phase 0: the pad's two motors (rumble)

> **Since feel lab phase B (2026-11-28):** the same build opens the lab in zone 2 with the strike layer on. For this
> round start it with **`Sunturn\Hisset.bat A`** (a command window), and add **`-SunturnFeelPhase=A`** to every manual
> command line below that has `-SunturnProbeFile=probe_feel` and no `-SunturnDemoReplay=` (a record chooses its own
> layer). That gives this round's lab: zone 1's start, the strike layer off, format-1 records. See
> `feel_lab_pc_roundB.md` (the top).

For the helper session on the owner's PC (Windows 11, UE 5.8.4, MSVC 14.44). Written 2026-11-27 (night) by the
shell engineer of feel lab phase 0. Background: `docs/handoff/briefs/feel_lab.md` ("Phase 0 - rumble"),
`docs/design/ACTION.md` 6.1 (the patterns), `docs/design/action/research_haptics.md` 9 (the engine calls),
`docs/UE_API_FACTS.md` §2e (what is and is not verified). Round 6 already looked at `PlayDynamicForceFeedback`
(`docs/handoff/pc_runs/2026-11-27/demo1/REPORT.md`, "Force feedback without an asset"); nothing has ever called a
force-feedback API in this project.

**Nothing below has run in the engine.** Everything Unreal-side compiles against the stubs (`bash
native/mock_compile.sh`: all passed, in four extra configurations for the rumble code: the fallback, candidate
(a) alone, candidate (b) alone, and both (a) and (b) declared together, the likely real case, where (a) must win). The rumble test page itself is portable C++ tested natively in five
configurations (`make -C native/demo test`).

## 0. Where the page is

The page lives in the feel lab: start `Sunturn\Hisset.bat`, then press **T** on the keyboard or **View** on the
pad. The log writes `rumble page: item <n>: <name> [<shape>]` when an item starts and `rumble page: delivered ...` when a pulse ends
(section 4). The round A brief (`feel_lab_pc_roundA.md`) runs in the same session; if both are run, do this one
first.

## 1. What changed in the shell (this phase)

| File | Change |
|---|---|
| `Shell/SunturnPlayerController.h/.cpp` | rumble: `SetMotorLevels(Low, High)` once per frame, `StopMotors()`; the force-feedback call chosen at compile time by `requires` checks between candidate (a) `APlayerController::PlayDynamicForceFeedback` (native overload, two handles: large motors = low, small motors = high; Start, Update every frame with duration -1, Stop) and candidate (b) the platform input interface's `SetForceFeedbackChannelValues`, else nothing; stops on pause (`UGameplayStatics::IsGamePaused`), focus loss (`FApp::HasFocus`, if it exists), `EndPlay` and after 6 ticks without a level. Input: the lab's fields (jump, strike, down, cap, hands, keys 1-5, T / View, arrows / d-pad, Enter) |
| `Shell/SunturnFrame.h` | new input fields (additive), `FSunturnRumbleState Rumble` in the frame |
| `Shell/SunturnDirector.cpp` | zeroes `Frame.Rumble` before the simulation, hands it to `SetMotorLevels` after it |
| `Shell/Demo/st_rumble_page.h/.cpp` | **new**, portable: the rumble test page (64 items) |

## 2. Pull and build

Close the editor. Pull. `Sunturn\Derle.bat`. Expected: **0 errors, 0 warnings**.

You may fix a shell compile error with the **smallest change** that makes it compile; report **every** error and
warning (text, file, line) and every change (diff). Two things you must **not** do:
- do not "fix" a `requires` check by editing it until a branch is taken: if the real signature differs, the
  build falls back silently, and that is the evidence we need (section 3 records the real signature instead);
- do not add `ApplicationCore` or `Slate` to `Sunturn.Build.cs` unless the build fails without it (then report
  the exact error and the one-line change).

Possible failure points, most likely first: `#include "Application/SlateApplicationBase.h"` /
`"GenericPlatform/GenericApplication.h"` / `"GenericPlatform/IInputInterface.h"` are included only under
`__has_include`, so a wrong path should drop candidate (b) silently, but an existing header that pulls in a
module we do not depend on could still fail; `EDynamicForceFeedbackAction` (Start / Update / Stop) is named inside
the requires expression and in the branch that sends, and a requires expression does not excuse an undeclared
name: even the "neither candidate" fallback needs the enum declared, reachable through
`GameFramework/PlayerController.h` (round 6 saw it at line 69; the facts mark it VERIFIED).

## 3. Read the real 5.8.4 headers and record what is there

For each item: open the header under `D:\Epic Games\UE_5.8\Engine\Source\...`, quote the **exact declaration
with file and line** in your report, and record it into `docs/ue_api_facts.json` and `docs/UE_API_FACTS.md` (§2e
table and the §10 table of the class):
- if it matches what the facts hold: remove the `"candidate"` field, set `"confidence": "VERIFIED"`, and append to
  the note "Real declaration: <declaration> - <file>:<line> (5.8.4); [real build 2026-11-xx, feel lab round 0]";
- if it differs: write the real declaration into `"cpp"` instead, same note, and say in the report what differed;
- if it does not exist: leave the entry UNSURE, add "not found in 5.8.4 (<where you looked>)" to the note.
Use an atomic write for the JSON (`json.loads` check before you replace the file), `indent=1, ensure_ascii=False`.
The Linux side regenerates the stubs from the JSON and re-runs the gate; do not edit `native/ue_stubs/` on the PC.

| # | what | where to look |
|---|---|---|
| 1 | the native `PlayDynamicForceFeedback` overload (candidate a) | `Runtime/Engine/Classes/GameFramework/PlayerController.h` (round 6: line 1315) |
| 2 | `typedef ... FDynamicForceFeedbackHandle` | same file (round 6: line 79) |
| 3 | `EDynamicForceFeedbackAction` (shape: namespace + `enum Type`, enum class, or plain) | same file (round 6: line 69) |
| 4 | the latent overload (`FLatentActionInfo`) | same file (round 6: line 1291) |
| 5 | the body of the native overload: does `Update` keep an action with a negative duration alive? does `Start` with an existing handle update it? what does it return for `Update`? | `Runtime/Engine/Private/PlayerController.cpp` |
| 6 | how several dynamic actions combine (per-channel max or sum?) and whether they are processed while paused | `APlayerController::ProcessForceFeedbackAndHaptics` in the same .cpp |
| 7 | does the controller write `IInputInterface::SetForceFeedbackChannelValues` itself every tick, even with nothing playing (it would overwrite candidate b)? | same function |
| 8 | `IInputInterface::SetForceFeedbackChannelValues` and `FForceFeedbackValues` (its four fields) (candidate b) | `Runtime/ApplicationCore/Public/GenericPlatform/IInputInterface.h` (round 6: lines 332, 341) |
| 9 | `GenericApplication::GetInputInterface` | `Runtime/ApplicationCore/Public/GenericPlatform/GenericApplication.h` |
| 10 | `FSlateApplicationBase::Get`, `IsInitialized`, `GetPlatformApplication` (static? const? return type?) and the header's real path | `Runtime/SlateCore/Public/Application/SlateApplicationBase.h` |
| 11 | `FApp::HasFocus` (does it exist?) | `Runtime/Core/Public/Misc/App.h` |
| 12 | `UGameplayStatics::IsGamePaused` | `Runtime/Engine/Classes/Kismet/GameplayStatics.h` |
| 13 | is `ApplicationCore` a **public** dependency of `Engine` and of `SlateCore`? | `Runtime/Engine/Engine.Build.cs`, `Runtime/SlateCore/SlateCore.Build.cs` |
| 14 | `EKeys::K`, `F`, `T`, `One`, `Two`, `Three`, `RightMouseButton`, `Gamepad_Special_Left` | `Runtime/InputCore/Classes/InputCoreTypes.h` |
| 15 | at shutdown: is `ProcessForceFeedbackAndHaptics`, or a reset of the force-feedback channels to 0, run in `EndPlay` or `Destroyed` of the player controller (or of the local player / viewport)? Our only stop at quit is a `Stop` action sent in `EndPlay`; if the zero is written only on a later tick, the pad may keep buzzing after the window closes | `Runtime/Engine/Private/PlayerController.cpp`, `LocalPlayer.cpp` |

Then **which branch compiled**: start the game once (any probe file) and copy this line from
`Saved/Logs/Sunturn.log`:

```
LogSunturn: rumble: force-feedback path '<PlayDynamicForceFeedback | IInputInterface | none>' compiled in (UNVERIFIED until the feel lab phase-0 PC round)
```

If it says `none` or `IInputInterface` although item 1 exists, compare item 1 with the call in
`SunturnRumble::HasDynamicForceFeedback` (`SunturnPlayerController.cpp`) and write the difference into the report:
that is the most valuable finding of the round.

## 4. With the owner's pad connected: run the page and read the log

Connect the owner's pad (USB or Bluetooth; say which pad: maker, model, wired or not). Start the lab as its own
brief says (`Hisset.bat`, or `UnrealEditor.exe Sunturn.uproject -game -windowed -log -SunturnProbeFile=probe_feel`).

The page's keys (Turkish first on the page itself):
- **T** on the keyboard or **View** (the small left button in the middle) on the pad: open / close the page;
- **left / right arrow**, or **d-pad left / right**: previous / next item (choosing stops what plays);
- **Space**, **Enter** or pad **A**: play the item; again: stop;
- **up arrow** / **d-pad up**: play all items in order from the current one (80 s from item 1, gaps of 0.6 s included);
- **down arrow** / **d-pad down**: cycle the floor 0.12 -> 0.08 -> 0.05 (levels below the floor are never sent).

The 64 items: 1-9 the low (heavy) motor alone at 0.10 ... 0.90 (on the page: "Ağır motor"); 10-18 the high (thin)
motor alone ("İnce motor"); 19-26 pulses of 33 / 45 / 67 / 90 ms on each motor (three pulses each; at 1/120 s
steps they are 33.3 / 41.7 / 66.7 / 91.7 ms); 27-64 every row of ACTION 6.1 (four rows are silent on purpose).
**No pattern is named on the page** (the director's decision 3, 2026-11-27: no teaching text before a gate):
the page shows each as a number with its motor levels and its length ("Desen 31 · ağır en çok 0,25 · ince en çok
0,20 · 0,45 s") and its envelope as numbers ("Şekil: ağır 0,25 @0: 4 / 10 / 40 adım ..."); only the ladder and
the pulses say which motor, how strong and how long. The real names of every pattern (the body's, the later
phases' verbs, the dark figure's) and ACTION 6.1's notation are in the log only (`rumble page: item <n>: <Turkish>
/ <English> [<shape>]`): read them there, never aloud to the owner, and never show the owner the log.
At the default floor 0.12 the 0.10 rungs (items 1 and 10) are silent **by design**; play them again after one
press of "down" (floor 0.08).

The controller logs one line when the motors start and one when they stop:

```
LogSunturn: rumble: on (low 0.40, high 0.00) via PlayDynamicForceFeedback
LogSunturn: rumble: off after 120 ticks (peak low 0.40, high 0.00): levels 0
```

Run "play all" once from item 1 (floor 0.12), then items 1 and 10 again at floor 0.08. Bring back the log lines
of the whole run (`grep "LogSunturn: rumble"`) and, per item, a row: number, name, what the log says (on / off,
peaks, ticks), and what **you** feel in your own hand if you hold the pad (say that it is your impression). Things
to watch: a level that never stops (an action that was not stopped), a pulse that is not felt at all, a pattern
that feels like one long buzz, the motors still running after the window loses focus (Alt+Tab).

**Pulse lengths as delivered.** The pad receives whole frames, so a pulse lasts a whole number of frames: at 60 fps
the "45 ms (5 steps)" pulse is sent for 3 frames = 50 ms. For items 19-26 copy the `rumble page: delivered low|high
<ms> ms (<frames> frames) at <fps> fps` lines, and note the frame rate the F1 panel shows. The owner's shortest
felt pulse is recorded as the **delivered** milliseconds of these lines, not as the label.

**Stop at quit (numbered step, do it once):** open the page, go to item 9 (heavy motor at 0.90, one second), press
Space to play it and **at once** press Esc to quit. Report whether the pad keeps buzzing after the window has
closed, and for how long. Do the same with Alt+F4 if Esc closes too slowly to catch it.

## 5. Regression: the garden's replay with keys

The input changes must not change what the garden reads. Run round 8's keys replay once:

```
UnrealEditor.exe Sunturn.uproject -game -windowed -ResX=1920 -ResY=1080 -unattended -log
  -SunturnDemo -SunturnDemoReplay=probe_demo_replay.txt -SunturnDemoReplayKeys
```

Expected, as in round 8: `LogSunturn: replay: RESULT OK`, and **no** `LogSunturn: rumble: on` line (the garden
sends no rumble).

## 6. The owner's questions (Turkish, word for word, in this order)

Ask only after the owner has held the pad through the page (the ladder, the pulses, a few patterns). Do not
explain what they should feel first. Bring back the answers **word for word**:

1. "Kolu iki ayrı motor gibi hissediyor musun, ağır olanı ve ince olanı?"
2. "En kısa hangi titreşimi hâlâ hissediyorsun?"

The gate of phase 0 is the owner saying "I feel both motors" and naming the shortest pulse they feel **on each
motor** (the page's item names say which motor and how many ms); if the answer to question 2 names only one
motor, ask once, in Turkish: "Ağır motorda da, ince motorda da en kısa hangisi?" Those two numbers (as delivered,
section 4) become `feel.json`'s pulse floors (phase B adds the fields `rumble.pulse_floor_low_ms`,
`pulse_floor_high_ms` and `level_floor` with the mixer; today the page's floor 0.12 is a compiled constant).

If this round is run on its own (round A not in the same session), ask last, word for word:
"En iyi an neydi? En kötü an neydi? Bir saat daha oynamak ister miydin?"

## 7. If no pad is connected

Say so plainly in the first line of the report. Do sections 1, 2, 3 and 5; in section 4 run the page anyway
and bring back the log (the `rumble: on / off` lines still appear: the levels are sent to no device), but write
"no pad: nothing could be felt" and do **not** ask the owner the questions on their behalf, do not describe
feelings, and do not mark the phase-0 gate as passed. Ask the owner whether a pad can be connected later.

## 8. Bring back (what round 0 must prove first)

First, in this order: (1) the force-feedback branch line and the real declarations of items 1, 3 and 8 (which call
the shell really uses); (2) the owner's two answers word for word, with the shortest felt pulse **on each motor**
as the delivered milliseconds of section 4; (3) the stop-at-quit step's result. Then the rest:


`docs/handoff/pc_runs/<date>/feel_lab_round0/REPORT.md`: build result (errors, warnings, changes), the 14 header
quotes of section 3 with file and line, the branch line, the pad, the per-item table and the log of section 4,
the regression result, the owner's answers word for word (Turkish), and what you would change. Plus the edited
`docs/ue_api_facts.json` / `docs/UE_API_FACTS.md`. Never edit code beyond the smallest compile fix; never tune
anything in the rumble page on the PC.
