# Shell probe status (release gate, round 1)

Written 2026-11-27 by the release-gate review of the Unreal shell probe after the fix pass.
It describes the tree as it is now (HEAD 67a83d4 plus the working tree at review time).
Baseline before all verification work: commit 7a670ed.

**Verdict: fit to hand over.** No open blocker or major finding. Six minor items are listed at
the end. None of them stops the build or the first Play. Nothing here has been compiled by a
real Unreal Engine or by MSVC: the owner's PC is the first real compile.

---

## 1. What the probe is

The probe is a small, temporary Unreal scene. It is spawned entirely by C++ at runtime on the
engine's empty `/Engine/Maps/Entry` map. Its only job is to show, in one picture plus one text
file, whether the C++ shell (`Sunturn/Source/Sunturn/Shell/`) and the editor-time Python setup
(`Sunturn/Content/Python/`) work on a real engine. It has no game logic: the portable core
(`Core/`) is not driven yet. The shell uses only two core files (`st_json`, `st_str`) to read
JSON.

Parts:
- **Editor Python setup** (`init_unreal.py` → `sunturn_setup`). It runs by itself after the
  editor finishes loading, editor only. It imports 3 calibration meshes
  (`SourceAssets/meshes/cal/*.glb`) and 239 sounds, writes
  `Content/Sunturn/Data/gen_manifest.json`, and builds two optional materials. It logs to the
  Output Log and to `Saved/Logs/SunturnSetup.log`. The last line is
  `Sunturn setup finished: N meshes, M sounds, K errors`. Import order: meshes, then the three
  probe sounds, then the rest. An intermediate manifest is written after the meshes, after the
  probe sounds and every 25 other sounds. A progress line appears at least every 5 s. No
  progress window opens.
- **C++ shell**: game mode, director, player controller (key polling), canvas HUD, sky rig
  (sun, moon, sky atmosphere, sky light, height fog, volumetric clouds, post process), camera
  rig (perspective, auto exposure, depth of field), instanced scenery, audio.
- **Data**: `Content/Sunturn/Data/probe.json` holds the layout and the TR/EN texts.

### What the owner should see on the first Play (PIE), before touching any key

- Reference picture: `previews/assets/cal/cal_scene_expected.jpg` (1280×720, Blender). Compare
  **positions and sizes**, not colours. The reference is flat overcast light; Unreal shows
  noon sun (start hour 12.5), a blue sky, fog and clouds.
- At the centre, the **calibration board** "ÖN · FRONT", with its colour chart, grey ramp,
  Turkish glyph line and an emissive square.
- To the left, the **axes gizmo**: red +X to the right, green +Y up, blue +Z into the screen.
  Unlike the reference, **Lale** (a 1.25 m indigo cylinder with a round head and a straw hat)
  stands just left of the gizmo at x = −3. **Lokum** stands about 1 m further left.
- To the right, the **row of calibration cubes** receding into the distance at z = −3, 0, 4,
  12 and 40 m.
- Scenery rows of simple shapes in front of and behind the play line, with an **empty gap**
  around x ∈ [−4, 4] so the calibration objects stay uncovered. A lantern at x = 6, a long
  ground strip, and a backdrop plane 200 m away.
- **Depth of field**: the nearest scenery row is visibly soft (about 10 px at 1920 wide) and the
  far backdrop is soft too. The board is sharp.
- **HUD** (canvas): the title "SUNTURN · GÜNDÖNDÜ", a Turkish glyph test line, a handwritten
  line, the hour, and the TR+EN help lines. TTF fonts are used if this engine has the Slate
  font-file API. Otherwise the engine font is used, and F1 / F9 say which.
- If the import has not finished: **pink placeholder boxes** and a TR+EN panel. It says to wait
  for `Sunturn setup finished`, then press F5 or Stop and Play.
- The camera holds the calibration framing (x = 0) until the first A/D (or stick) input.
  Turning the hour does not move it.

### Keys

