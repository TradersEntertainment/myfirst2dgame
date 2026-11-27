# Report: shell:cpp-probe (shell workflow)

## SUNTURN UE5 scaffold and shell probe: report

**Status:** The project scaffold, all 13 shell subsystems, the probe scene, the three fonts and the facts updates are written. None of it has been compiled against a real Unreal Engine; that isn't possible on this machine. What I did instead is below under "What was verified".

### Files written (all under /home/user/myfirst2dgame/Sunturn/ unless a full path is given)

**Project files**
- `Sunturn.uproject` (template from UE_API_FACTS §3.1)
- `Source/Sunturn.Target.cs` and `Source/SunturnEditor.Target.cs`
- `Source/Sunturn/Sunturn.Build.cs`
  - No PCH, no unity build, C++20.
  - `PrivateIncludePaths.Add(ModuleDirectory)`.
  - Modules: Core, CoreUObject, Engine, InputCore, Slate, SlateCore, Json. RHI is left out.
  - Exceptions and RTTI stay off, so the std-only `Core/` code builds as-is.
- `Config/DefaultEngine.ini`: Lumen, virtual shadow maps, mesh distance fields, static lighting off, auto exposure with the extended EV100 range, TSR, DX12/SM6, Entry map, `GlobalDefaultGameMode=/Script/Sunturn.SunturnGameMode`, volumetric fog grid size 8.
- `Config/DefaultGame.ini`: `Sunturn/Data` staged as loose (non-UFS) files; `/Game/Sunturn/Gen` always cooked; Entry map cooked.
- `Config/DefaultInput.ini`: comments only. It contains the legacy-input fallback lines, commented out.
- No `DefaultEditor.ini`; it isn't needed.

**Shell code** (`Source/Sunturn/Shell/`, 31 files, about 5,300 lines, pure ASCII, every Turkish letter written as a `\u` escape)
- `SunturnModule.cpp`, `SunturnLog.h`: module and `LogSunturn`.
- `SunturnSpace.h`: the only S→U conversion (position, quaternion, scale, yaw, vertical→horizontal FOV). It uses S-only types so S and U values can't be mixed by accident.
- `SunturnFrame.h`: plain structs mirroring `st::InputState` / `st::FrameView` (input, sky, placements, props, lights, camera, ambience, UI draw list).
- `SunturnFiles.h/.cpp`: UTF-8 file reading, JSON loading, a locale-proof number parser, `#RRGGBB` colour parsing.
- `SunturnAssetLibrary.h/.cpp`: lookup order is manifest path, then `/Game/Sunturn/Gen/Meshes/<id>/<id>.<id>`, then a pink placeholder box. It also handles engine `shape_*` ids, sounds, textures and enhancement materials. It lists material slots, discovers parameter names (`UMaterialInstance` arrays plus names from the manifest), picks the emissive controls, and counts hits and misses.
- `SunturnScenery.h/.cpp`: one instanced mesh component per (asset, tint, shadow) group; props and point/spot lights (candela) addressed by stable id; emissive scaling and tinting.
- `SunturnSkyRig.h/.cpp`: sun and moon (atmosphere light index 0 and 1), sky atmosphere, sky light with real-time capture, height fog with volumetric fog, clouds (only if the default cloud material loads, and never with `-SunturnSafe`), and an unbound post-process. `Apply()` sets everything every frame.
- `SunturnCameraRig.h/.cpp`: position and look-at, vertical→horizontal FOV from the real viewport, depth of field (focus distance, f-stop, sensor width), physical-camera exposure off.
- `SunturnAudio.h/.cpp`: day/night ambience beds cross-faded with `AdjustVolume`, plus UI one-shots. This is an extra beyond the task list.
- `SunturnPlayerController.h/.cpp`: key and gamepad polling into `FSunturnInput`; key presses and wheel notches are kept until the director takes them.
- `SunturnHUD.h/.cpp`: draw-list renderer on a 1920×1080 virtual canvas, scaled and letterboxed.
  - Shapes: rects, rounded rects and filled circles from non-overlapping strips; lines; arcs as short segments; images.
  - Text: three font ids, letter spacing drawn glyph by glyph, alignment from the width measured on the previous frame.
  - Fonts: TTF through Slate font info, with a per-font fallback to the engine font.
- `SunturnDiagnostics.h/.cpp`: logging with a ring buffer, the F1 overlay, and the F9 report `Saved/SunturnDiagnostics.txt`. The report contains engine version, platform and build, data folder, manifest summary, missing assets, slots and parameter names, lighting state, camera, lights, live values of 24 console variables, and the recent log.
- `SunturnGameMode.h/.cpp`, `SunturnDirector.h/.cpp`.
- `SunturnProbe.h/.cpp`, `SunturnProbeSky.h/.cpp` (24-hour mood table, monotone cubic interpolation, tilted sun/moon arc), `SunturnProbeUi.cpp`.

