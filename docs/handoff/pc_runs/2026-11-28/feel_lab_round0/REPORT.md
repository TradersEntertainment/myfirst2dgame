# Feel lab, round 0 (the pad's two motors): PC report, 2026-11-28

**No pad was connected to this PC during the round.** Windows lists only the "XBOX Synthetic Gamepad Bus" driver, with no
device on it. Nothing could be felt, the owner's two questions were not asked, and the phase-0 gate is **not** passed.
Owner: can you connect your pad (USB or Bluetooth) and run the page yourself? See "What the owner does next" in
`../feel_lab_roundA/REPORT.md`.

Built commit: `2af2916` (branch `claude/quirky-pascal-11u958`). `git diff --stat 9ae78f1..HEAD -- Sunturn native`
printed nothing. The same build serves round A (`../feel_lab_roundA/REPORT.md`).

## 1. Which call the engine really has (first)

- **Branch compiled:** `LogSunturn: rumble: force-feedback path 'PlayDynamicForceFeedback' compiled in (UNVERIFIED until the feel lab phase-0 PC round)`.
  So candidate (a) won, as designed.
- **Item 1, candidate (a):** `ENGINE_API FDynamicForceFeedbackHandle PlayDynamicForceFeedback(float Intensity, float Duration, bool bAffectsLeftLarge, bool bAffectsLeftSmall, bool bAffectsRightLarge, bool bAffectsRightSmall, EDynamicForceFeedbackAction::Type Action = EDynamicForceFeedbackAction::Start, FDynamicForceFeedbackHandle ActionHandle = 0);`
  at `Runtime/Engine/Classes/GameFramework/PlayerController.h:1315`. It is identical to the facts entry.
- **Item 3:** `namespace EDynamicForceFeedbackAction { enum Type : int { Start, Update, Stop, }; }`, at
  PlayerController.h:68-77 (inside a `UENUM()`), with no explicit values.
- **Item 8, candidate (b):** `virtual void SetForceFeedbackChannelValues(int32 ControllerId, const FForceFeedbackValues &Values) = 0;`
  at `Runtime/ApplicationCore/Public/GenericPlatform/IInputInterface.h:341`. `struct FForceFeedbackValues` is at :26,
  with `float LeftLarge; LeftSmall; RightLarge; RightSmall;` at :28-31.

## 2. Build

`Build.bat SunturnEditor Win64 Development` (the same call `Derle.bat` makes): **Succeeded, 0 errors, 0 warnings, 52 s**,
17 actions (`st_body`, `st_feel`, `st_feel_lab`, `SunturnPlayerController`, `SunturnDirector*`, `SunturnProbe*`,
`SunturnSkelTest`, `SunturnHUD`, link).
- **No code change.**
- `Sunturn.Build.cs` is untouched: neither ApplicationCore nor Slate was added.
- The two shell files the director flagged both compiled without a diagnostic: `SunturnProbeKf1.cpp:515` (the \u
  escapes) and `SunturnSkelTest.cpp` (the include and the `float(...)` conversions). I did not run the KF1 probe, so
  its caption was not looked at on screen in this round.

## 3. The 15 header items (UE 5.8.4, `D:\Epic Games\UE_5.8\Engine\Source\`)

