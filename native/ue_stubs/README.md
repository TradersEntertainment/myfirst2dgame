# Mock compile for the Unreal shell (`native/ue_stubs/`)

Unreal Engine cannot run on the development machine, so nothing in `Sunturn/Source/Sunturn/Shell/` can be
compiled for real here. This directory is the next best thing: **stub headers that declare exactly the engine
API recorded in `docs/ue_api_facts.json` (VERIFIED and KNOWN entries only) and nothing else**, plus a script
that syntax-checks every shell `.cpp` against them with two compilers and a small UHT/UBT-style lint.

It is a strict gate, not a rubber stamp: if the shell uses an engine symbol that is not in the facts, uses one
with the wrong signature, forgets an include, mixes narrow and wide text, passes an `FString` to `%s`, narrows
a `double` to `float` implicitly, or shadows an engine member, the run fails.

**A PASS here does not mean the shell compiles in Unreal.** Read "What it cannot catch" before trusting it.

## How to run

```bash
native/mock_compile.sh                      # all shell .cpp files, both compilers, both modes, then the lint
native/mock_compile.sh SunturnHUD.cpp       # only some files (bare names or paths)
native/mock_compile.sh --no-lint            # compiles only
native/mock_compile.sh --selftest           # mutation self-test (every injected error must be caught)
python3 native/ue_stubs/uht_lint.py         # the lint alone
python3 native/ue_stubs/uht_lint.py --refresh-names   # re-download the inherited-name lists (network)
python3 native/ue_stubs/check_evidence.py   # the facts' build-evidence lines against git history (also a lint check)
```

Output: a PASS/FAIL table per file x {clang++, g++} x {wide, format}, plus `fallback`, `cand-a`, `cand-b`, `cand-ab` columns; compiler logs in
`/tmp/sunturn-stubs/logs/<file>.<compiler>.<mode>.log`; lint lines `ERROR [check] file:line: message`.
Exit status is non-zero on any compile failure or lint ERROR. A full run takes about 10-20 s with `-j2`
(`MOCK_JOBS` changes the parallelism).

## Files

| file | what |
|---|---|
| `gen_stubs.py` | Generates `include/` from the facts JSON + `handwritten/`. Run on every mock compile. |
| `handwritten/` | What cannot be derived from the JSON: `TArray/TMap/TSet/TPair`, `FString/FName/FText`, math types, `TSharedPtr/Ref`, `MakeShared`, `FChar`, `TObjectPtr`, `TWeakObjectPtr`, `NewObject/LoadObject/Cast`, `UE_LOG` and log categories, `UCLASS/UPROPERTY/GENERATED_BODY`, `TEXT`/`TCHAR`, StringConv, the module macro. Each file names the facts entries it implements. |
| `include/` | Build output (git-ignored). Engine include paths: `CoreMinimal.h`, `GameFramework/HUD.h`, `Components/...`. `include/uht/` holds the `X.generated.h` stand-ins for the shell headers. |
| `uht_lint.py` | UHT/UBT-ish lint (list of checks at the top of the file). |
| `inherited_names.json` | Reflected member names of `UObject`, `AActor`, `AInfo`, `AGameModeBase`, `AController`, `APlayerController`, `AHUD` from Epic's Python reference (so the name-collision check runs offline). |
| `check_evidence.py` | Checks every "compiled in PC round N, commit `<hash>`, `Shell/<file>:<line>`" line of the facts against git history (the cited line of the cited commit must hold the member's name; an operator's symbol, and for `operator[]` the opening bracket of `X[i]`). Run by the lint as `facts-evidence`. |
| `selftest.sh` | Mutation self-test (see "The self-test" below). |
| `../mock_compile.sh` | The driver. |

## What the two modes and the flags mean

- **wide**: `TCHAR` is `char16_t` and `TEXT("x")` is `u"x"`, like Windows (16-bit `TCHAR`). A narrow `"x"`
  where `const TCHAR*` is expected fails. `UE_LOG` / `FString::Printf` require a `TEXT` literal and reject
  class-type arguments (an `FString` without `*`).
- **fallback** (clang++, wide; only files that contain `requires`): compiled with `-DSTUB_FALLBACK_BRANCHES`,
  which hides the engine API the shell reaches only behind a C++20 `requires` check (`REQUIRES_GUARDED` in
  `gen_stubs.py`: `FApp::GetGraphicsRHI`, `APlayerController::PlayerInput`; the Slate `FCanvasTextItem` overload left
  the list in Round 3, when `SunturnHUD.cpp` dropped its `requires` check). Both exist on UE 5.8.4, so the normal runs
  take the "available" branch like the real build; this run compiles the fallback branch (TECH_SPEC 9.6: both
  branches must compile).