| Key | Effect |
|---|---|
| A / D (← / →, left stick) | walk; the camera starts following from the first step |
| Shift | hurry |
| Tab + A/D, mouse wheel, LB / RB | turn the hour (day ↔ night). The hour can be turned without walking, so the calibration framing stays. |
| F1 | info overlay: fps, hour, loaded / missing asset counts, fonts, where F9 writes, last log lines |
| F2 | cycle quality (scalability levels, Lumen on/off). Restored on Stop. |
| F5 | reload `probe.json` and `gen_manifest.json` (use after the setup finishes) |
| F9 | write `Saved/SunturnDiagnostics.txt` **and** take a screenshot (`shot showui`). A TR+EN notice with both paths appears 0.5 s later, so it is not in the screenshot, and stays 10 s. |
| F3 | engine key kept on purpose: back to the normal lit view if the picture ever turns wireframe, flat or green/red |

The engine's own debug keys (F1 wireframe, F2 unlit, F5 shader complexity, F9 screenshot) are
cleared in two places: by `Config/DefaultInput.ini` and again at runtime by the player
controller. The F9 report has a line `engine debug keys: removed [...] left [...]` that says
what happened.

---

## 2. What was verified here, and how

All of this was run on this Linux machine by the gate reviewer, on the tree as it is now.

| Check | Command | Result |
|---|---|---|
| Mock compile, 15 shell .cpp × {clang++, g++} × {wide TCHAR, printf-format} | `native/mock_compile.sh` | all 60 PASS. uht_lint `0 error(s), 8 warning(s)`. The warnings are 5 by-design gc-safety notes on raw pointers held for one call, and 3 ini lines that are UNSURE on purpose (the cloud cook path and 2 EnhancedPlayerInput lines). `mock_compile: all passed` |
| Harness self-test | `native/mock_compile.sh --selftest` | `selftest: 13 / 13 injected errors caught` |
| Python setup package against the fake `unreal` module | `/opt/sunturn/venv/bin/python pipeline/tests/test_setup.py` | `Ran 47 tests ... OK` |
| Six extra mutations of my own on copies under `/tmp/sunturn-gate/mut/` (none of them in selftest.sh) | `/tmp/sunturn-gate/mut.sh` | all caught: re-adding `EKeys::MouseWheelAxis`; calling `FSlateFontInfo(path, size)` outside its guard; calling `FApp::GetGraphicsRHI()` outside its guard; removing `Kismet/KismetSystemLibrary.h` from SunturnDirector.cpp; passing a string to `SetOverallScalabilityLevel`; a `float` for `%d` (caught in format mode only, as designed) |
| Stub honesty audit | stubs in `native/ue_stubs/include` vs `docs/ue_api_facts.json` vs Epic's 5.8 Python reference pages (cached in `/tmp/sunturn-gate/pages/`) | 25 members in 15 classes match: PlayerInput.DebugExecBindings, KeyBind.Key/Command, Paths.ScreenShotDir/ProjectContentDir/ProjectSavedDir, GameUserSettings (4), KismetSystemLibrary.ExecuteConsoleCommand, PlayerController.WasInputKeyJustPressed/GetInputAnalogKeyState, PostProcessSettings (4), DirectionalLight.SetAtmosphereSunLight, SkyLight real-time capture, HeightFog.SetVolumetricFog, ISM.AddInstance, AudioComponent.FadeIn, CameraComponent.SetFieldOfView, HUD.DrawHUD, Actor.EndPlay. No catch-all templates or accept-anything overloads were found; the only variadics are Printf / UE_LOG, and they carry a type check. UNSURE members are left undeclared (as comments only). New facts entries have Python-page evidence, except `APlayerController::PlayerInput` (KNOWN) and `FApp::GetGraphicsRHI` (UNSURE). The shell reaches both only behind a compile-time `requires` check. |
| Core JSON reader on manifest-shaped input | scratch program `/tmp/sunturn-gate/jt/t.cpp` (g++) | Accepts a BOM, exponents, `-0.0` and Turkish UTF-8 plus `\u` escapes. Rejects `NaN` and `Infinity` (see minor item M1). |
| Manifest contract, writer vs reader | read `sunturn_setup/manifest.py`, `runner.py`, `discover.py`, `materials.py` against `Shell/SunturnAssetLibrary.cpp` | Match. `version` int → read as number. `engine_version` / `generated_at` strings. `meshes.<id>.path` string, `slots` string list (objects also accepted), `bounds_cm` 6 numbers (written, not read: the shell measures the mesh itself). `audio.<id>.path`. `enhancements.<name>.{ok bool, path string}`. `errors` string list. The enhancement key `painterly_post` is now the same on both sides. The file is `Content/Sunturn/Data/gen_manifest.json` on both sides. |
| Paths named on screen vs paths written | probe texts, Diagnostics, Director, `config.py` | `Saved/Logs/SunturnSetup.log` (Python `log_path`) ✓. `Saved/SunturnDiagnostics.txt` ✓. Screenshots go to `FPaths::ScreenShotDir()`, which is printed in full, so a folder name such as `WindowsEditor` need not be guessed ✓. `'Sunturn setup finished'` is the exact Python summary prefix ✓. `Saved/Logs/Sunturn.log` is the editor log for a project named Sunturn ✓. |
| Each fix (F01–F21) | read the diffs `git diff 7a670ed -- <path>` | See section 2.1 |

