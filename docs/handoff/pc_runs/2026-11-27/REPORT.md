# PC build run, 2026-11-27 (owner's Windows 11 PC)

First real Unreal Engine + MSVC compile of the Sunturn shell and Core, and first editor launch.
Files here: `SunturnBuild-first.log` (first build), `SunturnBuild-final.log` (last build),
`SunturnSetup.log` (editor Python setup). All complete (none was large enough to trim); the
owner's profile path is replaced with `%USERPROFILE%`.

## 1. Result in one paragraph

The **first build succeeded** (exit 0) with **0 errors and 1 warning** (C4996, deprecated
`FSlateFontInfo(FString, float)`). I fixed the warning (commit `80e775f`); the second build
is **0 errors, 0 warnings**. The editor opened and the Python setup finished in 46 s:
`Sunturn setup finished: 3 meshes, 239 sounds, 0 errors`. No Core file needed any change.

## 2. Machine

| Item | Value |
|---|---|
| Engine | **5.8.4**, Changelist 58902052 (CompatibleChangelist 55116800), `++UE5+Release-5.8`, at **`D:\Epic Games\UE_5.8`** (not `C:\Program Files\...`). Launcher manifest: `bIsIncompleteInstall` false. |
| Visual Studio 2022 Community | 17.14.37906.3, toolsets: MSVC 14.44.35207 |
| Visual Studio 2026 Community | 18.12.12412.261, toolsets: MSVC 14.52.37025 |
| Toolchain UBT chose | `Using Visual Studio 14.44.35230 toolchain (...\2022\Community\VC\Tools\MSVC\14.44.35207) and Windows 10.0.22621.0 SDK` — VS 2022, chosen by UBT on its own. No forcing switch was needed. |
| Other UBT facts | `Using EngineIncludeOrderVersion.Unreal5_8`; adaptive non-unity via `git status`; UBA local executor; 8 parallel processes (8 physical / 16 logical cores). |
| Editor before build | No Unreal Editor was running. |

## 3. Builds

| # | What | Result | Time |
|---|---|---|---|
| 1 | Full build from nothing (makefile creation, UHT, 15 shell + 28 Core `.cpp`, link) — 49 actions | Succeeded, 1 warning | **134 s** wall (UBT: 133.4 s) |
| 2 | Incremental after the HUD fix (1 file) | Succeeded, 0 warnings | **17 s** wall (UBT: 16.4 s) |

Build iterations used: 2 of the 12 allowed.

### Error classes
None. MSVC 14.44 with Unreal's warning set accepted every shell and Core file on the first try.

### Distinct warnings in our files
- **C4996** (deprecation), first build only:
  `SunturnHUD.cpp(72,34): warning C4996: 'FSlateFontInfo::FSlateFontInfo': Use constructor with FCompositeFont instead. - Please update your code to the new API before upgrading to the next release, otherwise your project will no longer compile.`
  Cause: `FSlateFontInfo(const FString&, float, ...)` is `UE_DEPRECATED(5.6, ...)`.
  **Fixed** (commit `80e775f`): new helper `MakeFileFontInfo<FontInfoT>(Path, Points)` builds
  `FontInfoT(MakeShared<FStandaloneCompositeFont>(NAME_None, Path, EFontHinting::Default, EFontLoadingPolicy::LazyLoad), Points)`
  — exactly what the deprecated constructor did inside the engine
  (`LegacySlateFontInfoCache.cpp:88`), minus the engine's own per-path cache (the HUD already
  caches per font key). Added `#include "Fonts/CompositeFont.h"`. The `requires` check now
  tests this construction instead of the deprecated one. Font paths are already absolute
  (`FPaths::ConvertRelativePathToFull`, SunturnHUD.cpp:123), so the legacy content-dir
  fallback is not needed.

## 4. The three `requires` checks — all take the "available" branch