| # | Real declaration / finding | File:line |
|---|---|---|
| 1 | `ENGINE_API FDynamicForceFeedbackHandle PlayDynamicForceFeedback(float Intensity, float Duration, bool bAffectsLeftLarge, bool bAffectsLeftSmall, bool bAffectsRightLarge, bool bAffectsRightSmall, EDynamicForceFeedbackAction::Type Action = EDynamicForceFeedbackAction::Start, FDynamicForceFeedbackHandle ActionHandle = 0);` | Runtime/Engine/Classes/GameFramework/PlayerController.h:1315 |
| 2 | `typedef uint64 FDynamicForceFeedbackHandle;` | PlayerController.h:79 |
| 3 | `namespace EDynamicForceFeedbackAction { enum Type : int { Start, Update, Stop, }; }` | PlayerController.h:69-77 |
| 4 | `ENGINE_API void PlayDynamicForceFeedback(float Intensity, float Duration, bool bAffectsLeftLarge, bool bAffectsLeftSmall, bool bAffectsRightLarge, bool bAffectsRightSmall, TEnumAsByte<EDynamicForceFeedbackAction::Type> Action, FLatentActionInfo LatentInfo);` | PlayerController.h:1291 |
| 5 | Body (PlayerController.cpp:4416-4472): **Start with an existing handle restarts that action** (`TotalTime = Duration; TimeElapsed = 0`, then intensity and channels). A stopped handle that is `<= HandleAllocator` is re-added; a never-allocated handle logs an error and returns 0. **Update changes only the intensity and the channels**, and returns the handle (0 if it is gone). **A negative duration never expires**, but only if it was given at Start, because Update does not touch `TotalTime`. Expiry: `if (TotalTime >= 0.f && TimeElapsed >= TotalTime) return false;` (`FDynamicForceFeedbackAction::Update`, :4256-4267). Stop removes the action and returns 0. | Runtime/Engine/Private/PlayerController.cpp |
| 6 | **Combination is per channel max, not sum:** `Values.LeftLarge = FMath::Clamp(Intensity, Values.LeftLarge, 1.f);` (:6567-6585), then `* ForceFeedbackScale`, clamped to 0..1 (:4779). **Paused:** `const bool bProcessDynamicFeedback = !bGamePaused;` (:4756), so dynamic actions are frozen (not ticked, contribute nothing). The function itself still runs on pause ticks (`TickActor` → `TickPlayerInput(DeltaSeconds, true)`, :5504-5508). | PlayerController.cpp:4704-4875 |
| 7 | **Yes, the controller writes every tick, even when idle:** `UpdateForceFeedback` → `InputInterface->SetForceFeedbackChannelValues(ControllerId, (bForceFeedbackEnabled ? ForceFeedbackValues : FForceFeedbackValues()));` (:4877-4880), called from :4849 whenever Slate is initialized and the controller id is valid. Candidate (b) would therefore be overwritten every frame: a second reason (a) is the right path. | PlayerController.cpp:4832-4880 |
| 8 | `virtual void SetForceFeedbackChannelValues(int32 ControllerId, const FForceFeedbackValues &Values) = 0;` and `struct FForceFeedbackValues { float LeftLarge; float LeftSmall; float RightLarge; float RightSmall; ...}` | Runtime/ApplicationCore/Public/GenericPlatform/IInputInterface.h:341, :26-31 |
| 9 | `virtual IInputInterface* GetInputInterface() { return nullptr; }` (non-const, virtual) | Runtime/ApplicationCore/Public/GenericPlatform/GenericApplication.h:547 |
| 10 | `static FSlateApplicationBase& Get( )` (:559); `static bool IsInitialized( )` (:571); `virtual const TSharedPtr<GenericApplication> GetPlatformApplication ( ) const` (:341) and `TSharedPtr<class GenericApplication> GetPlatformApplication()` (:664). Neither GetPlatformApplication is static. The path `Application/SlateApplicationBase.h` is right. | Runtime/SlateCore/Public/Application/SlateApplicationBase.h |
| 11 | `static CORE_API bool HasFocus();` exists (setter `SetHasFocusFunction` at :826). | Runtime/Core/Public/Misc/App.h:832 |
| 12 | `static ENGINE_API bool IsGamePaused(const UObject* WorldContextObject);` | Runtime/Engine/Classes/Kismet/GameplayStatics.h:408 |
| 13 | ApplicationCore is **public** for both modules, but only `if (Target.bCompileAgainstApplicationCore)`: Engine.Build.cs:121-124 and SlateCore.Build.cs:27-30. SlateCore's unconditional public dependencies are Core, CoreUObject, DeveloperSettings, InputCore, Json and TraceLog. | Runtime/Engine/Engine.Build.cs, Runtime/SlateCore/SlateCore.Build.cs |
| 14 | `static INPUTCORE_API const FKey <Name>;`: RightMouseButton :357, One :384, Two :385, Three :386, Four :387, Five :388, F :399, K :404, T :413, Gamepad_Special_Left :511 | Runtime/InputCore/Classes/InputCoreTypes.h |
| 15 | **`APlayerController::EndPlay` zeroes the pad:** `InputInterface->SetForceFeedbackChannelValues(LocalPlayer->GetControllerId(), FForceFeedbackValues());` with the comment "Stop any force feedback effects that may be active" (PlayerController.cpp:1604-1623). It uses the raw controller id, without the multi-player offset of item 7, and it does not clear `DynamicForceFeedbacks`. Nothing in `Destroyed` (:1633-1673), `LocalPlayer.cpp` or `GameViewportClient.cpp`. | PlayerController.cpp |

Items 5-7, 9-10 and 13-15 were read for me by a read-only search agent working in the engine source. Items 1-4 and 8
I read myself.

**Recorded:** `docs/ue_api_facts.json` and `docs/UE_API_FACTS.md`. I promoted the 11 candidate members:
- PlayDynamicForceFeedback (a);
- FForceFeedbackValues ×4, SetForceFeedbackChannelValues, GetInputInterface;
- FSlateApplicationBase Get / IsInitialized / GetPlatformApplication;
- FApp::HasFocus.

