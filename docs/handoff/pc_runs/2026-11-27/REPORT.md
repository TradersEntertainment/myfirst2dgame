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

---

# Round 2 (director's follow-up, same day)

## 12. Owner's Play test

I watched for `Saved/SunturnDiagnostics.txt` and new files under `Saved/Screenshots` for 8 minutes
(18:46-18:54 local). **Nothing appeared**: the owner did not press Play / F9 in that window. The
automatic captures in section 15 replace this test.

## 13. Automatic capture switches (new diagnostics feature)

Commit `24c4f5a`, files `Shell/SunturnDirector.h/.cpp`, about 70 added lines (half of them comments).

- `-SunturnShot=<seconds>`: parsed in `BeginPlay` next to `-SunturnHour` with
  `FParse::Value(FCommandLine::Get(), TEXT("SunturnShot="), FString&)` and our locale-proof
  `SunturnFiles::ParseFloat`. New `UpdateAutoShot()` is called in `Tick` right after
  `HandleShellKeys`. When `ElapsedSeconds` (already the sum of Tick's `DeltaSeconds` since
  BeginPlay) reaches the value, it calls `WriteReportAndScreenshot()` once (the F9 path,
  unchanged: report + `shot showui` + on-screen notice).
- `-SunturnShotName=<tag>`: `[A-Za-z0-9_]` only (checked with `FChar::IsAlnum` and `_`), else a
  warning and no copy. After the report is written it is copied to
  `Saved/SunturnDiagnostics-<tag>.txt` with `IFileManager::Get().Copy`.
- `-SunturnShotQuit` (`FParse::Param`): 3 s after the capture,
  `UKismetSystemLibrary::QuitGame(this, BoundController.Get(), EQuitPreference::Quit, false)`.
  In PIE this cannot close the editor: QuitGame sends the console command `quit` to the player
  controller (`KismetSystemLibrary.cpp:650-671`), and in the editor `ULocalPlayer::Exec_Editor`
  routes `Exit`/`Quit` to `ULocalPlayer::HandleExitCommand` (`LocalPlayer.cpp:1620-1623`), which
  only calls `ViewportClient->CloseRequested(...)` on the PIE viewport (`LocalPlayer.cpp:1333-1344`).
  Not exercised in PIE here; verified by reading the source.
- No timers, delegates or lambdas; key handling and the camera framing logic are untouched.
- Built first try, **0 warnings** (29 s incremental). Verified at run time: 5 runs exited by
  themselves 46-54 s after launch with exit code 0, each with its screenshot and tagged report.

Engine APIs the new code touches (for the stub generator):

| API | Declaration (UE 5.8.4) | Where |
|---|---|---|
| `FParse::Value` (FString) | `static CORE_API bool Value(const TCHAR* Stream, const TCHAR* Match, FString& Value, bool bShouldStopOnSeparator = true, const TCHAR** OptStreamGotTo = nullptr);` | `Runtime/Core/Public/Misc/Parse.h:71` |
| `FParse::Param` | `static CORE_API bool Param(const TCHAR* Stream, const TCHAR* Param);` | `Misc/Parse.h:127` |
| `FChar::IsAlnum` | `static bool IsAlnum(CharType Char)` in `TChar<CharType>` (`FChar` = `TChar<TCHAR>`) | `Runtime/Core/Public/Misc/Char.h:219` |
| `IFileManager::Copy` | `virtual uint32 Copy(const TCHAR* Dest, const TCHAR* Src, bool Replace=1, bool EvenIfReadOnly=0, bool Attributes=0, FCopyProgress* Progress = nullptr, EFileRead ReadFlags=FILEREAD_None, EFileWrite WriteFlags=FILEWRITE_None) = 0;` | `Runtime/Core/Public/HAL/FileManager.h:110` (include `HAL/FileManager.h`) |
| `COPY_OK` | enumerator `COPY_OK = 0x00` | `HAL/FileManager.h:37` |
| `UKismetSystemLibrary::QuitGame` | `static ENGINE_API void QuitGame(const UObject* WorldContextObject, class APlayerController* SpecificPlayer, TEnumAsByte<EQuitPreference::Type> QuitPreference, bool bIgnorePlatformRestrictions);` | `Runtime/Engine/Classes/Kismet/KismetSystemLibrary.h:649` |
| `EQuitPreference::Quit` | `namespace EQuitPreference { enum Type : int { Quit, Background, }; }` | `Kismet/KismetSystemLibrary.h:67-75` |
| `FPaths::Combine`, `FPaths::GetPath`, `FMath::Max`, `FString::Printf` | already used by the shell | - |

## 14. Project hygiene

- **AndroidFileServer**: the token is created by the plugin's editor module
  (`Engine/Plugins/Runtime/AndroidFileServer/Source/AndroidFileServerEditor/Private/AndroidFileServerRuntimeSettings.cpp:14`,
  default `SecurityToken(TEXT("[AUTO]"))`, replaced by a new GUID at lines 32-35). The plugin is
  `"EnabledByDefault": true` (`AndroidFileServer.uplugin:15`). I added
  `{"Name": "AndroidFileServer", "Enabled": false}` to `Sunturn.uproject` (commit `e646b40`).
  Test: `git checkout -- Sunturn/Config/DefaultEngine.ini`, build, launch the editor (the setup
  ran again: `3 meshes, 239 sounds, 0 errors`), close it with `taskkill` (no `/F` needed):
  **DefaultEngine.ini unchanged**, no new warning or error in the editor log. The build and the
  `-game` runs work with the plugin off.
- **DefaultInput.ini**: the editor only **added** lines: a full `[/Script/Engine.InputSettings]`
  section (AxisConfig list incl. MouseWheelAxis and gesture axes, input flags,
  `DefaultPlayerInputClass=/Script/EnhancedInput.EnhancedPlayerInput`,
  `DefaultInputComponentClass=/Script/EnhancedInput.EnhancedInputComponent`, `ConsoleKeys=Tilde`)
  and one blank line. Our comments and both `DebugExecBindings` sections are intact. I committed the
  editor's version (commit `2d01917`) with one adjustment: the editor's explicit
  `DefaultPlayerInputClass` line comes after our commented-out fallback, so uncommenting the fallback
  would have been overridden; the fallback note now tells the owner to edit those two lines instead.
- **Derle.bat**: the `findstr` in `:failure` now also matches `/c:"Live Coding"` (commit `75b04d6`).
  Still pure ASCII with CRLF.

## 15. Auto capture

Command: `UnrealEditor.exe Sunturn.uproject -game -windowed -ResX=1920 -ResY=1080 -SunturnHour=<h>
-SunturnShot=25 -SunturnShotName=<tag> -SunturnShotQuit -log`. Files in `auto/`: `day.jpg`,
`dawn.jpg`, `dusk.jpg` (PNGs over 1.5 MB converted to JPEG q88 at full 1920x1080), `night.png`
(1.44 MB, kept as PNG), `SunturnDiagnostics-{day,night,dawn,dusk}.txt`, `auto_log_excerpt.txt`
(day run).

| Run | Exit | Time |
|---|---|---|
| day 12.5 | 0 | 54 s |
| night 22 | 0 | 46 s |
| dawn 6.1, first try | **3, GPU crash** (see 1. below), no picture | 153 s |
| dawn 6.1, retry | 0 | 46 s |
| dusk 19.5 | 0 | 46 s |

The first `day` picture already had all real materials (no grey default / checkerboard from shader
compiling), so it was not repeated.

### Findings common to all hours (most important first)

1. **GPU crash, intermittent** (first dawn run, frames 1-3): `LogD3D12RHI: Error: GPU crash
   detected: - Device 0 Removed: DXGI_ERROR_DEVICE_HUNG`, then `PageFault at VA GPUAddress
   "0xFFFFFFFFBE1D1000"`, faulting shader `compute_02`. Active breadcrumbs: `Frame 1 > SceneRender >
   Scene > RenderDeferredLighting > Lights > DirectLighting > VirtualShadowMapProjectionMaskBits /
   UnbatchedLights > Entry.SunturnDirector_0` and, in parallel, `DiffuseIndirectAndAO >
   LumenScreenProbeGather > UpdateWorldRadianceCaches > Integrate`. GPU: NVIDIA GeForce RTX 3090,
   driver 610.88; `r.Lumen.HardwareRayTracing = 1`, virtual shadow maps on. The same command
   succeeded on retry. Crash folder: `Saved/Crashes/UECC-Windows-9E60DE194DC3328B0919729573F1041A_0000/`
   (Aftermath `.nv-gpudmp`, minidump, log; not copied because of size and privacy). It may be an
   engine / driver issue on the first frames with HW-RT Lumen + VSM + an unbatched local light. I
   changed nothing.