### 2.1 Fix-by-fix result

- **F01** JSON via `Core/st_json` – real and complete. No engine JSON is left in the shell. The
  Json module is gone from Build.cs. Consequence: Core is now required, so do not move `Core/`
  out of the module.
- **F02/F07** Slate fonts behind a template `requires` check. Both branches were tested by the
  fixer. I confirmed that the unguarded call fails against the stubs. Correct design.
- **F03** wheel axis removed. **F04** includes added. **F05** Slate/Json dropped (SlateCore
  stays, still needed).
- **F06** cloud cook line added (UNSURE, data only, packaging only).
- **F09** ini ClearArray (KNOWN) + EnhancedPlayerInput copy (UNSURE, harmless) + runtime removal
  behind `requires`. F9 takes its own screenshot.
- **F10** night bias −0.3, blue hour 0, dawn/dusk +0.2. Sign convention documented.
- **F11** 300 mm sensor at f/2.8. Recomputed: focal length ≈ 385 mm; blur ≈ 10 px (fore), 12 px
  (mid), 21 px (far) at 1920 wide. Matches the claim.
- **F12** camera holds x = 0 until the first walk input; `start_hour` 12.5; `gap: [-4, 4]` on
  three rows. Checked: nothing in those rows lands inside the board / cube / axes area. Lale
  (x = −3) stands beside the axes, not in front of the board.
- **F13** restore on EndPlay, only when the start level was a single overall level (see M3).
- **F14** RHI line (guarded), debug-key line, screenshot line. The rejection of the GPU name and
  view mode holds: neither is reflected, and the screenshot shows the view mode.
- **F15** exact log phrase in both texts. **F16/F17/F18/F20/F21** confirmed in code and covered
  by new tests.
- **F19** `.gitignore` now `gen_manifest.json*`; `git check-ignore` confirms the `.tmp` is
  ignored.
- **F08** (docs) still open in the guide: see M4. The F07 rejection holds.

---

## 3. What could NOT be verified here

- Any real Unreal compile: UHT, UBT, MSVC 14.44 with Unreal's warning set. The stubs model only
  the facts file.
- That the **Core** `.cpp` files (compiled into the module by UBT) are clean under cl.exe with
  `/W4 /permissive-` and shadow warnings as errors. They are clean under g++/clang with
  `-Wshadow -Wconversion -Wundef -Wpedantic`, and they use no `#if`.
- Which branch each `requires` check picks on 5.8: Slate font-file API, `FApp::GetGraphicsRHI`,
  public `PlayerInput->DebugExecBindings`. Either branch compiles; only the behaviour differs.
- Runtime behaviour: lighting levels, exposure, DOF look, `shot showui` inside PIE, ini array
  clearing for the Enhanced Input player-input class, Interchange / SoundFactory imports, OGG
  support, and the asset registry seeing fresh in-memory sounds without a rescan.
- Whether the Python setup can import while a PIE session is running (see risk 5).

---

## 4. Remaining known risks, most likely first