- **cand-a / cand-b** (clang++, wide; only files that contain `requires`): UNSURE facts members with
  `"candidate": "<tag>"` are declared in the stubs inside `#ifdef STUB_CANDIDATE_<TAG>`, so no normal run sees them.
  `cand-a` defines `STUB_CANDIDATE_FORCE_FEEDBACK_A` + `STUB_CANDIDATE_APP_FOCUS` (the native
  `APlayerController::PlayDynamicForceFeedback` overload, `FApp::HasFocus`), `cand-b` defines
  `STUB_CANDIDATE_FORCE_FEEDBACK_B` + `STUB_CANDIDATE_APP_FOCUS` (`IInputInterface::SetForceFeedbackChannelValues`,
  `FForceFeedbackValues`, `GenericApplication::GetInputInterface`, `FSlateApplicationBase::Get / IsInitialized /
  GetPlatformApplication`). Feel lab phase 0 (2026-11-27): the shell's rumble has two UNVERIFIED force-feedback
  candidates and a silent fallback; these runs compile each candidate branch, the normal runs compile the fallback
  (TECH_SPEC 9.6). A candidate is promoted (tag removed, VERIFIED with file and line) only from the real header.
  The classes of candidate (b) exist in every run with no members (their headers are included by the shell only
  under `__has_include`), so the normal runs also prove that the requires-check fails cleanly when a class exists
  but its members do not.
- **format**: `TCHAR` is `char` so `UE_LOG` / `FString::Printf` can carry `__attribute__((format(printf)))`:
  `%s` with an `FString`, `%d` with `int64` / `size_t` / `double`, and missing arguments fail. (Unreal validates
  format strings at compile time in recent versions.) `int64` is `long long` as on Windows: use `%lld`.
  Two range warnings (`-Wtype-limits`, `-Wtautological-constant-out-of-range-compare`) are off in this mode
  only, because comparing a `char` with UTF-16 surrogate constants is an artefact of the mode.
- Errors (`-Werror`): `-Wall -Wextra` (minus unused-parameter / missing-field-initializers),
  `-Wshadow` (g++: a local or parameter that shadows a member, inherited ones included - MSVC C4456-C4459 are
  errors in Unreal), clang `-Wshadow-all`, `-Wundef` (C4668), `-Wformat=2`, `-Wreturn-type`,
  `-Wunused-variable`, `-Wuninitialized` / clang `-Wsometimes-uninitialized`, `-Wfloat-conversion`,
  clang `-Wimplicit-float-conversion` (double -> float, and - through its sub-group
  `-Wimplicit-int-float-conversion` - an `int32` that becomes a `float`, e.g. `Frames / Fps`), clang
  `-Wshorten-64-to-32`, `-Wsign-conversion`.
  Policy: an explicit cast at every narrowing site (Unreal 5 math is double). **MSVC does not help here:**
  UnrealBuildTool compiles the module with `/wd4244 /wd4267` (PC round 10, `core9/REPORT.md`), so shell code
  written on the PC can build with 0 warnings there and still fail this gate on an implicit conversion (round 11's
  `SunturnSkelTest.cpp` did: `float(Dump.NumFrames) / Dump.Fps` is the fix).
- Deprecated engine API: facts members with `"deprecated": "<version>"` (the real engine has
  `UE_DEPRECATED(<version>, ...)`) are declared `[[deprecated]]`, and `-Werror=deprecated-declarations` makes any
  use an error, in templates too once they are instantiated. MSVC only warns (C4996), but Unreal removes deprecated
  API about two releases later, so the gate does not let it through. Deprecated members that are UNSURE (exact
  signature unknown) are not declared at all, which also fails any use.

## Modelling decisions (where the stubs are stricter than the engine)

When unsure what the real engine does, the stubs model the **stricter** case so the shell ends up including
and casting what it uses:

- `CoreMinimal.h` provides containers, strings, math and shared pointers only. It does **not** provide logging
  (`Logging/LogMacros.h`), `UObject` (`UObject/Object.h`), `TObjectPtr` (`UObject/ObjectPtr.h`),
  `Cast/NewObject/LoadObject/IsValid` (`UObject/UObjectGlobals.h`), paths, files, JSON or StringConv. In the real
  engine `Cast` lives in `Templates/Casts.h` and is very likely reachable through `GameFramework/Actor.h`; here it
  is only reachable through `UObject/UObjectGlobals.h` (the facts' include for it).
- An engine header includes only what it must: its base class header, headers of by-value members, and the
  headers of enums used in its signatures. Everything else is forward-declared. E.g. `SpotLightComponent.h`
  pulls in `PointLightComponent.h` (base class), but `PlayerController.h` does not provide `FKey`/`EKeys`
  (`InputCoreTypes.h`), and no component header provides another unrelated component.
- Only constructors listed in the facts exist. `FRotator`, `FQuat`, `FTransform`
  have **no default constructor** here (the engine has one; `FLinearColor()` exists since PC round 9 compiled
  `FLinearColor TintColor;`, `FVector()` since the v1.0 sprint compiled `FVector Axis;` - their components count as
  uninitialised); `FMatrix` / `FRotationMatrix` have no public constructor at all (only `MakeFromZX` makes one);
  `FString`, `FName` cannot be built from a narrow
  literal (the engine has an ANSI constructor); `FMath::Clamp/Min/Max` take one type `T` (UE5 also has mixed
  float/double overloads, and an `int64` `Clamp` with `int32` bounds: a compile through the stubs' `Clamp` proves
  nothing about another function's return type); `FMath::Sin/Cos/...` take `float` only; `FMath::Max3`, `RoundToInt`,
  `FInterpTo`, `FInterpConstantTo` and `IsNearlyEqual` take **exactly** `float` arguments and `FMath::Fmod` exactly two
  `float`s or exactly two `double`s, and the generated `FAnimExtractContext` constructor exactly a `double` time
  (`EXACT_MEMBERS` in `gen_stubs.py`) (no implicit conversion: the only forms a real build compiled). Use explicit casts.
- An enum whose fixed underlying type is not settled is declared without one (`ENUMS` shape `(..., None)`, today
  `EWindowMode`): only an enum with a fixed type can be list-initialised from an integer, so
  `EWindowMode::Type{S.WindowMode}` (an `int32`) fails here (self-test `window-mode-brace-from-int`).
- Default arguments that are not literals are replaced by `stub_def<T>()`, so the stubs do not have to
  declare constants such as `FLinearColor::Black` that the facts do not list.
- C++ access levels from the facts notes: `AActor::BeginPlay/EndPlay` protected, `FKey::KeyName` private,
  `UStaticMesh::StaticMaterials` private, `FTransform` components protected.
- UObject classes are non-copyable (UHT declares the copy/move constructors private); pointers to unrelated
  UObject classes do not convert; `Cast<To>(From*)` requires both to be complete UObject classes.
- `GENERATED_BODY()` works like UHT's: it pastes `CURRENT_FILE_ID` (defined by the header's `.generated.h`)
  with `__LINE__`; the generated per-line macro declares `Super`, `ThisClass`, `StaticClass()` and leaves the
  access level **private**.
- UNSURE facts are **not declared**. Shell code that depends on them fails, on purpose.
- Facts settled by the first real build (UE 5.8.4 / MSVC 14.44, 2026-11-27; `[real build 2026-11-27]` in the JSON,
  evidence in `docs/handoff/pc_runs/2026-11-27/REPORT.md`) are declared exactly as the real headers have them:
  `Fonts/CompositeFont.h` (SlateCore: `FCompositeFont`, `FStandaloneCompositeFont : FCompositeFont, FGCObject`,
  `EFontHinting`, `EFontLoadingPolicy` with only the enumerators the shell uses), the composite-font
  `FSlateFontInfo` constructor, `FFontOutlineSettings`, `FChar` (through `CoreMinimal.h`, as in the engine),
  `IFileManager::Copy` with `COPY_OK` / `FILEREAD_None` / `FILEWRITE_None`. The `requires` checks of the shell
  take the same "available" branch as on 5.8.4, so the branch the engine compiles is the one the mock compile checks.
- Round 3 of the PC run (`[real build 2026-11-27, round 3]`, REPORT.md R3.1-R3.8) added, exactly as quoted: the
  run-time font path (`UFont::GetMutableInternalCompositeFont()`, `EFontCacheType::Runtime` in `Engine/Font.h`, the
  `FCompositeFont` file constructor, `FSlateFontInfo(const UObject*, const float, const FName& = NAME_None,
  const FFontOutlineSettings& = FFontOutlineSettings())`), `RF_Transient` / `RF_NoFlags` (handwritten in
  `UObject/ObjectMacros.h`; `NewObject` takes exactly `(Outer, Name, Flags)`, flags cannot be OR-ed here), the
  `virtual` `CreateDynamicMaterialInstance(..., SourceMaterial = NULL, ...)`, `SetVectorParameterValue(FName,
  FLinearColor)` by value and `UMeshComponent::GetNumMaterials()`.
- Round 7 of the PC run (`[real build 2026-11-27, round 7]`, REPORT.md "# Round 7 - characters") added the skinned-mesh
  API the EXPERIMENT `SunturnSkelTest.cpp` uses, as quoted: `Components/SkinnedMeshComponent.h` (`EBoneSpaces` with only
  `WorldSpace` / `ComponentSpace` - the engine has `LocalSpace` commented out - and `USkinnedMeshComponent::
  SetSkinnedAssetAndUpdate / GetSkinnedAsset / GetBoneLocation`), `Components/PoseableMeshComponent.h`
  (`BoneSpaceTransforms`, `SetBoneTransformByName`, `RefreshBoneTransforms`, `MarkRefreshTransformDirty`),
  `Components/SkeletalMeshComponent.h` (`PlayAnimation`, `Play`), `Engine/SkinnedAsset.h` (`GetRefSkeleton`),
  `Engine/SkeletalMesh.h`, `ReferenceSkeleton.h`, `Animation/AnimationAsset.h`, `Animation/Skeleton.h`,
  `HAL/PlatformTime.h`, and `INDEX_NONE` (in `_stub/base.h`, through `CoreMinimal.h`). Members whose parameter list the
  report does not quote (`SetAnimationMode`, `SetAnimation`, the `SetBone*ByName` variants, the 5.1-deprecated
  `USkinnedMeshComponent::SetSkeletalMesh`) are UNSURE and **not declared**. `Animation/AnimationAsset.h` only
  forward-declares `USkeleton`, like the real header: the first real build of the round failed with C2027 "use of
  undefined type 'USkeleton'" without `Animation/Skeleton.h`. The asset and component headers do not provide each
  other or `FReferenceSkeleton` (stricter than the engine where the report is silent). `UStreamableRenderAsset` (base of
  `UStaticMesh` and `USkinnedAsset`, no member) is a guarded snippet shared by both headers. Self-test cases
  `skeleton-only-forward-declared`, `skeleton-include-lint`, `bone-space-localspace`, `deprecated-setskeletalmesh`.
- Rounds 9 and 11 of the PC run (`[real build 2026-11-27, round 9]` / `[... round 11]`, `docs/UE_API_FACTS.md` §2f;
  bug B-019) were written on the PC, so the shell used engine calls before the facts knew them, and the PC reports quote
  no declaration for most of them. Each such member is therefore declared in **the one call form the real build
  compiled** and nothing wider - one arity, no default argument, no second overload (facts: "VERIFIED call form", with
  the commit and the shell file and line in the note):
  `FMath::Max3(float, float, float)`, `FMath::Fmod(float, float)` (both through `stub_detail::exactly<float>`: another
  argument type, or a mix, does not compile); `FString::FindChar(TCHAR, int32&)`, `Mid(int32)`, `EndsWith(const
  FString&)`, `static Join(const TArray<FString>&, const TCHAR*)`, `Reset()`; `TArray::AddUnique(const ElementType&)`
  (KNOWN: its return type is from memory), `Init(const ElementType&, SizeType)` and the `std::initializer_list`
  constructor; `FLinearColor()` and `Equals(const FLinearColor&)`; `FQuat::GetNormalized()`, `RotateVector(FVector)`;
  `FTransform::operator*(const FTransform&)`, `GetScale3D()`, `GetRelativeTransform(const FTransform&)`;
  `FRotator::ToString()`; `USceneComponent::GetRelativeLocation()` (KNOWN: the declaring class is from memory).
  So `Mid(Start, Count)`, `EndsWith(Suffix, ESearchCase::...)`, `Equals(Colour, Tolerance)`, `GetNormalized(Tolerance)`,
  `Reset(Size)` or `Max3` of three doubles **fail here** although the engine very probably has them: nobody has seen
  them compile. Widen a stub only together with the fact and its evidence line (and update the self-test case that
  proves the narrow form). From the engine headers quoted by round 11: `USkinnedMeshComponent::ShowMaterialSection(int32,
  int32, bool, int32)` (`SkinnedMeshComponent.h:2181`) and `ShowAllMaterialSections(int32)` (`:2185`, return type ours).
- **`TArray` has bodies** (trivial ones; `handwritten/_stub/containers.h`), every other handwritten template is
  declarations only. Round 11 compiled `TArray<FShot> Shots;` with `FShot` in an unnamed namespace: the engine defines
  `TArray` in its header, so an element type of internal linkage works there, while a declaration-only member makes
  clang end the translation unit with "used but not defined in this translation unit, and cannot be defined in any
  other translation unit because its type does not have linkage" (it shows only once every other error in the file is
  gone). The bodies add no accepted form. `TMap` / `TSet` are still declarations only: with such a type they fail.