| Check | Engine declaration | Access | Branch |
|---|---|---|---|
| Slate font-file fonts (`SunturnHUD.cpp`) | `FSlateFontInfo(const FString& InFontName, float InSize, EFontHinting InHinting = EFontHinting::Default, const FFontOutlineSettings& InOutlineSettings = FFontOutlineSettings())` — `Runtime/SlateCore/Public/Fonts/SlateFontInfo.h:246`, deprecated 5.6 (line 245). Now replaced by the composite-font constructor, line 227. | public | **true** — proven by the compiler: the C4996 warning was emitted from inside the `if constexpr` true branch (line 72) |
| `FApp::GetGraphicsRHI` (`SunturnDiagnostics.cpp`) | `static CORE_API FString GetGraphicsRHI();` — `Runtime/Core/Public/Misc/App.h:104` | public | **true** (from the header; returns `FString`, so `FString Name(AppT::GetGraphicsRHI())` is fine) |
| `PlayerInput->DebugExecBindings` (`SunturnPlayerController.cpp`) | `APlayerController::PlayerInput`: `UPROPERTY(Transient) TObjectPtr<UPlayerInput> PlayerInput;` — `Runtime/Engine/Classes/GameFramework/PlayerController.h:370`, under `public:` (line 266). `UPlayerInput::DebugExecBindings`: `UPROPERTY(config, EditAnywhere, Category = "Input") TArray<struct FKeyBind> DebugExecBindings;` — `GameFramework/PlayerInput.h:467`, under `public:` (line 464) | public / public | **true** (from the headers) |

MSVC handled all three requires-expressions without hard errors; no detection had to be replaced.
Runtime confirmation of the last two will come from the F9 report lines.

## 5. Engine facts learned (for docs/UE_API_FACTS.md and the stub generator)

1. `FSlateFontInfo(const FString&, float, EFontHinting = Default, const FFontOutlineSettings& = {})` exists in 5.8.4 but is `UE_DEPRECATED(5.6, "Use constructor with FCompositeFont instead.")` — `SlateCore/Public/Fonts/SlateFontInfo.h:245-246`. Same for the `FName`, `ANSICHAR*`, `WIDECHAR*` overloads (lines 256, 266, 276; check their deprecation attributes before use). Mark DEPRECATED; stubs should declare it `[[deprecated]]` or not at all.
2. `FSlateFontInfo(TSharedPtr<const FCompositeFont> InCompositeFont, const float InSize, const FName& InTypefaceFontName = NAME_None, const FFontOutlineSettings& InOutlineSettings = FFontOutlineSettings())` — `SlateFontInfo.h:227`, `SLATECORE_API`, public. VERIFIED (compiles).
3. `struct FStandaloneCompositeFont : public FCompositeFont, public FGCObject` with `FStandaloneCompositeFont(const FName& InFontName, FString InFontFilename, const EFontHinting InHinting, const EFontLoadingPolicy InLoadingPolicy)` — `SlateCore/Public/Fonts/CompositeFont.h:494, 502`. VERIFIED (compiles). Header `Fonts/CompositeFont.h`, module SlateCore.
4. The engine's legacy font path does `MakeShared<FStandaloneCompositeFont>(NAME_None, Path, Hinting, EFontLoadingPolicy::LazyLoad)` — `SlateCore/Private/Fonts/LegacySlateFontInfoCache.cpp:88`; relative paths are tried against `ProjectContentDir`, then `EngineContentDir` (lines 64-77).
5. `static CORE_API FString FApp::GetGraphicsRHI();` — `Core/Public/Misc/App.h:104`, public. VERIFIED (header). Upgrade from UNSURE.
6. `APlayerController::PlayerInput` is `TObjectPtr<UPlayerInput>`, public — `Engine/Classes/GameFramework/PlayerController.h:370`.
7. `UPlayerInput::DebugExecBindings` is `TArray<FKeyBind>`, public, `UPROPERTY(config, EditAnywhere)` — `PlayerInput.h:467`.
8. Everything else the shell uses compiled as written against 5.8.4 with MSVC 14.44 — so every API the shell calls outside the three guards is effectively VERIFIED for 5.8.4.
9. Build environment: UBT 5.8.4 prefers VS 2022 / MSVC 14.44.35207 even with VS 2026 (MSVC 14.52) installed; Windows SDK 10.0.22621.0; `EngineIncludeOrderVersion.Unreal5_8`.
10. Import layout (Python `assettools_default`, which runs Interchange in 5.8): a glTF named `X` imported to `/Game/Sunturn/Gen/Meshes/X` lands at `/Game/Sunturn/Gen/Meshes/X/X/StaticMeshes/X`, with sibling folders `Materials/` (one material per glTF material, named after it) and `Textures/`.
11. `SoundFactory` formats on 5.8.4: `wav, aif, aiff, ogg, flac, opus, mp3` (logged by the setup). OGG imports work.

## 6. Core changes

**None.** All 28 Core `.cpp` files compiled under MSVC 14.44 / UBT warning set without a
diagnostic. No Linux re-run needed for Core.