| # | Risk | What the owner would see | Our fix |
|---|---|---|---|
| 1 | An MSVC/UBT-only diagnostic in a shell or Core file (for example a shadowing warning treated as an error, a deprecation that became an error, or an include that the stubs model differently) | Build fails; Visual Studio / `Saved/Logs/SunturnBuild.log` names a file and an error code (C2xxx / C4xxx) | Read the first error, patch that line, send a new zip. Usually a one-line change. |
| 2 | The Slate font-file API is missing or draws nothing on 5.8 | Engine font instead of the TTF fonts. F1/F9 say "engine font (this engine build has no Slate font-file API)" or "TTF drew nothing". | Import the TTFs as UFont assets in the Python setup, and draw with the KNOWN `FCanvasTextItem(Pos, FText, const UFont*, Color)`. |
| 3 | Engine debug keys still active (ini not applied and member not reachable) | F1 → wireframe, F2 → unlit, F5 → green/red. F3 brings the lit view back. The F9 report line says "list not reachable" or shows F1/F2/F5 under "left". | Move the shell keys to F6/F7/F8, or clear the bindings another way. |
| 4 | Exposure / DOF hand calculations are off | Night too dark or too bright; foreground not soft or too soft | Retune the numbers from the screenshots and the report (bias, EV clamp, sensor size). |
| 5 | The owner presses Play while the first import is still running, and imports stall or fail during PIE | Pink boxes, silence, `SunturnSetup.log` shows timeouts | Tell the owner to wait for `Sunturn setup finished` before the first Play. Later, the setup can pause while PIE runs. |
| 6 | Fresh SoundWaves are not visible to the registry without a rescan | First launch is slower (rescan every 10th poll); in the worst case `timed out ... (no SoundWave found ...)` per sound | Increase the rescan frequency, or use the import task's object paths only. |
| 7 | The engine cannot import OGG | After 2 OGG failures: "the remaining .ogg files are skipped - ship .wav twins". No ambience in the probe. | Ship WAV twins of the two ambience beds. |
| 8 | Screenshot not written in PIE | The F9 notice appears but no new `ScreenShot*.png` | Owner uses Win+Shift+S; we switch to `HighResShot 1`. |
| 9 | Packaged build has no clouds (cook path wrong) | Only in a packaged build; PIE is fine | Fix the cook path. |

---

## 5. What the owner should send back

1. **If the build fails:** `Sunturn/Saved/Logs/SunturnBuild.log` (from `Derle.bat`). With Visual
   Studio, instead copy the first error from the Error List / Output window. Nothing else is
   needed.
2. **If the editor opens:** `Sunturn/Saved/Logs/SunturnSetup.log`, after the Output Log shows
   `Sunturn setup finished`.
3. **Day screenshot:** press Play, click into the view, do **not** walk, press **F9**. The PNG
   is in the folder the F9 notice and report name (normally
   `Sunturn/Saved/Screenshots/WindowsEditor/`).
4. **Night screenshot:** without walking, hold Tab and press A or D (or use the wheel) until it
   is night, then press **F9** again.
5. `Sunturn/Saved/SunturnDiagnostics.txt` (rewritten on every F9; the last one is enough).
6. If anything looked wrong (wireframe, black, pink boxes, no text): one sentence on what was
   seen, plus `Sunturn/Saved/Logs/Sunturn.log`.

---

## 6. Minor items still open (none blocks hand-over)

- **M1** (Python). `fileio.write_json_atomic` uses `json.dumps` with the default `allow_nan`. A
  NaN in `bounds_cm` would produce `NaN` in the manifest. The strict core reader then rejects
  the whole file and every asset shows as a placeholder ("manifest: not valid JSON"). Fix: pass
  `allow_nan=False` and replace non-finite bounds with 0 in `discover.describe_mesh`.
- **M2** (docs/Python). The setup keeps importing while PIE runs. Whether that works is
  unverified. The guide should say to wait for `Sunturn setup finished` before the first Play.
- **M3** (C++). F2 restore happens only when `GetOverallScalabilityLevel()` returned 0..4 at
  BeginPlay. If the editor's scalability is "custom" (−1), F2 changes stay in the editor
  viewport after Stop. Fix later with `Scalability::GetQualityLevels / SetQualityLevels`, or by
  noting it in the guide.
- **M4** (docs). F08: the guide must never suggest moving `Core/` out of the module, which
  would now break the build. An MSVC check of Core (a GitHub Actions windows-2022 job, command
  in `native/INTEGRATION_NOTES.md`) is still the robust fix.
- **M5** (docs). `docs/handoff/reports/shell__shell_python-setup.md` still quotes the old
  timeouts (180 s / 600 ticks, 10 s / 20 ticks). The code and `docs/SETUP_SCRIPT.md` say
  180 s / 60 ticks and 10 s / 200 ticks.
- **M6** (docs). The calibration screenshot will show Lale and Lokum just left of the axes
  gizmo, plus the sky, fog, scenery rows and a lantern. None of these is in
  `cal_scene_expected.jpg`. The guide should say to compare the board, gizmo and cubes only.