2. **The three TTF fonts never draw; the engine font is used everywhere.** Diagnostics (all runs):
   `font title: engine font (TTF drew nothing); last text 76 px em drawn 91 px tall`,
   `font ui: engine font (TTF drew nothing); last text 18 px em drawn 22 px tall`,
   `font hand: engine font (TTF drew nothing); last text 26 px em drawn 31 px tall`.
   **Root cause, from the 5.8.4 source** (not caused by the composite-font change in `80e775f`):
   `FCanvasSimpleTextItem(const FVector2D&, const FSlateFontInfo& InFontInfo, const FLinearColor&)`
   sets `Font(Cast<const UFont>(InFontInfo.FontObject))` (`Runtime/Engine/Public/CanvasItem.h:448-451`).
   For a font built from a file, `FontObject` is null, and `FCanvasSimpleTextItem::HasValidText()`
   is `return Font != nullptr;` (`Runtime/Engine/Private/UserInterface/CanvasItem.cpp:951-953`), so
   `FCanvasTextItemBase::Draw` returns at once (`CanvasItem.cpp:859-862`) and `DrawnSize` stays 0.
   `FCanvasTextItem` with a file-only `FSlateFontInfo` can therefore never draw on 5.8. The probe's
   fallback works as designed. The fix is the plan already in SHELL_PROBE_STATUS risk 2: import the
   TTFs as `UFont` assets and draw with a `UFont*` (or an `FSlateFontInfo` whose `FontObject` is that
   UFont). **Not changed** (report only). Turkish letters are intact with the engine font in every
   picture (`ğüşıöçİĞÜŞÖÇâîû · — …`, "Dedem kasabanın saatini kurardı."). The big title is visibly
   soft (engine font scaled up to a 76 px em).
3. **`cal_axes` and `cal_cube` render with the Default Material**:
   `LogMaterial: Warning: Material /Game/Sunturn/Gen/Meshes/cal_axes/cal_axes/Materials/opaque.opaque
   missing usage flag InstancedStaticMeshes! Default Material will be used in game.`, the same for
   `/Game/Sunturn/Gen/Meshes/cal_cube/cal_cube/Materials/opaque.opaque`, plus "The material instance
   will recompile every editor launch until resaved." Effect: the axes gizmo arrows are dark grey
   instead of red / green / blue, and the cubes are plain grey without their checker and label
   texture. `cal_board` is fine (textured, colour chart correct). The fix belongs in the Python setup
   (set the instanced-static-mesh usage on the imported materials or their parents and save) or in the
   shell (a non-instanced component for calibration meshes). Not changed.
4. Debug keys, every run: `engine debug keys: removed [], left [F3] (F3 = back to the lit view)`.
   The ini already emptied the list in `-game`, so nothing was left to remove at run time (PIE not
   tested).
5. `graphics RHI: D3D12 (SM6)` (the `FApp::GetGraphicsRHI` branch works). Missing assets:
   `missing: none`, `lookups: 10 hits, 0 misses`. Quality line `start (scalability -1) + Lumen`
   (custom scalability on this PC, so minor item M3 applies here).
6. Layout vs `cal_scene_expected.jpg` (reference scaled x1.5 to 1920 wide): **board** at x 830-1090,
   y 490-685; reference 830-1089, 490-682: same place and size. **Axes origin** at about (575, 775);
   reference (578, 777): same. **Near cube (z = -3)** at about (1430, 820); reference (1432, 825):
   same. The cube at z = 0, at about (1340, 745), matches too. The cubes at z = 4, 12 and 40 are
   **hidden behind the large dark scenery blocks** of the back row (I did not check probe.json's
   exact x values; the [-4, 4] gap evidently does not keep that line of sight free). The object just
   left of the axes (a grey cylinder with a round head and a flat hat, x of about -3) is presumably
   Lale; it reads grey, not indigo.
   A small warm-lit object at x of about -4 (local light 1) sits further left. Large dark
   foreground and background blocks and tree-like cone / sphere shapes cover most of the frame. None
   of this is in the reference.
7. HUD: every panel draws (title, glyph line, handwritten line, clock dial with hour and phase name,
   TR+EN help lines, colour swatches with hex labels, quality line top right). Nothing pink or
   clipped. Parts of the HUD text over bright, blurred background (day, dawn) look smeared, for
   example the right half of "saatini kurardı" and "Kalite / Quality". The cause is unknown; maybe
   thin translucent engine-font text over a blurred bright background (canvas UI is drawn after
   post-processing).
8. Frame rate (smoothed, from the reports): day 141.4, night 134.1, dawn 131.7, dusk 132.3 fps at
   1920x1080, Epic-level settings, Lumen HW-RT on.

### Per hour

- **Day (12.5, "noon")**: blue sky with soft clouds above and between the scenery; distant cone
  backdrop hazy blue-grey; sun out of frame (elevation 63.8°, 10 lux set). Exposure: the ground and
  the board are well exposed, but everything in shadow (big blocks, foreground trees) is very dark,
  so the picture reads dull and contrasty rather than sunny. Depth of field: the foreground row
  (top trees and cones) is strongly blurred, the far backdrop is soft, the board is sharp, as
  designed. The emissive square on the board is plain white with no visible glow. The lantern
  (light 2) is off (0 cd), as expected.
- **Night (22.0)**: dark navy scene, still readable (the exposure clamp keeps the board legible;
  arguably bright for night). The moon is out of frame (elevation 50°, 0.25 lux); no stars are
  visible. The warm local light at x of about -4 makes a clear pool on the ground; the lantern post
  at x = 6 (20 cd) shows only a faint glow at its head. The emissive square is the brightest thing
  on the board, with a slight glow. Board colours readable but dim.
- **Dawn (6.1, sun elevation 1.2°, retry run)**: pink-violet haze, strong fog (density 0.049,
  volumetric 0.59) washing out the backdrop; the scenery silhouettes are dark plum. Exposure fine, a
  bit murky. The board is warm-tinted and readable; the emissive square is white.
- **Dusk (19.5, labelled "blue hour", sun elevation -18.7°)**: deep blue, like night but lighter;
  the moon is out of frame. Exposure fine. The local light pool and the lantern glow look as at night.

## 16. State left behind (round 2)

- Unreal Editor **closed** (no Unreal process running).
- Tree clean except git-ignored folders. Commits of this round: `24c4f5a` (auto capture), `75b04d6`
  (Derle.bat), `2d01917` (DefaultInput.ini), `e646b40` (AndroidFileServer off), and the evidence
  commit containing this section.
- Engine-side leftovers outside the repo: `Saved/Crashes/UECC-Windows-9E60DE194DC3328B0919729573F1041A_0000/`
  (git-ignored), screenshots `Saved/Screenshots/WindowsEditor/ScreenShot00000-00003.png`.

---

# Round 3: make the probe's picture technically right

Evidence: `auto3/` holds `r3_day1.jpg` (12.5), `r3_golden.jpg` (17.5), `r3_dusk.jpg` (19.5, "blue hour"),
`r3_night.jpg` (22), `r3_dawn.jpg` (6.1), all 1920x1080 JPEG q90, their `SunturnDiagnostics-r3_*.txt`,
and `auto_log_excerpt.txt` (day run: every LogSunturn line, every Error / Warning / ensure line, the
TTF loading lines). Every capture exited 0 by itself.

**`-unattended`**: every `-game` run in this round has it. In the engine, `FApp::IsUnattended()` is
`FParse::Param(FCommandLine::Get(), TEXT("UNATTENDED"))` (`Runtime/Core/Private/Misc/App.cpp:274-279`).
The Windows crash handler then sets `bNoDialog` (`Runtime/Core/Private/Windows/WindowsPlatformCrashContext.cpp:777`
and `:977`), so on a crash the CrashReportClient is started without its user dialog. The crash
report is still written to `Saved/Crashes`, and nothing waits for the owner. (Whether it then sends
the report follows the editor privacy setting `bSendUnattendedBugReports`, line 783.)