**Data**
- `Content/Sunturn/Data/probe.json`: Turkish/English texts, placeholder sizes, rows of shapes in the fore/play/near/mid/far layers, the calibration set, lantern, ambience and UI sound ids.
- `Content/Sunturn/Data/fonts/`
  - `title.ttf`: Cormorant Garamond at weight 600, about 507 KB.
  - `ui.ttf`: Nunito at weight 600, about 82 KB.
  - `hand.ttf`: Patrick Hand, about 204 KB.
  - Three `OFL_*.txt` licence files and `FONTS.txt` (sources and modifications).
  - The two variable fonts were turned into static fonts and all three were subset with fontTools.
  - fontTools confirms all of ğ ü ş ı ö ç İ Ğ Ü Ş Ö Ç â î û · — … are present, plus every character used in probe.json.

**Facts files**
- `/home/user/myfirst2dgame/docs/ue_api_facts.json` and `/home/user/myfirst2dgame/docs/UE_API_FACTS.md`. The markdown has a new section 10b, and the section 11 counts were recomputed (members are now 752 VERIFIED, 339 KNOWN, 19 UNSURE).
  - **Checked against Epic's Python reference:** `FTextureParameterValue` (`parameter_info` / `parameter_value`, MaterialInstance.h).
  - **Added as KNOWN:** FString operators and `TrimStartAndEnd`; TArray/TMap/TSet range-for, `Contains` and `Find`; `TPair`; `TSharedPtr` / `TSharedRef`; TObjectPtr/TWeakObjectPtr operators; FVector/FVector2D operators; `FJsonValue::TryGet*`; `FJsonObject::Values`, `TryGetBoolField`, `TryGetArrayField`; `StaticClass`; `FTexture` / `FTextureResource` (TextureResource.h).
  - **Engine content paths:** the BasicShapes meshes and BasicShapeMaterial are KNOWN; its `"Color"` parameter is UNSURE.

### What was verified, and what was not
- **Mock compile.** I built stub headers generated from ue_api_facts.json, plus hand stubs for Core/CoreUObject/Json and mocks of the generated headers. A member that isn't in the facts fails to compile.
  - Ran every shell .cpp with g++ 13 and clang 18, `-Wall -Wextra -Wshadow`, in a UTF-16 TCHAR mode and a narrow mode with printf format checking. All four modes are clean.
  - Self-tests showed the setup catches: a `UE_LOG` format mismatch, use of an API not in the facts, a missing include, and a local shadowing an inherited engine member (g++ only, like MSVC C4458).
  - Identifiers were also cross-checked against 119 reflected properties of AActor, AController, APlayerController, AHUD and AGameModeBase taken from the Python pages: no collisions.
- **Real bug caught by the mock:** `FTextureResource` → `const FTexture*` needs `TextureResource.h`, which I added.
- **UHT risk removed:** I moved brace-initialised arrays out of the HUD's UCLASS body.
- **Native runtime test passes.** It covered the mood curves over 24 h (finite, non-negative, no overshoot, largest lux step 0.045 per 0.005 h), the parser including "6,5", hex colours, the S→U position and quaternion mapping, yaw direction, and FOV 24.7° → 42.536° at 16:9.
- **Not verified:** real UHT, MSVC, linking, any runtime behaviour, how the rendering looks, the exact Slate font pixel size, and engine content paths. The mock tooling lives in the scratchpad (`.../scratchpad/mock/gen.py`, `check.sh`, `hand/`), not in the repo. It's worth moving to `native/` or `pipeline/`, which belong to other teams.

### Symbol table summary
- **Engine modules (exact, from compiler-tagged uses in the shell sources):** 212 symbols. 155 VERIFIED, 54 KNOWN, 3 UNSURE.
  - The 3 UNSURE: the `FSlateFontInfo(FString, float)` constructor, the `FCanvasTextItem` Slate-font overload, and `EKeys::MouseWheelAxis`.
  - Includes used:
    - actors and game framework: GameFramework/Actor.h, PlayerController.h, HUD.h, GameModeBase.h, GameUserSettings.h; Engine/World.h; Engine/EngineTypes.h; Engine/Scene.h
    - components: Components/SceneComponent.h, StaticMeshComponent.h, InstancedStaticMeshComponent.h, MeshComponent.h, PointLightComponent.h, SpotLightComponent.h, DirectionalLightComponent.h, SkyLightComponent.h, SkyAtmosphereComponent.h, ExponentialHeightFogComponent.h, VolumetricCloudComponent.h, PostProcessComponent.h, AudioComponent.h; Camera/CameraComponent.h
    - assets and materials: Engine/StaticMesh.h, Engine/Texture2D.h, TextureResource.h, Materials/MaterialInstance.h, Materials/MaterialInterface.h, Sound/SoundBase.h, Sound/SoundWave.h
    - HUD and fonts: CanvasItem.h, Engine/Canvas.h, Engine/Font.h, Engine/Engine.h, Fonts/SlateFontInfo.h
    - other: Kismet/GameplayStatics.h, Kismet/KismetSystemLibrary.h, InputCoreTypes.h