## 7. First editor launch and the automatic import

- Editor started 18:39 (local), Python setup started 18:40:47, finished **18:41:33** (46 s).
  The editor did not spend long on shaders for this empty project. No crash; `Saved/Crashes` absent.
- Summary line: `Sunturn setup finished: 3 meshes, 239 sounds, 0 errors`.
- Mesh strategy: **`assettools_default`** for all three meshes (Nanite turned off on each).
- **OGG**: imported. All 239 sounds via strategy `soundfactory`, including every `.ogg` ambience and loop.
- `cal_board`: `/Game/Sunturn/Gen/Meshes/cal_board/cal_board/StaticMeshes/cal_board.cal_board`,
  slots **`['opaque', 'emit_test', 'foliage']`**; material assets `Materials/opaque`,
  `Materials/emit_test`, `Materials/foliage`; textures `Textures/cal_board_basecolor`,
  `Textures/cal_board_leaf`, `Textures/cal_board_mr`.
- Setup log: **no WARN or ERROR lines**.
- Editor log (`Saved/Logs/Sunturn.log`), relevant warnings:
  - `LogStaticMesh: Warning: cal_axes ...` degenerate tangent basis (MikkTSpace) and near-zero
    binormals (1E-4 tolerance) — 2 + 2 lines (the editor runs in Turkish, so the text is Turkish).
    Asset-pipeline item: `cal_axes` has degenerate UVs/normals on some faces.
  - 17 × `LogAutomationTest: Error: Condition failed` at engine start-up (before our module and
    before Python) right after `UE::UnifiedErrorTest` output — engine-internal self-test, not ours.
  - No error / ensure mentioning Sunturn, Python, Interchange or SoundFactory.
- `Content/Sunturn/Data/gen_manifest.json` (abridged):

```json
{
 "version": 1,
 "engine_version": "5.8.4",
 "generated_at": "2026-11-27T15:41:32+00:00",
 "meshes": {
  "cal_axes":  {"path": "/Game/Sunturn/Gen/Meshes/cal_axes/cal_axes/StaticMeshes/cal_axes.cal_axes",
                "slots": ["opaque"], "bounds_cm": [-5.0, -100.0, 0.0, 100.0, 5.0, 105.0]},
  "cal_board": {"path": "/Game/Sunturn/Gen/Meshes/cal_board/cal_board/StaticMeshes/cal_board.cal_board",
                "slots": ["opaque", "emit_test", "foliage"], "bounds_cm": [-100.0, -20.0, 0.0, 100.0, 20.0, 209.0]},
  "cal_cube":  {"path": "/Game/Sunturn/Gen/Meshes/cal_cube/cal_cube/StaticMeshes/cal_cube.cal_cube",
                "slots": ["opaque"], "bounds_cm": [-25.0, -25.0, 0.0, 25.0, 25.0, 50.0]}
 },
 "audio": {
  "amb_fin_festival_square":   {"path": "/Game/Sunturn/Gen/Audio/amb_fin_festival_square.amb_fin_festival_square"},
  "amb_fin_morning_birds_sea": {"path": "/Game/Sunturn/Gen/Audio/amb_fin_morning_birds_sea.amb_fin_morning_birds_sea"},
  "amb_fin_town_morning":      {"path": "/Game/Sunturn/Gen/Audio/amb_fin_town_morning.amb_fin_town_morning"},
  "amb_jpn_bamboo_snow":       {"path": "/Game/Sunturn/Gen/Audio/amb_jpn_bamboo_snow.amb_jpn_bamboo_snow"},
  "amb_jpn_hot_spring":        {"path": "/Game/Sunturn/Gen/Audio/amb_jpn_hot_spring.amb_jpn_hot_spring"},
  "...": "239 entries in total"
 },
 "enhancements": {
  "glow":          {"ok": true,  "path": "/Game/Sunturn/Gen/Materials/M_Sunturn_Glow.M_Sunturn_Glow"},
  "tint_opaque":   {"ok": true,  "path": "/Game/Sunturn/Gen/Materials/M_Sunturn_TintOpaque.M_Sunturn_TintOpaque"},
  "painterly_post":{"ok": false, "path": "", "note": "not built yet"},
  "particles":     {"ok": false, "path": "", "note": "not built yet"},
  "sky_dome":      {"ok": false, "path": "", "note": "not built yet"},
  "water":         {"ok": false, "path": "", "note": "not built yet"},
  "wind_foliage":  {"ok": false, "path": "", "note": "not built yet"}
 },
 "errors": []
}
```