## R3.1 Stability (hardware ray tracing)

- Found: hardware ray tracing was **never active** on this PC. The run log says
  `LogRendererCore: Ray tracing is disabled. Reason: disabled through project setting (r.RayTracing=0)`.
  `r.RayTracing` defaults to 0 (`Runtime/Renderer/Private/DeferredShadingRenderer.cpp:278-279`), and
  BaseEngine.ini enables it only for iOS / Android / Mac (`[...IOSRuntimeSettings] RayTracingMode=Full`,
  `[...AndroidRuntimeSettings] bEnableRayTracing=true`, `[...MacTargetSettings] bEnableRayTracing=true`).
  The F9 value `r.Lumen.HardwareRayTracing = 1` was only that cvar's C++ default
  (`Runtime/Renderer/Private/Lumen/LumenHardwareRayTracingCommon.cpp:17-18`, "when available"). So the
  round-2 GPU hang happened with **software** Lumen + virtual shadow maps; its cause is still unknown.
- Changed (commit `07339e8`): `DefaultEngine.ini [/Script/Engine.RendererSettings]` now has
  `r.RayTracing=False` and `r.Lumen.HardwareRayTracing=False`. `r.RayTracing` was added to the F9 cvar list.
  Live values in every round-3 report: `r.RayTracing = 0`, `r.Lumen.HardwareRayTracing = 0`.
- Proof: five consecutive `-unattended` dawn captures (`dawn_s1..s5`), **all exit 0**, 46-47 s
  each, plus 5 more round-3 captures, all exit 0. Over the whole day: 1 hang in 15 `-game` runs, none
  since. That is evidence, not proof, that the hang is rare. If it comes back, the next suspects are
  VSM + Lumen on the first frames (the breadcrumbs of round 2) and the 610.88 driver.

## R3.2 Fonts

- Found (5.8.4 source): `FCanvasSimpleTextItem` takes its font from `FSlateFontInfo::FontObject`
  (`Engine/Public/CanvasItem.h:448-451`) and draws nothing without one
  (`Engine/Private/UserInterface/CanvasItem.cpp:951-953`). `UFont::GetCompositeFont()`
  (`Engine/Private/Font.cpp:419-426`) returns the UFont's own internal composite font when
  `FontCacheType == Runtime` and `RuntimeFontSource == Asset` (the default). `FSlateFontInfo::GetCompositeFont()`
  asks the `FontObject` through `IFontProviderInterface` (`SlateCore/Private/Fonts/SlateFontInfo.cpp:192-199`).
- Changed (commit `17ee1aa`, `Shell/SunturnHUD.h/.cpp`): for each TTF the HUD creates
  `NewObject<UFont>(this, NAME_None, RF_Transient)`, sets `FontCacheType = EFontCacheType::Runtime` and
  `GetMutableInternalCompositeFont() = FCompositeFont(NAME_None, Path, EFontHinting::Default, EFontLoadingPolicy::LazyLoad)`,
  and keeps it in `UPROPERTY() TArray<TObjectPtr<UFont>> FileFonts`. Text is drawn with
  `FCanvasTextItem(Pos, Text, FSlateFontInfo(Font, Points), Color)`. No font asset is imported or saved;
  the TTFs stay plain files in `Content/Sunturn/Data/fonts`. The `requires` guard and its template
  are gone (the API is verified); the engine-font fallback stays for a missing or empty TTF.
- Proof: F9, all runs: `font title: TTF (runtime UFont); last text 76 px em drawn 92 px tall`,
  `font ui: ... 18 px em drawn 26 px tall`, `font hand: ... 26 px em drawn 37 px tall`. The log shows
  Slate loading `.../fonts/title.ttf`, `ui.ttf` and `hand.ttf` from disk. The drawn height is
  `FCanvasTextItem::DrawnSize.Y`, i.e. the face's line height (`CharacterList.GetMaxHeight()`), so
  1.21x (title) to 1.44x (ui, hand) the em is expected, not an error. In the pictures the serif title
  is crisp, its letter spacing works, the handwritten line uses the hand face, and the Turkish line
  `ğüşıöçİĞÜŞÖÇâîû · — …` and "Dedem kasabanın saatini kurardı." are intact.
- Engine APIs: `UFont` (`Engine/Classes/Engine/Font.h:109-110`, `UCLASS(MinimalAPI)`),
  `UFont::FontCacheType` (public UPROPERTY, line 116), `EFontCacheType::Runtime` (lines 17-25),
  `FCompositeFont& UFont::GetMutableInternalCompositeFont()` (inline, line 207),
  `FCompositeFont(const FName& InFontName, FString InFontFilename, const EFontHinting InHinting, const EFontLoadingPolicy InLoadingPolicy)`
  (`SlateCore/Public/Fonts/CompositeFont.h:442`), `FSlateFontInfo(const UObject* InFontObject, const float InSize, const FName& InTypefaceFontName = NAME_None, const FFontOutlineSettings& InOutlineSettings = FFontOutlineSettings())`
  (`SlateCore/Public/Fonts/SlateFontInfo.h:236`), `FCanvasTextItem(const FVector2D&, const FText&, const FSlateFontInfo&, const FLinearColor&)`
  (`Engine/Public/CanvasItem.h:514`), `NewObject<T>(UObject* Outer, FName, EObjectFlags)` with `RF_Transient`.
  Stubs: the font-file `FSlateFontInfo(FString, float)` constructor and `FStandaloneCompositeFont` are no
  longer used by the shell.

## R3.3 Materials on instanced meshes

- Found: the importer created, for every glTF material, a `MaterialInstanceConstant` in our folder
  (`/Game/Sunturn/Gen/Meshes/<id>/<id>/Materials/<slot>`) whose parent is engine plugin content,
  `/InterchangeAssets/gltf/MaterialInstances/MI_Default_Opaque`. That parent is not ours. But UE 5.8
  material instances carry their own usage flags: `FMaterialInstanceBasePropertyOverrides::bOverride_UsageFlags`
  and `UsageFlags` (`Engine/Public/Materials/MaterialInstanceBasePropertyOverrides.h:78, 142`),
  `UMaterialInstance::SetUsageByFlag` (`Engine/Private/Materials/MaterialInstance.cpp:1746-1753`), and
  overridden usage flags count as overridden base properties (line 5713), which gives the instance its
  own static-permutation shader map (line 2422). The warning came from `UMaterialInstance::SetMaterialUsage`,
  which only auto-fixes in the editor outside Play (`MaterialInstance.cpp`, the `GIsEditor && !bIsGame`
  branch), so `-game` and cooked builds draw the Default Material.
  `EMaterialUsage::MATUSAGE_InstancedStaticMeshes = 7` (`Engine/Public/Materials/MaterialInterface.h`).
  Python names, checked in this engine with a headless `-run=pythonscript`:
  `MaterialInstanceConstant.base_property_overrides` → struct `MaterialInstanceBasePropertyOverrides` with
  `override_usage_flags` and `usage_flags` (ints, readable/writable via get/set_editor_property; they do not
  appear in `dir()`). Before the fix: `override_usage_flags = 262144` (bit 18, Nanite), `usage_flags = 38010881`.
- Changed (Python, commits `85820c9` + `c98ec65`), described for the Linux tests:
  - `importer.py`: new constant `ISM_USAGE_BIT = 1 << 7` and new function `allow_instancing(object_path)`:
    loads the mesh; gets `unreal.MaterialInstanceConstant` with `getattr` (returns 0 if missing); for each
    entry of `mesh.static_materials` takes `material_interface`; skips it unless it is a
    MaterialInstanceConstant whose `get_path_name()` starts with `/Game/`; reads
    `base_property_overrides`; if bit 7 is already set in both `override_usage_flags` and `usage_flags`,
    skips; otherwise ORs bit 7 into both, writes the struct back with
    `set_editor_property("base_property_overrides", bpo)`, calls
    `unreal.MaterialEditingLibrary.update_material_instance(mi)` and
    `unreal.EditorAssetLibrary.save_loaded_asset(mi, False)`, logs
    `instanced-mesh usage set on <path>`. Any exception per material is logged as a warning and skipped.
    Returns the number changed.
  - `importer.post_import_mesh_fixups()` calls `allow_instancing(object_path)` after the Nanite step
    (every new mesh import).
  - `runner._phase_discover()` calls `importer.allow_instancing(entry["path"])` for every assembled mesh
    entry. This covers meshes skipped as up to date; it is a no-op when the flag is set, but it does load
    every mesh once per editor start. That is fine for 3 meshes; for hundreds, a "done" mark in the state file would
    avoid it (not done).
  - `pipeline/tests/test_setup.py`: 59 tests OK on Windows Python 3 after the change (fake `unreal` module).
