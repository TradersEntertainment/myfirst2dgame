# SUNTURN — Unreal Engine API facts (verified reference)

This is the **only** engine surface the Unreal shell (`Sunturn/Source/Sunturn/Shell/`) and the editor
setup script (`Sunturn/Content/Python/`) may use (TECH_SPEC §9.1). The machine-readable twin is
`docs/ue_api_facts.json`; the mock-compile stub headers are generated from it, so **a member that is not
in the JSON does not exist** as far as the shell is concerned.

Unreal cannot run on the development machine. On **2026-11-27** the shell was compiled for the first time against a real engine (UE 5.8.4, MSVC 14.44, on the owner's PC): it built with 0 errors, and the facts that build settled are recorded in §2b and marked `[real build 2026-11-27]` in the JSON. Everything not marked that way is still from the documentation or from memory. The PC helper's **Round 3** (same day: run-time UFont text, instanced-mesh usage on imported material instances, tinted stand-ins, ray tracing pinned off) is folded in as §2c and marked `[real build 2026-11-27, round 3]`. **Round 7** (characters: skinned mesh import, code-posed bones with `UPoseableMeshComponent`, `PlayAnimation`, IK retargeting from Python) is folded in as §2d and marked `[real build 2026-11-27, round 7]`. Rounds 4-6 have no section here (no `real_builds` record either). **Rounds 9, 10 and 11** (KF1 in the engine; the whole core under MSVC; the core's motion on Lale's skinned mesh) are folded in as §2f and marked `[real build 2026-11-27, round 9]` / `[real build 2026-11-27, round 11]` (round 10 changed no source: `real_builds` only). Round 8 has no section here. The **v1.0 sprint** (2026-12-01: written and built on the owner's PC, editor target and Shipping package, before the Linux gate saw it) is folded in as §2g and marked `[real build 2026-12-01, v1.0 sprint]`; most of it is VERIFIED call forms of commit `a7e4c95`.

## 0. How this was produced and what the labels mean

- Source (a): Epic's Unreal **Python API reference** (static HTML, documents **UE 5.8**), class pages at
  `https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/<Name>` (classes, structs and
  enums all live under `/class/`; module functions under `/module/unreal`; the index page lists 11 675 type
  names). 283 pages were downloaded once into `/tmp/sunturn-apifacts/pages/` and parsed by
  `/tmp/sunturn-apifacts/tools/parse.py`. The builder (`tools/build.py` + `facts_*.py`) **looks up every
  `python` name in the parsed pages and refuses to label anything VERIFIED unless the name is present**; for
  UFUNCTIONs it also compares the C++ parameter count with the Python parameter list (mismatches were fixed
  or explained as K2_/out-parameter differences).
- Source (b): knowledge of the C++ API for non-reflected things (core types, templates, macros, build system).

| label | meaning | rule for shell code |
|---|---|---|
| **VERIFIED** | The reflected name was found in the 5.8 Python reference (the `python` column gives the exact name matched). The C++ spelling is derived from it (`fog_density` ↔ `FogDensity`, `enable_volumetric_fog` ↔ `bEnableVolumetricFog`). **Or** (since 2026-11-27) the declaration was read in the real UE 5.8.4 headers or the call compiled against UE 5.8.4 — the note then names the engine file and line and says "compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27". **Or** (since PC round 9, §2f) it is a **VERIFIED call form**: the call compiled in a real build but no engine declaration is quoted — the note names the PC round, the commit and the *shell* file and line of the call (checked against git history by the lint), and says what is **not** verified. | Use freely, but read the version notes: 5.8 docs also list members that do not exist in 5.5. A *call form* entry: use exactly that form (same number and types of arguments); the stubs declare nothing wider. |
| **KNOWN** | Not reflected (or only the C++ overload differs from the reflected one). Long-stable API, signature known with high confidence. | Use. |
| **UNSURE** | Anything else. | Never depend on it without the fallback written next to it. |
| **candidate** (extra mark on UNSURE) | JSON field `"candidate": "<tag>"`: engine API the shell reaches **only behind a C++20 `requires` check** with a working fallback (TECH_SPEC 9.6). Feel lab phase 0 (2026-11-27). | Only inside a `requires`-guarded branch. The stubs declare it inside `#ifdef STUB_CANDIDATE_<TAG>`; `native/mock_compile.sh` compiles each requires-using file once per candidate set (`cand-a`, `cand-b`) so every branch compiles, while the normal runs see no candidate and compile the fallback. Promote only from the real header (file and line). |
| **DEPRECATED x.y** (extra mark) | The real engine declares it `UE_DEPRECATED(x.y, ...)` (JSON field `"deprecated": "x.y"`). | **Do not use.** Unreal removes deprecated API about two releases later. The mock-compile stubs declare it `[[deprecated]]` and the mock compile fails on any use. |

Important caveat on VERIFIED: the Python reference proves the **name** of a reflected member and its
reflected parameter types. It does **not** prove (1) the exact C++ casing of enumerators (Python upper-cases
them: `VT_BLEND_LINEAR` is C++ `VTBlend_Linear`), (2) default arguments, (3) C++ access level (some
UPROPERTYs are private/protected in C++ and must be reached through setters), (4) that the member existed in
5.3–5.5. Where any of these matter, the note column says so.

Counts (from `ue_api_facts.json`): see §11. Target engine per TECH_SPEC: **UE 5.5 or newer, Windows**.

---

## 1. Rules for anyone writing shell code against this file

1. Only call what is listed. If you need something else, add it here first (verify it the same way).
2. Prefer **setters** (`SetFogDensity`) over writing UPROPERTY fields on registered components: setters
   push the change to the render thread (`MarkRenderStateDirty`); raw field writes after registration are
   often ignored until something else dirties the component. Raw field writes are fine **before**
   `RegisterComponent()` (constructor or right after `NewObject`). Exception: `UPostProcessComponent::Settings`
   and `UCameraComponent::PostProcessSettings` are read every frame — mutate them directly.
3. Every UObject you create or load and want to keep goes into a `UPROPERTY()` member
   (`TObjectPtr<T>`, `TArray<TObjectPtr<T>>`, `TMap<FString, TObjectPtr<T>>`). Otherwise GC frees it.
4. Every enhancement path has a fallback that is itself KNOWN/VERIFIED (TECH_SPEC §0.4).
5. Never assume an imported asset's name or a material parameter name — the manifest written by the editor
   script (which discovers names with VERIFIED editor APIs) is the source of truth.

---

## 2. Version notes UE 5.3 → 5.8 (things the shell must be careful with)

| area | change | what to do |
|---|---|---|
| Math | UE5 large-world coordinates: `FVector`, `FVector2D`, `FRotator`, `FQuat`, `FTransform`, `FVector4` are **double**. `FVector3f`/`FVector2f` are float. `FLinearColor` stays float. | Convert core floats with `FVector(double(x), …)`; write `static_cast<float>` when going back. Implicit double→float conversions warn (C4244) and may be errors. |
| Time | `UGameplayStatics::GetRealTimeSeconds/GetTimeSeconds`, `UWorld::GetTimeSeconds` return **double** (float in UE4). | Store in `double`. |
| Height fog | Member `FogInscatteringColor` renamed **`FogInscatteringLuminance`** (5.1); setter is still `SetFogInscatteringColor`. `SetVolumetricFogAlbedo` takes **FColor**. | Use the setters only. |
| Height fog (5.8 docs) | New members (`enable_fsss`, `end_distance`, holdout, …) are late additions. | Do not use anything not in the JSON. |
| Sky atmosphere | `SetSkyAndAerialPerspectiveLuminanceFactor` and `SetHoldout` are late additions. Engine typo `SetAerialPespectiveViewDistanceScale` is the real name. | Use only the basic setters; treat the late ones as absent. |
| Post-process | 5.8 lists `vignette_color/size/center/softness/type/texture`, `tonemapping_method`, `sharpen`, `temperature_type` (late or new). `ToneCurveAmount` 5.0+, `LocalExposure*` 5.1+. | Shell uses only the fields in the JSON (`VignetteIntensity`, not colour/size). |
| Blendable location | `BL_AfterTonemapping`/`BL_BeforeTonemapping`/`BL_BeforeTranslucency` were renamed to `BL_SceneColorAfterTonemapping`/`BL_SceneColorAfterDOF`/`BL_SceneColorBeforeDOF`/`BL_TranslucencyAfterDOF` around **5.3** (exact version UNSURE). | Editor script: try the new Python name, then the old via `getattr`. |
| Light units | `ELightUnits::EV` and `ELightUnits::Nits` are late additions. | Use `Candelas` only. |
| Interchange | glTF goes through Interchange (default since ~5.2). `ImportAssetParameters` gained fields over 5.x (`replace_existing`, `destination_name`, `force_show_dialog`); `InterchangeManager.import_asset` return type changed (bool → list). `combine_static_meshes` deprecated in 5.8 (`combine_static_meshes_behavior`). `AssetImportTask.result` deprecated in 5.8. | Every property set in `try/except`; never rely on return values; verify with the asset registry. |
| Asset registry | `AssetData.object_path` removed (5.1); `asset_class` (Name) deprecated → `asset_class_path` (TopLevelAssetPath). | Build paths as `f"{package_name}.{asset_name}"`; class from `asset_class_path.asset_name` with fallback to `asset_class`. |
| Materials (Python) | `recompile_material` returns error strings in 5.8 (None before). `set_material_usage` deprecated in 5.8 (`set_base_material_usage`). | Handle both. |
| Fonts | `FSlateFontInfo::Size` became `float` (was int32) in 5.1. | Pass an int literal or float, never take its address as `int32*`. |
| Fonts (5.6) | **Real header, 5.8.4:** every string/name constructor of `FSlateFontInfo` (`FString`, `FName`, `ANSICHAR*`, `WIDECHAR*`) is `UE_DEPRECATED(5.6, "Use constructor with FCompositeFont instead.")` (`SlateFontInfo.h:245-276`); the first build warned C4996. | Do not use them. For a TTF file use the run-time UFont of the next row. |
| Canvas text (5.8) | **From the 5.8.4 source:** `FCanvasTextItem` with an `FSlateFontInfo` whose `FontObject` is null (any font made from a file, e.g. the composite-font constructor) **never draws** (`HasValidText()` is `Font != nullptr`, `CanvasItem.cpp:951-953`). | **Run-time UFont (Round 3, compiled and drawn on 5.8.4):** `NewObject<UFont>(this, NAME_None, RF_Transient)`, `FontCacheType = EFontCacheType::Runtime`, `GetMutableInternalCompositeFont() = FCompositeFont(NAME_None, Path, EFontHinting::Default, EFontLoadingPolicy::LazyLoad)`, keep it in a `UPROPERTY`, draw with `FCanvasTextItem(Pos, Text, FSlateFontInfo(Font, Points), Color)`. No font asset needed (§5.5). |
| Ray tracing (5.8.4) | `r.RayTracing` defaults to 0 on Windows (`DeferredShadingRenderer.cpp:278-279`); `r.Lumen.HardwareRayTracing` defaults to 1 "when available" (`LumenHardwareRayTracingCommon.cpp:17-18`), so an F9 value of 1 does not mean hardware RT is active. | Both pinned to False in `DefaultEngine.ini` (Round 3); F9 lists both. |
| Material usage (5.8) | Imported glTF material instances lack the instanced-static-mesh usage; `UMaterialInstance::SetMaterialUsage` auto-fixes only in the editor outside Play, so `-game` and cooked builds draw the Default Material. Instances can override usage flags themselves (`base_property_overrides`). | Editor setup ORs bit 7 (`MATUSAGE_InstancedStaticMeshes`) into `override_usage_flags` and `usage_flags`, calls `update_material_instance`, saves (§6.8). |
| Containers | `TArray::SetNum(N, bool)` → `SetNum(N, EAllowShrinking)` (5.4). | Call `SetNum(N)` with one argument. |
| File I/O | `FFileHelper::SaveStringToFile` first parameter became `FStringView`. | Pass an `FString`; converts implicitly. |
| Textures | `UTexture2D::Resource` member replaced by `GetResource()` (5.0). | Use `GetResource()`. |
| Static mesh | `UStaticMesh::StaticMaterials` private since 4.27; `UStaticMeshComponent::StaticMesh` private in 5.x. | `GetStaticMaterials()`, `GetStaticMesh()`. |
| ISM | `AddInstance(Transform, bWorldSpace)` gained `bWorldSpace` in 5.0; `AddInstances` gained `bUpdateNavigation` later. | Call `AddInstance(T)` / `AddInstances(Ts, false)`. |
| Input | UE 5.1+ makes Enhanced Input the default player-input class (**confirmed on 5.8.4**: the editor writes `DefaultPlayerInputClass=/Script/EnhancedInput.EnhancedPlayerInput` into DefaultInput.ini). `IsInputKeyDown`/`WasInputKeyJustPressed` still work (UEnhancedPlayerInput derives from UPlayerInput) — KNOWN to our best knowledge. | If key polling returns nothing on the owner's PC, add to `DefaultInput.ini`: `[/Script/Engine.InputSettings]` `DefaultPlayerInputClass=/Script/Engine.PlayerInput` and `DefaultInputComponentClass=/Script/Engine.InputComponent` (UNSURE fallback). |

---

## 2b. Facts from the first real build (UE 5.8.4, 2026-11-27)

Primary evidence: `docs/handoff/pc_runs/2026-11-27/REPORT.md` (a helper session on the owner's Windows 11 PC, real
engine headers and logs; build logs next to it). It **outranks** anything in this file written from memory. Every
JSON entry it changed carries `[real build 2026-11-27]` (round 2: `[real build 2026-11-27, round 2]`) and, in its
note, the engine file and line plus the words "compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27".

**Build environment** (also in the JSON under `real_builds`):

| item | value |
|---|---|
| Engine | UE **5.8.4**, Changelist 58902052, `++UE5+Release-5.8`, installed at `D:\Epic Games\UE_5.8` (not under `C:\Program Files`) |
| Compiler | UnrealBuildTool chose **Visual Studio 2022 / MSVC 14.44.35207** by itself, although **VS 2026 (MSVC 14.52)** is also installed — no switch needed |
| Windows SDK | **10.0.22621.0** |
| Include order | `EngineIncludeOrderVersion.Unreal5_8` |
| Result | First full build (UHT, 15 shell + 28 Core `.cpp`) **0 errors, 1 warning** (C4996, deprecated `FSlateFontInfo(FString, float)` at `SunturnHUD.cpp(72,34)`); after commit `80e775f` **0 errors, 0 warnings**. Round 2 (auto-capture code, commit `24c4f5a`): built first try, 0 warnings. No Core file needed a change. |

**Everything else the shell calls compiled as written** against 5.8.4 with MSVC 14.44. The three `requires`
checks all take the "available" branch on 5.8.4 (Slate file fonts, `FApp::GetGraphicsRHI`,
`PlayerInput->DebugExecBindings`).

Engine API settled by the build (details and lines in the §10 tables):

| API | what the real engine has | label now |
|---|---|---|
| `FSlateFontInfo(const FString&, float, EFontHinting = Default, const FFontOutlineSettings& = FFontOutlineSettings())` | public, `UE_DEPRECATED(5.6, ...)` — `Runtime/SlateCore/Public/Fonts/SlateFontInfo.h:245-246` | VERIFIED, **DEPRECATED 5.6** (stubs: `[[deprecated]]`) |
| `FSlateFontInfo` `FName` / `ANSICHAR*` / `WIDECHAR*` overloads | lines 256, 266, 276; reported deprecated the same way, parameter lists not quoted | UNSURE, **DEPRECATED 5.6** (not declared) |
| `FSlateFontInfo(TSharedPtr<const FCompositeFont> InCompositeFont, const float InSize, const FName& InTypefaceFontName = NAME_None, const FFontOutlineSettings& InOutlineSettings = FFontOutlineSettings())` | public, `SLATECORE_API` — `SlateFontInfo.h:227` | VERIFIED (new) |
| `struct FStandaloneCompositeFont : public FCompositeFont, public FGCObject`, ctor `(const FName& InFontName, FString InFontFilename, const EFontHinting InHinting, const EFontLoadingPolicy InLoadingPolicy)` | `Runtime/SlateCore/Public/Fonts/CompositeFont.h:494, 502`, header `Fonts/CompositeFont.h`, module **SlateCore** | VERIFIED (new) |
| `FCompositeFont`, `FFontOutlineSettings`, `EFontHinting::Default`, `EFontLoadingPolicy::LazyLoad` | types / enumerators the calls above use | VERIFIED (new; members not recorded) |
| `MakeShared<T>(Args...)` → `TSharedRef<T>`, converting to `TSharedPtr<const Base>` | the call compiled; the engine's legacy font path does the same (`SlateCore/Private/Fonts/LegacySlateFontInfoCache.cpp:88`; relative paths tried against `ProjectContentDir`, then `EngineContentDir`, lines 64-77) | KNOWN (new) |
| Slate overload of `FCanvasTextItem` (4 arguments) | compiled (the `requires` check took the true branch) — but **draws nothing** with a file font, see §2 | KNOWN (was UNSURE); 5th parameter not confirmed, dropped |
| `static CORE_API FString FApp::GetGraphicsRHI();` | public — `Runtime/Core/Public/Misc/App.h:104`; runtime value `D3D12 (SM6)` | VERIFIED (was UNSURE) |
| `APlayerController::PlayerInput` | `UPROPERTY(Transient) TObjectPtr<UPlayerInput> PlayerInput;`, **public** — `GameFramework/PlayerController.h:370` | VERIFIED (was KNOWN); access corrected to public |
| `UPlayerInput::DebugExecBindings` | `UPROPERTY(config, EditAnywhere, Category = "Input") TArray<struct FKeyBind> DebugExecBindings;`, **public** — `GameFramework/PlayerInput.h:467` | VERIFIED; access corrected to public |
| `FParse::Value` (FString), `FParse::Param` | `Misc/Parse.h:71` (with a 5th parameter `const TCHAR** OptStreamGotTo = nullptr`), `:127` | VERIFIED (were KNOWN) |
| `FChar::IsAlnum` | `static bool IsAlnum(CharType Char)` in `TChar<CharType>`, `Misc/Char.h:219`, reached through `CoreMinimal.h` | VERIFIED (new) |
| `IFileManager::Copy`, `COPY_OK` | `virtual uint32 Copy(const TCHAR* Dest, const TCHAR* Src, bool Replace=1, bool EvenIfReadOnly=0, bool Attributes=0, FCopyProgress* Progress = nullptr, EFileRead ReadFlags=FILEREAD_None, EFileWrite WriteFlags=FILEWRITE_None) = 0;` — `HAL/FileManager.h:110`; `COPY_OK = 0x00` line 37 | VERIFIED (new) |
| `UKismetSystemLibrary::QuitGame`, `EQuitPreference` | `KismetSystemLibrary.h:649`; `namespace EQuitPreference { enum Type : int { Quit, Background, }; }` lines 67-75; in PIE it only closes the PIE viewport | VERIFIED (notes, `Background` added) |
| `FPaths::Combine`, `FPaths::GetPath`, range-for over `FString` | used by the round-2 code, compiled; declarations not quoted | KNOWN (new) |

**Editor side (Python setup, 46 s, `3 meshes, 239 sounds, 0 errors`):**

- **Import layout.** A glTF `X` imported with `AssetImportTask` (`assettools_default`, which runs Interchange in
  5.8) to `/Game/Sunturn/Gen/Meshes/X` lands at **`/Game/Sunturn/Gen/Meshes/X/X/StaticMeshes/X`**, with sibling
  folders **`Materials/`** (one material per glTF material, named after it, e.g. `Materials/opaque`) and
  **`Textures/`** (e.g. `Textures/cal_board_basecolor`), all under `/Game/Sunturn/Gen/Meshes/X/X/`. Never build
  these paths by hand; the discovery recipe (§6.6) finds them.
- **`SoundFactory` formats on 5.8.4:** `wav, aif, aiff, ogg, flac, opus, mp3`. OGG imports work (all 239 sounds,
  every `.ogg` loop included).
- **Material usage:** imported materials used on an instanced static mesh component log `missing usage flag
  InstancedStaticMeshes! Default Material will be used in game.` and render with the default material until the
  usage is set and the material saved (REPORT §15 item 3).
- **Editor-written ini:** the editor re-serialises `[/Script/Engine.InputSettings]` into `DefaultInput.ini` (axis
  list, input flags, `DefaultPlayerInputClass=/Script/EnhancedInput.EnhancedPlayerInput`, `ConsoleKeys`). Those
  keys are in the ini table as VERIFIED with `engine_serialised` (the lint accepts the editor's values). The
  AndroidFileServer plugin (`EnabledByDefault`) writes a `SecurityToken` into `DefaultEngine.ini`; the project
  disables the plugin in `Sunturn.uproject` (commit `e646b40`).
- **Runtime observations** (not API facts): `r.Lumen.HardwareRayTracing` read 1 on the owner's PC (RTX 3090), with
  one intermittent GPU crash on the first frames (Lumen + virtual shadow maps); 130-140 fps at 1920x1080.
  **Corrected in Round 3:** that 1 was only the cvar's C++ default; the log says `Ray tracing is disabled ...
  (r.RayTracing=0)`, so hardware ray tracing was never active and the hang happened with software Lumen (§2c).

---

## 2c. Facts from Round 3 of the PC run (UE 5.8.4, 2026-11-27)

Primary evidence: `docs/handoff/pc_runs/2026-11-27/REPORT.md`, sections R3.1-R3.8 (commits `07339e8`, `17ee1aa`,
`85820c9`, `6a8f926`, `2296122`, `c98ec65`, all built and run on the owner's PC), and the five captures in
`docs/handoff/pc_runs/2026-11-27/auto3/`. JSON entries carry `[real build 2026-11-27, round 3]`. "Compiled" below
means compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27; "source" means read from the 5.8.4 source by the helper.

| API / fact | what the real engine has | label now |
|---|---|---|
| `UFont` | `UCLASS(MinimalAPI)`, `Engine/Classes/Engine/Font.h:109-110`; `FontCacheType` public UPROPERTY (line 116); `FCompositeFont& GetMutableInternalCompositeFont()` public inline (line 207). Compiled | VERIFIED (accessor new) |
| `EFontCacheType::Runtime` | `Font.h:17-25`; compiled. Underlying `uint8` not quoted | VERIFIED (new entry) |
| `UFont::GetCompositeFont()` | returns the internal composite font when `FontCacheType == Runtime` and `RuntimeFontSource == Asset` (default), `Engine/Private/Font.cpp:419-426` (source) | note |
| `FCompositeFont(const FName& InFontName, FString InFontFilename, const EFontHinting InHinting, const EFontLoadingPolicy InLoadingPolicy)` | `SlateCore/Public/Fonts/CompositeFont.h:442`; compiled | VERIFIED (new) |
| `FSlateFontInfo(const UObject* InFontObject, const float InSize, const FName& InTypefaceFontName = NAME_None, const FFontOutlineSettings& InOutlineSettings = FFontOutlineSettings())` | `SlateCore/Public/Fonts/SlateFontInfo.h:236`; compiled (with a run-time `UFont*`) | VERIFIED (was UNSURE, 3 parameters) |
| `FCanvasTextItem(const FVector2D&, const FText&, const FSlateFontInfo&, const FLinearColor&)` | `Engine/Public/CanvasItem.h:514`; compiled unguarded. Draws with `FontObject` = run-time UFont (F9: `TTF (runtime UFont); 76 px em drawn 92 px tall`); still draws **nothing** with a file-only font info (`CanvasItem.h:448-451`, `CanvasItem.cpp:951-953`) | VERIFIED (was KNOWN) |
| `FCanvasTextItem::DrawnSize` | `.Y` is the face's line height (`CharacterList.GetMaxHeight()`): 1.21x-1.44x the em is normal | note |
| `NewObject<T>(UObject* Outer, FName, EObjectFlags)` with `RF_Transient` | `NewObject<UFont>(this, NAME_None, RF_Transient)` compiled | VERIFIED; `RF_Transient` VERIFIED, `RF_NoFlags` KNOWN |
| `virtual UMaterialInstanceDynamic* UPrimitiveComponent::CreateDynamicMaterialInstance(int32 ElementIndex, UMaterialInterface* SourceMaterial = NULL, FName OptionalName = NAME_None)` | `Engine/Classes/Components/PrimitiveComponent.h:1629`; compiled | VERIFIED (declaration corrected: `virtual`, `NULL`) |
| `void UMaterialInstanceDynamic::SetVectorParameterValue(FName, FLinearColor)` | `Engine/Public/Materials/MaterialInstanceDynamic.h:109` (by value); compiled | VERIFIED (was `const FLinearColor&`) |
| `UMeshComponent::GetNumMaterials()` | `Components/MeshComponent.h:118`; compiled | VERIFIED (new on `UMeshComponent`) |
| BasicShapeMaterial parameter `Color` | setting it has no visible effect (all stand-ins grey) | UNSURE, ineffective; stand-ins now use `tint_opaque` (`BaseColor`) |
| `FStandaloneCompositeFont`, composite-font `FSlateFontInfo` constructor | still declared | **not used by the shell since Round 3** |
| `FGCObject` | abstract: `AddReferencedObjects(FReferenceCollector&) = 0`, `GetReferencerName() const = 0`, header `UObject/GCObject.h` (CoreUObject). From knowledge of UE 5.x, not from the report | KNOWN, **internal only** (new entry) |
| `r.RayTracing` | default 0, `Renderer/Private/DeferredShadingRenderer.cpp:278-279` (source); BaseEngine.ini enables it only for iOS / Android / Mac | VERIFIED (new cvar) |
| `r.Lumen.HardwareRayTracing` | C++ default 1 "when available", `Renderer/Private/Lumen/LumenHardwareRayTracingCommon.cpp:17-18` (source) | VERIFIED (note corrected) |
| `DefaultEngine.ini [/Script/Engine.RendererSettings]` `r.RayTracing=False`, `r.Lumen.HardwareRayTracing=False` | live values 0 in every Round 3 F9 report | VERIFIED (new ini lines) |
| `-unattended` | `FApp::IsUnattended()` = `FParse::Param(FCommandLine::Get(), TEXT("UNATTENDED"))`, `Runtime/Core/Private/Misc/App.cpp:274-279`; the Windows crash handler then sets `bNoDialog` (`WindowsPlatformCrashContext.cpp:777`, `:977`): CrashReportClient starts without its dialog, the report still goes to `Saved/Crashes`, nothing waits for the owner; sending follows `bSendUnattendedBugReports` (line 783). Source | note (JSON `real_builds`, round 3) |

**Editor Python (checked in UE 5.8.4 with a headless `-run=pythonscript`):**

- `unreal.MaterialInstanceConstant.base_property_overrides` → struct `unreal.MaterialInstanceBasePropertyOverrides`
  with int fields `override_usage_flags` and `usage_flags`, read and written with `get_editor_property` /
  `set_editor_property` (the fields do **not** appear in `dir()`). C++: `bOverride_UsageFlags` / `UsageFlags`,
  `Engine/Public/Materials/MaterialInstanceBasePropertyOverrides.h:78, 142`. Before the fix: `override_usage_flags =
  262144` (bit 18), `usage_flags = 38010881`.
- Usage bit 7 = `EMaterialUsage::MATUSAGE_InstancedStaticMeshes` (`Engine/Public/Materials/MaterialInterface.h`).
  Overridden usage flags give the instance its own static-permutation shader map (`MaterialInstance.cpp:2422, 5713`).
- `unreal.MaterialEditingLibrary.update_material_instance(mi)` and `EditorAssetLibrary.save_loaded_asset(mi, False)`
  after writing the struct back; the next `-game` run had **no** `LogMaterial` warning and drew the imported materials.
- Import layout confirmed: one `MaterialInstanceConstant` per glTF material at
  `/Game/Sunturn/Gen/Meshes/<id>/<id>/Materials/<slot>`, parent `/InterchangeAssets/gltf/MaterialInstances/MI_Default_Opaque`
  (engine plugin content, not ours: never modify it).

---

## 2d. Facts from Round 7 of the PC run (UE 5.8.4, 2026-11-27): characters

Primary evidence: `docs/handoff/pc_runs/2026-11-27/REPORT.md`, "# Round 7 - characters" (B1-B3 and the block "API facts
(UE 5.8.4) for the Linux gate"), pictures and log excerpt in `docs/handoff/pc_runs/2026-11-27/auto6/`. Code:
`Shell/SunturnSkelTest.h/.cpp` (EXPERIMENT, commit `464d575`, active only with `-SunturnSkelTest=pose|anim`). Build:
**0 errors / 0 warnings after one include fix**; the first build failed with **C2027 "use of undefined type 'USkeleton'"**
(plus a follow-on C7595 printf-check error) because the file used `UAnimationAsset::GetSkeleton()` without
`#include "Animation/Skeleton.h"`. JSON entries carry `[real build 2026-11-27, round 7]`. Labels: **VERIFIED** = the
report quotes the declaration with engine file and line (and, where said, the shell compiled a call); **KNOWN** = the
shell's round-7 code compiled it, but the report quotes no line, or the part is ours (parameter names, a return type);
**UNSURE** = the report gives the line but not the parameter list: **not declared in the stubs**.

| API / fact | what the real engine has | label |
|---|---|---|
| `UPoseableMeshComponent : USkinnedMeshComponent` | `Engine/Classes/Components/PoseableMeshComponent.h:17` | VERIFIED (new) |
| `TArray<FTransform> BoneSpaceTransforms` | `:28`, parent-relative, rig order; public **only in practice** (after `GENERATED_UCLASS_BODY()` with no access specifier); written by the shell | VERIFIED |
| `void SetBoneTransformByName(FName, const FTransform&, EBoneSpaces::Type)` | `:34`; Location / Rotation / Scale variants `:37-43` (lists not quoted) | VERIFIED; variants UNSURE |
| `void RefreshBoneTransforms(FActorComponentTickFunction* = NULL)`, `void MarkRefreshTransformDirty()` | `:64`, `:77`; the shell calls `MarkRefreshTransformDirty()` | VERIFIED |
| `namespace EBoneSpaces { enum Type : int { WorldSpace, ComponentSpace }; }` | `Engine/Classes/Components/SkinnedMeshComponent.h:135-147`; **`LocalSpace` is commented out** | VERIFIED (new) |
| `virtual void USkinnedMeshComponent::SetSkinnedAssetAndUpdate(USkinnedAsset*, bool bReinitPose = true)` | `SkinnedMeshComponent.h:1208`; called | VERIFIED (new) |
| `USkinnedMeshComponent::SetSkeletalMesh` | `UE_DEPRECATED(5.1)`, `:1184`; parameter list not quoted | UNSURE, **DEPRECATED 5.1** (not declared) |
| `USkinnedAsset* GetSkinnedAsset() const`, `FVector GetBoneLocation(FName, EBoneSpaces::Type Space = WorldSpace) const` | `:1223`, `:2014`; both called | VERIFIED (new) |
| `virtual const FReferenceSkeleton& USkinnedAsset::GetRefSkeleton() const` | `Engine/Classes/Engine/SkinnedAsset.h:57`; called | VERIFIED (new) |
| `struct FReferenceSkeleton`: `GetNum` `:245`, `GetRefBonePose` `:267`, `FindBoneIndex(const FName&)` `:315`, `GetBoneName(const int32)` `:346`, `GetParentIndex(const int32)` `:351` | `Engine/Public/ReferenceSkeleton.h:99`; all but `GetParentIndex` called | VERIFIED (new) |
| `void USkeletalMeshComponent::PlayAnimation(UAnimationAsset*, bool bLooping)` | `Engine/Classes/Components/SkeletalMeshComponent.h:1258`; called | VERIFIED (new) |
| `SetAnimationMode` `:1246`, `SetAnimation` `:1267` | lines only | UNSURE (not declared) |
| `Play(bool)` `:1276` | name, line and parameter type quoted; `void` and the parameter name are ours | KNOWN |
| `USkeleton* UAnimationAsset::GetSkeleton() const` | `Animation/AnimationAsset.h:1187`; **`USkeleton` is only forward-declared there**: include `Animation/Skeleton.h` before using the result | VERIFIED (new); JSON `result_include` |
| `USkeleton`, `USkeletalMesh`, `UAnimationAsset` classes, headers `Animation/Skeleton.h`, `Engine/SkeletalMesh.h`, `Animation/AnimationAsset.h` | compiled; bases (`UObject`, `USkinnedAsset`, `UObject`) not quoted (the `USkeletalMesh*` → `USkinnedAsset*` conversion compiled) | KNOWN (new) |
| Base `UMeshComponent` of `USkinnedMeshComponent`, base `USkinnedMeshComponent` of `USkeletalMeshComponent`, base `UStreamableRenderAsset` of `USkinnedAsset` | implied by compiled calls, not quoted | KNOWN |
| `FPlatformTime::Seconds()` (`HAL/PlatformTime.h`, Core) | used to time the pose update ("measured with `FPlatformTime::Seconds`"), compiled; no line quoted | KNOWN (new) |
| `USceneComponent::SetRelativeRotation(FRotator, ...)`, `IsVisible()`, `Bounds`; `FQuat(FVector Axis, double AngleRad)`, `FQuat::operator*`; `FTransform::SetRotation`; `explicit FVector(double)`, `FVector::YAxisVector` / `ZAxisVector`; `INDEX_NONE` | used by `SunturnSkelTest.cpp`, compiled; no line quoted | KNOWN (new) |

**Recipe: code-posed bones (B2, works on 5.8.4, no editor-made asset besides the imported mesh).**
`NewObject<UPoseableMeshComponent>(Owner)`, `SetMobility(Movable)`, `SetupAttachment(Parent)`, `RegisterComponent()`,
`SetSkinnedAssetAndUpdate(Mesh, true)`. Each frame: copy `GetSkinnedAsset()->GetRefSkeleton().GetRefBonePose()` (or the
core's joint transforms, same order: index = `FReferenceSkeleton` bone index, map names once with `FindBoneIndex`) into
`BoneSpaceTransforms` (parent-relative), then `MarkRefreshTransformDirty()`. 80 bones + 5 rotations: **7.2-8.4 µs per
frame** on the game thread; skinning on the GPU, ~135 fps unchanged; the skin follows without stray vertices. Because
`EBoneSpaces` has no parent space, `SetBoneTransformByName` is not the parent-relative path. Keep the component in a
`UPROPERTY()`.

**Engine animation (B3): the path exists, not usable yet.** `PlayAnimation(Asset, true)` plays through the single-node
instance without an Animation Blueprint. Name-matched UE5 Manny clips (via `Skeleton.compatible_skeletons`) wreck the
Tripo mesh (bind poses and bone axes differ); IK-retargeted clips collapse it (head and pelvis within 0.5 cm, bounds
~2 cm: ~1/100 translation scale, almost certainly the Tripo FBX's units / armature scale; not fixed). The Manny / Quinn
clips were copied locally only into `Sunturn/Content/Characters/` (excluded, nothing committed). The round recommends
core-posed bones as the main path and baking any engine clip into our own data.

**Editor Python and Interchange (headless `-run=pythonscript`, 5.8.4):**

- A **skinned FBX** imports through the default Interchange stack (`AssetImportTask`) as `<name>` **SkeletalMesh** +
  `<name>_Skeleton` + `<name>_PhysicsAsset` + one MaterialInstanceConstant + four textures; bone names kept (80). The
  Tripo woman arrives 100 cm tall, pivot at the feet, Z up, facing ±X. Every import logs "BindPose matrix ... received
  two different matrices from FbxCluster and FbxPose".
- A **skinned meshopt + quantised GLB** imports **nothing** and hits an `ensure` in GLTFCore: characters come in as FBX
  (or GLB without meshopt).
- A skeleton set on the pipeline in the task options is ignored; `SkeletalMesh.skeleton` is **read-only** from Python;
  `Skeleton.compatible_skeletons` is read/write.
- `unreal.IKRigController.get_controller(rig)`: `set_skeletal_mesh`, `apply_auto_generated_retarget_definition` (29
  chains on both rigs, retarget root `pelvis`), `apply_auto_fbik`, `get_retarget_chains`, `get_retarget_root`.
  `unreal.IKRetargeterController`: `set_ik_rig(RetargetSourceOrTarget, rig)`, `add_default_ops`,
  `auto_map_chains(AutoMapChainType, bool)` (FUZZY), `auto_align_all_bones`.
  `unreal.IKRetargetBatchOperation.duplicate_and_retarget(...)` needs `AssetData`; **deprecated in 5.8** in favour of
  `RunBatchRetarget(FIKRetargetBatchOperationInputs)` (`IKRetargetBatchOperation.h:194, 205`; Python `run_batch_retarget`).
- **The setup's runner does not import skinned meshes yet** (the round used a separate script; its assets live in the
  git-ignored `Content/Sunturn/Gen/Exp/`). Recorded only; the importer is unchanged.

## 2e. Feel lab phase 0: rumble and the lab's keys (2026-11-27; real build 2026-11-28: VERIFIED)

**Real build 2026-11-28 (feel lab round 0, UE 5.8.4):** every candidate above matches the real headers and is VERIFIED; the shell compiled branch (a): `rumble: force-feedback path 'PlayDynamicForceFeedback'`. Lines: PlayerController.h:69 (namespace + `enum Type : int` {Start, Update, Stop}), :79 (`typedef uint64 FDynamicForceFeedbackHandle;`), :1291 (latent), :1315 (native); IInputInterface.h:26-31 and :341; GenericApplication.h:547; SlateApplicationBase.h:559, :571, :341 (const) and :664; App.h:832; GameplayStatics.h:408. Behaviour read in PlayerController.cpp: actions combine per channel by max; dynamic actions are frozen while paused; the controller writes `SetForceFeedbackChannelValues` every tick (zeros when idle), so candidate (b) would be overwritten; `EndPlay` writes zeros to the pad (:1604-1623). ApplicationCore is a public dependency of Engine and SlateCore only when `Target.bCompileAgainstApplicationCore`. Report: `docs/handoff/pc_runs/2026-11-28/feel_lab_round0/REPORT.md`.

Brief: `docs/handoff/briefs/feel_lab.md` (Phase 0); PC round: `docs/handoff/briefs/feel_lab_pc_round0.md`. Shell code:
`Shell/SunturnPlayerController.cpp` (`SetMotorLevels`, `StopMotors`, namespace `SunturnRumble`). Two motor levels per
frame go out through whichever of two **UNVERIFIED candidates** compiles, chosen by `requires` checks, else nothing:

| API / fact | evidence | label |
|---|---|---|
| `namespace EDynamicForceFeedbackAction { enum Type : int { Start, Update, Stop }; }` (`GameFramework/PlayerController.h`) | Python page `unreal.DynamicForceFeedbackAction` read 2026-11-27: Engine / PlayerController.h, START 0, UPDATE 1, STOP 2. The C++ shape (line 69) only in round-6 prose. The shell writes `EDynamicForceFeedbackAction::Start/Update/Stop`, valid for any enum shape. | VERIFIED (new) |
| `void PlayDynamicForceFeedback(..., Action, FLatentActionInfo LatentInfo)` (latent, reflected) | Python `play_dynamic_force_feedback(intensity, duration=-1.0, affects_left_large=True, ..., action, latent_info)`. Engine spells the action `TEnumAsByte<...>`; stubs use the plain enum. **Never call it from C++** (nothing plays with a default `FLatentActionInfo`). Declared so the requires-check has to tell the overloads apart. | VERIFIED (name) |
| **(a)** `FDynamicForceFeedbackHandle PlayDynamicForceFeedback(float Intensity, float Duration, bool bAffectsLeftLarge, bool bAffectsLeftSmall, bool bAffectsRightLarge, bool bAffectsRightSmall, EDynamicForceFeedbackAction::Type Action = Start, FDynamicForceFeedbackHandle ActionHandle = 0)`, `typedef uint64 FDynamicForceFeedbackHandle` | PC round 6 named `PlayerController.h:1315` (and in `docs/handoff/pc_runs/2026-11-27/demo1/REPORT.md` wrote this list in prose, typedef line 79). Not compiled, not a verbatim excerpt. The shell: two handles (large = low motor, small = high motor), Start, Update each frame with duration -1, Stop at 0. | VERIFIED (real header 5.8.4, 2026-11-28; was candidate ``) |
| **(b)** `IInputInterface::SetForceFeedbackChannelValues(int32 ControllerId, const FForceFeedbackValues&) = 0`; `FForceFeedbackValues {LeftLarge, LeftSmall, RightLarge, RightSmall}` (`GenericPlatform/IInputInterface.h`, ApplicationCore) | Round-6 prose names `IInputInterface.h:332, 341` (pure virtual). Field names from memory. The PlayerController writes these channels itself every tick and may overwrite them (research_haptics 9.3): (b) is the fallback of (a). | VERIFIED (real header 5.8.4, 2026-11-28; was candidate ``) |
| (b) `FSlateApplicationBase::Get()`, `IsInitialized()`, `GetPlatformApplication()` (`Application/SlateApplicationBase.h`, SlateCore); `GenericApplication::GetInputInterface()` (`GenericPlatform/GenericApplication.h`, ApplicationCore) | From memory; the only route to the input interface without the Slate module (not in Build.cs). The shell includes these headers only under `__has_include`. | VERIFIED (real header 5.8.4, 2026-11-28; was candidate ``) |
| ApplicationCore module | Not in `Sunturn.Build.cs`. Header-only use (struct fields, pure virtual calls). Believed to be a public dependency of Engine and SlateCore (from memory). `uht_lint.py` `REACHED_THROUGH` turns the missing dependency into a WARN. | UNSURE |
| `static bool FApp::HasFocus()` (`Misc/App.h`) | From memory; stops the motors on focus loss. Fallback: assume focus. | VERIFIED (real header 5.8.4, 2026-11-28; was candidate ``) |
| `static bool UGameplayStatics::IsGamePaused(const UObject* WorldContextObject)` | Python `is_game_paused(world_context_object) -> bool` read 2026-11-27. Called unguarded (motors stop while paused). | VERIFIED (new) |
| `EKeys::K`, `F`, `T`, `One`, `Two`, `Three`, `Four`, `Five`, `RightMouseButton` | Names stable since UE4. Bound by letter, not by physical position (a Turkish F keyboard moves them; ACTION 2.2 [?]). | KNOWN (new) |
| `EKeys::R`, `LeftControl`, `MiddleMouseButton` (keys_defaults, 2026-11-29) | Names stable since UE4 (InputCoreTypes.h). Epic's online EKeys page is script-rendered and could not be read here; no PC build has compiled them yet. Bound by letter (R). | KNOWN (new; unverified until the keys_defaults PC round) |

Mock compile: the normal runs (clang++/g++ x wide/format) and `fallback` compile the silent fallback (no
candidate declared). `cand-a` (`-DSTUB_CANDIDATE_FORCE_FEEDBACK_A -DSTUB_CANDIDATE_APP_FOCUS`) compiles branch (a),
`cand-b` (`-DSTUB_CANDIDATE_FORCE_FEEDBACK_B -DSTUB_CANDIDATE_APP_FOCUS`) branch (b). Self-test cases
`rumble-candidate-a-selected`, `rumble-candidate-b-selected`, `rumble-neither-falls-back` prove which path each set
selects (a `static_assert` on `SunturnRumble::CompiledRumblePath` fails only in the matching run's log), and
`rumble-candidate-a-wrong-arguments`, `rumble-candidate-b-wrong-field` prove that each branch's body is really compiled.
**What the PC round must settle:** the exact declarations (file and line) of both candidates, the enum's C++ shape, the
route to the input interface, `FApp::HasFocus`, which branch the real build took (BeginPlay log line
`rumble: force-feedback path '<name>'`), and whether `Update` with a negative duration keeps the action alive.

---

## 2f. Facts from Rounds 9, 10 and 11 of the PC run (UE 5.8.4): KF1, the whole core, Lale's motion

Primary evidence: `docs/handoff/pc_runs/2026-11-27/REPORT.md` ("# Round 9", "# Round 10", "# Round 11") and the reports
next to it: `kf1/REPORT.md` (round 9; its §8 is "Facts for the Linux gate"), `core9/REPORT.md` (round 10) and
`motion1/REPORT.md` (round 11; its §6 is "Engine facts for the Linux gate"). Code and builds:

| round | commit | what was built | result |
|---|---|---|---|
| 9 | `e4f322c` | `Shell/SunturnProbeKf1.cpp` (new) and changes in SunturnProbe, SunturnProbeUi, SunturnFrame.h, SunturnSkyRig, SunturnScenery, SunturnDirector | 0 errors / 0 warnings in all six builds of the round |
| 10 | `e4f322c` again (no source change; the round's own commit `020854a` holds only the report) | `Derle.bat`, then `-Rebuild` of the module: all 37 core files, `Shell/Demo`, the whole shell in one MSVC run | 0 errors / 0 warnings, twice |
| 11 | `19dccc9` | `Shell/SunturnSkelTest.h/.cpp` (EXPERIMENT: the core's 111 joints on a `UPoseableMeshComponent`) and a hook in SunturnDirector | "0 errors, 0 warnings, after each change" (the report does not restate the compiler; rounds 9 and 10: MSVC 14.44) |

JSON entries carry `[real build 2026-11-27, round 9]` or `[real build 2026-11-27, round 11]`; `real_builds` has one
record per round. This section was written while the Linux gate was caught up after these rounds (bug **B-019**,
`docs/BUGS.md`): the code was written on the PC, so the shell used engine calls before this file knew them.

**How a call that only "compiled on the PC" is labelled (rule of this round).** For most of these calls the PC reports
quote no engine declaration. What the real build proves is one call form; so:

- **VERIFIED (call form)**: the call compiled in the real build, and the declaration recorded here adds nothing to that
  call form except what a call cannot pin down (parameter names, by-value or by-reference passing, the `const`
  qualifier). The note starts with `VERIFIED call form: compiled by MSVC against UE 5.8.4 in PC round N, commit <hash>,
  Shell/<File>.cpp:<line>` and ends with **what is not verified**. The stub declares exactly that form: one arity, no
  default argument, no second overload (`FMath::Max3` / `Fmod`: exactly `float` arguments).
- **KNOWN**: the call compiled, but the declaration carries a part from memory that matters: a return type the shell
  discards (`TArray::AddUnique`), the declaring class (`USceneComponent::GetRelativeLocation`), a return type the
  report does not quote (`ShowAllMaterialSections`). The note says which part.
- **VERIFIED** without "call form": the PC report quotes the engine declaration with file and line (second table).
- Round 7 labelled compiled-but-not-quoted members KNOWN throughout (§2d); those entries are unchanged.
- The evidence lines are checked against git history by the lint (`facts-evidence`,
  `native/ue_stubs/check_evidence.py`): the cited line **of the cited commit** must hold the member's name.

**Call forms compiled by the real build (no engine declaration quoted).** Paths are under `Sunturn/Source/Sunturn/`.

| API | the call form that compiled | commit, shell file:line | label | not verified, so **not declared in the stubs** |
|---|---|---|---|---|
| `FMath::Max3` | `FMath::Max3(C.R, C.G, C.B)`, three `float` | `e4f322c`, `Shell/SunturnProbeKf1.cpp:50` | VERIFIED (call form) | any other argument type or a mix; the engine's template shape |
| `FMath::Fmod` | `FMath::Fmod(TimeSeconds, Period)`, two `float` | `19dccc9`, `Shell/SunturnSkelTest.cpp:535` | VERIFIED (call form) | a `double` form, mixed types; the sign for negative arguments |
| `FString::FindChar` | `Id.FindChar(TEXT('_'), Underscore)` on a const string, `TCHAR` + `int32&`, used as a condition | `e4f322c`, `Shell/SunturnProbeKf1.cpp:85` | VERIFIED (call form) | what `OutIndex` holds when nothing is found. Seen in the run: the **first** occurrence |
| `FString::Mid` | `Id.Mid(Underscore + 1)`, one `int32` | `e4f322c`, `Shell/SunturnProbeKf1.cpp:85` | VERIFIED (call form) | `Mid(Start, Count)` |
| `FString::EndsWith` | `R.EndsWith(TEXT("_") + Key)`, one `FString` | `e4f322c`, `Shell/SunturnProbeKf1.cpp:116` | VERIFIED (call form) | a search-case argument; the default comparison (assume IgnoreCase, like `StartsWith`) |
| `FString::Join` | `FString::Join(Info.SlotNames, TEXT(", "))`, a `TArray<FString>` and a `TEXT` literal | `e4f322c`, `Shell/SunturnScenery.cpp:155`; `19dccc9`, `Shell/SunturnSkelTest.cpp:175` | VERIFIED (call form) | any other range or element type |
| `FString::Reset` | `OutCaptureName.Reset()`, no argument | `19dccc9`, `Shell/SunturnSkelTest.cpp:468` | VERIFIED (call form) | a reserve-size argument |
| `TArray::AddUnique` | `Ids.AddUnique(P.AssetId)`, a const element, result discarded | `e4f322c`, `Shell/SunturnProbeKf1.cpp:332` | **KNOWN** (return type `SizeType` from memory) | an rvalue overload |
| `TArray::Init` | `Dump.DumpOf.Init(INDEX_NONE, N)`, value + count | `19dccc9`, `Shell/SunturnSkelTest.cpp:197`, `:198` | VERIFIED (call form) | — |
| `TArray(std::initializer_list<ElementType>)` | `TArray<FString>{ CaptureName }` | `19dccc9`, `Shell/SunturnDirector.cpp:397` | VERIFIED (call form) | assignment from a braced list |
| `TArray<T>` with a `T` of internal linkage | `TArray<FShot> Shots;` (`FShot` in an unnamed namespace), then `Add`, `Reset`, `Num`, `operator[]` | `19dccc9`, `Shell/SunturnSkelTest.cpp:96` | class note | `TMap` / `TSet` with such a type |
| `FLinearColor()` | `FLinearColor TintColor;` | `e4f322c`, `Shell/SunturnProbeKf1.cpp:281` | VERIFIED (call form) | the initial value: treat as **uninitialised** |
| `FLinearColor::Equals` | `Factor.Equals(AppliedSkyLuminanceFactor)`, one colour | `e4f322c`, `Shell/SunturnSkyRig.cpp:244`, `:250` | VERIFIED (call form) | a tolerance argument and its default |
| `FQuat::GetNormalized` | `FQuat(X, Y, Z, W).GetNormalized()`, no argument | `19dccc9`, `Shell/SunturnSkelTest.cpp:143`, `:254` | VERIFIED (call form) | a tolerance argument |
| `FQuat::RotateVector` | `Dump.CoreRot[P].RotateVector(T)`, one `FVector` | `19dccc9`, `Shell/SunturnSkelTest.cpp:263` | VERIFIED (call form) | — |
| `FTransform::operator*` | `RefPose[Index] * Dump.RefComp[Parent]`: **component = Local * ParentComp** | `19dccc9`, `Shell/SunturnSkelTest.cpp:194` | VERIFIED (call form) | products with an `FQuat` or a scalar |
| `FTransform::GetScale3D` | `T.GetScale3D()` on a const transform | `19dccc9`, `Shell/SunturnSkelTest.cpp:220`, `:276` | VERIFIED (call form) | — |
| `FTransform::GetRelativeTransform` | `Dump.Comp[M].GetRelativeTransform(Dump.Comp[Parent])`: **local = Comp.GetRelativeTransform(ParentComp)** | `19dccc9`, `Shell/SunturnSkelTest.cpp:282` | VERIFIED (call form) | — |
| `FRotator::ToString` | `T.GetRotation().Rotator().ToString()`, for a log line | `19dccc9`, `Shell/SunturnSkelTest.cpp:220`, `:231` | VERIFIED (call form) | the text's format |
| `GetRelativeLocation()` | on a `UPoseableMeshComponent*` and a `const USkinnedMeshComponent*` | `19dccc9`, `Shell/SunturnSkelTest.cpp:549`, `:603` | **KNOWN** on `USceneComponent` (the declaring class is from memory) | — |
| `TWeakObjectPtr` without its header | `TWeakObjectPtr<UPointLightComponent> FillLight;` in a file that does not include `UObject/WeakObjectPtrTemplates.h` | `19dccc9`, `Shell/SunturnSkelTest.cpp:110` | class note | which engine header provides it. **The stubs keep the stricter model** (see below) |

**Engine declarations quoted by the PC reports (file and line, 5.8.4).**

| API | declaration, engine file:line | what else the report says | label |
|---|---|---|---|
| `USkinnedMeshComponent::ShowMaterialSection` | `ENGINE_API void ShowMaterialSection(int32 MaterialID, int32 SectionIndex, bool bShow, int32 LODIndex)`, `Engine/Classes/Components/SkinnedMeshComponent.h:2181` | hides by **material index** (`SkinnedMeshComponent.cpp:4035-4068`); `SectionIndex` only routes through the LOD's `LODMaterialMap`; works on a `UPoseableMeshComponent`; called at `Shell/SunturnSkelTest.cpp:403` | VERIFIED (new) |
| `USkinnedMeshComponent::ShowAllMaterialSections` | `ShowAllMaterialSections(int32 LODIndex)`, `SkinnedMeshComponent.h:2185` | the return type is not quoted (`void` is ours); not called | KNOWN (new) |
| `USkyAtmosphereComponent::SetSkyLuminanceFactor` | `ENGINE_API void SetSkyLuminanceFactor(FLinearColor NewValue)`, `Engine/Classes/Components/SkyAtmosphereComponent.h:224` | default white (`SkyAtmosphereComponent.cpp:128`); **the real-time sky-light capture includes the factor** | VERIFIED (line added) |
| `USkyAtmosphereComponent::SetRayleighScattering` | `ENGINE_API void SetRayleighScattering(FLinearColor NewValue)`, `SkyAtmosphereComponent.h:201` | default (0.1753, 0.4096, 1.0) with `RayleighScatteringScale` 0.0331 (`SkyAtmosphereComponent.cpp:108-110`) | VERIFIED (line added) |
| `ULightComponent::SetVolumetricScatteringIntensity` | `ENGINE_API void SetVolumetricScatteringIntensity(float NewIntensity)`, `Engine/Classes/Components/LightComponent.h:292` | on `ULightComponent`, so point and spot lights have it; default 1.0 (`LightComponent.cpp:438`); no visible halo at 0.3 or 1.0 | VERIFIED (line added) |
| `UMaterialInstanceDynamic::SetScalarParameterValue` | `ENGINE_API void SetScalarParameterValue(FName ParameterName, float Value)`, `Engine/Public/Materials/MaterialInstanceDynamic.h:24` | no visible effect on the glTF importer's translucent glass slots (A/B) | VERIFIED (line added) |
| `FString::ParseIntoArray` | `CORE_API int32 ParseIntoArray(TArray<UE_STRING_CLASS>& OutArray, const ElementType* pchDelim, bool bInCullEmpty = true) const`, `Runtime/Core/Public/Containers/UnrealString.h.inl:1746` | — | VERIFIED (was KNOWN; parameter name corrected) |
| `FParse::Value` | already VERIFIED (`Misc/Parse.h:71`) | **by default the value ends at a comma** (`-SunturnKf1Rayleigh=0.373,0.493,1.0` arrived as `0.373`): pass `bShouldStopOnSeparator = false` for lists | note |
| `EAutoExposureMethod::AEM_Manual` | already VERIFIED | `CalculateManualAutoExposure` (`Renderer/Private/PostProcess/PostProcessEyeAdaptation.cpp:520-531`, `:625-626`): with `AEM_Manual` and the physical camera off, **white is about 1.2 nits x 2^(-bias)** | note |

**Read from the engine source or seen in the runs (not API).**

- A component created with `NewObject<...>(OwnerActor)` is added to the owner's owned components in
  `UActorComponent::PostInitProperties` (`Engine/Private/Components/ActorComponent.cpp:597-601`), so the actor keeps
  it alive. Game code still keeps its components in a `UPROPERTY()`.
- A skinned FBX in metres imports with **one extra root bone**: Interchange adds the armature node (`lale_rig`, scale
  100) above `root`. Drivers take local transforms against the mesh's own parents; `FTransform` products and
  `GetRelativeTransform` carry that scale correctly. Writing 112 bones costs about 10 µs per frame.
- A negative relative scale (X = −1) on a skinned or poseable mesh renders correctly on 5.8.4 (winding, normals,
  shadows): mirroring needs no mirrored skeleton asset.
- glTF `alphaMode BLEND` → parent `MI_Default_Blend` (translucent); run-time emission on those glass slots shows nothing.
- Screen recording of a D3D12 window: ffmpeg `gdigrab` delivers a stale frame, `ddagrab` works.

**What MSVC does not say (round 10, `core9/REPORT.md` §3).** UnrealBuildTool compiles the module with `/W4`, but with
`/wd4244 /wd4267` (narrowing conversions are silent) and `/utf-8`; errors only for `/we4456 /we4458 /we4459 /we4668
/we4702`; `bUseUnity = false`, no PCH. So two kinds of code build with 0 warnings on the PC and are still wrong for this
project: an implicit narrowing conversion (the mock compile rejects it: `-Wfloat-conversion`, clang
`-Wimplicit-float-conversion` including `int32` → `float`, `-Wshorten-64-to-32`, `-Wsign-conversion`) and a non-ASCII
source byte (the lint rejects it; `/utf-8` happens to read it correctly today). Round 9 had one of the second kind
(`SunturnProbeKf1.cpp:515`, now universal character names: `TEXT("%s \u00B7 KF1 %s \u00B7 Esc \u2014
\u00E7\u0131k\u0131\u015F")`), round 11 has four of the first kind (`SunturnSkelTest.cpp:180, 517, 534, 539`: `int32 /
float`) and one include the file does not write itself (`TWeakObjectPtr`, line 110). Those five lines are **shell
findings, not missing stubs**: the stubs were not changed for them (B-019).

**Stubs and self-test (details in `native/ue_stubs/README.md`).** The handwritten stubs gained exactly the forms of the
first table; `TArray` now has trivial bodies (an element type of internal linkage needs definitions; the declarations
are unchanged); `USceneComponent::GetRelativeLocation` and the two `USkinnedMeshComponent` members are generated from
the JSON. 23 new self-test cases, one or more per family: a wrong use fails (`max3-two-arguments`,
`findchar-without-out-index`, `join-not-a-string-array`, `addunique-wrong-element-type`,
`tarray-braced-list-wrong-element`, `linearcolor-equals-not-a-colour`, `quat-rotatevector-not-a-vector`,
`transform-times-rotator`, `relative-location-is-a-vector`, `showmaterialsection-two-arguments`, ...) and the form
that was left out does not compile (`max3-doubles-not-in-facts`, `mid-count-not-in-facts`,
`endswith-search-case-not-in-facts`, `fstring-reset-size-not-in-facts`, `linearcolor-equals-tolerance-not-in-facts`,
`quat-getnormalized-tolerance-not-in-facts`). The self-test now also runs the unmodified sources first and counts a
case only if its diagnostic is new, and one case (`facts-evidence-slipped-line`) mutates this file's JSON twin.

## 2g. Facts from the v1.0 sprint (UE 5.8.4, 2026-12-01): settings, music, townspeople, Lale's clips

The owner's v1.0 order was carried out in one session on his PC (HANDOFF.md, the entry of 1 Dec 2026; commit `a7e4c95`,
whose message says the package was built from exactly that state): the editor target and a Shipping package
(`Paketle.bat oyna` installed `0.1.0+2a77abe.dirty`; the Shipping exe ran the five countries hidden, exit 0). The Linux
gate was not run there, so afterwards 44 mock-compile runs and 5 lint errors were red. The safety net repair of the same
day (`docs/handoff/reports/safety_net__repair.md`) recorded the engine API the sprint's shell uses under the rule of
§2f: a call the real build compiled, with no engine declaration quoted, is a **VERIFIED call form** (the note names
commit `a7e4c95` and the shell file and line, checked against git history by the lint) and the stubs declare that form
and nothing wider. No PC report was written for the sprint, the compiler version was not restated (the earlier rounds on
the same PC: MSVC 14.44) and warnings were not recorded: a deprecation warning, had there been one, is unknown.

Epic's C++ API pages (`dev.epicgames.com/documentation/en-us/unreal-engine/API/...`) could not be read from the
development machine: the HTML is script-rendered and its JSON endpoint answers with a Cloudflare challenge (HTTP 403).
The Python reference pages could still be read (2026-12-01) and settle the reflected names below. A web search index of
the C++ pages could be read too (the second pass of the repair, after a review, 2026-12-01): it settles the return types
of `FGenericPlatformMath::RoundToInt` (`int32` for `float`, `int64` for `double`), the header of `FAnimExtractContext`
(`Animation/AnimationAsset.h`) and the plain `enum Type` of `EWindowMode` in ApplicationCore's
`GenericPlatform/GenericWindow.h` (the 5.1 page); what it reads is a summary of the page, so each note says so.

| API | the call form that compiled (commit `a7e4c95`) | shell file:line | label | not verified, so **not declared** |
|---|---|---|---|---|
| `FMath::RoundToInt` | `RoundToInt(float)`, the result stored in an `int32` or passed to `Clamp(..., 0, 255)`; the return type `int32` is from Epic's API reference (`FGenericPlatformMath::RoundToInt`, `GenericPlatform/GenericPlatformMath.h`), not from the build (the engine's `Clamp` also has an `int64` form with `int32` bounds, and `/wd4244` would hide an `int64` stored in an `int32`) | `SunturnUserSettings.cpp:42`, `SunturnProbeDemo.cpp:476`, `SunturnProbeFinale.cpp:181` | VERIFIED (call form) | a `double` argument: `RoundToInt(double)` → `int64`, KNOWN from the same reference |
| `FMath::FInterpTo`, `FInterpConstantTo` | four `float` arguments, result stored in a `float` | `SunturnBody.cpp:827`, `:667`; `SunturnProbeDemo.cpp:2184`; `SunturnProbeNpcs.cpp:265` | VERIFIED (call form) | `double` or mixed arguments |
| `FMath::VInterpTo` | `(FVector, FVector, float, float)`, result an `FVector` | `SunturnBody.cpp:1087` | VERIFIED (call form) | — |
| `FMath::IsNearlyEqual` | two `float`, no tolerance | `SunturnAudio.cpp:119` | VERIFIED (call form) | the tolerance argument, `double` |
| `FMath::Fmod` | two `double` (beside round 11's two `float`) | `SunturnBody.cpp:513` | VERIFIED (call form) | a mix of types |
| `PI` | `std::sin(Phase * PI)` with a `float` | `SunturnProbeSeams.cpp:290`, `SunturnProbeFinale.cpp:321`, `SunturnProbeNpcs.cpp:279` | **KNOWN** (its type: from memory the float literal of `UE_PI`) | — |
| `FVector` | `FVector()`, `IsNearlyZero()`, `CrossProduct`, `DotProduct` (result compared with `0.0`), `XAxisVector`, `0.5 * V` | `SunturnBody.cpp:205, 199, 227, 1149, 1158, 235` | VERIFIED (call form) | a tolerance for `IsNearlyZero`; a scale on the left other than `double` |
| `FQuat` | `FindBetweenNormals(FVector, FVector)`, `ToAxisAndAngle(FVector&, float&)`, `FastLerp(FQuat, FQuat, double)`, `Inverse()` | `SunturnBody.cpp:204, 207, 310, 1095` | VERIFIED (call form) | the `double&` angle |
| `FTransform` | `SetLocation(FVector)`, `NormalizeRotation()` | `SunturnBody.cpp:116, 535` | VERIFIED (call form) | — |
| `FRotationMatrix::MakeFromZX`, `FMatrix::ToQuat` | `FRotationMatrix::MakeFromZX(Z, X).ToQuat()` | `SunturnBody.cpp:1159` | VERIFIED (call form); `FMatrix` header from the Python page, `FRotationMatrix` KNOWN | any constructor |
| `FString` | `Text[Cut]` on a `const FString&`, `Text.Left(Cut)` | `SunturnProbeNpcs.cpp:178, 182` | VERIFIED (call form) | the non-const subscript |
| `IFileManager::Move` | `Move(*Dest, *Src, true, true)` | `SunturnUserSettings.cpp:65` | VERIFIED (call form) | the fifth and sixth parameters and every default |
| `EKeys::N`, `F6`, `B`, `V` | `WasInputKeyJustPressed(EKeys::N)` ... | `SunturnPlayerController.cpp:542, 543, 545` | VERIFIED (call form) | — |
| `UE_BUILD_SHIPPING` | `#if !UE_BUILD_SHIPPING` (0 in the editor build, 1 in the Shipping package) | `SunturnPlayerController.cpp:549`, `SunturnDirector.cpp:158`, `SunturnProbeDemo.cpp:1518` | VERIFIED (call form) | the other configuration macros |
| `UGameUserSettings` | `GetDesktopResolution`, `GetFullscreenMode`, `GetScreenResolution`, `SetFullscreenMode`, `SetScreenResolution`, `ApplyResolutionSettings(false)` | `SunturnDirector.cpp:745-750` | VERIFIED (Python names, compiled) | the getters' `const` (from memory) |
| `EWindowMode` | `EWindowMode::Type`, `Fullscreen` 0 / `WindowedFullscreen` 1 / `Windowed` 2 | `SunturnDirector.cpp:743-744` | VERIFIED (Python `WindowMode`, compiled) | its own header (`GenericPlatform/GenericWindow.h`, ApplicationCore, by the 5.1 reference; reached through `GameUserSettings.h`); a fixed underlying type (the 5.1 reference shows a plain `enum Type`; 5.8.4 unquoted): the stubs model none |
| `FIntPoint` | `FIntPoint(1600, 900)`, `X`, `Y`, `!=` | `SunturnDirector.cpp:745-746, 752` | VERIFIED (Python `IntPoint`, compiled) | a default constructor, `==` |
| `USceneComponent::SetRelativeLocationAndRotation` | `(FVector, const FQuat&)` on a `UStaticMeshComponent*` | `SunturnBody.cpp:1160` | VERIFIED (Python name; the FQuat overload as call form) | the sweep / teleport parameters |
| `UAnimationAsset::GetPlayLength` | on a `const UAnimSequence*`, result a `float` | `SunturnBody.cpp:509, 657` | VERIFIED (Python `get_play_length`, compiled) | — |
| `UAnimSequence` (`Animation/AnimSequence.h`, new), `UAnimSequenceBase` (new) | `LoadObject<UAnimSequence>(...)`, `GetBoneTransform(FTransform&, FSkeletonPoseBoneIndex, const FAnimExtractContext&, bool) const` | `SunturnAssetLibrary.cpp:579`, `SunturnBody.cpp:534` | VERIFIED (Python classes; the method as call form) | other overloads |
| `FAnimExtractContext` (new) | `FAnimExtractContext Ctx(SampleT, false); Ctx.bLooping = bLoop;` with a `double` time | `SunturnBody.cpp:523-524` | VERIFIED (call form; the stub takes exactly a `double` time); its header `Animation/AnimationAsset.h` from Epic's API reference | the further parameters (`FDeltaTimeRecord InDeltaTimeRecord`, `bool InbLooping`, by the reference); a float-time constructor (KNOWN: the older reference lists it, 5.8.4 unsettled) |
| `FSkeletonPoseBoneIndex` (`BoneIndices.h`, new) | `FSkeletonPoseBoneIndex(Index)` | `SunturnBody.cpp:534` | VERIFIED (call form) | — |
| `USkinnedAsset::GetSkeleton() const`, `USkeleton::GetReferenceSkeleton() const` | on const pointers, results bound to `const` pointers / references | `SunturnBody.cpp:440, 442` | VERIFIED (call form) | the non-const overload |

**Shell findings, not missing stubs (README of the stubs, point 6).** Three kinds of line built on the PC and still broke
the gate's own rules; they were fixed in the shell, the stubs model nothing for them: non-ASCII bytes in comments
(`SunturnProbe.h` 433, 434, 496: now the `\u` escapes of the strings they quote; `SunturnProbeDemo.cpp`, fifteen comment
lines from 323 on: plain ASCII letters; MSVC reads them correctly with `/utf-8`, the lint rejects them), and
`TWeakObjectPtr<UAnimSequence>` in `SunturnBody.cpp` without `UObject/WeakObjectPtrTemplates.h` (the include was added,
as for round 11's `SunturnSkelTest.cpp`). No implicit narrowing conversion was found in the sprint's shell code.

**Stubs and self-test.** `_stub/math.h`, `_stub/string.h` and `_stub/base.h` gained exactly the forms above;
`gen_stubs.py` maps the new entries (`Animation/AnimSequenceBase.h`, `Animation/AnimSequence.h`, `BoneIndices.h`, the
enum `EWindowMode` in `GameFramework/GameUserSettings.h`; `Math/IntPoint.h`, `Math/Matrix.h`, `Math/RotationMatrix.h`
and `Misc/Build.h` through `CoreMinimal.h`). 18 new self-test cases (one or more per family; `...-not-in-facts` for the
forms left out). `check_evidence.py` reads a subscript's evidence line as the opening bracket of `X[i]`.

**Second pass (after a review, the same day).** Five findings were repaired: (1) every function and constructor above
now has its own self-test case (32 more for the sprint, and three for rounds 9 and 11 whose left-out forms had none:
`Join` over another range, `FTransform * FQuat`, `FTransform *` a scalar), so the README of the stubs is true again: each
of them has a case, and each left-out form a compile can tell apart has a `...-not-in-facts` case; (2) `RoundToInt`'s
return type is from Epic's API reference, not from the build (the build compiled the call, but the engine's `Clamp` also
has an `int64` form and `/wd4244` hides a narrowing store); (3) the sprint's ini line (`DirectoriesToNeverCook` for `/Game/Sunturn/Gen/Meshes`) is in the ini table
(§4, KNOWN), so the lint no longer warns on the line the real Shipping cook used; (4) `FAnimExtractContext`'s
constructor takes exactly a `double` time (`gen_stubs.py` `EXACT_MEMBERS`): a float-time constructor is KNOWN (older
reference; one reading of the current one) and no build has used it; (5) `EWindowMode::Type` is declared with no fixed
underlying type (the 5.1 reference's plain `enum Type`), so `EWindowMode::Type{int}` fails here as it may on the engine.
**Questions for the next PC round** (quote the 5.8.4 headers): the type of `PI` and whether it is deprecated;
`EWindowMode`'s `enum Type` in `GenericPlatform/GenericWindow.h` (a fixed `: int` or none); whether
`FAnimExtractContext` still has a float-time constructor (and whether it is deprecated); the defaults of its last two
parameters; `UAnimationAsset::GetPlayLength`'s `float` (a `double` would make `SunturnBody.cpp`'s `float StrikeLen = ... :
1.0f` a narrowing that only `/wd4244` hides); whether the sprint's build printed any deprecation warning
(`GetBoneTransform`, `PI`).

---

## 3. Build system and project templates

### 3.1 `Sunturn.uproject`

```json
{
  "FileVersion": 3,
  "EngineAssociation": "",
  "Category": "",
  "Description": "Sunturn / Gündöndü",
  "Modules": [
    { "Name": "Sunturn", "Type": "Runtime", "LoadingPhase": "Default" }
  ],
  "Plugins": [
    { "Name": "PythonScriptPlugin", "Enabled": true },
    { "Name": "EditorScriptingUtilities", "Enabled": true }
  ]
}
```

- `FileVersion: 3` — the only current project file version (KNOWN).
- `EngineAssociation: ""` — KNOWN behaviour: on Windows a blank association makes UnrealVersionSelector treat
  the project as "foreign"; double-clicking asks which engine to use (or the owner right-clicks the
  `.uproject` → *Switch Unreal Engine version…*, which writes e.g. `"5.5"`). Writing a concrete `"5.5"` is
  also fine if the owner has exactly that version; a mismatch only triggers an "open a copy / convert" prompt.
  The README must tell the owner to do *Switch Unreal Engine version* + *Generate Visual Studio project files*.
- `Modules[0]` — one runtime C++ module named exactly like the folder `Source/Sunturn/` and `Sunturn.Build.cs`.
  `LoadingPhase: Default` is standard for game modules.
- `PythonScriptPlugin` — runs `Content/Python/init_unreal.py` in the editor. Editor-only plugin; not packaged
  into the game.
- `EditorScriptingUtilities` — provides `unreal.EditorAssetLibrary` (VERIFIED module `EditorScriptingUtilities`).
- Interchange (glTF import) and EnhancedInput are **enabled by default** in UE 5.x; do not list them (listing
  `"Enabled": false` would break import / input).

### 3.2 Target files

`Source/Sunturn.Target.cs`
```csharp
using UnrealBuildTool;
using System.Collections.Generic;

public class SunturnTarget : TargetRules
{
	public SunturnTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Sunturn");
	}
}
```
`Source/SunturnEditor.Target.cs` — identical except the class name `SunturnEditorTarget` and
`Type = TargetType.Editor;`. File name and class name must match (`<Name>.Target.cs` ↔ `<Name>Target`).
All lines KNOWN. `BuildSettingsVersion.Latest` / `EngineIncludeOrderVersion.Latest` mean "the strictest
settings of whatever engine compiles it" — this is why the code must be conservative.

### 3.3 `Source/Sunturn/Sunturn.Build.cs`

```csharp
using System.IO;
using UnrealBuildTool;

public class Sunturn : ModuleRules
{
	public Sunturn(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.NoPCHs;          // every .cpp includes what it uses
		bUseUnity = false;                        // no unity blobs: missing includes surface here, not on a user's PC
		CppStandard = CppStandardVersion.Cpp20;   // TECH_SPEC; already the default in 5.3+
		PrivateIncludePaths.Add(ModuleDirectory); // lets Shell/*.cpp write #include "Core/st_game.h"

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core", "CoreUObject", "Engine",      // UObject, actors, components, canvas, audio
			"InputCore",                          // FKey / EKeys
			"Slate", "SlateCore",                 // FSlateFontInfo, font measuring (FSlateApplication)
			"Json",                               // only if the shell parses JSON itself
			"RHI"                                 // diagnostics: GDynamicRHI (optional, UNSURE use)
		});
	}
}
```
All property names KNOWN. Do not add `bEnableExceptions`/`bUseRTTI` (defaults are off, matching the core).

**Warnings that are errors / effectively fatal under `BuildSettingsVersion.Latest`** (MSVC):
- Variable shadowing (C4456/C4457/C4458/C4459): `ShadowVariableWarningLevel = Error` — KNOWN. A local
  named like a member or a parameter named like an AActor member (`Owner`, `Tags`, `Root`…) fails the build.
- Undefined identifier in `#if` (C4668): `UndefinedIdentifierWarningLevel = Error` in recent settings — KNOWN
  as practice, exact version UNSURE. Use `#ifdef`/`#if defined(X)` or macros UE always defines
  (`WITH_EDITOR`, `UE_BUILD_SHIPPING`).
- Format strings: recent engines validate `UE_LOG`/`FString::Printf` arguments at compile time
  (`%s` needs `const TCHAR*` → `*Str`; `%d` needs `int32`; `%lld` for `int64`; `%f` for float/double;
  `%u` for `uint32`). Exact version UNSURE — treat any mismatch as a compile error.
- Implicit narrowing double→float (C4244) is at least a warning in LWC code; with `bWarningsAsErrors` or newer
  defaults it can fail. Always `static_cast<float>(…)`.
- Deprecation warnings (C4996) are warnings, not errors — but a deprecated API may be gone one version later.
- Non-unity + NoPCHs: a `.cpp` that relies on something included "by accident" fails. Include the header of
  every engine type you name (the `include` column of each class).

**Module boilerplate** — `Source/Sunturn/Sunturn.cpp`:
```cpp
#include "Modules/ModuleManager.h"
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, Sunturn, "Sunturn");
```
KNOWN. The module API macro is `SUNTURN_API` (upper-case module name + `_API`); with a single module it is
optional on classes.

**Header rules (KNOWN):**
- `#include "X.generated.h"` must be the **last** `#include` of a header that declares a UCLASS/USTRUCT,
  and the file name must match the header (`SunturnDirector.h` → `SunturnDirector.generated.h`).
- `UCLASS()` before the class, `GENERATED_BODY()` first line in the body, then **`public:`** (GENERATED_BODY
  leaves the access level private).
- No UCLASS inside a namespace. Forward declarations such as `namespace st { class Game; }` *outside* the
  class are fine (engine headers do this).
- With no `Public/`/`Private/` folders, UBT treats the whole module directory as the module; headers can live
  next to their `.cpp` in `Shell/` and `Core/`. Include them with paths relative to the module root
  (`"Shell/SunturnDirector.h"`, `"Core/st_game.h"`) thanks to `PrivateIncludePaths.Add(ModuleDirectory)`.
- Do **not** hold `std::unique_ptr<st::Game>` to an incomplete type in a UCLASS header: UHT generates
  constructors in `*.gen.cpp` where the type is incomplete → "can't delete an incomplete type". Either include
  the full core header in the shell header, or hold a raw `st::Game*` and `delete` it in `EndPlay`/`BeginDestroy`.

**Plain C++ (the core) inside the module (KNOWN):** UBT compiles every `.cpp` under `Source/Sunturn/`.
Core `.cpp` files may include only the standard library; UBT force-includes a small definitions header
(`Definitions.Sunturn.h`: macros like `WITH_EDITOR`, `SUNTURN_API`) into every translation unit — harmless
because the core uses no ALL_CAPS identifiers. Exceptions and RTTI are disabled for the module (MSVC gets
`_HAS_EXCEPTIONS=0`), which is exactly what the core is written for. Core headers must not include Unreal
headers; shell files include core headers.

---

## 4. Config (`Config/*.ini`)

Ini lines (table generated from the JSON):

| file | section | line | conf | note |
|---|---|---|---|---|
| DefaultEngine.ini | `[/Script/EngineSettings.GameMapsSettings]` | `GameDefaultMap=/Engine/Maps/Entry.Entry` | VERIFIED | Property game_default_map on GameMapsSettings (VERIFIED). The /Engine/Maps/Entry asset path is KNOWN. |
| DefaultEngine.ini | `[/Script/EngineSettings.GameMapsSettings]` | `EditorStartupMap=/Engine/Maps/Entry.Entry` | VERIFIED |  |
| DefaultEngine.ini | `[/Script/EngineSettings.GameMapsSettings]` | `TransitionMap=/Engine/Maps/Entry.Entry` | VERIFIED | Optional. |
| DefaultEngine.ini | `[/Script/EngineSettings.GameMapsSettings]` | `GlobalDefaultGameMode=/Script/Sunturn.SunturnGameMode` | VERIFIED | Class path = /Script/<Module>.<ClassNameWithoutPrefix>. |
| DefaultEngine.ini | `[/Script/Engine.RendererSettings]` | `r.DynamicGlobalIlluminationMethod=1` | KNOWN | Lumen GI. |
| DefaultEngine.ini | `[/Script/Engine.RendererSettings]` | `r.ReflectionMethod=1` | KNOWN | Lumen reflections. |
| DefaultEngine.ini | `[/Script/Engine.RendererSettings]` | `r.Shadow.Virtual.Enable=1` | KNOWN | Virtual shadow maps. |
| DefaultEngine.ini | `[/Script/Engine.RendererSettings]` | `r.GenerateMeshDistanceFields=True` | KNOWN | Required by software Lumen; needs editor restart. |
| DefaultEngine.ini | `[/Script/Engine.RendererSettings]` | `r.RayTracing=False` | VERIFIED | No hardware ray tracing (TECH_SPEC 9.5). Already the default on Windows; pinned to say what we mean. Read by UE 5.8.4 on 2026-11-27: live value r.RayTracing = 0 in every Round 3 F9 report (commit 07339e8). [real build 2026-11-27, round 3] |
| DefaultEngine.ini | `[/Script/Engine.RendererSettings]` | `r.Lumen.HardwareRayTracing=False` | VERIFIED | Software Lumen only; the C++ default is 1 'when available' (LumenHardwareRayTracingCommon.cpp:17-18). Read by UE 5.8.4 on 2026-11-27: live value r.Lumen.HardwareRayTracing = 0 in every Round 3 F9 report (commit 07339e8). [real build 2026-11-27, round 3] |
| DefaultEngine.ini | `[/Script/Engine.RendererSettings]` | `r.AllowStaticLighting=False` | KNOWN | No lightmaps. |
| DefaultEngine.ini | `[/Script/Engine.RendererSettings]` | `r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange=True` | KNOWN | Auto exposure min/max are EV100. |
| DefaultEngine.ini | `[/Script/Engine.RendererSettings]` | `r.DefaultFeature.AutoExposure=True` | KNOWN |  |
| DefaultEngine.ini | `[/Script/Engine.RendererSettings]` | `r.DefaultFeature.AutoExposure.Method=0` | KNOWN | 0 histogram, 1 basic. |
| DefaultEngine.ini | `[/Script/Engine.RendererSettings]` | `r.DefaultFeature.MotionBlur=False` | KNOWN |  |
| DefaultEngine.ini | `[/Script/Engine.RendererSettings]` | `r.DefaultFeature.Bloom=True` | KNOWN |  |
| DefaultEngine.ini | `[/Script/Engine.RendererSettings]` | `r.AntiAliasingMethod=4` | KNOWN | TSR. |
| DefaultEngine.ini | `[/Script/Engine.RendererSettings]` | `r.SupportSkyAtmosphere=True` | KNOWN | Default true. |
| DefaultEngine.ini | `[/Script/WindowsTargetPlatform.WindowsTargetSettings]` | `DefaultGraphicsRHI=DefaultGraphicsRHI_DX12` | KNOWN |  |
| DefaultEngine.ini | `[/Script/WindowsTargetPlatform.WindowsTargetSettings]` | `-D3D12TargetedShaderFormats=PCD3D_SM5` | KNOWN | Array edit syntax: - removes, + adds. |
| DefaultEngine.ini | `[/Script/WindowsTargetPlatform.WindowsTargetSettings]` | `+D3D12TargetedShaderFormats=PCD3D_SM6` | KNOWN | SM6 is the 5.x default for new projects. |
| DefaultEngine.ini | `[SystemSettings]` | `r.VolumetricFog.GridPixelSize=8` | KNOWN | [SystemSettings] sets any cvar at startup (priority SetBySystemSettingsIni). |
| DefaultEngine.ini | `[/Script/Engine.Engine]` | `NearClipPlane=10.0` | UNSURE | Not needed; listed only because people reach for it. |
| DefaultGame.ini | `[/Script/EngineSettings.GeneralProjectSettings]` | `ProjectName=Sunturn` | KNOWN |  |
| DefaultGame.ini | `[/Script/UnrealEd.ProjectPackagingSettings]` | `+DirectoriesToAlwaysStageAsNonUFS=(Path="Sunturn/Data")` | KNOWN | Path relative to Content/. Files stay loose next to the pak and FPaths::ProjectContentDir() / "Sunturn/Data" works. |
| DefaultGame.ini | `[/Script/UnrealEd.ProjectPackagingSettings]` | `+DirectoriesToAlwaysCook=(Path="/Game/Sunturn/Gen")` | KNOWN | Assets only referenced by string paths are NOT cooked otherwise. |
| DefaultGame.ini | `[/Script/UnrealEd.ProjectPackagingSettings]` | `+DirectoriesToNeverCook=(Path="/Game/Sunturn/Gen/Exp")` | VERIFIED | Seen working in a real cook (PC round M0-F2, commit 98632c1): 0 paths under Gen/Exp in the container listing, 46 without it. Wins over DirectoriesToAlwaysCook for the folder below it. |
| DefaultGame.ini | `[/Script/UnrealEd.ProjectPackagingSettings]` | `+DirectoriesToNeverCook=(Path="/Game/Sunturn/Gen/Meshes")` | KNOWN | The editor setup's default import folder; nothing in the game loads from it. Added by the v1.0 sprint (commit `a7e4c95`) and in force in its real Shipping cook (`0.1.0+2a77abe.dirty`: the cook check on the shipped `.utoc` found 0 of 501 string-loaded paths missing, HANDOFF 1 Dec); the ini's comment: the 2026-11-30 package cooked 0 of the folder's 349 assets. KNOWN: no container listing of the folder recorded, as M0-F2 did for Gen/Exp. [real build 2026-12-01, v1.0 sprint] |
| DefaultEngine.ini | `[/Script/UnrealEd.CrashReportsPrivacySettings]` | `bSendUnattendedBugReports=False` | VERIFIED | Key read in 5.8.4 (`WindowsPlatformCrashContext.cpp:783`), but from the EDITOR settings ini: here it only states the intent (PC round M0-F §3b). |
| DefaultEngine.ini | `[CrashReportClient]` | `bImplicitSend=False` | VERIFIED | Key read in 5.8.4 from GEngineIni (`WindowsPlatformCrashContext.cpp:790`); the engine default is false; no CrashReportClient.exe is staged without `-crashreporter` (PC round M0-F §3b). |
| DefaultGame.ini | `[/Script/UnrealEd.ProjectPackagingSettings]` | `+DirectoriesToAlwaysCook=(Path="/Engine/EngineSky/VolumetricClouds")` | UNSURE | Only if the cloud default material is used; path UNSURE. |
| DefaultGame.ini | `[/Script/UnrealEd.ProjectPackagingSettings]` | `+MapsToCook=(FilePath="/Engine/Maps/Entry")` | KNOWN | Make sure the startup map is cooked. |
| DefaultInput.ini | `[-]` | `(none)` | KNOWN | We poll keys; no action/axis mappings needed. |
| DefaultInput.ini | `[/Script/Engine.PlayerInput]` | `!DebugExecBindings=ClearArray` | KNOWN | Empties the engine's debug key list (property VERIFIED: PlayerInput.debug_exec_bindings, a config array). '!Key=ClearArray' is the standard ini syntax for clearing an inherited array. [added by shell fix pass 2026-11-27] |
| DefaultInput.ini | `[/Script/Engine.PlayerInput]` | `+DebugExecBindings=(Key=F3,Command="viewmode lit")` | KNOWN | Keeps F3 as the way back to the lit view. KeyBind fields key / command VERIFIED. [added by shell fix pass 2026-11-27] |
| DefaultInput.ini | `[/Script/EnhancedInput.EnhancedPlayerInput]` | `!DebugExecBindings=ClearArray` | UNSURE | Same for UEnhancedPlayerInput, in case its defaults read their own section instead of inheriting the cleared parent array. Harmless if redundant. [added by shell fix pass 2026-11-27] |
| DefaultInput.ini | `[/Script/EnhancedInput.EnhancedPlayerInput]` | `+DebugExecBindings=(Key=F3,Command="viewmode lit")` | UNSURE | See the line above. [added by shell fix pass 2026-11-27] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `-AxisConfig=(AxisKeyName="Gamepad_LeftX",AxisProperties=(DeadZone=0.25,Exponent=1.f,Sensitivity=1.f))` | VERIFIED | Engine default axis list (62 lines: '-AxisConfig=' removals and '+AxisConfig=' entries incl. MouseWheelAxis, triggers, gestures, XR controllers). Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `bAltEnterTogglesFullscreen=True` | VERIFIED | Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `bF11TogglesFullscreen=True` | VERIFIED | Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `bUseMouseForTouch=False` | VERIFIED | Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `bEnableMouseSmoothing=True` | VERIFIED | Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `bEnableFOVScaling=True` | VERIFIED | Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `bCaptureMouseOnLaunch=True` | VERIFIED | Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `bEnableLegacyInputScales=True` | VERIFIED | Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `bEnableMotionControls=True` | VERIFIED | Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `bFilterInputByPlatformUser=False` | VERIFIED | Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `bShouldFlushPressedKeysOnViewportFocusLost=True` | VERIFIED | Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `bAlwaysShowTouchInterface=False` | VERIFIED | Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `bShowConsoleOnFourFingerTap=True` | VERIFIED | Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `bEnableGestureRecognizer=False` | VERIFIED | Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `bUseAutocorrect=False` | VERIFIED | Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `bEnabledLegacyMappingDeprecationWarnings=True` | VERIFIED | Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `bEnablePreferredInputAPIPreferences=False` | VERIFIED | Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `DefaultPreferredInputAPIList=` | VERIFIED | Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `DefaultViewportMouseCaptureMode=CapturePermanently_IncludingInitialMouseDown` | VERIFIED | Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `DefaultViewportMouseLockMode=LockOnCapture` | VERIFIED | Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `FOVScale=0.011110` | VERIFIED | Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `DoubleClickTime=0.200000` | VERIFIED | Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `DeprecatedActionAndAxisNames=()` | VERIFIED | Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `DefaultPlayerInputClass=/Script/EnhancedInput.EnhancedPlayerInput` | VERIFIED | Proves Enhanced Input is the default player-input class in 5.8.4. Fallback if keys do nothing: /Script/Engine.PlayerInput (UNSURE fallback, see UE_API_FACTS.md section 2). Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `DefaultInputComponentClass=/Script/EnhancedInput.EnhancedInputComponent` | VERIFIED | Fallback: /Script/Engine.InputComponent (UNSURE fallback). Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `DefaultTouchInterface=/Engine/MobileResources/HUD/DefaultVirtualJoysticks.DefaultVirtualJoysticks` | VERIFIED | Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |
| DefaultInput.ini | `[/Script/Engine.InputSettings]` | `-ConsoleKeys=Tilde` | VERIFIED | '-ConsoleKeys=Tilde' then '+ConsoleKeys=Tilde'. Written by the UE 5.8.4 editor itself (it re-serialised [/Script/Engine.InputSettings] into DefaultInput.ini on 2026-11-27; committed as 2d01917, REPORT.md section 14): the key exists in 5.8.4 and the value is the editor's. engine_serialised: the lint accepts any value for this key. [real build 2026-11-27, round 2] |

Notes:
- The `[/Script/EngineSettings.GameMapsSettings]` keys are VERIFIED via `unreal.GameMapsSettings`
  (`game_default_map`, `editor_startup_map`, `global_default_game_mode`, `transition_map`).
- `/Engine/Maps/Entry` is an engine map that has existed since UE4 (KNOWN). The entry map has no
  GameMode override, so `GlobalDefaultGameMode` applies.
- Renderer settings classes (`URendererSettings`, packaging settings) are not exposed to Python → keys are
  KNOWN, not VERIFIED. Every renderer key above is also a cvar, so the F9 diagnostics report should print
  the live value of each (`IConsoleManager::Get().FindConsoleVariable(...)->GetString()`), turning a wrong
  key into a visible line instead of a silent default.
- Packaging: assets referenced only through strings (manifest paths, LoadObject) are **not cooked**
  unless listed: `DirectoriesToAlwaysCook` for `/Game/Sunturn/Gen` is mandatory for packaged builds.

---

## 5. Runtime recipes (shell)

### 5.1 Actor + components lifecycle
```cpp
ASunturnDirector::ASunturnDirector()
{
	PrimaryActorTick.bCanEverTick = true;                 // KNOWN (not reflected)
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Root);                        // constructor: SetupAttachment, never AttachToComponent
}

// Later, at runtime (BeginPlay / per chapter):
UInstancedStaticMeshComponent* Ism = NewObject<UInstancedStaticMeshComponent>(this); // NAME_None -> unique name
Ism->SetMobility(EComponentMobility::Movable);   // BEFORE attach/register
Ism->SetupAttachment(Root);                      // allowed before RegisterComponent
Ism->SetCollisionEnabled(ECollisionEnabled::NoCollision);
Ism->SetNumCustomDataFloats(1);                  // before adding instances
Ism->RegisterComponent();                        // mandatory for NewObject components
Ism->SetStaticMesh(Mesh);
Ism->AddInstances(Transforms, false);
IsmByAsset.Add(AssetId, Ism);                    // UPROPERTY() TMap<FString, TObjectPtr<UInstancedStaticMeshComponent>>
```
Remove: `Comp->DestroyComponent();` and drop it from the map.

Spawning: in `ASunturnGameMode::StartPlay()` call `Super::StartPlay()` then
`GetWorld()->SpawnActor<ASunturnDirector>(ASunturnDirector::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params)`
with `Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn`.

### 5.2 Coordinates (TECH_SPEC §3) in engine terms
`U = 100·(S.x, −S.z, S.y)` cm. Camera position from the core → `FVector`; look-at → 
`(TargetU - CamU).Rotation()` (KNOWN `FVector::Rotation()`: +X of the resulting rotator points at the target).
A directional light **shines along its +X**: for a sun that sits in direction `ToSunU` from the scene, use
`(-ToSunU).Rotation()`. Lights/cameras/meshes take `SetWorldLocationAndRotation(FVector, FQuat)` with the
spec's quaternion conversion `q_U = (q.x, −q.z, q.y, q.w)`.

### 5.3 Camera, FOV, view target
- `UCameraComponent::FieldOfView` is the **horizontal** FOV in degrees. The core supplies a vertical FOV.
  Each frame: `PC->GetViewportSize(W, H)` (VERIFIED), `aspect = H > 0 ? double(W)/H : 16.0/9.0`,
  `hfov = 2·atan(tan(vfov/2)·aspect)`. For the default 24.7° vertical: 16:9 → **42.536°**, 16:10 → 38.613°,
  21:9 → 54.123°, 4:3 → 32.549°. Then `Camera->SetFieldOfView(float(hfov))`.
- Keep `SetConstraintAspectRatio(false)` (no engine black bars); letterbox is drawn by the HUD from the core's
  `letterbox` value.
- View target: PC constructor `bAutoManageActiveCameraTarget = false;` (VERIFIED). After the director spawns:
  `PC->SetViewTarget(Director)` (KNOWN) and every tick `if (PC->GetViewTarget() != Director) PC->SetViewTarget(Director);`.
  `bFindCameraComponentWhenViewTarget` (default true) makes the view use the director's `UCameraComponent`
  including its `PostProcessSettings` (blended with the unbound `UPostProcessComponent` by priority/weight).
- DOF on the camera (or the unbound PP component): `DepthOfFieldFocalDistance` (cm, **0 disables DOF**),
  `DepthOfFieldFstop`, `DepthOfFieldSensorWidth` (mm, large = shallower), each with its `bOverride_` flag.
  Set `AutoExposureApplyPhysicalCameraExposure = 0` (with its override) so the f-stop does not darken the image.

### 5.4 Input polling
In `ASunturnPlayerController::PlayerTick(float)` (KNOWN virtual on APlayerController) or from the director
after `AddTickPrerequisiteActor(PC)` (VERIFIED): `IsInputKeyDown(EKeys::D)`, `WasInputKeyJustPressed(EKeys::E)`,
`GetInputAnalogKeyState(EKeys::Gamepad_LeftX)` (−1…1, apply your own dead-zone ~0.2; triggers 0…1).
Mouse wheel: combine `GetInputAnalogKeyState(EKeys::MouseWheelAxis)` with
`WasInputKeyJustPressed(EKeys::MouseScrollUp/MouseScrollDown)` (UNSURE which one reports on a given
version — use whichever is non-zero). Call `SetInputMode(FInputModeGameOnly())` and `bShowMouseCursor = false`
in BeginPlay.

### 5.5 HUD / Canvas and fonts
- `AHUD::DrawHUD()` override; `Canvas` is valid only inside it; size `Canvas->SizeX/SizeY` (KNOWN).
  Virtual 1920×1080: `s = min(SizeX/1920, SizeY/1080)`, offset `((SizeX−1920s)/2, (SizeY−1080s)/2)`.
- Rectangles: `FCanvasTileItem(Pos, Size, Color)` with `BlendMode = SE_BLEND_Translucent`, `Canvas->DrawItem(Item)`.
  Lines/arcs: `FCanvasLineItem` + `LineThickness` (arcs = polylines from the core). Discs: `UCanvas::K2_DrawPolygon`
  (VERIFIED) or many tiles. Images: `FCanvasTileItem(Pos, Tex->GetResource(), Size, UV0, UV1, Color)`; skip if
  `GetResource()` is null.
- Text (in order of preference):
  1. **Run-time UFont per TTF file** (what the shell does since Round 3; compiled with UE 5.8.4 / MSVC 14.44 and
     drawn crisp in every Round 3 capture, §2c):
     ```cpp
     UFont* Font = NewObject<UFont>(this, NAME_None, RF_Transient);       // never saved
     Font->FontCacheType = EFontCacheType::Runtime;                      // Slate font cache, not a bitmap atlas
     Font->GetMutableInternalCompositeFont() =
         FCompositeFont(NAME_None, AbsoluteTtfPath, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
     FileFonts.Add(Font);                                                // UPROPERTY() TArray<TObjectPtr<UFont>>
     FCanvasTextItem Item(Pos, FText::FromString(S), FSlateFontInfo(Font, Points), Color);
     ```
     No font asset, no import; the TTFs stay plain files. `DrawnSize.Y` is the line height (1.2-1.45x the em).
  2. ~~`FSlateFontInfo(TtfPath, Size)`~~ — **deprecated since 5.6**; ~~`FSlateFontInfo(MakeShared<FStandaloneCompositeFont>(...), Size)`~~
     compiles but **draws nothing** on the canvas (no `FontObject`; §2b). Not a working path.
  3. `GEngine->GetLargeFont()` — KNOWN, always available, covers Turkish letters; an offline (bitmap) font, soft when
     scaled 3-4x (the round-2 "smear").
  Measuring: `FCanvasTextItem::DrawnSize` after drawing, or `AHUD::GetTextSize` (VERIFIED, UFont only).
  The core should not depend on engine measurements for layout; if it must, measure once per string and cache.

### 5.6 Lighting units and the sky rig
- Directional light: lux; `SetAtmosphereSunLight(true)`, `SetAtmosphereSunLightIndex(0)` (moon: second light,
  index 1). Spec's sun = 10 lux works because exposure is automatic (narrow clamp + bias from the core).
- Local lights: `SetIntensityUnits(ELightUnits::Candelas)` **then** `SetIntensity(cd)`;
  `SetAttenuationRadius(cm)`; `SetUseInverseSquaredFalloff(true)`.
- Sky light: `SourceType = SLS_CapturedScene`, `bRealTimeCapture = true`, Movable — set before
  `RegisterComponent()`; then `SetIntensity`, `SetLightColor`.
- Sky atmosphere + height fog + optional volumetric cloud as components on the director; all animated through
  the VERIFIED setters. Volumetric fog: `SetVolumetricFog(true)` plus the light's `SetVolumetricScatteringIntensity`.
- Mobility: every runtime light **Movable** (no static lighting exists in this project).

### 5.7 Materials at runtime
- MIDs: `UMaterialInstanceDynamic::Create(Parent, this)` or `Comp->CreateDynamicMaterialInstance(Slot)`;
  keep them in a `UPROPERTY()` array. `SetScalarParameterValue/SetVectorParameterValue` silently ignore unknown names.
- Parameter discovery order: (1) names the editor script wrote to `gen_manifest.json` using
  `MaterialEditingLibrary.get_scalar/vector/texture_parameter_names` (VERIFIED); (2) `Cast<UMaterialInstance>(M)`
  → iterate `ScalarParameterValues/VectorParameterValues[i].ParameterInfo.Name` (VERIFIED, overridden values only);
  (3) `GetAllScalarParameterInfo` (UNSURE). Match case-insensitively (`emissive` + `strength|intensity|scale`;
  vector `emissive` + `factor|color`). Nothing found → log once, leave the material alone.
- ISM per-instance data: `SetNumCustomDataFloats(n)` before adding; `SetCustomDataValue(i, k, v)`; material
  reads `PerInstanceCustomData`. Per-component: `SetCustomPrimitiveDataFloat` (VERIFIED).

### 5.8 Audio
- Music/ambience: `UAudioComponent` created with `NewObject` + `RegisterComponent` (or `SpawnSound2D(..., bAutoDestroy=false)`),
  `bAllowSpatialization = false`, `bIsUISound = false` (so pause works), `SetSound`, `FadeIn(sec, vol)`; cross-fade with
  `AdjustVolume(sec, level)`; **`FadeOut` stops the component at the end**.
- Looping: imported `USoundWave::bLooping` is false; the editor script sets `looping=True` and saves (VERIFIED);
  runtime fallback `Wave->bLooping = true;` before `Play()`.
- One-shots: `UGameplayStatics::PlaySound2D` / `SpawnSoundAtLocation` (VERIFIED). Note Python names
  `play_sound2d`, `spawn_sound2d` (no underscore before 2d).

### 5.9 Files, command line, logging, quitting
- Data dir: `FPaths::ProjectContentDir() / TEXT("Sunturn/Data/")`; read bytes with `FFileHelper::LoadFileToArray`
  → `std::string(reinterpret_cast<const char*>(Bytes.GetData()), size_t(Bytes.Num()))`. Write saves with
  `SaveArrayToFile` (byte-exact UTF-8) into `FPaths::ProjectSavedDir()`. `IFileManager::Get().MakeDirectory(Dir, true)`.
- Command line: `FParse::Param(FCommandLine::Get(), TEXT("SunturnSafe"))`;
  `FParse::Value(FCommandLine::Get(), TEXT("SunturnChapter="), Str)`; numbers (`-SunturnHour=`) as string →
  core parser (FParse float overloads use C-runtime conversion; locale behaviour UNSURE).
- Quit: `UKismetSystemLibrary::QuitGame(this, PC, EQuitPreference::Quit, false)`.

### 5.10 Console variables and scalability
`IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VolumetricFog")); if (V) V->Set(1, ECVF_SetByCode);`
Priority trap: a value set with `ECVF_SetByCode` outranks scalability/ini; later scalability changes will not
override it (and a lower-priority set is ignored with a log warning). For F2 quality cycling use
`UGameUserSettings::GetGameUserSettings()->SetOverallScalabilityLevel(L); ->ApplyNonResolutionSettings();`
and only set explicit cvars for things scalability does not cover (Lumen on/off: `r.DynamicGlobalIlluminationMethod`,
`r.ReflectionMethod`). Always null-check `FindConsoleVariable`.

| cvar | type | meaning | conf | note |
|---|---|---|---|---|
| `r.ScreenPercentage` | float | Primary render resolution in % (100 = native; with TSR upscaling lower values are fine). | KNOWN |  |
| `r.DynamicGlobalIlluminationMethod` | int | 0 None, 1 Lumen, 2 Screen space (SSGI), 3 Plugin. Matches EDynamicGlobalIlluminationMethod (VERIFIED enum order). | KNOWN | F2 "Lumen off" -> 2 or 0. |
| `r.ReflectionMethod` | int | 0 None, 1 Lumen, 2 Screen space reflections. | KNOWN |  |
| `r.Lumen.DiffuseIndirect.Allow` | int | Master switch for Lumen GI (1). | KNOWN |  |
| `r.Lumen.Reflections.Allow` | int | Master switch for Lumen reflections (1). | KNOWN |  |
| `r.RayTracing` | int | Hardware ray tracing support at all (read at startup). 0 = off. | VERIFIED | Defaults to 0 - Runtime/Renderer/Private/DeferredShadingRenderer.cpp:278-279 (5.8.4, read from the 5.8.4 source); BaseEngine.ini enables ray tracing only for iOS / Android / Mac. Pinned to 0 in DefaultEngine.ini (commit 07339e8) and listed in the F9 cvar report; live value 0 in every Round 3 report. [real build 2026-11-27, round 3] |
| `r.Lumen.HardwareRayTracing` | int | 0 = software Lumen (mesh distance fields), 1 = hardware ray tracing when available. Keep 0. | VERIFIED | C++ default 1 ('when available') - Runtime/Renderer/Private/Lumen/LumenHardwareRayTracingCommon.cpp:17-18 (5.8.4, read from the 5.8.4 source). CORRECTION (Round 3): the round-2 F9 value 1 was only this default; hardware ray tracing was never active on the owner's PC (log: 'Ray tracing is disabled. Reason: disabled through project setting (r.RayTracing=0)'), so the round-2 GPU hang happened with software Lumen + virtual shadow maps. Pinned to 0 in DefaultEngine.ini since commit 07339e8; live value 0 in every Round 3 F9 report. [real build 2026-11-27, round 3] |
| `r.Lumen.TraceMeshSDFs` | int | Software Lumen detail tracing against mesh SDFs. | UNSURE | Do not set; defaults are fine. |
| `r.Shadow.Virtual.Enable` | int | Virtual shadow maps on/off. | KNOWN | Fallback when off: cascaded shadow maps. |
| `r.Shadow.Virtual.ResolutionLodBiasDirectional` | float | VSM resolution bias for directional lights (negative = sharper, costlier). | KNOWN |  |
| `r.DepthOfFieldQuality` | int | 0 off ... 4 highest. Our miniature look needs >= 2. | KNOWN |  |
| `r.BloomQuality` | int | 0 off ... 5. | KNOWN |  |
| `r.VolumetricFog` | int | Volumetric fog on/off globally. | KNOWN |  |
| `r.VolumetricFog.GridPixelSize` | int | Froxel XY size in pixels (default 16; 8 = sharper shafts, 4x cost). | KNOWN |  |
| `r.VolumetricFog.GridSizeZ` | int | Froxel depth slices (default 64; 128 sharper). | KNOWN |  |
| `r.VolumetricFog.HistoryWeight` | float | Temporal accumulation (default 0.9). | KNOWN |  |
| `r.Tonemapper.Sharpen` | float | Post sharpen (0 off). | KNOWN |  |
| `r.TonemapperGamma` | float | 0 = default sRGB output curve. | KNOWN | Do not touch. |
| `r.Tonemapper.GrainQuantization` | int | 1 = dither to avoid banding. | KNOWN |  |
| `r.TonemapperFilm` | int | REMOVED (UE 4.26+ always uses the filmic tonemapper). | KNOWN | Never set: FindConsoleVariable returns nullptr. |
| `r.AntiAliasingMethod` | int | 0 none, 1 FXAA, 2 TAA, 3 MSAA (forward only), 4 TSR. | KNOWN |  |
| `r.MotionBlurQuality` | int | 0 disables motion blur. | KNOWN |  |
| `r.Fog` | int | Height fog on/off. | KNOWN |  |
| `r.LightShaftQuality` | int | Screen-space light shafts (bloom/occlusion) on/off. | KNOWN |  |
| `r.VolumetricCloud` | int | Volumetric clouds on/off. | UNSURE | Prefer hiding the component. |
| `r.SkyLight.RealTimeReflectionCapture` | int | Allows real-time sky light capture. | UNSURE |  |
| `r.SupportExpFogMatchesVolumetricFog` | int | Makes height fog take its colours from the volumetric fog settings (mentioned in the VERIFIED fog property docs). | VERIFIED | Read-only/startup; mentioned in ExponentialHeightFogComponent docs. Do not set at runtime. |
| `sg.ResolutionQuality` | int | Scalability group (0..4; Resolution is a percentage 10..100 in some versions). | KNOWN | Prefer UGameUserSettings setters over sg.* cvars. |
| `sg.ViewDistanceQuality` | int | Scalability 0..4. | KNOWN |  |
| `sg.AntiAliasingQuality` | int | Scalability 0..4. | KNOWN |  |
| `sg.ShadowQuality` | int | Scalability 0..4. | KNOWN |  |
| `sg.GlobalIlluminationQuality` | int | Scalability 0..4 (Lumen GI quality; 0-1 turn Lumen GI off on default scalability ini). | KNOWN |  |
| `sg.ReflectionQuality` | int | Scalability 0..4. | KNOWN |  |
| `sg.PostProcessQuality` | int | Scalability 0..4. | KNOWN |  |
| `sg.TextureQuality` | int | Scalability 0..4. | KNOWN |  |
| `sg.EffectsQuality` | int | Scalability 0..4. | KNOWN |  |
| `sg.FoliageQuality` | int | Scalability 0..4. | KNOWN |  |
| `sg.ShadingQuality` | int | Scalability 0..4 (UE5). | KNOWN |  |
| `t.MaxFPS` | float | Frame cap (0 = unlimited). | KNOWN | UGameUserSettings::SetFrameRateLimit is the reflected alternative. |
| `r.VSync` | int | VSync on/off. | KNOWN |  |

---

## 6. Editor Python (import script)

### 6.1 Startup
- The Python plugin executes every `init_unreal.py` found in `Content/Python/` (project and plugins) once,
  during editor start-up after the engine has initialised; `Content/Python` is on `sys.path`, so
  `import sunturn_setup` works (KNOWN). At that moment the asset registry may still be scanning and the editor
  UI may not be up → do the work later from a Slate tick:

```python
# Content/Python/init_unreal.py — must never raise at import time
import unreal

_state = {"handle": None, "busy": False, "ticks": 0}

def _tick(delta_seconds):
    if _state["busy"]:
        return
    _state["ticks"] += 1
    try:
        ar = unreal.AssetRegistryHelpers.get_asset_registry()
        if _state["ticks"] < 60 or ar.is_loading_assets():
            return                                   # wait: editor still loading
        _state["busy"] = True                        # re-entrancy guard (imports pump Slate)
        unreal.unregister_slate_post_tick_callback(_state["handle"])
        import sunturn_setup
        sunturn_setup.run()
    except Exception as exc:                         # never propagate into the editor
        unreal.log_error("[sunturn] setup failed: %s" % exc)

try:
    _state["handle"] = unreal.register_slate_post_tick_callback(_tick)
except Exception as exc:
    unreal.log_error("[sunturn] could not schedule setup: %s" % exc)
```
- Progress: `with unreal.ScopedSlowTask(total, "Sunturn setup") as task: task.make_dialog(True); task.enter_progress_frame(1, "…")`
  (VERIFIED). Process a small batch per tick if the total is large.
- Logging: `unreal.log/log_warning/log_error` go to the Output Log and `Saved/Logs/<Project>.log`; the script
  additionally writes `Saved/Logs/SunturnSetup.log` itself (`unreal.Paths.project_log_dir()`).
- Engine version: `unreal.SystemLibrary.get_engine_version()` → parse `major.minor` with a regex.
- Saving: `unreal.EditorAssetLibrary.save_directory("/Game/Sunturn/Gen", only_if_is_dirty=True, recursive=True)`
  and/or `unreal.EditorLoadingAndSavingUtils.save_dirty_packages(False, True)`.

### 6.2 Shared helper
```python
def setp(obj, name, value, log=unreal.log_warning):
    """Set an editor property; never raise. Returns True on success."""
    try:
        obj.set_editor_property(name, value)
        return True
    except Exception as exc:
        log("[sunturn] %s.%s not set: %s" % (type(obj).__name__, name, exc))
        return False

def make_generic_pipeline():
    p = unreal.InterchangeGenericAssetsPipeline()          # transient, in memory
    setp(p, "use_source_name_for_asset", True)
    setp(p, "asset_type_sub_folders", False)
    cm = p.get_editor_property("common_meshes_properties")
    setp(cm, "force_all_mesh_as_type", unreal.InterchangeForceMeshType.IFMT_STATIC_MESH)
    setp(cm, "vertex_color_import_option", unreal.InterchangeVertexColorImportOption.IVCIO_IGNORE)
    setp(cm, "recompute_normals", False)
    setp(cm, "import_lods", False)
    mp = p.get_editor_property("mesh_pipeline")
    setp(mp, "import_static_meshes", True)
    setp(mp, "build_nanite", False)
    if not setp(mp, "collision", False):
        setp(mp, "import_collision", False)
    setp(mp, "generate_lightmap_u_vs", False)
    mat = p.get_editor_property("material_pipeline")
    setp(mat, "import_materials", True)
    setp(mat, "material_import", unreal.InterchangeMaterialImportOption.IMPORT_AS_MATERIAL_INSTANCES)
    setp(mat, "search_location", unreal.InterchangeMaterialSearchLocation.LOCAL)
    return p
```
Every name above is VERIFIED; whether sub-pipelines are already instantiated on a fresh Python-constructed
pipeline is KNOWN-ish (they are default subobjects) — `get_editor_property` returning `None` must be handled
(skip those settings).

### 6.3 Import recipe A — AssetTools import task (default Interchange glTF stack)
```python
def import_glb_a(glb_path, dest_dir, use_override=False):
    task = unreal.AssetImportTask()
    setp(task, "filename", glb_path)
    setp(task, "destination_path", dest_dir)        # /Game/Sunturn/Gen/Meshes/<assetId>
                                                     # 5.8.4 result: <dest>/<id>/StaticMeshes/<id> (+ Materials/, Textures/)
    setp(task, "automated", True)                   # no dialogs
    setp(task, "replace_existing", True)
    setp(task, "replace_existing_settings", True)
    setp(task, "save", True)
    setp(task, "async_", False)                     # trailing underscore!
    keep = None
    if use_override:                                 # optional: our settings instead of the default stack
        keep = make_generic_pipeline()
        ov = unreal.InterchangePipelineStackOverride()
        ov.add_pipeline(keep)
        setp(task, "options", ov)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    try:
        return [str(p) for p in task.get_editor_property("imported_object_paths")]
    except Exception:
        return []
```
- With `use_override=False` Interchange uses the project's default glTF pipeline stack, which includes Epic's
  glTF pipeline and creates material instances of Epic's glTF parent materials — the most "stock" result
  (TECH_SPEC fallback material). `destination_name` is ignored by Interchange (doc says so).
- With the override, only our generic pipeline runs (the glTF-specific one is skipped) — materials are then
  created by the generic material pipeline; names/parents may differ. Use the default first; use the override
  only if the default produced collisions/Nanite/extra assets we do not want.
- Synchronous behaviour: `automated=True, async_=False` imports synchronously to our knowledge (KNOWN-ish);
  the verification recipe makes this irrelevant.

### 6.4 Import recipe B — InterchangeManager directly
```python
def import_glb_b(glb_path, dest_dir):
    im = unreal.InterchangeManager.get_interchange_manager_scripted()
    src = unreal.InterchangeManager.create_source_data(glb_path)
    if not im.can_translate_source_data(src):
        unreal.log_error("[sunturn] Interchange cannot read %s" % glb_path)
        return False
    params = unreal.ImportAssetParameters()
    setp(params, "is_automated", True)
    setp(params, "replace_existing", True)          # late field; may fail on old versions
    pipeline = make_generic_pipeline()              # keep a Python reference until the import is done
    try:
        arr = params.get_editor_property("override_pipelines")
        arr.append(unreal.SoftObjectPath(pipeline.get_path_name()))
        params.set_editor_property("override_pipelines", arr)
    except Exception as exc:
        unreal.log_warning("[sunturn] override pipelines not set (%s); default stack used" % exc)
    im.import_asset(dest_dir, src, params)          # synchronous; return type varies -> ignored
    try:
        im.wait_until_all_tasks_done(False)
    except Exception:
        pass
    return True
```
UNSURE parts: whether a transient pipeline referenced by soft path is honoured on every 5.x version (fallback:
default stack, which is still fine), and `import_asset` blocking semantics (hence `wait_until_all_tasks_done`).

### 6.5 Audio import
- `.wav`: recipe A with `factory = unreal.SoundFactory()` (VERIFIED class, `auto_create_cue=False`) or no
  factory (Interchange audio exists in 5.8 docs; availability in 5.5 UNSURE).
- `.ogg`: works on **5.8.4** (2026-11-27: `SoundFactory` formats `wav, aif, aiff, ogg, flac, opus, mp3`, all 239 sounds imported). Still **UNSURE** whether 5.5's importer accepts OGG. Before importing, read
  `unreal.SoundFactory().get_editor_property("formats")` (VERIFIED) and look for `ogg`. Strong recommendation
  to the audio task: also ship a `.wav` twin of every loop in `SourceAssets/` — Unreal re-encodes on cook
  anyway, so WAV loses nothing and removes the only UNSURE step.
- After import: `wave.set_editor_property("looping", True)` for loops, then `EditorAssetLibrary.save_loaded_asset(wave)`.

### 6.6 Verification / discovery recipe (assumes no names)
```python
def discover(dest_dir):
    ar = unreal.AssetRegistryHelpers.get_asset_registry()
    try:
        ar.scan_paths_synchronous([dest_dir], True)
    except Exception:
        pass
    found = {}
    for ad in (ar.get_assets_by_path(dest_dir, recursive=True) or []):
        try:
            cls = str(ad.asset_class_path.asset_name)          # 5.1+
        except Exception:
            cls = str(ad.get_editor_property("asset_class"))   # older fallback
        found.setdefault(cls, []).append("%s.%s" % (ad.package_name, ad.asset_name))
    return found      # e.g. {"StaticMesh": [...], "MaterialInstanceConstant": [...], "Texture2D": [...]}

def describe_mesh(object_path):
    mesh = unreal.EditorAssetLibrary.load_asset(object_path)
    b = mesh.get_bounds()                                      # cm, local
    slots = []
    for sm in mesh.get_editor_property("static_materials"):
        mi = sm.get_editor_property("material_interface")
        entry = {"slot": str(sm.get_editor_property("material_slot_name")),
                 "material": mi.get_path_name() if mi else None, "scalars": [], "vectors": [], "textures": []}
        if mi:
            mel = unreal.MaterialEditingLibrary
            for key, fn in (("scalars", mel.get_scalar_parameter_names), ("vectors", mel.get_vector_parameter_names),
                            ("textures", mel.get_texture_parameter_names)):
                try:
                    entry[key] = [str(n) for n in fn(mi)]
                except Exception:
                    pass
        slots.append(entry)
    return {"origin": [b.origin.x, b.origin.y, b.origin.z], "extent": [b.box_extent.x, b.box_extent.y, b.box_extent.z],
            "slots": slots}
```
Rules: exactly one `StaticMesh` expected per asset folder; if several, prefer the one whose name equals the
asset id case-insensitively, else the largest `get_num_triangles(0)`, and log it. Slot names should equal the
glTF material names (`opaque`, `foliage`, `emit_window`…) — **verify**, and if the importer decorated them,
match by "contains". Zero meshes → mark the asset missing in the manifest (the shell shows a placeholder).

### 6.7 Building enhancement materials
```python
at  = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary
mat = at.create_asset("M_SunturnPainterly", "/Game/Sunturn/Gen/Materials", unreal.Material, unreal.MaterialFactoryNew())
setp(mat, "material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
loc = getattr(unreal.BlendableLocation, "BL_SCENE_COLOR_AFTER_TONEMAPPING", None) or \
      getattr(unreal.BlendableLocation, "BL_AFTER_TONEMAPPING", None)
if loc is not None:
    setp(mat, "blendable_location", loc)
st = mel.create_material_expression(mat, unreal.MaterialExpressionSceneTexture, -700, 0)
setp(st, "scene_texture_id", unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)
uv = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -700, 200)
cu = mel.create_material_expression(mat, unreal.MaterialExpressionCustom, -350, 0)
setp(cu, "inputs", [unreal.CustomInput(input_name="UV"), unreal.CustomInput(input_name="Src")])
setp(cu, "output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
setp(cu, "code", "return SceneTextureLookup(UV, 14, false).rgb;")   # 14 = PPI_PostProcessInput0 (VERIFIED value)
print(mel.get_material_expression_input_names(cu))                   # expect ['UV', 'Src']
ok = mel.connect_material_expressions(uv, "", cu, "UV")
ok &= mel.connect_material_expressions(st, "", cu, "Src")            # keeps PostProcessInput0 alive (the trick)
ok &= mel.connect_material_property(cu, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
errors = mel.recompile_material(mat)                                  # list (5.8) or None
stats = mel.get_statistics(mat)                                       # num_pixel_shader_instructions > 0 => compiled
unreal.EditorAssetLibrary.save_loaded_asset(mat)
```
**The SceneTexture-in-Custom trick (KNOWN community technique, HLSL names UNSURE):** a Custom node can call
the internal HLSL `SceneTextureLookup(float2 UV, int SceneTextureId, bool bFiltered)` only if the material
compiler has bound that scene texture, which happens only when a `SceneTexture` expression with that id is
*connected* to something that reaches an output. Wiring the SceneTexture node into an (unused) Custom input
achieves that. Neighbour samples: `SceneTextureLookup(UV + float2(dx,dy) * InvSize, 14, false)` with
`InvSize` from the SceneTexture node's second/third output (names UNSURE — discover with
`get_material_expression_output_names`). Caveat: `TexCoord[0]` equals the viewport UV; it equals the scene
texture UV when screen percentage is 100 and the viewport fills the buffer. If artefacts appear, replace `UV`
with `GetDefaultSceneTextureUV(Parameters, 14)` (UNSURE name). The manifest marks the painterly filter
"compiled" only when `errors` is empty (or stats show instructions), else the shell never enables it.

Material properties used (VERIFIED): `blend_mode`, `shading_model`, `two_sided`, `material_domain`,
`blendable_location`, `opacity_mask_clip_value`, `used_with_instanced_static_meshes`, `is_sky`.
**Set `used_with_instanced_static_meshes=True` on every material we create that may sit on an ISM** — in the
editor the flag is added automatically, in a **cooked** build a missing flag makes the mesh render with the
default material.

### 6.8 Epic's glTF material instances (runtime discovery is still mandatory)

**Settled on 5.8.4 (Round 3, §2c):** the import creates one `MaterialInstanceConstant` per glTF material at
`/Game/Sunturn/Gen/Meshes/<id>/<id>/Materials/<slot>`, parented to `/InterchangeAssets/gltf/MaterialInstances/MI_Default_Opaque`
(plugin content, without the instanced-static-mesh usage). The setup (`importer.allow_instancing`) ORs usage bit 7
into `base_property_overrides.override_usage_flags` and `.usage_flags` of every `/Game/` instance, writes the struct
back, calls `MaterialEditingLibrary.update_material_instance` and saves; meshes whose instances are all done are
marked in `Saved/SunturnImportState.json` (`"instancing_done"`) so later editor starts do not load them. The text
below is the pre-run belief, kept for the parameter names (parent path corrected).

What we believe (not verifiable here): Interchange creates `MaterialInstanceConstant`s whose parents live in
the Interchange plugin content (paths like `/InterchangeAssets/gltf/MaterialInstances/MI_Default_Opaque` — seen on 5.8.4,
`…_Opaque_DS` (double-sided), `…_Mask`, `…_Blend`, unlit variants), with parameters named like
`BaseColorFactor`, `BaseColorTexture`, `MetallicFactor`, `RoughnessFactor`, `EmissiveFactor`,
`EmissiveTexture`, `EmissiveStrength`, `AlphaCutoff`, `NormalTexture`. The older Datasmith-based
glTF importer used different paths (`/GLTFImporter/...`) and names. **None of these strings may appear in the
shell.** The editor script records, per material slot: the MI path, its parent path
(`mi.get_editor_property("parent")`, VERIFIED `parent`), and the scalar/vector/texture parameter names
(VERIFIED functions). The shell picks emissive controls from those lists with the case-insensitive rules in
§5.7 and logs which names it used in the F9 report.
Cooking caveat (UNSURE): Epic's parent materials live in plugin content; whether they carry the
`bUsedWithInstancedStaticMeshes` usage is unknown. For packaged builds, check the cook log for
"needed to have new flag set bUsedWithInstancedStaticMeshes"; the robust fix is our own parent materials
(enhancement layer) with the flag set.

### 6.9 Fonts (editor side, for the UFont text path)
**Not needed since Round 3:** the shell builds run-time UFonts from the TTF files itself (§5.5). Kept for reference.
`FontFileImportFactory` (VERIFIED) imports `.ttf` into a `FontFace`; then create a `Font` asset
(`at.create_asset(name, path, unreal.Font, unreal.FontFactory())`, VERIFIED class names) and set
`font_cache_type = unreal.FontCacheType.RUNTIME`, `legacy_font_size` (e.g. 48). Wiring the FontFace into
`composite_font.default_typeface.fonts[0].font` is UNSURE in Python (nested struct copy semantics) — if it
fails, the shell falls back to the Slate path or `GEngine->GetLargeFont()`.

---

## 7. Things that look right but are wrong

1. **`FieldOfView` is horizontal.** Passing the spec's 24.7° vertical gives a 13.9° vertical view at 16:9
   (telephoto). Convert per frame from the real viewport aspect (§5.3).
2. **`FRotator(X, Y, Z)` is not roll/pitch/yaw in XYZ order** — the constructor is `(Pitch, Yaw, Roll)`.
3. **FVector is double.** `float f = V.X;` warns/errors; `FVector(x, y, z)` with float args is fine, but
   arithmetic results are double. Cast explicitly.
4. **`UE_LOG(LogSunturn, Log, TEXT("%s"), Str)`** — needs `*Str`. `%d` with `int64`/`size_t`/`Num()` of a 64-bit
   container is wrong; cast to `int32` or use `%lld` with `int64`. `%f` with `FVector` is meaningless —
   use `*V.ToString()`.
5. **Members after `GENERATED_BODY()` are private** until you write `public:`.
6. **Components made with `NewObject` do nothing until `RegisterComponent()`.** `CreateDefaultSubobject` is
   constructor-only; calling it in BeginPlay crashes/asserts.
7. **Set mobility before attaching/registering**, and never attach a Movable child under a Static parent
   ("Mobility of … : must be Movable to attach") — make the root Movable too.
8. **MIDs / loaded assets must live in `UPROPERTY` members**; a raw `UMaterialInstanceDynamic*` local kept in a
   plain `std::vector` gets garbage-collected → dangling pointer crash minutes later.
9. **`SetStaticMesh` on a registered Static-mobility component fails** (returns false, logs). Movable first.
10. **`bUsedAsAtmosphereSunLight` does not exist** (old name still in docs text); it is `bAtmosphereSunLight`
    / `SetAtmosphereSunLight`. And without it the sky atmosphere stays black.
11. **`SetVolumetricFogAlbedo` takes `FColor`**, `ULightComponent::SetBloomTint` takes `FColor`,
    `USkyAtmosphereComponent::SetGroundAlbedo` takes `FColor` — passing `FLinearColor` does not compile
    (no implicit conversion; `FLinearColor::ToFColor(true)`).
12. **`ULightComponent::SetLightColor(FLinearColor, bool bSRGB=true)` vs `USkyLightComponent::SetLightColor(FLinearColor)`** —
    different signatures on sibling classes; and the stored light colour is an 8-bit `FColor`.
13. **Post-process fields are ignored without `bOverride_X = true`.** Setting `Settings.BloomIntensity` alone
    does nothing.
14. **`DepthOfFieldFocalDistance = 0` disables DOF**; and with `AutoExposureApplyPhysicalCameraExposure` on,
    changing the f-stop changes brightness.
15. **`UAudioComponent::FadeOut` stops the sound.** Use `AdjustVolume` to cross-fade without stopping.
16. **`GameplayStatics.play_sound_2d` does not exist** — Python is `play_sound2d`; C++ is `PlaySound2D`.
17. **Enum spellings differ between Python and C++**: `VT_BLEND_LINEAR` ↔ `VTBlend_Linear`, `AEM_HISTOGRAM` ↔
    `AEM_Histogram`, `SLS_CAPTURED_SCENE` ↔ `SLS_CapturedScene`. Namespaced enums need `::Type` in
    declarations (`EComponentMobility::Type`, `ECollisionEnabled::Type`, `EEndPlayReason::Type`).
18. **`SetAerialPespectiveViewDistanceScale`** — the engine misspelling is the real name; the "correct"
    spelling does not compile.
19. **`FParse::Param` takes the name without "-", `FParse::Value` needs the trailing "="**.
20. **`FString::StartsWith`/`Contains` default to case-INsensitive.**
21. **`UTF8_TO_TCHAR(p)` / `TCHAR_TO_UTF8(*s)` return pointers to temporaries** — storing them dangles.
22. **K2_ names:** Python `set_world_location` is the Blueprint wrapper `K2_SetWorldLocation`; C++ calls
    `SetWorldLocation(...)` with `(bSweep, OutHit*, ETeleportType)` params. Conversely `UCanvas` text/texture
    drawing *is* `K2_DrawText`/`K2_DrawTexture` in C++ (Python strips the prefix).
23. **`AssetImportTask.destination_name` is ignored by Interchange** — names come from the pipeline/source.
24. **Assets referenced only by string are not cooked** → `LoadObject` returns null only in the packaged game.
25. **`ECVF_SetByCode` wins over scalability** — a cvar set by code is no longer controlled by the quality
    menu.
26. **`std::unique_ptr` to an incomplete type in a UCLASS** fails in the generated `.gen.cpp` (§3.3).
27. **`UPROPERTY() TMap<FString, TArray<...>>` is not allowed** (no nested containers in reflected
    properties) — wrap the inner array in a USTRUCT or keep a separate flat array.
28. **`UStaticMesh::StaticMaterials` / `UStaticMeshComponent::StaticMesh` are private** — use the getters.
29. **ISM `UpdateInstanceTransform` without `bMarkRenderStateDirty`** shows nothing until something else
    dirties the component — mark dirty on the last update of the frame.
30. **The volumetric cloud default material path and Epic's glTF material parameter names are not
    guaranteed** — always load with `LOAD_NoWarn` and null-check.

---

## 8. Riskiest UNSURE items and their fallbacks

| item | risk | fallback the shell/script must implement |
|---|---|---|
| Epic glTF MI parent paths & parameter names | names differ per version | editor script records parameter names (VERIFIED APIs) → manifest; shell matches heuristically; nothing found → no emissive animation, log |
| `FSlateFontInfo(path, size)` + `FCanvasTextItem` Slate overload | **settled 2026-11-27:** the constructor is deprecated since 5.6; the composite-font replacement compiles but a file font never draws on the canvas (§2b). **Round 3:** a run-time UFont (`FontCacheType = Runtime`, internal composite font = the TTF) through `FSlateFontInfo(UFont*, Points)` compiles and draws (§2c, §5.5) | run-time UFont → `GEngine->GetLargeFont()` |
| OGG import in 5.5 | importer may reject `.ogg` | check `SoundFactory.formats`; ship WAV twins |
| Volumetric cloud default material path | path/cook | `LoadObject(..., LOAD_NoWarn)`; null → hide cloud component |
| `GetAllScalarParameterInfo` | signature drift | manifest names, then `UMaterialInstance::ScalarParameterValues` (VERIFIED) |
| SceneTextureLookup / GetDefaultSceneTextureUV in Custom HLSL | internal HLSL names | compile check (`recompile_material` errors / `get_statistics`) → manifest flag; shell enables painterly only if flagged |
| Mouse wheel polling | which key reports | read both axis and scroll keys |
| Interchange override pipelines via soft path | ignored on some versions | default glTF stack is acceptable; discovery recipe never assumes names |
| `GDynamicRHI->GetName()` | diagnostics only | not needed: `FApp::GetGraphicsRHI()` is VERIFIED on 5.8.4 |
| `FImageUtils::ImportFileAsTexture2D` | may not exist | textures imported by the editor (manifest) |
| Enhanced-Input default and key polling | polling could fail if a custom input class swallowed keys | DefaultInput.ini legacy class lines (§2) |

---

## 9. Not verified here (honest list)

- Until 2026-11-27 no C++ was compiled and no editor was run. Since then: one real build on UE 5.8.4 / MSVC 14.44
  (§2b). Everything the shell calls compiles on 5.8.4, but KNOWN signatures of members the shell does not call
  still come from memory of UE 4.2x–5.x sources, and nothing was compiled against 5.3–5.7.
- Enumerator C++ casing, default arguments, and C++ access levels are not provable from the Python reference.
- Which members of the 5.8 reference are missing in 5.5 is judged from memory (flagged as "late addition").
- Ini keys for renderer/packaging/Windows settings could not be checked (those settings classes are not in
  the Python reference); `GameMapsSettings` keys are VERIFIED.
- Behaviour claims (sync import, init_unreal timing, Slate font fallback, cook usage flags) are KNOWN-ish
  at best and are always paired with a verification step or fallback.

---

## 10. Reference tables (generated from `ue_api_facts.json`)

Columns: C++ member (for editor classes: the Python call form), confidence, Python name matched, note.

### `FString`

kind **struct** · module `Core` · include `Containers/UnrealString.h` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `FString()` | KNOWN |  |  |
| `FString(const TCHAR* Str)` | KNOWN |  |  |
| `FString(int32 InCount, const TCHAR* InSrc)` | KNOWN |  | Construct from pointer + length (use with FUTF8ToTCHAR). |
| `int32 Len() const` | KNOWN |  |  |
| `bool IsEmpty() const` | KNOWN |  |  |
| `const TCHAR* operator*() const` | KNOWN |  | Use *Str for %s in UE_LOG / Printf. |
| `static FString Printf(const TCHAR* Fmt, ...)` | KNOWN |  | Actually a variadic template in UE5; call exactly as FString::Printf(TEXT("%d"), N). |
| `static FString FromInt(int32 Num)` | KNOWN |  |  |
| `static FString SanitizeFloat(double InFloat, const int32 InMinFractionalDigits = 1)` | KNOWN |  | Always "." decimal point. Prefer the core formatter for user-facing numbers. |
| `bool Equals(const FString& Other, ESearchCase::Type SearchCase = ESearchCase::CaseSensitive) const` | KNOWN |  |  |
| `bool StartsWith(const FString& InPrefix, ESearchCase::Type SearchCase = ESearchCase::IgnoreCase) const` | KNOWN |  | Default is IgnoreCase! |
| `bool EndsWith(const FString& InSuffix) const` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in PC round 9, commit e4f322c, Shell/SunturnProbeKf1.cpp:116 - R.EndsWith(TEXT("_") + Key) on a const FString with one FString argument, the result stored in a bool (0 errors / 0 warnings; round 10 rebuilt the whole module at that commit, again 0 / 0). The PC report quotes no engine declaration or line for it, so only this call form is declared: one argument. Not verified: a second (search case) parameter and the default comparison - assume IgnoreCase, like StartsWith (from memory); the parameter's exact type and name. [real build 2026-11-27, round 9] |
| `bool Contains(const FString& SubStr, ESearchCase::Type SearchCase = ESearchCase::IgnoreCase, ESearchDir::Type SearchDir = ESearchDir::FromStart) const` | KNOWN |  | Default is IgnoreCase! |
| `FString ToLower() const` | KNOWN |  | Engine ToLower is locale-independent for ASCII; still prefer explicit comparisons. |
| `int32 ParseIntoArray(TArray<FString>& OutArray, const TCHAR* pchDelim, bool bInCullEmpty = true) const` | VERIFIED |  | Real declaration: CORE_API int32 ParseIntoArray(TArray<UE_STRING_CLASS>& OutArray, const ElementType* pchDelim, bool bInCullEmpty = true) const - Runtime/Core/Public/Containers/UnrealString.h.inl:1746 (5.8.4), quoted by the PC report (kf1/REPORT.md section 8); for FString the string class is FString and the element type TCHAR. Was KNOWN with the parameter name InCullEmpty. Used in SunturnAssetLibrary.cpp and SunturnDirector.cpp. [real build 2026-11-27, round 9] |
| `FString operator/(const FString& Rhs) const` | KNOWN |  | Path join helper (adds "/"); declared as a friend operator in UE5. |
| `FString TrimStartAndEnd() const` | KNOWN |  | [added by shell scaffold task] |
| `FString& operator+=(const FString& Str)` | KNOWN |  | [added by shell scaffold task] |
| `FString& operator+=(const TCHAR* Str)` | KNOWN |  | [added by shell scaffold task] |
| `friend FString operator+(const FString& A, const FString& B)` | KNOWN |  | Also FString + const TCHAR* and const TCHAR* + FString. [added by shell scaffold task] |
| `friend FString operator+(const FString& A, const TCHAR* B)` | KNOWN |  | [added by shell scaffold task] |
| `friend FString operator+(const TCHAR* A, const FString& B)` | KNOWN |  | [added by shell scaffold task] |
| `friend bool operator==(const FString& A, const FString& B)` | KNOWN |  | CASE-INSENSITIVE (like TMap<FString> keys). Use Equals(..., ESearchCase::CaseSensitive) when case matters. [added by shell scaffold task] |
| `friend bool operator==(const FString& A, const TCHAR* B)` | KNOWN |  | [added by shell scaffold task] |
| `friend bool operator!=(const FString& A, const FString& B)` | KNOWN |  | [added by shell scaffold task] |
| `friend bool operator!=(const FString& A, const TCHAR* B)` | KNOWN |  | [added by shell scaffold task] |
| `friend FString operator/(const FString& A, const TCHAR* B)` | KNOWN |  | Path join. [added by shell scaffold task] |
| `begin() / end() (ranged-for support)` | KNOWN |  | for (const TCHAR Ch : Str) compiles - SunturnDirector.cpp (REPORT.md section 13 (auto-capture code, commit 24c4f5a, built first try with 0 warnings)), compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27. The iterators are engine types (TArray ranged-for iterators), not plain pointers: use them only in a range-for. Stubs: an opaque iterator with *, ++ and != only. [real build 2026-11-27, round 2] |
| `bool FindChar(TCHAR InChar, int32& OutIndex) const` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in PC round 9, commit e4f322c, Shell/SunturnProbeKf1.cpp:85 - Id.FindChar(TEXT('_'), Underscore) on a const FString with a TCHAR and an int32 variable, the result used as a condition (0 errors / 0 warnings; round 10 rebuilt the whole module at that commit, again 0 / 0). The PC report quotes no engine declaration or line for it, so only this call form is declared. Seen in the round-9 run: the index is that of the FIRST occurrence (cmn_lokum_lantern resolved to lokum_lantern, kf1/REPORT.md section 2). Not verified: the parameter names; what OutIndex holds when the character is absent (the shell reads it only after a true result). [real build 2026-11-27, round 9] |
| `FString Mid(int32 Start) const` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in PC round 9, commit e4f322c, Shell/SunturnProbeKf1.cpp:85 - Id.Mid(Underscore + 1) on a const FString with one int32, the result returned as an FString (0 errors / 0 warnings; round 10 rebuilt the whole module at that commit, again 0 / 0). The PC report quotes no engine declaration or line for it, so only this call form is declared: the one-argument form (from Start to the end of the string, as the round-9 run shows). Not verified: a (Start, Count) form, the parameter name. [real build 2026-11-27, round 9] |
| `static FString Join(const TArray<FString>& Range, const TCHAR* Separator)` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in PC round 9, commit e4f322c, Shell/SunturnScenery.cpp:155 - FString::Join(Info.SlotNames, TEXT(", ")) with a TArray<FString> and a TEXT literal, the result dereferenced for a %s (0 errors / 0 warnings; round 10 rebuilt the whole module at that commit, again 0 / 0). Also compiled in PC round 11, commit 19dccc9, Shell/SunturnSkelTest.cpp:175 - FString::Join(Ev, TEXT(" ")). The PC report quotes no engine declaration or line for it, so only this call form is declared: a TArray<FString> range and a const TCHAR* separator. Not verified: the engine's own declaration (believed, from memory, to be a template over the range type), any other range or element type, the parameter names. [real build 2026-11-27, round 9] |
| `void Reset()` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in PC round 11, commit 19dccc9, Shell/SunturnSkelTest.cpp:468 - OutCaptureName.Reset() on an FString, no argument, the result discarded (0 errors / 0 warnings). The PC report quotes no engine declaration or line for it, so only this call form is declared: no argument. Not verified: a reserve-size parameter (believed to exist with a default, from memory; not declared), that the allocation is kept. [real build 2026-11-27, round 11] |
| `const TCHAR& operator[](int32 Index) const` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnProbeNpcs.cpp:178 - Text[Cut] on a const FString& with an int32 index, the character compared with TEXT(' '). No PC report quotes the engine declaration, so only this call form is declared: the const overload. Not verified: the return type (a const TCHAR reference, from memory; the call only compares it), a non-const overload, bounds checking (the shell keeps the index below Len()). [real build 2026-12-01, v1.0 sprint] |
| `FString Left(int32 Count) const` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnProbeNpcs.cpp:182 - Text.Left(Cut) on a const FString& with one int32, the result assigned to an FString. No PC report quotes the engine declaration, so only this call form is declared. Not verified: an rvalue overload, a Count beyond Len(). [real build 2026-12-01, v1.0 sprint] |

### `FName`

kind **struct** · module `Core` · include `UObject/NameTypes.h` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `FName(const TCHAR* Name)` | KNOWN |  |  |
| `FString ToString() const` | KNOWN |  |  |
| `bool IsNone() const` | KNOWN |  |  |
| `NAME_None` | KNOWN |  | Global constant meaning "no name". |

### `FText`

kind **class** · module `Core` · include `Internationalization/Text.h` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `static FText FromString(const FString& String)` | KNOWN |  |  |
| `static FText FromString(FString&& String)` | KNOWN |  |  |
| `const FString& ToString() const` | KNOWN |  |  |
| `static const FText& GetEmpty()` | KNOWN |  |  |

### `StringConv`

kind **namespace** · module `Core` · include `Containers/StringConv.h` · class KNOWN · side cpp

> UTF-8 <-> TCHAR conversion. Macros create temporaries that die at the end of the full expression.

| member | conf | python | note |
|---|---|---|---|
| `UTF8_TO_TCHAR(str)` | KNOWN |  | Temporary! Copy into FString immediately: FString S(UTF8_TO_TCHAR(p)); |
| `TCHAR_TO_UTF8(str)` | KNOWN |  | Temporary! std::string s(TCHAR_TO_UTF8(*Str)); never store the pointer. |
| `FTCHARToUTF8(const TCHAR* Source)` | KNOWN |  | Class. Conv.Get() (const ANSICHAR*), Conv.Length() (int32 bytes, no NUL). Preferred for std::string: std::string(Conv.Get(), Conv.Length()). |
| `FUTF8ToTCHAR(const ANSICHAR* Source, int32 SourceLen)` | KNOWN |  | Class. Conv.Get(), Conv.Length(); then FString(Conv.Length(), Conv.Get()). Works with embedded multi-byte Turkish letters. |

### `FPaths`

kind **class** · module `Core` · include `Misc/Paths.h` · class KNOWN · side cpp

> Same names are VERIFIED on the Python mirror unreal.Paths (UBlueprintPathsLibrary). All return FString with forward slashes and a trailing slash for directories.

| member | conf | python | note |
|---|---|---|---|
| `static FString ProjectDir()` | VERIFIED | `Paths.project_dir` |  |
| `static FString ProjectContentDir()` | VERIFIED | `Paths.project_content_dir` |  |
| `static FString ProjectSavedDir()` | VERIFIED | `Paths.project_saved_dir` |  |
| `static FString ProjectLogDir()` | VERIFIED | `Paths.project_log_dir` |  |
| `static FString ConvertRelativePathToFull(const FString& InPath)` | VERIFIED | `Paths.convert_relative_path_to_full` | Python mirror has an extra optional base_path; the 1-arg C++ overload is KNOWN. |
| `static bool FileExists(const FString& InPath)` | VERIFIED | `Paths.file_exists` |  |
| `static bool DirectoryExists(const FString& InPath)` | VERIFIED | `Paths.directory_exists` |  |
| `static FString GetCleanFilename(const FString& InPath)` | KNOWN |  |  |
| `static FString GetBaseFilename(const FString& InPath, bool bRemovePath = true)` | KNOWN |  |  |
| `static FString ScreenShotDir()` | VERIFIED | `Paths.screen_shot_dir` | unreal.Paths.screen_shot_dir (anchor id in the 5.8 page). Folder the 'shot' console command writes ScreenShotNNNNN.png into (Saved/Screenshots/<platform>/). [added by shell fix pass 2026-11-27] |
| `template <typename... PathTypes> static FString Combine(PathTypes&&... InPaths)` | KNOWN |  | Joins path parts with '/'. FPaths::Combine(FString, FString) compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27 (SunturnDirector.cpp UpdateAutoShot, REPORT.md section 13 (auto-capture code, commit 24c4f5a, built first try with 0 warnings)). The template declaration was not quoted from the header (KNOWN); the stubs accept only arguments an FString can be built from. [real build 2026-11-27, round 2] |
| `static FString GetPath(const FString& InPath)` | KNOWN |  | Directory part of a path, without the trailing slash. compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27 (SunturnDirector.cpp, REPORT.md section 13 (auto-capture code, commit 24c4f5a, built first try with 0 warnings)); exact declaration not quoted (the engine also has an FString&& overload). [real build 2026-11-27, round 2] |

### `FFileHelper`

kind **class** · module `Core` · include `Misc/FileHelper.h` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `static bool LoadFileToArray(TArray<uint8>& Result, const TCHAR* Filename, uint32 Flags = 0)` | KNOWN |  | Recommended: bytes -> std::string for the core (no encoding guesswork). |
| `static bool LoadFileToString(FString& Result, const TCHAR* Filename, EHashOptions VerifyFlags = EHashOptions::None, uint32 ReadFlags = 0)` | KNOWN |  | Decodes BOM-less files as UTF-8 in UE5 (KNOWN behaviour of BufferToString), but prefer LoadFileToArray. |
| `static bool SaveStringToFile(FStringView String, const TCHAR* Filename, EEncodingOptions EncodingOptions = EEncodingOptions::AutoDetect, IFileManager* FileManager = &IFileManager::Get(), uint32 WriteFlags = 0)` | KNOWN |  | Pass FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM. First parameter was const FString& before 5.x; FString converts to FStringView implicitly. |
| `static bool SaveArrayToFile(TArrayView<const uint8> Array, const TCHAR* Filename, IFileManager* FileManager = &IFileManager::Get(), uint32 WriteFlags = 0)` | KNOWN |  | Byte-exact write of core-produced UTF-8 (save text). |
| `FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM` | KNOWN |  |  |

### `ECopyResult` (new)

kind **enum** · module `Core` · include `HAL/FileManager.h` · class KNOWN · side cpp

> Plain (unscoped) enum. The report quotes only the enumerator 'COPY_OK = 0x00' (HAL/FileManager.h:37); the enum's name is KNOWN, not quoted. Compare IFileManager::Copy's uint32 result with COPY_OK. [real build 2026-11-27, round 2]

| member | conf | python | note |
|---|---|---|---|
| `COPY_OK` | VERIFIED |  | COPY_OK = 0x00 - Runtime/Core/Public/HAL/FileManager.h:37 (5.8.4); compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27. [real build 2026-11-27, round 2] |

### `EFileRead` (new)

kind **enum** · module `Core` · include `HAL/FileManager.h` · class VERIFIED · side cpp

> Plain enum of read flags; only FILEREAD_None (the default argument of IFileManager::Copy, HAL/FileManager.h:110) is recorded. [real build 2026-11-27, round 2]

| member | conf | python | note |
|---|---|---|---|
| `FILEREAD_None` | VERIFIED |  | Default argument in the real IFileManager::Copy declaration (HAL/FileManager.h:110, 5.8.4). [real build 2026-11-27, round 2] |

### `EFileWrite` (new)

kind **enum** · module `Core` · include `HAL/FileManager.h` · class VERIFIED · side cpp

> Plain enum of write flags; only FILEWRITE_None (the default argument of IFileManager::Copy, HAL/FileManager.h:110) is recorded. [real build 2026-11-27, round 2]

| member | conf | python | note |
|---|---|---|---|
| `FILEWRITE_None` | VERIFIED |  | Default argument in the real IFileManager::Copy declaration (HAL/FileManager.h:110, 5.8.4). [real build 2026-11-27, round 2] |

### `IFileManager`

kind **class** · module `Core` · include `HAL/FileManager.h` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `static IFileManager& Get()` | KNOWN |  |  |
| `bool FileExists(const TCHAR* Filename)` | KNOWN |  |  |
| `bool DirectoryExists(const TCHAR* InDirectory)` | KNOWN |  |  |
| `bool MakeDirectory(const TCHAR* Path, bool Tree = false)` | KNOWN |  | Tree=true creates parents. |
| `virtual uint32 Copy(const TCHAR* Dest, const TCHAR* Src, bool Replace=1, bool EvenIfReadOnly=0, bool Attributes=0, FCopyProgress* Progress = nullptr, EFileRead ReadFlags=FILEREAD_None, EFileWrite WriteFlags=FILEWRITE_None) = 0` | VERIFIED |  | Real declaration (pure virtual) - Runtime/Core/Public/HAL/FileManager.h:110 (5.8.4); compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27 (REPORT.md section 13 (auto-capture code, commit 24c4f5a, built first try with 0 warnings)). Returns COPY_OK (0) on success. Call as IFileManager::Get().Copy(*Dest, *Src). [real build 2026-11-27, round 2] |
| `bool Move(const TCHAR* Dest, const TCHAR* Src, bool Replace, bool EvenIfReadOnly)` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnUserSettings.cpp:65 - IFileManager::Get().Move(*Path, *TempPath, true, true): the destination first, then the source (the settings file is written to a .tmp and moved over the old one), two bools, the result returned as a bool. No PC report quotes the engine declaration, so only this call form is declared: exactly four arguments. Not verified: the further parameters and their defaults (believed, from memory: Attributes and bDoNotRetryOrError, with Replace and EvenIfReadOnly also defaulted, the function pure virtual): not declared. [real build 2026-12-01, v1.0 sprint] |

### `IPlatformFile`

kind **class** · module `Core` · include `HAL/PlatformFileManager.h` · class KNOWN · side cpp

> Get via FPlatformFileManager::Get().GetPlatformFile(). Only needed if IFileManager is not enough.

| member | conf | python | note |
|---|---|---|---|
| `static FPlatformFileManager& FPlatformFileManager::Get()` | KNOWN |  |  |
| `IPlatformFile& GetPlatformFile()` | KNOWN |  | Member of FPlatformFileManager. |
| `bool CreateDirectoryTree(const TCHAR* Directory)` | KNOWN |  |  |
| `bool FileExists(const TCHAR* Filename)` | KNOWN |  |  |

### `FCommandLine`

kind **class** · module `Core` · include `Misc/CommandLine.h` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `static const TCHAR* Get()` | KNOWN |  |  |

### `FPlatformTime` (new)

kind **struct** · module `Core` · include `HAL/PlatformTime.h` · class KNOWN · side cpp

> Platform typedef in the engine (FWindowsPlatformTime on Windows); modelled as a struct. Header HAL/PlatformTime.h compiled in SunturnSkelTest.cpp (PC round 7). [real build 2026-11-27, round 7]

| member | conf | python | note |
|---|---|---|---|
| `static double Seconds()` | KNOWN |  | Used to time the pose update (REPORT Round 7 B2: 'measured with FPlatformTime::Seconds'); compiled with UE 5.8.4 on 2026-11-27 in SunturnSkelTest.cpp (PC round 7), but the report quotes no declaration or line: KNOWN until a line is quoted. [real build 2026-11-27, round 7] |

### `CoreMiscDefines` (new)

kind **namespace** · module `Core` · include `Misc/CoreMiscDefines.h` · class KNOWN · side cpp

> Core constants reached through CoreMinimal.h (handwritten in the stubs: _stub/base.h). [added by gate catch-up round 7]

| member | conf | python | note |
|---|---|---|---|
| `INDEX_NONE` | KNOWN |  | enum { INDEX_NONE = -1 }; compared with FReferenceSkeleton::FindBoneIndex in SunturnSkelTest.cpp; compiled with UE 5.8.4 on 2026-11-27 in SunturnSkelTest.cpp (PC round 7), but the report quotes no declaration or line: KNOWN until a line is quoted. [real build 2026-11-27, round 7] |

### `BuildMacros` (new)

kind **namespace** · module `Core` · include `Misc/Build.h` · class KNOWN · side cpp

> Build-configuration macros. UnrealBuildTool defines them for every translation unit (from memory: the target's configuration on the compiler's command line, Misc/Build.h gives 0 to the others), so no include is needed. Handwritten in the stubs (_stub/base.h, reached through every engine header; the generated wrapper Misc/Build.h). [real build 2026-12-01, v1.0 sprint]

| member | conf | python | note |
|---|---|---|---|
| `UE_BUILD_SHIPPING` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint in both configurations (the editor build, where it is 0, and the Shipping package, where it is 1; 2026-12-01), commit a7e4c95, Shell/SunturnPlayerController.cpp:549 and Shell/SunturnDirector.cpp:158 and Shell/SunturnProbeDemo.cpp:1518 - #if !UE_BUILD_SHIPPING around the debug keys F1 / F2 / F5 / F9 (B-002) and the non-shipping still switches (the owner's rule for the sprint: test switches only inside #if !UE_BUILD_SHIPPING). The stubs define it as 0 unless the command line defines it: the mock compile checks the non-shipping branch, the Shipping branch is compiled only by the real Shipping build. Not verified: the other configuration macros (UE_BUILD_DEVELOPMENT, UE_BUILD_TEST, UE_BUILD_DEBUG, WITH_EDITOR): not declared, an #if on them fails here (-Wundef). [real build 2026-12-01, v1.0 sprint] |

### `FParse`

kind **class** · module `Core` · include `Misc/Parse.h` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `static bool Param(const TCHAR* Stream, const TCHAR* Param)` | VERIFIED |  | Real declaration: static CORE_API bool Param(const TCHAR* Stream, const TCHAR* Param); - Runtime/Core/Public/Misc/Parse.h:127 (5.8.4); compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27 (REPORT.md section 13 (auto-capture code, commit 24c4f5a, built first try with 0 warnings)). Param WITHOUT the dash: FParse::Param(FCommandLine::Get(), TEXT("SunturnSafe")). [real build 2026-11-27, round 2] |
| `static bool Value(const TCHAR* Stream, const TCHAR* Match, FString& Value, bool bShouldStopOnSeparator = true, const TCHAR** OptStreamGotTo = nullptr)` | VERIFIED |  | Real declaration: static CORE_API bool Value(const TCHAR* Stream, const TCHAR* Match, FString& Value, bool bShouldStopOnSeparator = true, const TCHAR** OptStreamGotTo = nullptr); - Runtime/Core/Public/Misc/Parse.h:71 (5.8.4); compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27 (REPORT.md section 13 (auto-capture code, commit 24c4f5a, built first try with 0 warnings)). Match INCLUDES "=": TEXT("SunturnChapter="). Read numbers as FString and parse with the core (locale-proof). [real build 2026-11-27, round 2] Round 9: BY DEFAULT THE VALUE ENDS AT A COMMA (observed: -SunturnKf1Rayleigh=0.373,0.493,1.0 arrived as 0.373); pass bShouldStopOnSeparator = false for lists. That four-argument call compiled by MSVC against UE 5.8.4 in PC round 9, commit e4f322c, Shell/SunturnDirector.cpp:573 (line 592 of the file since round 11). [real build 2026-11-27, round 9] |

### `FChar` (new)

kind **struct** · module `Core` · include `Misc/Char.h` · class VERIFIED · side cpp

> FChar = TChar<TCHAR>; reached through CoreMinimal.h (SunturnDirector.cpp uses it without including Misc/Char.h and compiled). Character classes are ASCII/Unicode tests, not locale-dependent. [real build 2026-11-27, round 2]

| member | conf | python | note |
|---|---|---|---|
| `static bool IsAlnum(CharType Char)` | VERIFIED |  | Member of template <typename CharType> struct TChar - Runtime/Core/Public/Misc/Char.h:219 (5.8.4); compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27 (REPORT.md section 13 (auto-capture code, commit 24c4f5a, built first try with 0 warnings)). [real build 2026-11-27, round 2] |

### `FDateTime`

kind **struct** · module `Core` · include `Misc/DateTime.h` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `static FDateTime Now()` | KNOWN |  |  |
| `static FDateTime UtcNow()` | KNOWN |  |  |
| `FString ToString() const` | KNOWN |  | Format yyyy.mm.dd-hh.mm.ss |
| `FString ToIso8601() const` | KNOWN |  |  |

### `Logging`

kind **namespace** · module `Core` · include `Logging/LogMacros.h` · class KNOWN · side cpp

> Declare once in a shell header, define once in one .cpp.

| member | conf | python | note |
|---|---|---|---|
| `DECLARE_LOG_CATEGORY_EXTERN(LogSunturn, Log, All);` | KNOWN |  | In a header (no SUNTURN_API needed inside one module). |
| `DEFINE_LOG_CATEGORY(LogSunturn);` | KNOWN |  | In exactly one .cpp. |
| `UE_LOG(LogSunturn, Warning, TEXT("fmt %s %d"), *Str, Int32Value);` | KNOWN |  | Verbosities: Fatal (crashes!), Error, Warning, Display, Log, Verbose, VeryVerbose. Format must be a TEXT() literal. |

### `FMath`

kind **struct** · module `Core` · include `Math/UnrealMathUtility.h` · class KNOWN · side cpp

> Included by CoreMinimal.h.

| member | conf | python | note |
|---|---|---|---|
| `static T Clamp(const T X, const T Min, const T Max)` | KNOWN |  | Template: both bounds must have the same type as X (Clamp(x, 0.f, 1.f) for float). |
| `static T Lerp(const T& A, const T& B, const U& Alpha)` | KNOWN |  |  |
| `static T Min(const T A, const T B)` | KNOWN |  |  |
| `static T Max(const T A, const T B)` | KNOWN |  |  |
| `static float Max3(float A, float B, float C)` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in PC round 9, commit e4f322c, Shell/SunturnProbeKf1.cpp:50 - FMath::Max3(C.R, C.G, C.B) with three float arguments, the result stored in a float (0 errors / 0 warnings; round 10 rebuilt the whole module at that commit, again 0 / 0). The PC report quotes no engine declaration or line for it, so only this call form is declared: the stubs accept exactly three float arguments (no implicit conversion, no mixed types). Not verified: the engine's own declaration (believed, from memory, to be a template on one type T like Max), any other argument type, the parameter names. [real build 2026-11-27, round 9] |
| `static T Abs(const T A)` | KNOWN |  |  |
| `static float Sin(float Value)` | KNOWN |  |  |
| `static float Cos(float Value)` | KNOWN |  |  |
| `static float Tan(float Value)` | KNOWN |  |  |
| `static float Atan(float Value)` | KNOWN |  |  |
| `static float Sqrt(float Value)` | KNOWN |  |  |
| `static float Fmod(float X, float Y)` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in PC round 11, commit 19dccc9, Shell/SunturnSkelTest.cpp:535 - FMath::Fmod(TimeSeconds, Period) with two float arguments, the result stored in a float (0 errors / 0 warnings). The PC report quotes no engine declaration or line for it, so only this call form is declared: the stubs accept exactly two float arguments (no implicit conversion). Not verified: a double overload, mixed argument types, the parameter names, the result's sign for negative arguments (the shell passes non-negative values only). [real build 2026-11-27, round 11] |
| `static T DegreesToRadians(T const& DegVal)` | KNOWN |  |  |
| `static T RadiansToDegrees(T const& RadVal)` | KNOWN |  |  |
| `static bool IsNaN(float A)` | KNOWN |  |  |
| `static bool IsFinite(float A)` | KNOWN |  |  |
| `UE_PI` | KNOWN |  | UE5 name. Plain PI still exists but is slated for deprecation; the core never uses either. |
| `static int32 RoundToInt(float F)` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnUserSettings.cpp:42 and :47 and Shell/SunturnProbeDemo.cpp:476 and :3226 and Shell/SunturnProbeFinale.cpp:181 - FMath::RoundToInt(X) with one float argument (a float variable, a float product, SunturnFiles::GetNumber's float), the result stored in an int32 or passed to FMath::Clamp(..., 0, 255). That build shows the call form, not the return type: the engine's Clamp is not the stubs' one-type template (Epic's API reference also lists static int64 Clamp(const int64 X, const int32 Min, const int32 Max) in Math/UnrealMathUtility.h), and the module's /wd4244 would hide an int64 stored in an int32. The return type is from Epic's API reference: FGenericPlatformMath::RoundToInt (GenericPlatform/GenericPlatformMath.h, a base of FMath through FPlatformMath) lists static int32 RoundToInt(float F) and static int64 RoundToInt(double F) (read through a web search index on 2026-12-01: the C++ pages themselves are script-rendered). Only the float form is declared: exactly one float argument (no implicit conversion). KNOWN from the same reference and not declared: RoundToInt(double) -> int64 (no build has called it, so a double argument fails here). Not verified: RoundToInt32 / RoundToInt64. [real build 2026-12-01, v1.0 sprint] |
| `static float FInterpTo(float Current, float Target, float DeltaTime, float InterpSpeed)` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:827 and :850 and Shell/SunturnProbeDemo.cpp:2184 and :4801 and Shell/SunturnProbeNpcs.cpp:265 - FMath::FInterpTo(Current, Target, Dt, Speed) with four float arguments (float members, a float conditional, the frame's float delta time, float literals), the result stored back in the float. No PC report quotes the engine declaration, so only this call form is declared: exactly four float arguments. Not verified: the engine's own declaration (believed, from memory, to be a template since UE 5.0 whose result type follows its argument types), double or mixed arguments, the behaviour for InterpSpeed <= 0 (believed: returns Target). [real build 2026-12-01, v1.0 sprint] |
| `static float FInterpConstantTo(float Current, float Target, float DeltaTime, float InterpSpeed)` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:667 - FMath::FInterpConstantTo(AP.StrikeWeight, TargetStrikeWeight, Dt, WeightRate) with four float arguments, the result stored back in the float. No PC report quotes the engine declaration, so only this call form is declared: exactly four float arguments. Not verified: the engine's own declaration (believed, from memory, to be a template like FInterpTo), double or mixed arguments. [real build 2026-12-01, v1.0 sprint] |
| `static FVector VInterpTo(const FVector& Current, const FVector& Target, float DeltaTime, float InterpSpeed)` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:1087 - FMath::VInterpTo(SmoothedStaffZ, TargetZ, Dt, InterpRate) with two FVector and two float arguments, the result used as an FVector (.GetSafeNormal()). No PC report quotes the engine declaration, so only this call form is declared (the float delta time and speed: a double argument fails here as a narrowing). Not verified: the parameters' exact types (float, from memory), the behaviour for InterpSpeed <= 0. [real build 2026-12-01, v1.0 sprint] |
| `static bool IsNearlyEqual(float A, float B)` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnAudio.cpp:119 - FMath::IsNearlyEqual(InMaster, MasterBus) (three times) with two float arguments, the results used as a condition. No PC report quotes the engine declaration, so only this call form is declared: exactly two float arguments. Not verified: the tolerance parameter and its default (believed, from memory, UE_SMALL_NUMBER: not declared, a third argument fails here), a double overload, mixed types. [real build 2026-12-01, v1.0 sprint] |
| `static double Fmod(double X, double Y)` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:513 - FMath::Fmod(SampleT, Len) with two double arguments (a clip time and its length), the result stored in a double; the second form beside Fmod(float, float) of round 11. No PC report quotes the engine declaration, so only this call form is declared: exactly two double arguments (each of the two forms takes exactly its own type, so a mix such as float with double or int still fails). Not verified: mixed argument types (the engine is believed, from memory, to resolve them), the sign for negative arguments (the shell adds Len to a negative remainder itself). [real build 2026-12-01, v1.0 sprint] |
| `PI` | KNOWN |  | Compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnProbeSeams.cpp:290 and Shell/SunturnProbeFinale.cpp:321 and Shell/SunturnProbeNpcs.cpp:279 - std::sin(Phase * PI), std::sin(E * PI) and FMath::Sin(NpcBreathPhase * 2.0f * PI / 4.2f) with float operands, the results stored in floats. KNOWN, not VERIFIED: the build proves that PI exists on 5.8.4, not its type (MSVC's /wd4244 would hide a double); from memory Math/UnrealMathUtility.h keeps PI as the old name of UE_PI, a float literal (3.1415926535897932f), slated for deprecation. The stubs declare it as that float literal (UE_PI in the stubs is a double literal, the stricter model for the name new code should use). Whether the build warned about it was not recorded. [real build 2026-12-01, v1.0 sprint] |

### `TArray`

kind **class** · module `Core` · include `Containers/Array.h` · class KNOWN · side cpp

> An element type of internal linkage works: compiled by MSVC against UE 5.8.4 in PC round 11, commit 19dccc9, Shell/SunturnSkelTest.cpp:96 - TArray<FShot> Shots; with FShot declared in an unnamed namespace, default-constructed at namespace scope, then Add, Reset, Num and operator[] on it (the same file, lines 296, 303, 413, 497, 503; 0 errors / 0 warnings). The engine defines TArray's members in its header; a declaration-only stub cannot be used that way (clang: 'used but not defined in this translation unit, and cannot be defined in any other translation unit because its type does not have linkage'), so the stubs define every TArray member with a trivial body. The declarations are unchanged; TMap and TSet stay declarations only (no real build has used them with such a type). [real build 2026-11-27, round 11]

| member | conf | python | note |
|---|---|---|---|
| `int32 Num() const` | KNOWN |  |  |
| `SizeType Add(const ElementType& Item)` | KNOWN |  |  |
| `SizeType AddUnique(const ElementType& Item)` | KNOWN |  | Call form compiled by MSVC against UE 5.8.4 in PC round 9, commit e4f322c, Shell/SunturnProbeKf1.cpp:332 - Ids.AddUnique(P.AssetId) on a TArray<FString> with a const FString, the result discarded (0 errors / 0 warnings; round 10 rebuilt the whole module at that commit, again 0 / 0). KNOWN, not VERIFIED, only because of the return type: the shell discards the result, so SizeType (the element's index, as Add) is from memory. The PC report quotes no engine declaration or line. Not verified either: an rvalue overload (not declared), the parameter name. [real build 2026-11-27, round 9] |
| `SizeType Emplace(ArgsType&&... Args)` | KNOWN |  |  |
| `void Reserve(SizeType Number)` | KNOWN |  |  |
| `void Reset(SizeType NewSize = 0)` | KNOWN |  | Keeps allocation. |
| `void Empty(SizeType Slack = 0)` | KNOWN |  |  |
| `void SetNum(SizeType NewNum, EAllowShrinking AllowShrinking = EAllowShrinking::Yes)` | KNOWN |  | 5.4+ signature; older took bool bAllowShrinking. Call SetNum(N) with one argument only. |
| `void Init(const ElementType& Element, SizeType Number)` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in PC round 11, commit 19dccc9, Shell/SunturnSkelTest.cpp:197 and :198 - Dump.DumpOf.Init(INDEX_NONE, N) on a TArray<int32> with an int32 value and an int32 count, the result discarded (0 errors / 0 warnings). The PC report quotes no engine declaration or line for it, so only this call form is declared. The round-11 run then indexes all Number elements without a fault (the array holds Number copies of Element). Not verified: the parameter names. [real build 2026-11-27, round 11] |
| `bool IsValidIndex(SizeType Index) const` | KNOWN |  |  |
| `ElementType& operator[](SizeType Index)` | KNOWN |  |  |
| `ElementType* GetData()` | KNOWN |  |  |
| `TArray(std::initializer_list<ElementType> InitList)` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in PC round 11, commit 19dccc9, Shell/SunturnDirector.cpp:397 - TArray<FString>{ CaptureName }, a braced list with one FString, passed where a const TArray<FString>& is expected (0 errors / 0 warnings). Declared as the std::initializer_list constructor this syntax needs (the PC report quotes no engine declaration or line). Not verified: lists of another length (the constructor's shape admits them), assignment from a braced list (not declared), the parameter name. [real build 2026-11-27, round 11] |

### `TMap`

kind **class** · module `Core` · include `Containers/Map.h` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `ValueType& Add(const KeyType& InKey, const ValueType& InValue)` | KNOWN |  |  |
| `ValueType* Find(const KeyType& Key)` | KNOWN |  | Returns nullptr if missing. |
| `bool Contains(const KeyType& Key) const` | KNOWN |  |  |
| `int32 Remove(const KeyType& InKey)` | KNOWN |  |  |
| `int32 Num() const` | KNOWN |  |  |
| `void Empty(int32 ExpectedNumElements = 0)` | KNOWN |  |  |

### `TSet`

kind **class** · module `Core` · include `Containers/Set.h` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `FSetElementId Add(const ElementType& InElement)` | KNOWN |  |  |
| `bool Contains(const KeyType& Key) const` | KNOWN |  |  |

### `TObjectPtr`

kind **class** · module `CoreUObject` · include `UObject/ObjectPtr.h` · class KNOWN · side cpp

> Use TObjectPtr<UType> for every UPROPERTY object member (UE5 style). Converts implicitly to UType*.

| member | conf | python | note |
|---|---|---|---|
| `T* Get() const` | KNOWN |  |  |

### `TWeakObjectPtr`

kind **struct** · module `CoreUObject` · include `UObject/WeakObjectPtrTemplates.h` · class KNOWN · side cpp

> Compiled by MSVC against UE 5.8.4 in PC round 11, commit 19dccc9, Shell/SunturnSkelTest.cpp:110 - TWeakObjectPtr<UPointLightComponent> FillLight; in a file that does not include UObject/WeakObjectPtrTemplates.h: on 5.8.4 the template is reachable through the engine headers the file does include (which one is not established). The stubs keep the stricter model (only this header provides it), as for Cast and TObjectPtr: a shell file that uses TWeakObjectPtr includes UObject/WeakObjectPtrTemplates.h itself, like SunturnDirector.h and SunturnPlayerController.h. [real build 2026-11-27, round 11] The v1.0 sprint did it again: compiled by MSVC against UE 5.8.4 (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:318 - TWeakObjectPtr<UAnimSequence> Clips[...] without the header; the safety net repair of 2026-12-01 added the include to SunturnBody.cpp (a shell finding, the stubs unchanged). [real build 2026-12-01, v1.0 sprint]

| member | conf | python | note |
|---|---|---|---|
| `T* Get() const` | KNOWN |  |  |
| `bool IsValid() const` | KNOWN |  |  |

### `FVector`

kind **struct** · module `Core` · include `Math/Vector.h` · python `unreal.Vector` · class VERIFIED · side cpp

> UE5: FVector = UE::Math::TVector<double>. Components are double. FVector3f is the float variant.

| member | conf | python | note |
|---|---|---|---|
| `double X` | VERIFIED | `x` |  |
| `double Y` | VERIFIED | `y` |  |
| `double Z` | VERIFIED | `z` |  |
| `FVector(double InX, double InY, double InZ)` | KNOWN |  |  |
| `explicit FVector(double InF)` | KNOWN |  | All three components = InF (uniform scale). compiled with UE 5.8.4 on 2026-11-27 in SunturnSkelTest.cpp (PC round 7), but the report quotes no declaration or line: KNOWN until a line is quoted. [real build 2026-11-27, round 7] |
| `static const FVector ZeroVector` | KNOWN |  |  |
| `static const FVector OneVector` | KNOWN |  |  |
| `static const FVector YAxisVector` | KNOWN |  | (0, 1, 0). compiled with UE 5.8.4 on 2026-11-27 in SunturnSkelTest.cpp (PC round 7), but the report quotes no declaration or line: KNOWN until a line is quoted. [real build 2026-11-27, round 7] |
| `static const FVector ZAxisVector` | KNOWN |  | (0, 0, 1). compiled with UE 5.8.4 on 2026-11-27 in SunturnSkelTest.cpp (PC round 7), but the report quotes no declaration or line: KNOWN until a line is quoted. [real build 2026-11-27, round 7] |
| `FRotator Rotation() const` | KNOWN |  | Rotator whose +X points along this vector (roll 0). Use for camera look-at and light direction. |
| `FVector GetSafeNormal(double Tolerance = UE_SMALL_NUMBER) const` | KNOWN |  |  |
| `FString ToString() const` | KNOWN |  | For logging: *V.ToString(). |
| `double Size() const` | KNOWN |  |  |
| `FVector()` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:205 and :1115 - FVector Axis; and FVector CompLoc; (default-constructed locals: the first is filled by FQuat::ToAxisAndAngle's out-parameter, the second by both branches of an if before it is read). No PC report quotes the engine declaration, so only this call form is declared: the default constructor; the components count as uninitialised (from memory the engine's default constructor does not initialise them). Not verified: any initial value: assign before reading. [real build 2026-12-01, v1.0 sprint] |
| `bool IsNearlyZero() const` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:199 and :202 and :1020 - IsNearlyZero() with no argument on a const FVector pointer, a const FVector and an FVector, the result used as a condition. No PC report quotes the engine declaration, so only this call form is declared: no argument. Not verified: the tolerance parameter and its default (the Python wrapper Vector.is_nearly_zero shows tolerance=0.0001; the C++ default is believed, from memory, to be UE_KINDA_SMALL_NUMBER): not declared, an argument fails here. [real build 2026-12-01, v1.0 sprint] |
| `static FVector CrossProduct(const FVector& A, const FVector& B)` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:227 and :233 and :277 - FVector::CrossProduct(FingerDir, KnuckleAxis) with two FVector, the result used as an FVector (.GetSafeNormal()); the Python wrapper Vector.cross documents the same product. No PC report quotes the engine declaration, so only this call form is declared. Not verified: the operator form A ^ B (not declared). [real build 2026-12-01, v1.0 sprint] |
| `static double DotProduct(const FVector& A, const FVector& B)` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:1149 - FVector::DotProduct(StaffZ, DesiredZ) with two FVector, the result compared with 0.0. No PC report quotes the engine declaration, so only this call form is declared. Not verified: the return type double is from memory (FVector is TVector<double>; the Python wrapper Vector.dot returns double); the operator form A \| B (not declared). [real build 2026-12-01, v1.0 sprint] |
| `static const FVector XAxisVector` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:1158 - FVector::XAxisVector, (1, 0, 0), as one arm of a conditional with FVector::YAxisVector. No PC report quotes the engine declaration, so only this call form is declared. Not verified: nothing beyond the value. [real build 2026-12-01, v1.0 sprint] |
| `FVector operator*(double Scale, const FVector& V)` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:235 - 0.5 * (PIdx1 + PPnk1): a double on the left of an FVector, the result stored in a const FVector. No PC report quotes the engine declaration, so only this call form is declared: a double scale only (stub_detail::exactly<double>). Not verified: other scalar types on the left (the engine's is believed, from memory, to be a template over any arithmetic type). [real build 2026-12-01, v1.0 sprint] |

### `FVector2D`

kind **struct** · module `Core` · include `Math/Vector2D.h` · python `unreal.Vector2D` · class VERIFIED · side cpp

> UE5: double components. FVector2f = float. Canvas items take FVector2D.

| member | conf | python | note |
|---|---|---|---|
| `double X` | VERIFIED | `x` |  |
| `double Y` | VERIFIED | `y` |  |
| `FVector2D(double InX, double InY)` | KNOWN |  |  |
| `static const FVector2D UnitVector` | KNOWN |  | (1,1) |

### `FRotator`

kind **struct** · module `Core` · include `Math/Rotator.h` · python `unreal.Rotator` · class VERIFIED · side cpp

> Constructor order is (Pitch, Yaw, Roll) - NOT X,Y,Z. Degrees.

| member | conf | python | note |
|---|---|---|---|
| `double Pitch` | VERIFIED | `pitch` |  |
| `double Yaw` | VERIFIED | `yaw` |  |
| `double Roll` | VERIFIED | `roll` |  |
| `FRotator(double InPitch, double InYaw, double InRoll)` | KNOWN |  |  |
| `FQuat Quaternion() const` | KNOWN |  |  |
| `FString ToString() const` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in PC round 11, commit 19dccc9, Shell/SunturnSkelTest.cpp:220 and :231 - T.GetRotation().Rotator().ToString() on a temporary FRotator, the result dereferenced for a %s (0 errors / 0 warnings). The PC report quotes no engine declaration or line. For logging only. Not verified: the text's format, the const qualifier (called on a temporary only). [real build 2026-11-27, round 11] |

### `FQuat`

kind **struct** · module `Core` · include `Math/Quat.h` · python `unreal.Quat` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `double X` | VERIFIED | `x` |  |
| `double Y` | VERIFIED | `y` |  |
| `double Z` | VERIFIED | `z` |  |
| `double W` | VERIFIED | `w` |  |
| `FQuat(double InX, double InY, double InZ, double InW)` | KNOWN |  |  |
| `static const FQuat Identity` | KNOWN |  |  |
| `void Normalize(double Tolerance = UE_SMALL_NUMBER)` | KNOWN |  |  |
| `FRotator Rotator() const` | KNOWN |  |  |
| `FQuat(FVector Axis, double AngleRad)` | KNOWN |  | Axis-angle constructor (axis must be unit length, angle in radians). compiled with UE 5.8.4 on 2026-11-27 in SunturnSkelTest.cpp (PC round 7), but the report quotes no declaration or line: KNOWN until a line is quoted. [real build 2026-11-27, round 7] |
| `FQuat operator*(const FQuat& Q) const` | KNOWN |  | Composition: A * B applies B first, then A. compiled with UE 5.8.4 on 2026-11-27 in SunturnSkelTest.cpp (PC round 7), but the report quotes no declaration or line: KNOWN until a line is quoted. [real build 2026-11-27, round 7] |
| `FQuat GetNormalized() const` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in PC round 11, commit 19dccc9, Shell/SunturnSkelTest.cpp:143 and :254 - FQuat(X, Y, Z, W).GetNormalized() on a temporary, no argument, the result stored in an FQuat (0 errors / 0 warnings). The PC report quotes no engine declaration or line for it, so only this call form is declared: no argument. Not verified: a tolerance parameter (not declared), the const qualifier (called on a temporary only), the result for a zero quaternion. [real build 2026-11-27, round 11] |
| `FVector RotateVector(FVector V) const` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in PC round 11, commit 19dccc9, Shell/SunturnSkelTest.cpp:263 - Dump.CoreRot[P].RotateVector(T) with one FVector, the result added to an FVector (0 errors / 0 warnings). The PC report quotes no engine declaration or line for it, so only this call form is declared. Seen in the round-11 run: the chain pos_b = pos_p + q_p.RotateVector(t_b) puts every bone of the skinned mesh where the Blender strips have it (motion1/REPORT.md). Not verified: how the parameter is passed and its name, the const qualifier (called on a non-const element). [real build 2026-11-27, round 11] |
| `static FQuat FindBetweenNormals(const FVector& Normal1, const FVector& Normal2)` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:204 - FQuat::FindBetweenNormals(CurKnuckle, *TargetStaffZComp) with two unit FVector, the result stored in an FQuat. No PC report quotes the engine declaration, so only this call form is declared. Not verified: the result for opposite normals; FindBetweenVectors (not declared). [real build 2026-12-01, v1.0 sprint] |
| `void ToAxisAndAngle(FVector& Axis, float& Angle) const` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:207 - AlignQ.ToAxisAndAngle(Axis, AngleRad) with an FVector and a float out-parameter (radians). No PC report quotes the engine declaration, so only this call form is declared: the float angle. Not verified: a double& overload (believed, from memory, to exist since UE 5.0: not declared), the axis returned for a zero rotation. [real build 2026-12-01, v1.0 sprint] |
| `static FQuat FastLerp(const FQuat& A, const FQuat& B, const double Alpha)` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:310 - FQuat::FastLerp(QA, QB, T) with two const FQuat and a const double, the result normalised by the caller (.GetNormalized()): FastLerp itself is believed, from memory, not to normalise. No PC report quotes the engine declaration, so only this call form is declared. Not verified: whether the result is normalised, the handling of opposite hemispheres. [real build 2026-12-01, v1.0 sprint] |
| `FQuat Inverse() const` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:1095 - ActiveYaw.Inverse().RotateVector(StaffZ) on an FQuat, the result used as an FQuat. No PC report quotes the engine declaration, so only this call form is declared. Not verified: the result for a quaternion that is not normalised. [real build 2026-12-01, v1.0 sprint] |

### `FTransform`

kind **struct** · module `Core` · include `Math/TransformNonVectorized.h` · python `unreal.Transform` · class VERIFIED · side cpp

> Include via CoreMinimal.h (header name differs per SIMD config; do not include it directly).

| member | conf | python | note |
|---|---|---|---|
| `FQuat Rotation` | VERIFIED | `rotation` | Private-ish in C++: use GetRotation()/SetRotation(). |
| `FVector Translation` | VERIFIED | `translation` | Use GetLocation()/SetLocation(). |
| `FVector Scale3D` | VERIFIED | `scale3d` | Use GetScale3D()/SetScale3D(). |
| `FTransform(const FQuat& InRotation, const FVector& InTranslation, const FVector& InScale3D = FVector::OneVector)` | KNOWN |  |  |
| `FTransform(const FRotator& InRotation, const FVector& InTranslation, const FVector& InScale3D = FVector::OneVector)` | KNOWN |  |  |
| `static const FTransform Identity` | KNOWN |  |  |
| `FVector GetLocation() const` | KNOWN |  |  |
| `FQuat GetRotation() const` | KNOWN |  |  |
| `void SetRotation(const FQuat& NewRotation)` | KNOWN |  | compiled with UE 5.8.4 on 2026-11-27 in SunturnSkelTest.cpp (PC round 7), but the report quotes no declaration or line: KNOWN until a line is quoted. [real build 2026-11-27, round 7] |
| `FTransform operator*(const FTransform& Other) const` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in PC round 11, commit 19dccc9, Shell/SunturnSkelTest.cpp:194 - RefPose[Index] * Dump.RefComp[Parent], a const FTransform times an FTransform, the result stored in an FTransform (0 errors / 0 warnings). The PC report quotes no engine declaration or line for it, so only this call form is declared. Order, as the round-11 report states and its run shows: component = Local * ParentComp (the left side is applied first); it carries the scale-100 armature bone correctly (motion1/REPORT.md section 6). Not verified: the parameter name. Products with an FQuat or a scalar are not declared. [real build 2026-11-27, round 11] |
| `FVector GetScale3D() const` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in PC round 11, commit 19dccc9, Shell/SunturnSkelTest.cpp:220 and :276 - T.GetScale3D() on a const FTransform, the result used as an FVector (0 errors / 0 warnings). The PC report quotes no engine declaration or line. [real build 2026-11-27, round 11] |
| `FTransform GetRelativeTransform(const FTransform& Other) const` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in PC round 11, commit 19dccc9, Shell/SunturnSkelTest.cpp:282 - Dump.Comp[M].GetRelativeTransform(Dump.Comp[Parent]) with one FTransform, the result stored in an FTransform (0 errors / 0 warnings). The PC report quotes no engine declaration or line for it, so only this call form is declared. Meaning, as the round-11 report states and its run shows: local = Comp.GetRelativeTransform(ParentComp), the inverse of component = Local * ParentComp, also across the scale-100 armature bone (motion1/REPORT.md section 6). Not verified: the parameter name, the const qualifier (called on a non-const element). [real build 2026-11-27, round 11] |
| `void SetLocation(const FVector& Origin)` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:116 and :257 and :284 - Comp[B].SetLocation(Pivot + DeltaQ.RotateVector(Rel)) on an FTransform element with one FVector, nothing returned. No PC report quotes the engine declaration, so only this call form is declared. Not verified: the parameter name. [real build 2026-12-01, v1.0 sprint] |
| `void NormalizeRotation()` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:535 - Atom.NormalizeRotation() on a sampled bone transform, no argument. No PC report quotes the engine declaration, so only this call form is declared. Not verified: nothing beyond the name. [real build 2026-12-01, v1.0 sprint] |

### `FLinearColor`

kind **struct** · module `Core` · include `Math/Color.h` · python `unreal.LinearColor` · class VERIFIED · side cpp

> float components, linear space.

| member | conf | python | note |
|---|---|---|---|
| `float R` | VERIFIED | `r` |  |
| `float G` | VERIFIED | `g` |  |
| `float B` | VERIFIED | `b` |  |
| `float A` | VERIFIED | `a` |  |
| `FLinearColor(float InR, float InG, float InB, float InA = 1.0f)` | KNOWN |  |  |
| `FLinearColor()` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in PC round 9, commit e4f322c, Shell/SunturnProbeKf1.cpp:281 - FLinearColor TintColor; a local declared without an initialiser and assigned before it is read (0 errors / 0 warnings; round 10 rebuilt the whole module at that commit, again 0 / 0). The PC report quotes no engine declaration or line. Not verified: the initial value - treat the components as UNINITIALISED and assign before reading (as for FVector2D() and FColor()). [real build 2026-11-27, round 9] |
| `explicit FLinearColor(const FColor& Color)` | KNOWN |  | Converts sRGB -> linear. |
| `FColor ToFColor(const bool bSRGB) const` | KNOWN |  |  |
| `bool Equals(const FLinearColor& ColorB) const` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in PC round 9, commit e4f322c, Shell/SunturnSkyRig.cpp:244 and :250 - Factor.Equals(AppliedSkyLuminanceFactor) on a const FLinearColor with one FLinearColor argument, the result negated in a condition (0 errors / 0 warnings; round 10 rebuilt the whole module at that commit, again 0 / 0). The PC report quotes no engine declaration or line for it, so only this call form is declared: one argument. Not verified: a tolerance parameter and its default (the engine's comparison is believed, from memory, to allow a small tolerance: it is not an exact comparison); the parameter name. [real build 2026-11-27, round 9] |
| `static FLinearColor MakeFromColorTemperature(float Temp)` | KNOWN |  |  |
| `static const FLinearColor White` | KNOWN |  |  |

### `FColor`

kind **struct** · module `Core` · include `Math/Color.h` · python `unreal.Color` · class VERIFIED · side cpp

> uint8 BGRA in memory, constructor takes R,G,B,A. Treated as sRGB by most engine code.

| member | conf | python | note |
|---|---|---|---|
| `uint8 R` | VERIFIED | `r` |  |
| `uint8 G` | VERIFIED | `g` |  |
| `uint8 B` | VERIFIED | `b` |  |
| `uint8 A` | VERIFIED | `a` |  |
| `FColor(uint8 InR, uint8 InG, uint8 InB, uint8 InA = 255)` | KNOWN |  |  |

### `FIntPoint` (new)

kind **struct** · module `Core` · include `Math/IntPoint.h` · python `unreal.IntPoint` · class VERIFIED · side cpp

> UE5: FIntPoint = UE::Math::TIntPoint<int32> (from memory). Python page unreal.IntPoint (5.8 reference, read 2026-12-01): 'Screen coordinates', 'The full C++ class is located here: Engine/Source/Runtime/Core/Public/Math/IntPoint.h', x and y int32. Reached through CoreMinimal.h: SunturnDirector.cpp includes no math header and compiled, compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnDirector.cpp:745 (the window resolution of the settings screen). [real build 2026-12-01, v1.0 sprint]

| member | conf | python | note |
|---|---|---|---|
| `int32 X` | VERIFIED | `x` | Python IntPoint.x (int32). Read for a %d of the settings log line. [real build 2026-12-01, v1.0 sprint] |
| `int32 Y` | VERIFIED | `y` | Python IntPoint.y (int32). Read for a %d of the settings log line. [real build 2026-12-01, v1.0 sprint] |
| `FIntPoint(int32 InX, int32 InY)` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnDirector.cpp:745 - FIntPoint(1600, 900) with two int literals, in a conditional with UGameUserSettings::GetDesktopResolution(); the Python constructor IntPoint(x=0, y=0). No PC report quotes the engine declaration, so only this call form is declared: two int32. Not verified: a default constructor, other constructors. [real build 2026-12-01, v1.0 sprint] |
| `bool operator!=(const FIntPoint& Other) const` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnDirector.cpp:746 - UserSettings->GetScreenResolution() != Resolution, used as a condition (Python IntPoint.__ne__). No PC report quotes the engine declaration, so only this call form is declared. Not verified: operator== (not declared). [real build 2026-12-01, v1.0 sprint] |

### `FMatrix` (new)

kind **struct** · module `Core` · include `Math/Matrix.h` · python `unreal.Matrix` · class VERIFIED · side cpp

> UE5: FMatrix = UE::Math::TMatrix<double> (from memory). Python page unreal.Matrix (5.8 reference, read 2026-12-01): 'A 4x4 matrix', 'The full C++ class is located here: Engine/Source/Runtime/Core/Public/Math/Matrix.h'. Reached through CoreMinimal.h (SunturnBody.cpp includes no math header and compiled). Only the member the shell calls is recorded; no constructor (the shell only takes the result of FRotationMatrix::MakeFromZX). [real build 2026-12-01, v1.0 sprint]

| member | conf | python | note |
|---|---|---|---|
| `FQuat ToQuat() const` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:1159 - FRotationMatrix::MakeFromZX(StaffZ, RefFront).ToQuat() on the returned matrix, the result stored in a const FQuat (the Python wrapper Matrix.to_quat: 'the rotation part will need to be unit length'). No PC report quotes the engine declaration, so only this call form is declared. Not verified: the result for a matrix with scale. [real build 2026-12-01, v1.0 sprint] |

### `FRotationMatrix` (new)

kind **struct** · module `Core` · include `Math/RotationMatrix.h` · base `FMatrix` · class KNOWN · side cpp

> UE5: FRotationMatrix = UE::Math::TRotationMatrix<double>, derived from FMatrix; header Math/RotationMatrix.h reached through CoreMinimal.h - all from memory (not reflected); SunturnBody.cpp includes no math header and compiled. [real build 2026-12-01, v1.0 sprint]

| member | conf | python | note |
|---|---|---|---|
| `static FMatrix MakeFromZX(FVector const& ZAxis, FVector const& XAxis)` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:1159 - FRotationMatrix::MakeFromZX(StaffZ, RefFront) with two FVector, ToQuat() taken from the result: the staff's rotation whose Z is the staff axis and whose X lies toward the camera. No PC report quotes the engine declaration, so only this call form is declared. Not verified: which axis is kept exactly (believed, from memory: Z exactly, X only fixes the plane), the other MakeFrom* builders (not declared). [real build 2026-12-01, v1.0 sprint] |

### `FVector4`

kind **struct** · module `Core` · include `Math/Vector4.h` · python `unreal.Vector4` · class VERIFIED · side cpp

> double in UE5. Used by colour-grading fields (ColorSaturation etc.).

| member | conf | python | note |
|---|---|---|---|
| `FVector4(double InX, double InY, double InZ, double InW)` | KNOWN |  |  |

### `FBoxSphereBounds`

kind **struct** · module `Core` · include `Math/BoxSphereBounds.h` · python `unreal.BoxSphereBounds` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `FVector Origin` | VERIFIED | `origin` |  |
| `FVector BoxExtent` | VERIFIED | `box_extent` |  |
| `double SphereRadius` | VERIFIED | `sphere_radius` |  |

### `FJsonObject`

kind **class** · module `Json` · include `Dom/JsonObject.h` · class KNOWN · side cpp

> Only for small shell-side files; the core owns real JSON. Add "Json" to dependencies.

| member | conf | python | note |
|---|---|---|---|
| `bool TryGetStringField(FStringView FieldName, FString& OutString) const` | KNOWN |  | Parameter was const FString& before 5.x; passing TEXT("x") works in both. |
| `bool TryGetNumberField(FStringView FieldName, double& OutNumber) const` | KNOWN |  |  |
| `bool TryGetObjectField(FStringView FieldName, const TSharedPtr<FJsonObject>*& OutObject) const` | KNOWN |  |  |
| `void SetStringField(const FString& FieldName, const FString& StringValue)` | KNOWN |  |  |
| `void SetNumberField(const FString& FieldName, double Number)` | KNOWN |  |  |

### `FJsonSerializer`

kind **class** · module `Json` · include `Serialization/JsonSerializer.h` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `static bool Deserialize(const TSharedRef<TJsonReader<>>& Reader, TSharedPtr<FJsonObject>& OutObject)` | UNSURE |  | Template overloads changed across 5.x (EFlags parameter). Fallback: do not parse JSON in the shell; hand bytes to the core. Not used by the shell any more: JSON is parsed by Core/st_json (st::json::parse). [added by shell fix pass 2026-11-27] |
| `static bool Serialize(const TSharedRef<FJsonObject>& Object, const TSharedRef<TJsonWriter<>>& Writer)` | UNSURE |  | Not used by the shell any more: JSON is parsed by Core/st_json (st::json::parse). [added by shell fix pass 2026-11-27] |

### `TJsonReaderFactory`

kind **class** · module `Json` · include `Serialization/JsonReader.h` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `static TSharedRef<TJsonReader<CharType>> Create(const FString& JsonString)` | KNOWN |  |  |

### `TJsonWriterFactory`

kind **class** · module `Json` · include `Serialization/JsonWriter.h` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `static TSharedRef<TJsonWriter<CharType, PrintPolicy>> Create(FString* const InStream)` | KNOWN |  |  |

### `UObjectMacros`

kind **namespace** · module `CoreUObject` · include `UObject/ObjectMacros.h` · class KNOWN · side cpp

> Reflection macros (UHT).

| member | conf | python | note |
|---|---|---|---|
| `UCLASS()` | KNOWN |  | Directly before class declaration. |
| `GENERATED_BODY()` | KNOWN |  | First line inside the class body. Leaves access as PRIVATE: write public: right after it. |
| `UPROPERTY()` | KNOWN |  | Required on every UObject pointer member that must stay alive (GC). Plain C++ members (std::unique_ptr, std::vector) must NOT be UPROPERTY. |
| `UFUNCTION()` | KNOWN |  | Not needed by the shell (no Blueprints). |
| `USTRUCT() / GENERATED_BODY()` | KNOWN |  |  |
| `RF_Transient` | VERIFIED |  | Object flag: never saved. Passed to NewObject<UFont>(..., RF_Transient) in SunturnHUD.cpp; compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27. EObjectFlags is an unscoped enum declared in UObject/ObjectMacros.h (header KNOWN, not quoted). [real build 2026-11-27, round 3] |
| `RF_NoFlags` | KNOWN |  | Default of NewObject's Flags parameter. [real build 2026-11-27, round 3] |

### `UObjectGlobals`

kind **namespace** · module `CoreUObject` · include `UObject/UObjectGlobals.h` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `T* NewObject(UObject* Outer, FName Name = NAME_None, EObjectFlags Flags = RF_NoFlags)` | VERIFIED |  | Template NewObject<T>(Outer). Name must be unique per Outer or NAME_None. Round 3: NewObject<UFont>(this, NAME_None, RF_Transient) - three arguments, EObjectFlags last - compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27 (SunturnHUD.cpp, commit 17ee1aa). The real template has further defaulted parameters; the stubs declare these three only. [real build 2026-11-27, round 3] |
| `T* LoadObject(UObject* Outer, const TCHAR* Name, const TCHAR* Filename = nullptr, uint32 LoadFlags = LOAD_None, UPackageMap* Sandbox = nullptr)` | KNOWN |  | LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Path/Asset.Asset")). Use LOAD_NoWarn \| LOAD_Quiet for probes. Returns nullptr on failure. |
| `UObject* StaticLoadObject(UClass* Class, UObject* InOuter, const TCHAR* Name, const TCHAR* Filename = nullptr, uint32 LoadFlags = LOAD_None, UPackageMap* Sandbox = nullptr, bool bAllowObjectReconciliation = true, const FLinkerInstancingContext* InstancingContext = nullptr)` | KNOWN |  | Call with the first three arguments only. |
| `UObject* StaticFindObject(UClass* Class, UObject* InOuter, const TCHAR* Name, bool ExactClass = false)` | UNSURE |  | Signature changed in 5.x (EFindObjectFlags). Not needed: use LoadObject. |
| `LOAD_NoWarn` | KNOWN |  | Combine LOAD_NoWarn \| LOAD_Quiet for probing loads. |
| `LOAD_Quiet` | KNOWN |  |  |
| `T* Cast(From* Src)` | KNOWN |  | Cast<UMaterialInstance>(Mat). Works without C++ RTTI (uses UClass). |
| `bool IsValid(const UObject* Test)` | KNOWN |  |  |

### `FSoftObjectPath`

kind **struct** · module `CoreUObject` · include `UObject/SoftObjectPath.h` · python `unreal.SoftObjectPath` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `FSoftObjectPath(const FString& Path)` | KNOWN |  |  |
| `UObject* TryLoad(FUObjectSerializeContext* InLoadContext = nullptr) const` | KNOWN |  |  |
| `bool IsValid() const` | KNOWN |  |  |

### `UObject`

kind **class** · module `CoreUObject` · include `UObject/Object.h` · base `UObjectBase` · python `unreal.Object` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `FString GetName() const` | KNOWN | `_ObjectBase.get_name` | Python get_name is a wrapper on _ObjectBase (mirrors the C++ name; not reflection proof). |
| `FString GetPathName(const UObject* StopOuter = nullptr) const` | KNOWN | `_ObjectBase.get_path_name` |  |
| `virtual void BeginDestroy()` | KNOWN |  | Override to free non-UObject resources (call Super::BeginDestroy()). |
| `UClass* GetClass() const` | KNOWN | `_ObjectBase.get_class` |  |

### `UActorComponent`

kind **class** · module `Engine` · include `Components/ActorComponent.h` · base `UObject` · python `unreal.ActorComponent` · class VERIFIED · side cpp

> PC round 11, read from the 5.8.4 source by the PC helper (motion1/REPORT.md section 6): a component created with NewObject<...>(OwnerActor) is added to the owner's owned components in UActorComponent::PostInitProperties (Engine/Private/Components/ActorComponent.cpp:597-601), so the actor keeps it alive (SunturnSkelTest's fill light relies on this; game code still keeps its components in a UPROPERTY). [real build 2026-11-27, round 11]

| member | conf | python | note |
|---|---|---|---|
| `void RegisterComponent()` | KNOWN |  | Required for components created with NewObject after the actor is spawned. |
| `void UnregisterComponent()` | KNOWN |  |  |
| `void DestroyComponent(bool bPromoteChildren = false)` | VERIFIED | `destroy_component` | Python takes the object arg (K2 wrapper). |
| `bool IsRegistered() const` | KNOWN |  |  |
| `void MarkRenderStateDirty()` | KNOWN |  | Non-UFUNCTION public method. |
| `void SetComponentTickEnabled(bool bEnabled)` | VERIFIED | `set_component_tick_enabled` |  |
| `void SetAutoActivate(bool bNewAutoActivate)` | VERIFIED | `set_auto_activate` |  |
| `uint8 bAutoActivate : 1` | VERIFIED | `auto_activate` |  |
| `FActorComponentTickFunction PrimaryComponentTick` | KNOWN |  | bCanEverTick=false is the default for most scene components. |
| `void SetCanEverAffectNavigation(bool bRelevant)` | KNOWN |  |  |

### `AActor`

kind **class** · module `Engine` · include `GameFramework/Actor.h` · base `UObject` · python `unreal.Actor` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `FActorTickFunction PrimaryActorTick` | VERIFIED | `primary_actor_tick` | Set PrimaryActorTick.bCanEverTick = true in the constructor (bCanEverTick is not reflected, KNOWN). |
| `T* CreateDefaultSubobject(FName SubobjectName, bool bTransient = false)` | KNOWN |  | CreateDefaultSubobject<UCameraComponent>(TEXT("Camera")). CONSTRUCTOR ONLY. |
| `bool SetRootComponent(USceneComponent* NewRootComponent)` | KNOWN |  |  |
| `USceneComponent* GetRootComponent() const` | KNOWN |  |  |
| `virtual void BeginPlay()` | KNOWN |  | protected in AActor; override as protected and call Super::BeginPlay(). |
| `virtual void Tick(float DeltaSeconds)` | KNOWN |  | public; call Super::Tick(DeltaSeconds). |
| `virtual void EndPlay(const EEndPlayReason::Type EndPlayReason)` | KNOWN |  | protected; call Super::EndPlay(EndPlayReason). |
| `UWorld* GetWorld() const` | KNOWN |  |  |
| `void SetActorHiddenInGame(bool bNewHidden)` | VERIFIED | `set_actor_hidden_in_game` |  |
| `void SetActorTickEnabled(bool bEnabled)` | VERIFIED | `set_actor_tick_enabled` |  |
| `void AddTickPrerequisiteActor(AActor* PrerequisiteActor)` | VERIFIED | `add_tick_prerequisite_actor` | Director ticks after the PlayerController -> input polled this frame. |
| `void AddInstanceComponent(UActorComponent* Component)` | KNOWN |  | Optional: makes runtime components show in the details panel. |
| `bool Destroy(bool bNetForce = false, bool bShouldModifyLevel = true)` | VERIFIED | `destroy_actor` | Python mirror is K2_DestroyActor. |
| `uint8 bFindCameraComponentWhenViewTarget : 1` | VERIFIED | `PlayerController.find_camera_component_when_view_target` | AActor member (listed on PlayerController page through inheritance). Default true: an actor with a UCameraComponent used as view target renders through that camera. |

### `FActorSpawnParameters`

kind **struct** · module `Engine` · include `Engine/World.h` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `FName Name` | KNOWN |  |  |
| `AActor* Owner` | KNOWN |  |  |
| `ESpawnActorCollisionHandlingMethod SpawnCollisionHandlingOverride` | KNOWN |  | Set ESpawnActorCollisionHandlingMethod::AlwaysSpawn. |

### `ESpawnActorCollisionHandlingMethod`

kind **enum** · module `Engine` · include `Engine/EngineTypes.h` · python `unreal.SpawnActorCollisionHandlingMethod` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `ESpawnActorCollisionHandlingMethod::AlwaysSpawn` | VERIFIED | `ALWAYS_SPAWN` |  |

### `UWorld`

kind **class** · module `Engine` · include `Engine/World.h` · base `UObject` · python `unreal.World` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `T* SpawnActor(UClass* Class, FVector const& Location, FRotator const& Rotation, const FActorSpawnParameters& SpawnParameters = FActorSpawnParameters())` | KNOWN |  | Template SpawnActor<T>(...). Also SpawnActor<T>(const FActorSpawnParameters&) with default transform. |
| `double GetTimeSeconds() const` | KNOWN |  |  |
| `double GetRealTimeSeconds() const` | KNOWN |  |  |
| `APlayerController* GetFirstPlayerController() const` | KNOWN |  |  |

### `AGameModeBase`

kind **class** · module `Engine` · include `GameFramework/GameModeBase.h` · base `AInfo` · python `unreal.GameModeBase` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `TSubclassOf<APlayerController> PlayerControllerClass` | VERIFIED | `player_controller_class` |  |
| `TSubclassOf<AHUD> HUDClass` | VERIFIED | `hud_class` |  |
| `TSubclassOf<APawn> DefaultPawnClass` | VERIFIED | `default_pawn_class` | Set to nullptr: no pawn. Expect a harmless log warning about no pawn/player start; the PC still exists. |
| `virtual void StartPlay()` | VERIFIED | `start_play` | Override: call Super::StartPlay(), then spawn the director. |

### `APlayerController`

kind **class** · module `Engine` · include `GameFramework/PlayerController.h` · base `AController` · python `unreal.PlayerController` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `bool IsInputKeyDown(const FKey Key) const` | VERIFIED | `is_input_key_down` |  |
| `bool WasInputKeyJustPressed(const FKey Key) const` | VERIFIED | `was_input_key_just_pressed` |  |
| `bool WasInputKeyJustReleased(const FKey Key) const` | VERIFIED | `was_input_key_just_released` |  |
| `float GetInputAnalogKeyState(const FKey Key) const` | VERIFIED | `get_input_analog_key_state` |  |
| `float GetInputKeyTimeDown(const FKey Key) const` | VERIFIED | `get_input_key_time_down` |  |
| `bool GetMousePosition(float& LocationX, float& LocationY) const` | VERIFIED | `get_mouse_position` | Out-params become a Python return tuple. |
| `void GetViewportSize(int32& SizeX, int32& SizeY) const` | VERIFIED | `get_viewport_size` |  |
| `virtual void SetViewTarget(AActor* NewViewTarget, FViewTargetTransitionParams TransitionParams = FViewTargetTransitionParams())` | KNOWN |  | Not reflected (KNOWN). SetViewTargetWithBlend is the reflected equivalent. |
| `void SetViewTargetWithBlend(AActor* NewViewTarget, float BlendTime = 0, EViewTargetBlendFunction BlendFunc = VTBlend_Linear, float BlendExp = 0, bool bLockOutgoing = false)` | VERIFIED | `set_view_target_with_blend` |  |
| `AActor* GetViewTarget() const` | KNOWN |  |  |
| `void SetInputMode(const FInputModeDataBase& InData)` | KNOWN |  | SetInputMode(FInputModeGameOnly()). FInputModeGameOnly is declared in GameFramework/PlayerController.h. |
| `uint32 bShowMouseCursor : 1` | VERIFIED | `show_mouse_cursor` |  |
| `uint32 bAutoManageActiveCameraTarget : 1` | VERIFIED | `auto_manage_active_camera_target` | Set false in the PC constructor so possession/restart never steals the view target. |
| `virtual void PlayerTick(float DeltaTime)` | KNOWN |  | Override to poll input after the PlayerInput processed this frame; call Super::PlayerTick(DeltaTime). |
| `virtual FString ConsoleCommand(const FString& Command, bool bWriteToLog = true)` | KNOWN |  | Not reflected (KNOWN). UKismetSystemLibrary::ExecuteConsoleCommand is the reflected alternative. |
| `void PlayDynamicForceFeedback(float Intensity, float Duration, bool bAffectsLeftLarge, bool bAffectsLeftSmall, bool bAffectsRightLarge, bool bAffectsRightSmall, EDynamicForceFeedbackAction::Type Action, FLatentActionInfo LatentInfo)` | VERIFIED | `play_dynamic_force_feedback` | The reflected LATENT overload (Python name read 2026-11-27); engine spells Action as TEnumAsByte. Do not call from C++. See §2e. [feel lab phase 0, 2026-11-27] |
| `FDynamicForceFeedbackHandle PlayDynamicForceFeedback(float Intensity, float Duration, bool bAffectsLeftLarge, bool bAffectsLeftSmall, bool bAffectsRightLarge, bool bAffectsRightSmall, EDynamicForceFeedbackAction::Type Action = EDynamicForceFeedbackAction::Start, FDynamicForceFeedbackHandle ActionHandle = 0)` | VERIFIED (real header 5.8.4, feel lab round 0, 2026-11-28; was candidate ``) |  | Native overload, PlayerController.h:1315 per PC round 6 (prose list, not compiled). Stubs: only with -DSTUB_CANDIDATE_FORCE_FEEDBACK_A. Shell: behind a requires-check. See §2e. [feel lab phase 0, 2026-11-27] |
| `TObjectPtr<UPlayerInput> PlayerInput` | VERIFIED |  | Real declaration: UPROPERTY(Transient) TObjectPtr<UPlayerInput> PlayerInput; public (the public: section starts at line 266) - Runtime/Engine/Classes/GameFramework/PlayerController.h:370 (5.8.4); compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27 (SunturnPlayerController.cpp RemoveEngineDebugKeys takes the available branch). Null until SetPlayer. [real build 2026-11-27] |

### `EDynamicForceFeedbackAction` (new)

kind **enum** · module `Engine` · include `GameFramework/PlayerController.h` · python `unreal.DynamicForceFeedbackAction` · class VERIFIED · side cpp

> Python page read 2026-11-27: START 0, UPDATE 1, STOP 2. Modelled as `namespace EDynamicForceFeedbackAction { enum Type : int {...}; }` (round-6 prose, line 69). [feel lab phase 0, 2026-11-27]

| member | conf | python | note |
|---|---|---|---|
| `EDynamicForceFeedbackAction::Start` | VERIFIED | `START` | value 0 |
| `EDynamicForceFeedbackAction::Update` | VERIFIED | `UPDATE` | value 1 |
| `EDynamicForceFeedbackAction::Stop` | VERIFIED | `STOP` | value 2 |

### `FForceFeedbackValues` (new)

kind **struct** · module `ApplicationCore` · include `GenericPlatform/IInputInterface.h` · class KNOWN · side cpp

> Candidate (b) of feel lab phase 0. ApplicationCore is not in Build.cs (header-only use; uht_lint WARN). See §2e.

| member | conf | python | note |
|---|---|---|---|
| `float LeftLarge` | VERIFIED (real header 5.8.4, feel lab round 0, 2026-11-28; was candidate ``) |  | From memory. Large = low motor. |
| `float LeftSmall` | VERIFIED (real header 5.8.4, feel lab round 0, 2026-11-28; was candidate ``) |  | From memory. Small = high motor. |
| `float RightLarge` | VERIFIED (real header 5.8.4, feel lab round 0, 2026-11-28; was candidate ``) |  | From memory. |
| `float RightSmall` | VERIFIED (real header 5.8.4, feel lab round 0, 2026-11-28; was candidate ``) |  | From memory. |

### `IInputInterface` (new)

kind **class** · module `ApplicationCore` · include `GenericPlatform/IInputInterface.h` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `virtual void SetForceFeedbackChannelValues(int32 ControllerId, const FForceFeedbackValues& Values) = 0` | VERIFIED (real header 5.8.4, feel lab round 0, 2026-11-28; was candidate ``) |  | IInputInterface.h:341 per PC round 6 (prose). The PlayerController writes these channels every tick and may overwrite them. |

### `GenericApplication` (new)

kind **class** · module `ApplicationCore` · include `GenericPlatform/GenericApplication.h` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `virtual IInputInterface* GetInputInterface()` | VERIFIED (real header 5.8.4, feel lab round 0, 2026-11-28; was candidate ``) |  | From memory. |

### `FSlateApplicationBase` (new)

kind **class** · module `SlateCore` · include `Application/SlateApplicationBase.h` · class UNSURE · side cpp

> Header path from memory; the shell includes it only under `__has_include`.

| member | conf | python | note |
|---|---|---|---|
| `static FSlateApplicationBase& Get()` | VERIFIED (real header 5.8.4, feel lab round 0, 2026-11-28; was candidate ``) |  | From memory. |
| `static bool IsInitialized()` | VERIFIED (real header 5.8.4, feel lab round 0, 2026-11-28; was candidate ``) |  | From memory. |
| `TSharedPtr<GenericApplication> GetPlatformApplication()` | VERIFIED (real header 5.8.4, feel lab round 0, 2026-11-28; was candidate ``) |  | From memory (may be static or const; the shell's call form works for either). |

### `FInputModeGameOnly`

kind **struct** · module `Engine` · include `GameFramework/PlayerController.h` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `FInputModeGameOnly()` | KNOWN |  |  |

### `FKey`

kind **struct** · module `InputCore` · include `InputCoreTypes.h` · python `unreal.Key` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `FName KeyName` | VERIFIED | `key_name` | Private in C++; use GetFName(). |
| `FName GetFName() const` | KNOWN |  |  |

### `EKeys`

kind **struct** · module `InputCore` · include `InputCoreTypes.h` · class KNOWN · side cpp

> static const FKey members; not reflected. Names KNOWN and stable since UE4.

| member | conf | python | note |
|---|---|---|---|
| `static const FKey A` | KNOWN |  | A..Z: EKeys::A ... EKeys::Z |
| `static const FKey D` | KNOWN |  |  |
| `static const FKey E` | KNOWN |  |  |
| `static const FKey J` | KNOWN |  |  |
| `static const FKey Q` | KNOWN |  |  |
| `static const FKey S` | KNOWN |  |  |
| `static const FKey W` | KNOWN |  |  |
| `static const FKey SpaceBar` | KNOWN |  |  |
| `static const FKey LeftShift` | KNOWN |  |  |
| `static const FKey RightShift` | KNOWN |  |  |
| `static const FKey Tab` | KNOWN |  |  |
| `static const FKey Escape` | KNOWN |  |  |
| `static const FKey Enter` | KNOWN |  |  |
| `static const FKey Left` | KNOWN |  |  |
| `static const FKey Right` | KNOWN |  |  |
| `static const FKey Up` | KNOWN |  |  |
| `static const FKey Down` | KNOWN |  |  |
| `static const FKey F1` | KNOWN |  |  |
| `static const FKey F2` | KNOWN |  |  |
| `static const FKey F5` | KNOWN |  |  |
| `static const FKey F9` | KNOWN |  |  |
| `static const FKey MouseScrollUp` | KNOWN |  |  |
| `static const FKey MouseScrollDown` | KNOWN |  |  |
| `static const FKey MouseWheelAxis` | UNSURE |  | Polling the wheel is version-sensitive: read GetInputAnalogKeyState(MouseWheelAxis) AND WasInputKeyJustPressed(MouseScrollUp/Down); use whichever reports. Not used by the shell any more (only MouseScrollUp/Down). [added by shell fix pass 2026-11-27] |
| `static const FKey LeftMouseButton` | KNOWN |  |  |
| `static const FKey Gamepad_LeftX` | KNOWN |  |  |
| `static const FKey Gamepad_LeftY` | KNOWN |  |  |
| `static const FKey Gamepad_RightX` | KNOWN |  |  |
| `static const FKey Gamepad_RightY` | KNOWN |  |  |
| `static const FKey Gamepad_LeftTriggerAxis` | KNOWN |  |  |
| `static const FKey Gamepad_RightTriggerAxis` | KNOWN |  |  |
| `static const FKey Gamepad_LeftTrigger` | KNOWN |  |  |
| `static const FKey Gamepad_RightTrigger` | KNOWN |  |  |
| `static const FKey Gamepad_LeftShoulder` | KNOWN |  |  |
| `static const FKey Gamepad_RightShoulder` | KNOWN |  |  |
| `static const FKey Gamepad_FaceButton_Bottom` | KNOWN |  | Xbox A |
| `static const FKey Gamepad_FaceButton_Right` | KNOWN |  | Xbox B |
| `static const FKey Gamepad_FaceButton_Left` | KNOWN |  | Xbox X |
| `static const FKey Gamepad_FaceButton_Top` | KNOWN |  | Xbox Y |
| `static const FKey Gamepad_Special_Left` | KNOWN |  | Back / View |
| `static const FKey Gamepad_Special_Right` | KNOWN |  | Start / Menu |
| `static const FKey Gamepad_DPad_Up` | KNOWN |  |  |
| `static const FKey Gamepad_DPad_Down` | KNOWN |  |  |
| `static const FKey Gamepad_DPad_Left` | KNOWN |  |  |
| `static const FKey Gamepad_DPad_Right` | KNOWN |  |  |
| `static const FKey K` | KNOWN |  | Feel lab: cap (ACTION 2.2). Bound by letter. [feel lab phase 0, 2026-11-27] |
| `static const FKey F` | KNOWN |  | Feel lab: cap, alternative. [feel lab phase 0, 2026-11-27] |
| `static const FKey T` | KNOWN |  | Feel lab: the rumble test page. [feel lab phase 0, 2026-11-27] |
| `static const FKey One` | KNOWN |  | Number row 1: blind choice 1 (run-up 0.11 s, phase A). [feel lab phase 0, 2026-11-27] |
| `static const FKey Two` | KNOWN |  | Blind choice 2 (run-up 0.14 s). [feel lab phase 0, 2026-11-27] |
| `static const FKey Three` | KNOWN |  | Blind choice 3 (jump length 2.25 m). [feel lab phase 0, 2026-11-27] |
| `static const FKey Four` | KNOWN |  | Blind choice 4 (jump length 2.5 m). [feel lab phase A close-out, 2026-11-27] |
| `static const FKey Five` | KNOWN |  | Blind choice 5 (jump length 2.8 m). [feel lab phase A close-out, 2026-11-27] |
| `static const FKey RightMouseButton` | KNOWN |  | Feel lab: cap. [feel lab phase 0, 2026-11-27] |
| `static const FKey R` | KNOWN |  | Feel lab: back to the start, held 0.33 s. Unverified until the keys_defaults PC round builds it. [keys_defaults, 2026-11-29] |
| `static const FKey LeftControl` | KNOWN |  | Feel lab: the one-key vault (down + strike). Unverified until the keys_defaults PC round builds it. [keys_defaults, 2026-11-29] |
| `static const FKey MiddleMouseButton` | KNOWN |  | Feel lab: the one-key vault, like Left Ctrl. Unverified until the keys_defaults PC round builds it. [keys_defaults, 2026-11-29] |
| `static const FKey N` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnPlayerController.cpp:542 - WasInputKeyJustPressed(EKeys::N): the chapter switch, with F6 (live play only, never in a replay). Bound by letter, not by physical position (a Turkish F keyboard moves the letters). [real build 2026-12-01, v1.0 sprint] |
| `static const FKey F6` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnPlayerController.cpp:542 - WasInputKeyJustPressed(EKeys::F6): the chapter switch, with N (live play only, never in a replay). Bound by letter, not by physical position (a Turkish F keyboard moves the letters). [real build 2026-12-01, v1.0 sprint] |
| `static const FKey B` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnPlayerController.cpp:543 - WasInputKeyJustPressed(EKeys::B): the book, with Tab (live play only, never in a replay). Bound by letter, not by physical position (a Turkish F keyboard moves the letters). [real build 2026-12-01, v1.0 sprint] |
| `static const FKey V` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnPlayerController.cpp:545 - WasInputKeyJustPressed(EKeys::V): the living diorama, with E (live play only, never in a replay). Bound by letter, not by physical position (a Turkish F keyboard moves the letters). [real build 2026-12-01, v1.0 sprint] |

### `FKeyBind`

kind **struct** · module `Engine` · include `GameFramework/PlayerInput.h` · class VERIFIED · side cpp

> Python page KeyBind: C++ Source Module Engine, File PlayerInput.h. 'Struct containing mappings for legacy method of binding keys to exec commands.' [added by shell fix pass 2026-11-27]

| member | conf | python | note |
|---|---|---|---|
| `FKey Key` | VERIFIED | `key` | 'The key to be bound to the command'. |
| `FString Command` | VERIFIED | `command` | 'The command to execute when the key is pressed/released'. |

### `UPlayerInput`

kind **class** · module `Engine` · include `GameFramework/PlayerInput.h` · base `UObject` · python `unreal.PlayerInput` · class VERIFIED · side cpp

> Python page PlayerInput: C++ Source Module Engine, File PlayerInput.h. UEnhancedPlayerInput (Enhanced Input, the default class since 5.1) derives from it. [added by shell fix pass 2026-11-27]

| member | conf | python | note |
|---|---|---|---|
| `TArray<FKeyBind> DebugExecBindings` | VERIFIED | `debug_exec_bindings` | Real declaration: UPROPERTY(config, EditAnywhere, Category = "Input") TArray<struct FKeyBind> DebugExecBindings; public (the public: section starts at line 464) - Runtime/Engine/Classes/GameFramework/PlayerInput.h:467 (5.8.4); compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27. Config property: 'Generic bindings of keys to Exec()-compatible strings for development purposes only'. Engine BaseInput.ini fills it for non-shipping builds incl. PIE (KNOWN: F1 viewmode wireframe, F2 unlit, F3 lit, F4 lit_detaillighting, F5 shadercomplexity, F9 shot showui) - these collide with the shell keys F1/F2/F5/F9. The shell clears it at runtime (requires-check, available branch) and in DefaultInput.ini (section 4). [real build 2026-11-27] |

### `EViewTargetBlendFunction`

kind **enum** · module `Engine` · include `Camera/PlayerCameraManager.h` · python `unreal.ViewTargetBlendFunction` · class VERIFIED · side cpp

> C++ spelling is VTBlend_*, Python shows VT_BLEND_*.

| member | conf | python | note |
|---|---|---|---|
| `VTBlend_Linear` | VERIFIED | `VT_BLEND_LINEAR` |  |
| `VTBlend_Cubic` | VERIFIED | `VT_BLEND_CUBIC` |  |
| `VTBlend_EaseInOut` | VERIFIED | `VT_BLEND_EASE_IN_OUT` |  |

### `AHUD`

kind **class** · module `Engine` · include `GameFramework/HUD.h` · base `AActor` · python `unreal.HUD` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `virtual void DrawHUD()` | KNOWN |  | Override (public), call Super::DrawHUD() first. Canvas is valid only inside DrawHUD. |
| `TObjectPtr<UCanvas> Canvas` | KNOWN |  | Public member; not exposed to Python (KNOWN). |
| `void GetTextSize(const FString& Text, float& OutWidth, float& OutHeight, UFont* Font = NULL, float Scale = 1.f) const` | VERIFIED | `get_text_size` | Out-params -> Python tuple. Only for UFont fonts. |
| `void DrawRect(FLinearColor RectColor, float ScreenX, float ScreenY, float ScreenW, float ScreenH)` | VERIFIED | `draw_rect` |  |
| `void DrawText(const FString& Text, FLinearColor TextColor, float ScreenX, float ScreenY, UFont* Font = NULL, float Scale = 1.f, bool bScalePosition = false)` | VERIFIED | `draw_text` |  |
| `void DrawLine(float StartScreenX, float StartScreenY, float EndScreenX, float EndScreenY, FLinearColor LineColor, float LineThickness = 0.f)` | VERIFIED | `draw_line` |  |
| `void DrawTexture(UTexture* Texture, float ScreenX, float ScreenY, float ScreenW, float ScreenH, float TextureU, float TextureV, float TextureUWidth, float TextureVHeight, FLinearColor TintColor = FLinearColor::White, EBlendMode BlendMode = BLEND_Translucent, float Scale = 1.f, bool bScalePosition = false, float Rotation = 0.f, FVector2D RotPivot = FVector2D::ZeroVector)` | VERIFIED | `draw_texture` |  |
| `APlayerController* GetOwningPlayerController() const` | VERIFIED | `get_owning_player_controller` |  |

### `UCanvas`

kind **class** · module `Engine` · include `Engine/Canvas.h` · base `UObject` · python `unreal.Canvas` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `int32 SizeX` | KNOWN |  | Viewport width in pixels. Plain public member (not reflected). |
| `int32 SizeY` | KNOWN |  |  |
| `void DrawItem(FCanvasItem& Item)` | KNOWN |  |  |
| `void DrawItem(FCanvasItem& Item, const FVector2D& InPosition)` | KNOWN |  |  |
| `void K2_DrawTexture(UTexture* RenderTexture, FVector2D ScreenPosition, FVector2D ScreenSize, FVector2D CoordinatePosition, FVector2D CoordinateSize = FVector2D::UnitVector, FLinearColor RenderColor = FLinearColor::White, EBlendMode BlendMode = BLEND_Translucent, float Rotation = 0.f, FVector2D PivotPoint = FVector2D(0.5f,0.5f))` | VERIFIED | `draw_texture` | C++ name keeps the K2_ prefix; Python strips it. |
| `void K2_DrawText(UFont* RenderFont, const FString& RenderText, FVector2D ScreenPosition, FVector2D Scale = FVector2D(1.0f,1.0f), FLinearColor RenderColor = FLinearColor::White, float Kerning = 0.0f, FLinearColor ShadowColor = FLinearColor::Black, FVector2D ShadowOffset = FVector2D(1.0f,1.0f), bool bCentreX = false, bool bCentreY = false, bool bOutlined = false, FLinearColor OutlineColor = FLinearColor::Black)` | VERIFIED | `draw_text` | Takes UFont only. |
| `void K2_DrawLine(FVector2D ScreenPositionA = FVector2D::ZeroVector, FVector2D ScreenPositionB = FVector2D::ZeroVector, float Thickness = 1.0f, FLinearColor RenderColor = FLinearColor::White)` | VERIFIED | `draw_line` |  |
| `void K2_DrawBox(FVector2D ScreenPosition, FVector2D ScreenSize, float Thickness = 1.0f, FLinearColor RenderColor = FLinearColor::White)` | VERIFIED | `draw_box` |  |
| `void K2_DrawPolygon(UTexture* RenderTexture, FVector2D ScreenPosition, FVector2D Radius = FVector2D(1.0f,1.0f), int32 NumberOfSides = 3, FLinearColor RenderColor = FLinearColor::White)` | VERIFIED | `draw_polygon` | Filled regular polygon: handy for round dots/discs (texture may be nullptr -> white). |
| `FVector2D K2_TextSize(UFont* RenderFont, const FString& RenderText, FVector2D Scale = FVector2D(1.0f,1.0f))` | UNSURE | `clipped_text_size` | Python clipped_text_size maps to K2_TextSize (ScriptName) - mapping inferred. Prefer AHUD::GetTextSize. |

### `FCanvasItem`

kind **class** · module `Engine` · include `CanvasItem.h` · class KNOWN · side cpp

> Not reflected. All canvas items: SetColor(), BlendMode, Position.

| member | conf | python | note |
|---|---|---|---|
| `void SetColor(const FLinearColor& InColor)` | KNOWN |  |  |
| `ESimpleElementBlendMode BlendMode` | KNOWN |  |  |
| `FVector2D Position` | KNOWN |  |  |

### `FCanvasTextItem`

kind **class** · module `Engine` · include `CanvasItem.h` · base `FCanvasItemBase` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `FCanvasTextItem(const FVector2D& InPosition, const FText& InText, const UFont* InFont, const FLinearColor& InColor)` | KNOWN |  |  |
| `FCanvasTextItem(const FVector2D& InPosition, const FText& InText, const FSlateFontInfo& InFontInfo, const FLinearColor& InColor)` | VERIFIED |  | Slate-font variant. The 4-argument call compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27: SunturnHUD.cpp HasSlateFileFonts took the true branch (the C4996 for the deprecated FSlateFontInfo constructor was emitted from inside that branch, line 72, which also holds FCanvasTextItem(Pos, FText, *FontInfo, Color)). Exact header line not quoted; the earlier record had a fifth parameter 'const UFont* InFont = nullptr' that is not confirmed, so only the 4-parameter form is recorded and declared (stricter). Fallback when a font file is missing: UFont* / GEngine->GetLargeFont(). [real build 2026-11-27] RUNTIME (REPORT.md section 15, item 2, from the 5.8.4 source): with an FSlateFontInfo built from a file (FontObject null) the item NEVER DRAWS - FCanvasSimpleTextItem sets Font = Cast<const UFont>(InFontInfo.FontObject) (Runtime/Engine/Public/CanvasItem.h:448-451), HasValidText() is 'return Font != nullptr;' (Runtime/Engine/Private/UserInterface/CanvasItem.cpp:951-953) and FCanvasTextItemBase::Draw returns at once (CanvasItem.cpp:859-862), DrawnSize stays 0. Draw TTF text with a UFont* (TTF imported as a UFont asset) or an FSlateFontInfo whose FontObject is that UFont. [real build 2026-11-27, round 2] Round 3: declared at Runtime/Engine/Public/CanvasItem.h:514 (5.8.4) as FCanvasTextItem(const FVector2D&, const FText&, const FSlateFontInfo&, const FLinearColor&); called unguarded (the requires check is gone) with FSlateFontInfo(UFont*, Points) in SunturnHUD.cpp; compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27. With FontObject = a run-time UFont it DRAWS (F9: 76 px em drawn 92 px tall). With a file-only FSlateFontInfo (FontObject null) it still draws nothing (FCanvasSimpleTextItem takes Font from FSlateFontInfo::FontObject, CanvasItem.h:448-451; nothing drawn without it, CanvasItem.cpp:951-953). [real build 2026-11-27, round 3] |
| `FVector2D Scale` | KNOWN |  |  |
| `bool bCentreX` | KNOWN |  |  |
| `bool bCentreY` | KNOWN |  |  |
| `bool bOutlined` | KNOWN |  |  |
| `FLinearColor OutlineColor` | KNOWN |  |  |
| `float HorizSpacingAdjust` | KNOWN |  | Extra pixels between glyphs (letter spacing for UFont text). |
| `void EnableShadow(const FLinearColor& InColor, const FVector2D& InOffset = FVector2D(1.0f, 1.0f))` | KNOWN |  |  |
| `FVector2D DrawnSize` | KNOWN |  | Filled after DrawItem: measured text size in pixels. Round 3: DrawnSize.Y is the face's line height (CharacterList.GetMaxHeight()), so 1.21x (title) to 1.44x (ui, hand) the requested em is expected, not an error (read from the 5.8.4 source, F9 values of every capture). [real build 2026-11-27, round 3] |

### `FCanvasTileItem`

kind **class** · module `Engine` · include `CanvasItem.h` · base `FCanvasItem` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `FCanvasTileItem(const FVector2D& InPosition, const FVector2D& InSize, const FLinearColor& InColor)` | KNOWN |  | Solid rectangle (uses the white texture). |
| `FCanvasTileItem(const FVector2D& InPosition, const FTexture* InTexture, const FVector2D& InSize, const FLinearColor& InColor)` | KNOWN |  | Texture from UTexture2D->GetResource() (UE5; the 4.x Resource member is gone). |
| `FCanvasTileItem(const FVector2D& InPosition, const FTexture* InTexture, const FVector2D& InSize, const FVector2D& InUV0, const FVector2D& InUV1, const FLinearColor& InColor)` | KNOWN |  |  |
| `float Rotation` | UNSURE |  | FRotator Rotation in some versions; avoid, draw unrotated. |

### `FCanvasLineItem`

kind **class** · module `Engine` · include `CanvasItem.h` · base `FCanvasItem` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `FCanvasLineItem(const FVector2D& InPosition, const FVector2D& InEndPos)` | KNOWN |  |  |
| `float LineThickness` | KNOWN |  |  |

### `FCanvasBoxItem`

kind **class** · module `Engine` · include `CanvasItem.h` · base `FCanvasItem` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `FCanvasBoxItem(const FVector2D& InPosition, const FVector2D& InSize)` | KNOWN |  |  |
| `float LineThickness` | KNOWN |  |  |

### `ESimpleElementBlendMode`

kind **enum** · module `Engine` · include `BatchedElements.h (pulled in by CanvasItem.h)` · class KNOWN · side cpp

> Include CanvasItem.h; do not include the defining header directly (its path is UNSURE).

| member | conf | python | note |
|---|---|---|---|
| `SE_BLEND_Opaque` | KNOWN |  |  |
| `SE_BLEND_Masked` | KNOWN |  |  |
| `SE_BLEND_Translucent` | KNOWN |  |  |
| `SE_BLEND_Additive` | KNOWN |  |  |
| `SE_BLEND_Modulate` | KNOWN |  |  |

### `EBlendMode`

kind **enum** · module `Engine` · include `Engine/EngineTypes.h` · python `unreal.BlendMode` · class VERIFIED · side cpp

> Material blend mode; also used by UCanvas::K2_DrawTexture.

| member | conf | python | note |
|---|---|---|---|
| `BLEND_Opaque` | VERIFIED | `BLEND_OPAQUE` |  |
| `BLEND_Masked` | VERIFIED | `BLEND_MASKED` |  |
| `BLEND_Translucent` | VERIFIED | `BLEND_TRANSLUCENT` |  |
| `BLEND_Additive` | VERIFIED | `BLEND_ADDITIVE` |  |
| `BLEND_Modulate` | VERIFIED | `BLEND_MODULATE` |  |

### `FFontOutlineSettings` (new)

kind **struct** · module `SlateCore` · include `Fonts/SlateFontInfo.h` · class VERIFIED · side cpp

> Only its default constructor is recorded: the real 5.8.4 header uses FFontOutlineSettings() as a default argument of the FSlateFontInfo constructors (Runtime/SlateCore/Public/Fonts/SlateFontInfo.h:227, 246); compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27. Members not recorded - do not use them. [real build 2026-11-27]

| member | conf | python | note |
|---|---|---|---|

### `EFontHinting` (new)

kind **enum** · module `SlateCore` · include `Fonts/CompositeFont.h` · class VERIFIED · side cpp

> C++ enum class (uint8). Only the enumerator the shell uses is recorded. EFontHinting::Default compiled with UE 5.8.4 (SunturnHUD.cpp MakeFileFontInfo, after including Fonts/CompositeFont.h and Fonts/SlateFontInfo.h); it is also the default argument of the deprecated FSlateFontInfo constructor (SlateFontInfo.h:246). The declaring header is CompositeFont.h to our knowledge (KNOWN). [real build 2026-11-27]

| member | conf | python | note |
|---|---|---|---|
| `EFontHinting::Default` | VERIFIED |  | compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27 (SunturnHUD.cpp, commit 80e775f). [real build 2026-11-27] |

### `EFontLoadingPolicy` (new)

kind **enum** · module `SlateCore` · include `Fonts/CompositeFont.h` · class VERIFIED · side cpp

> C++ enum class (uint8). Only the enumerator the shell uses is recorded. LazyLoad is what the engine's own legacy font path passes (SlateCore/Private/Fonts/LegacySlateFontInfoCache.cpp:88). [real build 2026-11-27]

| member | conf | python | note |
|---|---|---|---|
| `EFontLoadingPolicy::LazyLoad` | VERIFIED |  | compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27 (SunturnHUD.cpp, commit 80e775f). [real build 2026-11-27] |

### `FGCObject` (new)

kind **class** · module `CoreUObject` · include `UObject/GCObject.h` · class KNOWN · side cpp

> INTERNAL ONLY - the shell must not derive from it or call it. Recorded so that FStandaloneCompositeFont (struct FStandaloneCompositeFont : public FCompositeFont, public FGCObject, CompositeFont.h:494) has its real shape in the stubs: an abstract base that lets a non-UObject keep UObjects alive. The two pure virtuals are from knowledge of UE 5.x (KNOWN), not from the PC report. [real build 2026-11-27, round 3]

| member | conf | python | note |
|---|---|---|---|
| `virtual ~FGCObject()` | KNOWN |  | Engine-internal. [real build 2026-11-27, round 3] |
| `virtual void AddReferencedObjects(FReferenceCollector& Collector) = 0` | KNOWN |  | Pure virtual. Engine-internal. [real build 2026-11-27, round 3] |
| `virtual FString GetReferencerName() const = 0` | KNOWN |  | Pure virtual in UE 5.x (it had a default body in UE4). Engine-internal. [real build 2026-11-27, round 3] |

### `FCompositeFont` (new)

kind **struct** · module `SlateCore` · include `Fonts/CompositeFont.h` · python `unreal.CompositeFont` · class VERIFIED · side cpp

> Type of UFont::CompositeFont (by value), the return type of UFont::GetMutableInternalCompositeFont(), and the pointee of the FSlateFontInfo composite-font constructor. Base of FStandaloneCompositeFont (Runtime/SlateCore/Public/Fonts/CompositeFont.h:494). Only the file constructor is recorded; other members - do not use them. [real build 2026-11-27] [real build 2026-11-27, round 3]

| member | conf | python | note |
|---|---|---|---|
| `FCompositeFont(const FName& InFontName, FString InFontFilename, const EFontHinting InHinting, const EFontLoadingPolicy InLoadingPolicy)` | VERIFIED |  | Single-face composite font from a font file - Runtime/SlateCore/Public/Fonts/CompositeFont.h:442 (5.8.4). Called as FCompositeFont(NAME_None, Path, EFontHinting::Default, EFontLoadingPolicy::LazyLoad) with an absolute path in SunturnHUD.cpp (commit 17ee1aa); compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27. [real build 2026-11-27, round 3] |

### `FStandaloneCompositeFont` (new)

kind **struct** · module `SlateCore` · include `Fonts/CompositeFont.h` · base `FCompositeFont` · class VERIFIED · side cpp

> struct FStandaloneCompositeFont : public FCompositeFont, public FGCObject - Runtime/SlateCore/Public/Fonts/CompositeFont.h:494 (5.8.4). A composite font that keeps its own font faces alive; make it with MakeShared and hand it to FSlateFontInfo as TSharedPtr<const FCompositeFont>. compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27. [real build 2026-11-27] Not used by the shell since Round 3 (commit 17ee1aa replaced it with a run-time UFont; an FSlateFontInfo holding only a composite font draws nothing on the canvas). Kept declared. [real build 2026-11-27, round 3]

| member | conf | python | note |
|---|---|---|---|
| `FStandaloneCompositeFont(const FName& InFontName, FString InFontFilename, const EFontHinting InHinting, const EFontLoadingPolicy InLoadingPolicy)` | VERIFIED |  | Public - Runtime/SlateCore/Public/Fonts/CompositeFont.h:502 (5.8.4). Called as MakeShared<FStandaloneCompositeFont>(NAME_None, Path, EFontHinting::Default, EFontLoadingPolicy::LazyLoad) in SunturnHUD.cpp; compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27. [real build 2026-11-27] Not used by the shell since Round 3. [real build 2026-11-27, round 3] |
| `virtual void AddReferencedObjects(FReferenceCollector& Collector) override` | KNOWN |  | Override of the FGCObject pure virtual. KNOWN by deduction, not quoted: FGCObject declares it pure and MakeShared<FStandaloneCompositeFont>(...) compiled on 5.8.4, so the struct is concrete. Engine-internal: the shell never calls it. [real build 2026-11-27, round 3] |
| `virtual FString GetReferencerName() const override` | KNOWN |  | Override of the FGCObject pure virtual (same reasoning as AddReferencedObjects). Engine-internal. [real build 2026-11-27, round 3] |

### `FSlateFontInfo`

kind **struct** · module `SlateCore` · include `Fonts/SlateFontInfo.h` · python `unreal.SlateFontInfo` · class VERIFIED · side cpp

> Real 5.8.4 header: Runtime/SlateCore/Public/Fonts/SlateFontInfo.h. Build a font from a TTF file with the composite-font constructor; every string/name constructor is deprecated since 5.6. [real build 2026-11-27] Since Round 3 the shell builds its file fonts with the font-object constructor around a run-time UFont (see UFont). [real build 2026-11-27, round 3]

| member | conf | python | note |
|---|---|---|---|
| `FSlateFontInfo(TSharedPtr<const FCompositeFont> InCompositeFont, const float InSize, const FName& InTypefaceFontName = NAME_None, const FFontOutlineSettings& InOutlineSettings = FFontOutlineSettings())` | VERIFIED |  | Composite-font constructor, public, SLATECORE_API - Runtime/SlateCore/Public/Fonts/SlateFontInfo.h:227 (5.8.4). Used by SunturnHUD.cpp MakeFileFontInfo (commit 80e775f); compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27 (second build: 0 warnings). [real build 2026-11-27] RUNTIME: an FSlateFontInfo built this way has FontObject == null, so FCanvasTextItem draws nothing with it on 5.8 (see FCanvasTextItem; REPORT.md section 15 item 2). It compiles; it is not a way to draw TTF text on the canvas. [real build 2026-11-27, round 2] Not used by the shell since Round 3 (a font info without FontObject draws nothing on the canvas). [real build 2026-11-27, round 3] |
| `FSlateFontInfo(const FString& InFontName, float InSize, EFontHinting InHinting = EFontHinting::Default, const FFontOutlineSettings& InOutlineSettings = FFontOutlineSettings())` | VERIFIED, **DEPRECATED 5.6** |  | DEPRECATED since 5.6 - do not use. Public, SLATECORE_API, but UE_DEPRECATED(5.6, "Use constructor with FCompositeFont instead.") - Runtime/SlateCore/Public/Fonts/SlateFontInfo.h:245-246 (5.8.4). The first real build warned C4996 at SunturnHUD.cpp(72,34); compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27. Replacement: the composite-font constructor with MakeShared<FStandaloneCompositeFont>(NAME_None, Path, EFontHinting::Default, EFontLoadingPolicy::LazyLoad), which is what this constructor does inside the engine (SlateCore/Private/Fonts/LegacySlateFontInfoCache.cpp:88; relative paths are tried against ProjectContentDir, then EngineContentDir, lines 64-77). Stubs: [[deprecated]], any use fails the mock compile. [real build 2026-11-27] |
| `FSlateFontInfo(const FName& InFontName, float InSize, EFontHinting InHinting = EFontHinting::Default, const FFontOutlineSettings& InOutlineSettings = FFontOutlineSettings())` | UNSURE, **DEPRECATED 5.6** |  | DEPRECATED since 5.6 - do not use. FName font-name overload of the legacy constructor, Runtime/SlateCore/Public/Fonts/SlateFontInfo.h:256 (5.8.4); the PC report lists it as deprecated like the FString one ('Same for the FName, ANSICHAR*, WIDECHAR* overloads') but did not quote its exact parameter list, so the signature here is assumed and it stays UNSURE (not declared in the stubs: any use fails). Evidence: docs/handoff/pc_runs/2026-11-27/REPORT.md, section 5 item 1. [real build 2026-11-27] |
| `FSlateFontInfo(const ANSICHAR* InFontName, float InSize, EFontHinting InHinting = EFontHinting::Default, const FFontOutlineSettings& InOutlineSettings = FFontOutlineSettings())` | UNSURE, **DEPRECATED 5.6** |  | DEPRECATED since 5.6 - do not use. ANSICHAR* font-name overload of the legacy constructor, Runtime/SlateCore/Public/Fonts/SlateFontInfo.h:266 (5.8.4); the PC report lists it as deprecated like the FString one ('Same for the FName, ANSICHAR*, WIDECHAR* overloads') but did not quote its exact parameter list, so the signature here is assumed and it stays UNSURE (not declared in the stubs: any use fails). Evidence: docs/handoff/pc_runs/2026-11-27/REPORT.md, section 5 item 1. [real build 2026-11-27] |
| `FSlateFontInfo(const WIDECHAR* InFontName, float InSize, EFontHinting InHinting = EFontHinting::Default, const FFontOutlineSettings& InOutlineSettings = FFontOutlineSettings())` | UNSURE, **DEPRECATED 5.6** |  | DEPRECATED since 5.6 - do not use. WIDECHAR* font-name overload of the legacy constructor, Runtime/SlateCore/Public/Fonts/SlateFontInfo.h:276 (5.8.4); the PC report lists it as deprecated like the FString one ('Same for the FName, ANSICHAR*, WIDECHAR* overloads') but did not quote its exact parameter list, so the signature here is assumed and it stays UNSURE (not declared in the stubs: any use fails). Evidence: docs/handoff/pc_runs/2026-11-27/REPORT.md, section 5 item 1. [real build 2026-11-27] |
| `FSlateFontInfo(const UObject* InFontObject, const float InSize, const FName& InTypefaceFontName = NAME_None, const FFontOutlineSettings& InOutlineSettings = FFontOutlineSettings())` | VERIFIED |  | Font-object constructor - Runtime/SlateCore/Public/Fonts/SlateFontInfo.h:236 (5.8.4); sets FontObject, which FCanvasTextItem needs to draw. Called as FSlateFontInfo(Font, float(Points)) with a run-time UFont* in SunturnHUD.cpp DrawSlateRun (commit 17ee1aa); compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27. Was UNSURE with three parameters. [real build 2026-11-27, round 3] |
| `int32 LetterSpacing` | VERIFIED | `letter_spacing` | In 1/1000 em. |
| `float Size` | VERIFIED | `size` | Points at 96 DPI: pixel height ~= Size * 96/72. Was int32 before UE 5.1. |
| `TObjectPtr<const UObject> FontObject` | VERIFIED | `font_object` |  |
| `FName TypefaceFontName` | VERIFIED | `typeface_font_name` |  |

### `FSlateFontMeasure`

kind **class** · module `SlateCore` · include `Fonts/FontMeasure.h` · class KNOWN · side cpp

> Get with FSlateApplication::Get().GetRenderer()->GetFontMeasureService() (Framework/Application/SlateApplication.h, module Slate). Guard with FSlateApplication::IsInitialized().

| member | conf | python | note |
|---|---|---|---|
| `FVector2D Measure(const FString& Text, const FSlateFontInfo& InFontInfo, float FontScale = 1.0f) const` | UNSURE |  | Return type became a deprecation-shim struct convertible to FVector2D in 5.2+; assign to FVector2D explicitly. |

### `EFontCacheType` (new)

kind **enum** · module `Engine` · include `Engine/Font.h` · python `unreal.FontCacheType` · class VERIFIED · side cpp

> C++ enum class (uint8; underlying type KNOWN, not quoted) - Engine/Classes/Engine/Font.h:17-25 (5.8.4). Offline = pre-rendered bitmap atlas (what GEngine->GetLargeFont() is), Runtime = Slate font cache from the composite font. Only the enumerator the shell uses is recorded. [real build 2026-11-27, round 3]

| member | conf | python | note |
|---|---|---|---|
| `EFontCacheType::Runtime` | VERIFIED | `RUNTIME` | Font.h:17-25 (5.8.4); assigned to UFont::FontCacheType in SunturnHUD.cpp; compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27. [real build 2026-11-27, round 3] |

### `UFont`

kind **class** · module `Engine` · include `Engine/Font.h` · base `UObject` · python `unreal.Font` · class VERIFIED · side cpp

> UCLASS(MinimalAPI) class UFont - Runtime/Engine/Classes/Engine/Font.h:109-110 (5.8.4). Run-time font recipe used by the shell since Round 3 (SunturnHUD.cpp MakeFileFont, commit 17ee1aa): NewObject<UFont>(this, NAME_None, RF_Transient); Font->FontCacheType = EFontCacheType::Runtime; Font->GetMutableInternalCompositeFont() = FCompositeFont(NAME_None, AbsoluteTtfPath, EFontHinting::Default, EFontLoadingPolicy::LazyLoad); keep the UFont in a UPROPERTY() TArray<TObjectPtr<UFont>>; draw with FCanvasTextItem(Pos, Text, FSlateFontInfo(Font, Points), Color). No font asset is imported or saved. UFont::GetCompositeFont() returns the internal composite font when FontCacheType == Runtime and RuntimeFontSource == Asset (the default) - Engine/Private/Font.cpp:419-426, read from the 5.8.4 source. Proof: F9 'font title: TTF (runtime UFont)' in every Round 3 capture, Slate loads the TTF files from disk, Turkish letters intact. compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27. [real build 2026-11-27, round 3]

| member | conf | python | note |
|---|---|---|---|
| `int32 LegacyFontSize` | VERIFIED | `legacy_font_size` | Pixel size Canvas renders a runtime-cached UFont at (UNSURE behaviour; editor sets it). |
| `EFontCacheType FontCacheType` | VERIFIED | `font_cache_type` | Public UPROPERTY - Engine/Classes/Engine/Font.h:116 (5.8.4). Set to EFontCacheType::Runtime by SunturnHUD.cpp before the composite font is filled; compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27. [real build 2026-11-27, round 3] |
| `FCompositeFont CompositeFont` | VERIFIED | `composite_font` | The shell does not touch this member directly; it writes the same composite font through GetMutableInternalCompositeFont() (5.8.4). [real build 2026-11-27, round 3] |
| `FCompositeFont& GetMutableInternalCompositeFont()` | VERIFIED |  | Public inline accessor - Engine/Classes/Engine/Font.h:207 (5.8.4). Assigned FCompositeFont(NAME_None, Path, EFontHinting::Default, EFontLoadingPolicy::LazyLoad) in SunturnHUD.cpp (commit 17ee1aa); compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27. [real build 2026-11-27, round 3] |

### `GEngine`

kind **namespace** · module `Engine` · include `Engine/Engine.h` · class KNOWN · side cpp

> Global UEngine* GEngine; check for nullptr.

| member | conf | python | note |
|---|---|---|---|
| `void AddOnScreenDebugMessage(int32 Key, float TimeToDisplay, FColor DisplayColor, const FString& DebugMessage, bool bNewerOnTop = true, const FVector2D& TextScale = FVector2D::UnitVector)` | KNOWN |  | Key -1 = always add a new line. Not shown in Shipping builds. |
| `static UFont* GetLargeFont()` | KNOWN |  | Roboto-based engine font; has Latin Extended (Turkish) glyphs. Universal text fallback. |
| `static UFont* GetMediumFont()` | KNOWN |  |  |
| `static UFont* GetSmallFont()` | KNOWN |  |  |
| `UGameUserSettings* GetGameUserSettings()` | KNOWN |  |  |

### `FApp`

kind **class** · module `Core` · include `Misc/App.h` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `static const TCHAR* GetProjectName()` | KNOWN |  |  |
| `static FString GetBuildVersion()` | UNSURE |  |  |
| `static double GetDeltaTime()` | KNOWN |  |  |
| `static FString GetGraphicsRHI()` | VERIFIED |  | Real declaration: static CORE_API FString GetGraphicsRHI(); public - Runtime/Core/Public/Misc/App.h:104 (5.8.4); compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27 (SunturnDiagnostics.cpp GraphicsRhiName<FApp> takes the available branch). Name of the graphics RHI in use ("D3D12", "Vulkan" ...); runtime value still to be seen in the F9 report. [real build 2026-11-27] Runtime value on the owner's PC (RTX 3090): the F9 report shows 'graphics RHI: D3D12 (SM6)'. [real build 2026-11-27, round 2] |
| `static bool HasFocus()` | VERIFIED (real header 5.8.4, feel lab round 0, 2026-11-28; was candidate ``) |  | From memory. Motors stop on focus loss; behind a requires-check, fallback: assume focus. [feel lab phase 0, 2026-11-27] |

### `FEngineVersion`

kind **class** · module `Core` · include `Misc/EngineVersion.h` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `static const FEngineVersion& Current()` | KNOWN |  |  |
| `FString ToString(EVersionComponent LastComponent = EVersionComponent::Changelist) const` | KNOWN |  |  |
| `uint16 GetMajor() const` | KNOWN |  |  |
| `uint16 GetMinor() const` | KNOWN |  |  |
| `uint16 GetPatch() const` | KNOWN |  |  |

### `RHI`

kind **namespace** · module `RHI` · include `DynamicRHI.h` · class UNSURE · side cpp

> Diagnostics only. Needs "RHI" in Build.cs. Guard against nullptr.

| member | conf | python | note |
|---|---|---|---|
| `FDynamicRHI* GDynamicRHI` | UNSURE |  |  |
| `const TCHAR* GetName()` | UNSURE |  | GDynamicRHI->GetName() -> "D3D12" etc. Fallback: print FApp::GetProjectName() and skip RHI. |

### `UGameplayStatics`

kind **class** · module `Engine` · include `Kismet/GameplayStatics.h` · base `UBlueprintFunctionLibrary` · python `unreal.GameplayStatics` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `static APlayerController* GetPlayerController(const UObject* WorldContextObject, int32 PlayerIndex)` | VERIFIED | `get_player_controller` |  |
| `static void PlaySound2D(const UObject* WorldContextObject, USoundBase* Sound, float VolumeMultiplier = 1.f, float PitchMultiplier = 1.f, float StartTime = 0.f, USoundConcurrency* ConcurrencySettings = nullptr, const AActor* OwningActor = nullptr, bool bIsUISound = true)` | VERIFIED | `play_sound2d` | Python name is play_sound2d (no underscore before 2d). |
| `static UAudioComponent* SpawnSound2D(const UObject* WorldContextObject, USoundBase* Sound, float VolumeMultiplier = 1.f, float PitchMultiplier = 1.f, float StartTime = 0.f, USoundConcurrency* ConcurrencySettings = nullptr, bool bPersistAcrossLevelTransition = false, bool bAutoDestroy = true)` | VERIFIED | `spawn_sound2d` | Pass bAutoDestroy=false if you keep the pointer (store it in a UPROPERTY). |
| `static UAudioComponent* SpawnSoundAtLocation(const UObject* WorldContextObject, USoundBase* Sound, FVector Location, FRotator Rotation = FRotator::ZeroRotator, float VolumeMultiplier = 1.f, float PitchMultiplier = 1.f, float StartTime = 0.f, USoundAttenuation* AttenuationSettings = nullptr, USoundConcurrency* ConcurrencySettings = nullptr, bool bAutoDestroy = true)` | VERIFIED | `spawn_sound_at_location` |  |
| `static double GetRealTimeSeconds(const UObject* WorldContextObject)` | VERIFIED | `get_real_time_seconds` | double in UE5 (float in UE4). |
| `static double GetTimeSeconds(const UObject* WorldContextObject)` | VERIFIED | `get_time_seconds` |  |
| `static FString GetPlatformName()` | VERIFIED | `get_platform_name` |  |
| `static bool IsGamePaused(const UObject* WorldContextObject)` | VERIFIED | `is_game_paused` | Read 2026-11-27. The motors stop while paused. [feel lab phase 0, 2026-11-27] |

### `UKismetSystemLibrary`

kind **class** · module `Engine` · include `Kismet/KismetSystemLibrary.h` · base `UBlueprintFunctionLibrary` · python `unreal.SystemLibrary` · class VERIFIED · side cpp

> Python class name is SystemLibrary.

| member | conf | python | note |
|---|---|---|---|
| `static void ExecuteConsoleCommand(const UObject* WorldContextObject, const FString& Command, APlayerController* SpecificPlayer = NULL)` | VERIFIED | `execute_console_command` | The shell sends "shot showui" on F9 (KNOWN: the command of Epic's own BaseInput.ini F9 debug binding; the engine saves the frame to FPaths::ScreenShotDir()/ScreenShotNNNNN.png). [added by shell fix pass 2026-11-27] |
| `static void QuitGame(const UObject* WorldContextObject, APlayerController* SpecificPlayer, TEnumAsByte<EQuitPreference::Type> QuitPreference, bool bIgnorePlatformRestrictions)` | VERIFIED | `quit_game` | Real declaration: static ENGINE_API void QuitGame(const UObject* WorldContextObject, class APlayerController* SpecificPlayer, TEnumAsByte<EQuitPreference::Type> QuitPreference, bool bIgnorePlatformRestrictions); - Runtime/Engine/Classes/Kismet/KismetSystemLibrary.h:649 (5.8.4); compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27 (REPORT.md section 13 (auto-capture code, commit 24c4f5a, built first try with 0 warnings)). Runtime: 5 -game runs ended by themselves with exit code 0. In Play-in-Editor it only closes the PIE viewport, never the editor (it sends the console command 'quit'; KismetSystemLibrary.cpp:650-671, LocalPlayer.cpp:1333-1344, 1620-1623 - read in the source, not exercised in PIE). [real build 2026-11-27, round 2] |
| `static FString GetEngineVersion()` | VERIFIED | `get_engine_version` |  |
| `static FString GetProjectDirectory()` | VERIFIED | `get_project_directory` |  |
| `static FString GetProjectSavedDirectory()` | VERIFIED | `get_project_saved_directory` |  |
| `static FString GetBuildConfiguration()` | VERIFIED | `get_build_configuration` |  |

### `EQuitPreference`

kind **enum** · module `Engine` · include `Kismet/KismetSystemLibrary.h` · python `unreal.QuitPreference` · class VERIFIED · side cpp

> Real shape: namespace EQuitPreference { enum Type : int { Quit, Background, }; } - Runtime/Engine/Classes/Kismet/KismetSystemLibrary.h:67-75 (5.8.4). [real build 2026-11-27, round 2]

| member | conf | python | note |
|---|---|---|---|
| `EQuitPreference::Quit` | VERIFIED | `QUIT` |  |
| `EQuitPreference::Background` | VERIFIED | `BACKGROUND` | Second enumerator in the real header (KismetSystemLibrary.h:67-75, 5.8.4). [real build 2026-11-27, round 2] |

### `UGameUserSettings`

kind **class** · module `Engine` · include `GameFramework/GameUserSettings.h` · base `UObject` · python `unreal.GameUserSettings` · class VERIFIED · side cpp

> Levels: 0 Low, 1 Medium, 2 High, 3 Epic, 4 Cinematic.

| member | conf | python | note |
|---|---|---|---|
| `static UGameUserSettings* GetGameUserSettings()` | VERIFIED | `get_game_user_settings` |  |
| `void SetOverallScalabilityLevel(int32 Value)` | VERIFIED | `set_overall_scalability_level` |  |
| `int32 GetOverallScalabilityLevel() const` | VERIFIED | `get_overall_scalability_level` |  |
| `void SetShadowQuality(int32 Value)` | VERIFIED | `set_shadow_quality` |  |
| `void SetGlobalIlluminationQuality(int32 Value)` | VERIFIED | `set_global_illumination_quality` |  |
| `void SetReflectionQuality(int32 Value)` | VERIFIED | `set_reflection_quality` |  |
| `void SetPostProcessingQuality(int32 Value)` | VERIFIED | `set_post_processing_quality` |  |
| `void SetVisualEffectQuality(int32 Value)` | VERIFIED | `set_visual_effect_quality` |  |
| `void SetFrameRateLimit(float NewLimit)` | VERIFIED | `set_frame_rate_limit` |  |
| `void SetVSyncEnabled(bool bEnable)` | VERIFIED | `set_v_sync_enabled` |  |
| `void ApplySettings(bool bCheckForCommandLineOverrides)` | VERIFIED | `apply_settings` |  |
| `void ApplyNonResolutionSettings()` | VERIFIED | `apply_non_resolution_settings` | Use this when only scalability changed (no window mode change). |
| `void SaveSettings()` | VERIFIED | `save_settings` |  |
| `FIntPoint GetDesktopResolution() const` | VERIFIED | `get_desktop_resolution` | Python get_desktop_resolution (5.8 reference, read 2026-12-01). Compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnDirector.cpp:745 - the desktop's size in pixels for the two fullscreen modes. The const qualifier of a getter is from memory. [real build 2026-12-01, v1.0 sprint] |
| `EWindowMode::Type GetFullscreenMode() const` | VERIFIED | `get_fullscreen_mode` | Python get_fullscreen_mode (5.8 reference, read 2026-12-01). Compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnDirector.cpp:746 - compared with the wanted EWindowMode::Type. The const qualifier of a getter is from memory. [real build 2026-12-01, v1.0 sprint] |
| `FIntPoint GetScreenResolution() const` | VERIFIED | `get_screen_resolution` | Python get_screen_resolution (5.8 reference, read 2026-12-01). Compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnDirector.cpp:746 - compared with the wanted FIntPoint (operator!=). The const qualifier of a getter is from memory. [real build 2026-12-01, v1.0 sprint] |
| `void SetFullscreenMode(EWindowMode::Type InFullscreenMode)` | VERIFIED | `set_fullscreen_mode` | Python set_fullscreen_mode (5.8 reference, read 2026-12-01). Compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnDirector.cpp:748 - the settings screen's window mode. [real build 2026-12-01, v1.0 sprint] |
| `void SetScreenResolution(FIntPoint Resolution)` | VERIFIED | `set_screen_resolution` | Python set_screen_resolution (5.8 reference, read 2026-12-01). Compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnDirector.cpp:749 - the desktop size, or 1600 x 900 for a window. [real build 2026-12-01, v1.0 sprint] |
| `void ApplyResolutionSettings(bool bCheckForCommandLineOverrides)` | VERIFIED | `apply_resolution_settings` | Python apply_resolution_settings (5.8 reference, read 2026-12-01). Compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnDirector.cpp:750 - with false: the player's own choice is applied (a command-line override would undo it); SaveSettings follows. [real build 2026-12-01, v1.0 sprint] |

### `EWindowMode` (new)

kind **enum** · module `Engine` · include `GameFramework/GameUserSettings.h` · python `unreal.WindowMode` · class VERIFIED · side cpp

> Python page unreal.WindowMode (5.8 reference, read 2026-12-01): 'Supported windowing modes (mirrored from GenericWindow.h)', C++ Source Module Engine, File GameUserSettings.h; FULLSCREEN 0, WINDOWED_FULLSCREEN 1, WINDOWED 2. The C++ names EWindowMode::Type, Fullscreen, WindowedFullscreen and Windowed compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnDirector.cpp:743 (const EWindowMode::Type Mode = ...). The enum the compiler sees is declared in ApplicationCore's GenericPlatform/GenericWindow.h (Epic's 5.1 API reference, read through a web search index on 2026-12-01: namespace EWindowMode { enum Type { Fullscreen, WindowedFullscreen, Windowed, NumWindowModes } }), which GameUserSettings.h includes; that header is not recorded here: reach the enum through GameFramework/GameUserSettings.h, as the shell does. Underlying type: the 5.1 reference shows none (UE 4.27's page neither); whether 5.8.4 writes ': int' (as it does for EBoneSpaces) is not settled, a question for the next PC round. The stubs model the plain 'enum Type', the stricter case: it cannot be list-initialised from an int (self-test window-mode-brace-from-int). [real build 2026-12-01, v1.0 sprint]

| member | conf | python | note |
|---|---|---|---|
| `EWindowMode::Fullscreen` | VERIFIED | `FULLSCREEN` | value 0 (Python FULLSCREEN): true fullscreen. Written by the shell for the settings' window mode 0. [real build 2026-12-01, v1.0 sprint] |
| `EWindowMode::WindowedFullscreen` | VERIFIED | `WINDOWED_FULLSCREEN` | value 1 (Python WINDOWED_FULLSCREEN): borderless, the whole screen. Settings' window mode 1. [real build 2026-12-01, v1.0 sprint] |
| `EWindowMode::Windowed` | VERIFIED | `WINDOWED` | value 2 (Python WINDOWED): a window with a border (the shell gives it 1600 x 900). Settings' window mode 2. [real build 2026-12-01, v1.0 sprint] |

### `IConsoleManager`

kind **class** · module `Core` · include `HAL/IConsoleManager.h` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `static IConsoleManager& Get()` | KNOWN |  |  |
| `IConsoleVariable* FindConsoleVariable(const TCHAR* Name, bool bTrackFrequentCalls = true) const` | KNOWN |  | Returns nullptr for unknown names (e.g. a cvar renamed in a newer engine): always check. |

### `EConsoleVariableFlags`

kind **enum** · module `Core` · include `HAL/IConsoleManager.h` · class KNOWN · side cpp

> Priority order low->high (KNOWN): Constructor < Scalability < GameSetting < ProjectSetting < SystemSettingsIni < DeviceProfile < ConsoleVariablesIni < Commandline < Code < Console.

| member | conf | python | note |
|---|---|---|---|
| `ECVF_SetByCode` | KNOWN |  |  |
| `ECVF_SetByConsole` | KNOWN |  |  |
| `ECVF_SetByScalability` | KNOWN |  |  |

### `IConsoleVariable`

kind **class** · module `Core` · include `HAL/IConsoleManager.h` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `void Set(const TCHAR* InValue, EConsoleVariableFlags SetBy = ECVF_SetByCode)` | KNOWN |  |  |
| `void Set(int32 InValue, EConsoleVariableFlags SetBy = ECVF_SetByCode)` | KNOWN |  |  |
| `void Set(float InValue, EConsoleVariableFlags SetBy = ECVF_SetByCode)` | KNOWN |  |  |
| `int32 GetInt() const` | KNOWN |  |  |
| `float GetFloat() const` | KNOWN |  |  |
| `FString GetString() const` | KNOWN |  |  |

### `USceneComponent`

kind **class** · module `Engine` · include `Components/SceneComponent.h` · base `UActorComponent` · python `unreal.SceneComponent` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `void SetWorldLocationAndRotation(FVector NewLocation, FRotator NewRotation, bool bSweep = false, FHitResult* OutSweepHitResult = nullptr, ETeleportType Teleport = ETeleportType::None)` | VERIFIED | `set_world_location_and_rotation` | Python name mirrors the K2_ (Blueprint) wrapper; the native C++ overload shown here is what C++ calls (KNOWN signature). |
| `void SetWorldLocationAndRotation(FVector NewLocation, const FQuat& NewRotation, bool bSweep = false, FHitResult* OutSweepHitResult = nullptr, ETeleportType Teleport = ETeleportType::None)` | KNOWN |  | FQuat overload (avoids gimbal issues). |
| `void SetWorldTransform(const FTransform& NewTransform, bool bSweep = false, FHitResult* OutSweepHitResult = nullptr, ETeleportType Teleport = ETeleportType::None)` | VERIFIED | `set_world_transform` | Python name mirrors the K2_ (Blueprint) wrapper; the native C++ overload shown here is what C++ calls (KNOWN signature). |
| `void SetRelativeTransform(const FTransform& NewTransform, bool bSweep = false, FHitResult* OutSweepHitResult = nullptr, ETeleportType Teleport = ETeleportType::None)` | VERIFIED | `set_relative_transform` | Python name mirrors the K2_ (Blueprint) wrapper; the native C++ overload shown here is what C++ calls (KNOWN signature). |
| `void SetRelativeLocation(FVector NewLocation, bool bSweep = false, FHitResult* OutSweepHitResult = nullptr, ETeleportType Teleport = ETeleportType::None)` | VERIFIED | `set_relative_location` | Python name mirrors the K2_ (Blueprint) wrapper; the native C++ overload shown here is what C++ calls (KNOWN signature). |
| `FVector GetRelativeLocation() const` | KNOWN |  | Call form compiled by MSVC against UE 5.8.4 in PC round 11, commit 19dccc9, Shell/SunturnSkelTest.cpp:549 and :603 - Pose->GetRelativeLocation() on a UPoseableMeshComponent* and Component->GetRelativeLocation() on a const USkinnedMeshComponent*, the result used as an FVector (0 errors / 0 warnings). KNOWN, not VERIFIED, only because of the declaring class: the build proves the call on those two classes; that USceneComponent declares it (like the setter SetRelativeLocation) is from memory. The PC report quotes no engine declaration or line. Relative to the attach parent, Unreal units. [real build 2026-11-27, round 11] |
| `void SetRelativeRotation(FRotator NewRotation, bool bSweep = false, FHitResult* OutSweepHitResult = nullptr, ETeleportType Teleport = ETeleportType::None)` | KNOWN |  | Same shape as SetRelativeLocation (Python set_relative_rotation is the K2_ wrapper). compiled with UE 5.8.4 on 2026-11-27 in SunturnSkelTest.cpp (PC round 7), but the report quotes no declaration or line: KNOWN until a line is quoted. [real build 2026-11-27, round 7] |
| `void SetWorldScale3D(FVector NewScale)` | VERIFIED | `set_world_scale3d` |  |
| `void SetRelativeScale3D(FVector NewScale3D)` | VERIFIED | `set_relative_scale3d` |  |
| `void SetVisibility(bool bNewVisibility, bool bPropagateToChildren = false)` | VERIFIED | `set_visibility` |  |
| `void SetHiddenInGame(bool NewHidden, bool bPropagateToChildren = false)` | VERIFIED | `set_hidden_in_game` |  |
| `void SetMobility(EComponentMobility::Type NewMobility)` | VERIFIED | `set_mobility` |  |
| `TEnumAsByte<EComponentMobility::Type> Mobility` | VERIFIED | `mobility` |  |
| `void SetupAttachment(USceneComponent* InParent, FName InSocketName = NAME_None)` | KNOWN |  | Before registration only (constructor, or NewObject before RegisterComponent). |
| `bool AttachToComponent(USceneComponent* Parent, const FAttachmentTransformRules& AttachmentRules, FName SocketName = NAME_None)` | VERIFIED | `attach_to_component` | Python mirror is K2_AttachToComponent (separate rule args). Native takes FAttachmentTransformRules. |
| `FTransform GetComponentTransform() const` | KNOWN |  | Inline accessor (KNOWN). |
| `FVector GetComponentLocation() const` | KNOWN |  |  |
| `FVector GetForwardVector() const` | VERIFIED | `get_forward_vector` |  |
| `bool IsVisible() const` | KNOWN |  | Diagnostics in SunturnSkelTest.cpp (anim mode). compiled with UE 5.8.4 on 2026-11-27 in SunturnSkelTest.cpp (PC round 7), but the report quotes no declaration or line: KNOWN until a line is quoted. [real build 2026-11-27, round 7] |
| `FBoxSphereBounds Bounds` | KNOWN |  | World-space bounds, read-only use (Origin / BoxExtent logged in SunturnSkelTest.cpp). compiled with UE 5.8.4 on 2026-11-27 in SunturnSkelTest.cpp (PC round 7), but the report quotes no declaration or line: KNOWN until a line is quoted. [real build 2026-11-27, round 7] |
| `void SetRelativeLocationAndRotation(FVector NewLocation, const FQuat& NewRotation)` | VERIFIED | `set_relative_location_and_rotation` | The name on SceneComponent is in the Python reference (set_relative_location_and_rotation: the K2_ wrapper, with an FRotator). The native FQuat overload is a VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:1160 - StaffComponent->SetRelativeLocationAndRotation(AnchorLoc, StaffQuat) on a UStaticMeshComponent* with an FVector and a const FQuat. No PC report quotes the engine declaration, so only this call form is declared: two arguments. Not verified: bSweep, OutSweepHitResult and Teleport and their defaults (believed, from memory, the same as SetRelativeLocation's), the FRotator overload (not declared). [real build 2026-12-01, v1.0 sprint] |

### `FAttachmentTransformRules`

kind **struct** · module `Engine` · include `Engine/EngineTypes.h` · python `unreal.AttachmentRule` · class KNOWN · side cpp

> Struct itself is not reflected; its rule enum EAttachmentRule is (python AttachmentRule).

| member | conf | python | note |
|---|---|---|---|
| `static FAttachmentTransformRules KeepRelativeTransform` | KNOWN |  |  |
| `static FAttachmentTransformRules KeepWorldTransform` | KNOWN |  |  |
| `static FAttachmentTransformRules SnapToTargetNotIncludingScale` | KNOWN |  |  |
| `EAttachmentRule::KeepRelative` | VERIFIED | `KEEP_RELATIVE` |  |

### `EComponentMobility`

kind **enum** · module `Engine` · include `Engine/EngineTypes.h` · python `unreal.ComponentMobility` · class VERIFIED · side cpp

> Namespaced enum: parameter type is EComponentMobility::Type.

| member | conf | python | note |
|---|---|---|---|
| `EComponentMobility::Static` | VERIFIED | `STATIC` |  |
| `EComponentMobility::Stationary` | VERIFIED | `STATIONARY` |  |
| `EComponentMobility::Movable` | VERIFIED | `MOVABLE` |  |

### `ECollisionEnabled`

kind **enum** · module `Engine` · include `Engine/EngineTypes.h` · python `unreal.CollisionEnabled` · class VERIFIED · side cpp

> Namespaced enum: ECollisionEnabled::Type.

| member | conf | python | note |
|---|---|---|---|
| `ECollisionEnabled::NoCollision` | VERIFIED | `NO_COLLISION` |  |
| `ECollisionEnabled::QueryOnly` | VERIFIED | `QUERY_ONLY` |  |

### `EEndPlayReason`

kind **enum** · module `Engine` · include `Engine/EngineTypes.h` · python `unreal.EndPlayReason` · class VERIFIED · side cpp

> Namespaced: const EEndPlayReason::Type.

| member | conf | python | note |
|---|---|---|---|
| `EEndPlayReason::Destroyed` | VERIFIED | `DESTROYED` |  |
| `EEndPlayReason::Quit` | VERIFIED | `QUIT` |  |
| `EEndPlayReason::EndPlayInEditor` | VERIFIED | `END_PLAY_IN_EDITOR` |  |

### `UPrimitiveComponent`

kind **class** · module `Engine` · include `Components/PrimitiveComponent.h` · base `USceneComponent` · python `unreal.PrimitiveComponent` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `void SetCastShadow(bool NewCastShadow)` | VERIFIED | `set_cast_shadow` |  |
| `uint8 CastShadow : 1` | VERIFIED | `cast_shadow` |  |
| `void SetCollisionEnabled(ECollisionEnabled::Type NewType)` | VERIFIED | `set_collision_enabled` |  |
| `void SetCollisionProfileName(FName InCollisionProfileName, bool bUpdateOverlaps = true)` | VERIFIED | `set_collision_profile_name` | Use UCollisionProfile::NoCollision_ProfileName or TEXT("NoCollision"). |
| `void SetGenerateOverlapEvents(bool bInGenerateOverlapEvents)` | KNOWN |  | Not in the Python reference as a function (property generate_overlap_events is); KNOWN C++ setter. Optional - only a perf nicety. |
| `void SetMaterial(int32 ElementIndex, UMaterialInterface* Material)` | VERIFIED | `set_material` |  |
| `UMaterialInterface* GetMaterial(int32 ElementIndex) const` | VERIFIED | `get_material` |  |
| `int32 GetNumMaterials() const` | VERIFIED | `get_num_materials` | Round 3: called on a UMeshComponent*, which resolves to UMeshComponent::GetNumMaterials (Components/MeshComponent.h:118, 5.8.4); compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27. [real build 2026-11-27, round 3] |
| `TArray<FName> GetMaterialSlotNames() const` | VERIFIED | `get_material_slot_names` |  |
| `int32 GetMaterialIndex(FName MaterialSlotName) const` | VERIFIED | `get_material_index` |  |
| `virtual UMaterialInstanceDynamic* CreateDynamicMaterialInstance(int32 ElementIndex, UMaterialInterface* SourceMaterial = NULL, FName OptionalName = NAME_None)` | VERIFIED | `create_dynamic_material_instance` | Creates + assigns a MID for that slot. Keep the returned pointer in a UPROPERTY. Real declaration (virtual, default NULL) - Engine/Classes/Components/PrimitiveComponent.h:1629 (5.8.4). Called as Component->CreateDynamicMaterialInstance(Slot, TintMaterial) in SunturnScenery.cpp ApplyTint (commit 6a8f926); compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27. [real build 2026-11-27, round 3] |
| `void SetBoundsScale(float NewBoundsScale = 1.f)` | VERIFIED | `set_bounds_scale` |  |
| `float BoundsScale` | VERIFIED | `bounds_scale` |  |
| `void SetCustomPrimitiveDataFloat(int32 DataIndex, float Value)` | VERIFIED | `set_custom_primitive_data_float` | Per-component material data without a MID (material: ScalarParameter with use_custom_primitive_data). |
| `void SetReceivesDecals(bool bNewReceivesDecals)` | VERIFIED | `set_receives_decals` |  |
| `void SetRenderInMainPass(bool bValue)` | VERIFIED | `set_render_in_main_pass` |  |

### `UMeshComponent`

kind **class** · module `Engine` · include `Components/MeshComponent.h` · base `UPrimitiveComponent` · python `unreal.MeshComponent` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `void SetScalarParameterValueOnMaterials(const FName ParameterName, const float ParameterValue)` | VERIFIED | `set_scalar_parameter_value_on_materials` | Auto-creates MIDs on every slot. |
| `void SetVectorParameterValueOnMaterials(const FName ParameterName, const FVector ParameterValue)` | VERIFIED | `set_vector_parameter_value_on_materials` | Takes FVector, not FLinearColor. |
| `TArray<UMaterialInterface*> GetMaterials() const` | VERIFIED | `get_materials` |  |
| `int32 GetNumMaterials() const` | VERIFIED | `get_num_materials` | Engine/Classes/Components/MeshComponent.h:118 (5.8.4), the UMeshComponent override of the UPrimitiveComponent member (that it overrides a virtual is KNOWN, not quoted). Loop bound in SunturnScenery.cpp ApplyTint; compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27. [real build 2026-11-27, round 3] |

### `UStaticMeshComponent`

kind **class** · module `Engine` · include `Components/StaticMeshComponent.h` · base `UMeshComponent` · python `unreal.StaticMeshComponent` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `bool SetStaticMesh(UStaticMesh* NewMesh)` | VERIFIED | `set_static_mesh` | Fails (returns false) on a registered Static-mobility component: set Movable first. |
| `UStaticMesh* GetStaticMesh() const` | KNOWN |  | StaticMesh member is private in UE5; use the getter. |
| `void SetForcedLodModel(int32 NewForcedLodModel)` | VERIFIED | `set_forced_lod_model` |  |
| `void SetEvaluateWorldPositionOffset(bool NewValue)` | VERIFIED | `set_evaluate_world_position_offset` | Added in 5.1+. |

### `UInstancedStaticMeshComponent`

kind **class** · module `Engine` · include `Components/InstancedStaticMeshComponent.h` · base `UStaticMeshComponent` · python `unreal.InstancedStaticMeshComponent` · class VERIFIED · side cpp

> Transforms are component-local unless bWorldSpace=true.

| member | conf | python | note |
|---|---|---|---|
| `int32 AddInstance(const FTransform& InstanceTransform, bool bWorldSpace = false)` | VERIFIED | `add_instance` | bWorldSpace parameter added in UE 5.0 (AddInstanceWorldSpace in 4.x). |
| `TArray<int32> AddInstances(const TArray<FTransform>& InstanceTransforms, bool bShouldReturnIndices, bool bWorldSpace = false, bool bUpdateNavigation = true)` | VERIFIED | `add_instances` | bUpdateNavigation is a late addition: call with 2 or 3 arguments only. |
| `bool UpdateInstanceTransform(int32 InstanceIndex, const FTransform& NewInstanceTransform, bool bWorldSpace = false, bool bMarkRenderStateDirty = false, bool bTeleport = false)` | VERIFIED | `update_instance_transform` | Pass bMarkRenderStateDirty=true on the LAST update of the frame (or call MarkRenderStateDirty once). |
| `bool BatchUpdateInstancesTransforms(int32 StartInstanceIndex, const TArray<FTransform>& NewInstancesTransforms, bool bWorldSpace = false, bool bMarkRenderStateDirty = false, bool bTeleport = false)` | VERIFIED | `batch_update_instances_transforms` |  |
| `void ClearInstances()` | VERIFIED | `clear_instances` |  |
| `int32 GetInstanceCount() const` | VERIFIED | `get_instance_count` |  |
| `bool RemoveInstance(int32 InstanceIndex)` | VERIFIED | `remove_instance` | Indices of later instances shift. Prefer hide-by-scale-0 or rebuild. |
| `void SetNumCustomDataFloats(int32 InNumCustomDataFloats)` | VERIFIED | `set_num_custom_data_floats` | Call BEFORE adding instances. |
| `bool SetCustomDataValue(int32 InstanceIndex, int32 CustomDataIndex, float CustomDataValue, bool bMarkRenderStateDirty = false)` | VERIFIED | `set_custom_data_value` | Material reads it with PerInstanceCustomData (data_index). |
| `int32 NumCustomDataFloats` | VERIFIED | `num_custom_data_floats` |  |
| `void SetCullDistances(int32 StartCullDistance, int32 EndCullDistance)` | VERIFIED | `set_cull_distances` |  |

### `EBoneSpaces` (new)

kind **enum** · module `Engine` · include `Components/SkinnedMeshComponent.h` · class VERIFIED · side cpp

> namespace EBoneSpaces { enum Type : int { WorldSpace, ComponentSpace /* LocalSpace commented out */ }; } - Engine/Classes/Components/SkinnedMeshComponent.h:135-147 (5.8.4). There is NO parent-space (LocalSpace) enumerator: parent-relative posing goes through UPoseableMeshComponent::BoneSpaceTransforms, not through SetBoneTransformByName. docs/handoff/pc_runs/2026-11-27/REPORT.md, Round 7. [real build 2026-11-27, round 7]

| member | conf | python | note |
|---|---|---|---|
| `EBoneSpaces::WorldSpace` | VERIFIED |  | SkinnedMeshComponent.h:135-147 (5.8.4); default of GetBoneLocation. [real build 2026-11-27, round 7] |
| `EBoneSpaces::ComponentSpace` | VERIFIED |  | SkinnedMeshComponent.h:135-147 (5.8.4). [real build 2026-11-27, round 7] |

### `USkinnedMeshComponent` (new)

kind **class** · module `Engine` · include `Components/SkinnedMeshComponent.h` · base `UMeshComponent` · python `unreal.SkinnedMeshComponent` · class VERIFIED · side cpp

> Base of UPoseableMeshComponent (PoseableMeshComponent.h:17) and USkeletalMeshComponent. The base UMeshComponent is KNOWN (not quoted by the report; the compiled calls SetMobility / SetupAttachment / SetRelative* / RegisterComponent on a USkinnedMeshComponent* in SunturnSkelTest.cpp prove it is a USceneComponent). The header only forward-declares USkinnedAsset in the stubs (stricter model). docs/handoff/pc_runs/2026-11-27/REPORT.md, Round 7. [real build 2026-11-27, round 7]

| member | conf | python | note |
|---|---|---|---|
| `virtual void SetSkinnedAssetAndUpdate(USkinnedAsset* InSkinnedAsset, bool bReinitPose = true)` | VERIFIED |  | Engine/Classes/Components/SkinnedMeshComponent.h:1208 (5.8.4); called with a USkeletalMesh* after RegisterComponent in SunturnSkelTest.cpp; compiled with UE 5.8.4 on 2026-11-27 (PC round 7). Parameter name InSkinnedAsset is ours (the report quotes the type only). [real build 2026-11-27, round 7] |
| `USkinnedAsset* GetSkinnedAsset() const` | VERIFIED |  | SkinnedMeshComponent.h:1223 (5.8.4); compiled with UE 5.8.4 on 2026-11-27 (PC round 7). [real build 2026-11-27, round 7] |
| `FVector GetBoneLocation(FName BoneName, EBoneSpaces::Type Space = EBoneSpaces::WorldSpace) const` | VERIFIED |  | SkinnedMeshComponent.h:2014 (5.8.4); world space, cm, by default. compiled with UE 5.8.4 on 2026-11-27 (PC round 7). Parameter name BoneName is ours. [real build 2026-11-27, round 7] |
| `void ShowMaterialSection(int32 MaterialID, int32 SectionIndex, bool bShow, int32 LODIndex)` | VERIFIED |  | Real declaration: ENGINE_API void USkinnedMeshComponent::ShowMaterialSection(int32 MaterialID, int32 SectionIndex, bool bShow, int32 LODIndex) - Engine/Classes/Components/SkinnedMeshComponent.h:2181 (5.8.4), quoted by the PC report (motion1/REPORT.md section 6). The implementation (SkinnedMeshComponent.cpp:4035-4068) hides by MATERIAL index (MaterialID); SectionIndex is only used to route through the LOD's LODMaterialMap when one exists. Works on a UPoseableMeshComponent. Compiled by MSVC against UE 5.8.4 in PC round 11, commit 19dccc9, Shell/SunturnSkelTest.cpp:403 - Component->ShowMaterialSection(MaterialIndex, MaterialIndex, false, 0), hiding the bag_* slots (0 errors / 0 warnings). [real build 2026-11-27, round 11] |
| `void ShowAllMaterialSections(int32 LODIndex)` | KNOWN |  | Engine/Classes/Components/SkinnedMeshComponent.h:2185 (5.8.4): the PC report (motion1/REPORT.md section 6) quotes the name, the parameter list and the line; the return type void is ours (not quoted). Not called by the shell. [real build 2026-11-27, round 11] |
| `void SetSkeletalMesh(USkeletalMesh* NewMesh, bool bReinitPose = true)` | UNSURE, **DEPRECATED 5.1** |  | UE_DEPRECATED(5.1) on USkinnedMeshComponent - SkinnedMeshComponent.h:1184 (5.8.4). Parameter list NOT quoted (written from memory), so it is UNSURE and the stubs do not declare it at all. Use SetSkinnedAssetAndUpdate. (USkeletalMeshComponent has its own SetSkeletalMesh, not recorded here.) [real build 2026-11-27, round 7] |

### `UPoseableMeshComponent` (new)

kind **class** · module `Engine` · include `Components/PoseableMeshComponent.h` · base `USkinnedMeshComponent` · python `unreal.PoseableMeshComponent` · class VERIFIED · side cpp

> class UPoseableMeshComponent : public USkinnedMeshComponent - Engine/Classes/Components/PoseableMeshComponent.h:17 (5.8.4). Code-driven bones without any editor-made asset (B2): SetSkinnedAssetAndUpdate(mesh); each frame write all parent-relative transforms into BoneSpaceTransforms (reference pose from GetSkinnedAsset()->GetRefSkeleton().GetRefBonePose()), then MarkRefreshTransformDirty(). 80 bones + 5 rotations cost 7.2-8.4 us per frame on the game thread; skin follows without stray vertices. docs/handoff/pc_runs/2026-11-27/REPORT.md, Round 7. [real build 2026-11-27, round 7] PC round 11 (motion1/REPORT.md): the core's 111-joint pose written every frame against the mesh's own parents (112 bones: Interchange adds the FBX armature node as an extra root bone carrying scale 100) costs about 10 us per frame; no exploded vertices; a negative relative scale (X = -1) on the component renders correctly on 5.8.4 (winding, normals, shadows), so mirroring needs no mirrored skeleton asset. ShowMaterialSection (USkinnedMeshComponent) works on it. [real build 2026-11-27, round 11]

| member | conf | python | note |
|---|---|---|---|
| `TArray<FTransform> BoneSpaceTransforms` | VERIFIED |  | PoseableMeshComponent.h:28 (5.8.4): parent-relative, rig order (index = FReferenceSkeleton bone index). Public only in practice: declared right after GENERATED_UCLASS_BODY() with no access specifier (fragile: an engine update could make it private). Written element-wise in SunturnSkelTest.cpp; compiled with UE 5.8.4 on 2026-11-27 (PC round 7). [real build 2026-11-27, round 7] |
| `void SetBoneTransformByName(FName BoneName, const FTransform& InTransform, EBoneSpaces::Type BoneSpace)` | VERIFIED |  | PoseableMeshComponent.h:34 (5.8.4), declaration quoted by the report (parameter names are ours). Only WorldSpace / ComponentSpace exist (no LocalSpace). Not called by the shell. [real build 2026-11-27, round 7] |
| `void SetBoneLocationByName(FName BoneName, FVector InLocation, EBoneSpaces::Type BoneSpace)` | UNSURE |  | Exists - PoseableMeshComponent.h:37-43 (Location / Rotation / Scale variants of SetBoneTransformByName); parameter list NOT quoted (from memory): not declared in the stubs. [real build 2026-11-27, round 7] |
| `void SetBoneRotationByName(FName BoneName, FRotator InRotation, EBoneSpaces::Type BoneSpace)` | UNSURE |  | Exists - PoseableMeshComponent.h:37-43; parameter list NOT quoted (from memory): not declared. [real build 2026-11-27, round 7] |
| `void SetBoneScaleByName(FName BoneName, FVector InScale3D, EBoneSpaces::Type BoneSpace)` | UNSURE |  | Exists - PoseableMeshComponent.h:37-43; parameter list NOT quoted (from memory): not declared. [real build 2026-11-27, round 7] |
| `void RefreshBoneTransforms(FActorComponentTickFunction* TickFunction = NULL)` | VERIFIED |  | PoseableMeshComponent.h:64 (5.8.4), as quoted (an override in the engine; parameter name ours). Not called by the shell: MarkRefreshTransformDirty() is enough. [real build 2026-11-27, round 7] |
| `void MarkRefreshTransformDirty()` | VERIFIED |  | PoseableMeshComponent.h:77 (5.8.4); called after writing BoneSpaceTransforms; compiled with UE 5.8.4 on 2026-11-27 (PC round 7). [real build 2026-11-27, round 7] |

### `USkeletalMeshComponent` (new)

kind **class** · module `Engine` · include `Components/SkeletalMeshComponent.h` · base `USkinnedMeshComponent` · python `unreal.SkeletalMeshComponent` · class VERIFIED · side cpp

> Engine/Classes/Components/SkeletalMeshComponent.h (5.8.4). Base USkinnedMeshComponent is KNOWN (implied by the compiled assignment of NewObject<USkeletalMeshComponent> to a USkinnedMeshComponent* in SunturnSkelTest.cpp, not quoted). PlayAnimation plays an asset through the single-node instance without an Animation Blueprint (B3), but engine clips on the Tripo mesh are not usable yet (name-matched Manny clips wreck the mesh; retargeted clips collapse it to ~1/100 translation scale). Recommendation of the round: core-posed bones (UPoseableMeshComponent) as the main path. docs/handoff/pc_runs/2026-11-27/REPORT.md, Round 7. [real build 2026-11-27, round 7]

| member | conf | python | note |
|---|---|---|---|
| `void PlayAnimation(UAnimationAsset* NewAnimToPlay, bool bLooping)` | VERIFIED |  | SkeletalMeshComponent.h:1258 (5.8.4); compiled with UE 5.8.4 on 2026-11-27 (PC round 7) (anim mode). [real build 2026-11-27, round 7] |
| `void SetAnimationMode(EAnimationMode::Type InAnimationMode, bool bForceInitAnimScriptInstance = true)` | UNSURE |  | Exists - SkeletalMeshComponent.h:1246 (5.8.4); the report gives the line but not the parameter list (this one is from memory), and EAnimationMode is not recorded: not declared in the stubs. [real build 2026-11-27, round 7] |
| `void SetAnimation(UAnimationAsset* NewAnimToPlay)` | UNSURE |  | Exists - SkeletalMeshComponent.h:1267 (5.8.4); parameter list not quoted (from memory): not declared. [real build 2026-11-27, round 7] |
| `void Play(bool bLooping)` | KNOWN |  | SkeletalMeshComponent.h:1276 (5.8.4): the report quotes 'Play(bool)'; the return type void and the parameter name are ours. Not called by the shell. [real build 2026-11-27, round 7] |

### `UStaticMesh`

kind **class** · module `Engine` · include `Engine/StaticMesh.h` · base `UStreamableRenderAsset` · python `unreal.StaticMesh` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `const TArray<FStaticMaterial>& GetStaticMaterials() const` | KNOWN |  | Non-UFUNCTION accessor (4.27+); StaticMaterials member is private. Python: static_materials property. |
| `TArray<FStaticMaterial> StaticMaterials` | VERIFIED | `static_materials` | Private in C++ since 4.27 - use GetStaticMaterials(). |
| `FBoxSphereBounds GetBounds() const` | VERIFIED | `get_bounds` |  |
| `FBox GetBoundingBox() const` | VERIFIED | `get_bounding_box` |  |
| `int32 GetMaterialIndex(FName MaterialSlotName) const` | VERIFIED | `get_material_index` |  |
| `UMaterialInterface* GetMaterial(int32 MaterialIndex) const` | VERIFIED | `get_material` |  |
| `int32 GetNumTriangles(int32 LODIndex) const` | VERIFIED | `get_num_triangles` |  |

### `FStaticMaterial`

kind **struct** · module `Engine` · include `Engine/StaticMesh.h` · python `unreal.StaticMaterial` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `TObjectPtr<UMaterialInterface> MaterialInterface` | VERIFIED | `material_interface` |  |
| `FName MaterialSlotName` | VERIFIED | `material_slot_name` |  |
| `FName ImportedMaterialSlotName` | VERIFIED | `imported_material_slot_name` |  |

### `USkinnedAsset` (new)

kind **class** · module `Engine` · include `Engine/SkinnedAsset.h` · base `UStreamableRenderAsset` · python `unreal.SkinnedAsset` · class VERIFIED · side cpp

> Engine/Classes/Engine/SkinnedAsset.h (5.8.4). Base UStreamableRenderAsset is KNOWN (not quoted). docs/handoff/pc_runs/2026-11-27/REPORT.md, Round 7. [real build 2026-11-27, round 7]

| member | conf | python | note |
|---|---|---|---|
| `virtual const FReferenceSkeleton& GetRefSkeleton() const` | VERIFIED |  | Engine/Classes/Engine/SkinnedAsset.h:57 (5.8.4); called on a USkeletalMesh* and on GetSkinnedAsset(); compiled with UE 5.8.4 on 2026-11-27 (PC round 7). Include ReferenceSkeleton.h to use the result. [real build 2026-11-27, round 7] |
| `virtual const USkeleton* GetSkeleton() const` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:440 - SkinnedAsset->GetSkeleton() on a const USkinnedAsset*, the result kept in a const USkeleton* and dereferenced (SunturnBody.cpp includes Animation/Skeleton.h); the stubs forward-declare USkeleton in Engine/SkinnedAsset.h, like Animation/AnimationAsset.h, and the lint's result-include rule asks for Animation/Skeleton.h. No PC report quotes the engine declaration, so only this call form is declared: the const overload. Not verified: the non-const overload, 'virtual' (from memory), whether the engine's SkinnedAsset.h provides USkeleton. [real build 2026-12-01, v1.0 sprint] |

### `USkeletalMesh` (new)

kind **class** · module `Engine` · include `Engine/SkeletalMesh.h` · base `USkinnedAsset` · python `unreal.SkeletalMesh` · class KNOWN · side cpp

> Header Engine/SkeletalMesh.h compiled in SunturnSkelTest.cpp (PC round 7). Derives from USkinnedAsset: proven by the compiled implicit conversion USkeletalMesh* -> USkinnedAsset* (SetSkinnedAssetAndUpdate(Mesh, true)) and by Mesh->GetRefSkeleton(); direct base not quoted (KNOWN). No member of its own recorded. Import: a skinned FBX through Interchange gives <name> SkeletalMesh + <name>_Skeleton + <name>_PhysicsAsset; the Tripo test woman arrives 100 cm tall, pivot at the feet, Z up, facing +-X (needs yaw 90 and scale 1.66 in the shell). docs/handoff/pc_runs/2026-11-27/REPORT.md, Round 7. [real build 2026-11-27, round 7]

| member | conf | python | note |
|---|---|---|---|
| (no member recorded) | | | |

### `FReferenceSkeleton` (new)

kind **struct** · module `Engine` · include `ReferenceSkeleton.h` · class VERIFIED · side cpp

> struct FReferenceSkeleton - Engine/Public/ReferenceSkeleton.h:99 (5.8.4). Not reflected. Parameter names below are ours (the report quotes types). docs/handoff/pc_runs/2026-11-27/REPORT.md, Round 7. [real build 2026-11-27, round 7]

| member | conf | python | note |
|---|---|---|---|
| `int32 GetNum() const` | VERIFIED |  | ReferenceSkeleton.h:245 (5.8.4); compiled with UE 5.8.4 on 2026-11-27 (PC round 7). [real build 2026-11-27, round 7] |
| `const TArray<FTransform>& GetRefBonePose() const` | VERIFIED |  | ReferenceSkeleton.h:267 (5.8.4): parent-relative reference pose, rig order; compiled with UE 5.8.4 on 2026-11-27 (PC round 7). [real build 2026-11-27, round 7] |
| `int32 FindBoneIndex(const FName& BoneName) const` | VERIFIED |  | ReferenceSkeleton.h:315 (5.8.4); INDEX_NONE when absent; compiled with UE 5.8.4 on 2026-11-27 (PC round 7). [real build 2026-11-27, round 7] |
| `FName GetBoneName(const int32 BoneIndex) const` | VERIFIED |  | ReferenceSkeleton.h:346 (5.8.4); compiled with UE 5.8.4 on 2026-11-27 (PC round 7). [real build 2026-11-27, round 7] |
| `int32 GetParentIndex(const int32 BoneIndex) const` | VERIFIED |  | ReferenceSkeleton.h:351 (5.8.4), declaration quoted by the report; not called by the shell. [real build 2026-11-27, round 7] |

### `UAnimationAsset` (new)

kind **class** · module `Engine` · include `Animation/AnimationAsset.h` · base `UObject` · python `unreal.AnimationAsset` · class VERIFIED · side cpp

> Engine/Classes/Animation/AnimationAsset.h (5.8.4). Base UObject is KNOWN (the engine class also implements interfaces, not modelled). LESSON of the first Round 7 build: this header only forward-declares USkeleton, so using the result of GetSkeleton() without #include "Animation/Skeleton.h" fails with C2027 "use of undefined type 'USkeleton'" (plus a follow-on C7595 printf-check error). The stubs forward-declare it too and the lint (result-include) names the missing include. docs/handoff/pc_runs/2026-11-27/REPORT.md, Round 7. [real build 2026-11-27, round 7]

| member | conf | python | note |
|---|---|---|---|
| `USkeleton* GetSkeleton() const` | VERIFIED |  | Animation/AnimationAsset.h:1187 (5.8.4); returns a type this header only forward-declares: include Animation/Skeleton.h before dereferencing it. compiled with UE 5.8.4 on 2026-11-27 (PC round 7) after the include fix. [real build 2026-11-27, round 7] |
| `virtual float GetPlayLength() const` | VERIFIED | `get_play_length` | Python AnimationAsset.get_play_length() -> float (5.8 reference, read 2026-12-01). Compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:509 and :657 - Seq->GetPlayLength() on a const UAnimSequence*, the result widened to double (FMath::Max(1e-3, double(...))) and stored in a float. 'virtual' and the C++ float (Python shows float for double too) are from memory. [real build 2026-12-01, v1.0 sprint] |

### `FAnimExtractContext` (new)

kind **struct** · module `Engine` · include `Animation/AnimationAsset.h` · class KNOWN · side cpp

> Utility struct for sampling an animation asset at a time. Not reflected. Header Animation/AnimationAsset.h, module Engine (/Engine/Source/Runtime/Engine/Classes/Animation/AnimationAsset.h), from Epic's API reference (FAnimExtractContext, read through a web search index on 2026-12-01: the page itself is script-rendered); the real build reached it through Animation/AnimSequence.h, the only animation header SunturnBody.cpp includes besides Animation/Skeleton.h. [real build 2026-12-01, v1.0 sprint]

| member | conf | python | note |
|---|---|---|---|
| `FAnimExtractContext(double InCurrentTime, bool InbExtractRootMotion)` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:523 - FAnimExtractContext Ctx(SampleT, false): the sample time in seconds (a double) and no root motion. No PC report quotes the engine declaration, so only this call form is declared: exactly these two arguments, the time exactly a double (the stub's constructor takes stub_detail::exactly<double>, gen_stubs.py EXACT_MEMBERS: a float or an int time does not convert). From Epic's API reference (read through a web search index on 2026-12-01): the double constructor has two further parameters, FDeltaTimeRecord InDeltaTimeRecord and bool InbLooping (defaults not shown; the two-argument call shows they have them): not declared. KNOWN and not declared: a float-time constructor, FAnimExtractContext(float InCurrentTime, ...). The older reference (UE4 / 5.0, when CurrentTime was a float) lists (float) and (float, bool); the review of the safety net repair (2026-12-01) read the current page as listing a float-time constructor beside the double one, while the search index used by the repair shows only the double one. Whether 5.8.4 still has it, or deprecates it, is a question for the next PC round; no build has used it, so a float time fails here (self-test anim-extract-float-time-not-in-facts). [real build 2026-12-01, v1.0 sprint] |
| `bool bLooping` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:524 - Ctx.bLooping = bLoop: a public bool member written after construction. No PC report quotes the engine declaration, so only this call form is declared. Not verified: its effect on sampling past the end (the shell wraps the time itself). [real build 2026-12-01, v1.0 sprint] |

### `UAnimSequenceBase` (new)

kind **class** · module `Engine` · include `Animation/AnimSequenceBase.h` · base `UAnimationAsset` · python `unreal.AnimSequenceBase` · class VERIFIED · side cpp

> Python page unreal.AnimSequenceBase (5.8 reference, read 2026-12-01): Bases AnimationAsset; C++ Source Module Engine, File AnimSequenceBase.h. Recorded only as the base of UAnimSequence: no member of its own (GetPlayLength is declared on UAnimationAsset here, as the Python reference lists it). [real build 2026-12-01, v1.0 sprint]

| member | conf | python | note |
|---|---|---|---|
| (no member recorded) | | | |

### `UAnimSequence` (new)

kind **class** · module `Engine` · include `Animation/AnimSequence.h` · base `UAnimSequenceBase` · python `unreal.AnimSequence` · class VERIFIED · side cpp

> Python page unreal.AnimSequence (5.8 reference, read 2026-12-01): Bases AnimSequenceBase; C++ Source Module Engine, File AnimSequence.h. The header (#include "Animation/AnimSequence.h", SunturnBody.cpp line 8 and SunturnAssetLibrary.cpp line 5) and the class were compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnAssetLibrary.cpp:579 and Shell/SunturnBody.cpp:318 - LoadObject<UAnimSequence>(nullptr, Path, nullptr, LOAD_NoWarn \| LOAD_Quiet), kept in a UPROPERTY TMap<FString, TObjectPtr<UAnimSequence>> of the asset library, and TWeakObjectPtr<UAnimSequence> in the body's player. The clips are Lale's, imported on the PC under /Game/Sunturn/Gen/Body/<id>/Anims/Anim_Lale_<Clip>. [real build 2026-12-01, v1.0 sprint]

| member | conf | python | note |
|---|---|---|---|
| `void GetBoneTransform(FTransform& OutAtom, FSkeletonPoseBoneIndex BoneIndex, const FAnimExtractContext& ExtractionContext, bool bUseRawData) const` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:534 - Seq->GetBoneTransform(Atom, FSkeletonPoseBoneIndex(Index), Ctx, false) on a const UAnimSequence*: the out-transform (filled with the reference pose first), the bone's index in USkeleton order, the extract context, the compressed data. No PC report quotes the engine declaration, so only this call form is declared. Not verified: other overloads (a track-index form existed in earlier 5.x releases, from memory), what the out-transform holds for a bone the clip has no track for (the shell fills the reference pose first), whether the build warned about it. [real build 2026-12-01, v1.0 sprint] |

### `FSkeletonPoseBoneIndex` (new)

kind **struct** · module `Engine` · include `BoneIndices.h` · class VERIFIED · side cpp

> A bone index in USkeleton order (not the mesh's). Not reflected. The header was compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:534 - FSkeletonPoseBoneIndex(BodyMap.SkelBoneOf[M]) passed to UAnimSequence::GetBoneTransform (the include is SunturnBody.cpp line 10). Module Engine (Runtime/Engine/Public/BoneIndices.h, from memory; Build.cs lists Engine and the build found the header). [real build 2026-12-01, v1.0 sprint]

| member | conf | python | note |
|---|---|---|---|
| `explicit FSkeletonPoseBoneIndex(int32 InBoneIndex)` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:534 - FSkeletonPoseBoneIndex(BodyMap.SkelBoneOf[M]) with one int32 (from FReferenceSkeleton::FindBoneIndex on the USkeleton's reference skeleton), written as an explicit construction. No PC report quotes the engine declaration, so only this call form is declared ('explicit' is ours: it accepts nothing the shell's form needs). Not verified: the base class (believed, from memory, FBoneIndexBase), any other member. [real build 2026-12-01, v1.0 sprint] |

### `USkeleton` (new)

kind **class** · module `Engine` · include `Animation/Skeleton.h` · base `UObject` · python `unreal.Skeleton` · class KNOWN · side cpp

> Header Animation/Skeleton.h: the include fix of the first Round 7 build (C2027 without it); compiled with UE 5.8.4 on 2026-11-27. Base UObject KNOWN (the engine class also implements interfaces). No member of its own recorded in round 7 (the shell only called UObject::GetPathName on it); the v1.0 sprint added GetReferenceSkeleton() const. Python: Skeleton.compatible_skeletons is read/write (see unreal.Skeleton (python)). docs/handoff/pc_runs/2026-11-27/REPORT.md, Round 7. [real build 2026-11-27, round 7]

| member | conf | python | note |
|---|---|---|---|
| `const FReferenceSkeleton& GetReferenceSkeleton() const` | VERIFIED |  | VERIFIED call form: compiled by MSVC against UE 5.8.4 in the v1.0 sprint (editor build and Shipping package, 2026-12-01), commit a7e4c95, Shell/SunturnBody.cpp:442 - Skel->GetReferenceSkeleton() on a const USkeleton*, bound to a const FReferenceSkeleton&, then FindBoneIndex on it (the skeleton's bone order, which UAnimSequence sampling uses). No PC report quotes the engine declaration, so only this call form is declared; the stubs forward-declare FReferenceSkeleton in Animation/Skeleton.h (include ReferenceSkeleton.h, as SunturnBody.cpp does). Not verified: whether the engine's Skeleton.h provides FReferenceSkeleton itself. [real build 2026-12-01, v1.0 sprint] |

### `UMaterialInterface`

kind **class** · module `Engine` · include `Materials/MaterialInterface.h` · base `UObject` · python `unreal.MaterialInterface` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `UMaterial* GetBaseMaterial()` | VERIFIED | `get_base_material` |  |
| `EBlendMode GetBlendMode() const` | VERIFIED | `get_blend_mode` |  |
| `virtual void GetAllScalarParameterInfo(TArray<FMaterialParameterInfo>& OutParameterInfo, TArray<FGuid>& OutParameterIds) const` | UNSURE |  | Believed present through 5.x. Fallbacks in order: names from gen_manifest.json (editor wrote them, VERIFIED API); iterate UMaterialInstance::ScalarParameterValues (VERIFIED). |
| `virtual void GetAllVectorParameterInfo(TArray<FMaterialParameterInfo>& OutParameterInfo, TArray<FGuid>& OutParameterIds) const` | UNSURE |  |  |
| `virtual void GetAllTextureParameterInfo(TArray<FMaterialParameterInfo>& OutParameterInfo, TArray<FGuid>& OutParameterIds) const` | UNSURE |  |  |

### `FMaterialParameterInfo`

kind **struct** · module `Engine` · include `Materials/MaterialParameters.h` · python `unreal.MaterialParameterInfo` · class VERIFIED · side cpp

> Python file MaterialParameters.h; C++ include path Materials/MaterialParameters.h is UNSURE but it is included by MaterialInstance.h.

| member | conf | python | note |
|---|---|---|---|
| `FName Name` | VERIFIED | `name` |  |
| `TEnumAsByte<EMaterialParameterAssociation> Association` | VERIFIED | `association` |  |
| `int32 Index` | VERIFIED | `index` |  |

### `UMaterialInstance`

kind **class** · module `Engine` · include `Materials/MaterialInstance.h` · base `UMaterialInterface` · python `unreal.MaterialInstance` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `TObjectPtr<UMaterialInterface> Parent` | VERIFIED | `parent` |  |
| `TArray<FScalarParameterValue> ScalarParameterValues` | VERIFIED | `scalar_parameter_values` | Overridden scalars only (what Interchange set). VERIFIED runtime discovery path. |
| `TArray<FVectorParameterValue> VectorParameterValues` | VERIFIED | `vector_parameter_values` |  |
| `TArray<FTextureParameterValue> TextureParameterValues` | VERIFIED | `texture_parameter_values` |  |

### `FScalarParameterValue`

kind **struct** · module `Engine` · include `Materials/MaterialInstance.h` · python `unreal.ScalarParameterValue` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `FMaterialParameterInfo ParameterInfo` | VERIFIED | `parameter_info` |  |
| `float ParameterValue` | VERIFIED | `parameter_value` |  |

### `FVectorParameterValue`

kind **struct** · module `Engine` · include `Materials/MaterialInstance.h` · python `unreal.VectorParameterValue` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `FMaterialParameterInfo ParameterInfo` | VERIFIED | `parameter_info` |  |
| `FLinearColor ParameterValue` | VERIFIED | `parameter_value` |  |

### `UMaterialInstanceDynamic`

kind **class** · module `Engine` · include `Materials/MaterialInstanceDynamic.h` · base `UMaterialInstance` · python `unreal.MaterialInstanceDynamic` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `static UMaterialInstanceDynamic* Create(UMaterialInterface* ParentMaterial, UObject* InOuter)` | KNOWN |  | Not reflected (KNOWN). Outer = the owning actor/component. |
| `void SetScalarParameterValue(FName ParameterName, float Value)` | VERIFIED | `set_scalar_parameter_value` | Silently ignored if the name does not exist. Real declaration: ENGINE_API void SetScalarParameterValue(FName ParameterName, float Value) - Engine/Public/Materials/MaterialInstanceDynamic.h:24 (5.8.4), quoted by the PC report (kf1/REPORT.md section 8). Compiled by MSVC against UE 5.8.4 in PC round 9, commit e4f322c, Shell/SunturnScenery.cpp:143 (EmissiveStrength on a slot's dynamic instance). A/B in round 9: no visible effect on the importer's translucent glass slots (parent MI_Default_Blend); a small measurable colour change on an opaque slot. [real build 2026-11-27, round 9] |
| `void SetVectorParameterValue(FName ParameterName, FLinearColor Value)` | VERIFIED | `set_vector_parameter_value` | Real parameter types (FName, FLinearColor) by value - Engine/Public/Materials/MaterialInstanceDynamic.h:109 (5.8.4; parameter names not quoted). Called with the tint colour on the dynamic instance of tint_opaque (parameter BaseColor) in SunturnScenery.cpp; compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27. [real build 2026-11-27, round 3] |
| `void SetTextureParameterValue(FName ParameterName, UTexture* Value)` | VERIFIED | `set_texture_parameter_value` |  |
| `float K2_GetScalarParameterValue(FName ParameterName)` | VERIFIED | `get_scalar_parameter_value` | C++ name has K2_ prefix; returns 0 if missing (cannot distinguish missing). |
| `FLinearColor K2_GetVectorParameterValue(FName ParameterName)` | VERIFIED | `get_vector_parameter_value` |  |

### `UTexture2D`

kind **class** · module `Engine` · include `Engine/Texture2D.h` · base `UTexture` · python `unreal.Texture2D` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `int32 GetSizeX() const` | KNOWN |  | Python blueprint_get_size_x is Blueprint_GetSizeX. |
| `int32 GetSizeY() const` | KNOWN |  |  |
| `FTextureResource* GetResource()` | KNOWN |  | UE5 accessor (4.x had a public Resource member). |

### `FImageUtils`

kind **class** · module `Engine` · include `ImageUtils.h` · class KNOWN · side cpp

| member | conf | python | note |
|---|---|---|---|
| `static UTexture2D* ImportFileAsTexture2D(const FString& Filename)` | UNSURE |  | Runtime PNG/JPG load without import. Fallback: textures imported by the editor script (manifest). |

### `ULightComponentBase`

kind **class** · module `Engine` · include `Components/LightComponentBase.h` · base `USceneComponent` · python `unreal.LightComponentBase` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `float Intensity` | VERIFIED | `intensity` |  |
| `FColor LightColor` | VERIFIED | `light_color` | Stored as FColor (8-bit sRGB)! |
| `void SetCastShadows(bool bNewValue)` | VERIFIED | `set_cast_shadows` |  |
| `uint32 CastShadows : 1` | VERIFIED | `cast_shadows` |  |
| `void SetCastVolumetricShadow(bool bNewValue)` | VERIFIED | `set_cast_volumetric_shadow` |  |
| `void SetAffectGlobalIllumination(bool bNewValue)` | VERIFIED | `set_affect_global_illumination` |  |
| `float IndirectLightingIntensity` | VERIFIED | `indirect_lighting_intensity` |  |
| `float VolumetricScatteringIntensity` | VERIFIED | `volumetric_scattering_intensity` |  |
| `FLinearColor GetLightColor() const` | VERIFIED | `get_light_color` |  |

### `ULightComponent`

kind **class** · module `Engine` · include `Components/LightComponent.h` · base `ULightComponentBase` · python `unreal.LightComponent` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `void SetIntensity(float NewIntensity)` | VERIFIED | `set_intensity` |  |
| `void SetLightColor(FLinearColor NewLightColor, bool bSRGB = true)` | VERIFIED | `set_light_color` | bSRGB=true: the linear colour is converted to sRGB FColor for storage. Pass linear colours with the default. |
| `void SetTemperature(float NewTemperature)` | VERIFIED | `set_temperature` | Kelvin; only used when bUseTemperature. |
| `void SetUseTemperature(bool bNewValue)` | VERIFIED | `set_use_temperature` |  |
| `uint32 bUseTemperature : 1` | VERIFIED | `use_temperature` |  |
| `void SetVolumetricScatteringIntensity(float NewIntensity)` | VERIFIED | `set_volumetric_scattering_intensity` | Real declaration: ENGINE_API void SetVolumetricScatteringIntensity(float NewIntensity) - Engine/Classes/Components/LightComponent.h:292 (5.8.4), quoted by the PC report (kf1/REPORT.md section 8). Declared on ULightComponent, so point and spot lights have it too. Default 1.0 (LightComponent.cpp:438); the field is ULightComponentBase::VolumetricScatteringIntensity (LightComponentBase.h:120). Compiled by MSVC against UE 5.8.4 in PC round 9, commit e4f322c, Shell/SunturnSkyRig.cpp:228 and :238 (directional lights) and Shell/SunturnScenery.cpp:422 (point and spot lights). Round 9: no visible halo around the lantern at 0.3 or at 1.0. [real build 2026-11-27, round 9] |
| `void SetIndirectLightingIntensity(float NewIntensity)` | VERIFIED | `set_indirect_lighting_intensity` |  |
| `void SetEnableLightShaftBloom(bool bNewValue)` | VERIFIED | `set_enable_light_shaft_bloom` |  |
| `void SetBloomScale(float NewValue)` | VERIFIED | `set_bloom_scale` |  |
| `void SetBloomThreshold(float NewValue)` | VERIFIED | `set_bloom_threshold` |  |
| `void SetBloomTint(FColor NewValue)` | VERIFIED | `set_bloom_tint` | FColor! |
| `void SetSpecularScale(float NewValue)` | VERIFIED | `set_specular_scale` |  |
| `void SetShadowBias(float NewValue)` | VERIFIED | `set_shadow_bias` |  |
| `void SetMaxDrawDistance(float NewValue)` | VERIFIED | `set_max_draw_distance` |  |

### `UDirectionalLightComponent`

kind **class** · module `Engine` · include `Components/DirectionalLightComponent.h` · base `ULightComponent` · python `unreal.DirectionalLightComponent` · class VERIFIED · side cpp

> Intensity in lux. Light travels along the component forward vector (+X).

| member | conf | python | note |
|---|---|---|---|
| `void SetAtmosphereSunLight(bool bNewValue)` | VERIFIED | `set_atmosphere_sun_light` |  |
| `uint32 bAtmosphereSunLight : 1` | VERIFIED | `atmosphere_sun_light` | Docs still mention the old name bUsedAsAtmosphereSunLight - the real member is bAtmosphereSunLight. |
| `void SetAtmosphereSunLightIndex(int32 NewValue)` | VERIFIED | `set_atmosphere_sun_light_index` | 0 = sun, 1 = moon. |
| `int32 AtmosphereSunLightIndex` | VERIFIED | `atmosphere_sun_light_index` |  |
| `void SetLightSourceAngle(float NewValue)` | VERIFIED | `set_light_source_angle` | Degrees (sun ~0.5357). |
| `void SetLightSourceSoftAngle(float NewValue)` | VERIFIED | `set_light_source_soft_angle` |  |
| `void SetDynamicShadowDistanceMovableLight(float NewValue)` | VERIFIED | `set_dynamic_shadow_distance_movable_light` | cm. Irrelevant for VSM except as range. |
| `void SetEnableLightShaftOcclusion(bool bNewValue)` | VERIFIED | `set_enable_light_shaft_occlusion` |  |
| `void SetOcclusionMaskDarkness(float NewValue)` | VERIFIED | `set_occlusion_mask_darkness` |  |
| `void SetOcclusionDepthRange(float NewValue)` | VERIFIED | `set_occlusion_depth_range` |  |
| `void SetForwardShadingPriority(int32 NewValue)` | VERIFIED | `set_forward_shading_priority` |  |
| `void SetShadowAmount(float NewValue)` | VERIFIED | `set_shadow_amount` |  |
| `void SetAtmosphereSunDiskColorScale(FLinearColor NewValue)` | VERIFIED | `set_atmosphere_sun_disk_color_scale` |  |
| `uint32 bCastShadowsOnClouds : 1` | VERIFIED | `cast_shadows_on_clouds` |  |
| `uint32 bCastCloudShadows : 1` | VERIFIED | `cast_cloud_shadows` |  |
| `uint32 bEnableLightShaftBloom : 1` | VERIFIED | `enable_light_shaft_bloom` | Declared on ULightComponent in recent versions; setter on ULightComponent. |

### `ULocalLightComponent`

kind **class** · module `Engine` · include `Components/LocalLightComponent.h` · base `ULightComponent` · python `unreal.LocalLightComponent` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `void SetAttenuationRadius(float NewRadius)` | VERIFIED | `set_attenuation_radius` | cm. |
| `void SetIntensityUnits(ELightUnits NewIntensityUnits)` | VERIFIED | `set_intensity_units` | Set units BEFORE intensity; the setter does not convert the stored value (UNSURE whether it converts - setting both every time is safe). |
| `ELightUnits IntensityUnits` | VERIFIED | `intensity_units` |  |
| `float AttenuationRadius` | VERIFIED | `attenuation_radius` |  |

### `ELightUnits`

kind **enum** · module `Engine` · include `Engine/Scene.h` · python `unreal.LightUnits` · class VERIFIED · side cpp

> enum class. EV and Nits are late additions (do not use).

| member | conf | python | note |
|---|---|---|---|
| `ELightUnits::Unitless` | VERIFIED | `UNITLESS` |  |
| `ELightUnits::Candelas` | VERIFIED | `CANDELAS` |  |
| `ELightUnits::Lumens` | VERIFIED | `LUMENS` |  |

### `UPointLightComponent`

kind **class** · module `Engine` · include `Components/PointLightComponent.h` · base `ULocalLightComponent` · python `unreal.PointLightComponent` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `void SetSourceRadius(float NewValue)` | VERIFIED | `set_source_radius` | cm |
| `void SetSoftSourceRadius(float NewValue)` | VERIFIED | `set_soft_source_radius` |  |
| `void SetSourceLength(float NewValue)` | VERIFIED | `set_source_length` |  |
| `void SetUseInverseSquaredFalloff(bool bNewValue)` | VERIFIED | `set_use_inverse_squared_falloff` | Keep true (physical) when using Candelas. |

### `USpotLightComponent`

kind **class** · module `Engine` · include `Components/SpotLightComponent.h` · base `UPointLightComponent` · python `unreal.SpotLightComponent` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `void SetInnerConeAngle(float NewInnerConeAngle)` | VERIFIED | `set_inner_cone_angle` | Degrees, half-angle. |
| `void SetOuterConeAngle(float NewOuterConeAngle)` | VERIFIED | `set_outer_cone_angle` |  |

### `USkyLightComponent`

kind **class** · module `Engine` · include `Components/SkyLightComponent.h` · base `ULightComponentBase` · python `unreal.SkyLightComponent` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `void SetIntensity(float NewIntensity)` | VERIFIED | `set_intensity` |  |
| `void SetLightColor(FLinearColor NewLightColor)` | VERIFIED | `set_light_color` | No bSRGB parameter here. |
| `void SetRealTimeCapture(bool bInRealTimeCapture)` | VERIFIED | `set_real_time_capture` | Set bRealTimeCapture before RegisterComponent as well. |
| `uint32 bRealTimeCapture : 1` | VERIFIED | `real_time_capture` |  |
| `TEnumAsByte<ESkyLightSourceType> SourceType` | VERIFIED | `source_type` |  |
| `void RecaptureSky()` | VERIFIED | `recapture_sky` | Not needed with real-time capture. |
| `void SetLowerHemisphereColor(const FLinearColor& InLowerHemisphereColor)` | VERIFIED | `set_lower_hemisphere_color` |  |
| `uint32 bLowerHemisphereIsBlack : 1` | VERIFIED | `lower_hemisphere_is_black` | No setter: set before RegisterComponent. |
| `void SetVolumetricScatteringIntensity(float NewIntensity)` | VERIFIED | `set_volumetric_scattering_intensity` |  |
| `void SetIndirectLightingIntensity(float NewIntensity)` | VERIFIED | `set_indirect_lighting_intensity` |  |
| `void SetMinOcclusion(float InMinOcclusion)` | VERIFIED | `set_min_occlusion` |  |

### `ESkyLightSourceType`

kind **enum** · module `Engine` · include `Components/SkyLightComponent.h` · python `unreal.SkyLightSourceType` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `SLS_CapturedScene` | VERIFIED | `SLS_CAPTURED_SCENE` |  |
| `SLS_SpecifiedCubemap` | VERIFIED | `SLS_SPECIFIED_CUBEMAP` |  |

### `USkyAtmosphereComponent`

kind **class** · module `Engine` · include `Components/SkyAtmosphereComponent.h` · base `USceneComponent` · python `unreal.SkyAtmosphereComponent` · class VERIFIED · side cpp

> Distances in km. Needs a directional light with bAtmosphereSunLight.

| member | conf | python | note |
|---|---|---|---|
| `void SetRayleighScatteringScale(float NewValue)` | VERIFIED | `set_rayleigh_scattering_scale` |  |
| `void SetRayleighScattering(FLinearColor NewValue)` | VERIFIED | `set_rayleigh_scattering` | Real declaration: ENGINE_API void SetRayleighScattering(FLinearColor NewValue) - Engine/Classes/Components/SkyAtmosphereComponent.h:201 (5.8.4), quoted by the PC report (kf1/REPORT.md section 8). Default (0.005802, 0.013558, 0.0331) / 0.0331 = (0.1753, 0.4096, 1.0) with RayleighScatteringScale 0.0331 (SkyAtmosphereComponent.cpp:108-110). Compiled by MSVC against UE 5.8.4 in PC round 9, commit e4f322c, Shell/SunturnSkyRig.cpp:252. [real build 2026-11-27, round 9] |
| `void SetRayleighExponentialDistribution(float NewValue)` | VERIFIED | `set_rayleigh_exponential_distribution` |  |
| `void SetMieScatteringScale(float NewValue)` | VERIFIED | `set_mie_scattering_scale` |  |
| `void SetMieScattering(FLinearColor NewValue)` | VERIFIED | `set_mie_scattering` |  |
| `void SetMieAbsorptionScale(float NewValue)` | VERIFIED | `set_mie_absorption_scale` |  |
| `void SetMieAbsorption(FLinearColor NewValue)` | VERIFIED | `set_mie_absorption` |  |
| `void SetMieAnisotropy(float NewValue)` | VERIFIED | `set_mie_anisotropy` |  |
| `void SetMieExponentialDistribution(float NewValue)` | VERIFIED | `set_mie_exponential_distribution` |  |
| `void SetOtherAbsorptionScale(float NewValue)` | VERIFIED | `set_other_absorption_scale` |  |
| `void SetOtherAbsorption(FLinearColor NewValue)` | VERIFIED | `set_other_absorption` |  |
| `void SetMultiScatteringFactor(float NewValue)` | VERIFIED | `set_multi_scattering_factor` |  |
| `void SetSkyLuminanceFactor(FLinearColor NewValue)` | VERIFIED | `set_sky_luminance_factor` | Real declaration: ENGINE_API void SetSkyLuminanceFactor(FLinearColor NewValue) - Engine/Classes/Components/SkyAtmosphereComponent.h:224 (5.8.4), quoted by the PC report (kf1/REPORT.md section 8). Default white (SkyAtmosphereComponent.cpp:128). Observed in round 9: the real-time sky-light capture includes the factor (the ambient rose with it: wall OKLab L 0.047 -> 0.087 from factor 1 to 100 at the same sky light). Compiled by MSVC against UE 5.8.4 in PC round 9, commit e4f322c, Shell/SunturnSkyRig.cpp:246. [real build 2026-11-27, round 9] |
| `void SetSkyAndAerialPerspectiveLuminanceFactor(FLinearColor NewValue)` | VERIFIED | `set_sky_and_aerial_perspective_luminance_factor` | Late addition (not in 5.3 to our knowledge) - do not depend on it. |
| `void SetHeightFogContribution(float NewValue)` | VERIFIED | `set_height_fog_contribution` |  |
| `void SetAerialPespectiveViewDistanceScale(float NewValue)` | VERIFIED | `set_aerial_pespective_view_distance_scale` | Engine typo "Pespective" is the real name. |
| `void SetAerialPerspectiveStartDepth(float NewValue)` | VERIFIED | `set_aerial_perspective_start_depth` | km. |
| `void SetAtmosphereHeight(float NewValue)` | VERIFIED | `set_atmosphere_height` |  |
| `void SetBottomRadius(float NewValue)` | VERIFIED | `set_bottom_radius` |  |
| `void SetGroundAlbedo(const FColor& NewValue)` | VERIFIED | `set_ground_albedo` | FColor. |
| `void OverrideAtmosphereLightDirection(int32 AtmosphereLightIndex, const FVector& LightDirection)` | VERIFIED | `override_atmosphere_light_direction` | Lets the sky use a direction different from the light actor (e.g. stylised arc). |

### `UExponentialHeightFogComponent`

kind **class** · module `Engine` · include `Components/ExponentialHeightFogComponent.h` · base `USceneComponent` · python `unreal.ExponentialHeightFogComponent` · class VERIFIED · side cpp

> Fog base height is the component Z (cm). FogDensity is a global density factor (engine default 0.02); falloff default 0.2.

| member | conf | python | note |
|---|---|---|---|
| `void SetFogDensity(float Value)` | VERIFIED | `set_fog_density` |  |
| `float FogDensity` | VERIFIED | `fog_density` |  |
| `void SetFogHeightFalloff(float Value)` | VERIFIED | `set_fog_height_falloff` |  |
| `void SetFogInscatteringColor(FLinearColor Value)` | VERIFIED | `set_fog_inscattering_color` | Setter kept its old name; the member is FogInscatteringLuminance since 5.1. |
| `FLinearColor FogInscatteringLuminance` | VERIFIED | `fog_inscattering_luminance` | Renamed from FogInscatteringColor in 5.1 (VERSION NOTE). Use the setter. |
| `void SetDirectionalInscatteringColor(FLinearColor Value)` | VERIFIED | `set_directional_inscattering_color` |  |
| `void SetDirectionalInscatteringExponent(float Value)` | VERIFIED | `set_directional_inscattering_exponent` |  |
| `void SetDirectionalInscatteringStartDistance(float Value)` | VERIFIED | `set_directional_inscattering_start_distance` |  |
| `void SetStartDistance(float Value)` | VERIFIED | `set_start_distance` | cm |
| `void SetFogMaxOpacity(float Value)` | VERIFIED | `set_fog_max_opacity` |  |
| `void SetFogCutoffDistance(float Value)` | VERIFIED | `set_fog_cutoff_distance` |  |
| `void SetVolumetricFog(bool bNewValue)` | VERIFIED | `set_volumetric_fog` |  |
| `uint32 bEnableVolumetricFog : 1` | VERIFIED | `enable_volumetric_fog` |  |
| `void SetVolumetricFogScatteringDistribution(float NewValue)` | VERIFIED | `set_volumetric_fog_scattering_distribution` | -0.9..0.9 (phase g). |
| `void SetVolumetricFogAlbedo(FColor NewValue)` | VERIFIED | `set_volumetric_fog_albedo` | FColor, not FLinearColor! |
| `void SetVolumetricFogEmissive(FLinearColor NewValue)` | VERIFIED | `set_volumetric_fog_emissive` |  |
| `void SetVolumetricFogExtinctionScale(float NewValue)` | VERIFIED | `set_volumetric_fog_extinction_scale` |  |
| `void SetVolumetricFogDistance(float NewValue)` | VERIFIED | `set_volumetric_fog_distance` | cm |
| `void SetVolumetricFogStartDistance(float NewValue)` | VERIFIED | `set_volumetric_fog_start_distance` |  |
| `void SetSecondFogData(FExponentialHeightFogData NewValue)` | VERIFIED | `set_second_fog_data` |  |
| `void SetSecondFogDensity(float Value)` | VERIFIED | `set_second_fog_density` |  |
| `void SetSecondFogHeightFalloff(float Value)` | VERIFIED | `set_second_fog_height_falloff` |  |
| `void SetSecondFogHeightOffset(float Value)` | VERIFIED | `set_second_fog_height_offset` |  |

### `FExponentialHeightFogData`

kind **struct** · module `Engine` · include `Components/ExponentialHeightFogComponent.h` · python `unreal.ExponentialHeightFogData` · class VERIFIED · side cpp

> Python reports file ExponentialHeightFogData.h; reached through ExponentialHeightFogComponent.h.

| member | conf | python | note |
|---|---|---|---|
| `float FogDensity` | VERIFIED | `fog_density` |  |
| `float FogHeightFalloff` | VERIFIED | `fog_height_falloff` |  |
| `float FogHeightOffset` | VERIFIED | `fog_height_offset` |  |

### `UVolumetricCloudComponent`

kind **class** · module `Engine` · include `Components/VolumetricCloudComponent.h` · base `USceneComponent` · python `unreal.VolumetricCloudComponent` · class VERIFIED · side cpp

> Layer values in km.

| member | conf | python | note |
|---|---|---|---|
| `void SetLayerBottomAltitude(float NewValue)` | VERIFIED | `set_layer_bottom_altitude` |  |
| `void SetLayerHeight(float NewValue)` | VERIFIED | `set_layer_height` |  |
| `void SetMaterial(UMaterialInterface* NewValue)` | VERIFIED | `set_material` | Default engine material path is UNSURE: /Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.m_SimpleVolumetricCloud_Inst. LoadObject with LOAD_NoWarn; if null, disable clouds. |
| `TObjectPtr<UMaterialInterface> Material` | VERIFIED | `material` |  |
| `void SetGroundAlbedo(FColor NewValue)` | VERIFIED | `set_ground_albedo` |  |
| `void SetViewSampleCountScale(float NewValue)` | VERIFIED | `set_view_sample_count_scale` |  |
| `void SetShadowTracingDistance(float NewValue)` | VERIFIED | `set_shadow_tracing_distance` |  |

### `UPostProcessComponent`

kind **class** · module `Engine` · include `Components/PostProcessComponent.h` · base `USceneComponent` · python `unreal.PostProcessComponent` · class VERIFIED · side cpp

> Settings is read every frame; mutate fields directly, no setter needed.

| member | conf | python | note |
|---|---|---|---|
| `FPostProcessSettings Settings` | VERIFIED | `settings` |  |
| `uint32 bUnbound : 1` | VERIFIED | `unbound` | true = affects the whole world. |
| `uint32 bEnabled : 1` | VERIFIED | `enabled` |  |
| `float BlendWeight` | VERIFIED | `blend_weight` |  |
| `float Priority` | VERIFIED | `priority` |  |
| `void AddOrUpdateBlendable(TScriptInterface<IBlendableInterface> InBlendableObject, float InWeight = 1.0f)` | VERIFIED | `add_or_update_blendable` | Pass a UMaterialInterface* (implements IBlendableInterface). Alternative: Settings.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, Mat)). |

### `FWeightedBlendables`

kind **struct** · module `Engine` · include `Engine/Scene.h` · python `unreal.WeightedBlendables` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `TArray<FWeightedBlendable> Array` | VERIFIED | `array` |  |

### `FWeightedBlendable`

kind **struct** · module `Engine` · include `Engine/Scene.h` · python `unreal.WeightedBlendable` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `FWeightedBlendable(float InWeight, UObject* InObject)` | KNOWN |  |  |
| `float Weight` | VERIFIED | `weight` |  |
| `TObjectPtr<UObject> Object` | VERIFIED | `object` |  |

### `FPostProcessSettings`

kind **struct** · module `Engine` · include `Engine/Scene.h` · python `unreal.PostProcessSettings` · class VERIFIED · side cpp

> Every field needs its bOverride_ flag set to true or it is ignored. Flags are uint8:1 bitfields (assign true).

| member | conf | python | note |
|---|---|---|---|
| `TEnumAsByte<EAutoExposureMethod> AutoExposureMethod` | VERIFIED | `auto_exposure_method` |  |
| `uint8 bOverride_AutoExposureMethod : 1` | VERIFIED | `override_auto_exposure_method` |  |
| `float AutoExposureBias` | VERIFIED | `auto_exposure_bias` | EV stops. |
| `uint8 bOverride_AutoExposureBias : 1` | VERIFIED | `override_auto_exposure_bias` |  |
| `float AutoExposureMinBrightness` | VERIFIED | `auto_exposure_min_brightness` | EV100 when ExtendDefaultLuminanceRange is on (project default), else luminance. |
| `uint8 bOverride_AutoExposureMinBrightness : 1` | VERIFIED | `override_auto_exposure_min_brightness` |  |
| `float AutoExposureMaxBrightness` | VERIFIED | `auto_exposure_max_brightness` |  |
| `uint8 bOverride_AutoExposureMaxBrightness : 1` | VERIFIED | `override_auto_exposure_max_brightness` |  |
| `float AutoExposureSpeedUp` | VERIFIED | `auto_exposure_speed_up` |  |
| `uint8 bOverride_AutoExposureSpeedUp : 1` | VERIFIED | `override_auto_exposure_speed_up` |  |
| `float AutoExposureSpeedDown` | VERIFIED | `auto_exposure_speed_down` |  |
| `uint8 bOverride_AutoExposureSpeedDown : 1` | VERIFIED | `override_auto_exposure_speed_down` |  |
| `float AutoExposureLowPercent` | VERIFIED | `auto_exposure_low_percent` |  |
| `uint8 bOverride_AutoExposureLowPercent : 1` | VERIFIED | `override_auto_exposure_low_percent` |  |
| `float AutoExposureHighPercent` | VERIFIED | `auto_exposure_high_percent` |  |
| `uint8 bOverride_AutoExposureHighPercent : 1` | VERIFIED | `override_auto_exposure_high_percent` |  |
| `uint32 AutoExposureApplyPhysicalCameraExposure` | VERIFIED | `auto_exposure_apply_physical_camera_exposure` | Bitfield uint32:1. Set false so DOF f-stop does not change brightness. |
| `uint8 bOverride_AutoExposureApplyPhysicalCameraExposure : 1` | VERIFIED | `override_auto_exposure_apply_physical_camera_exposure` |  |
| `float BloomIntensity` | VERIFIED | `bloom_intensity` |  |
| `uint8 bOverride_BloomIntensity : 1` | VERIFIED | `override_bloom_intensity` |  |
| `float BloomThreshold` | VERIFIED | `bloom_threshold` | -1 = physically based (no threshold). |
| `uint8 bOverride_BloomThreshold : 1` | VERIFIED | `override_bloom_threshold` |  |
| `TEnumAsByte<EBloomMethod> BloomMethod` | VERIFIED | `bloom_method` |  |
| `uint8 bOverride_BloomMethod : 1` | VERIFIED | `override_bloom_method` |  |
| `float DepthOfFieldFocalDistance` | VERIFIED | `depth_of_field_focal_distance` | cm. 0 disables DOF! |
| `uint8 bOverride_DepthOfFieldFocalDistance : 1` | VERIFIED | `override_depth_of_field_focal_distance` |  |
| `float DepthOfFieldFstop` | VERIFIED | `depth_of_field_fstop` |  |
| `uint8 bOverride_DepthOfFieldFstop : 1` | VERIFIED | `override_depth_of_field_fstop` |  |
| `float DepthOfFieldMinFstop` | VERIFIED | `depth_of_field_min_fstop` | Lower bound for the lens; keep <= Fstop. |
| `uint8 bOverride_DepthOfFieldMinFstop : 1` | VERIFIED | `override_depth_of_field_min_fstop` |  |
| `float DepthOfFieldSensorWidth` | VERIFIED | `depth_of_field_sensor_width` | mm. Larger sensor = shallower DOF (miniature look). |
| `uint8 bOverride_DepthOfFieldSensorWidth : 1` | VERIFIED | `override_depth_of_field_sensor_width` |  |
| `int32 DepthOfFieldBladeCount` | VERIFIED | `depth_of_field_blade_count` |  |
| `uint8 bOverride_DepthOfFieldBladeCount : 1` | VERIFIED | `override_depth_of_field_blade_count` |  |
| `FVector4 ColorSaturation` | VERIFIED | `color_saturation` | Per channel, W = overall. Default (1,1,1,1). |
| `uint8 bOverride_ColorSaturation : 1` | VERIFIED | `override_color_saturation` |  |
| `FVector4 ColorContrast` | VERIFIED | `color_contrast` |  |
| `uint8 bOverride_ColorContrast : 1` | VERIFIED | `override_color_contrast` |  |
| `FVector4 ColorGamma` | VERIFIED | `color_gamma` |  |
| `uint8 bOverride_ColorGamma : 1` | VERIFIED | `override_color_gamma` |  |
| `FVector4 ColorGain` | VERIFIED | `color_gain` |  |
| `uint8 bOverride_ColorGain : 1` | VERIFIED | `override_color_gain` |  |
| `FVector4 ColorOffset` | VERIFIED | `color_offset` | Default (0,0,0,0). |
| `uint8 bOverride_ColorOffset : 1` | VERIFIED | `override_color_offset` |  |
| `FVector4 ColorSaturationShadows` | VERIFIED | `color_saturation_shadows` |  |
| `uint8 bOverride_ColorSaturationShadows : 1` | VERIFIED | `override_color_saturation_shadows` |  |
| `FVector4 ColorGainShadows` | VERIFIED | `color_gain_shadows` |  |
| `uint8 bOverride_ColorGainShadows : 1` | VERIFIED | `override_color_gain_shadows` |  |
| `FVector4 ColorOffsetShadows` | VERIFIED | `color_offset_shadows` |  |
| `uint8 bOverride_ColorOffsetShadows : 1` | VERIFIED | `override_color_offset_shadows` |  |
| `FVector4 ColorSaturationHighlights` | VERIFIED | `color_saturation_highlights` |  |
| `uint8 bOverride_ColorSaturationHighlights : 1` | VERIFIED | `override_color_saturation_highlights` |  |
| `FVector4 ColorGainHighlights` | VERIFIED | `color_gain_highlights` |  |
| `uint8 bOverride_ColorGainHighlights : 1` | VERIFIED | `override_color_gain_highlights` |  |
| `FVector4 ColorOffsetHighlights` | VERIFIED | `color_offset_highlights` |  |
| `uint8 bOverride_ColorOffsetHighlights : 1` | VERIFIED | `override_color_offset_highlights` |  |
| `float WhiteTemp` | VERIFIED | `white_temp` | Kelvin, default 6500. |
| `uint8 bOverride_WhiteTemp : 1` | VERIFIED | `override_white_temp` |  |
| `float WhiteTint` | VERIFIED | `white_tint` | -1..1 |
| `uint8 bOverride_WhiteTint : 1` | VERIFIED | `override_white_tint` |  |
| `float VignetteIntensity` | VERIFIED | `vignette_intensity` | 0..1. Vignette colour/size/center fields are 5.8-era additions: do NOT use. |
| `uint8 bOverride_VignetteIntensity : 1` | VERIFIED | `override_vignette_intensity` |  |
| `float FilmGrainIntensity` | VERIFIED | `film_grain_intensity` |  |
| `uint8 bOverride_FilmGrainIntensity : 1` | VERIFIED | `override_film_grain_intensity` |  |
| `float FilmSlope` | VERIFIED | `film_slope` |  |
| `uint8 bOverride_FilmSlope : 1` | VERIFIED | `override_film_slope` |  |
| `float FilmToe` | VERIFIED | `film_toe` |  |
| `uint8 bOverride_FilmToe : 1` | VERIFIED | `override_film_toe` |  |
| `float FilmShoulder` | VERIFIED | `film_shoulder` |  |
| `uint8 bOverride_FilmShoulder : 1` | VERIFIED | `override_film_shoulder` |  |
| `float FilmBlackClip` | VERIFIED | `film_black_clip` |  |
| `uint8 bOverride_FilmBlackClip : 1` | VERIFIED | `override_film_black_clip` |  |
| `float FilmWhiteClip` | VERIFIED | `film_white_clip` |  |
| `uint8 bOverride_FilmWhiteClip : 1` | VERIFIED | `override_film_white_clip` |  |
| `float ToneCurveAmount` | VERIFIED | `tone_curve_amount` | 5.0+. |
| `uint8 bOverride_ToneCurveAmount : 1` | VERIFIED | `override_tone_curve_amount` |  |
| `float AmbientOcclusionIntensity` | VERIFIED | `ambient_occlusion_intensity` | SSAO; with Lumen GI mostly irrelevant. |
| `uint8 bOverride_AmbientOcclusionIntensity : 1` | VERIFIED | `override_ambient_occlusion_intensity` |  |
| `float LumenFinalGatherQuality` | VERIFIED | `lumen_final_gather_quality` |  |
| `uint8 bOverride_LumenFinalGatherQuality : 1` | VERIFIED | `override_lumen_final_gather_quality` |  |
| `float LumenReflectionQuality` | VERIFIED | `lumen_reflection_quality` |  |
| `uint8 bOverride_LumenReflectionQuality : 1` | VERIFIED | `override_lumen_reflection_quality` |  |
| `float LumenSceneLightingQuality` | VERIFIED | `lumen_scene_lighting_quality` |  |
| `uint8 bOverride_LumenSceneLightingQuality : 1` | VERIFIED | `override_lumen_scene_lighting_quality` |  |
| `float MotionBlurAmount` | VERIFIED | `motion_blur_amount` | 0 disables. |
| `uint8 bOverride_MotionBlurAmount : 1` | VERIFIED | `override_motion_blur_amount` |  |
| `float LensFlareIntensity` | VERIFIED | `lens_flare_intensity` | Set 0 (art direction: no lens effects). |
| `uint8 bOverride_LensFlareIntensity : 1` | VERIFIED | `override_lens_flare_intensity` |  |
| `float SceneFringeIntensity` | VERIFIED | `scene_fringe_intensity` | Chromatic aberration; set 0. |
| `uint8 bOverride_SceneFringeIntensity : 1` | VERIFIED | `override_scene_fringe_intensity` |  |
| `TEnumAsByte<EDynamicGlobalIlluminationMethod::Type> DynamicGlobalIlluminationMethod` | VERIFIED | `dynamic_global_illumination_method` |  |
| `uint8 bOverride_DynamicGlobalIlluminationMethod : 1` | VERIFIED | `override_dynamic_global_illumination_method` |  |
| `TEnumAsByte<EReflectionMethod::Type> ReflectionMethod` | VERIFIED | `reflection_method` |  |
| `uint8 bOverride_ReflectionMethod : 1` | VERIFIED | `override_reflection_method` |  |
| `float CameraISO` | VERIFIED | `camera_iso` | Only matters with physical camera exposure / manual exposure. |
| `uint8 bOverride_CameraISO : 1` | VERIFIED | `override_camera_iso` |  |
| `FWeightedBlendables WeightedBlendables` | VERIFIED | `weighted_blendables` | Post-process materials. No bOverride_ flag. |
| `void AddBlendable(TScriptInterface<IBlendableInterface> InBlendableObject, float InWeight)` | KNOWN |  | Not reflected; KNOWN. |

### `EAutoExposureMethod`

kind **enum** · module `Engine` · include `Engine/Scene.h` · python `unreal.AutoExposureMethod` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `AEM_Histogram` | VERIFIED | `AEM_HISTOGRAM` |  |
| `AEM_Basic` | VERIFIED | `AEM_BASIC` |  |
| `AEM_Manual` | VERIFIED | `AEM_MANUAL` | Manual exposure on 5.8.4, read from the engine source by the PC helper (kf1/REPORT.md section 8): CalculateManualAutoExposure (Renderer/Private/PostProcess/PostProcessEyeAdaptation.cpp:520-531) puts the white point at LuminanceMax (0.78 / lens attenuation 0.65 = 1.2) x 2^EV100, and EV100 is 0 when AutoExposureApplyPhysicalCameraExposure is off; AEM_Manual uses GreyMult 1.0, not 0.18 (:625-626), and AutoExposureBias is the compensation. So with AEM_Manual and the physical camera off: white is about 1.2 nits x 2^(-bias). Compiled by MSVC against UE 5.8.4 in PC round 9, commit e4f322c, Shell/SunturnSkyRig.cpp:293. [real build 2026-11-27, round 9] |

### `EBloomMethod`

kind **enum** · module `Engine` · include `Engine/Scene.h` · python `unreal.BloomMethod` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `BM_SOG` | VERIFIED | `BM_SOG` |  |
| `BM_FFT` | VERIFIED | `BM_FFT` |  |

### `EDynamicGlobalIlluminationMethod`

kind **enum** · module `Engine` · include `Engine/EngineTypes.h` · python `unreal.DynamicGlobalIlluminationMethod` · class VERIFIED · side cpp

> Namespaced enum ::Type. Order matches r.DynamicGlobalIlluminationMethod.

| member | conf | python | note |
|---|---|---|---|
| `EDynamicGlobalIlluminationMethod::None` | VERIFIED | `NONE` |  |
| `EDynamicGlobalIlluminationMethod::Lumen` | VERIFIED | `LUMEN` |  |
| `EDynamicGlobalIlluminationMethod::ScreenSpace` | VERIFIED | `SCREEN_SPACE` |  |

### `EReflectionMethod`

kind **enum** · module `Engine` · include `Engine/EngineTypes.h` · python `unreal.ReflectionMethod` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `EReflectionMethod::None` | VERIFIED | `NONE` |  |
| `EReflectionMethod::Lumen` | VERIFIED | `LUMEN` |  |
| `EReflectionMethod::ScreenSpace` | VERIFIED | `SCREEN_SPACE` |  |

### `UCameraComponent`

kind **class** · module `Engine` · include `Camera/CameraComponent.h` · base `USceneComponent` · python `unreal.CameraComponent` · class VERIFIED · side cpp

> FieldOfView is HORIZONTAL degrees. Camera looks along its +X.

| member | conf | python | note |
|---|---|---|---|
| `void SetFieldOfView(float InFieldOfView)` | VERIFIED | `set_field_of_view` |  |
| `float FieldOfView` | VERIFIED | `field_of_view` |  |
| `void SetAspectRatio(float InAspectRatio)` | VERIFIED | `set_aspect_ratio` |  |
| `void SetConstraintAspectRatio(bool bInConstrainAspectRatio)` | VERIFIED | `set_constraint_aspect_ratio` | Setter name says "Constraint", member says "Constrain". Keep false (no black bars) - letterbox is drawn by the HUD. |
| `uint32 bConstrainAspectRatio : 1` | VERIFIED | `constrain_aspect_ratio` |  |
| `void SetAspectRatioAxisConstraint(EAspectRatioAxisConstraint InAspectRatioAxisConstraint)` | VERIFIED | `set_aspect_ratio_axis_constraint` | Late 5.x addition; not needed if hFOV is computed from the real viewport aspect. |
| `void SetProjectionMode(ECameraProjectionMode::Type InProjectionMode)` | VERIFIED | `set_projection_mode` |  |
| `FPostProcessSettings PostProcessSettings` | VERIFIED | `post_process_settings` |  |
| `float PostProcessBlendWeight` | VERIFIED | `post_process_blend_weight` |  |
| `void SetPostProcessBlendWeight(float InPostProcessBlendWeight)` | VERIFIED | `set_post_process_blend_weight` |  |

### `ECameraProjectionMode`

kind **enum** · module `Engine` · include `Camera/CameraTypes.h` · python `unreal.CameraProjectionMode` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `ECameraProjectionMode::Perspective` | VERIFIED | `PERSPECTIVE` |  |

### `UAudioComponent`

kind **class** · module `Engine` · include `Components/AudioComponent.h` · base `USceneComponent` · python `unreal.AudioComponent` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `void SetSound(USoundBase* NewSound)` | VERIFIED | `set_sound` |  |
| `void Play(float StartTime = 0.f)` | VERIFIED | `play` |  |
| `void Stop()` | VERIFIED | `stop` |  |
| `void FadeIn(float FadeInDuration, float FadeVolumeLevel = 1.0f, float StartTime = 0.0f, const EAudioFaderCurve FadeCurve = EAudioFaderCurve::Linear)` | VERIFIED | `fade_in` | Starts playback. |
| `void FadeOut(float FadeOutDuration, float FadeVolumeLevel, const EAudioFaderCurve FadeCurve = EAudioFaderCurve::Linear)` | VERIFIED | `fade_out` | STOPS playback at the end. Use AdjustVolume to just duck. |
| `void AdjustVolume(float AdjustVolumeDuration, float AdjustVolumeLevel, const EAudioFaderCurve FadeCurve = EAudioFaderCurve::Linear)` | VERIFIED | `adjust_volume` |  |
| `void SetVolumeMultiplier(float NewVolumeMultiplier)` | VERIFIED | `set_volume_multiplier` |  |
| `void SetPitchMultiplier(float NewPitchMultiplier)` | VERIFIED | `set_pitch_multiplier` |  |
| `void SetPaused(bool bPause)` | VERIFIED | `set_paused` |  |
| `bool IsPlaying() const` | VERIFIED | `is_playing` |  |
| `void SetUISound(bool bInUISound)` | VERIFIED | `set_ui_sound` |  |
| `TObjectPtr<USoundBase> Sound` | VERIFIED | `sound` |  |
| `uint8 bIsUISound : 1` | VERIFIED | `is_ui_sound` | UI sounds keep playing when the game is paused. |
| `uint8 bAllowSpatialization : 1` | VERIFIED | `allow_spatialization` | false for music/ambience beds. |
| `uint8 bOverrideAttenuation : 1` | VERIFIED | `override_attenuation` |  |
| `FSoundAttenuationSettings AttenuationOverrides` | VERIFIED | `attenuation_overrides` |  |
| `uint8 bAutoDestroy : 1` | KNOWN |  | Not reflected; KNOWN. |
| `float VolumeMultiplier` | VERIFIED | `volume_multiplier` |  |

### `FSoundAttenuationSettings`

kind **struct** · module `Engine` · include `Sound/SoundAttenuation.h` · python `unreal.SoundAttenuationSettings` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `uint8 bAttenuate : 1` | VERIFIED | `attenuate` |  |
| `uint8 bSpatialize : 1` | VERIFIED | `spatialize` |  |
| `float FalloffDistance` | VERIFIED | `falloff_distance` | cm |
| `EAttenuationDistanceModel DistanceAlgorithm` | VERIFIED | `distance_algorithm` |  |

### `EAudioFaderCurve`

kind **enum** · module `Engine` · include `Components/AudioComponent.h` · python `unreal.AudioFaderCurve` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `EAudioFaderCurve::Linear` | VERIFIED | `LINEAR` |  |
| `EAudioFaderCurve::Logarithmic` | VERIFIED | `LOGARITHMIC` |  |
| `EAudioFaderCurve::SCurve` | VERIFIED | `S_CURVE` |  |
| `EAudioFaderCurve::Sin` | VERIFIED | `SIN` |  |

### `USoundBase`

kind **class** · module `Engine` · include `Sound/SoundBase.h` · base `UObject` · python `unreal.SoundBase` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `virtual float GetDuration() const` | KNOWN |  | Duration member is protected in UE5; use the getter. INDEFINITELY_LOOPING_DURATION (10000) for looping waves. |

### `USoundWave`

kind **class** · module `Engine` · include `Sound/SoundWave.h` · base `USoundBase` · python `unreal.SoundWave` · class VERIFIED · side cpp

| member | conf | python | note |
|---|---|---|---|
| `uint8 bLooping : 1` | VERIFIED | `looping` | Import default false. Set in the editor import step (saved) and, as fallback, set at runtime before Play(). |
| `float Volume` | VERIFIED | `volume` |  |

### `unreal (module)`

kind **namespace** · module `PythonScriptPlugin` · include `module/unreal` · class VERIFIED · side editor_python

> Module-level functions (VERIFIED on python-api/module/unreal).

| member | conf | python | note |
|---|---|---|---|
| `unreal.register_slate_post_tick_callback(callable) -> handle` | VERIFIED |  | callable(delta_seconds: float). Keep the handle. |
| `unreal.unregister_slate_post_tick_callback(handle)` | VERIFIED |  |  |
| `unreal.register_slate_pre_tick_callback(callable) -> handle` | VERIFIED |  |  |
| `unreal.log(msg) / unreal.log_warning(msg) / unreal.log_error(msg)` | VERIFIED |  |  |
| `unreal.load_asset(name, outer=None, ...)` | VERIFIED |  |  |
| `unreal.load_object(outer, name, ...)` | VERIFIED |  |  |
| `unreal.find_object(outer, name, ...)` | VERIFIED |  |  |
| `unreal.new_object(type, outer=None, name=None, ...)` | VERIFIED |  |  |
| `unreal.get_editor_subsystem(type)` | VERIFIED |  |  |
| `unreal.is_editor()` | VERIFIED |  |  |

### `unreal._ObjectBase`

kind **class** · module `PythonScriptPlugin` · include `` · base `_WrapperBase` · python `unreal._ObjectBase` · class VERIFIED · side editor_python

> Methods every unreal.Object has in Python.

| member | conf | python | note |
|---|---|---|---|
| `set_editor_property(name, value, notify_mode=DEFAULT)` | VERIFIED | `set_editor_property` | Raises on unknown/readonly property -> wrap in try/except. |
| `get_editor_property(name)` | VERIFIED | `get_editor_property` |  |
| `get_name()` | VERIFIED | `get_name` |  |
| `get_path_name()` | VERIFIED | `get_path_name` | Object path, e.g. /Game/Sunturn/Gen/Meshes/x/x.x |
| `get_class()` | VERIFIED | `get_class` |  |
| `get_outer()` | VERIFIED | `get_outer` |  |

### `unreal.ScopedSlowTask`

kind **class** · module `PythonScriptPlugin` · include `` · base `object` · python `unreal.ScopedSlowTask` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `ScopedSlowTask(work, desc)` | KNOWN |  | Context manager: with unreal.ScopedSlowTask(n, "Sunturn") as task: |
| `make_dialog(can_cancel=False, allow_in_pie=False)` | VERIFIED | `make_dialog` |  |
| `enter_progress_frame(work=1.0, desc="")` | VERIFIED | `enter_progress_frame` |  |
| `should_cancel()` | VERIFIED | `should_cancel` |  |

### `unreal.Paths`

kind **class** · module `Engine` · include `BlueprintPathsLibrary.h` · base `BlueprintFunctionLibrary` · python `unreal.Paths` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `project_dir() -> str` | VERIFIED | `project_dir` |  |
| `project_content_dir() -> str` | VERIFIED | `project_content_dir` |  |
| `project_saved_dir() -> str` | VERIFIED | `project_saved_dir` |  |
| `project_log_dir() -> str` | VERIFIED | `project_log_dir` |  |
| `convert_relative_path_to_full(path, base_path="") -> str` | VERIFIED | `convert_relative_path_to_full` |  |

### `unreal.SystemLibrary`

kind **class** · module `Engine` · include `KismetSystemLibrary.h` · base `BlueprintFunctionLibrary` · python `unreal.SystemLibrary` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `get_engine_version() -> str` | VERIFIED | `get_engine_version` | e.g. "5.5.1-xxxx+++UE5+Release-5.5". Parse major/minor defensively. |

### `unreal.AssetImportTask`

kind **class** · module `UnrealEd` · include `AssetImportTask.h` · base `Object` · python `unreal.AssetImportTask` · class VERIFIED · side editor_python

> Set with task.set_editor_property(name, value). Round 7 (5.8.4, headless -run=pythonscript, project's default Interchange stack): a skinned FBX (Tripo rig, 80 joints) creates <name> SkeletalMesh, <name>_Skeleton Skeleton, <name>_PhysicsAsset PhysicsAsset, one MaterialInstanceConstant and four textures in the destination folder; bone names are kept; every import logs the Interchange warning 'BindPose matrix ... received two different matrices from FbxCluster and FbxPose'. A skinned meshopt + quantised GLB (Tripo rigged.glb) imports NOTHING and hits an ensure in GLTFCore (non-unit-scaled axis): characters come in as FBX (or GLB without meshopt). A skeleton set on the pipeline in the task options is ignored. The setup's runner does not import skinned meshes yet (the round used a separate script; assets in the git-ignored Content/Sunturn/Gen/Exp/). [real build 2026-11-27, round 7] Round 9 (kf1/REPORT.md section 8): glTF alphaMode BLEND gives the parent MI_Default_Blend (BLEND_TRANSLUCENT, base /InterchangeAssets/gltf/M_Default) whose static switches include bHasEmissiveTexture and bHasBaseColorTexture; with no emissive texture EmissiveTexture defaults to T_White_srgb; a GLB that uses one image as base-colour and emissive texture logs 'Renamed items' and gets a second texture asset (..._atlas_base1). [real build 2026-11-27, round 9] Round 11 (motion1/REPORT.md): a skinned FBX in metres (Lale's draft rig, 111 joints) imports with 112 bones: Interchange adds the FBX armature node as an extra ROOT BONE (lale_rig, parent of root) that carries the unit scale 100; every other bone name is kept. Drivers must take local transforms against the mesh's own parents. One BindPose warning, no visible offset. [real build 2026-11-27, round 11]

| member | conf | python | note |
|---|---|---|---|
| `filename: str` | VERIFIED | `filename` |  |
| `destination_path: str` | VERIFIED | `destination_path` | /Game/Sunturn/Gen/Meshes/<assetId>. Real result on 5.8.4 (Interchange via import_asset_tasks, 2026-11-27): a glTF X imported to /Game/Sunturn/Gen/Meshes/X lands at /Game/Sunturn/Gen/Meshes/X/X/StaticMeshes/X, with sibling folders Materials/ (one material per glTF material, named after it) and Textures/. Never build the path by hand - discover it. [real build 2026-11-27] |
| `destination_name: str` | VERIFIED | `destination_name` | IGNORED by Interchange (name comes from the pipeline). |
| `automated: bool` | VERIFIED | `automated` | True = no dialogs. |
| `replace_existing: bool` | VERIFIED | `replace_existing` |  |
| `replace_existing_settings: bool` | VERIFIED | `replace_existing_settings` |  |
| `save: bool` | VERIFIED | `save` |  |
| `async_: bool` | VERIFIED | `async_` | Python name has a trailing underscore. Leave False. |
| `factory: Factory` | VERIFIED | `factory` | Leave None for Interchange formats; SoundFactory for legacy audio import. |
| `options: Object` | VERIFIED | `options` | For Interchange: an InterchangePipelineStackOverride. |
| `imported_object_paths: Array[str]` | VERIFIED | `imported_object_paths` | Read-only result. May be empty with some versions: always also query the asset registry. |
| `result: Array[Object]` | VERIFIED | `result` | Deprecated in 5.8 (use get_objects()). |

### `unreal.AssetTools`

kind **class** · module `AssetTools` · include `IAssetTools.h` · base `Interface` · python `unreal.AssetTools` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `import_asset_tasks(import_tasks)` | VERIFIED | `import_asset_tasks` |  |
| `create_asset(asset_name, package_path, asset_class, factory, calling_context="None") -> Object` | VERIFIED | `create_asset` | overwrite_existing parameter exists only in recent versions: do not pass it. |

### `unreal.AssetToolsHelpers`

kind **class** · module `AssetTools` · include `IAssetTools.h` · base `Object` · python `unreal.AssetToolsHelpers` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `get_asset_tools() -> AssetTools` | VERIFIED | `get_asset_tools` |  |

### `unreal.InterchangeManager`

kind **class** · module `InterchangeEngine` · include `InterchangeManager.h` · base `Object` · python `unreal.InterchangeManager` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `get_interchange_manager_scripted() -> InterchangeManager` | VERIFIED | `get_interchange_manager_scripted` |  |
| `create_source_data(file_name) -> InterchangeSourceData` | VERIFIED | `create_source_data` |  |
| `import_asset(content_path, source_data, import_asset_parameters)` | VERIFIED | `import_asset` | Synchronous. Return type differs across versions (bool vs list of objects): ignore it, verify through the registry. |
| `scripted_import_asset_async(content_path, source_data, import_asset_parameters) -> bool` | VERIFIED | `scripted_import_asset_async` |  |
| `wait_until_all_tasks_done(cancel)` | VERIFIED | `wait_until_all_tasks_done` |  |
| `is_interchange_active() -> bool` | VERIFIED | `is_interchange_active` |  |
| `can_translate_source_data(source_data, scene_import_only=False) -> bool` | VERIFIED | `can_translate_source_data` | Use to check .glb / .ogg support before importing. |

### `unreal.ImportAssetParameters`

kind **struct** · module `InterchangeEngine` · include `InterchangeManager.h` · base `StructBase` · python `unreal.ImportAssetParameters` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `is_automated: bool` | VERIFIED | `is_automated` |  |
| `replace_existing: bool` | VERIFIED | `replace_existing` | Late addition: set inside try/except. |
| `override_pipelines: Array[SoftObjectPath]` | VERIFIED | `override_pipelines` | Append unreal.SoftObjectPath(pipeline.get_path_name()) for an in-memory pipeline. Element type changed between versions: wrap in try/except and fall back to the default stack. |
| `destination_name: str` | VERIFIED | `destination_name` | Late addition. |
| `force_show_dialog: bool` | VERIFIED | `force_show_dialog` |  |

### `unreal.InterchangePipelineStackOverride`

kind **class** · module `InterchangeEngine` · include `InterchangeManager.h` · base `Object` · python `unreal.InterchangePipelineStackOverride` · class VERIFIED · side editor_python

> Pass as AssetImportTask.options to override the pipelines of an AssetTools import.

| member | conf | python | note |
|---|---|---|---|
| `add_pipeline(pipeline_base)` | VERIFIED | `add_pipeline` |  |
| `override_pipelines: Array[SoftObjectPath]` | VERIFIED | `override_pipelines` |  |

### `unreal.InterchangeGenericAssetsPipeline`

kind **class** · module `InterchangePipelines` · include `InterchangeGenericAssetsPipeline.h` · base `InterchangePipelineBase` · python `unreal.InterchangeGenericAssetsPipeline` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `use_source_name_for_asset: bool` | VERIFIED | `use_source_name_for_asset` | Single asset + single source: asset named like the file. |
| `asset_name: str` | VERIFIED | `asset_name` |  |
| `asset_type_sub_folders: bool` | VERIFIED | `asset_type_sub_folders` | Set False (keep everything in the per-asset folder). Late addition. |
| `import_offset_uniform_scale: float` | VERIFIED | `import_offset_uniform_scale` | Keep 1.0. |
| `common_meshes_properties: InterchangeGenericCommonMeshesProperties` | VERIFIED | `common_meshes_properties` |  |
| `mesh_pipeline: InterchangeGenericMeshPipeline` | VERIFIED | `mesh_pipeline` |  |
| `material_pipeline: InterchangeGenericMaterialPipeline` | VERIFIED | `material_pipeline` |  |

### `unreal.InterchangeGenericCommonMeshesProperties`

kind **class** · module `InterchangePipelines` · include `InterchangeGenericAssetsPipelineSharedSettings.h` · base `InterchangePipelineBase` · python `unreal.InterchangeGenericCommonMeshesProperties` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `force_all_mesh_as_type: InterchangeForceMeshType` | VERIFIED | `force_all_mesh_as_type` | IFMT_STATIC_MESH |
| `vertex_color_import_option: InterchangeVertexColorImportOption` | VERIFIED | `vertex_color_import_option` | IVCIO_IGNORE (we export none anyway). |
| `recompute_normals: bool` | VERIFIED | `recompute_normals` | False: keep exported normals. |
| `recompute_tangents: bool` | VERIFIED | `recompute_tangents` |  |
| `compute_weighted_normals: bool` | VERIFIED | `compute_weighted_normals` |  |
| `remove_degenerates: bool` | VERIFIED | `remove_degenerates` |  |
| `import_lods: bool` | VERIFIED | `import_lods` |  |
| `keep_sections_separate: bool` | VERIFIED | `keep_sections_separate` |  |

### `unreal.InterchangeGenericMeshPipeline`

kind **class** · module `InterchangePipelines` · include `InterchangeGenericMeshPipeline.h` · base `InterchangePipelineBase` · python `unreal.InterchangeGenericMeshPipeline` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `import_static_meshes: bool` | VERIFIED | `import_static_meshes` |  |
| `combine_static_meshes: bool` | VERIFIED | `combine_static_meshes` | Deprecated in 5.8 (combine_static_meshes_behavior). Our GLBs hold one mesh: set nothing or try/except. |
| `combine_static_meshes_behavior` | VERIFIED | `combine_static_meshes_behavior` | 5.8-era. |
| `collision: bool` | VERIFIED | `collision` | False = no collision generated (we need none). Older versions: import_collision. |
| `import_collision: bool` | VERIFIED | `import_collision` |  |
| `build_nanite: bool` | VERIFIED | `build_nanite` | Recommend False for v1 (small low-poly props, WPO foliage). |
| `generate_lightmap_u_vs: bool` | VERIFIED | `generate_lightmap_u_vs` | False (no static lighting). |
| `build_reversed_index_buffer: bool` | VERIFIED | `build_reversed_index_buffer` |  |
| `distance_field_resolution_scale: float` | VERIFIED | `distance_field_resolution_scale` | Mesh distance fields feed software Lumen. |
| `generate_distance_field_as_if_two_sided: bool` | VERIFIED | `generate_distance_field_as_if_two_sided` | True for foliage cards. |

### `unreal.InterchangeGenericMaterialPipeline`

kind **class** · module `InterchangePipelines` · include `InterchangeGenericMaterialPipeline.h` · base `InterchangePipelineBase` · python `unreal.InterchangeGenericMaterialPipeline` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `import_materials: bool` | VERIFIED | `import_materials` |  |
| `material_import: InterchangeMaterialImportOption` | VERIFIED | `material_import` | IMPORT_AS_MATERIAL_INSTANCES (glTF -> instances of Epic glTF parent materials). |
| `parent_material: SoftObjectPath` | VERIFIED | `parent_material` | Leave empty unless we provide our own parent. |
| `create_material_instance_for_parent: bool` | VERIFIED | `create_material_instance_for_parent` |  |
| `search_location: InterchangeMaterialSearchLocation` | VERIFIED | `search_location` | LOCAL: never reuse another asset's materials. |
| `texture_pipeline: InterchangeGenericTexturePipeline` | VERIFIED | `texture_pipeline` |  |

### `unreal.InterchangeGenericTexturePipeline`

kind **class** · module `InterchangePipelines` · include `InterchangeGenericTexturePipeline.h` · base `InterchangePipelineBase` · python `unreal.InterchangeGenericTexturePipeline` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `import_textures: bool` | VERIFIED | `import_textures` |  |
| `detect_normal_map_texture: bool` | VERIFIED | `detect_normal_map_texture` |  |
| `allow_non_power_of_two: bool` | VERIFIED | `allow_non_power_of_two` |  |

### `unreal.InterchangeGLTFPipeline`

kind **class** · module `InterchangePipelines` · include `InterchangeglTFPipeline.h` · base `InterchangePipelineBase` · python `unreal.InterchangeGLTFPipeline` · class VERIFIED · side editor_python

> Exists; in the default glTF stack it maps glTF materials onto Epic's glTF material library. Python file name is "InterchangeglTFPipeline.h" (lower-case gl).

| member | conf | python | note |
|---|---|---|---|
| `pipeline_display_name: str` | VERIFIED | `pipeline_display_name` |  |

### `unreal.InterchangeGenericAudioPipeline`

kind **class** · module `InterchangePipelines` · include `InterchangeGenericAudioPipeline.h` · base `InterchangePipelineBase` · python `unreal.InterchangeGenericAudioPipeline` · class UNSURE · side editor_python

> Present in the 5.8 docs; availability in 5.5 is UNSURE. Audio recipe uses SoundFactory first.

| member | conf | python | note |
|---|---|---|---|
| `import_sounds: bool` | VERIFIED | `import_sounds` |  |

### `unreal.InterchangeEnums`

kind **enum** · module `InterchangePipelines` · include `various` · class VERIFIED · side editor_python

> Python enum members.

| member | conf | python | note |
|---|---|---|---|
| `unreal.InterchangeForceMeshType.IFMT_STATIC_MESH` | VERIFIED | `InterchangeForceMeshType.IFMT_STATIC_MESH` |  |
| `unreal.InterchangeVertexColorImportOption.IVCIO_IGNORE` | VERIFIED | `InterchangeVertexColorImportOption.IVCIO_IGNORE` |  |
| `unreal.InterchangeMaterialImportOption.IMPORT_AS_MATERIAL_INSTANCES` | VERIFIED | `InterchangeMaterialImportOption.IMPORT_AS_MATERIAL_INSTANCES` |  |
| `unreal.InterchangeMaterialSearchLocation.LOCAL` | VERIFIED | `InterchangeMaterialSearchLocation.LOCAL` |  |

### `unreal.SoundFactory`

kind **class** · module `AudioEditor` · include `SoundFactory.h` · base `Factory` · python `unreal.SoundFactory` · class VERIFIED · side editor_python

> Legacy WAV importer. Check factory.get_editor_property("formats") for "ogg" at runtime before importing OGG.

| member | conf | python | note |
|---|---|---|---|
| `formats: Array[str]` | VERIFIED | `formats` | On UE 5.8.4 (2026-11-27) the setup logged: wav, aif, aiff, ogg, flac, opus, mp3. OGG imports work (all 239 sounds imported through SoundFactory). [real build 2026-11-27] |
| `auto_create_cue: bool` | VERIFIED | `auto_create_cue` | False: we want plain SoundWaves. |

### `unreal.FontFileImportFactory`

kind **class** · module `UnrealEd` · include `FontFileImportFactory.h` · base `Factory` · python `unreal.FontFileImportFactory` · class VERIFIED · side editor_python

> Imports TTF/OTF as FontFace (+ optionally a Font). Used for the UFont fallback path of the HUD.

| member | conf | python | note |
|---|---|---|---|
| `formats: Array[str]` | VERIFIED | `formats` |  |
| `batch_create_font_asset` | VERIFIED | `batch_create_font_asset` | Enum semantics UNSURE; prefer creating the Font asset explicitly. |

### `unreal.AssetRegistry`

kind **class** · module `AssetRegistry` · include `IAssetRegistry.h` · base `Interface` · python `unreal.AssetRegistry` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `get_assets_by_path(package_path, recursive=False, include_only_on_disk_assets=False) -> Array[AssetData]` | VERIFIED | `get_assets_by_path` |  |
| `scan_paths_synchronous(paths, force_rescan=False, ...)` | VERIFIED | `scan_paths_synchronous` | Call on the destination folder after import before querying. |
| `is_loading_assets() -> bool` | VERIFIED | `is_loading_assets` | Wait (tick callback) until False before importing. |
| `wait_for_completion()` | VERIFIED | `wait_for_completion` |  |
| `get_sub_paths(base_path, recurse) -> Array[str]` | VERIFIED | `get_sub_paths` |  |

### `unreal.AssetRegistryHelpers`

kind **class** · module `AssetRegistry` · include `AssetRegistryHelpers.h` · base `Object` · python `unreal.AssetRegistryHelpers` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `get_asset_registry() -> AssetRegistry` | VERIFIED | `get_asset_registry` |  |
| `get_asset(asset_data) -> Object` | VERIFIED | `get_asset` |  |

### `unreal.AssetData`

kind **struct** · module `CoreUObject` · include `AssetData.h` · base `StructBase` · python `unreal.AssetData` · class VERIFIED · side editor_python

> Object path = f"{package_name}.{asset_name}". object_path was removed in 5.1+.

| member | conf | python | note |
|---|---|---|---|
| `package_name: Name` | VERIFIED | `package_name` |  |
| `package_path: Name` | VERIFIED | `package_path` |  |
| `asset_name: Name` | VERIFIED | `asset_name` |  |
| `asset_class_path: TopLevelAssetPath` | VERIFIED | `asset_class_path` | 5.1+: str(ad.asset_class_path.asset_name) == "StaticMesh". asset_class (Name) still present but deprecated. |
| `asset_class: Name` | VERIFIED | `asset_class` | Deprecated since 5.1; fallback only. |
| `get_asset() -> Object` | VERIFIED | `get_asset` |  |
| `is_redirector() -> bool` | VERIFIED | `is_redirector` |  |

### `unreal.TopLevelAssetPath`

kind **struct** · module `CoreUObject` · include `TopLevelAssetPath.h` · base `StructBase` · python `unreal.TopLevelAssetPath` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `package_name: Name` | VERIFIED | `package_name` | e.g. /Script/Engine |
| `asset_name: Name` | VERIFIED | `asset_name` | e.g. StaticMesh |

### `unreal.EditorAssetLibrary`

kind **class** · module `EditorScriptingUtilities` · include `EditorAssetLibrary.h` · base `BlueprintFunctionLibrary` · python `unreal.EditorAssetLibrary` · class VERIFIED · side editor_python

> Still present in 5.8; EditorAssetSubsystem is the newer twin with the same method names.

| member | conf | python | note |
|---|---|---|---|
| `does_asset_exist(asset_path) -> bool` | VERIFIED | `does_asset_exist` |  |
| `does_directory_exist(directory_path) -> bool` | VERIFIED | `does_directory_exist` |  |
| `list_assets(directory_path, recursive=True, include_folder=False) -> Array[str]` | VERIFIED | `list_assets` | Returns object paths like /Game/X/Y.Y |
| `load_asset(asset_path) -> Object` | VERIFIED | `load_asset` |  |
| `save_asset(asset_to_save, only_if_is_dirty=True) -> bool` | VERIFIED | `save_asset` |  |
| `save_loaded_asset(asset_to_save, only_if_is_dirty=True) -> bool` | VERIFIED | `save_loaded_asset` |  |
| `save_directory(directory_path, only_if_is_dirty=True, recursive=True) -> bool` | VERIFIED | `save_directory` |  |
| `delete_asset(asset_path_to_delete) -> bool` | VERIFIED | `delete_asset` |  |
| `delete_directory(directory_path) -> bool` | VERIFIED | `delete_directory` |  |
| `make_directory(directory_path) -> bool` | VERIFIED | `make_directory` |  |
| `find_asset_data(asset_path) -> AssetData` | VERIFIED | `find_asset_data` |  |

### `unreal.EditorAssetSubsystem`

kind **class** · module `UnrealEd` · include `EditorAssetSubsystem.h` · base `EditorSubsystem` · python `unreal.EditorAssetSubsystem` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `unreal.get_editor_subsystem(unreal.EditorAssetSubsystem).save_loaded_asset(asset, only_if_is_dirty=True)` | VERIFIED | `save_loaded_asset` |  |

### `unreal.EditorLoadingAndSavingUtils`

kind **class** · module `UnrealEd` · include `FileHelpers.h` · base `Object` · python `unreal.EditorLoadingAndSavingUtils` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `save_dirty_packages(save_map_packages, save_content_packages) -> bool` | VERIFIED | `save_dirty_packages` | save_dirty_packages(False, True) after the whole setup. |

### `unreal.StaticMesh (python)`

kind **class** · module `Engine` · include `StaticMesh.h` · base `StreamableRenderAsset` · python `unreal.StaticMesh` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `get_bounds() -> BoxSphereBounds` | VERIFIED | `get_bounds` | cm, mesh-local. |
| `get_bounding_box() -> Box` | VERIFIED | `get_bounding_box` |  |
| `static_materials: Array[StaticMaterial]` | VERIFIED | `static_materials` | mesh.get_editor_property("static_materials") -> each .material_slot_name, .material_interface |
| `get_num_triangles(lod_index) -> int32` | VERIFIED | `get_num_triangles` |  |
| `nanite_settings: MeshNaniteSettings` | VERIFIED | `nanite_settings` |  |

### `unreal.IKRigController` (new)

kind **class** · module `-` · include `-` · python `unreal.IKRigController` · class VERIFIED · side editor_python

> IK Rig asset controller, driven entirely from Python (no editor UI). apply_auto_generated_retarget_definition gave the same 29 chains on the Tripo woman and on Manny (Spine, Neck, Head, legs, feet, clavicles, arms, fingers, metacarpals; retarget root pelvis). Module / header not recorded by the report. Called from a headless -run=pythonscript in UE 5.8.4 on 2026-11-27 (docs/handoff/pc_runs/2026-11-27/REPORT.md, Round 7, B3). [real build 2026-11-27, round 7]

| member | conf | python | note |
|---|---|---|---|
| `unreal.IKRigController.get_controller(rig) -> IKRigController` | VERIFIED | `get_controller` | [real build 2026-11-27, round 7] |
| `set_skeletal_mesh(mesh)` | VERIFIED | `set_skeletal_mesh` | [real build 2026-11-27, round 7] |
| `apply_auto_generated_retarget_definition()` | VERIFIED | `apply_auto_generated_retarget_definition` | [real build 2026-11-27, round 7] |
| `apply_auto_fbik()` | VERIFIED | `apply_auto_fbik` | [real build 2026-11-27, round 7] |
| `get_retarget_chains()` | VERIFIED | `get_retarget_chains` | [real build 2026-11-27, round 7] |
| `get_retarget_root()` | VERIFIED | `get_retarget_root` | [real build 2026-11-27, round 7] |

### `unreal.IKRetargeterController` (new)

kind **class** · module `-` · include `-` · python `unreal.IKRetargeterController` · class VERIFIED · side editor_python

> IK Retargeter asset controller, driven from Python. How the controller object was obtained is not recorded in the report. Module / header not recorded. Called from a headless -run=pythonscript in UE 5.8.4 on 2026-11-27 (docs/handoff/pc_runs/2026-11-27/REPORT.md, Round 7, B3). [real build 2026-11-27, round 7]

| member | conf | python | note |
|---|---|---|---|
| `set_ik_rig(RetargetSourceOrTarget, rig)` | VERIFIED | `set_ik_rig` | First argument: an unreal.RetargetSourceOrTarget value (source / target). [real build 2026-11-27, round 7] |
| `add_default_ops()` | VERIFIED | `add_default_ops` | [real build 2026-11-27, round 7] |
| `auto_map_chains(AutoMapChainType, bool)` | VERIFIED | `auto_map_chains` | Called with the FUZZY type of unreal.AutoMapChainType; meaning of the bool not recorded. [real build 2026-11-27, round 7] |
| `auto_align_all_bones()` | VERIFIED | `auto_align_all_bones` | [real build 2026-11-27, round 7] |

### `unreal.IKRetargetBatchOperation` (new)

kind **class** · module `-` · include `IKRetargetBatchOperation.h` · python `unreal.IKRetargetBatchOperation` · class VERIFIED · side editor_python

> Batch retarget of animation assets onto another skeleton. Result tonight: MF_Unarmed_Walk_Fwd_woman and MM_Idle_woman on the woman's own skeleton, but playing them collapses the figure (head and pelvis within 0.5 cm, bounds ~2 cm: a ~1/100 translation scale, almost certainly the Tripo FBX's units / armature scale). Next try: apply the rig scale in Blender before import. Called from a headless -run=pythonscript in UE 5.8.4 on 2026-11-27 (docs/handoff/pc_runs/2026-11-27/REPORT.md, Round 7, B3). [real build 2026-11-27, round 7]

| member | conf | python | note |
|---|---|---|---|
| `duplicate_and_retarget(assets_to_retarget: Array[AssetData], source_mesh, target_mesh, ik_retarget_asset, search, replace, prefix, suffix, target_path, use_source_path, include_referenced_assets, overwrite_existing_files)` | VERIFIED, **DEPRECATED 5.8** | `duplicate_and_retarget` | Needs AssetData (not loaded assets) in assets_to_retarget. DEPRECATED in 5.8 in favour of RunBatchRetarget(FIKRetargetBatchOperationInputs) - IKRetargetBatchOperation.h:194, 205. [real build 2026-11-27, round 7] |
| `run_batch_retarget(inputs)` | KNOWN | `run_batch_retarget` | Python name of the 5.8 replacement RunBatchRetarget(FIKRetargetBatchOperationInputs) (IKRetargetBatchOperation.h:194, 205); named by the report, not called tonight. [real build 2026-11-27, round 7] |

### `unreal.Skeleton (python)` (new)

kind **class** · module `Engine` · include `Animation/Skeleton.h` · python `unreal.Skeleton` · class VERIFIED · side editor_python

> Called from a headless -run=pythonscript in UE 5.8.4 on 2026-11-27 (docs/handoff/pc_runs/2026-11-27/REPORT.md, Round 7, B3). [real build 2026-11-27, round 7]

| member | conf | python | note |
|---|---|---|---|
| `compatible_skeletons: Array[...]` | VERIFIED | `compatible_skeletons` | Read / write. Adding Manny's SK_Mannequin to the woman skeleton's list lets PlayAnimation play MM_Idle, but the mesh is wrecked (bind poses and local bone axes differ although the names match): name-based playback is not enough. Element type not recorded. [real build 2026-11-27, round 7] |

### `unreal.SkeletalMesh (python)` (new)

kind **class** · module `Engine` · include `Engine/SkeletalMesh.h` · python `unreal.SkeletalMesh` · class VERIFIED · side editor_python

> Called from a headless -run=pythonscript in UE 5.8.4 on 2026-11-27 (docs/handoff/pc_runs/2026-11-27/REPORT.md, Round 7, B3). [real build 2026-11-27, round 7]

| member | conf | python | note |
|---|---|---|---|
| `skeleton: Skeleton` | VERIFIED | `skeleton` | READ-ONLY from Python on 5.8.4 (cannot re-point an imported mesh to another skeleton). Also: Interchange ignored a skeleton set on the pipeline passed as AssetImportTask options (the mesh still got its own skeleton). [real build 2026-11-27, round 7] |

### `unreal.StaticMeshEditorSubsystem`

kind **class** · module `StaticMeshEditor` · include `StaticMeshEditorSubsystem.h` · base `EditorSubsystem` · python `unreal.StaticMeshEditorSubsystem` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `get_number_materials(static_mesh) -> int32` | VERIFIED | `get_number_materials` |  |
| `get_nanite_settings(static_mesh) -> MeshNaniteSettings` | VERIFIED | `get_nanite_settings` |  |
| `set_nanite_settings(static_mesh, nanite_settings, apply_changes=True)` | VERIFIED | `set_nanite_settings` |  |
| `remove_collisions(static_mesh) -> bool` | VERIFIED | `remove_collisions` |  |
| `get_lod_count(static_mesh) -> int32` | VERIFIED | `get_lod_count` |  |

### `unreal.MaterialFactoryNew`

kind **class** · module `UnrealEd` · include `MaterialFactoryNew.h` · base `Factory` · python `unreal.MaterialFactoryNew` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `unreal.MaterialFactoryNew()` | KNOWN |  | asset_tools.create_asset(name, "/Game/Sunturn/Gen/Materials", unreal.Material, unreal.MaterialFactoryNew()) |

### `unreal.MaterialInstanceConstantFactoryNew`

kind **class** · module `UnrealEd` · include `MaterialInstanceConstantFactoryNew.h` · base `Factory` · python `unreal.MaterialInstanceConstantFactoryNew` · class VERIFIED · side editor_python

> initial_parent is NOT exposed to Python; create, then MaterialEditingLibrary.set_material_instance_parent().

| member | conf | python | note |
|---|---|---|---|
| `unreal.MaterialInstanceConstantFactoryNew()` | KNOWN |  |  |

### `unreal.MaterialInstanceConstant` (new)

kind **class** · module `Engine` · include `MaterialInstanceConstant.h` · base `MaterialInstance` · python `unreal.MaterialInstanceConstant` · class VERIFIED · side editor_python

> What the glTF import creates per glTF material on 5.8.4: /Game/Sunturn/Gen/Meshes/<id>/<id>/Materials/<slot>, parent = engine plugin content /InterchangeAssets/gltf/MaterialInstances/MI_Default_Opaque (not ours). Python names checked in UE 5.8.4 with a headless -run=pythonscript on 2026-11-27 (docs/handoff/pc_runs/2026-11-27/REPORT.md R3.3). [real build 2026-11-27, round 3]

| member | conf | python | note |
|---|---|---|---|
| `base_property_overrides: MaterialInstanceBasePropertyOverrides` | VERIFIED | `base_property_overrides` | Read with get_editor_property (returns a copy of the struct), change, write back with set_editor_property('base_property_overrides', bpo). C++: UMaterialInstance::BasePropertyOverrides. Checked in UE 5.8.4 (headless -run=pythonscript) on 2026-11-27. [real build 2026-11-27, round 3] |
| `parent: MaterialInterface` | VERIFIED | `parent` | Same property as UMaterialInstance::Parent. On 5.8.4 imports: /InterchangeAssets/gltf/MaterialInstances/MI_Default_Opaque. [real build 2026-11-27, round 3] |

### `unreal.MaterialInstanceBasePropertyOverrides` (new)

kind **struct** · module `Engine` · include `MaterialInstanceBasePropertyOverrides.h` · base `StructBase` · python `unreal.MaterialInstanceBasePropertyOverrides` · class VERIFIED · side editor_python

> C++ FMaterialInstanceBasePropertyOverrides: bOverride_UsageFlags (line 78) and UsageFlags (line 142) - Engine/Public/Materials/MaterialInstanceBasePropertyOverrides.h (5.8.4, read from the 5.8.4 source). Overridden usage flags count as overridden base properties (MaterialInstance.cpp:5713), which gives the instance its own static-permutation shader map (line 2422); UMaterialInstance::SetUsageByFlag is MaterialInstance.cpp:1746-1753. Without the instanced-mesh usage, UMaterialInstance::SetMaterialUsage auto-fixes only in the editor outside Play (GIsEditor && !bIsGame), so -game and cooked builds draw the Default Material ('missing usage flag InstancedStaticMeshes'). The two int fields do NOT appear in dir(): use get/set_editor_property. [real build 2026-11-27, round 3]

| member | conf | python | note |
|---|---|---|---|
| `override_usage_flags: int` | VERIFIED | `override_usage_flags` | Bit mask of usages this instance overrides (C++ bOverride_UsageFlags, line 78). Before the fix on the imported instances: 262144 (bit 18). Checked in UE 5.8.4 (headless -run=pythonscript) on 2026-11-27. [real build 2026-11-27, round 3] |
| `usage_flags: int` | VERIFIED | `usage_flags` | Bit mask of usage values (C++ UsageFlags, line 142). Before the fix: 38010881. Checked in UE 5.8.4 on 2026-11-27. [real build 2026-11-27, round 3] |
| `usage bit 7 = EMaterialUsage::MATUSAGE_InstancedStaticMeshes` | VERIFIED |  | EMaterialUsage::MATUSAGE_InstancedStaticMeshes = 7 - Engine/Public/Materials/MaterialInterface.h (5.8.4, read from the 5.8.4 source; line not quoted). The setup ORs 1 << 7 into both fields (importer.ISM_USAGE_BIT); after that the next -game run had no LogMaterial warning and drew the imported materials on instanced meshes. [real build 2026-11-27, round 3] |

### `unreal.MaterialEditingLibrary`

kind **class** · module `MaterialEditor` · include `MaterialEditingLibrary.h` · base `BlueprintFunctionLibrary` · python `unreal.MaterialEditingLibrary` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `create_material_expression(material, expression_class, node_pos_x=0, node_pos_y=0) -> MaterialExpression` | VERIFIED | `create_material_expression` |  |
| `connect_material_expressions(from_expression, from_output_name, to_expression, to_input_name) -> bool` | VERIFIED | `connect_material_expressions` | "" = first output / first input. Check the bool. |
| `connect_material_property(from_expression, from_output_name, property_) -> bool` | VERIFIED | `connect_material_property` | Keyword is property_ (trailing underscore). |
| `recompile_material(material)` | VERIFIED | `recompile_material` | Returns None in older versions, list of strings in 5.8. |
| `layout_material_expressions(material)` | VERIFIED | `layout_material_expressions` |  |
| `delete_all_material_expressions(material)` | VERIFIED | `delete_all_material_expressions` |  |
| `get_material_expression_input_names(material_expression) -> Array[str]` | VERIFIED | `get_material_expression_input_names` | Runtime discovery of pin names (use before connecting by name). |
| `get_material_expression_output_names(material_expression) -> Array[str]` | VERIFIED | `get_material_expression_output_names` |  |
| `set_material_instance_parent(instance, new_parent)` | VERIFIED | `set_material_instance_parent` |  |
| `set_material_instance_scalar_parameter_value(instance, parameter_name, value, association=GLOBAL_PARAMETER) -> bool` | VERIFIED | `set_material_instance_scalar_parameter_value` |  |
| `set_material_instance_vector_parameter_value(instance, parameter_name, value, association=GLOBAL_PARAMETER) -> bool` | VERIFIED | `set_material_instance_vector_parameter_value` |  |
| `set_material_instance_texture_parameter_value(instance, parameter_name, value, association=GLOBAL_PARAMETER) -> bool` | VERIFIED | `set_material_instance_texture_parameter_value` |  |
| `update_material_instance(instance)` | VERIFIED | `update_material_instance` | Used by the setup since Round 3: importer.allow_instancing calls it after writing base_property_overrides back onto a MaterialInstanceConstant; ran on UE 5.8.4 on 2026-11-27 (setup log: 'instanced-mesh usage set on' for cal_axes, cal_board, cal_cube). [real build 2026-11-27, round 3] |
| `get_scalar_parameter_names(material) -> Array[Name]` | VERIFIED | `get_scalar_parameter_names` | Takes any MaterialInterface: the import script records parameter names of every imported material into gen_manifest.json. |
| `get_vector_parameter_names(material) -> Array[Name]` | VERIFIED | `get_vector_parameter_names` |  |
| `get_texture_parameter_names(material) -> Array[Name]` | VERIFIED | `get_texture_parameter_names` |  |
| `get_material_instance_scalar_parameter_value(instance, parameter_name, association=GLOBAL_PARAMETER) -> float` | VERIFIED | `get_material_instance_scalar_parameter_value` |  |
| `get_material_instance_vector_parameter_value(instance, parameter_name, association=GLOBAL_PARAMETER) -> LinearColor` | VERIFIED | `get_material_instance_vector_parameter_value` |  |
| `set_material_usage(material, usage) -> bool` | VERIFIED | `set_material_usage` | Deprecated in 5.8 in favour of set_base_material_usage; exists in older versions. Try set_base_material_usage first, then this. |
| `set_base_material_usage(material, usage, value=True)` | VERIFIED | `set_base_material_usage` | Late addition (5.8 docs). |
| `get_statistics(material) -> MaterialStatistics` | VERIFIED | `get_statistics` | num_pixel_shader_instructions > 0 is a usable "it compiled" heuristic in versions where recompile_material returns None. |

### `unreal.Material (python)`

kind **class** · module `Engine` · include `Material.h` · base `MaterialInterface` · python `unreal.Material` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `blend_mode: BlendMode` | VERIFIED | `blend_mode` |  |
| `shading_model: MaterialShadingModel` | VERIFIED | `shading_model` |  |
| `two_sided: bool` | VERIFIED | `two_sided` |  |
| `material_domain: MaterialDomain` | VERIFIED | `material_domain` | MD_POST_PROCESS for the painterly filter. |
| `blendable_location: BlendableLocation` | VERIFIED | `blendable_location` | Enum names changed in 5.3 (BL_AFTER_TONEMAPPING -> BL_SCENE_COLOR_AFTER_TONEMAPPING). Try new name, then old via getattr. |
| `opacity_mask_clip_value: float` | VERIFIED | `opacity_mask_clip_value` |  |
| `used_with_instanced_static_meshes: bool` | VERIFIED | `used_with_instanced_static_meshes` | Set True on every material that goes on ISM, then recompile. |
| `is_sky: bool` | VERIFIED | `is_sky` | For the star dome material. |
| `disable_depth_test: bool` | VERIFIED | `disable_depth_test` |  |

### `unreal.MaterialEnums`

kind **enum** · module `Engine` · include `various` · class VERIFIED · side editor_python

> Python enum members (C++ casing differs).

| member | conf | python | note |
|---|---|---|---|
| `unreal.MaterialProperty.MP_BASE_COLOR` | VERIFIED | `MaterialProperty.MP_BASE_COLOR` |  |
| `unreal.MaterialProperty.MP_EMISSIVE_COLOR` | VERIFIED | `MaterialProperty.MP_EMISSIVE_COLOR` |  |
| `unreal.MaterialProperty.MP_OPACITY` | VERIFIED | `MaterialProperty.MP_OPACITY` |  |
| `unreal.MaterialProperty.MP_OPACITY_MASK` | VERIFIED | `MaterialProperty.MP_OPACITY_MASK` |  |
| `unreal.MaterialProperty.MP_ROUGHNESS` | VERIFIED | `MaterialProperty.MP_ROUGHNESS` |  |
| `unreal.MaterialProperty.MP_METALLIC` | VERIFIED | `MaterialProperty.MP_METALLIC` |  |
| `unreal.MaterialProperty.MP_SPECULAR` | VERIFIED | `MaterialProperty.MP_SPECULAR` |  |
| `unreal.MaterialProperty.MP_NORMAL` | VERIFIED | `MaterialProperty.MP_NORMAL` |  |
| `unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET` | VERIFIED | `MaterialProperty.MP_WORLD_POSITION_OFFSET` |  |
| `unreal.MaterialProperty.MP_AMBIENT_OCCLUSION` | VERIFIED | `MaterialProperty.MP_AMBIENT_OCCLUSION` |  |
| `unreal.BlendMode.BLEND_OPAQUE / BLEND_MASKED / BLEND_TRANSLUCENT / BLEND_ADDITIVE` | VERIFIED | `BlendMode.BLEND_ADDITIVE` |  |
| `unreal.MaterialShadingModel.MSM_UNLIT / MSM_DEFAULT_LIT / MSM_TWO_SIDED_FOLIAGE` | VERIFIED | `MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE` |  |
| `unreal.MaterialDomain.MD_SURFACE / MD_POST_PROCESS / MD_VOLUME` | VERIFIED | `MaterialDomain.MD_POST_PROCESS` |  |
| `unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING` | VERIFIED | `BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING` |  |
| `unreal.BlendableLocation.BL_SCENE_COLOR_BEFORE_BLOOM` | VERIFIED | `BlendableLocation.BL_SCENE_COLOR_BEFORE_BLOOM` |  |
| `unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0 (= 14)` | VERIFIED | `SceneTextureId.PPI_POST_PROCESS_INPUT0` |  |
| `unreal.SceneTextureId.PPI_SCENE_DEPTH (= 1)` | VERIFIED | `SceneTextureId.PPI_SCENE_DEPTH` |  |
| `unreal.SceneTextureId.PPI_SCENE_COLOR (= 0)` | VERIFIED | `SceneTextureId.PPI_SCENE_COLOR` |  |
| `unreal.CustomMaterialOutputType.CMOT_FLOAT1..CMOT_FLOAT4` | VERIFIED | `CustomMaterialOutputType.CMOT_FLOAT3` |  |
| `unreal.MaterialSamplerType.SAMPLERTYPE_COLOR / SAMPLERTYPE_LINEAR_COLOR` | VERIFIED | `MaterialSamplerType.SAMPLERTYPE_COLOR` |  |
| `unreal.NoiseFunction.NOISEFUNCTION_SIMPLEX_TEX` | VERIFIED | `NoiseFunction.NOISEFUNCTION_SIMPLEX_TEX` |  |

### `unreal.MaterialExpressionCustom`

kind **class** · module `Engine` · include `MaterialExpressionCustom.h` · base `MaterialExpression` · python `unreal.MaterialExpressionCustom` · class VERIFIED · side editor_python

> inputs = [unreal.CustomInput(input_name="UV"), ...] via set_editor_property("inputs", [...]) BEFORE connecting; pin names = input_name values. Output pin "" (first). code = HLSL body with return statement. Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `code` | VERIFIED | `code` |  |
| `output_type` | VERIFIED | `output_type` |  |
| `description` | VERIFIED | `description` |  |
| `inputs` | VERIFIED | `inputs` |  |
| `additional_outputs` | VERIFIED | `additional_outputs` |  |
| `additional_defines` | VERIFIED | `additional_defines` |  |
| `include_file_paths` | VERIFIED | `include_file_paths` |  |

### `unreal.MaterialExpressionTime`

kind **class** · module `Engine` · include `MaterialExpressionTime.h` · base `MaterialExpression` · python `unreal.MaterialExpressionTime` · class VERIFIED · side editor_python

> No inputs. Output "". Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `ignore_pause` | VERIFIED | `ignore_pause` |  |
| `period` | VERIFIED | `period` |  |

### `unreal.MaterialExpressionConstant`

kind **class** · module `Engine` · include `MaterialExpressionConstant.h` · base `MaterialExpression` · python `unreal.MaterialExpressionConstant` · class VERIFIED · side editor_python

> Output "". Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `r` | VERIFIED | `r` |  |

### `unreal.MaterialExpressionConstant3Vector`

kind **class** · module `Engine` · include `MaterialExpressionConstant3Vector.h` · base `MaterialExpression` · python `unreal.MaterialExpressionConstant3Vector` · class VERIFIED · side editor_python

> constant is a LinearColor. Outputs "", R, G, B (UNSURE names). Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `constant` | VERIFIED | `constant` |  |

### `unreal.MaterialExpressionScalarParameter`

kind **class** · module `Engine` · include `MaterialExpressionScalarParameter.h` · base `MaterialExpression` · python `unreal.MaterialExpressionScalarParameter` · class VERIFIED · side editor_python

> Output "". Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `parameter_name` | VERIFIED | `parameter_name` |  |
| `default_value` | VERIFIED | `default_value` |  |
| `use_custom_primitive_data` | VERIFIED | `use_custom_primitive_data` |  |
| `primitive_data_index` | VERIFIED | `primitive_data_index` |  |

### `unreal.MaterialExpressionVectorParameter`

kind **class** · module `Engine` · include `MaterialExpressionVectorParameter.h` · base `MaterialExpression` · python `unreal.MaterialExpressionVectorParameter` · class VERIFIED · side editor_python

> Outputs "", R, G, B, A (UNSURE names); use "" for RGB(A). Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `parameter_name` | VERIFIED | `parameter_name` |  |
| `default_value` | VERIFIED | `default_value` |  |

### `unreal.MaterialExpressionTextureSampleParameter2D`

kind **class** · module `Engine` · include `MaterialExpressionTextureSampleParameter2D.h` · base `MaterialExpression` · python `unreal.MaterialExpressionTextureSampleParameter2D` · class VERIFIED · side editor_python

> Inputs "UVs" (UNSURE). Outputs "RGB","R","G","B","A","RGBA" (UNSURE) - "" gives RGB. Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `parameter_name` | VERIFIED | `parameter_name` |  |
| `texture` | VERIFIED | `texture` |  |
| `sampler_type` | VERIFIED | `sampler_type` |  |

### `unreal.MaterialExpressionTextureCoordinate`

kind **class** · module `Engine` · include `MaterialExpressionTextureCoordinate.h` · base `MaterialExpression` · python `unreal.MaterialExpressionTextureCoordinate` · class VERIFIED · side editor_python

> Output "". Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `coordinate_index` | VERIFIED | `coordinate_index` |  |
| `u_tiling` | VERIFIED | `u_tiling` |  |
| `v_tiling` | VERIFIED | `v_tiling` |  |

### `unreal.MaterialExpressionVertexColor`

kind **class** · module `Engine` · include `MaterialExpressionVertexColor.h` · base `MaterialExpression` · python `unreal.MaterialExpressionVertexColor` · class VERIFIED · side editor_python

> Outputs "", R, G, B, A (UNSURE). Our assets carry no vertex colour. Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `(no editable properties)` | VERIFIED |  | Class page exists. |

### `unreal.MaterialExpressionWorldPosition`

kind **class** · module `Engine` · include `MaterialExpressionWorldPosition.h` · base `MaterialExpression` · python `unreal.MaterialExpressionWorldPosition` · class VERIFIED · side editor_python

> Output "" (absolute world position, cm). Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `world_position_shader_offset` | VERIFIED | `world_position_shader_offset` |  |

### `unreal.MaterialExpressionCameraPositionWS`

kind **class** · module `Engine` · include `MaterialExpressionCameraPositionWS.h` · base `MaterialExpression` · python `unreal.MaterialExpressionCameraPositionWS` · class VERIFIED · side editor_python

> Output "". Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `(no editable properties)` | VERIFIED |  | Class page exists. |

### `unreal.MaterialExpressionObjectPositionWS`

kind **class** · module `Engine` · include `MaterialExpressionObjectPositionWS.h` · base `MaterialExpression` · python `unreal.MaterialExpressionObjectPositionWS` · class VERIFIED · side editor_python

> Output "". For ISM this is the component origin, not the instance (use PerInstanceCustomData or local position). Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `origin_type` | VERIFIED | `origin_type` |  |

### `unreal.MaterialExpressionPerInstanceRandom`

kind **class** · module `Engine` · include `MaterialExpressionPerInstanceRandom.h` · base `MaterialExpression` · python `unreal.MaterialExpressionPerInstanceRandom` · class VERIFIED · side editor_python

> Output "" in 0..1, per ISM instance. Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `(no editable properties)` | VERIFIED |  | Class page exists. |

### `unreal.MaterialExpressionPerInstanceCustomData`

kind **class** · module `Engine` · include `MaterialExpressionPerInstanceCustomData.h` · base `MaterialExpression` · python `unreal.MaterialExpressionPerInstanceCustomData` · class VERIFIED · side editor_python

> Reads ISM SetCustomDataValue slot data_index. Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `data_index` | VERIFIED | `data_index` |  |
| `const_default_value` | VERIFIED | `const_default_value` |  |

### `unreal.MaterialExpressionSceneTexture`

kind **class** · module `Engine` · include `MaterialExpressionSceneTexture.h` · base `MaterialExpression` · python `unreal.MaterialExpressionSceneTexture` · class VERIFIED · side editor_python

> Input "UVs" (UNSURE). Outputs "Color","Size","InvSize" (UNSURE) - "" = Color. Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `scene_texture_id` | VERIFIED | `scene_texture_id` |  |
| `filtered` | VERIFIED | `filtered` |  |

### `unreal.MaterialExpressionScreenPosition`

kind **class** · module `Engine` · include `MaterialExpressionScreenPosition.h` · base `MaterialExpression` · python `unreal.MaterialExpressionScreenPosition` · class VERIFIED · side editor_python

> Outputs "ViewportUV","PixelPosition" in 5.x (UNSURE names). Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `(no editable properties)` | VERIFIED |  | Class page exists. |

### `unreal.MaterialExpressionMultiply`

kind **class** · module `Engine` · include `MaterialExpressionMultiply.h` · base `MaterialExpression` · python `unreal.MaterialExpressionMultiply` · class VERIFIED · side editor_python

> Inputs "A","B". Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `const_a` | VERIFIED | `const_a` |  |
| `const_b` | VERIFIED | `const_b` |  |

### `unreal.MaterialExpressionAdd`

kind **class** · module `Engine` · include `MaterialExpressionAdd.h` · base `MaterialExpression` · python `unreal.MaterialExpressionAdd` · class VERIFIED · side editor_python

> Inputs "A","B". Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `const_a` | VERIFIED | `const_a` |  |
| `const_b` | VERIFIED | `const_b` |  |

### `unreal.MaterialExpressionSubtract`

kind **class** · module `Engine` · include `MaterialExpressionSubtract.h` · base `MaterialExpression` · python `unreal.MaterialExpressionSubtract` · class VERIFIED · side editor_python

> Inputs "A","B". Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `const_a` | VERIFIED | `const_a` |  |
| `const_b` | VERIFIED | `const_b` |  |

### `unreal.MaterialExpressionLinearInterpolate`

kind **class** · module `Engine` · include `MaterialExpressionLinearInterpolate.h` · base `MaterialExpression` · python `unreal.MaterialExpressionLinearInterpolate` · class VERIFIED · side editor_python

> Inputs "A","B","Alpha". Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `const_a` | VERIFIED | `const_a` |  |
| `const_b` | VERIFIED | `const_b` |  |
| `const_alpha` | VERIFIED | `const_alpha` |  |

### `unreal.MaterialExpressionSine`

kind **class** · module `Engine` · include `MaterialExpressionSine.h` · base `MaterialExpression` · python `unreal.MaterialExpressionSine` · class VERIFIED · side editor_python

> Single input: connect with "". Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `period` | VERIFIED | `period` |  |

### `unreal.MaterialExpressionPanner`

kind **class** · module `Engine` · include `MaterialExpressionPanner.h` · base `MaterialExpression` · python `unreal.MaterialExpressionPanner` · class VERIFIED · side editor_python

> Inputs "Coordinate","Time","Speed" (UNSURE). Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `speed_x` | VERIFIED | `speed_x` |  |
| `speed_y` | VERIFIED | `speed_y` |  |
| `const_coordinate` | VERIFIED | `const_coordinate` |  |

### `unreal.MaterialExpressionFresnel`

kind **class** · module `Engine` · include `MaterialExpressionFresnel.h` · base `MaterialExpression` · python `unreal.MaterialExpressionFresnel` · class VERIFIED · side editor_python

> Inputs "ExponentIn","BaseReflectFractionIn","Normal" (UNSURE). Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `exponent` | VERIFIED | `exponent` |  |
| `base_reflect_fraction` | VERIFIED | `base_reflect_fraction` |  |

### `unreal.MaterialExpressionDepthFade`

kind **class** · module `Engine` · include `MaterialExpressionDepthFade.h` · base `MaterialExpression` · python `unreal.MaterialExpressionDepthFade` · class VERIFIED · side editor_python

> Inputs "Opacity","FadeDistance" (UNSURE). Translucent materials only. Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `fade_distance_default` | VERIFIED | `fade_distance_default` |  |
| `opacity_default` | VERIFIED | `opacity_default` |  |

### `unreal.MaterialExpressionNoise`

kind **class** · module `Engine` · include `MaterialExpressionNoise.h` · base `MaterialExpression` · python `unreal.MaterialExpressionNoise` · class VERIFIED · side editor_python

> Inputs "Position","FilterWidth" (UNSURE). Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `noise_function` | VERIFIED | `noise_function` |  |
| `scale` | VERIFIED | `scale` |  |
| `quality` | VERIFIED | `quality` |  |
| `levels` | VERIFIED | `levels` |  |
| `output_min` | VERIFIED | `output_min` |  |
| `output_max` | VERIFIED | `output_max` |  |
| `turbulence` | VERIFIED | `turbulence` |  |
| `tiling` | VERIFIED | `tiling` |  |
| `repeat_size` | VERIFIED | `repeat_size` |  |

### `unreal.MaterialExpressionComponentMask`

kind **class** · module `Engine` · include `MaterialExpressionComponentMask.h` · base `MaterialExpression` · python `unreal.MaterialExpressionComponentMask` · class VERIFIED · side editor_python

> Single input "". Set r/g/b/a bools. Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `r` | VERIFIED | `r` |  |
| `g` | VERIFIED | `g` |  |
| `b` | VERIFIED | `b` |  |
| `a` | VERIFIED | `a` |  |

### `unreal.MaterialExpressionAppendVector`

kind **class** · module `Engine` · include `MaterialExpressionAppendVector.h` · base `MaterialExpression` · python `unreal.MaterialExpressionAppendVector` · class VERIFIED · side editor_python

> Inputs "A","B". Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `(no editable properties)` | VERIFIED |  | Class page exists. |

### `unreal.MaterialExpressionOneMinus`

kind **class** · module `Engine` · include `MaterialExpressionOneMinus.h` · base `MaterialExpression` · python `unreal.MaterialExpressionOneMinus` · class VERIFIED · side editor_python

> Single input "". Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `(no editable properties)` | VERIFIED |  | Class page exists. |

### `unreal.MaterialExpressionSaturate`

kind **class** · module `Engine` · include `MaterialExpressionSaturate.h` · base `MaterialExpression` · python `unreal.MaterialExpressionSaturate` · class VERIFIED · side editor_python

> Single input "". Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `(no editable properties)` | VERIFIED |  | Class page exists. |

### `unreal.MaterialExpressionPower`

kind **class** · module `Engine` · include `MaterialExpressionPower.h` · base `MaterialExpression` · python `unreal.MaterialExpressionPower` · class VERIFIED · side editor_python

> Inputs "Base","Exp" (UNSURE). Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `const_exponent` | VERIFIED | `const_exponent` |  |

### `unreal.MaterialExpressionClamp`

kind **class** · module `Engine` · include `MaterialExpressionClamp.h` · base `MaterialExpression` · python `unreal.MaterialExpressionClamp` · class VERIFIED · side editor_python

> Inputs "","Min","Max" (UNSURE). Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `min_default` | VERIFIED | `min_default` |  |
| `max_default` | VERIFIED | `max_default` |  |

### `unreal.MaterialExpressionDotProduct`

kind **class** · module `Engine` · include `MaterialExpressionDotProduct.h` · base `MaterialExpression` · python `unreal.MaterialExpressionDotProduct` · class VERIFIED · side editor_python

> Inputs "A","B". Pin names: verify with MaterialEditingLibrary.get_material_expression_input_names/output_names; "" always means first pin.

| member | conf | python | note |
|---|---|---|---|
| `(no editable properties)` | VERIFIED |  | Class page exists. |

### `unreal.CustomInput`

kind **struct** · module `Engine` · include `MaterialExpressionCustom.h` · base `StructBase` · python `unreal.CustomInput` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `input_name: Name` | VERIFIED | `input_name` |  |

### `unreal.CustomOutput`

kind **struct** · module `Engine` · include `MaterialExpressionCustom.h` · base `StructBase` · python `unreal.CustomOutput` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `output_name: Name` | VERIFIED | `output_name` |  |
| `output_type: CustomMaterialOutputType` | VERIFIED | `output_type` |  |

### `unreal.MaterialStatistics`

kind **struct** · module `MaterialEditor` · include `MaterialEditingLibrary.h` · base `StructBase` · python `unreal.MaterialStatistics` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `num_pixel_shader_instructions: int32` | VERIFIED | `num_pixel_shader_instructions` |  |

### `unreal.Font (python)`

kind **class** · module `Engine` · include `Font.h` · base `Object` · python `unreal.Font` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `font_cache_type: FontCacheType` | VERIFIED | `font_cache_type` | RUNTIME for TTF-backed fonts. |
| `legacy_font_size: int32` | VERIFIED | `legacy_font_size` | Size Canvas uses for a runtime-cached UFont (then scaled by FCanvasTextItem::Scale). Behaviour UNSURE; set e.g. 48 and scale down. |
| `composite_font: CompositeFont` | VERIFIED | `composite_font` |  |

### `unreal.SoundWave (python)`

kind **class** · module `Engine` · include `SoundWave.h` · base `SoundBase` · python `unreal.SoundWave` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `looping: bool` | VERIFIED | `looping` | set_editor_property("looping", True) then save_loaded_asset. |
| `duration: float` | VERIFIED | `duration` | Read-only in python. |

### `unreal.GameMapsSettings`

kind **class** · module `EngineSettings` · include `GameMapsSettings.h` · base `Object` · python `unreal.GameMapsSettings` · class VERIFIED · side editor_python

> Backs the [/Script/EngineSettings.GameMapsSettings] ini section.

| member | conf | python | note |
|---|---|---|---|
| `game_default_map: SoftObjectPath` | VERIFIED | `game_default_map` |  |
| `editor_startup_map: SoftObjectPath` | VERIFIED | `editor_startup_map` |  |
| `global_default_game_mode: SoftClassPath` | VERIFIED | `global_default_game_mode` |  |
| `transition_map: SoftObjectPath` | VERIFIED | `transition_map` |  |

### `unreal.InterchangeProjectSettings`

kind **class** · module `InterchangeEngine` · include `InterchangeProjectSettings.h` · base `DeveloperSettings` · python `unreal.InterchangeProjectSettings` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `content_import_settings: InterchangeContentImportSettings` | VERIFIED | `content_import_settings` | Holds default_pipeline_stack / pipeline_stacks / show_import_dialog (struct InterchangeImportSettings). |

### `unreal.InterchangeImportSettings`

kind **struct** · module `InterchangeEngine` · include `InterchangeProjectSettings.h` · base `StructBase` · python `unreal.InterchangeImportSettings` · class VERIFIED · side editor_python

| member | conf | python | note |
|---|---|---|---|
| `default_pipeline_stack: Name` | VERIFIED | `default_pipeline_stack` |  |
| `pipeline_stacks: Map[Name, InterchangePipelineStack]` | VERIFIED | `pipeline_stacks` |  |
| `show_import_dialog: bool` | VERIFIED | `show_import_dialog` |  |


---

### Additions by the editor setup-script task (2026-11-27)

Checked with curl against `python-api/class/<Name>` (UE 5.8 docs) and mirrored into `ue_api_facts.json`.

| member | conf | note |
|---|---|---|
| `unreal.ScopedSlowTask(work, desc='', enabled=True)` | VERIFIED | Constructor signature on the class page. |
| `ScopedSlowTask.make_dialog_delayed(delay, can_cancel=False, allow_in_pie=False)` | VERIFIED | 5.8 page; 5.5 presence not proven → `hasattr` + try/except. |
| `unreal.MeshNaniteSettings.enabled: bool` | VERIFIED | Struct returned by `StaticMeshEditorSubsystem.get_nanite_settings`. |
| `unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)` | VERIFIED | Access path for the subsystem. |
| `EditorAssetLibrary.delete_directory` semantics | VERIFIED | Doc: force delete, no reference check, closes asset editors. Used only on our own `/Game/Sunturn/Gen/Meshes/<assetId>`. |
| `AssetTools.create_asset` on an existing path | UNSURE | May ask an overwrite question. Setup script never does it: loads the existing material and rebuilds its graph. |
| `unreal.InterchangeManager.create_source_data(file_name)` | VERIFIED | Static, called on the class. `scripted_import_asset_async` returns True when the import *started*. |
| `AssetRegistry.is_loading_assets()` semantics | VERIFIED | Doc: legacy, true only during the initial search. Used with a minimum tick count. |
| `unreal.SoftObjectPath(path_string='')` | VERIFIED | Python constructor takes the path string. |
| `unreal.LinearColor(r=0.0, g=0.0, b=0.0, a=0.0)` | VERIFIED | **Python default alpha is 0.0** — always pass `a=1.0`. |

---

## 10b. Additions by the shell scaffold task

Everything below was missing from the tables above and is used by `Sunturn/Source/Sunturn/Shell/`.
`FTextureParameterValue` was checked against the Python reference page `class/TextureParameterValue`
(anchors `unreal.TextureParameterValue.parameter_info` / `.parameter_value`, C++ source Module Engine,
File MaterialInstance.h). The rest is non-reflected C++ (labelled KNOWN: long-stable, used daily in
UE C++ code) or engine content paths (not API; KNOWN or UNSURE as marked, always loaded with a null check).

Notes that matter:
- `FString ==` and `TMap<FString, ...>` keys are case-INSENSITIVE. Ids in Sunturn are lowercase, so this is harmless.
- `UTexture2D::GetResource()` returns `FTextureResource*`; passing it to `FCanvasTileItem(..., const FTexture*, ...)`
  needs `#include "TextureResource.h"` (derived-to-base conversion of an otherwise incomplete type). The mock
  compile caught this.
- The mock compile (`g++ -Wshadow`, `clang -Wformat` with a narrow TCHAR) is generated from this JSON; a member that
  is not listed fails to compile there. Shadowing of inherited engine members is only caught by g++ (like MSVC C4458).

### `FString` (additions)

kind **struct** · module `Core` · include `Containers/UnrealString.h` · class KNOWN

| member | conf | python | note |
|---|---|---|---|
| `FString TrimStartAndEnd() const` | KNOWN |  |  |
| `FString& operator+=(const FString& Str)` | KNOWN |  |  |
| `FString& operator+=(const TCHAR* Str)` | KNOWN |  |  |
| `friend FString operator+(const FString& A, const FString& B)` | KNOWN |  | Also FString + const TCHAR* and const TCHAR* + FString. |
| `friend FString operator+(const FString& A, const TCHAR* B)` | KNOWN |  |  |
| `friend FString operator+(const TCHAR* A, const FString& B)` | KNOWN |  |  |
| `friend bool operator==(const FString& A, const FString& B)` | KNOWN |  | CASE-INSENSITIVE (like TMap<FString> keys). Use Equals(..., ESearchCase::CaseSensitive) when case matters. |
| `friend bool operator==(const FString& A, const TCHAR* B)` | KNOWN |  |  |
| `friend bool operator!=(const FString& A, const FString& B)` | KNOWN |  |  |
| `friend bool operator!=(const FString& A, const TCHAR* B)` | KNOWN |  |  |
| `friend FString operator/(const FString& A, const TCHAR* B)` | KNOWN |  | Path join. |

### `FName` (additions)

kind **struct** · module `Core` · include `UObject/NameTypes.h` · class KNOWN

| member | conf | python | note |
|---|---|---|---|
| `FName(EName N)` | KNOWN |  | Lets NAME_None convert to FName. |

### `TArray` (additions)

kind **class** · module `Core` · include `Containers/Array.h` · class KNOWN

| member | conf | python | note |
|---|---|---|---|
| `bool Contains(const ElementType& Item) const` | KNOWN |  |  |
| `ElementType* begin() / end()` | KNOWN |  | Range-based for: for (const T& X : Array). |

### `TMap` (additions)

kind **class** · module `Core` · include `Containers/Map.h` · class KNOWN

| member | conf | python | note |
|---|---|---|---|
| `const ValueType* Find(const KeyType& Key) const` | KNOWN |  |  |
| `ElementType* begin() / end()` | KNOWN |  | Range-based for yields TPair<KeyType, ValueType>& with .Key and .Value. |

### `TSet` (additions)

kind **class** · module `Core` · include `Containers/Set.h` · class KNOWN

| member | conf | python | note |
|---|---|---|---|
| `void Empty(int32 ExpectedNumElements = 0)` | KNOWN |  |  |
| `int32 Num() const` | KNOWN |  |  |

### `TObjectPtr` (additions)

kind **class** · module `CoreUObject` · include `UObject/ObjectPtr.h` · class KNOWN

> Use TObjectPtr<UType> for every UPROPERTY object member (UE5 style). Converts implicitly to UType*.

| member | conf | python | note |
|---|---|---|---|
| `T* operator->() const` | KNOWN |  |  |
| `operator T*() const` | KNOWN |  | Implicit conversion to a raw pointer. Compare with nullptr directly. |
| `TObjectPtr& operator=(T* Other)` | KNOWN |  |  |

### `TWeakObjectPtr` (additions)

kind **struct** · module `CoreUObject` · include `UObject/WeakObjectPtrTemplates.h` · class KNOWN

| member | conf | python | note |
|---|---|---|---|
| `TWeakObjectPtr& operator=(U* Object)` | KNOWN |  | Assign from a raw pointer of T or a derived class. |

### `FVector` (additions)

kind **struct** · module `Core` · include `Math/Vector.h` · class VERIFIED

> UE5: FVector = UE::Math::TVector<double>. Components are double. FVector3f is the float variant.

| member | conf | python | note |
|---|---|---|---|
| `FVector operator+(const FVector& V) const` | KNOWN |  |  |
| `FVector operator-(const FVector& V) const` | KNOWN |  |  |
| `FVector operator-() const` | KNOWN |  |  |
| `FVector operator*(double Scale) const` | KNOWN |  |  |

### `FVector2D` (additions)

kind **struct** · module `Core` · include `Math/Vector2D.h` · class VERIFIED

> UE5: double components. FVector2f = float. Canvas items take FVector2D.

| member | conf | python | note |
|---|---|---|---|
| `FVector2D operator+(const FVector2D& V) const` | KNOWN |  |  |
| `FVector2D operator-(const FVector2D& V) const` | KNOWN |  |  |

### `FJsonObject` (additions)

kind **class** · module `Json` · include `Dom/JsonObject.h` · class KNOWN

> Only for small shell-side files; the core owns real JSON. Add "Json" to dependencies.

| member | conf | python | note |
|---|---|---|---|
| `TMap<FString, TSharedPtr<FJsonValue>> Values` | KNOWN |  | Public member: iterate it to read an object with unknown keys (manifest sections). |
| `bool TryGetBoolField(FStringView FieldName, bool& OutBool) const` | KNOWN |  |  |
| `bool TryGetArrayField(FStringView FieldName, const TArray<TSharedPtr<FJsonValue>>*& OutArray) const` | KNOWN |  |  |

### `UObjectMacros` (additions)

kind **namespace** · module `CoreUObject` · include `UObject/ObjectMacros.h` · class KNOWN

> Reflection macros (UHT).

| member | conf | python | note |
|---|---|---|---|
| `static UClass* StaticClass()` | KNOWN |  | Generated by UHT for every UCLASS (ASunturnDirector::StaticClass()). |

### `FTextureParameterValue` (new)

kind **struct** · module `Engine` · include `Materials/MaterialInstance.h` · class VERIFIED

> Element of UMaterialInstance::TextureParameterValues.

| member | conf | python | note |
|---|---|---|---|
| `FMaterialParameterInfo ParameterInfo` | VERIFIED | `parameter_info` |  |
| `TObjectPtr<UTexture> ParameterValue` | VERIFIED | `parameter_value` |  |

### `TPair` (new)

kind **struct** · module `Core` · include `Templates/Tuple.h` · class KNOWN

> Element type of TMap (via CoreMinimal.h).

| member | conf | python | note |
|---|---|---|---|
| `KeyType Key` | KNOWN |  |  |
| `ValueType Value` | KNOWN |  |  |

### `TSharedPtr` (new)

kind **class** · module `Core` · include `Templates/SharedPointer.h` · class KNOWN · side cpp

> Via CoreMinimal.h. Used by the Json module. [added by shell scaffold task]

| member | conf | python | note |
|---|---|---|---|
| `bool IsValid() const` | KNOWN |  | [added by shell scaffold task] |
| `T* Get() const` | KNOWN |  | [added by shell scaffold task] |
| `T* operator->() const` | KNOWN |  | [added by shell scaffold task] |
| `T& operator*() const` | KNOWN |  | [added by shell scaffold task] |
| `void Reset()` | KNOWN |  | [added by shell scaffold task] |
| `template <typename OtherType> TSharedPtr(const TSharedRef<OtherType>& InSharedRef)` | KNOWN |  | Implicit conversion from a shared reference whose pointer converts to T* (derived to base, adding const). TSharedRef<FStandaloneCompositeFont> -> TSharedPtr<const FCompositeFont> compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27 (SunturnHUD.cpp). The real template also carries the ESPMode parameter. [real build 2026-11-27] |

### `TSharedRef` (new)

kind **class** · module `Core` · include `Templates/SharedPointer.h` · class KNOWN

> Via CoreMinimal.h. Never null.

| member | conf | python | note |
|---|---|---|---|
| `T* operator->() const` | KNOWN |  |  |
| `T& Get() const` | KNOWN |  |  |

### `MakeShared` (new)

kind **namespace** · module `Core` · include `Templates/SharedPointer.h` · class KNOWN · side cpp

> Free function template (via CoreMinimal.h). [real build 2026-11-27]

| member | conf | python | note |
|---|---|---|---|
| `template <typename InObjectType, ESPMode InMode = ESPMode::ThreadSafe, typename... InArgTypes> TSharedRef<InObjectType, InMode> MakeShared(InArgTypes&&... Args)` | KNOWN |  | Constructs InObjectType from Args. The call MakeShared<FStandaloneCompositeFont>(NAME_None, Path, EFontHinting::Default, EFontLoadingPolicy::LazyLoad), converted to TSharedPtr<const FCompositeFont>, compiled with UE 5.8.4 / MSVC 14.44 on 2026-11-27 (SunturnHUD.cpp; the engine uses the same call in LegacySlateFontInfoCache.cpp:88). The declaration itself was not quoted from the header (KNOWN). Stubs model ESPMode as absent: write MakeShared<T>(...) without the mode. [real build 2026-11-27] |

### `FJsonValue` (new)

kind **class** · module `Json` · include `Dom/JsonValue.h` · class KNOWN

> Quiet TryGet* accessors (the As* accessors log errors on type mismatch).

| member | conf | python | note |
|---|---|---|---|
| `bool TryGetString(FString& OutString) const` | KNOWN |  |  |
| `bool TryGetNumber(double& OutNumber) const` | KNOWN |  | Has overloads for other number types; pass a double. |
| `bool TryGetBool(bool& OutBool) const` | KNOWN |  |  |
| `bool TryGetArray(const TArray<TSharedPtr<FJsonValue>>*& OutArray) const` | KNOWN |  |  |
| `bool TryGetObject(const TSharedPtr<FJsonObject>*& Object) const` | KNOWN |  |  |

### `FTexture` (new)

kind **class** · module `Engine` · include `TextureResource.h` · class KNOWN

> Render-thread texture base; FCanvasTileItem takes const FTexture*.

| member | conf | python | note |
|---|---|---|---|

### `FTextureResource` (new)

kind **class** · module `Engine` · include `TextureResource.h` · base `FTexture` · class KNOWN

> UTexture2D::GetResource() returns FTextureResource*. Include TextureResource.h where the pointer is passed as const FTexture* (the derived-to-base conversion needs the complete type).

| member | conf | python | note |
|---|---|---|---|

### `EngineContent` (new)

kind **namespace** · module `Engine` · include `(asset paths)` · class KNOWN

> Engine content the shell loads by path with LoadObject(..., LOAD_NoWarn | LOAD_Quiet) and null-checks.

| member | conf | python | note |
|---|---|---|---|
| `/Engine/BasicShapes/Cube.Cube` | KNOWN |  | 100 cm cube, pivot at the centre. Present in every engine install since UE4. |
| `/Engine/BasicShapes/Sphere.Sphere` | KNOWN |  | 100 cm diameter, pivot at the centre. |
| `/Engine/BasicShapes/Cylinder.Cylinder` | KNOWN |  | 100 cm tall and wide, pivot at the centre. |
| `/Engine/BasicShapes/Cone.Cone` | KNOWN |  | 100 cm, pivot at the centre. |
| `/Engine/BasicShapes/Plane.Plane` | KNOWN |  | 100 x 100 cm, flat in XY, normal +Z. |
| `/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial` | KNOWN |  | Default material of the basic shapes. |
| `BasicShapeMaterial vector parameter "Color"` | UNSURE |  | Name believed to be Color. Fallback: unknown names are ignored by SetVectorParameterValueOnMaterials -> the stand-in keeps its default grey (no error). [added by shell scaffold task] Round 3 (R3.4): setting it has NO visible effect on 5.8.4 - every stand-in stayed grey. The shell now colours stand-ins through dynamic instances of our own tint_opaque material (BaseColor) and keeps this only as the fallback when tint_opaque is missing. [real build 2026-11-27, round 3] |

## 10c. Additions and corrections by the mock-compile task (2026-11-27)

The mock compile (`native/mock_compile.sh`, stubs generated from the JSON by `native/ue_stubs/gen_stubs.py`)
needed these. Each is marked `[added by mock-compile task 2026-11-27]` in the JSON. None is VERIFIED: they are
non-reflected C++ (the Python reference cannot show them), added only where this file already prescribes the
usage or where reflection proves the property.

| entry | member / change | label | evidence |
|---|---|---|---|
| `FVector2D` | `FVector2D()` (components uninitialised) | KNOWN | `unreal.Vector2D(x=0.0, y=0.0)` is a reflected struct; reflected structs must be default-constructible. |
| `FColor` | `FColor()` (channels uninitialised) | KNOWN | `unreal.Color(b=0, g=0, r=0, a=0)` is a reflected struct (same argument). |
| `FInputModeGameOnly` | base `FInputModeDataBase` (was empty) | KNOWN | Required by this file's own `SetInputMode(const FInputModeDataBase&)` + recipe `SetInputMode(FInputModeGameOnly())` (section 5.4). |
| `StringConv` | `FUTF8ToTCHAR::Get()`, `FUTF8ToTCHAR::Length()` | KNOWN | The `FString(int32 InCount, const TCHAR* InSrc)` row already says "use with FUTF8ToTCHAR", which needs both. |
| `ModuleManager` (new) | `IMPLEMENT_PRIMARY_GAME_MODULE`, `FDefaultGameModuleImpl` (`Modules/ModuleManager.h`, Core) | KNOWN | Section 3.3 already documented them; the JSON lacked them, so the include -> module check could not map the header. |
| `FActorTickFunction` (new) | `uint8 bCanEverTick : 1` (`Engine/EngineBaseTypes.h`) | KNOWN | Section 5.1 prescribes `PrimaryActorTick.bCanEverTick = true`. Python pages `ActorTickFunction` / `TickFunction` (C++ file EngineBaseTypes.h) confirm the type and that `bCanEverTick` is not reflected. |
| `FActorComponentTickFunction` (new) | type only, no member | KNOWN | Type of `UActorComponent::PrimaryComponentTick`; Python page `ActorComponentTickFunction` (EngineBaseTypes.h). |

Not added (they stay UNSURE and the stubs do not declare them, so shell code that uses them fails the mock compile):
`FJsonSerializer::Deserialize/Serialize`, `EKeys::MouseWheelAxis`, `FSlateFontInfo(path, size)`,
the Slate overload of `FCanvasTextItem`, `UCanvas::K2_TextSize`, `FSlateFontMeasure::Measure`,
`UMaterialInterface::GetAll*ParameterInfo`, `FImageUtils::ImportFileAsTexture2D`, `FApp::GetBuildVersion`, `GDynamicRHI`.

## 10d. Additions and corrections by the shell fix pass (2026-11-27)

Marked `[added by shell fix pass 2026-11-27]` in the JSON. Python pages fetched once into `/tmp/sunturn-fixcpp/pages/`
(PlayerInput, KeyBind, PlayerController, Paths, SystemLibrary, GameUserSettings, EnhancedPlayerInput, GameViewportClient).

| entry | member / change | label | evidence |
|---|---|---|---|
| `FPaths` | `static FString ScreenShotDir()` | VERIFIED | anchor `id="unreal.Paths.screen_shot_dir"` on the 5.8 Paths page. |
| `UPlayerInput` (new, `GameFramework/PlayerInput.h`, Engine) | `TArray<FKeyBind> DebugExecBindings` | VERIFIED (name); C++ access not proven | PlayerInput page: "C++ Source: Module Engine, File PlayerInput.h", property `debug_exec_bindings (Array[KeyBind])` "Generic bindings of keys to Exec()-compatible strings for development purposes only". The shell edits it only behind a C++20 `requires` check, so a private member compiles to the ini-only fallback. |
| `FKeyBind` (new, same header) | `FKey Key`, `FString Command` | VERIFIED | KeyBind page: File PlayerInput.h, properties `key (Key)`, `command (str)`. |
| `APlayerController` | `TObjectPtr<UPlayerInput> PlayerInput` | KNOWN | Not on the Python page (transient). Used only behind the same `requires` check. |
| `FApp` | `static FString GetGraphicsRHI()` | UNSURE | Not reflected, nothing on any Python page names the RHI. Used only behind `requires` (`SunturnDiagnostics.cpp`); fallback text points to the log. |
| `UKismetSystemLibrary::ExecuteConsoleCommand` | note: the shell sends `shot showui` on F9 | KNOWN (command) | It is the command of Epic's own BaseInput.ini F9 debug binding; the file lands in `FPaths::ScreenShotDir()`. |
| `FSlateFontInfo(path, size)`, Slate `FCanvasTextItem` | notes only, still UNSURE | UNSURE | Now behind a `requires` check in `SunturnHUD.cpp`: if either is missing the TTF path compiles out and the engine font is used. Checked here both ways: with the real stubs (fallback selected) and with scratch stubs that declare both (Slate branch selected, compiles warning-free under clang++/g++). |
| `FJsonSerializer`, `EKeys::MouseWheelAxis` | notes only | UNSURE | No longer used by the shell (JSON: `Core/st_json`; wheel: `MouseScrollUp/Down`). |
| DefaultInput.ini | `[/Script/Engine.PlayerInput] !DebugExecBindings=ClearArray`, `+DebugExecBindings=(Key=F3,Command="viewmode lit")` | KNOWN | Property VERIFIED above; `!Key=ClearArray` is the standard ini array-clear syntax. |
| DefaultInput.ini | the same two lines under `[/Script/EnhancedInput.EnhancedPlayerInput]` | UNSURE | Only needed if the Enhanced Input player-input defaults read their own section; harmless if redundant. |

Not reflected and therefore not added: the viewport view mode (`UGameViewportClient` has no view-mode member on its
Python page), the GPU adapter name.

## 10e. Corrections from the first real build (2026-11-27)

Marked `[real build 2026-11-27]` (round 2: `[real build 2026-11-27, round 2]`) in the JSON; summary and evidence in
§2b. This supersedes the UNSURE / KNOWN labels that §10c and §10d gave the same members.

| entry | member / change | label | evidence |
|---|---|---|---|
| `FSlateFontInfo` | `(const FString&, float, EFontHinting, const FFontOutlineSettings&)`: signature completed, **deprecated 5.6** | VERIFIED, DEPRECATED 5.6 | `SlateFontInfo.h:245-246`; C4996 in the first build |
| `FSlateFontInfo` | `FName` / `ANSICHAR*` / `WIDECHAR*` overloads added as deprecated | UNSURE, DEPRECATED 5.6 | `SlateFontInfo.h:256, 266, 276` (parameter lists not quoted) |
| `FSlateFontInfo` | composite-font constructor (new) | VERIFIED | `SlateFontInfo.h:227`; compiled |
| `FFontOutlineSettings`, `FCompositeFont`, `FStandaloneCompositeFont`, `EFontHinting`, `EFontLoadingPolicy` (new, SlateCore) | types, the `FStandaloneCompositeFont` constructor, `Default` / `LazyLoad` | VERIFIED | `CompositeFont.h:494, 502`; compiled |
| `MakeShared` (new), `TSharedPtr` | `MakeShared<T>(Args...)`; converting constructor from `TSharedRef<Other>` | KNOWN | compiled (call form) |
| `FCanvasTextItem` | Slate overload: UNSURE → KNOWN, 4 parameters; runtime: draws nothing with a file font | KNOWN | compiled; `CanvasItem.h:448-451`, `CanvasItem.cpp:859-862, 951-953` |
| `FApp` | `GetGraphicsRHI`: UNSURE → VERIFIED | VERIFIED | `App.h:104` |
| `APlayerController` | `PlayerInput`: KNOWN → VERIFIED, public | VERIFIED | `PlayerController.h:266, 370` |
| `UPlayerInput` | `DebugExecBindings`: access proven public | VERIFIED | `PlayerInput.h:464, 467` |
| `FParse` | `Value` (5th parameter added), `Param`: KNOWN → VERIFIED | VERIFIED | `Parse.h:71, 127` |
| `FChar` (new) | `IsAlnum` | VERIFIED | `Char.h:219` |
| `IFileManager`, `ECopyResult`, `EFileRead`, `EFileWrite` | `Copy` (new), `COPY_OK`, `FILEREAD_None`, `FILEWRITE_None` | VERIFIED (enum name `ECopyResult` KNOWN) | `FileManager.h:37, 110` |
| `UKismetSystemLibrary`, `EQuitPreference` | `QuitGame` note, `Background` added | VERIFIED | `KismetSystemLibrary.h:67-75, 649` |
| `FPaths` | `Combine`, `GetPath` (new) | KNOWN | compiled |
| `FString` | range-for (`begin()` / `end()`) | KNOWN | compiled |
| `unreal.AssetImportTask`, `unreal.SoundFactory` | notes: real import layout, real format list | VERIFIED (unchanged) | setup log |
| DefaultInput.ini `[/Script/Engine.InputSettings]` | 27 editor-written keys (new) | VERIFIED, `engine_serialised` | written by the 5.8.4 editor (commit `2d01917`) |
| `r.Lumen.HardwareRayTracing` | note: observed 1 on the owner's PC, intermittent GPU crash | KNOWN (unchanged) | REPORT §15 |

## 10f. Corrections and additions from Round 3 of the PC run (2026-11-27)

Marked `[real build 2026-11-27, round 3]` in the JSON; evidence and lines in §2c.

| entry | member / change | label | evidence |
|---|---|---|---|
| `UFont` | class note (run-time recipe), `FontCacheType` note, `GetMutableInternalCompositeFont()` (new) | VERIFIED | `Font.h:109-110, 116, 207`; compiled |
| `EFontCacheType` (new, `Engine/Font.h`) | `Runtime` | VERIFIED | `Font.h:17-25`; compiled |
| `FCompositeFont` | file constructor (new) | VERIFIED | `CompositeFont.h:442`; compiled |
| `FSlateFontInfo` | font-object constructor: UNSURE (3 parameters) → VERIFIED (4 parameters) | VERIFIED | `SlateFontInfo.h:236`; compiled |
| `FSlateFontInfo`, `FStandaloneCompositeFont` | composite-font path marked "not used by the shell since Round 3" | unchanged | `17ee1aa` |
| `FStandaloneCompositeFont` | `AddReferencedObjects` / `GetReferencerName` overrides (new) | KNOWN | deduced: concrete on 5.8.4 although `FGCObject` is abstract |
| `FGCObject` (new, `UObject/GCObject.h`, CoreUObject) | two pure virtuals, virtual destructor; internal only | KNOWN | knowledge of UE 5.x (gate review finding) |
| `FCanvasTextItem` | Slate overload KNOWN → VERIFIED; `DrawnSize` note | VERIFIED | `CanvasItem.h:514`; compiled |
| `UObjectGlobals` | `NewObject` KNOWN → VERIFIED | VERIFIED | compiled with `RF_Transient` |
| `UObjectMacros` | `RF_Transient` (new), `RF_NoFlags` (new) | VERIFIED / KNOWN | compiled |
| `UPrimitiveComponent` | `CreateDynamicMaterialInstance` declaration corrected (`virtual`, `= NULL`); `GetNumMaterials` note | VERIFIED | `PrimitiveComponent.h:1629`; compiled |
| `UMeshComponent` | `GetNumMaterials()` (new) | VERIFIED | `MeshComponent.h:118`; compiled |
| `UMaterialInstanceDynamic` | `SetVectorParameterValue(FName, FLinearColor)` by value | VERIFIED | `MaterialInstanceDynamic.h:109`; compiled |
| `EngineContent` | BasicShapeMaterial `Color`: ineffective | UNSURE | R3.4 pictures |
| `unreal.MaterialInstanceConstant` (new), `unreal.MaterialInstanceBasePropertyOverrides` (new) | `base_property_overrides`, `parent`; `override_usage_flags`, `usage_flags`, usage bit 7 | VERIFIED | headless `-run=pythonscript` on 5.8.4 |
| `unreal.MaterialEditingLibrary` | `update_material_instance`: used by the setup | VERIFIED (unchanged) | setup log |
| cvars | `r.RayTracing` (new); `r.Lumen.HardwareRayTracing` KNOWN → VERIFIED, note corrected | VERIFIED | source lines in §2c |
| ini | `r.RayTracing=False`, `r.Lumen.HardwareRayTracing=False` (new) | VERIFIED | live values 0 |
| `real_builds` | Round 3 record, incl. `-unattended` behaviour | — | REPORT.md R3 |

## 10g. Additions from Round 7 of the PC run (2026-11-27)

Marked `[real build 2026-11-27, round 7]` in the JSON; evidence and lines in §2d. Nothing existing was downgraded or
removed.

| entry | member / change | label | evidence |
|---|---|---|---|
| `EBoneSpaces` (new, `Components/SkinnedMeshComponent.h`) | `WorldSpace`, `ComponentSpace` (no `LocalSpace`) | VERIFIED | `SkinnedMeshComponent.h:135-147` |
| `USkinnedMeshComponent` (new) | `SetSkinnedAssetAndUpdate`, `GetSkinnedAsset`, `GetBoneLocation` | VERIFIED | `SkinnedMeshComponent.h:1208, 1223, 2014`; compiled |
| `USkinnedMeshComponent` | `SetSkeletalMesh` | UNSURE, DEPRECATED 5.1 (not declared) | `:1184`, parameter list not quoted |
| `UPoseableMeshComponent` (new) | `BoneSpaceTransforms`, `SetBoneTransformByName`, `RefreshBoneTransforms`, `MarkRefreshTransformDirty` | VERIFIED | `PoseableMeshComponent.h:17, 28, 34, 64, 77` |
| `UPoseableMeshComponent` | `SetBoneLocationByName` / `SetBoneRotationByName` / `SetBoneScaleByName` | UNSURE (not declared) | `:37-43`, lists not quoted |
| `USkeletalMeshComponent` (new) | `PlayAnimation` | VERIFIED | `SkeletalMeshComponent.h:1258`; compiled |
| `USkeletalMeshComponent` | `SetAnimationMode`, `SetAnimation` | UNSURE (not declared) | `:1246, 1267`, lists not quoted |
| `USkeletalMeshComponent` | `Play(bool)` | KNOWN | `:1276`; return type ours |
| `USkinnedAsset` (new, `Engine/SkinnedAsset.h`) | `GetRefSkeleton` | VERIFIED | `SkinnedAsset.h:57`; compiled |
| `FReferenceSkeleton` (new, `ReferenceSkeleton.h`) | `GetNum`, `GetRefBonePose`, `FindBoneIndex`, `GetBoneName`, `GetParentIndex` | VERIFIED | `ReferenceSkeleton.h:99, 245, 267, 315, 346, 351` |
| `UAnimationAsset` (new, `Animation/AnimationAsset.h`) | `GetSkeleton` (`result_include`: `Animation/Skeleton.h`) | VERIFIED | `AnimationAsset.h:1187`; C2027 lesson |
| `USkeleton` (new, `Animation/Skeleton.h`), `USkeletalMesh` (new, `Engine/SkeletalMesh.h`) | classes only, no member | KNOWN | compiled |
| `FPlatformTime` (new, `HAL/PlatformTime.h`, Core) | `static double Seconds()` | KNOWN | compiled; no line quoted |
| `CoreMiscDefines` (new, `Misc/CoreMiscDefines.h` via `CoreMinimal.h`) | `INDEX_NONE` | KNOWN | compiled |
| `USceneComponent` | `SetRelativeRotation`, `IsVisible`, `Bounds` | KNOWN | compiled |
| `FQuat`, `FTransform`, `FVector` | axis-angle constructor, `operator*`; `SetRotation`; `explicit FVector(double)`, `YAxisVector`, `ZAxisVector` | KNOWN | compiled |
| `unreal.IKRigController`, `unreal.IKRetargeterController`, `unreal.IKRetargetBatchOperation`, `unreal.Skeleton (python)`, `unreal.SkeletalMesh (python)` (new) | methods and properties of §2d; `duplicate_and_retarget` deprecated 5.8; `run_batch_retarget` KNOWN | VERIFIED | headless Python on 5.8.4 |
| `unreal.AssetImportTask` | note: skinned FBX / meshopt GLB behaviour; runner does not import skinned meshes yet | VERIFIED (unchanged) | B1 |
| `real_builds` | Round 7 record with the C2027 lesson | — | REPORT.md Round 7 |

## 10h. Additions from Rounds 9, 10 and 11 of the PC run (2026-11-27 / 28)

Marked `[real build 2026-11-27, round 9]` / `[real build 2026-11-27, round 11]` in the JSON; evidence, call forms and
lines in §2f. Nothing existing was downgraded or removed; one member was promoted (`FString::ParseIntoArray`).

| entry | member / change | label | evidence |
|---|---|---|---|
| `FMath` | `Max3(float, float, float)`, `Fmod(float, float)` (new) | VERIFIED (call form) | `e4f322c` `SunturnProbeKf1.cpp:50`; `19dccc9` `SunturnSkelTest.cpp:535` |
| `FString` | `FindChar`, `Mid(int32)`, `EndsWith(const FString&)`, `Join(const TArray<FString>&, const TCHAR*)`, `Reset()` (new) | VERIFIED (call form) | `e4f322c` `SunturnProbeKf1.cpp:85, 116`, `SunturnScenery.cpp:155`; `19dccc9` `SunturnSkelTest.cpp:175, 468` |
| `FString` | `ParseIntoArray`: KNOWN → VERIFIED, parameter name `bInCullEmpty` | VERIFIED | `UnrealString.h.inl:1746` (kf1/REPORT.md §8) |
| `TArray` | `AddUnique(const ElementType&)` (new) | KNOWN (return type from memory) | `e4f322c` `SunturnProbeKf1.cpp:332` |
| `TArray` | `Init(const ElementType&, SizeType)`, `TArray(std::initializer_list<ElementType>)` (new); class note: an element type of internal linkage compiles | VERIFIED (call form) | `19dccc9` `SunturnSkelTest.cpp:96, 197, 198`, `SunturnDirector.cpp:397` |
| `FLinearColor` | `FLinearColor()`, `Equals(const FLinearColor&)` (new) | VERIFIED (call form) | `e4f322c` `SunturnProbeKf1.cpp:281`, `SunturnSkyRig.cpp:244, 250` |
| `FQuat` | `GetNormalized()`, `RotateVector(FVector)` (new) | VERIFIED (call form) | `19dccc9` `SunturnSkelTest.cpp:143, 254, 263` |
| `FTransform` | `operator*(const FTransform&)`, `GetScale3D()`, `GetRelativeTransform(const FTransform&)` (new) | VERIFIED (call form) | `19dccc9` `SunturnSkelTest.cpp:194, 220, 276, 282` |
| `FRotator` | `ToString()` (new) | VERIFIED (call form) | `19dccc9` `SunturnSkelTest.cpp:220, 231` |
| `USceneComponent` | `GetRelativeLocation()` (new) | KNOWN (declaring class from memory) | `19dccc9` `SunturnSkelTest.cpp:549, 603` |
| `USkinnedMeshComponent` | `ShowMaterialSection(int32, int32, bool, int32)` (new) | VERIFIED | `SkinnedMeshComponent.h:2181`; `19dccc9` `SunturnSkelTest.cpp:403` |
| `USkinnedMeshComponent` | `ShowAllMaterialSections(int32)` (new) | KNOWN (return type ours) | `SkinnedMeshComponent.h:2185` |
| `USkyAtmosphereComponent`, `ULightComponent`, `UMaterialInstanceDynamic` | `SetSkyLuminanceFactor`, `SetRayleighScattering`, `SetVolumetricScatteringIntensity`, `SetScalarParameterValue`: engine lines, defaults and observations added to the notes | VERIFIED (unchanged) | kf1/REPORT.md §8 |
| `EAutoExposureMethod`, `FParse` | `AEM_Manual` (manual-exposure white point), `Value` (the value ends at a comma by default): notes | VERIFIED (unchanged) | kf1/REPORT.md §8 |
| `TWeakObjectPtr`, `UActorComponent`, `UPoseableMeshComponent`, `unreal.AssetImportTask` | class notes: reachable without its header on 5.8.4 (stubs stay strict); `NewObject` ownership; 112 bones, mirror at X = −1; FBX armature root bone, glTF BLEND parent | unchanged | motion1/REPORT.md §6, kf1/REPORT.md §8 |
| `real_builds` | records for rounds 9, 10 (with the compiler switches) and 11 | — | REPORT.md Rounds 9-11 |

## 10i. Additions from the v1.0 sprint (2026-12-01)

Marked `[real build 2026-12-01, v1.0 sprint]` in the JSON; evidence, call forms and lines in §2g. Nothing existing was
downgraded or removed; the `TWeakObjectPtr` class note gained one sentence.

| entry | member / change | label | evidence |
|---|---|---|---|
| `FMath` | `RoundToInt(float)`, `FInterpTo` / `FInterpConstantTo` (four floats), `VInterpTo`, `IsNearlyEqual(float, float)`, `Fmod(double, double)` (new) | VERIFIED (call form) | `a7e4c95` `SunturnUserSettings.cpp:42`, `SunturnBody.cpp:827, 667, 1087, 513`, `SunturnAudio.cpp:119` |
| `FMath` | `PI` (new) | KNOWN (type from memory) | `a7e4c95` `SunturnProbeSeams.cpp:290` |
| `FVector` | `FVector()`, `IsNearlyZero()`, `CrossProduct`, `DotProduct`, `XAxisVector`, `operator*(double, const FVector&)` (new) | VERIFIED (call form) | `a7e4c95` `SunturnBody.cpp:205, 199, 227, 1149, 1158, 235` |
| `FQuat` | `FindBetweenNormals`, `ToAxisAndAngle(FVector&, float&)`, `FastLerp`, `Inverse` (new) | VERIFIED (call form) | `a7e4c95` `SunturnBody.cpp:204, 207, 310, 1095` |
| `FTransform` | `SetLocation`, `NormalizeRotation` (new) | VERIFIED (call form) | `a7e4c95` `SunturnBody.cpp:116, 535` |
| `FIntPoint`, `FMatrix`, `FRotationMatrix` (new, through `CoreMinimal.h`) | `FIntPoint(int32, int32)`, `X`, `Y`, `!=`; `ToQuat`; `MakeFromZX` | VERIFIED (Python + call form); `FRotationMatrix` class KNOWN | `a7e4c95` `SunturnDirector.cpp:745, 746`, `SunturnBody.cpp:1159` |
| `FString` | `operator[](int32) const`, `Left(int32)` (new) | VERIFIED (call form) | `a7e4c95` `SunturnProbeNpcs.cpp:178, 182` |
| `IFileManager` | `Move(Dest, Src, bool, bool)` (new) | VERIFIED (call form) | `a7e4c95` `SunturnUserSettings.cpp:65` |
| `EKeys` | `N`, `F6`, `B`, `V` (new) | VERIFIED (call form) | `a7e4c95` `SunturnPlayerController.cpp:542, 543, 545` |
| `BuildMacros` (new, `Misc/Build.h`) | `UE_BUILD_SHIPPING` | VERIFIED (call form) | `a7e4c95` `SunturnPlayerController.cpp:549` |
| `UGameUserSettings` | `GetDesktopResolution`, `GetFullscreenMode`, `GetScreenResolution`, `SetFullscreenMode`, `SetScreenResolution`, `ApplyResolutionSettings` (new) | VERIFIED (Python, compiled) | `a7e4c95` `SunturnDirector.cpp:745-750` |
| `EWindowMode` (new, `GameFramework/GameUserSettings.h`) | `Fullscreen`, `WindowedFullscreen`, `Windowed` | VERIFIED (Python, compiled) | `a7e4c95` `SunturnDirector.cpp:743` |
| `USceneComponent` | `SetRelativeLocationAndRotation(FVector, const FQuat&)` (new) | VERIFIED (Python name, call form) | `a7e4c95` `SunturnBody.cpp:1160` |
| `USkinnedAsset`, `USkeleton` | `GetSkeleton() const` (`result_include`), `GetReferenceSkeleton() const` (new) | VERIFIED (call form) | `a7e4c95` `SunturnBody.cpp:440, 442` |
| `UAnimationAsset` | `GetPlayLength()` (new) | VERIFIED (Python, compiled) | `a7e4c95` `SunturnBody.cpp:509` |
| `UAnimSequenceBase`, `UAnimSequence` (new, `Animation/AnimSequenceBase.h`, `Animation/AnimSequence.h`) | `GetBoneTransform(FTransform&, FSkeletonPoseBoneIndex, const FAnimExtractContext&, bool) const` | VERIFIED (Python classes, call form) | `a7e4c95` `SunturnAssetLibrary.cpp:579`, `SunturnBody.cpp:534` |
| `FAnimExtractContext` (new, `Animation/AnimationAsset.h`: KNOWN), `FSkeletonPoseBoneIndex` (new, `BoneIndices.h`) | `FAnimExtractContext(double, bool)`, `bLooping`; `explicit FSkeletonPoseBoneIndex(int32)` | VERIFIED (call form) | `a7e4c95` `SunturnBody.cpp:523, 524, 534` |
| `real_builds` | the v1.0 sprint's record | — | HANDOFF.md, commit `a7e4c95` |
| *second pass (review, same day)* `FMath::RoundToInt` | note: the return type from Epic's API reference (`FGenericPlatformMath::RoundToInt`: `int32` for `float`, `int64` for `double`), no longer inferred from the build through `Clamp` (the engine's `Clamp` has an `int64` form); `RoundToInt(double)` → `int64` KNOWN, not declared | VERIFIED (call form, unchanged) | API reference (search index) |
| *second pass* `FAnimExtractContext` | notes: the header from Epic's API reference; the two further parameters of the double constructor named; a float-time constructor KNOWN, not declared; the stub's constructor takes exactly a `double` time | VERIFIED (call form, unchanged) | API reference (search index) |
| *second pass* `EWindowMode` | note: `enum Type` with no fixed underlying type by the 5.1 reference (ApplicationCore, `GenericPlatform/GenericWindow.h`); the stubs model none | VERIFIED (unchanged) | API reference (search index) |
| *second pass* `UGameUserSettings` | `SetFullscreenMode`, `SetScreenResolution`, `ApplyResolutionSettings`: a sentence about "a getter's const" removed from their notes (copied there by mistake) | VERIFIED (unchanged) | — |
| *second pass* ini lines | `DefaultGame.ini` `+DirectoriesToNeverCook=(Path="/Game/Sunturn/Gen/Meshes")` (new, §4) | KNOWN | commit `a7e4c95`; the Shipping cook of `0.1.0+2a77abe.dirty` |

## 11. Counts and spot-checks

| item | VERIFIED | KNOWN | UNSURE | total |
|---|---|---|---|---|
| class/struct/enum members | 898 | 383 | 27 | 1308 |
| console variables | 3 | 34 | 3 | 40 |
| ini lines | 36 | 24 | 4 | 64 |

Types/groups documented: 249 (the history below). Members marked deprecated: 6 (four `FSlateFontInfo`, since 5.6; `USkinnedMeshComponent::SetSkeletalMesh`, since 5.1; Python `IKRetargetBatchOperation.duplicate_and_retarget`, since 5.8). Python API pages downloaded and parsed: 283. Counts updated 2026-11-27 after Round 7 of the PC run (§2d, §10g), then for feel lab phase 0 (§2e: +5 VERIFIED, +7 KNOWN, +11 UNSURE of which all 11 are force-feedback / focus candidates; types 234 -> 239). Recounted from the JSON on 2026-11-28 for Rounds 9-11 (§2f, §10h): the JSON held 819 / 376 / 36 = 1231 members before this update (this row said 374 KNOWN / 1229 until then: two KNOWN members had not been counted), and holds 838 / 378 / 36 = 1252 after it (+18 new VERIFIED: 17 call forms and one quoted declaration; one promotion KNOWN -> VERIFIED; +3 new KNOWN); types unchanged at 239; `real_builds` 3 -> 6 records. Recounted from the JSON on 2026-12-01 for the v1.0 sprint (§2g, §10i): the JSON held 849 / 382 / 27 = 1258 members in 240 types before this update (the feel lab's promotions of its force-feedback candidates on 2026-11-28 and the keys round of 2026-11-29 had not been counted here), and holds 898 / 383 / 27 = 1308 in 249 types after it (+49 VERIFIED, +1 KNOWN; 9 new types); `real_builds` 6 -> 7 records. The ini row was recounted from the JSON on 2026-12-01 in the second pass of the safety net repair: it said 33 / 23 / 4 = 60 (its value since 2026-11-27, Round 3), while the JSON held 36 / 23 / 4 = 63 (the three VERIFIED lines of PC rounds M0-F and M0-F2 - `DirectoriesToNeverCook` for `Gen/Exp` and the two crash-report keys - had not been counted here); with the v1.0 sprint's `Gen/Meshes` line (KNOWN) it holds 36 / 24 / 4 = 64. Members and types are unchanged by that pass (notes only).

### 11.1 Spot-checks against the raw downloaded HTML

`/tmp/sunturn-apifacts/tools/spotcheck.py` re-opened each downloaded page (raw HTML, not the parsed JSON)
and looked for the exact anchor `id="unreal.<Class>.<member>"` or the exact Editor-Properties list entry.

| # | page | member | found as | ok |
|---|---|---|---|---|
| 1 | ExponentialHeightFogComponent | `set_volumetric_fog_albedo` | anchor id unreal.ExponentialHeightFogComponent.set_volumetric_fog_albedo | yes |
| 2 | ExponentialHeightFogComponent | `fog_inscattering_luminance` | anchor id unreal.ExponentialHeightFogComponent.fog_inscattering_luminance | yes |
| 3 | ExponentialHeightFogComponent | `set_fog_inscattering_color` | anchor id unreal.ExponentialHeightFogComponent.set_fog_inscattering_color | yes |
| 4 | ExponentialHeightFogComponent | `set_volumetric_fog_scattering_distribution` | anchor id unreal.ExponentialHeightFogComponent.set_volumetric_fog_scattering_distribution | yes |
| 5 | ExponentialHeightFogComponent | `set_second_fog_data` | anchor id unreal.ExponentialHeightFogComponent.set_second_fog_data | yes |
| 6 | SkyAtmosphereComponent | `set_aerial_pespective_view_distance_scale` | anchor id unreal.SkyAtmosphereComponent.set_aerial_pespective_view_distance_scale | yes |
| 7 | SkyAtmosphereComponent | `set_sky_luminance_factor` | anchor id unreal.SkyAtmosphereComponent.set_sky_luminance_factor | yes |
| 8 | SkyAtmosphereComponent | `set_multi_scattering_factor` | anchor id unreal.SkyAtmosphereComponent.set_multi_scattering_factor | yes |
| 9 | SkyAtmosphereComponent | `set_rayleigh_scattering_scale` | anchor id unreal.SkyAtmosphereComponent.set_rayleigh_scattering_scale | yes |
| 10 | DirectionalLightComponent | `set_atmosphere_sun_light` | anchor id unreal.DirectionalLightComponent.set_atmosphere_sun_light | yes |
| 11 | DirectionalLightComponent | `atmosphere_sun_light` | anchor id unreal.DirectionalLightComponent.atmosphere_sun_light | yes |
| 12 | DirectionalLightComponent | `set_light_source_soft_angle` | anchor id unreal.DirectionalLightComponent.set_light_source_soft_angle | yes |
| 13 | DirectionalLightComponent | `set_dynamic_shadow_distance_movable_light` | anchor id unreal.DirectionalLightComponent.set_dynamic_shadow_distance_movable_light | yes |
| 14 | DirectionalLightComponent | `set_enable_light_shaft_occlusion` | anchor id unreal.DirectionalLightComponent.set_enable_light_shaft_occlusion | yes |
| 15 | LightComponent | `set_use_temperature` | anchor id unreal.LightComponent.set_use_temperature | yes |
| 16 | LightComponent | `set_light_color` | anchor id unreal.LightComponent.set_light_color | yes |
| 17 | LightComponent | `set_enable_light_shaft_bloom` | anchor id unreal.LightComponent.set_enable_light_shaft_bloom | yes |
| 18 | LightComponentBase | `set_cast_shadows` | anchor id unreal.LightComponentBase.set_cast_shadows | yes |
| 19 | LocalLightComponent | `set_intensity_units` | anchor id unreal.LocalLightComponent.set_intensity_units | yes |
| 20 | PointLightComponent | `set_soft_source_radius` | anchor id unreal.PointLightComponent.set_soft_source_radius | yes |
| 21 | SpotLightComponent | `set_outer_cone_angle` | anchor id unreal.SpotLightComponent.set_outer_cone_angle | yes |
| 22 | SkyLightComponent | `set_real_time_capture` | anchor id unreal.SkyLightComponent.set_real_time_capture | yes |
| 23 | SkyLightComponent | `lower_hemisphere_is_black` | anchor id unreal.SkyLightComponent.lower_hemisphere_is_black | yes |
| 24 | SkyLightComponent | `recapture_sky` | anchor id unreal.SkyLightComponent.recapture_sky | yes |
| 25 | VolumetricCloudComponent | `set_layer_bottom_altitude` | anchor id unreal.VolumetricCloudComponent.set_layer_bottom_altitude | yes |
| 26 | PostProcessComponent | `unbound` | anchor id unreal.PostProcessComponent.unbound | yes |
| 27 | PostProcessSettings | `override_auto_exposure_apply_physical_camera_exposure` | anchor id unreal.PostProcessSettings.override_auto_exposure_apply_physical_camera_exposure | yes |
| 28 | PostProcessSettings | `depth_of_field_fstop` | anchor id unreal.PostProcessSettings.depth_of_field_fstop | yes |
| 29 | PostProcessSettings | `depth_of_field_sensor_width` | anchor id unreal.PostProcessSettings.depth_of_field_sensor_width | yes |
| 30 | PostProcessSettings | `white_temp` | anchor id unreal.PostProcessSettings.white_temp | yes |
| 31 | PostProcessSettings | `color_saturation_shadows` | anchor id unreal.PostProcessSettings.color_saturation_shadows | yes |
| 32 | PostProcessSettings | `lumen_final_gather_quality` | anchor id unreal.PostProcessSettings.lumen_final_gather_quality | yes |
| 33 | PostProcessSettings | `weighted_blendables` | anchor id unreal.PostProcessSettings.weighted_blendables | yes |
| 34 | CameraComponent | `set_constraint_aspect_ratio` | anchor id unreal.CameraComponent.set_constraint_aspect_ratio | yes |
| 35 | CameraComponent | `constrain_aspect_ratio` | anchor id unreal.CameraComponent.constrain_aspect_ratio | yes |
| 36 | PlayerController | `was_input_key_just_pressed` | anchor id unreal.PlayerController.was_input_key_just_pressed | yes |
| 37 | PlayerController | `get_input_analog_key_state` | anchor id unreal.PlayerController.get_input_analog_key_state | yes |
| 38 | PlayerController | `auto_manage_active_camera_target` | Editor Properties list entry | yes |
| 39 | GameplayStatics | `spawn_sound2d` | anchor id unreal.GameplayStatics.spawn_sound2d | yes |
| 40 | GameplayStatics | `play_sound2d` | anchor id unreal.GameplayStatics.play_sound2d | yes |
| 41 | AudioComponent | `fade_out` | anchor id unreal.AudioComponent.fade_out | yes |
| 42 | AudioComponent | `is_ui_sound` | anchor id unreal.AudioComponent.is_ui_sound | yes |
| 43 | SoundWave | `looping` | Editor Properties list entry | yes |
| 44 | InstancedStaticMeshComponent | `batch_update_instances_transforms` | anchor id unreal.InstancedStaticMeshComponent.batch_update_instances_transforms | yes |
| 45 | InstancedStaticMeshComponent | `set_custom_data_value` | anchor id unreal.InstancedStaticMeshComponent.set_custom_data_value | yes |
| 46 | StaticMesh | `static_materials` | anchor id unreal.StaticMesh.static_materials | yes |
| 47 | PrimitiveComponent | `get_material_slot_names` | anchor id unreal.PrimitiveComponent.get_material_slot_names | yes |
| 48 | MaterialInstanceDynamic | `set_vector_parameter_value` | anchor id unreal.MaterialInstanceDynamic.set_vector_parameter_value | yes |
| 49 | MaterialInstance | `scalar_parameter_values` | anchor id unreal.MaterialInstance.scalar_parameter_values | yes |
| 50 | SlateFontInfo | `letter_spacing` | anchor id unreal.SlateFontInfo.letter_spacing | yes |
| 51 | AssetImportTask | `async_` | anchor id unreal.AssetImportTask.async_ | yes |
| 52 | InterchangeGenericAssetsPipeline | `use_source_name_for_asset` | anchor id unreal.InterchangeGenericAssetsPipeline.use_source_name_for_asset | yes |
| 53 | InterchangeGenericCommonMeshesProperties | `vertex_color_import_option` | anchor id unreal.InterchangeGenericCommonMeshesProperties.vertex_color_import_option | yes |
| 54 | InterchangeGenericMaterialPipeline | `material_import` | anchor id unreal.InterchangeGenericMaterialPipeline.material_import | yes |
| 55 | InterchangeManager | `scripted_import_asset_async` | anchor id unreal.InterchangeManager.scripted_import_asset_async | yes |
| 56 | AssetData | `asset_class_path` | anchor id unreal.AssetData.asset_class_path | yes |
| 57 | MaterialEditingLibrary | `connect_material_property` | anchor id unreal.MaterialEditingLibrary.connect_material_property | yes |
| 58 | MaterialEditingLibrary | `get_scalar_parameter_names` | anchor id unreal.MaterialEditingLibrary.get_scalar_parameter_names | yes |
| 59 | MaterialExpressionCustom | `output_type` | Editor Properties list entry | yes |
| 60 | SceneTextureId | `PPI_POST_PROCESS_INPUT0` | anchor id unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0 | yes |
| 61 | ViewTargetBlendFunction | `VT_BLEND_LINEAR` | anchor id unreal.ViewTargetBlendFunction.VT_BLEND_LINEAR | yes |
| 62 | BlendableLocation | `BL_SCENE_COLOR_AFTER_TONEMAPPING` | anchor id unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING | yes |

62/62 confirmed in raw HTML.