- **Core / CoreUObject / Json (hand census, about 70 symbols):**
  - VERIFIED: the 6 FPaths functions.
  - UNSURE: `FJsonSerializer::Deserialize`.
  - Everything else KNOWN: FString, containers, maths, `FUTF8ToTCHAR`, `FFileHelper`, `IFileManager`, `FParse`, `FCommandLine`, `FDateTime`, `FEngineVersion`, the console manager, `NewObject` / `LoadObject` / `Cast`, TObjectPtr/TWeakObjectPtr, logging, module macros, `GEngine->GetLargeFont`.

### UNSURE dependencies and their fallbacks
1. **Slate font path** (`FSlateFontInfo(path, size)` + `FCanvasTextItem` Slate overload). Both calls are isolated in one function, `ASunturnHUD::DrawSlateRun`.
   - If it fails to compile, replace its body with `return false;` (the comment in the code says so); all text then uses the engine font.
   - At runtime: a missing TTF, or a font that draws nothing, falls back to `GEngine->GetLargeFont()` for that font only; a null `GEngine` means no text but no crash.
2. **`FJsonSerializer::Deserialize`** is called in the two-argument form, which works on every version I know (newer engines only add an optional flags argument).
   - A failed manifest parse means "import not run": placeholders plus the on-screen note.
   - A failed probe.json parse means a built-in minimal scene.
3. **`EKeys::MouseWheelAxis`**: the controller reads both the scroll-up/down key presses and the wheel axis, and uses whichever reports. Tab+A/D and LB/RB turn the hour without the wheel.
4. **Default cloud material path** is loaded with `LOAD_NoWarn | LOAD_Quiet`; if it's null there is no cloud component.
5. **BasicShapeMaterial `"Color"` parameter**: unknown names are ignored by the engine, so the stand-ins just stay grey.
6. **Twilight assumption (behaviour, not API).** The sky rig keeps the sun at 2.5 lux from 16° below the horizon to 2° above it, so the atmosphere glows at blue hour. This relies on UE blocking a below-horizon sun from lighting the ground. If the ground looks lit at blue hour, set `TwilightSkyLux` to 0 in `SunturnSkyRig.cpp`. The F9 report shows both the core value and the value actually set.

The emissive engine-shape stand-in was **skipped**: no emissive engine material is VERIFIED or KNOWN. Emissive control is still exercised through `cal_board`'s `emit_test` slot once the import has run.

### Runtime walkthrough (first frame and failure cases)
1. **Startup order.**
   - The engine loads `/Engine/Maps/Entry` and logs in the player, creating our controller and HUD.
   - `ASunturnGameMode::StartPlay` spawns the director. Its constructor makes the root and camera; `BeginPlay` then runs right away.
2. **Director `BeginPlay`.**
   - Reads `-SunturnSafe` and checks that the data folder exists.
   - Creates the 5 subsystems (`NewObject`, kept in `UPROPERTY` fields).
   - Loads the manifest, then probe.json and the placeholder sizes, then builds the sky rig (it reads the manifest for the painterly material).
   - Applies `-SunturnHour=`, records the current scalability level, and binds the player controller (prerequisite tick, `SetDirector`, `SetViewTarget`).
3. **No player controller yet:** `Tick` retries every frame, with a 16:9 FOV and empty input meanwhile. The HUD shows "SUNTURN …" until the director registers. A wrong controller class is logged as an error.
4. **Each tick:** input → F1/F2/F5/F9 → probe update → statics (rebuilt only when the revision changes; synchronous loads on the first frame) → props, lights, ambience → sky → camera → UI list. The HUD draws later in the same frame.
5. **Manifest missing:** pink boxes at the calibration sizes, the TR/EN "import has not run" note, and a warning in the log and overlay.
6. **Data folder missing:** only a noon sky and the large TR/EN message; no scene is built.

### Three things most likely to fail on the owner's machine
1. **Core files compiled in the same module.** The other team's `Core/*.cpp` files are built by MSVC under UE's flags in the same module. Any MSVC-only warning-as-error there breaks the whole build before the shell matters. I can't check it here; I'd suggest the core team runs an MSVC-like `clang-cl /W4` pass.
2. **HUD text through the Slate font path** (two UNSURE calls). The risk is a compile error on a newer engine (one-line fix described above), or text at the wrong pixel size. I assumed points = px × 0.75 at 96 DPI; the F1 overlay prints requested vs drawn height. Glyph-by-glyph letter spacing also drops kerning in the title.
3. **Lighting balance rather than a crash.**
   - With 10-lux sun, a narrow −0.5…4 EV100 clamp, the twilight floor, fog colours and the 6-step F2 cycle, dusk and night may look too dark, too bright or too foggy.
   - The interaction between ISM and BasicShapeMaterial's usage flag only matters in packaged builds.
   - Also likely to confuse a beginner:
     - the blank `EngineAssociation` needs "Switch Unreal Engine version", then generating Visual Studio files;
     - in PIE, keys only respond after clicking into the viewport;
     - turning on mesh distance fields needs an editor restart.