- Proof: the setup run logged `instanced-mesh usage set on` for cal_axes `opaque`, cal_board `opaque`,
  `emit_test`, `foliage`, and cal_cube `opaque`. The next `-game` run has **no** `LogMaterial` warning,
  and the pictures show red / green / blue axes and checkered, labelled cubes. This holds for any
  number of future glTF assets, because every import goes through the same fixup and nothing depends
  on the editor auto-fixing.

## R3.4 Stand-in colours

- Found: `USunturnScenery::ApplyTint` set the vector parameter `Color` on BasicShapeMaterial, which
  has no effect, so every stand-in was grey. The manifest lists `tint_opaque` (ok, `M_Sunturn_TintOpaque`,
  parameters `BaseColor` / `Roughness`, built with `used_with_instanced_static_meshes = True` in
  `materials.py`).
- Changed (commit `6a8f926`, `Shell/SunturnScenery.h/.cpp`): `ApplyTint(Component, TintHex, bool bStandIn)`.
  For stand-ins (engine shapes: `bCenteredPivot`, or missing-asset boxes: `bPlaceholder`) with
  `tint_opaque` loadable via `USunturnAssetLibrary::LoadEnhancement`, every material slot gets
  `Component->CreateDynamicMaterialInstance(Slot, TintMaterial)` and
  `SetVectorParameterValue("BaseColor", linear colour)`. Otherwise the old path stays (grey fallback).
  Missing-asset boxes should now get the intended pink (not exercised: no asset was missing).
- Engine APIs: `virtual UMaterialInstanceDynamic* UPrimitiveComponent::CreateDynamicMaterialInstance(int32 ElementIndex, UMaterialInterface* SourceMaterial = NULL, FName OptionalName = NAME_None)`
  (`Engine/Classes/Components/PrimitiveComponent.h:1629`), `void UMaterialInstanceDynamic::SetVectorParameterValue(FName, FLinearColor)`
  (`Engine/Public/Materials/MaterialInstanceDynamic.h:109`), `UMeshComponent::GetNumMaterials()`
  (`Components/MeshComponent.h:118`).
- Proof: Lale indigo with a straw hat, houses cream, roofs terracotta, trees green, trunks brown, play
  row cubes terracotta, ground green, path sand, lantern post dark, in every picture.

## R3.5 Line of sight

- Found with the real camera (pos (0, 2.6, -16), target (0, 1.6, 0), vfov 24.7 at 1920x1080; projection
  checked against the round-2 picture): the near-row house at x = 3.5 (spans x 2..5, front face z = 4)
  hid the z = 12 cube behind its left face and stood right behind the z = 4 cube. The **z = 40 cube
  projects to x 1059-1081, y 478-500, which is inside the board (x 830-1090, top y ≈ 490)**. The board sits
  at z = 3, exactly as in `pipeline/assets/cal/build_cal.py` (`PROBE`, `GAME_CAM`). So the far cube is
  hidden by the board in `cal_scene_expected.jpg` too (it shows 4 cubes).
- Changed (commit `2296122`): `probe.json` near house row: `"gap": [1, 6]` (removes the one house at x = 3.5).
- Proof: cubes z = -3, 0, 4 and 12 and the board are fully visible in every round-3 picture. **The z = 40
  cube is still hidden behind the board.** Showing it needs a calibration position change (for example the
  cube row at x = 3.5 instead of 2.5, or the far cube alone at x of about 3.5), and the reference render
  would have to change with it. I left that for you, because it changes the calibration layout.

## R3.6 HUD smear

- Found: the smear was the old fallback. `GEngine->GetLargeFont()` is an offline (bitmap-atlas) Roboto
  scaled 3-4x (`DrawFallbackRun`, `Item.Scale`), drawn as thin light text over a bright, depth-of-field-
  blurred background. The canvas is drawn after post-processing, so neither TSR nor motion blur
  (`r.DefaultFeature.MotionBlur=False`) touches it.
- Changed: nothing beyond R3.2.
- Proof: an enlarged crop of "Kalite / Quality: start (scalability -1) + Lumen" over the bright sky in
  `r3_day1` shows sharp glyph edges on both the bright and the dark background.

## R3.7 Light (report only, no tuning)

Pictures: day, golden hour, blue hour (19.5), night, dawn: all coherent, nothing pink, black or missing.
Frame rate (smoothed, F9): day 135.7, golden 140.5, dusk 129.2, night 130.8, dawn 133.6 fps.

