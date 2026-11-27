# Report: gate:round-1 (shell verification workflow, step 1)

**Verdict:** ship

## Summary

The fixed tree can go to the owner. I found no blocker and no major issue; 6 minor items remain, all docs or small follow-ups. Nothing has been compiled by real Unreal or MSVC, so the owner's PC is the first real compile.

What I ran myself:
- `native/mock_compile.sh`: all 15 shell files pass in all 4 runs (clang++ and g++, wide and format), 60 PASS in total. The lint reports "uht_lint: 0 error(s), 8 warning(s)" and the script ends with "mock_compile: all passed". The 8 warnings are expected: 5 gc-safety notes about raw pointers held for one call, and 3 ini lines marked UNSURE on purpose.
- `native/mock_compile.sh --selftest`: "selftest: 13 / 13 injected errors caught".
- `/opt/sunturn/venv/bin/python pipeline/tests/test_setup.py`: "Ran 47 tests ... OK".
- 6 mutations of my own on copies under /tmp/sunturn-gate/mut, none of them already in selftest.sh. All were caught:
  - putting back the `EKeys::MouseWheelAxis` read;
  - calling `FSlateFontInfo(path, size)` outside its `requires` check;
  - calling `FApp::GetGraphicsRHI()` outside its check;
  - removing the KismetSystemLibrary include from the director;
  - passing a string to `SetOverallScalabilityLevel`;
  - passing a float to `%d` (caught in format mode only, which is the intended design).

Harness honesty:
- I checked 25 engine members across 15 classes: stub declaration against the facts entry and against Epic's 5.8 Python pages, which I fetched fresh into /tmp/sunturn-gate/pages. Classes covered: PlayerInput, KeyBind, Paths, GameUserSettings, KismetSystemLibrary, PlayerController, PostProcessSettings, DirectionalLight, SkyLight, height fog, instanced static mesh, AudioComponent, CameraComponent, HUD and Actor.
- I found no catch-all templates and no "accept anything" overloads. The only variadic functions are `Printf` and `UE_LOG`, and both check their argument types.
- UNSURE members appear in the stubs only as comments. The stub `FSlateFontInfo` has no constructors, so the unguarded call correctly fails.
- The new facts entries have evidence from Epic's pages. Two do not: `APlayerController::PlayerInput` (KNOWN) and `FApp::GetGraphicsRHI` (UNSURE). The shell reaches both only behind a `requires` check.

Fixes:
- **F01–F06 and F09–F21:** I read each fix in the code. All are real, complete, and add no new engine API outside the facts.
  - F01: JSON is now read by `Core/st_json`. I tested it with a scratch program: it accepts a byte-order mark, exponents, -0.0 and Turkish UTF-8.
  - F02, F14, F09: the `requires` checks are template-dependent, so the shell compiles on either branch.
  - F11: I recomputed the blur myself with a focal length of about 385 mm: 10 px on the fore layer, 12 px mid, 21 px far at 1920 wide.
  - F12: nothing in the rows lands on the calibration objects. Lale starts at x = −3, next to the axes gizmo, not in front of the board.
  - F19: `git check-ignore` confirms the `.tmp` file is ignored.
- **Rejections:** I agree with the F07 rejection (F02 removed the root cause) and the F14 partial rejection (GPU name and view mode are not reflected).
- **F08 (docs):** still open. The guide must not suggest moving `Core/` out of the module now.

Other checks:
- **UHT and MSVC pass:** every `.generated.h` is the last include. The new members are plain, non-reflected fields. `EndPlay` matches the engine signature, and `Engine/EngineTypes.h` is the right header for `EEndPlayReason`. No Windows macro (near, far, min, max, ERROR) collides with names in the Core headers the shell includes.
- **Project files:** I read Build.cs, both Target.cs files, the .uproject and the three ini files in full. Nothing is wrong.
- **Manifest contract:** what the Python setup writes and what `SunturnAssetLibrary.cpp` reads match field by field and type by type, including the enhancement key `painterly_post`.
- **On-screen paths and log phrases:** they all match what the code writes (SunturnSetup.log, SunturnDiagnostics.txt, the screenshot folder from `FPaths::ScreenShotDir()`, and the exact phrase 'Sunturn setup finished').