For each, I removed `candidate`, set VERIFIED, and appended "Real declaration: … (5.8.4); [real build 2026-11-28,
feel lab round 0]". The write was atomic, with a `json.loads` check first. The §2e heading and its paragraph now say
what was verified. The stubs (`native/ue_stubs/`) were not touched: the Linux side regenerates them.

## 4. The page without a pad (log only)

- Started windowed: `-game -windowed -ResX=1600 -ResY=900 -log -SunturnProbeFile=probe_feel`.
- Keys were sent by Windows SendKeys to the game window, because nobody was at the keyboard. They worked:
  - T opened the page; Up played all 64 items from item 1;
  - Down set floor 0.08; Space played items 1 and 10 again.
- Whole log: `rumble_log.txt` (335 lines).
- **Nothing was felt (no pad).** The motors' levels went to no device.

What the log shows:
- Every item opens with `rumble page: item <n>: <Turkish> / <English> [<shape>]`. Every sound item gives exactly one
  `rumble: on (... ) via PlayDynamicForceFeedback` and one `rumble: off after N ticks (peak ...): levels 0`.
- **No level was left running** (every `on` has its `off`).
- At floor 0.12, item 1 (low 0.10) sent nothing, as designed. At floor 0.08 it ran: low 1006.4 ms (143 frames at
  142 fps). Item 10 (high 0.10) ran: high 998.3 ms (144 frames at 144 fps).
- The window had no frame cap: the page ran at 70-151 fps (70 only in the first second after loading).

**Pulses as delivered (items 19-26, 0.50 each, three pulses each):**

| item | label | delivered (three pulses) |
|---|---|---|
| 19 | low 33 ms (4 steps) | 35.1 / 33.5 / 33.1 ms (5 frames at 143-151 fps) |
| 20 | low 45 ms (5 steps = 41.7) | 46.2 / 41.4 / 42.5 ms (6 frames) |
| 21 | low 67 ms (8 steps) | 70.8 / 68.5 / 61.6 ms (9-10 frames) |
| 22 | low 90 ms (11 steps = 91.7) | 95.7 / 94.0 / 90.1 ms (13-14 frames) |
| 23 | high 33 ms | 37.3 / 36.6 / 34.1 ms (5 frames) |
| 24 | high 45 ms | 43.7 / 42.7 / 39.1 ms (5-6 frames) |
| 25 | high 67 ms | 71.6 / 69.5 / 70.4 ms (9-10 frames) |
| 26 | high 90 ms | 90.4 / 95.5 / 94.9 ms (13 frames) |

- **A log oddity, harmless:** during "play all", the `delivered` line of an item's **third** pulse carries the
  **next** item's number (for example, `delivered high 34.1 ms ... item 24` is item 23's last pulse), because the page
  has already advanced. Worth fixing in the log text: a human reading it for the owner's floors could pick the wrong
  item.
- **Alt+Tab focus loss:** not tested. Nothing could be felt, and SendKeys cannot Alt+Tab reliably.

**Stop at quit (the numbered step):**
- Item 9 (low 0.90, 1 s) was played and Esc was sent 0.15 s later. The log:
  `rumble: on (low 0.90, high 0.00) via PlayDynamicForceFeedback` → `RequestExit(0, UGameEngine::HandleExitCommand)`
  → `rumble: off after 22 ticks (peak low 0.90, high 0.00): end of play`.
- The process ended 2.3 s after the key.
- So the shell's stop runs at end of play, and the engine's own `EndPlay` writes zeros to the pad (item 15).
- **Whether a real pad keeps buzzing after the window closes is not known: no pad.**

## 5. Regression: the garden with keys

`-SunturnDemo -SunturnDemoReplay=probe_demo_replay.txt -SunturnDemoReplayKeys`: **RESULT OK**.
- 10 marks OK, events 71/71, digest `a94078ac4b25c0dc` (as round 8).
- `replay keys: 0 frames waited`.
- **No `rumble: on` line.**
- Log: `../feel_lab_roundA/garden_keys_log.txt`.

## 6. The owner's answers

Not asked: there was no pad, and the owner was not at the PC during this round.

## 7. What I would change

1. The page's `delivered` line for the third pulse in "play all" should carry the item that played it.
2. When the owner first uses the page with a pad, run the Alt+Tab check and the stop-at-quit step by hand.
3. Item 15: the engine's `EndPlay` zero uses the raw controller id. It is harmless for one player, but worth knowing
   if a second local player ever exists.