- **Noon values** from `r3_day1` PNG (mean of a patch; scene-linear = sRGB-decoded display value, i.e. after
  tonemapping, not HDR scene luminance):
  sunlit ground sRGB (162, 172, 112), linear (0.36, 0.41, 0.16), patch max 180, so **no clipping**.
  Sky (patch between the trees) sRGB (142, 165, 180), linear (0.27, 0.38, 0.46).
  Shadowed block face (cream house front, the sun is behind the scene at elevation 63.8°): sRGB
  (140, 127, 89), linear (0.26, 0.21, 0.10).
  Cast shadow on the ground: sRGB (53, 54, 38), linear (0.035, 0.037, 0.019), about 11:1 below the sunlit ground.
  Backlit dark trunks (tint #5E4B36): sRGB about (34, 22, 29).
  Verdict: no clipping; shadowed faces of light objects are well above black; only dark-albedo objects in
  shadow approach black. Not a plain bug, so nothing changed.
- **Stars**: the probe's mood table has a `stars` channel (1.0 at night, 0.5 blue hour, 0.1 dawn/dusk),
  and `SunturnProbeSky.cpp:199` copies it to `FSunturnSkyState::StarVisibility`. **Nothing reads it**: no
  code in `SunturnSkyRig.cpp` (or anywhere else) uses `StarVisibility`. The night sky is uniform dark navy
  (sample sRGB (0, 5, 30)) with no stars. Drawing stars needs a star layer (a sky-dome material or
  similar), which is a new feature, so it was not added.
- **Emissive square at night**: it is the brightest thing on the board (square sRGB (226, 224, 220) vs
  board surface (53, 47, 46)), but it is **not clipped and shows almost no bloom** (4 px outside: (60, 53, 49);
  15 px: (48, 43, 43)). The emissive control works: the authored `EmissiveStrength` of `cal_board/emit_test`
  is 10.0 (read with `MaterialEditingLibrary.get_material_instance_scalar_parameter_value`), the shell
  scales it by `0.3 + 0.7 * lamp` (1.0 at night) through `SetScalarParameterValueOnMaterials`, and
  `EmissiveFactor` is (1, 0.86, 0.68). With the night exposure clamp (EV100 >= -0.5, bias -0.3) a strength
  of 10 should land far above white and bloom (bloom 0.60), but the rendered value looks like a scene value
  of about 1-2. I could not pin down why within this round (candidates: the scalar the shell sets is not
  the one the Interchange parent multiplies; a dynamic-instance override not reaching the emit_test slot;
  the glTF emissive unit conversion in the Interchange material). Open, with the numbers above; I changed
  nothing.
- Golden hour 17.5 (sun elevation 6.2°, 2.68 lux): warm low light from the left, long shadows, warm sky;
  board readable. Dawn 6.1: pink-violet haze, fine. Blue hour 19.5: deep blue, the warm candle pool at
  x of about -4 reads well. Night 22: dark navy, readable; the lantern head (20 cd) only glows faintly
  (sRGB (50, 42, 38)).

## R3.8 Commits of this round

`07339e8` ray tracing pinned off + `r.RayTracing` in F9 · `17ee1aa` HUD TTF via run-time UFont ·
`85820c9` setup: instanced-mesh usage on imported material instances · `6a8f926` tinted stand-ins ·
`2296122` probe.json gap · `c98ec65` setup hardening · plus the evidence commit with this section.
No Core file changed. No Unreal process is left running.

---

# Round 4

Evidence in `auto4/`: `r4_noon.jpg` (12.5), `r4_golden.jpg` (18.25), `r4_night.jpg` (22.0),
`r4_fallback.jpg` (12.5 with `-SunturnProbeFile=does_not_exist`), 1920x1080 JPEG q90, and their four
`SunturnDiagnostics-r4_*.txt`. All `-game` runs used `-unattended` and exited 0 in 46 s.

## R4.1 Build of the Linux-side changes

Pulled to `49272e7`. `Build.bat SunturnEditor Win64 Development`: **Succeeded, 0 errors, 0 warnings**
(32 s; compiled SunturnProbeSky.cpp, SunturnProbeUi.cpp, SunturnProbe.cpp, SunturnDiagnostics.cpp and
dependants). Nothing had to be changed: `MoodNameTr()`, the Turkish dial label and the F1 hour line
compiled as written. After my own changes (R4.3, R4.4): Succeeded, 0 warnings (22 s).

## R4.2 Python instancing mark, on the real editor

Two editor starts with `-unattended` (setup finishes about 20 s after launch; editor closed with
`taskkill`, no `/F` needed).
- Start 1 (20:25:54): `nothing to import: everything is up to date`. No `instanced-mesh usage set` line:
  the instances already had the flag from round 3, so the pass changed nothing. It found every instance
  complete, and `Saved/SunturnImportState.json` now has `"instancing_done"` on all three mesh records:
  `/Game/Sunturn/Gen/Meshes/cal_axes/cal_axes/StaticMeshes/cal_axes.cal_axes`, the same for `cal_board`
  and `cal_cube`. Summary `Sunturn setup finished: 3 meshes, 239 sounds, 0 errors (1 s)`.
- Start 2 (20:26:44): the marks are unchanged, and `Sunturn setup finished: 3 meshes, 239 sounds, 0 errors (0 s)`.
  **No log line shows the skip**: `runner._allow_instancing` simply `continue`s for a marked mesh
  (`runner.py:440-441`) and logs nothing. The evidence is the unchanged marks plus 0 s instead of 1 s. If
  you want a visible proof, one summary line such as `instancing: N meshes checked, M skipped (marked)`
  would do it.
- The state file is saved in the save phase of every run (`runner.py:490-491`), so the mark persists
  even when nothing is imported.

## R4.3 New switch `-SunturnProbeFile=<name>` (commit `681c515`)

- `Shell/SunturnDirector.cpp:83-102`: parsed at the top of `BeginPlay`, before the first `Probe.Load`, with
  `FParse::Value(FCommandLine::Get(), TEXT("SunturnProbeFile="), FString&)`
  (`Runtime/Core/Public/Misc/Parse.h:71`). Accepted only if non-empty and every character is in
  `[a-z0-9_]`; otherwise `Warn("-SunturnProbeFile=<x> ignored (use only a-z, 0-9, _) - loading probe.json")`.
  Stored in the new member `FString ProbeFile = TEXT("probe")` (`SunturnDirector.h`).
- `Shell/SunturnProbe.h:35-38`, `SunturnProbe.cpp:250-267, 352`: `Load(DataDir, FileStem, Diag)` reads
  `<DataDir>/<FileStem>.json`. All three status / warning texts now name that file, so the F9 report's
  probe line says which file is in use. The missing-file path is unchanged (warning + built-in scene).
- `SunturnDirector.cpp:136` (BeginPlay) and the F5 reload (`:417` log line, `Probe.Load(DataDir, ProbeFile, ...)`)
  use the same file.
- Proof (`r4_fallback`): the report says `does_not_exist.json missing (built-in scene)`, the log has
  `[W] does_not_exist.json missing - using the small built-in scene`, and the picture shows the built-in
  scene (ground, path, board, axes, cubes, Lale, candle, lantern; no scenery rows). Default runs say
  `probe.json: 116 static placements, 3 calibration ids` (116 = 117 minus the house removed in round 3).
  F5 was not pressed (no key input in unattended runs); the reload path is checked by reading the code only.

## R4.4 Quality line vs title plate (commit `ff22af0`)

`Shell/SunturnProbeUi.cpp:155`: the right-aligned quality line moved from y = 22 to **y = 162**, under the
plate (`AddRoundRect(Ui, 400, 30, 1120, 118, ...)` ends at y = 148), right of the centred glyph line (which
ends near x = 1210; the quality line starts near x = 1415). The UI is a virtual 1920x1080 canvas scaled
uniformly (`SunturnHUD.cpp` `UiScale = min(SizeX/1920, SizeY/1080)`), so at 1280x720 the layout is the
same, two-thirds the size. Proof: no overlap in any of the four pictures (only 1920x1080 was captured;
1280x720 follows from the uniform scale and was not run).

## R4.5 Pictures

- **Dial labels are Turkish**: `öğle` (12:30), `altın saat` (18:15), `gece` (22:00), in the hand font.
- The overlap is gone in all four.
- **New, at 18:15 only**: the engine prints an on-screen development message at the top left:
  *"Multiple directional lights are competing to be the single one used for forward shading, translucent,
  water or volumetric fog. Please adjust their ForwardShadingPriority. As a fallback, the main directional
  light will be selected based on overall brightness."* (`Runtime/Renderer/Private/LightGridInjection.cpp:1904`).
  At 18.25 both the sun and the moon are lit. It shows in development builds and would appear in owner
  screenshots at twilight. One-line fix (not made, the light rig is out of scope this round):
  `SunLight->SetForwardShadingPriority(1)` (the moon keeps 0) in `SunturnSkyRig.cpp`;
  API `ENGINE_API void UDirectionalLightComponent::SetForwardShadingPriority(int32 NewValue)`
  (`Engine/Classes/Components/DirectionalLightComponent.h:320`, property `int32 ForwardShadingPriority` at :131).
  It is not in the log, so the F9 report does not show it either.
- Otherwise as in round 3: fonts crisp, calibration objects right, stand-ins coloured, four cubes visible.

## R4.6 Not verified

- F5 reload with a non-default probe file (needs a key press).
- 1280x720 (argued from the uniform UI scale, not captured).
- A `probe_gallery.json` does not exist yet, so only the missing-file path of the new switch is exercised.

## For the Linux gate (engine facts)

- `UDirectionalLightComponent::SetForwardShadingPriority(int32)` exists (`DirectionalLightComponent.h:320`),
  `ForwardShadingPriority` is an `int32` member (`:131`). Two lit directional lights without distinct
  priorities produce the on-screen message from `LightGridInjection.cpp:1904` every frame.
- `FParse::Value(const TCHAR*, const TCHAR*, FString&, bool bShouldStopOnSeparator = true, const TCHAR** = nullptr)`
  (`Misc/Parse.h:71`), as used by every `-Sunturn*` switch.
- The editor setup's "skip" of a marked mesh logs nothing, so tests on the fake module should assert on the
  state record, not on a log line.

---

# Round 5

Evidence in `auto5/`: `r5_gallery_noon.jpg` (12.5), `r5_gallery_dusk.jpg` (18.25, dial "altın saat"),
`r5_gallery_night.jpg` (22.0), all with `-SunturnProbeFile=probe_gallery -unattended`, exit 0 in 46 s, plus
their `SunturnDiagnostics-r5_*.txt`.

## R5.1 Build

Pulled to `4af2406` (Core M2 rewrite of st_sky / st_mood / st_rig / st_anim, design and toolkit work).
`Build.bat`: **Succeeded, 0 errors, 0 warnings** (26 s). UBT recompiled st_anim, st_bind, st_camera, st_catalog,
st_chapter_load, st_mood, st_particles, st_puzzle, st_rail, st_rules, st_sky, st_rig, st_validate,
st_world and seven shell files. **MSVC 14.44 had no complaint about any Core file**, so there is nothing to report
verbatim and no fallback commit was needed. After my two fixes (R5.4): Succeeded, 0 warnings (16 s).

## R5.2 Import of the 14 new assets (one unattended editor start)

- `found 17 meshes and 239 sounds ...; 14 to import`. Every new mesh used strategy `assettools_default`.
  **`Sunturn setup finished: 17 meshes, 239 sounds, 0 errors (7 s)`**, no WARN / ERROR lines.
- Slot names in `gen_manifest.json`: `cmn_lantern_post_a ['opaque', 'opaque_metal', 'emit_lamp']` (both
  present), `cmn_flowerpot_a/b ['opaque', 'foliage']`, `kap_vine_a ['opaque', 'foliage']`, the six tufts
  `['foliage']`, pots and crate `['opaque']`. Bounds as authored (for example lantern post 282 cm tall,
  pot_c 31 cm; tufts start at -3 cm, i.e. slightly sunk into the ground, as authored).
- Instanced-mesh usage: `instanced-mesh usage set on ...` for every material instance of all 14 meshes
  (21 instances, incl. `opaque_metal`, `emit_lamp` and every `foliage`), then the new summary line
  `instancing: 14 meshes checked, 3 skipped (marked), 0 material instances changed, 0 incomplete`.
  The 0 is because the post-import fixup had already set the flag. The 3 calibration meshes were skipped
  because of their marks.
- Materials as imported (headless `-run=pythonscript` probe):
  - Opaque slots: parent `/InterchangeAssets/gltf/MaterialInstances/MI_Default_Opaque`, base
    `/InterchangeAssets/gltf/M_Default`; blend opaque, one-sided.
  - **Foliage slots: parent `MI_Default_Mask_DS`** (same base), inherited **BLEND_MASKED + two-sided**,
    `AlphaCutoff = 0.5`. The source glTF materials say `alphaMode MASK`, `doubleSided`, no explicit cutoff
    (so the glTF default 0.5).
  - `emit_lamp`: `EmissiveTexture` + `BaseColorTexture`, `EmissiveStrength = 8.0` (from
    `KHR_materials_emissive_strength`).
  - Textures: base colour JPEG 512² atlases, foliage **palette PNGs (colour type 3) with tRNS**, imported as
    `TC_DEFAULT`, sRGB, alpha not stripped. **The alpha survived**: the cards render as cut-out blades and
    flowers.
  - Importer quirk: `cmn_lantern_post_a.glb` contains **one** image, but Interchange created **four** texture
    assets (`..._atlas`, `_atlas1`, `_atlas2`, `_atlas3`), one per material and texture use. Harmless for 14
    assets; a memory and disk cost later.

## R5.3 Gallery

`Content/Sunturn/Data/probe_gallery.json` (commit `210f62d`): probe.json's ground plane and path, no rows,
board or calibration set. On the path (z = 0, x = -4.2 ... 4.2, 1.2 m apart): lantern post, crate, pot a, b, c,
flowerpot a, b, vine. In front (z = -1.4, x = -3.0 ... 3.0): grass tufts a-c, flower tufts a-c.
F9: `probe_gallery.json: 16 static placements, 0 calibration ids`, `lookups: 20 hits, 0 misses`, `missing: none`.
**Closer framing: not possible.** The camera has no switch and probe files have no camera block; the
start framing is fixed (pos (0, 2.6, -16)). Not added, as asked.

What the pictures show:
- **Tufts and pot foliage shade as soft volumes, not flat cards**: rounded clumps with continuous shading;
  no card edge or dark backface is visible from this camera. The custom normals evidently came through
  (Interchange kept the authored normals). Front-row tufts are slightly soft from depth of field.
- **No dark backfaces** on the two-sided foliage at any hour.
- **JPEG textures clean** at this distance (pot bands, crate planks, terracotta); no blocking visible.
- **Lantern glass: lit at noon, dusk and night alike.** The shell scales `emit_*` slots by hour only for
  **dynamic props** (`USunturnScenery::ApplyDynamics`, the `PropEmissive` path). The gallery places every asset
  as a **static** (instanced), where no emissive control exists, so the lamp burns at its authored 8.0 all day.
  Fix options for later: apply the emissive scale per instanced group too (one dynamic material per group), or
  place emissive assets as props.
- The emissive glass does not light its surroundings (there is no light component); the warm pool at the
  post's foot is the probe's built-in candle light (x of about -4.1), not the lantern.
- The probe's own figure ("Lale", x = -3) stands **on top of the crate** placed at x = -3.0. Built-in props are
  fixed in code, so the gallery should leave x = -3 and x = 6 free next time.
- At dusk and night a few vine leaves near the built-in lantern post (x = 6, 20 cd) burn nearly white: a
  point light very close to bright two-sided cards.
- Nothing pink, nothing missing, nothing mirrored (the lantern arm points to +X as authored). Scales look
  right (2.82 m post, 0.74 m pot_a, 0.31 m pot_c, about 0.3 m tufts, next to the 1.25 m probe figure).

## R5.4 Two small fixes

- (a) `Shell/SunturnSkyRig.cpp`: `SunLight->SetForwardShadingPriority(1)` (moon stays 0), commit `77b6ad3`.
  API: `ENGINE_API void UDirectionalLightComponent::SetForwardShadingPriority(int32 NewValue)`
  (`Engine/Classes/Components/DirectionalLightComponent.h:320`). **Verified**: the on-screen message is gone at
  18.25 (`r5_gallery_dusk.jpg`; it was in `auto4/r4_golden.jpg`).
- (b) `Content/Python/sunturn_setup/runner.py` `_allow_instancing`: counts and logs
  `instancing: N meshes checked, M skipped (marked), K material instances changed, J incomplete`
  (commit `392cbad`). Python detail for the Linux tests: counters `checked`, `skipped`, `changed`,
  `incomplete`; `skipped += 1` before the existing `continue`; `n_changed, complete = importer.instancing_pass(path)`;
  `checked += 1; changed += n_changed; incomplete += (not complete)`; one `LOG.info` after the loop (also when
  `meshes` is empty). `pipeline/tests/test_setup.py`: 70 tests OK. Real editor: the line above.

## R5.5 Not verified

- Close-ups of the foliage (no camera switch).
- Lantern emissive scaling by hour (not possible for statics, see R5.3).

## For the Linux gate (engine facts)

- Interchange glTF: `alphaMode MASK` + `doubleSided` → parent `/InterchangeAssets/gltf/MaterialInstances/MI_Default_Mask_DS`
  (masked, two-sided); opaque → `MI_Default_Opaque`; both on base `/InterchangeAssets/gltf/M_Default`. The glTF
  default alpha cutoff 0.5 arrives as the scalar parameter `AlphaCutoff`.
- Interchange creates one texture asset per material use of an image (one glTF image → `atlas`, `atlas1`, ...).
- `KHR_materials_emissive_strength` arrives as the scalar `EmissiveStrength` on the instance.
- In 5.8 Python, `MaterialInstanceConstant` has no `is_two_sided()` (AttributeError); read
  `base_property_overrides.two_sided` / `blend_mode` (and `override_*`) instead; note these hold the instance's
  values even when not overridden (the masked / two-sided values above came from there).
- `UDirectionalLightComponent::SetForwardShadingPriority(int32)` removes the twilight on-screen message.

---

# Round 6 - the light maquette

Full report, the 19 pictures and their diagnostics: `demo1/REPORT.md`. Build 0 errors / 0 warnings (the new Demo and Core files included); 19 unattended runs exit 0; two shell fixes (HUD prompt overlap; one log line per player action) and three tuned values in `probe_demo.json` (lamps 6 cd, Lokum 8 cd, English help line); force feedback: `APlayerController::PlayDynamicForceFeedback` (`PlayerController.h:1315`), no asset, `Engine` only. Playing itself unverified (no key input in unattended runs).


---

# Round 7 - characters (can our people be skinned, posed and animated in the real engine?)

Evidence in `auto6/`: `r7_pose_a..d.jpg` (four timed frames of the code-posed figure), `r7_pose_strip_x3.jpg`
(the figure cut out of the four frames, 3x), `r7_compatible_skeleton_idle_and_walk_x3.jpg`,
`r7_retargeted_walk_and_idle_x3.jpg`, `r7_rtg_idle_full.jpg`, `r7_skeltest_log_excerpt.txt`. Test mesh:
`pipeline/_explore/tripo_test2/v2_woman/rigged_export.fbx` (Tripo rig, spec `unreal`, 80 joints).
Experiment code: `Shell/SunturnSkelTest.h/.cpp`, active only with `-SunturnSkelTest=pose|anim` (one member and
two calls in the director, all marked EXPERIMENT). Build: 0 errors / 0 warnings after one include fix (my own
file needed `Animation/Skeleton.h` for `UAnimationAsset::GetSkeleton()`; the first build failed on that with C2027
"use of undefined type 'USkeleton'" plus a follow-on C7595 printf-check error). The new Core files of the
Linux side compiled clean in the same build.

## B1. Import of a skinned mesh (Interchange, unattended)

- **FBX works.** `AssetImportTask` with the project's default Interchange stack (headless `-run=pythonscript`)
  created, in the destination folder: `rigged_export` **SkeletalMesh**, `rigged_export_Skeleton` **Skeleton**,
  `rigged_export_PhysicsAsset` **PhysicsAsset**, one MaterialInstanceConstant (`tripo_mat_...`), four
  textures (basecolor, normal, roughness, metallic). Bone names kept: `root, pelvis, spine_01 ... spine_05,
  neck_01, neck_02, head, clavicle_l, upperarm_l ...`, **80 bones**.
- Scale / orientation: the mesh arrives **100 cm tall, pivot at the feet, Z up, arm span along Y**, i.e. it faces
  ±X. In the shell it needs yaw 90 to face the probe camera (verified) and scale 1.66 for 1.66 m.
- One Interchange warning on every import: "BindPose matrix ... received two different matrices from FbxCluster and
  FbxPose" (the editor runs in Turkish).
- **The skinned GLB fails.** Tripo's `rigged.glb` (meshopt + quantised) imported nothing and hit an `ensure` in
  `GLTFCore` (a non-unit-scaled axis in a matrix). Characters must come in as FBX (or as GLB without meshopt).
- The setup's runner does not import skinned meshes yet; this was a separate headless script. Its experiment assets
  live in the git-ignored `Content/Sunturn/Gen/Exp/`.

## B2. Code-driven bones, no editor-made asset: **works**

`-SunturnSkelTest=pose`: a `UPoseableMeshComponent` at the probe figure's place, `SetSkinnedAssetAndUpdate(mesh)`.
Each frame **all 80 parent-relative bone transforms are written** into `BoneSpaceTransforms` (reference pose
from `GetRefSkeleton().GetRefBonePose()`), then `upperarm_l / upperarm_r` swing ±35° about their local Z in
opposition, `spine_03` bends ±12° about Y, `lowerarm_l` bends 45 ± 30° and `hand_l` turns 40°, followed by
`MarkRefreshTransformDirty()`.
- The four frames (shots at 6.0, 7.3, 8.1, 9.0 s) show different arm heights, the left forearm raised to the chest
  in one, and a slight change of head position. **The skin follows**: the coat sleeves bend smoothly, the long coat
  and the scarf stay attached; **no exploding or stray vertices**. (These are small test angles; the coat skirt has
  no bones of its own, so walking legs will stretch it, as with any single-layer garment.)
- **Cost: 7.2-8.4 µs per frame** for writing 80 bone transforms plus the five rotations (averages over about 260
  frames, game thread, measured with `FPlatformTime::Seconds`; the first window was 12.5 µs). The skinning itself
  happens on the GPU (not measured separately; frame rate unchanged at about 135 fps).
- So the core can compute every joint itself (walk cycles, springs) and the engine only skins: no Animation
  Blueprint, no animation asset, nothing made in the editor except the imported mesh.

## B3. Engine animation on the same mesh: **not yet working**, but the path exists

- **Content:** the engine install has the UE5 Manny / Quinn clips in
  `Templates/TemplateResources/High/Characters/Content/Mannequins` (package path `/Game/Characters/Mannequins/...`:
  `MM_Idle`, `MF_Unarmed_Walk_*`, jog, jump, ...). They were copied **locally only** into
  `Sunturn/Content/Characters/` and excluded through `.git/info/exclude`. Nothing of it is committed. The old UE4
  mannequin (`/Game/Mannequin`, `ThirdPersonWalk` ...) is also there but uses UE4 bone names.
- **Direct use (names match):** Interchange ignored a skeleton set on the pipeline passed as task options (the mesh still got its own
  skeleton). `SkeletalMesh.skeleton` is read-only from Python. Adding Manny's `SK_Mannequin` to the woman
  skeleton's `compatible_skeletons` works (Python), and `PlayAnimation` then plays `MM_Idle`. But the mesh is
  **wrecked**: stretched into a twisted ribbon, the head out of frame
  (`r7_compatible_skeleton_idle_and_walk_x3.jpg`, left), and with the walk clip the figure is gone. The names match but the
  bind poses and local bone axes do not, so name-based playback is not enough.
- **IK retargeter driven from Python:** works end to end without the editor UI. `IKRigController.set_skeletal_mesh` +
  `apply_auto_generated_retarget_definition()` produced the **same 29 chains on both rigs** (Spine, Neck, Head, legs,
  feet, clavicles, arms, all fingers and metacarpals, retarget root `pelvis`). `IKRetargeterController.set_ik_rig`,
  `add_default_ops`, `auto_map_chains(FUZZY)` and `auto_align_all_bones` were applied, then
  `IKRetargetBatchOperation.duplicate_and_retarget(...)` produced `MF_Unarmed_Walk_Fwd_woman` and `MM_Idle_woman` on the
  woman's own skeleton. (In 5.8 that function is deprecated in favour of `RunBatchRetarget(FIKRetargetBatchOperationInputs)`,
  `IKRetargetBatchOperation.h:194, 205`; the Python call needs `AssetData`, not loaded assets.)