- The v1.0 sprint (`[real build 2026-12-01, v1.0 sprint]`, `docs/UE_API_FACTS.md` §2g; the owner's PC built the editor
  target and a Shipping package from exactly commit `a7e4c95`, 2026-12-01) was written on the PC like rounds 9 and 11,
  and the Linux gate was not run there: 44 compile runs and 5 lint errors were red afterwards. The same rule was applied
  (one call form, commit `a7e4c95` and the shell line in the note, `check_evidence.py` checks it): `FMath::RoundToInt(float)
  -> int32` (the return type from Epic's API reference, not from the build: see the second pass below), `FInterpTo` /
  `FInterpConstantTo` with four `float`s, `IsNearlyEqual(float, float)` (no tolerance),
  `Fmod(double, double)` beside the `float` form, `VInterpTo(FVector, FVector, float, float)`, `PI` (KNOWN: the float
  literal, from memory); `FVector()`, `IsNearlyZero()` (no tolerance), `CrossProduct`, `DotProduct`, `XAxisVector`,
  `double * FVector` (a `double` on the left only); `FQuat::FindBetweenNormals`, `ToAxisAndAngle(FVector&, float&)`,
  `FastLerp`, `Inverse`; `FTransform::SetLocation`, `NormalizeRotation`; `FMatrix::ToQuat` and
  `FRotationMatrix::MakeFromZX` (`Math/Matrix.h`, `Math/RotationMatrix.h`) and `FIntPoint` (`Math/IntPoint.h`), all
  three through `CoreMinimal.h`; `FString::operator[]` (the const form) and `Left(int32)`; `IFileManager::Move` with
  exactly four arguments; `EKeys::N`, `F6`, `B`, `V`; `UE_BUILD_SHIPPING` (`_stub/base.h`, 0 unless the command line
  defines it: the mock compile checks the non-shipping branch, only the real Shipping build compiles the other; no other
  configuration macro is defined); from the Python reference with a compiled call: `EWindowMode` (namespace enum with no
  fixed underlying type, in `GameFramework/GameUserSettings.h` here), `UGameUserSettings::GetDesktopResolution / GetFullscreenMode /
  GetScreenResolution / SetFullscreenMode / SetScreenResolution / ApplyResolutionSettings`,
  `USceneComponent::SetRelativeLocationAndRotation(FVector, const FQuat&)`, `UAnimationAsset::GetPlayLength()`; the
  animation path of `SunturnBody.cpp`: `Animation/AnimSequenceBase.h`, `Animation/AnimSequence.h`
  (`UAnimSequence::GetBoneTransform(FTransform&, FSkeletonPoseBoneIndex, const FAnimExtractContext&, bool) const`),
  `FAnimExtractContext(double, bool)`, the time exactly a `double`, and `bLooping` (in `Animation/AnimationAsset.h`, the
  header Epic's API reference gives),
  `BoneIndices.h` (`explicit FSkeletonPoseBoneIndex(int32)`; `AnimSequence.h` only forward-declares it),
  `USkinnedAsset::GetSkeleton() const` (`result_include` `Animation/Skeleton.h`; `SkinnedAsset.h` forward-declares
  `USkeleton`) and `USkeleton::GetReferenceSkeleton() const` (`Skeleton.h` forward-declares `FReferenceSkeleton`). Three
  shell lines broke the gate's own rules and were fixed in the shell (README point 6 below): non-ASCII bytes in comments
  (`SunturnProbe.h`, three lines: now `\u` escapes of the strings they quote; `SunturnProbeDemo.cpp`, fifteen lines:
  plain ASCII letters) and `TWeakObjectPtr` without its header in `SunturnBody.cpp` (the include was added). The C++
  API pages of Epic's documentation could not be read from this machine (a Cloudflare challenge answers every request
  for `dev.epicgames.com/documentation/.../API/...` and its JSON endpoint); the Python reference pages still can.
  `check_evidence.py` now reads a subscript (`operator[]`, called as `X[i]`) as the opening bracket on the cited line.
  Self-test: 18 new cases, see "The self-test". **Second pass, after a review (same day):** a web search index of the
  C++ pages could be read, and settles three things the first pass took from the build or from memory:
  `FGenericPlatformMath::RoundToInt` returns `int32` for a `float` and `int64` for a `double` (the build alone did not
  show the return type: the engine's `Clamp` also has an `int64` form with `int32` bounds, and `/wd4244` hides a
  narrowing store); `FAnimExtractContext` is in `Animation/AnimationAsset.h`, and a float-time constructor is KNOWN
  beside the double one (not declared: the stub's constructor now takes exactly a `double`, `EXACT_MEMBERS`); the 5.1
  page shows `EWindowMode`'s `enum Type` (ApplicationCore, `GenericPlatform/GenericWindow.h`) with no fixed underlying
  type (now modelled so: `ENUMS` shape `("namespace", None)`). The sprint's ini line
  (`DirectoriesToNeverCook` for `/Game/Sunturn/Gen/Meshes`) joined the facts' ini table (KNOWN), and every function and
  constructor of the sprint got its own self-test case (35 more cases, three of them for rounds 9 and 11).
- `TWeakObjectPtr` is still provided by `UObject/WeakObjectPtrTemplates.h` only. Round 11's `SunturnSkelTest.cpp` uses it
  without that include and builds on the PC (the engine reaches the template through other headers); here it fails, on
  purpose, like `Cast` without `UObject/UObjectGlobals.h`: the fix is the include, in the shell. (The v1.0 sprint's
  `SunturnBody.cpp` did the same; self-test case `weak-object-ptr-without-header`.)
- `FGCObject` (facts entry, KNOWN, **internal only**) lives in `UObject/GCObject.h` (CoreUObject) and is abstract
  with its two pure virtuals (`AddReferencedObjects(FReferenceCollector&)`, `GetReferencerName() const`), as in
  UE 5.x; `FStandaloneCompositeFont` overrides both. Deriving from it without them fails to compile.
- `MakeShared<T>(Args...)` is not a catch-all: like the engine's it is unconstrained, and its body performs
  `new T(std::forward<Args>(Args)...)`, so wrong arguments are a hard error (with the usual conversion warnings).
  `NewObject<T>` likewise has exactly the three recorded parameters. Self-test cases `newobject-wrong-arguments`,
  `newobject-too-many-arguments` and `font-object-constructor-wrong-type` prove that a wrong argument list to the
  calls the shell makes is caught (the shell no longer calls `MakeShared` since Round 3).
  `TSharedPtr<T>` converts from `TSharedRef<U>` only when `U*` converts to `T*`. `ESPMode` is not modelled.
- `FPaths::Combine` accepts one or more arguments that an `FString` can be built from (the engine's is a
  variadic template). Range-for over an `FString` yields `TCHAR`; the iterators are opaque (`*`, `++`, `!=` only),
  because the engine's are TArray iterator types, not pointers.
- Extra base classes that the facts' single `base` field cannot express are listed in `EXTRA_BASES` in
  `gen_stubs.py`.

- Feel lab phase 0 (2026-11-27, `docs/UE_API_FACTS.md` §2e): `EDynamicForceFeedbackAction` (VERIFIED from the Python
  page, modelled as `namespace ... { enum Type : int32 }`) and the reflected latent `PlayDynamicForceFeedback` overload
  (with a helper `FLatentActionInfo` that has only a default constructor) are declared in every run, so the shell's
  requires-check must select the native overload by its `uint64` handle argument; `typedef uint64
  FDynamicForceFeedbackHandle` exists only with candidate (a). `uht_lint.py` `REACHED_THROUGH` reports the
  ApplicationCore headers of candidate (b) as a WARN (module not in Build.cs, header-only use, believed public
  dependency of Engine / SlateCore - unverified) instead of an error. Self-test cases `rumble-candidate-a-selected`,
  `rumble-candidate-b-selected`, `rumble-neither-falls-back` (a `static_assert` on `SunturnRumble::CompiledRumblePath`
  that must fail in exactly the matching run's log: the self-test's optional 7th field is a log glob),
  `rumble-candidate-a-wrong-arguments`, `rumble-candidate-b-wrong-field`.

## What it can catch

- A member, function, class or enumerator that is not VERIFIED/KNOWN in the facts.
- Wrong argument count or types, const-correctness, double/float and 64/32-bit narrowing, sign changes,
  `FLinearColor` passed where `FColor` is required (no implicit conversion), `FVector2D` vs other types.
- Missing engine includes (within the stricter model above) and headers that are not self-contained.
- Narrow/wide text mix-ups, format-string mismatches, missing format arguments.
- Shadowing (g++ catches locals/parameters shadowing inherited members that the stubs declare; the lint
  catches names reflected anywhere in the engine base classes, even those the stubs do not declare).
- UHT-level mistakes: missing / misplaced `.generated.h`, missing `GENERATED_BODY`, wrong prefixes, UObject
  pointer members without `UPROPERTY`, `UPROPERTY` on std or unsupported types, nested containers,
  brace-initialised arrays in a UCLASS body.
- Build/config: module dependencies vs. includes, `.uproject` validity, ini keys not in the facts, non-ASCII bytes.
  Ini keys marked `"engine_serialised"` in the facts (written by the editor itself, e.g. the
  `[/Script/Engine.InputSettings]` section of `DefaultInput.ini`) are accepted with any value; other keys whose
  value differs from the table are a WARN.
- Dereferencing the result of an engine getter whose header only forward-declares the returned type without
  including that type's header (lint `result-include`, driven by facts members with `"result_include"`; today
  `UAnimationAsset::GetSkeleton()` -> `Animation/Skeleton.h`). The stub headers forward-declare the same way, so the
  compile fails too ("incomplete type").
- Use of deprecated engine API recorded in the facts (self-test case `deprecated-engine-api`: the deprecated
  `FSlateFontInfo(path, size)` constructor).
- A build-evidence line in the facts that is not true (lint `facts-evidence`, `check_evidence.py`): a note that says
  "compiled ... in PC round N, commit `<hash>`, `Shell/<file>:<line>`" is checked against that commit; a slipped line
  number or a call that is not there is an ERROR. (The check found one in the very catch-up that introduced it: a
  line number taken from the current file instead of the cited commit.) It does not prove that the build happened;
  that remains the PC report's word.

## What it cannot catch (be realistic)

- **Anything MSVC-specific or UBT-specific**: MSVC's own diagnostics, two-phase lookup differences, warnings
  that UBT turns into errors but g++/clang do not have, the real unity/PCH settings, linking (no symbol is ever
  defined), the real UHT parser (the lint is a regex approximation).
- **Whether the facts are right.** The stubs are only as true as `docs/ue_api_facts.json`. A KNOWN signature
  that is wrong in the facts is wrong here too, and the mock compile will happily pass code that fails in Unreal.
- **Real engine headers**: macros, templates, include-order rules, engine-version differences 5.3-5.8.
  Deprecations are caught only where the facts record them (`"deprecated"`); default argument values are not
  checked at all. One real build (UE 5.8.4, 2026-11-27) is the only engine evidence so far.
- **Runtime behaviour**: GC, component registration order, rendering, input, file paths, packaging.
- **Uninitialised-variable flow analysis in g++** (`-Wmaybe-uninitialized` needs optimisation; with
  `-fsyntax-only` only clang's analysis runs).
- **The portable core** (`Core/`): its `.cpp` files are not compiled here (they have their own harness in `native/`).
  Only `Core/st_json.h`, which the shell includes, is parsed as part of the shell files; `selftest.sh` copies
  `Core/` next to the mutated shell copies for that reason.
- The lint's local/parameter extraction for the name-collision check is heuristic (regex); it can miss a
  declaration written in an unusual style.

## The self-test

`native/mock_compile.sh --selftest` (`selftest.sh`) first runs the mock compile once over the **unmodified** sources
(the baseline), then injects one error per case into a copy and runs the mock compile on the mutated file. A case is
**CAUGHT** only when (1) the run fails, (2) the expected diagnostic is in its logs or lint output, and (3) that
diagnostic is **not** in the baseline. (3) matters when a target does not pass unmodified: a red file exits non-zero
whatever is injected, so only the new text is a proof; such cases are marked `CAUGHT*` and the file is named under the
table. A case whose expected text is already in the baseline is `VACUOUS` and counts as not caught. The last case
mutates the facts instead of the shell (a build-evidence line number moved by one, `facts-evidence-slipped-line`); it
needs git history and is skipped, not counted, in an extract without it (`tools/ci/gate.sh --head`).

The v1.0 sprint added 18 cases (2026-12-01): `roundtoint-double-not-in-facts`, `finterpto-double-speed-not-in-facts`,
`isnearlyequal-tolerance-not-in-facts`, `fmod-double-and-float`, `vinterpto-double-delta`,
`isnearlyzero-tolerance-not-in-facts`, `int-times-vector-not-in-facts`, `toaxisandangle-double-not-in-facts`,
`rotation-matrix-not-constructible`, `bone-index-from-int`, `animextract-time-only-not-in-facts`,
`animsequence-without-header`, `weak-object-ptr-without-header`, `window-mode-from-int`, `intpoint-equality-not-in-facts`,
`move-three-arguments-not-in-facts`, `fstring-subscript-write-not-in-facts`, `ue-build-test-not-in-facts`.
Its second pass (after a review, the same day) added 35: one for every function and constructor of the sprint that had
none, one for each left-out form a compile can tell apart, and three for rounds 9 and 11 whose left-out forms had none -
`finterpconstantto-double-not-in-facts`, `vector-two-components`, `crossproduct-operator-not-in-facts`,
`dotproduct-operator-not-in-facts`, `findbetweennormals-one-normal`, `fastlerp-without-alpha`, `quat-inverse-is-a-quat`,
`transform-setlocation-not-a-vector`, `normalizerotation-argument`, `intpoint-default-not-in-facts`,
`matrix-rotator-not-in-facts`, `makefromzx-one-axis`, `left-text-instead-of-count`, `desktop-resolution-is-a-point`,
`fullscreen-mode-is-an-enum`, `screen-resolution-is-a-point`, `set-screen-resolution-two-ints`,
`apply-resolution-without-argument`, `relative-location-rotation-sweep-not-in-facts`, `getskeleton-result-is-const`,
`getskeleton-non-const-not-in-facts`, `reference-skeleton-is-const`, `play-length-takes-no-argument`,
`anim-extract-float-time-not-in-facts`, `window-mode-brace-from-int`, `ekeys-key-not-in-facts`,
`getbonetransform-time-not-in-facts`, `xaxisvector-is-const`, `bone-indices-without-header`,
`isnearlyequal-double-not-in-facts`, `relative-location-rotator-not-in-facts`,
`animextract-looping-argument-not-in-facts`; rounds 9 and 11: `join-other-range-not-in-facts`,
`transform-times-quat-not-in-facts`, `transform-times-scalar-not-in-facts`.

Every stub family has at least one case that proves a wrong use fails, and every function and constructor that rounds 9
and 11 and the v1.0 sprint declared for a shell call has its own (a data member, enumerator, key or macro is covered by
its family's case). A member declared in one call form only (see "Rounds 9 and 11" above) also has a case named
`...-not-in-facts` for each form its facts note leaves out that a compile can tell apart from the declared one (a default
argument such as a tolerance or a sweep flag, another argument type, an operator spelling, another overload or
constructor): it proves that form does **not** compile. A left-out form that no compile can tell apart has no such case
(an rvalue overload beside a `const&` one; an assignment from a braced list, which the declared `initializer_list`
constructor already makes compile); the member's wrong-use case is then its only tripwire. Such a case is the tripwire
for a stub that was widened without evidence: change it only together with the fact.

## How to add a newly verified API

1. Verify it. Best evidence: a real engine build or the real header (a helper session on the owner's PC; quote
   the engine file and line and write "compiled with UE <version> / MSVC <version> on <date>" in the note). Else
   fetch the class page once
   (`https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/<Name>`, cache under `/tmp`)
   and find the reflected name. Non-reflected C++ can only be KNOWN, and only with a concrete reason.
2. Add it to **both** `docs/ue_api_facts.json` (atomic write: temp file, `json.loads` check, rename; keep
   `indent=1, ensure_ascii=False` and the file's mode: `mkstemp` makes 0600) and `docs/UE_API_FACTS.md`, with the right
   label and a note saying where the evidence is. Then run `/opt/sunturn/venv/bin/python pipeline/tests/test_setup.py`
   (must stay green).
   When the evidence is "the PC build compiled this call" and no engine declaration is quoted: record **the call form
   that compiled and nothing wider**, and write the evidence in the checked grammar - `compiled by MSVC against UE
   5.8.4 in PC round N, commit <hash>, Shell/<File>.cpp:<line>` (more lines: ` and :<line>`; the line number is the one
   **in that commit**, `git show <hash>:Sunturn/Source/Sunturn/Shell/<File>.cpp`, not the one in today's file) - then
   say what is not verified. `python3 native/ue_stubs/check_evidence.py` must report 0 false.
3. If it is a member of a class that `gen_stubs.py` already maps to a header, nothing else is needed: the next
   `mock_compile.sh` run regenerates the stubs. A new class needs an entry in `HEADERS` (include path, the
   headers it really needs, forward declarations); a new enum needs its C++ shape in `ENUMS` (underlying type `None`
   while the engine's fixed type is not settled); a template member needs `TEMPLATE_MEMBERS`; a generated member that a
   build compiled in one argument type, where another type would convert silently, needs `EXACT_MEMBERS`
   (`stub_detail::exactly`, like `FMath`'s call forms); a core template or macro goes into `handwritten/` (keep it
   minimal).
4. Never add something to the stubs only to make the compile pass. If it cannot be verified, it stays out and
   the shell must not use it (or must use it behind a documented, compiling fallback).
5. Add a self-test case that proves a wrong use of the new member still fails - one for each new function or
   constructor, not one per family (a new data member, enumerator, key or macro needs at least its family's case) -
   and, for a member declared in one call form only, a `...-not-in-facts` case for each form you left out that a compile
   can tell apart (see "The self-test"). `native/mock_compile.sh --selftest` must catch every case.
6. A red gate after a PC round is not always a stale stub. If the PC-written code breaks one of the gate's own
   rules (an include the file does not write itself, an implicit narrowing conversion, non-ASCII bytes), the stubs
   stay as they are and the shell line is fixed: report it, do not model around it.
