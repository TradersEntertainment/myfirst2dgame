# Report: fix:cpp-r1 (shell verification workflow, step 1)

All 15 shell files now pass the mock compile in all 4 runs (clang++/g++, wide/format). The lint reports 0 errors and the selftest catches 13/13. The Python tests are still green. Nothing has been compiled against a real engine or with MSVC.

DISPOSITIONS
- F01 fixed: probe.json and gen_manifest.json are now parsed by the core's own reader (`Core/st_json.h`, `st::json::parse`) from the raw UTF-8 bytes. FJsonSerializer, FJsonObject and FJsonValue are no longer used, and "Json" is gone from Build.cs. Core itself was not edited.
- F02 fixed: the Slate font path in `SunturnHUD.cpp` is behind a C++20 `requires` check (`HasSlateFileFonts<FontInfoT>` / `DrawSlateText`). If either UNSURE call is missing, that branch drops out at compile time and the engine font is used; the F1 overlay and F9 report then say so. The "replace the body with return false" comment is gone.
- F03 fixed: the `EKeys::MouseWheelAxis` read is removed. The wheel uses only MouseScrollUp/Down; Tab+A/D and LB/RB still turn the hour.
- F04 fixed: `#include "UObject/UObjectGlobals.h"` added to `SunturnHUD.cpp` and `SunturnPlayerController.cpp`.
- F05 fixed: "Slate" (and "Json") removed from Build.cs. "SlateCore" stays because FSlateFontInfo needs it.
- F06 fixed: the UNSURE line `+DirectoriesToAlwaysCook=(Path="/Engine/EngineSky/VolumetricClouds")` is added to DefaultGame.ini. It is data only; if the path is wrong, a packaged build just has no clouds, and the sky rig already logs "clouds off".
- F07 rejected: the root cause is fixed by F02, so no UNSURE call can break the build any more and no owner troubleshooting entry is needed. It was owner "docs" anyway.
- F08 not done here (owner "docs", outside my write scope). Its MSVC command is copied into `native/INTEGRATION_NOTES.md`. Warning for the guide: its emergency step "move Core/ out of the module" would now break the build; `st_json.*` and `st_str.*` must stay.
- F09 fixed, two ways:
  - DefaultInput.ini: `!DebugExecBindings=ClearArray` plus `+DebugExecBindings=(Key=F3,Command="viewmode lit")` under `[/Script/Engine.PlayerInput]`, repeated under `[/Script/EnhancedInput.EnhancedPlayerInput]`. The repeat is UNSURE.
  - C++: on the first tick with a PlayerInput, `ASunturnPlayerController::PlayerTick` removes the F1/F2/F5/F9 entries from `PlayerInput->DebugExecBindings`. This sits behind a `requires` check, so if the member is private it compiles to "ini only". The result goes to the log and the F9 report.
  - F9 now takes the screenshot itself with `ExecuteConsoleCommand("shot showui")`.