- **But the retargeted clip collapses the body:** with `PlayAnimation(MM_Idle_woman)` the log shows head and pelvis
  within 0.5 cm of each other at 86 cm height, and component bounds of about 2 cm (`r7_skeltest_log_excerpt.txt`).
  The whole figure is a dot (`r7_rtg_idle_full.jpg`). That is a translation scale of roughly 1/100, almost certainly
  the Tripo FBX's units / armature scale (the BindPose warning above points the same way). The code-posed path
  avoids it because it reuses the mesh's own reference pose. **Not fixed tonight** (time-box). Next try: apply the
  rig scale in Blender before import (or re-export the Tripo FBX with unit scale 1), then re-run the same Python
  retarget.
- `PlayAnimation` itself works without an Animation Blueprint: the single-node instance plays the asset (the log
  confirms the clip and its skeleton), and bone positions change frame to frame.

## Recommendation

**Core-posed bones as the main path.** It is proven on the real engine, costs microseconds for 80 joints, needs no
editor-made asset, and matches the design (the core already computes joints). Use engine clips only where a
hand-animated cycle is worth it: locomotion polish, or a few action moves for the action layer. Feed them through
the Python IK-retarget batch, once the rig scale problem is fixed, and **sample them in the core**. The core would
read the clip's bone curves (an import step that bakes the retargeted clip to our own data), so the engine still only
skins. That way one posing path serves everything, and no Animation Blueprint ever enters the shell.

