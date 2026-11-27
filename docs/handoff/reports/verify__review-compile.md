# Report: review:compile (shell verification workflow, step 1)

## Summary

Verdict: I read every file in Sunturn/Source/Sunturn/Shell (31 files), both Target.cs files, Sunturn.Build.cs, Config/*.ini and Sunturn.uproject. I checked them the way UHT, UBT, MSVC and the linker would. I found no blocker that I can prove. I report only two minor, low-confidence items, both best handled in the Turkish setup guide.

WHAT I RAN
- jq/python queries against docs/ue_api_facts.json for every engine member the shell touches.
- Python reference pages (UE 5.8) for Actor, HUD, PlayerController, Controller, GameModeBase and Object, cached in /tmp/sunturn-compilerev/pages. From them I extracted 413 reflected member names and compared them, converted to snake_case, with every identifier in the shell. The only matches are the engine members the shell calls on purpose. No local or parameter has the name of a reflected member, so no C4458 from these.
- A script that computes the include closure of each Core file and checks that every std:: name used is covered by an explicit include.
- Greps of Core for MSVC-hostile constructs.

WHAT I COULD NOT VERIFY
- Real UHT, UBT, MSVC 14.44 and the linker.
- Exactly what BuildSettingsVersion.Latest switches on in 5.8.
- Whether every setter on the MinimalAPI-style light, fog and cloud components is exported with ENGINE_API. The Python reference proves only reflection, not export. From memory each such setter carries ENGINE_API; confidence medium.
- No runtime behaviour.
- I did not run native/ue_stubs.

CHECKED AND CORRECT (do not "fix" these)
- .uproject: FileVersion 3; module "Sunturn" Runtime/Default matches the folder, Build.cs and IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, Sunturn, "Sunturn"), which appears exactly once (SunturnModule.cpp). Blank EngineAssociation only causes the "select engine" prompt, which the guide must explain.
- Target.cs: class and file names match. BuildSettingsVersion.Latest and EngineIncludeOrderVersion.Latest match the engine's own editor target, so they do not trigger the "modifies values of properties ... unique build environment" error that older V-numbers cause on a launcher engine.
- Build.cs: PCHUsage = NoPCHs, bUseUnity = false, CppStandard = CppStandardVersion.Cpp20 (the engine default) and PrivateIncludePaths.Add(ModuleDirectory) are all valid property names. There is a dependency module for every include: Core, CoreUObject, Engine, InputCore, Slate/SlateCore (FSlateFontInfo, Slate canvas text), Json. RHI is not used and not needed.
- UHT: every UCLASS header includes its own X.generated.h last, with a matching file name. GENERATED_BODY comes first, then public:. There is no UCLASS in a namespace. Every UPROPERTY is TObjectPtr or a TMap of TObjectPtr (allowed; no nested containers). Forward-declared UObject types in UPROPERTY/TObjectPtr/TWeakObjectPtr are fine. Non-UObject by-value members (FSunturnProbe, FSunturnDiagnostics, FSunturnFrame, TMap<int32, FSlateFontInfo>) are complete types in the header. That matters because UHT defines the vtable-helper constructor and the destructor in .gen.cpp, and incomplete types would fail there. Not using SUNTURN_API is fine for a single module. Headers without Public/Private resolve as "Shell/X.h" via ModuleDirectory. Object file names cannot collide: the Shell files are Sunturn*.cpp and the Core files are st_*.cpp.
- Includes (NoPCH, non-unity): each .cpp includes the header of every engine type, function and macro it names. See the table. Anonymous-namespace helpers that repeat across files (e.g. SmoothStep01) are fine because unity builds are off.
- Signatures, compared with the facts file and memory:
  - SpawnActor<T>(UClass*, FVector, FRotator, FActorSpawnParameters).
  - SetWorldLocationAndRotation(FVector, FRotator).
  - SetFieldOfView(float).
  - FPostProcessSettings fields with their bOverride_ flags; AEM_Histogram; EDynamicGlobalIlluminationMethod::Lumen/ScreenSpace; EReflectionMethod::Lumen/ScreenSpace into TEnumAsByte.
  - SetVolumetricFogAlbedo(FColor) is fed .ToFColor(true). SetVectorParameterValueOnMaterials takes an FVector.
  - AddInstances(const TArray<FTransform>&, bool).
  - LoadObject<T>(nullptr, path, nullptr, LOAD_NoWarn | LOAD_Quiet).
  - FJsonObject::TryGet*Field(const TCHAR*→FStringView, ...) and its Values member; FJsonSerializer::Deserialize with 2 arguments.
  - FUTF8ToTCHAR(const ANSICHAR*, int32) followed by FString(Len, Ptr), with no stored temporaries. No UTF8_TO_TCHAR or TCHAR_TO_UTF8 is kept beyond its expression.
  - AHUD::GetTextSize; FCanvasTile/Line/TextItem; Texture->GetResource() with TextureResource.h included.
  - EKeys spellings: D, A, W, S, Left, Right, Up, Down, Gamepad_LeftX/LeftY/LeftTriggerAxis/RightTriggerAxis/LeftShoulder/RightShoulder, LeftShift, RightShift, Tab, MouseScrollUp/Down, MouseWheelAxis, F1, F2, F5, F9. All UE5 names, high confidence.
  - Accessed public members: bShowMouseCursor, bAutoManageActiveCameraTarget, PostProcessSettings, UPostProcessComponent::Settings/bUnbound/bEnabled/BlendWeight/Priority, UAudioComponent::bAllowSpatialization/bIsUISound, USoundWave::bLooping, UMaterialInstance::ScalarParameterValues/VectorParameterValues/TextureParameterValues, FStaticMaterial::MaterialInterface/MaterialSlotName, PrimaryActorTick, AHUD::Canvas. All are public.
  - Base constructors are default-argument FObjectInitializer constructors, so the user-declared default constructors are fine.
- Format strings: I counted specifiers against arguments in all ~70 Printf/UE_LOG calls. Every %s gets a const TCHAR* (via *Str, a TEXT literal or a ternary of literals), every %d an int32, %u a uint32, %f a float. With bValidateFormatStrings these compile.
- Narrowing and C4244 under a possible UnsafeTypeCast=Error: every double→float and float→int is cast explicitly, FVector/FVector2D/FVector4 are built from double(...), and every FMath::Clamp/Min/Max has same-typed arguments.
- Shadowing (C4456-C4459 are errors): no nested re-declarations; sibling loop variables only. No local hides a file-scope constant, and no local or parameter matches a reflected AActor/APlayerController/AController/AHUD/AGameModeBase member. GameMode already uses ThisWorld/SpawnInfo. The FSunturnDiagnostics methods are named Info/Warn/Error: no clash, because UE_LOG fully qualifies ::ELogVerbosity::Error, and Diag->Error(...) next to a local FString Error is member access.
- Linker: every declared member function of every class has a definition (14 classes and namespaces enumerated). LogSunturn is declared once (SunturnLog.h) and defined once (SunturnModule.cpp). Header helpers in SunturnSpace.h are inline. No static data members exist.
- TMap::Add with nullptr or raw pointers into TObjectPtr values resolves to the rvalue overload with no ambiguity. Ternaries of different-length TEXT literals decay to const TCHAR*.
- Non-ASCII text in the shell is written only as \u escapes inside TEXT(); all Shell and Core sources are pure ASCII. The result is therefore independent of the Turkish code page and of whether UBT passes /utf-8.

CORE ON MSVC (risk: LOW)
- How UBT compiles a std-only Core .cpp: the same /W4 /permissive- C++20 command line as the shell, plus a forced include of the module's Definitions header. That header holds only ALL_CAPS macros (WITH_EDITOR, UE_BUILD_*, SUNTURN_API, PLATFORM_*), so it cannot collide with Core's snake_case names.
- Exceptions and RTTI are off (/GR-; to my knowledge _HAS_EXCEPTIONS=0 for the STL). Warnings are not errors in general. Shadow (C4456-9) and probably undefined-identifier-in-#if (C4668) are errors, and with format validation and possibly unsafe-cast checks under Latest.
- The Core test flags already cover these: -fno-exceptions -fno-rtti -Wshadow -Wundef -Wconversion -Werror on gcc, clang and libc++. My greps found:
  - no __builtin, __attribute__, M_PI, ssize_t, long/unsigned-long assumptions, #pragma other than once, or preprocessor conditionals at all;
  - no throw, try, dynamic_cast or typeid; no non-ASCII; no u8 or char8_t; no constexpr calls into <cmath>; no designated initialisers;
  - no reflection markup that would make UBT hand a Core header to UHT;
  - every .cpp lives in namespace st; there is no main().
- Every std:: name used (vector, string, string_view, cstdint types, size_t, move, pair, function, unique_ptr/make_unique, sort, unique, lower_bound, array, initializer_list, to_string, cmath functions) has its own header in that file's include closure. So nothing relies on libstdc++ or libc++ transitive includes that MSVC's STL lacks.
- Locals named y0/y1 (st_curve.cpp, st_ui.cpp) share names with UCRT's non-standard y0()/y1() functions. MSVC C4459 is reported for hidden global variables, not functions, so this should not fire (low-confidence remark only).
- No shell file includes any Core header today. The Core .cpp files are therefore compiled into the module for no benefit yet. Cheapest robust mitigation: (1) a one-time MSVC check of Core, e.g. a windows-2022 CI job running cl /std:c++20 /W4 /permissive- /GR- /EHs-c- /D_HAS_EXCEPTIONS=0 /we4456 /we4457 /we4458 /we4459 /we4668 /c on Core/*.cpp; (2) in the Turkish guide, an emergency step: if an error names a file under Core/, move that folder out of Source/Sunturn and rebuild. The shell does not use it, so the probe still builds and runs.

REMAINING UNSURE ITEMS (already isolated with fallbacks; not counted as findings)
- The legacy FSlateFontInfo(FString path, float) constructor and the FCanvasTextItem Slate-font overload, both only in ASunturnHUD::DrawSlateRun. I believe both still exist in 5.x; at worst they are marked deprecated, which gives warning C4996, not an error.
- The default cloud material path and the BasicShapeMaterial "Color" parameter are runtime-only and handled.
- Polling under Enhanced Input is a runtime question, with a fallback in DefaultInput.ini.

## Findings (2)

### 1. [minor · confidence low · owner docs] Only UNSURE compile dependency in the shell; its fallback asks a beginner to edit C++

- **Where:** `Sunturn/Source/Sunturn/Shell/SunturnHUD.cpp:378`
- **Detail:** DrawSlateRun uses FSlateFontInfo(FontPaths[FontIndex], float(Points)) and FCanvasTextItem(Pos, FText, *FontInfo, Color). Both are UNSURE in docs/ue_api_facts.json: the FSlateFontInfo entry calls it a 'Legacy "font file path" constructor', and the FCanvasTextItem Slate-font variant is also UNSURE. I believe both exist in 5.5-5.8 and at worst carry a deprecation (C4996 is a warning, not an error), so I do not expect a build failure. If either is gone, the WHOLE module fails to compile. The current recovery is a comment in the code ('replace its body with return false;'), which the owner (a beginner) would have to find and apply after reading an MSVC error in English.
- **Suggested fix:** Keep the code. In docs/KURULUM.md (step 1b), add a copy-paste troubleshooting entry, in Turkish first: if the build error mentions SunturnHUD.cpp together with FSlateFontInfo or FCanvasTextItem, open Sunturn/Source/Sunturn/Shell/SunturnHUD.cpp, find 'bool ASunturnHUD::DrawSlateRun', replace everything between its braces with '{ return false; }' and rebuild. All text then uses the engine font. Optionally quote the exact error lines the owner should look for (C2664 / C2665 'no overloaded function could convert', or C4996 as a harmless warning).

### 2. [minor · confidence medium · owner docs] Core .cpp files go into the Unreal module unused and have never seen MSVC; no recovery path is documented

- **Where:** `Sunturn/Source/Sunturn/Sunturn.Build.cs:7`
- **Detail:** The Build.cs comment says 'UnrealBuildTool compiles every .cpp below this folder, both kinds alike'. No Shell file includes a Core header today (grep for 'Core/' and 'st_' in Shell matches only comments in SunturnFrame.h). So the Core .cpp files (33 files, about 10.8k lines including headers) give the first build no benefit, yet any MSVC-only error in them fails it. My scan found no concrete MSVC-incompatible construct; details are in the summary, and I judge the risk LOW. Still, the Core code has only been built with g++ and clang, never with cl.exe under /W4 /permissive- /GR- with C4456-C4459 and C4668 treated as errors.
- **Suggested fix:** Cheapest: add an emergency step to docs/KURULUM.md: 'If the build error names a file under Sunturn/Source/Sunturn/Core/, close Visual Studio, move the Core folder out of Source/Sunturn (e.g. to the desktop), right-click Sunturn.uproject, choose Generate Visual Studio project files, and build again. The probe does not use Core yet.' Robust: one MSVC check, e.g. a GitHub Actions windows-2022 job with: cl /nologo /std:c++20 /W4 /permissive- /Zc:__cplusplus /GR- /EHs-c- /D_HAS_EXCEPTIONS=0 /we4456 /we4457 /we4458 /we4459 /we4668 /c Sunturn\Source\Sunturn\Core\*.cpp

## Table / raw evidence

```
PER-FILE INCLUDE AUDIT (engine symbol -> providing header; all present unless noted)
SunturnModule.cpp: FDefaultGameModuleImpl, IMPLEMENT_PRIMARY_GAME_MODULE -> Modules/ModuleManager.h; DEFINE_LOG_CATEGORY -> Logging/LogMacros.h (via SunturnLog.h). OK
SunturnGameMode.cpp: AGameModeBase -> GameFramework/GameModeBase.h; FActorSpawnParameters, UWorld::SpawnActor -> Engine/World.h; ESpawnActorCollisionHandlingMethod -> Engine/EngineTypes.h; UE_LOG -> SunturnLog.h; director/HUD/PC headers included. OK
SunturnPlayerController.cpp: APlayerController, FInputModeGameOnly -> GameFramework/PlayerController.h; EKeys -> InputCoreTypes.h; FMath -> CoreMinimal; Cast -> via PlayerController.h; ASunturnDirector complete -> Shell/SunturnDirector.h. OK
SunturnDirector.cpp: UCameraComponent -> Camera/CameraComponent.h; USceneComponent -> Components/SceneComponent.h; EComponentMobility -> Engine/EngineTypes.h; UGameUserSettings -> GameFramework/GameUserSettings.h; UGameplayStatics -> Kismet/GameplayStatics.h; FCommandLine/FEngineVersion/FParse/FPaths -> Misc/*.h; NewObject -> UObject/UObjectGlobals.h; every subsystem header included. OK
SunturnCameraRig.cpp: UCameraComponent; FPostProcessSettings -> Engine/Scene.h; APlayerController::GetViewportSize -> PlayerController.h. OK
SunturnFiles.cpp: FUTF8ToTCHAR -> Containers/StringConv.h; FFileHelper -> Misc/FileHelper.h; FPaths; FJsonObject/FJsonValue -> Dom/*.h; TJsonReaderFactory -> Serialization/JsonReader.h; FJsonSerializer -> Serialization/JsonSerializer.h (module Json). OK
SunturnProbe.cpp / SunturnProbeUi.cpp / SunturnProbeSky.cpp: Json Dom headers; FMath; std::fmod/sin/cos/asin/sqrt -> <cmath>. OK
SunturnDiagnostics.cpp: IFileManager -> HAL/FileManager.h; IConsoleManager/IConsoleVariable -> HAL/IConsoleManager.h; UGameplayStatics::GetPlatformName; UKismetSystemLibrary::GetBuildConfiguration -> Kismet/KismetSystemLibrary.h; FDateTime -> Misc/DateTime.h; FEngineVersion; FFileHelper (EEncodingOptions); FPaths; FCommandLine. OK
SunturnHUD.cpp: FCanvasTileItem/LineItem/TextItem, SE_BLEND_Translucent -> CanvasItem.h; UCanvas -> Engine/Canvas.h; GEngine -> Engine/Engine.h; UFont -> Engine/Font.h; UTexture2D -> Engine/Texture2D.h; FTextureResource (complete, needed for the const FTexture* conversion) -> TextureResource.h; FSlateFontInfo -> Fonts/SlateFontInfo.h; FText -> Internationalization/Text.h; <cmath>. OK
SunturnAssetLibrary.cpp: UStaticMesh, FStaticMaterial, GetBounds -> Engine/StaticMesh.h; UMaterialInstance, FScalar/Vector/TextureParameterValue -> Materials/MaterialInstance.h; UMaterialInterface; USoundBase -> Sound/SoundBase.h; UTexture2D; LoadObject -> UObject/UObjectGlobals.h; Json Dom. OK
SunturnAudio.cpp: UAudioComponent -> Components/AudioComponent.h; USoundWave -> Sound/SoundWave.h; UGameplayStatics::PlaySound2D; NewObject. OK
SunturnScenery.cpp: UInstancedStaticMeshComponent, UStaticMeshComponent, UMeshComponent, UPointLightComponent, USpotLightComponent -> Components/*.h; ELightUnits, ECollisionEnabled, EComponentMobility -> Engine/EngineTypes.h. OK
SunturnSkyRig.cpp: UDirectionalLightComponent, UExponentialHeightFogComponent, UPostProcessComponent, USkyAtmosphereComponent, USkyLightComponent, UVolumetricCloudComponent -> Components/*.h; FWeightedBlendable, AEM_Histogram, FPostProcessSettings -> Engine/Scene.h; LoadObject. OK

API SPOT-CHECKS AGAINST docs/ue_api_facts.json (all VERIFIED unless noted)
SetRealTimeCapture, SetAtmosphereSunLight(+Index), SetAtmosphereSunDiskColorScale, SetLightSourceAngle, SetEnableLightShaftBloom, SetVolumetricScatteringIntensity, SetFogInscatteringColor, SetStartDistance, SetVolumetricFogScatteringDistribution, SetVolumetricFogAlbedo(FColor), SetVolumetricFogExtinctionScale, UVolumetricCloudComponent::SetMaterial, SetIntensityUnits, SetUseInverseSquaredFalloff, SetSourceRadius, SetConstraintAspectRatio, SetFieldOfView, GetViewportSize, IsInputKeyDown / WasInputKeyJustPressed / GetInputAnalogKeyState, AddInstances(TArray, bool), SetVectorParameterValueOnMaterials(FName, FVector), AHUD::GetTextSize, FadeIn / AdjustVolume / IsPlaying, GetOverallScalabilityLevel / ApplyNonResolutionSettings, all FPostProcessSettings fields used.
KNOWN: SetViewTarget, GetViewTarget, PlayerTick, FJsonObject::TryGet*Field and Values, FCanvasTextItem (UFont overload), GEngine->GetLargeFont.
UNSURE: FSlateFontInfo(FString, float) and the FCanvasTextItem Slate overload (DrawSlateRun only); EKeys::MouseWheelAxis.

SHADOWING CROSS-CHECK
413 reflected member names from the Actor, HUD, PlayerController, Controller, GameModeBase and Object pages, compared with every shell identifier converted to snake_case. The only matches are engine API calls made on purpose (AddTickPrerequisiteActor, DefaultPawnClass, GetInputAnalogKeyState, GetOwningPlayerController, GetTextSize, GetViewTarget, GetViewportSize, HUDClass, IsInputKeyDown, PlayerControllerClass, StartPlay, WasInputKeyJustPressed, bShowMouseCursor). No local or parameter collides.

CORE SCAN (Sunturn/Source/Sunturn/Core, read-only)
- Missing std headers in any file's include closure: 0.
- Preprocessor conditionals: 0. throw / try / dynamic_cast / typeid: 0. Non-ASCII bytes: 0.
- __builtin / __attribute__ / M_PI / ssize_t / long: 0. Lambdas: 3, all simple. Files without namespace st: 0. Reflection markup: 0.
```