## 8. Derle.bat and docs/KURULUM.md on this PC

- `Derle.bat` (read, not run in this step): the default `C:\Program Files\Epic Games\UE_5.8`
  check misses (engine is on D:). The next step, the launcher list, resolves it:
  `%ProgramData%\Epic\UnrealEngineLauncher\LauncherInstalled.dat` exists and its `UE_5.8`
  entry is `D:\Epic Games\UE_5.8` (I ran the same query). The registry key
  `HKLM\SOFTWARE\EpicGames\Unreal Engine\5.8` does **not** exist here. The drive scan
  (`D:\Epic Games\UE_5.8`) would also find it. The build command line is the one I used. I found
  nothing that would fail on this PC.
- `docs/KURULUM.md:487` hard-codes
  `"C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe" ... -SunturnSafe`
  — wrong on this PC (engine is under `D:\Epic Games\UE_5.8`). Same default path at line 532
  (English summary). Suggest telling the owner to use the folder they chose in step 2, or
  `D:\Epic Games\UE_5.8` for this owner.

## 9. What I could not do

- Press Play / keys in the editor: the runtime behaviour (HUD fonts actually drawing, F9 report,
  debug-key removal, exposure, DOF) is still unverified. The owner will press Play.
- `Saved/Logs/SunturnBuild.log` is now the final build's log (the first one is preserved as
  `Saved/Logs/SunturnBuild-first.log` and here).

## 10. State left behind

- Unreal Editor **open** on `Sunturn.uproject`, setup finished, idle.
- Tree: two editor-made, **uncommitted** config changes, deliberately left alone:
  `Sunturn/Config/DefaultEngine.ini` (adds an `[/Script/AndroidFileServerEditor.AndroidFileServerRuntimeSettings]`
  section including a generated `SecurityToken` — should not be committed) and
  `Sunturn/Config/DefaultInput.ini` (the editor re-serialised `[/Script/Engine.InputSettings]`
  AxisConfig defaults, adding `MouseWheelAxis`, trigger and gesture axes, plus one blank line).
  The director may want to decide whether to add the AFS section to `.gitignore`-style handling or
  pre-empt it.
- Commits on `claude/quirky-pascal-11u958`: `80e775f` (HUD font fix) and the evidence commit
  that contains this file.

## 11. Derle.bat test

Run non-interactively with the editor open: `cmd /c "C:\Sunturn\Sunturn\Derle.bat < nul"`
(run twice; same output both times).

- **Engine found by itself**: `Motor / engine: "D:\Epic Games\UE_5.8"`. Step that found it:
  the **launcher list via PowerShell** (`:from_launcher_list`). I verified this by running that
  subroutine alone in a scratch batch file: it sets `ENGINE=D:\Epic Games\UE_5.8`. The default
  `C:\Program Files\...` check misses, the registry key does not exist, and the drive scan is
  never reached.
- **Log written**: `C:\Sunturn\Sunturn\Saved\Logs\SunturnBuild.log`, with the header lines
  (`Sunturn build started Cum 27.11.2026 18:44:01,93`, engine, project), the full UBT output and
  `Build.bat exit code: 6`. The previous log was copied to `SunturnBuild-prev.log` as designed.
- **Build outcome** (expected, because the editor is open): UBT printed
  `Invalidating makefile for SunturnEditor (DefaultEngine.ini modified)` (the editor's own ini
  edit), then `Unable to build while Live Coding is active. Exit the editor and game, or press
  Ctrl+Alt+F11 if iterating on code in the editor or game` and
  `Result: Failed (OtherCompilationError)`, exit code **6**.
- **Verdict printed correctly**: `HATA  (failure, kod / code 6)` with the send-this-file line;
  the script itself exited 1. `pause` returned at once with `< nul`.
- One cosmetic gap: the `Hata iceren satirlar / lines with errors:` list was **empty**, because
  the Live Coding message contains no ": error"/"error:". `docs/KURULUM.md:469` already covers
  "Live Coding" as a symptom; adding `/c:"Live Coding"` to the `findstr` in `:failure` would make
  the reason visible in the window.
- The BASARILI path was not exercised by Derle.bat itself (the editor is open), but the same
  `Build.bat` command line returned 0 twice earlier in this run (section 3), and the script tests
  `"%RESULT%"=="0"` for it.
