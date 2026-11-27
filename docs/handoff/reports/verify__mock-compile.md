# Report: verify:mock-compile (shell verification workflow, step 1)

## Summary

Built the mock-compile harness and kept it in the repo. It checks every shell file. 12 of the 15 shell .cpp files pass with both compilers in both text modes. Three fail (SunturnFiles, SunturnHUD, SunturnPlayerController), all for real reasons: they use engine API the facts mark UNSURE, or they forget the include where the stubs declare Cast. The lint reports 0 errors and 6 warnings. The self-test catches all 13 injected errors.

WHAT I BUILT (only in native/ue_stubs/, native/mock_compile.sh, /tmp/sunturn-stubs/ and the two facts files):
- native/ue_stubs/gen_stubs.py builds native/ue_stubs/include/ from docs/ue_api_facts.json on every run. It writes 87 engine-path headers (CoreMinimal.h, GameFramework/HUD.h, Components/*, Engine/Canvas.h, Dom/JsonObject.h ...). Each header starts with the facts entries it came from.
  - Only VERIFIED and KNOWN members are declared. The 16 UNSURE members appear only as comments.
  - Enum shapes (namespace / enum class / plain), access levels (AActor::BeginPlay and EndPlay protected, FKey::KeyName private, UStaticMesh::StaticMaterials private, FTransform components protected) and template members are explicit tables in the script.
  - Default arguments that are not literals become stub_def<T>().
  - Headers include only their base class, by-value members and the enums in their signatures; everything else is forward-declared.
  - It also writes include/uht/X.generated.h for the 9 shell headers. GENERATED_BODY() works the way UHT's does (CURRENT_FILE_ID pasted with __LINE__): it declares Super, ThisClass and StaticClass(), deletes copy and move, and leaves access private. A header that forgets its .generated.h fails.
  - The tree is git-ignored by native/ue_stubs/.gitignore.
- native/ue_stubs/handwritten/ (minimal, strict):
  - TArray, TMap, TSet, TPair, FString, FStringView, FName, FText.
  - Double FVector, FVector2D, FRotator, FQuat, FTransform; float FLinearColor. Explicit FLinearColor(FColor). No default constructors beyond the facts.
  - FMath, TSharedPtr and TSharedRef, TObjectPtr, TWeakObjectPtr.
  - NewObject, LoadObject and Cast, which static_assert that their types are UObject classes; IsValid; LOAD_* flags.
  - UE_LOG and the log-category macros, UCLASS, UPROPERTY, UFUNCTION and GENERATED_BODY, TEXT and TCHAR, StringConv, IMPLEMENT_PRIMARY_GAME_MODULE.
  - UObject classes cannot be copied, and pointers to unrelated UObject classes do not convert.
- native/mock_compile.sh:
  - Regenerates the stubs, then checks each shell .cpp with clang++ 18 and g++ 13 (-std=c++20 -fsyntax-only -fno-exceptions -fno-rtti) in two modes. Wide mode: TCHAR is char16_t and TEXT is u"". Format mode: TCHAR is char and UE_LOG / Printf carry a printf format attribute.
  - Warnings are errors: shadowing (-Wshadow, plus clang -Wshadow-all), -Wundef, -Wformat=2, missing return, unused variables, uninitialised variables, double->float, 64->32 (clang) and sign conversions.
  - Prints a PASS/FAIL table, takes optional file names, supports --no-lint and --selftest, runs with -j2 and takes about 9 s (17 s for the self-test).
- native/ue_stubs/uht_lint.py checks:
  - X.generated.h is the last include and matches the header name; GENERATED_BODY is the first line of the body; class prefixes match the base.
  - UPROPERTY only on types UHT supports: no std types, no nested containers. UObject-pointer members of a UCLASS need UPROPERTY; raw UObject pointers in plain structs get a warning.
  - No brace-initialised arrays in UCLASS bodies.
  - Every shell header compiles when included first; each .cpp includes its own header first.
  - No Engine.h / EngineMinimal.h, and no _stub includes.
  - The .uproject is valid JSON and lists the module.
  - Build.cs modules cover every included engine header (include -> module mapped from the facts).
  - The three ini files parse and every key is in the facts ini table: all keys are present.
  - Every file under Shell/ is pure ASCII.
  - Name-collision check: reflected names of UObject/_ObjectBase, Actor, Info, GameModeBase, Controller, PlayerController and HUD, taken from Epic's Python reference pages (cached in /tmp/sunturn-stubs/pages/, lists kept in native/ue_stubs/inherited_names.json), plus the facts' C++ names, compared against our members, parameters and locals. There are no collisions in the current shell.
- native/ue_stubs/selftest.sh, run through mock_compile.sh --selftest, catches 13 of 13 injected errors, each in a file that passes unmodified:
  1. a member not in the facts (SetLightFunctionMaterial)
  2. a wrong argument count
  3. a removed Components/ExponentialHeightFogComponent.h include (incomplete type)
  4. a local PrimaryActorTick shadowing an inherited member (g++ -Wshadow)
  5. an FString passed to %s without *
  6. %d with an int64
  7. a missing Printf argument
  8. an implicit double->float
  9. a narrow literal where a TEXT literal is expected (wide mode)
  10. a TObjectPtr member without UPROPERTY (lint)
  11. access to the protected FTransform::Rotation
  12. a missing GENERATED_BODY (lint)
  13. a local named bHidden (lint name-collision)
- native/ue_stubs/README.md explains what the harness can and cannot catch (bluntly), how to run it, the places where the stubs are deliberately stricter than the engine, and how to add a verified API.

FACTS ADDED OR CORRECTED (written atomically; JSON format kept; mirrored as a new section 10c in UE_API_FACTS.md, section 11 counts updated to 752/346/19; pipeline/tests/test_setup.py still passes 36/36):
- FVector2D() and FColor() as KNOWN. Evidence: the Python pages show unreal.Vector2D(x=0.0, y=0.0) and unreal.Color(b,g,r,a) as reflected structs, and reflected structs must be default-constructible.
- FInputModeGameOnly base set to FInputModeDataBase. Evidence: the facts' own SetInputMode(const FInputModeDataBase&) plus the section 5.4 recipe.
- FUTF8ToTCHAR::Get() and Length() as KNOWN. Evidence: the facts' FString(int32, const TCHAR*) row already says "use with FUTF8ToTCHAR".
- New ModuleManager entry (IMPLEMENT_PRIMARY_GAME_MODULE, FDefaultGameModuleImpl). It was documented only in markdown section 3.3, so the include -> module check could not map Modules/ModuleManager.h.
- New FActorTickFunction entry with bCanEverTick as KNOWN, and an opaque FActorComponentTickFunction. Evidence: Python pages ActorTickFunction, TickFunction and ActorComponentTickFunction (C++ file EngineBaseTypes.h) confirm the types and show that bCanEverTick is not reflected; section 5.1 already prescribes it.
- Nothing UNSURE was promoted.

NOT VERIFIED / LIMITS:
- Nothing was compiled with MSVC, UBT or UHT, and nothing was linked.
- The stubs are only as correct as the facts. A wrong KNOWN signature passes here.
- The stubs are deliberately stricter than the engine in places (CoreMinimal without logging or UObject, Cast only through UObject/UObjectGlobals.h, no default constructors on FVector and friends, single-type FMath). That is why the Cast findings below are minor.
- g++ uninitialised-variable flow analysis does not run with -fsyntax-only.
- Six lint warnings are reported but not counted as findings: raw UObject pointers in plain structs (FSunturnMeshRef::Mesh, FSunturnDiagContext x4, all of which are transient views of objects owned elsewhere through UPROPERTY), and the unused Slate module, which is listed below.

## Findings (6)

### 1. [major · confidence high · owner cpp] Manifest/probe JSON loading depends on UNSURE FJsonSerializer::Deserialize

- **Where:** `Sunturn/Source/Sunturn/Shell/SunturnFiles.cpp:67`
- **Detail:** All 4 runs fail: clang "SunturnFiles.cpp:67:25: error: no member named 'Deserialize' in 'FJsonSerializer'"; g++ "'Deserialize' is not a member of 'FJsonSerializer'". The facts label FJsonSerializer::Deserialize (and Serialize) UNSURE, so the stubs do not declare them. SunturnFiles::LoadJsonObject (gen_manifest.json and probe.json) is the only parser in the shell. If the two-argument form does not compile on the owner's engine, the whole module fails to build; the runtime fallback in the comment ('parse error returns false') does not help with a compile error. This is the most important unverified dependency in the shell.
- **Suggested fix:** Preferred: parse the bytes with the portable core's own std-only JSON reader (Core/ already has JSON foundations; SunturnFiles already reads the file as UTF-8 bytes) and drop the Json module. Then FJsonObject, FJsonValue and TJsonReaderFactory are no longer needed either. Alternative: the director produces evidence and promotes Deserialize to KNOWN in both facts files; the mock compile then passes without any shell change.

### 2. [major · confidence high · owner cpp] Slate font path uses two UNSURE APIs; the documented fallback is a manual code edit after a failed build

- **Where:** `Sunturn/Source/Sunturn/Shell/SunturnHUD.cpp:421`
- **Detail:** All 4 runs fail. Line 421: clang "no viable conversion from 'FString' to 'int32'" / g++ "cannot convert 'FString' to 'int32' in initialization" for FSlateFontInfo(FontPaths[FontIndex], float(Points)): the facts mark the (path, size) constructor UNSURE, so it is not declared. Line 428: clang "no matching constructor for initialization of 'FCanvasTextItem'" / g++ "no matching function for call to 'FCanvasTextItem::FCanvasTextItem(const FVector2D&, FText, const FSlateFontInfo&, const FLinearColor&)'": the Slate overload is UNSURE. The comment in DrawSlateRun tells a beginner to 'replace its body with return false' if it does not compile. That only works after a failed build and someone editing C++.
- **Suggested fix:** Make DrawSlateRun compile on any engine. Option 1: wrap both calls in a C++20 detection, e.g. `if constexpr (requires { FSlateFontInfo(FString(), 1.0f); FCanvasTextItem(FVector2D(), FText::GetEmpty(), std::declval<const FSlateFontInfo&>(), FLinearColor(1.f,1.f,1.f,1.f)); }) { ... } else { return false; }`. The expressions must depend on a template parameter to be SFINAE-safe, so put them in a small helper template. Option 2: follow facts section 5.5 preference 1: UFont assets imported by the editor script, drawn with the KNOWN FCanvasTextItem(Pos, FText, const UFont*, Color), and drop the Slate path.

### 3. [major · confidence high · owner cpp] Mouse-wheel polling uses UNSURE EKeys::MouseWheelAxis

- **Where:** `Sunturn/Source/Sunturn/Shell/SunturnPlayerController.cpp:118`
- **Detail:** All 4 runs fail: clang "SunturnPlayerController.cpp:118:56: error: no member named 'MouseWheelAxis' in 'EKeys'"; g++ "'MouseWheelAxis' is not a member of 'EKeys'". The facts mark EKeys::MouseWheelAxis UNSURE. The runtime fallback (use whichever of axis or scroll keys reports) does not protect against a compile error.
- **Suggested fix:** Drop the axis read and rely on the KNOWN EKeys::MouseScrollUp / MouseScrollDown edges (already polled at lines 110-116), or guard the axis read with a requires-expression inside a template helper. Hour turning still works through Tab+A/D and LB/RB.

### 4. [minor · confidence medium · owner cpp] Cast<> used without including its facts header (UObject/UObjectGlobals.h)

- **Where:** `Sunturn/Source/Sunturn/Shell/SunturnHUD.cpp:109`
- **Detail:** SunturnHUD.cpp:109 (Cast<ASunturnPlayerController>) and SunturnPlayerController.cpp:147 (Cast<ASunturnDirector>). All 4 runs: clang "use of undeclared identifier 'Cast'" / g++ "'Cast' was not declared in this scope". The facts list Cast under UObjectGlobals (include UObject/UObjectGlobals.h). Every other shell .cpp that calls Cast includes that header; these two do not. In the real engine Cast lives in Templates/Casts.h and is very probably reachable through GameFramework/Actor.h, so the real build likely works. With NoPCHs and no unity build this is still the include-what-you-use policy (stricter stub model, see README).
- **Suggested fix:** Add #include "UObject/UObjectGlobals.h" to SunturnHUD.cpp and SunturnPlayerController.cpp.

### 5. [minor · confidence medium · owner cpp] Dependency module Slate is listed but nothing in the shell needs it

- **Where:** `Sunturn/Source/Sunturn/Sunturn.Build.cs:33`
- **Detail:** uht_lint: "WARN [build-modules] Sunturn.Build.cs: dependency module Slate is listed but no shell include needs it". FSlateFontInfo is in SlateCore (Fonts/SlateFontInfo.h). No shell header maps to the Slate module. Harmless for the build, but it is an extra dependency. If the Slate font path is removed (see the HUD finding), SlateCore can go as well.
- **Suggested fix:** Remove "Slate" from PublicDependencyModuleNames, or keep it with a comment saying why.

### 6. [minor · confidence medium · owner cpp] Engine cloud material is loaded by path but its folder is not cooked

- **Where:** `Sunturn/Source/Sunturn/Shell/SunturnSkyRig.cpp:34`
- **Detail:** SunturnSkyRig.cpp:34 loads /Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst by string. Config/DefaultGame.ini does not have the facts' (UNSURE) line +DirectoriesToAlwaysCook=(Path="/Engine/EngineSky/VolumetricClouds"). Facts section 7.24: assets referenced only by string are not cooked. Effect: no clouds in packaged builds. It does not crash, because the load is null-checked. Editor and PIE are unaffected.
- **Suggested fix:** Either add the UNSURE cook line from the facts ini table to DefaultGame.ini, or accept no clouds in packaged builds and say so in the F9 report.

## Table / raw evidence

```
file                               clang/wide  clang/fmt   gcc/wide    gcc/fmt
----                               ----------  ---------   --------    -------
SunturnAssetLibrary.cpp            PASS        PASS        PASS        PASS
SunturnAudio.cpp                   PASS        PASS        PASS        PASS
SunturnCameraRig.cpp               PASS        PASS        PASS        PASS
SunturnDiagnostics.cpp             PASS        PASS        PASS        PASS
SunturnDirector.cpp                PASS        PASS        PASS        PASS
SunturnFiles.cpp                   FAIL(2)     FAIL(2)     FAIL(1)     FAIL(1)    <- FJsonSerializer::Deserialize (UNSURE)
SunturnGameMode.cpp                PASS        PASS        PASS        PASS
SunturnHUD.cpp                     FAIL(4)     FAIL(4)     FAIL(3)     FAIL(3)    <- Slate ctor + overload (UNSURE), Cast include
SunturnModule.cpp                  PASS        PASS        PASS        PASS
SunturnPlayerController.cpp        FAIL(3)     FAIL(3)     FAIL(2)     FAIL(2)    <- EKeys::MouseWheelAxis (UNSURE), Cast include
SunturnProbe.cpp                   PASS        PASS        PASS        PASS
SunturnProbeSky.cpp                PASS        PASS        PASS        PASS
SunturnProbeUi.cpp                 PASS        PASS        PASS        PASS
SunturnScenery.cpp                 PASS        PASS        PASS        PASS
SunturnSkyRig.cpp                  PASS        PASS        PASS        PASS
(FAIL(n) = number of log lines that mention 'error'.)
uht_lint: 0 error(s), 6 warning(s): 5 gc-safety warnings (raw UObject* in plain structs FSunturnMeshRef / FSunturnDiagContext), 1 unused Slate module.
selftest: 13 / 13 injected errors caught.
pipeline/tests/test_setup.py: 36 tests OK after the facts edits.
```