What still worries me, in order:
1. MSVC-only diagnostics, in the shell or in the Core files that UBT compiles too.
2. Which branch the `requires` checks take on 5.8. Only behaviour differs; both branches compile.
3. The exposure and depth-of-field numbers are still hand calculations.
4. The owner may press Play while the first import is still running.
5. A NaN in the manifest would make the strict reader reject it (I confirmed the parser rejects NaN, and Python's `json.dumps` can write it).

I wrote /home/user/myfirst2dgame/docs/SHELL_PROBE_STATUS.md. It covers what the owner should see and which keys to press, every command above with its result, what could not be verified, 9 ranked risks with the symptom the owner would see and our fix, and exactly what to send back. Scratch files are in /tmp/sunturn-gate/. No repo file other than that doc was changed, and no state-changing git command was run.

## Findings (6)

### 1. [minor · confidence high · owner python] Manifest can contain NaN, which the strict core JSON reader rejects as a whole

- **Where:** `Sunturn/Content/Python/sunturn_setup/fileio.py:32`
- **Detail:** `json.dumps(data, indent=2, ensure_ascii=False, sort_keys=False)` uses the default `allow_nan=True`, so a non-finite value (for example in `bounds_cm`) is written as `NaN`. I compiled `st::json::parse` in /tmp/sunturn-gate/jt/t.cpp. It rejects `{"a":NaN}` with "unexpected character". SunturnAssetLibrary then treats the whole manifest as invalid and every asset becomes a placeholder. This is unlikely (bounds come from real meshes), but the failure would hide everything.
- **Suggested fix:** Pass `allow_nan=False` in write_json_atomic and catch the ValueError as a write error. In discover.describe_mesh, replace non-finite bounds with 0.0 and log a warning.

### 2. [minor · confidence low · owner docs] Setup keeps importing while a PIE session runs; this is unverified

- **Where:** `Sunturn/Content/Python/sunturn_setup/runner.py:262`
- **Detail:** The Slate post-tick callback keeps running during Play-in-Editor, so `_phase_import` keeps starting Interchange and SoundFactory imports. Some editor asset operations are restricted or deferred during PIE. Nothing here can show whether imports still complete. The intermediate manifests and the F5 hint invite the owner to press Play early.
- **Suggested fix:** In docs/KURULUM.md, tell the owner to wait for 'Sunturn setup finished' before the first Play. Later, the runner can skip starting new jobs while PIE is active (for example via a VERIFIED is-in-PIE query), after checking the API.

### 3. [minor · confidence medium · owner cpp] F2 quality restore is skipped when the editor's scalability is custom (-1)

- **Where:** `Sunturn/Source/Sunturn/Shell/SunturnDirector.cpp:148`
- **Detail:** EndPlay restores only when `StartScalabilityLevel >= 0`. `GetOverallScalabilityLevel()` returns -1 when the scalability groups differ. That is common after the editor auto-detects settings or the user changes one group. In that case, pressing F2 in PIE still leaves the editor viewport at the last F2 level after Stop. This is the residue of the F13 fix.
- **Suggested fix:** Store and restore all groups with `Scalability::GetQualityLevels()` / `Scalability::SetQualityLevels()` (Engine, Scalability.h) once that API is added to the facts. Until then, mention it in the guide: after F2 testing, set Settings > Engine Scalability back.

### 4. [minor · confidence medium · owner docs] F08 still open: no MSVC check of Core, and the guide must not offer the 'move Core out' escape hatch

- **Where:** `docs/KURULUM.md:1`
- **Detail:** UBT compiles every Core .cpp into the module, and the shell now needs Core/st_json and st_str (F01). The F08 emergency step (move Core/ out of Source/Sunturn) would now break the build. Core has never been built with cl.exe. The MSVC command is recorded only in native/INTEGRATION_NOTES.md.
- **Suggested fix:** Keep KURULUM free of any 'move Core' advice. Its troubleshooting row for Derle.bat errors ('send SunturnBuild.log') is the right recovery. Optionally add a windows-2022 CI job that runs the cl /W4 /permissive- command from INTEGRATION_NOTES.md.

### 5. [minor · confidence high · owner docs] Handoff report still quotes the old import timeouts (F20 remainder)

- **Where:** `docs/handoff/reports/shell__shell_python-setup.md:31`
- **Detail:** Lines 31-32 say '10 s / 20 ticks' and 'Interchange async: 180 s / 600 ticks', and line 95 has the same 10 s / 20 ticks example. config.py and docs/SETUP_SCRIPT.md now say SYNC_NOTHING 10 s / 200 ticks and ASYNC 180 s / 60 ticks.
- **Suggested fix:** Update the three numbers in the report, or add a note that docs/SETUP_SCRIPT.md is authoritative.

### 6. [minor · confidence high · owner docs] Calibration screenshot will differ from cal_scene_expected.jpg in non-geometric ways

- **Where:** `Sunturn/Content/Sunturn/Data/probe.json:1`
- **Detail:** Lale (x=-3, z=0) and Lokum (about x=-4.1) stand just left of the axes gizmo at x=-2.5. A lantern sits at x=6. The shot also has a backdrop plane, scenery rows outside the x in [-4,4] gap, a sky atmosphere, fog and clouds, and noon sun at hour 12.5. The reference has none of these and uses flat overcast light. The geometry should match within a few px; colours and extra objects will not.
- **Suggested fix:** State in the owner guide and in the reviewer checklist to compare board, gizmo and cube positions and sizes only. Optionally hide Lale and Lokum until the first input.