## API facts (UE 5.8.4) for the Linux gate

- `class UPoseableMeshComponent : public USkinnedMeshComponent`, `Engine/Classes/Components/PoseableMeshComponent.h:17`;
  `TArray<FTransform> BoneSpaceTransforms` (parent-relative, public in practice: declared after
  `GENERATED_UCLASS_BODY()`, :28); `void SetBoneTransformByName(FName, const FTransform&, EBoneSpaces::Type)` :34
  (also Location / Rotation / Scale variants :37-43); `void MarkRefreshTransformDirty()` :77;
  `void RefreshBoneTransforms(FActorComponentTickFunction* = NULL)` :64.
- `namespace EBoneSpaces { enum Type : int { WorldSpace, ComponentSpace /* LocalSpace commented out */ }; }`,
  `Engine/Classes/Components/SkinnedMeshComponent.h:135-147`, so parent-space posing goes through
  `BoneSpaceTransforms`, not through `SetBoneTransformByName`.
- `virtual void USkinnedMeshComponent::SetSkinnedAssetAndUpdate(USkinnedAsset*, bool bReinitPose = true)`
  `SkinnedMeshComponent.h:1208` (`SetSkeletalMesh` on this class is `UE_DEPRECATED(5.1)` :1184);
  `USkinnedAsset* GetSkinnedAsset() const` :1223;
  `FVector GetBoneLocation(FName, EBoneSpaces::Type Space = WorldSpace) const` :2014.