- F10 fixed: the exposure bias is now -0.3 at night (was +1.2), 0.0 at blue hour (was +0.9 / +0.8), and +0.2 at dawn and dusk (was +0.4). A comment explains the sign and that the bias applies after the clamp.
- F11 fixed: the probe now uses a 300 mm virtual sensor at f/2.8, about 10 px of blur on the fore layer (by the reviewer's maths). The default in `SunturnFrame.h` matches.
- F12 fixed:
  - The camera starts at x=0 and holds the calibration framing until the first walk input (`bHasMoved`; turning the hour with Tab does not count).
  - probe.json: `start_hour` 12.5, and `"gap": [-4, 4]` on the fore and play rows (read by `ExpandRows`). I simulated the row placement: nothing lands in [-4, 4].
  - One correction to the finding: Lale starts at x=-3, not 0, so she is not in front of the board.
- F13 fixed: the director stores `GetOverallScalabilityLevel()` at BeginPlay. In a new `EndPlay` it calls `SetOverallScalabilityLevel` and `ApplyNonResolutionSettings`, only if F2 was pressed and the stored level is 0 or more. All of these are VERIFIED.
- F14 partly fixed:
  - The report now has a "graphics RHI:" line from `FApp::GetGraphicsRHI` (UNSURE, behind `requires`; the fallback text points to Saved/Logs/Sunturn.log).
  - It also has the debug-key line and the screenshot line, and the overlay shows where F9 writes its files.
  - View mode and GPU name are rejected: neither is reflected, and the screenshot shows the view mode.
- F15 fixed: the Python fixer's exact TR/EN text is in both `probe.json texts.import_missing` and the built-in defaults in `SunturnProbe.cpp`.
- Extra fix (manifest contract): the sky rig asked the manifest for enhancement "painterly", but the contract key is "painterly_post". Corrected in `SunturnSkyRig.cpp` and the comment in `SunturnAssetLibrary.h`.
- D1 done: `"EngineAssociation": "5.8"` is set in Sunturn.uproject.
- D3 done: F9 writes the report and requests a screenshot. A TR+EN notice with both paths appears 0.5 s later (so it is not in the screenshot) and stays 10 s. It includes TR/EN failure text that says what to do. The overlay always shows where F9 writes its files.

MOCK COMPILE
| file | clang/wide | clang/fmt | gcc/wide | gcc/fmt |
|---|---|---|---|---|
| SunturnAssetLibrary.cpp | PASS | PASS | PASS | PASS |
| SunturnAudio.cpp | PASS | PASS | PASS | PASS |
| SunturnCameraRig.cpp | PASS | PASS | PASS | PASS |
| SunturnDiagnostics.cpp | PASS | PASS | PASS | PASS |
| SunturnDirector.cpp | PASS | PASS | PASS | PASS |
| SunturnFiles.cpp | PASS | PASS | PASS | PASS |
| SunturnGameMode.cpp | PASS | PASS | PASS | PASS |
| SunturnHUD.cpp | PASS | PASS | PASS | PASS |
| SunturnModule.cpp | PASS | PASS | PASS | PASS |
| SunturnPlayerController.cpp | PASS | PASS | PASS | PASS |
| SunturnProbe.cpp | PASS | PASS | PASS | PASS |
| SunturnProbeSky.cpp | PASS | PASS | PASS | PASS |
| SunturnProbeUi.cpp | PASS | PASS | PASS | PASS |
| SunturnScenery.cpp | PASS | PASS | PASS | PASS |
| SunturnSkyRig.cpp | PASS | PASS | PASS | PASS |

- uht_lint: 0 errors, 8 warnings, name-collision check clean.
  - 5 are the existing gc-safety warnings on raw pointers in plain structs (by design: they are only held during a call).
  - 3 are ini lines that are UNSURE on purpose: the cloud cook line and the two EnhancedPlayerInput lines.
- Selftest: 13/13 caught. It first went to 8/13 because the sandbox copies lacked `Core/`. I fixed `selftest.sh` to copy `Core/`.
- Both sides of each `requires` check were tested in scratch:
  - Real stubs select the fallback for Slate fonts and the RHI name; static_assert confirmed for Slate.
  - Scratch stubs that declare `FSlateFontInfo(path, size)`, the Slate `FCanvasTextItem` and `FApp::GetGraphicsRHI` select the real branch and compile with -Werror on clang++ and g++. The only failure was the known clang format-mode surrogate warning, which the real script turns off.
  - A scratch stub with a private `DebugExecBindings` compiles and selects the fallback.
- An unused-helper warning that appears only in the fallback build (clang -Wunneeded-internal-declaration, MSVC C4505) was found and fixed by moving the helper into the guarded branch.
- probe.json, the contract manifest example and a file with a byte-order mark parse correctly with `st_json` (scratch g++ program).

PYTHON TESTS
Ran 47 tests in 1.793s / OK

FACTS CHANGES
Both `docs/ue_api_facts.json` (atomic write, `indent=1`, `ensure_ascii=False`, still no trailing newline) and `docs/UE_API_FACTS.md` (new section 10d, rows mirrored, section 11 counts now 756/347/20 = 1123 members and 31 ini lines). Epic pages are cached in /tmp/sunturn-fixcpp/pages/.
- `FPaths::ScreenShotDir()` VERIFIED: anchor `id="unreal.Paths.screen_shot_dir"` on the 5.8 Paths page.
- New `UPlayerInput` (`GameFramework/PlayerInput.h`, Engine), member `TArray<FKeyBind> DebugExecBindings` VERIFIED. PlayerInput page: "C++ Source: Module Engine, File PlayerInput.h", property `debug_exec_bindings (Array[KeyBind])`. C++ access level is not proven, hence the `requires` guard.
- New `FKeyBind` (same header), `FKey Key` and `FString Command` VERIFIED: KeyBind page, File PlayerInput.h, properties `key` and `command`.
- `APlayerController::PlayerInput` (`TObjectPtr<UPlayerInput>`) KNOWN: not on the Python page; used only behind `requires`.
- `FApp::GetGraphicsRHI()` UNSURE: not reflected; used only behind `requires`.
- Note on `UKismetSystemLibrary::ExecuteConsoleCommand`: the shell sends "shot showui", which is the command of Epic's own BaseInput.ini F9 binding (KNOWN).
- Notes only: `FSlateFontInfo(path, size)` and the Slate `FCanvasTextItem` are now behind `requires`; `FJsonSerializer` and `EKeys::MouseWheelAxis` are no longer used.
- ini table:
  - `[/Script/Engine.PlayerInput]` `!DebugExecBindings=ClearArray` and `+DebugExecBindings=(Key=F3,Command="viewmode lit")`: KNOWN.
  - The same two lines under `[/Script/EnhancedInput.EnhancedPlayerInput]`: UNSURE.
- Stub tooling:
  - `gen_stubs.py`: maps `GameFramework/PlayerInput.h`; PlayerController.h forward-declares UPlayerInput.
  - `uht_lint.py`: `<cstddef>` and `<string_view>` added to the allowed portable headers.
  - `selftest.sh`: copies `Core/` into the sandbox.
  - README: one line about `Core/st_json.h`.

FILES CHANGED
- Shell sources, all under /home/user/myfirst2dgame/Sunturn/Source/Sunturn/Shell/:
  - SunturnFiles.h, SunturnFiles.cpp
  - SunturnAssetLibrary.h, SunturnAssetLibrary.cpp
  - SunturnProbe.h, SunturnProbe.cpp, SunturnProbeSky.cpp, SunturnProbeUi.cpp
  - SunturnHUD.h, SunturnHUD.cpp
  - SunturnPlayerController.h, SunturnPlayerController.cpp
  - SunturnDirector.h, SunturnDirector.cpp
  - SunturnDiagnostics.h, SunturnDiagnostics.cpp
  - SunturnSkyRig.cpp, SunturnFrame.h
- Project files:
  - /home/user/myfirst2dgame/Sunturn/Source/Sunturn/Sunturn.Build.cs
  - /home/user/myfirst2dgame/Sunturn/Sunturn.uproject
  - /home/user/myfirst2dgame/Sunturn/Config/DefaultInput.ini
  - /home/user/myfirst2dgame/Sunturn/Config/DefaultGame.ini
  - /home/user/myfirst2dgame/Sunturn/Content/Sunturn/Data/probe.json
- Facts files:
  - /home/user/myfirst2dgame/docs/ue_api_facts.json
  - /home/user/myfirst2dgame/docs/UE_API_FACTS.md
- Stub tooling:
  - /home/user/myfirst2dgame/native/ue_stubs/gen_stubs.py
  - /home/user/myfirst2dgame/native/ue_stubs/uht_lint.py
  - /home/user/myfirst2dgame/native/ue_stubs/selftest.sh
  - /home/user/myfirst2dgame/native/ue_stubs/README.md
- /home/user/myfirst2dgame/native/INTEGRATION_NOTES.md: one appended entry, tag SHELL-VERIFY.

Scratch is in /tmp/sunturn-fixcpp/. No processes are left running and no git commands that change state were run.

UNSURE DEPENDENCIES
1. `FSlateFontInfo(const FString&, float)` and `FCanvasTextItem(Pos, FText, const FSlateFontInfo&, Color)`.
   - Fallback: the `requires` check is false, the branch is compiled out, and every text uses `GEngine->GetLargeFont()`, which has Turkish letters.
   - The owner would see the engine font instead of the TTF fonts. Overlay and report say "engine font (this engine build has no Slate font-file API)".
2. `FApp::GetGraphicsRHI()`.
   - Fallback: the report line becomes "graphics RHI: not available in this engine build - search Saved/Logs/Sunturn.log for "RHI"".
3. `APlayerController::PlayerInput` / `UPlayerInput::DebugExecBindings` access level.
   - Fallback: only the ini clears the bindings.
   - If the ini also fails, F1/F2/F5 switch view modes again (F3 restores), and F9 writes two screenshots. The report says "list not reachable in this engine build", or "removed [..] left [..]" when it worked.
4. The DefaultInput.ini lines under the EnhancedPlayerInput section: harmless if redundant.
5. The cloud cook path: if wrong, a packaged build has no clouds. Editor and PIE are unaffected.

SPEC QUESTIONS
1. F01's preferred fix ties the shell to `Core/st_json.{h,cpp}` and `st_str.*` earlier than TECH_SPEC 9.2 foresaw. Core was already compiled by UBT, so this adds no new compile risk. It does remove the "move Core/ out" escape hatch from F08. Is depending on Core's foundations now acceptable to you? The alternative was promoting `FJsonSerializer::Deserialize` to KNOWN without evidence.
2. `requires`-based detection (C++20, which TECH_SPEC 9.1 already mandates) is now the shell's pattern for UNSURE engine API: 3 places. Please confirm it as policy.

REMAINING RISKS (most likely first)
1. MSVC- or UBT-specific diagnostics that g++/clang cannot show: for example C4996 deprecation on the legacy Slate path constructor (a warning, not an error), or warning levels on the Core `.cpp` files that have never seen cl.exe.
2. Whether DefaultInput.ini's ClearArray reaches the Enhanced Input player-input defaults. The C++ guard covers it if `PlayerInput` is public. Visible symptom: wireframe on F1, fixed with F3. The report shows the result.
3. `shot showui` behaviour inside PIE (showui with Slate) and the exact screenshot folder name. The report gives `FPaths::ScreenShotDir()`.
4. The wheel may not register through `WasInputKeyJustPressed(MouseScrollUp/Down)` on some versions. Tab+A/D and LB/RB still work.
5. Exposure and depth-of-field values are hand calculations; only the owner's screenshot will confirm them. The previz (pipeline/, not my scope) must use the same 300 mm / f2.8 to stay consistent with TECH_SPEC 8.
6. gen_manifest.json is written by Python `json.dumps` with the default `allow_nan`. A NaN in `bounds_cm` would make the strict `st_json` parser reject the whole manifest, so every asset would show as a placeholder and the overlay would say "manifest: INVALID (not valid JSON ...)". The fix would be on the Python side: `allow_nan=False`.
7. Owner-guide items for step 1b (not my scope):
   - Press F9 before touching any key for the calibration shot.
   - Press F3 if the picture turns wireframe, flat or green/red.
   - Do not move Core/ out of the module.