- `virtual const FReferenceSkeleton& USkinnedAsset::GetRefSkeleton() const`, `Engine/Classes/Engine/SkinnedAsset.h:57`.
- `struct FReferenceSkeleton`, `Engine/Public/ReferenceSkeleton.h:99`: `int32 GetNum() const` :245,
  `const TArray<FTransform>& GetRefBonePose() const` :267, `int32 FindBoneIndex(const FName&) const` :315,
  `FName GetBoneName(const int32) const` :346, `int32 GetParentIndex(const int32) const` :351.
- `void USkeletalMeshComponent::PlayAnimation(UAnimationAsset* NewAnimToPlay, bool bLooping)`,
  `Engine/Classes/Components/SkeletalMeshComponent.h:1258`; `SetAnimationMode` :1246, `SetAnimation` :1267,
  `Play(bool)` :1276. `USkeleton* UAnimationAsset::GetSkeleton() const`, `Animation/AnimationAsset.h:1187`
  (needs `Animation/Skeleton.h` to use the result).
- Python (editor): `unreal.IKRigController.get_controller(rig)` with `set_skeletal_mesh`,
  `apply_auto_generated_retarget_definition`, `apply_auto_fbik`, `get_retarget_chains`, `get_retarget_root`;
  `unreal.IKRetargeterController` with `set_ik_rig(RetargetSourceOrTarget, rig)`, `add_default_ops`,
  `auto_map_chains(AutoMapChainType, bool)`, `auto_align_all_bones`;
  `unreal.IKRetargetBatchOperation.duplicate_and_retarget(assets_to_retarget: Array[AssetData], source_mesh,
  target_mesh, ik_retarget_asset, search, replace, prefix, suffix, target_path, use_source_path,
  include_referenced_assets, overwrite_existing_files)` (deprecated 5.8; `run_batch_retarget` replaces it);
  `Skeleton.compatible_skeletons` (read / write); `SkeletalMesh.skeleton` is **read-only**.
- Interchange: a skinned FBX → SkeletalMesh + `<name>_Skeleton` + `<name>_PhysicsAsset`; a skinned meshopt GLB →
  nothing (`ensure` in GLTFCore).


---

# Round 8 - the engine plays the maquette's play-through by itself

Full report, pictures and log lines: `replay1/REPORT.md`.

- **Build:** Core failed at the round's commit, so the shell was built with Core of `da914c1` (local only):
  - The error: `st_world.cpp(32,12): error C2660: 'st::CameraDirector::fill': function does not take 1
    arguments`.
  - With that Core, the build had 0 errors and 0 warnings, including `Shell/Demo/st_demo_replay.cpp`. No
    shell changes were needed.
- **At `d1b9cd7`:** the link failed with 14 unresolved `st::World` members, because `st_world_hour.cpp`
  was not in git.
- **At `736b7ff`, after `629e296` added that file:** Core built and linked, but the shell failed with
  `LNK2001 ASunturnPlayerController::EndPlay`, because its `.cpp` was not yet committed. I did not stub it.
- **Final, at `abdfe0f`:** 0 errors, 0 warnings, no local change. Run (a) on this real Core is again
  `RESULT OK` (same digests, 87 updates per second, exit 0).
- **Runs:** run (a) (direct input) and run (b) (`-SunturnDemoReplayKeys`) both ended `RESULT OK`:
  - 10 / 10 marks, 71 / 71 events, digest `a94078ac4b25c0dc`, exit 0 / 0;
  - 86 and 88 updates per second; 0 frames waited in (b);
  - the action times match `playthrough.txt` within 0.1 s.
- **Pictures:** all five as specified. With three prompts the prompt text overflows its panel.
- **Esc:** quits in `-game` within 1.9 s, exit 0; `EKeys::Escape` is VERIFIED.
- **Tuning:** recommended `exposure_ev_night` 0.8 and `garden.lamps.cd` 4 (`probe_demo.json` not committed).
  The dusk stays lavender: that is the sky colour, not the exposure.
- **Facts:** `FFileHelper::GenerateNextBitmapFilename` is at `FileHelper.cpp:861`; a fresh run reuses the
  lowest free number. `RequestExitWithStatus` is declared at `GenericPlatformMisc.h:1096`.


---

# Round 9 - KF1 in the engine

Full report, pictures (A, B with letterbox, A close-up, side by side with Blender) and measurements: `kf1/REPORT.md`.

- **Build and import:** build 0 errors / 0 warnings. 46 new `sat`/`chr`/`cmn` meshes imported (0 errors;
  6 harmless Interchange "Renamed items" warnings).
- **Shell, behind the probe file:**
  - `-SunturnCam=A|B` (2.39 letterbox kept under `-SunturnNoHud`), `-SunturnCamLook`, `-SunturnCamFov`;
  - lights from the file in candela and lux;
  - the fixed night mood (manual exposure, fog, grade, sky luminance and hue);
  - run-time emission on static slots.
  - No core change.
- **Light levels:** with exposure −2 EV, sky luminance ×100, sky light 3 and Rayleigh (0.30, 0.45, 1), frame A
  measures as the previz: moonlit wall L 0.273 vs 0.271; pool 0.867 vs 0.895; cobbles 0.157 vs 0.164.
- **Lumen holds the honey pool**, and the cobbles' wet line works.
- **Missing:** the glass does not glow (translucent emission has no effect, A/B tested), no halo, no stars,
  and the pierced cap throws a solid shadow.
- **Frame rate:** 146 / 153 / 150 fps.
- **Replay:** round 8 run (a) still `RESULT OK`.
- **New engine facts:** the sky luminance factor feeds the sky-light capture; manual exposure puts white at
  1.2 nits × 2^−bias; `FParse::Value` stops at commas unless told not to.


---

# Round 10 - the whole core under MSVC

Full report: `core9/REPORT.md`.

- **Commit built:** `e4f322c`; `git status --porcelain -- Sunturn/Source` was empty.
- **Build:** `Derle.bat` gave **0 errors, 0 warnings** (51 s). A `-Rebuild` of the module (all 37 core files,
  `Shell/Demo` and the shell in one MSVC run) gave **0 errors, 0 warnings** (65 s).
- **Switches:** `/fp:precise`; no `/arch:`; `/W4` with `/wd4244 /wd4267` (narrowing conversions are silent)
  and `/we4456 /we4458 /we4459 /we4668 /we4702`; `/std:c++20 /permissive-`; `/Zc:__cplusplus /Zc:inline
  /Zc:preprocessor /Zc:strictStrings-`; `/GR- /EHsc`.
- **Unity:** `bUseUnity = false` (`Sunturn.Build.cs:22`). The only `BuildConfiguration.xml` (`%APPDATA%`) is
  empty.
- **Replay:** run (a) `RESULT OK`, 10/10 digests as round 8 (last `a94078ac4b25c0dc`), 71/71 events,
  exit 0.
- **Changes:** none.


---

# Round 11 - Lale moves in the engine

Full report, captures, sheets and recording: `motion1/REPORT.md`.

- **Import:** Lale's draft FBX imported headless (Interchange): 112 bones, the dump's 111 plus the armature
  node `lale_rig` at scale 100. The reference pose matches the brief to within a centimetre; no import
  rotation.
- **Playback:** `-SunturnSkelTest=dump` writes the core's 111 joints every frame against the mesh's own
  parents, about 10 µs per frame. Root motion, a follow camera and a burst of 37 stills plus a 48-frame
  flip book run in one go each.
- **Skin:** no exploded vertices. The coat opens over the legs and parts at the vent, the braid hangs
  back, the landing reads feet → hem → compression, the strike's hit-stop holds exactly.
- **Mirror:** at relative scale X = −1 it renders correctly.
- **Recording:** made with ffmpeg `ddagrab` (gdigrab cannot see a D3D12 window), cropped to the game
  window.
- **Seen:** a pole pop just after the walk starts, a 2–3-frame strike wind-up, coat panels near
  horizontal at the jump's peak, and a near-black draft coat material.
