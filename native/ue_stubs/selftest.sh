#!/usr/bin/env bash
# native/ue_stubs/selftest.sh - mutation self-test of the mock compile (run: native/mock_compile.sh --selftest).
#
# Each case copies the shell sources to /tmp/sunturn-stubs/selftest.<pid>/<case>/, injects ONE deliberate
# error into a shell file, runs native/mock_compile.sh on the copy, and requires (1) a non-zero exit,
# (2) the expected diagnostic in the compiler logs or the lint output, and (3) that the same diagnostic
# is ABSENT from the baseline: one run over the unmodified sources, made first. (3) is what makes a case
# a proof when its target does not pass unmodified (a red file exits non-zero whatever is injected):
# the expected text must be new. A case whose text is already in the baseline is VACUOUS and counts as
# not caught; a case on a target that fails unmodified is marked CAUGHT* and listed below the table.
# The real tree is never modified. Exit status 0 only if every case is caught.
set -u

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
SRC="$REPO/Sunturn/Source/Sunturn"
# A folder of its own per run. With one shared folder, two working copies that ran this at the same time wiped
# each other's cases and a third of them came back "mutation anchor not found" (two gates, 2026-11-29).
WORK="${SUNTURN_SELFTEST_WORK:-/tmp/sunturn-stubs/selftest.$$}"
PY="${PYTHON:-python3}"
find /tmp/sunturn-stubs -maxdepth 1 -name 'selftest.*' -mmin +120 -exec rm -rf {} + 2>/dev/null
rm -rf "$WORK"
mkdir -p "$WORK"

# case | file | old text (first occurrence is replaced) | new text | lint? | expected regex [| log glob]
# (fields separated by ' ||| '; \n in old/new means a newline). The optional log glob limits where the
# expected text is searched (e.g. '*.clang++.cand_a.log': only the candidate-(a) run may report it).
#
# The rumble cases (B-025, 2026-11-28). Both force-feedback paths are VERIFIED on 5.8.4, so every run declares
# both, and the fallback run (-DSTUB_FALLBACK_BRANCHES) hides both (gen_stubs.py REQUIRES_GUARDED):
#   rumble-neither-falls-back: in the fallback run, with neither entry point declared, SelectPath returns
#     EPath::None, i.e. the silent fallback is what compiles there (TECH_SPEC 9.6).
#   rumble-candidate-b-selected: "b alone" cannot be built from the stubs' modes any more (no mode hides (a)
#     but keeps (b), and a new mode would be a new mechanism), so it is re-modelled inside the case: SelectPath
#     is asked about a controller type that has no native PlayDynamicForceFeedback, with the real (b) types,
#     and must return EPath::InputInterface (normal clang run, where (b) is declared).
# The v1.0 sprint cases (safety net repair, 2026-12-01: the sprint's shell code was written and built on the PC first, so
# its engine API entered the facts afterwards as VERIFIED call forms of commit a7e4c95). One or more per new family: a wrong
# use fails (fmod-double-and-float, vinterpto-double-delta, toaxisandangle-double-not-in-facts, bone-index-from-int,
# window-mode-from-int, rotation-matrix-not-constructible, ...) and the form the facts left out does not compile
# (...-not-in-facts: RoundToInt(double), FInterpTo with a double, IsNearlyEqual / IsNearlyZero with a tolerance,
# int * FVector, FAnimExtractContext(Time), FIntPoint ==, Move with three arguments, a write through FString's
# subscript, an #if on UE_BUILD_TEST). animsequence-without-header and weak-object-ptr-without-header keep the include
# rules (the second is the shell finding of SunturnBody.cpp: the stubs stay strict, the include was added).
# Its second pass (after a review, same day) gave every new function and constructor its own case (README rule 5), the
# 35 cases from finterpconstantto-double-not-in-facts to transform-times-scalar-not-in-facts: each form the engine has and
# the facts left out that a compile can tell apart does not compile (FInterpConstantTo or IsNearlyEqual with doubles,
# A ^ B and A | B, the default FIntPoint, FMatrix::Rotator, the sweep argument and the FRotator overload of
# SetRelativeLocationAndRotation, the non-const GetSkeleton, a float time and the four-argument form of
# FAnimExtractContext, the time form of GetBoneTransform, EWindowMode::Type{int}, a key outside the facts; and three of
# rounds 9 and 11 that had none: Join over another range, FTransform * FQuat, FTransform * a scalar), and a wrong use of
# every other member fails (an argument too many or too few, a result of the wrong type or constness, a header left out).
# The integration's shell (engineer C, 2026-12-01): two lint cases for the rework's rulings 32 and 36 (retired-sound-wired:
# a retired sound wired again; player-glyph-outside-the-rule: a glyph outside the owner's rule in the player's text).
# The repair after the integration's review (2026-12-02): comma-list (finding 1: -SunturnReplayStills and
# -SunturnMacroHandPose are comma lists; FParse::Value without its fourth argument false ends the value at the first comma)
# and progress-order (finding 3: the director tells the probe a replay was asked for before the first load, and the lab's
# load reads the gear before it can remember the chapter played; moved after the load, or dropped, each is caught).
CASES=$(cat <<'EOF'
retired-sound-wired ||| SunturnProbeCombat.cpp ||| 			Cue(TEXT("sfx_cmn_shell_hide"), 0.70f, 1.0f); ||| 			Cue(TEXT("sfx_cmn_hop"), 0.70f, 1.0f); ||| 1 ||| \[retired-sound\].*sfx_cmn_hop
player-glyph-outside-the-rule ||| SunturnProbeCombat.cpp ||| TEXT("Ring the Memory Bell") ||| TEXT("Ring the Memory Bell \u00D7 2") ||| 1 ||| \[glyph\].*U\+00D7
replay-stills-list-stops-at-comma ||| SunturnDirector.cpp ||| TEXT("SunturnReplayStills="), StillsText, false) ||| TEXT("SunturnReplayStills="), StillsText) ||| 1 ||| \[comma-list\].*SunturnReplayStills
macro-pose-list-stops-at-comma ||| SunturnDirector.cpp ||| TEXT("SunturnMacroHandPose="), MacroPoseText, false) ||| TEXT("SunturnMacroHandPose="), MacroPoseText) ||| 1 ||| \[comma-list\].*SunturnMacroHandPose
replay-told-after-the-first-load ||| SunturnDirector.cpp ||| 	Probe.SetReplayRequested(bReplayNameOk);\n	if (bDataDirFound)\n	{\n		AssetLibrary->LoadManifest(DataDir);\n		Probe.Load(DataDir, ProbeFile, Diagnostics); ||| 	if (bDataDirFound)\n	{\n		AssetLibrary->LoadManifest(DataDir);\n		Probe.Load(DataDir, ProbeFile, Diagnostics);\n		Probe.SetReplayRequested(bReplayNameOk); ||| 1 ||| \[progress-order\].*calls Probe\.Load\(\.\.\.\) before Probe\.SetReplayRequested
gear-not-read-before-the-first-write ||| SunturnProbeDemo.cpp ||| 	LoadFeelGearOnce(Diag);\n ||| \n ||| 1 ||| \[progress-order\].*never calls LoadFeelGearOnce
api-not-in-facts ||| SunturnSkyRig.cpp ||| 		SunLight->SetIntensity(10.0f); ||| 		SunLight->SetIntensity(10.0f);\n		SunLight->SetLightFunctionMaterial(nullptr); ||| 0 ||| no member named 'SetLightFunctionMaterial'
wrong-arg-count ||| SunturnSkyRig.cpp ||| SunLight->SetAtmosphereSunLightIndex(0); ||| SunLight->SetAtmosphereSunLightIndex(0, true); ||| 0 ||| (too many arguments|no matching member function|no matching function)
missing-include ||| SunturnSkyRig.cpp ||| #include "Components/ExponentialHeightFogComponent.h" ||| // (include removed by self-test) ||| 0 ||| (incomplete type|member access into incomplete|invalid use of incomplete)
shadow-inherited-member ||| SunturnDirector.cpp ||| void ASunturnDirector::Tick(float DeltaSeconds)\n{ ||| void ASunturnDirector::Tick(float DeltaSeconds)\n{\n	const int32 PrimaryActorTick = 0;\n	(void)PrimaryActorTick; ||| 0 ||| shadows a member
fstring-without-star ||| SunturnScenery.cpp ||| (expected #RRGGBB)"), *TintHex) ||| (expected #RRGGBB)"), TintHex) ||| 0 ||| (FString needs \*Str|non-trivial type|format '%s' expects)
int64-with-percent-d ||| SunturnScenery.cpp ||| (expected #RRGGBB)"), *TintHex) ||| (expected #RRGGBB) %d"), *TintHex, int64(1)) ||| 0 ||| (format specifies type 'int'|format '%d' expects)
missing-printf-argument ||| SunturnScenery.cpp ||| (expected #RRGGBB)"), *TintHex) ||| (expected #RRGGBB) %s"), *TintHex) ||| 0 ||| (more '%' conversions than data arguments|too few arguments for format)
double-to-float ||| SunturnCameraRig.cpp ||| void USunturnCameraRig::Apply(const FSunturnCameraState& State, APlayerController* PlayerController)\n{ ||| void USunturnCameraRig::Apply(const FSunturnCameraState& State, APlayerController* PlayerController)\n{\n	const float SelfTestNarrow = FVector::ZeroVector.X;\n	(void)SelfTestNarrow; ||| 0 ||| (loses floating-point precision|conversion from 'double' to 'float')
narrow-literal-for-tchar ||| SunturnScenery.cpp ||| TEXT("bad tint colour '%s' (expected #RRGGBB)") ||| "bad tint colour '%s' (expected #RRGGBB)" ||| 0 ||| (no matching|cannot convert|invalid conversion|no viable)
uobject-pointer-without-uproperty ||| SunturnSkyRig.h ||| 	UPROPERTY()\n	TObjectPtr<UPostProcessComponent> Post; ||| 	TObjectPtr<UPostProcessComponent> Post; ||| 1 ||| \[gc-safety\].*without UPROPERTY
uproperty-after-plain-state ||| SunturnDirector.h ||| 	// ---- plain C++ state ----\n ||| 	// ---- plain C++ state ----\n	FSunturnDiagnostics SelfTestPlainState;\n	UPROPERTY()\n	TObjectPtr<USunturnAudio> SelfTestLateProperty;\n ||| 1 ||| \[uht-offset\].*UPROPERTY
private-member-access ||| SunturnCameraRig.cpp ||| void USunturnCameraRig::Apply(const FSunturnCameraState& State, APlayerController* PlayerController)\n{ ||| void USunturnCameraRig::Apply(const FSunturnCameraState& State, APlayerController* PlayerController)\n{\n	const FQuat SelfTestRot = FTransform::Identity.Rotation;\n	(void)SelfTestRot; ||| 0 ||| (is a protected member|is protected within)
missing-generated-body ||| SunturnCameraRig.h ||| 	GENERATED_BODY()\n ||| \n ||| 1 ||| (\[generated-body\]|Super)
local-named-like-engine-member ||| SunturnDirector.cpp ||| void ASunturnDirector::Tick(float DeltaSeconds)\n{ ||| void ASunturnDirector::Tick(float DeltaSeconds)\n{\n	const bool bHidden = false;\n	(void)bHidden; ||| 1 ||| \[name-collision\].*bHidden
deprecated-engine-api ||| SunturnHUD.cpp ||| SlateFonts.Add(Key, FSlateFontInfo(Font, float(Points))); ||| SlateFonts.Add(Key, FSlateFontInfo(FontPaths[FontIndex], float(Points))); ||| 0 ||| (is deprecated|deprecated-declarations)
newobject-wrong-arguments ||| SunturnHUD.cpp ||| NewObject<UFont>(Outer, NAME_None, RF_Transient) ||| NewObject<UFont>(Outer, RF_Transient, NAME_None) ||| 0 ||| (no matching function for call to 'NewObject'|no matching function for call to .NewObject<UFont>)
newobject-too-many-arguments ||| SunturnHUD.cpp ||| NewObject<UFont>(Outer, NAME_None, RF_Transient) ||| NewObject<UFont>(Outer, NAME_None, RF_Transient, nullptr) ||| 0 ||| (no matching function for call to 'NewObject'|no matching function for call to .NewObject<UFont>)
font-object-constructor-wrong-type ||| SunturnHUD.cpp ||| SlateFonts.Add(Key, FSlateFontInfo(Font, float(Points))); ||| SlateFonts.Add(Key, FSlateFontInfo(FileFonts, float(Points))); ||| 0 ||| (no matching constructor for initialization of 'FSlateFontInfo'|no matching function for call to .FSlateFontInfo::FSlateFontInfo)
skeleton-only-forward-declared ||| SunturnSkelTest.cpp ||| #include "Animation/Skeleton.h" ||| // (include removed by self-test) ||| 0 ||| (incomplete type|member access into incomplete|invalid use of incomplete)
skeleton-include-lint ||| SunturnSkelTest.cpp ||| #include "Animation/Skeleton.h" ||| // (include removed by self-test) ||| 1 ||| \[result-include\].*GetSkeleton
bone-space-localspace ||| SunturnSkelTest.cpp ||| 		Pose->MarkRefreshTransformDirty(); ||| 		Pose->SetBoneTransformByName(FName(TEXT("hand_l")), RefPose[0], EBoneSpaces::LocalSpace);\n		Pose->MarkRefreshTransformDirty(); ||| 0 ||| (no member named 'LocalSpace'|'LocalSpace' is not a member)
deprecated-setskeletalmesh ||| SunturnSkelTest.cpp ||| Component->SetSkinnedAssetAndUpdate(Mesh, true); ||| Component->SetSkeletalMesh(Mesh, true); ||| 0 ||| (no member named 'SetSkeletalMesh'|has no member named 'SetSkeletalMesh')
rumble-candidate-a-selected ||| SunturnPlayerController.cpp ||| 	constexpr EPath CompiledRumblePath = SelectPath<APlayerController, FInputApp, FInputValues>(); ||| 	constexpr EPath CompiledRumblePath = SelectPath<APlayerController, FInputApp, FInputValues>();\n	static_assert(CompiledRumblePath != EPath::DynamicForceFeedback, "selftest: candidate a selected"); ||| 0 ||| selftest: candidate a selected ||| *.clang++.cand_a.log
rumble-candidate-b-selected ||| SunturnPlayerController.cpp ||| 	constexpr EPath CompiledRumblePath = SelectPath<APlayerController, FInputApp, FInputValues>(); ||| 	constexpr EPath CompiledRumblePath = SelectPath<APlayerController, FInputApp, FInputValues>();\n	struct FSelftestNoNativeOverload {};\n	static_assert(SelectPath<FSelftestNoNativeOverload, FInputApp, FInputValues>() != EPath::InputInterface, "selftest: candidate b selected"); ||| 0 ||| selftest: candidate b selected ||| *.clang++.wide.log
rumble-both-prefers-a ||| SunturnPlayerController.cpp ||| 	constexpr EPath CompiledRumblePath = SelectPath<APlayerController, FInputApp, FInputValues>(); ||| 	constexpr EPath CompiledRumblePath = SelectPath<APlayerController, FInputApp, FInputValues>();\n#if defined(STUB_CANDIDATE_FORCE_FEEDBACK_A) && defined(STUB_CANDIDATE_FORCE_FEEDBACK_B)\n	static_assert(CompiledRumblePath != EPath::DynamicForceFeedback, "selftest: both declared, a preferred");\n#endif ||| 0 ||| selftest: both declared, a preferred ||| *.clang++.cand_ab.log
rumble-neither-falls-back ||| SunturnPlayerController.cpp ||| 	constexpr EPath CompiledRumblePath = SelectPath<APlayerController, FInputApp, FInputValues>(); ||| 	constexpr EPath CompiledRumblePath = SelectPath<APlayerController, FInputApp, FInputValues>();\n	static_assert(CompiledRumblePath != EPath::None, "selftest: fallback selected"); ||| 0 ||| selftest: fallback selected ||| *.clang++.fallback.log
rumble-candidate-a-wrong-arguments ||| SunturnPlayerController.cpp ||| 					static_cast<void>(Controller.PlayDynamicForceFeedback(0.0f, 0.0f, bLargeMotors, bSmallMotors, bLargeMotors, ||| 					static_cast<void>(Controller.PlayDynamicForceFeedback(0.0f, bLargeMotors, bSmallMotors, bLargeMotors, ||| 0 ||| (no matching member function for call to 'PlayDynamicForceFeedback'|too few arguments) ||| *.clang++.cand_a.log
rumble-candidate-b-wrong-field ||| SunturnPlayerController.cpp ||| 			Values.RightSmall = High;\n			Input-> ||| 			Values.RightSmal = High;\n			Input-> ||| 0 ||| no member named 'RightSmal' ||| *.clang++.cand_b.log
max3-two-arguments ||| SunturnProbeKf1.cpp ||| FMath::Max3(C.R, C.G, C.B) ||| FMath::Max3(C.R, C.G) ||| 0 ||| no matching function for call to .*Max3
max3-doubles-not-in-facts ||| SunturnProbeKf1.cpp ||| const float M = FMath::Max3(C.R, C.G, C.B); ||| const float M = float(FMath::Max3(double(C.R), double(C.G), double(C.B))); ||| 0 ||| no matching function for call to .*Max3
fmod-float-and-int ||| SunturnCameraRig.cpp ||| void USunturnCameraRig::Apply(const FSunturnCameraState& State, APlayerController* PlayerController)\n{ ||| void USunturnCameraRig::Apply(const FSunturnCameraState& State, APlayerController* PlayerController)\n{\n	const float SelfTestWrap = FMath::Fmod(State.FovVDeg, 2);\n	(void)SelfTestWrap; ||| 0 ||| no matching function for call to .*Fmod
findchar-without-out-index ||| SunturnProbeKf1.cpp ||| Id.FindChar(TEXT('_'), Underscore) ||| Id.FindChar(TEXT('_')) ||| 0 ||| (too few arguments to function call|no matching function for call to .*FindChar)
mid-text-instead-of-index ||| SunturnProbeKf1.cpp ||| Id.Mid(Underscore + 1) ||| Id.Mid(TEXT("_")) ||| 0 ||| (cannot initialize a parameter of type .int32|invalid conversion from .* to .int32)
mid-count-not-in-facts ||| SunturnProbeKf1.cpp ||| Id.Mid(Underscore + 1) ||| Id.Mid(Underscore + 1, 3) ||| 0 ||| (too many arguments to function call|no matching function for call to .*Mid)
endswith-search-case-not-in-facts ||| SunturnProbeKf1.cpp ||| R.EndsWith(TEXT("_") + Key) ||| R.EndsWith(TEXT("_") + Key, ESearchCase::CaseSensitive) ||| 0 ||| (too many arguments to function call|no matching function for call to .*EndsWith)
join-not-a-string-array ||| SunturnScenery.cpp ||| FString::Join(Info.SlotNames, TEXT(", ")) ||| FString::Join(Info.SlotNames.Num(), TEXT(", ")) ||| 0 ||| (could not bind to an rvalue of type .int32|cannot convert .int32.* to .const TArray<FString>)
fstring-reset-size-not-in-facts ||| SunturnCameraRig.cpp ||| void USunturnCameraRig::Apply(const FSunturnCameraState& State, APlayerController* PlayerController)\n{ ||| void USunturnCameraRig::Apply(const FSunturnCameraState& State, APlayerController* PlayerController)\n{\n	FString SelfTestText;\n	SelfTestText.Reset(16); ||| 0 ||| (too many arguments to function call|no matching function for call to .*FString::Reset)
addunique-wrong-element-type ||| SunturnProbeKf1.cpp ||| Ids.AddUnique(P.AssetId); ||| Ids.AddUnique(7); ||| 0 ||| (could not bind to an rvalue of type .int|invalid user-defined conversion from .int)
tarray-init-without-count ||| SunturnCameraRig.cpp ||| void USunturnCameraRig::Apply(const FSunturnCameraState& State, APlayerController* PlayerController)\n{ ||| void USunturnCameraRig::Apply(const FSunturnCameraState& State, APlayerController* PlayerController)\n{\n	TArray<int32> SelfTestMap;\n	SelfTestMap.Init(INDEX_NONE); ||| 0 ||| (too few arguments to function call|no matching function for call to .*Init)
tarray-braced-list-wrong-element ||| SunturnDirector.cpp ||| RequestReplayCapture(TArray<FString>{ CaptureName }); ||| RequestReplayCapture(TArray<FString>{ bSkelFinished }); ||| 0 ||| (no matching constructor for initialization of .TArray<FString>|no matching function for call to .TArray<FString>::TArray)
linearcolor-equals-not-a-colour ||| SunturnSkyRig.cpp ||| Factor.Equals(AppliedSkyLuminanceFactor) ||| Factor.Equals(1.0f) ||| 0 ||| (could not bind to an rvalue of type .float|cannot convert .float. to .const FLinearColor)
linearcolor-equals-tolerance-not-in-facts ||| SunturnSkyRig.cpp ||| Factor.Equals(AppliedSkyLuminanceFactor) ||| Factor.Equals(AppliedSkyLuminanceFactor, 0.01f) ||| 0 ||| (too many arguments to function call|no matching function for call to .*FLinearColor::Equals)
linearcolor-two-floats ||| SunturnProbeKf1.cpp ||| FLinearColor TintColor; ||| FLinearColor TintColor(0.5f, 0.5f); ||| 0 ||| (no matching constructor for initialization of .FLinearColor|no matching function for call to .FLinearColor::FLinearColor)
quat-rotatevector-not-a-vector ||| SunturnCameraRig.cpp ||| void USunturnCameraRig::Apply(const FSunturnCameraState& State, APlayerController* PlayerController)\n{ ||| void USunturnCameraRig::Apply(const FSunturnCameraState& State, APlayerController* PlayerController)\n{\n	const FVector SelfTestTurned = FQuat::Identity.RotateVector(FQuat::Identity);\n	(void)SelfTestTurned; ||| 0 ||| (no viable conversion from .const FQuat. to .FVector|cannot convert .const FQuat. to .FVector)
quat-getnormalized-tolerance-not-in-facts ||| SunturnCameraRig.cpp ||| void USunturnCameraRig::Apply(const FSunturnCameraState& State, APlayerController* PlayerController)\n{ ||| void USunturnCameraRig::Apply(const FSunturnCameraState& State, APlayerController* PlayerController)\n{\n	const FQuat SelfTestUnit = FQuat::Identity.GetNormalized(0.001);\n	(void)SelfTestUnit; ||| 0 ||| (too many arguments to function call|no matching function for call to .*GetNormalized)
transform-relative-without-parent ||| SunturnCameraRig.cpp ||| void USunturnCameraRig::Apply(const FSunturnCameraState& State, APlayerController* PlayerController)\n{ ||| void USunturnCameraRig::Apply(const FSunturnCameraState& State, APlayerController* PlayerController)\n{\n	const FTransform SelfTestLocal = FTransform::Identity.GetRelativeTransform();\n	(void)SelfTestLocal; ||| 0 ||| (too few arguments to function call|no matching function for call to .*GetRelativeTransform)
transform-times-rotator ||| SunturnCameraRig.cpp ||| void USunturnCameraRig::Apply(const FSunturnCameraState& State, APlayerController* PlayerController)\n{ ||| void USunturnCameraRig::Apply(const FSunturnCameraState& State, APlayerController* PlayerController)\n{\n	const FTransform SelfTestProduct = FTransform::Identity * FRotator(0.0, 0.0, 0.0);\n	(void)SelfTestProduct; ||| 0 ||| (invalid operands to binary expression|no match for .operator\*)
transform-scale-is-a-vector ||| SunturnCameraRig.cpp ||| void USunturnCameraRig::Apply(const FSunturnCameraState& State, APlayerController* PlayerController)\n{ ||| void USunturnCameraRig::Apply(const FSunturnCameraState& State, APlayerController* PlayerController)\n{\n	const FRotator SelfTestScale = FTransform::Identity.GetScale3D();\n	(void)SelfTestScale; ||| 0 ||| (no viable conversion from .FVector. to .const FRotator|conversion from .FVector. to non-scalar type .const FRotator)
rotator-tostring-argument ||| SunturnCameraRig.cpp ||| void USunturnCameraRig::Apply(const FSunturnCameraState& State, APlayerController* PlayerController)\n{ ||| void USunturnCameraRig::Apply(const FSunturnCameraState& State, APlayerController* PlayerController)\n{\n	const FString SelfTestAngles = FRotator(0.0, 0.0, 0.0).ToString(2);\n	(void)SelfTestAngles; ||| 0 ||| (too many arguments to function call|no matching function for call to .*FRotator::ToString)
relative-location-is-a-vector ||| SunturnCameraRig.cpp ||| 	Camera->SetWorldLocationAndRotation(PosU, LookU.Rotation()); ||| 	Camera->SetWorldLocationAndRotation(PosU, LookU.Rotation());\n	const FRotator SelfTestPlace = Camera->GetRelativeLocation();\n	(void)SelfTestPlace; ||| 0 ||| (no viable conversion from .FVector. to .const FRotator|conversion from .FVector. to non-scalar type .const FRotator)
showmaterialsection-two-arguments ||| SunturnSkelTest.cpp ||| Component->ShowMaterialSection(MaterialIndex, MaterialIndex, false, 0); ||| Component->ShowMaterialSection(MaterialIndex, false); ||| 0 ||| (too few arguments to function call, expected 4|no matching function for call to .*ShowMaterialSection)
roundtoint-double-not-in-facts ||| SunturnUserSettings.cpp ||| MasterPct = FMath::RoundToInt(SunturnFiles::GetNumber(&Root, "master", float(MasterPct))); ||| MasterPct = FMath::RoundToInt(double(SunturnFiles::GetNumber(&Root, "master", float(MasterPct)))); ||| 0 ||| no matching function for call to .*RoundToInt
finterpto-double-speed-not-in-facts ||| SunturnProbeNpcs.cpp ||| NpcTalkBox = FMath::FInterpTo(NpcTalkBox, bNpcTalkOpen ? 1.0f : 0.0f, Dt, 9.0f); ||| NpcTalkBox = FMath::FInterpTo(NpcTalkBox, bNpcTalkOpen ? 1.0f : 0.0f, Dt, 9.0); ||| 0 ||| no matching function for call to .*FInterpTo
isnearlyequal-tolerance-not-in-facts ||| SunturnAudio.cpp ||| FMath::IsNearlyEqual(InMaster, MasterBus) ||| FMath::IsNearlyEqual(InMaster, MasterBus, 0.001f) ||| 0 ||| (too many arguments to function call|no matching function for call to .*IsNearlyEqual)
fmod-double-and-float ||| SunturnBody.cpp ||| SampleT = FMath::Fmod(SampleT, Len); ||| SampleT = FMath::Fmod(SampleT, float(Len)); ||| 0 ||| no matching function for call to .*Fmod
vinterpto-double-delta ||| SunturnBody.cpp ||| FMath::VInterpTo(BodyMap.Anim.SmoothedStaffZ, TargetZ, Dt, InterpRate) ||| FMath::VInterpTo(BodyMap.Anim.SmoothedStaffZ, TargetZ, double(Dt), InterpRate) ||| 0 ||| (loses floating-point precision|conversion from 'double' to 'float')
isnearlyzero-tolerance-not-in-facts ||| SunturnBody.cpp ||| if (DesiredZ.IsNearlyZero()) ||| if (DesiredZ.IsNearlyZero(0.001)) ||| 0 ||| (too many arguments to function call|no matching function for call to .*IsNearlyZero)
int-times-vector-not-in-facts ||| SunturnBody.cpp ||| const FVector MidKnuckle = 0.5 * (PIdx1 + PPnk1); ||| const FVector MidKnuckle = 2 * (PIdx1 + PPnk1); ||| 0 ||| (invalid operands to binary expression|no match for .operator\*)
toaxisandangle-double-not-in-facts ||| SunturnBody.cpp ||| float AngleRad = 0.0f; ||| double AngleRad = 0.0; ||| 0 ||| (non-const lvalue reference to type 'float' cannot bind|no matching member function for call to 'ToAxisAndAngle'|cannot bind non-const lvalue reference of type .float&)
rotation-matrix-not-constructible ||| SunturnBody.cpp ||| const FQuat StaffQuat = FRotationMatrix::MakeFromZX(StaffZ, RefFront).ToQuat(); ||| const FRotationMatrix SelfTestMatrix;\n				(void)SelfTestMatrix;\n				const FQuat StaffQuat = FRotationMatrix::MakeFromZX(StaffZ, RefFront).ToQuat(); ||| 0 ||| (calling a protected constructor|is protected within this context)
bone-index-from-int ||| SunturnBody.cpp ||| Seq->GetBoneTransform(Atom, FSkeletonPoseBoneIndex(BodyMap.SkelBoneOf[M]), Ctx, false); ||| Seq->GetBoneTransform(Atom, BodyMap.SkelBoneOf[M], Ctx, false); ||| 0 ||| (no viable conversion from|no matching member function for call to 'GetBoneTransform'|could not convert)
animextract-time-only-not-in-facts ||| SunturnBody.cpp ||| FAnimExtractContext Ctx(SampleT, false); ||| FAnimExtractContext Ctx(SampleT); ||| 0 ||| (no matching constructor for initialization of 'FAnimExtractContext'|no matching function for call to .FAnimExtractContext::FAnimExtractContext)
animsequence-without-header ||| SunturnAssetLibrary.cpp ||| #include "Animation/AnimSequence.h" ||| // (include removed by self-test) ||| 0 ||| (incomplete type|must be a UObject class)
weak-object-ptr-without-header ||| SunturnBody.cpp ||| #include "UObject/WeakObjectPtrTemplates.h" ||| // (include removed by self-test) ||| 0 ||| (no template named 'TWeakObjectPtr'|'TWeakObjectPtr' does not name a type)
window-mode-from-int ||| SunturnDirector.cpp ||| UserSettings->SetFullscreenMode(Mode); ||| UserSettings->SetFullscreenMode(S.WindowMode); ||| 0 ||| (cannot initialize a parameter of type 'EWindowMode::Type'|invalid conversion from .int32.* to .EWindowMode::Type)
intpoint-equality-not-in-facts ||| SunturnDirector.cpp ||| UserSettings->GetScreenResolution() != Resolution ||| !(UserSettings->GetScreenResolution() == Resolution) ||| 0 ||| (invalid operands to binary expression|no match for .operator==)
move-three-arguments-not-in-facts ||| SunturnUserSettings.cpp ||| .Move(*Path, *TempPath, true, true) ||| .Move(*Path, *TempPath, true) ||| 0 ||| (too few arguments to function call|no matching function for call to .*Move)
fstring-subscript-write-not-in-facts ||| SunturnProbeNpcs.cpp ||| 		OutA = Text.Left(Cut); ||| 		OutA = Text.Left(Cut);\n		OutA[0] = TEXT(' '); ||| 0 ||| (cannot assign to return value because function 'operator\[\]' returns a const value|assignment of read-only location)
ue-build-test-not-in-facts ||| SunturnPlayerController.cpp ||| #if !UE_BUILD_SHIPPING ||| #if !UE_BUILD_SHIPPING && !UE_BUILD_TEST ||| 0 ||| .UE_BUILD_TEST. is not defined
finterpconstantto-double-not-in-facts ||| SunturnBody.cpp ||| FMath::FInterpConstantTo(AP.StrikeWeight, TargetStrikeWeight, Dt, WeightRate) ||| FMath::FInterpConstantTo(AP.StrikeWeight, TargetStrikeWeight, Dt, double(WeightRate)) ||| 0 ||| no matching function for call to .*FInterpConstantTo
vector-two-components ||| SunturnBody.cpp ||| 		FVector CompLoc; ||| 		FVector CompLoc(0.5, 0.5); ||| 0 ||| (no matching constructor for initialization of .FVector|no matching function for call to .FVector::FVector)
crossproduct-operator-not-in-facts ||| SunturnBody.cpp ||| FVector::CrossProduct(Out.Finger, Out.Bore) ||| (Out.Finger ^ Out.Bore) ||| 0 ||| (invalid operands to binary expression|no match for .operator\^)
dotproduct-operator-not-in-facts ||| SunturnBody.cpp ||| FVector::DotProduct(TwistAxis, Fore) >= 0.0 ||| (TwistAxis | Fore) >= 0.0 ||| 0 ||| (invalid operands to binary expression|no match for .operator\|)
findbetweennormals-one-normal ||| SunturnBody.cpp ||| FQuat::FindBetweenNormals(OutFrame.Bore, Axis.GetSafeNormal()) ||| FQuat::FindBetweenNormals(OutFrame.Bore) ||| 0 ||| (too few arguments to function call|no matching function for call to .*FindBetweenNormals)
fastlerp-without-alpha ||| SunturnBody.cpp ||| FQuat::FastLerp(QA, QB, T) ||| FQuat::FastLerp(QA, QB) ||| 0 ||| (too few arguments to function call|no matching function for call to .*FastLerp)
quat-inverse-is-a-quat ||| SunturnBody.cpp ||| 			const FVector LabDirComp = ActiveYaw.Inverse().RotateVector(LabDirWorld).GetSafeNormal(); ||| 			const FRotator SelfTestInverse = ActiveYaw.Inverse();\n			(void)SelfTestInverse;\n			const FVector LabDirComp = ActiveYaw.Inverse().RotateVector(LabDirWorld).GetSafeNormal(); ||| 0 ||| (no viable conversion from .FQuat. to .const FRotator|conversion from .FQuat. to non-scalar type .const FRotator)
transform-setlocation-not-a-vector ||| SunturnBody.cpp ||| Comp[B].SetLocation(Pivot + DeltaQ.RotateVector(Rel)); ||| Comp[B].SetLocation((Pivot + DeltaQ.RotateVector(Rel)).Rotation()); ||| 0 ||| (no viable conversion from .FRotator. to .const FVector|invalid initialization of reference of type .const FVector&|cannot convert .FRotator.)
normalizerotation-argument ||| SunturnBody.cpp ||| Atom.NormalizeRotation(); ||| Atom.NormalizeRotation(true); ||| 0 ||| (too many arguments to function call|no matching function for call to .*NormalizeRotation)
intpoint-default-not-in-facts ||| SunturnDirector.cpp ||| 			UserSettings->SetScreenResolution(Resolution); ||| 			UserSettings->SetScreenResolution(Resolution);\n			const FIntPoint SelfTestPoint;\n			(void)SelfTestPoint; ||| 0 ||| (no matching constructor for initialization of .const FIntPoint|no matching function for call to .FIntPoint::FIntPoint\(\))
matrix-rotator-not-in-facts ||| SunturnBody.cpp ||| FRotationMatrix::MakeFromZX(StaffZ, RefFront).ToQuat() ||| FRotationMatrix::MakeFromZX(StaffZ, RefFront).Rotator().Quaternion() ||| 0 ||| (no member named 'Rotator' in 'FMatrix'|'struct FMatrix' has no member named 'Rotator')
makefromzx-one-axis ||| SunturnBody.cpp ||| FRotationMatrix::MakeFromZX(StaffZ, RefFront).ToQuat() ||| FRotationMatrix::MakeFromZX(StaffZ + RefFront).ToQuat() ||| 0 ||| (too few arguments to function call|no matching function for call to .*MakeFromZX)
left-text-instead-of-count ||| SunturnProbeNpcs.cpp ||| OutA = Text.Left(Cut); ||| OutA = Text.Left(TEXT("x")); ||| 0 ||| (cannot initialize a parameter of type .int32|invalid conversion from .* to .int32)
desktop-resolution-is-a-point ||| SunturnDirector.cpp ||| 			UserSettings->SetScreenResolution(Resolution); ||| 			UserSettings->SetScreenResolution(Resolution);\n			const int32 SelfTestWidth = UserSettings->GetDesktopResolution();\n			(void)SelfTestWidth; ||| 0 ||| (no viable conversion from .FIntPoint. to .const int32|cannot convert .FIntPoint. to .const int32)
fullscreen-mode-is-an-enum ||| SunturnDirector.cpp ||| UserSettings->GetFullscreenMode() != Mode ||| UserSettings->GetFullscreenMode() != Resolution ||| 0 ||| (invalid operands to binary expression|no match for .operator!=)
screen-resolution-is-a-point ||| SunturnDirector.cpp ||| UserSettings->GetScreenResolution() != Resolution ||| UserSettings->GetScreenResolution() != Mode ||| 0 ||| (invalid operands to binary expression|no match for .operator!=)
set-screen-resolution-two-ints ||| SunturnDirector.cpp ||| UserSettings->SetScreenResolution(Resolution); ||| UserSettings->SetScreenResolution(Resolution.X, Resolution.Y); ||| 0 ||| (too many arguments to function call|no matching function for call to .*SetScreenResolution)
apply-resolution-without-argument ||| SunturnDirector.cpp ||| UserSettings->ApplyResolutionSettings(false); ||| UserSettings->ApplyResolutionSettings(); ||| 0 ||| (too few arguments to function call|no matching function for call to .*ApplyResolutionSettings)
relative-location-rotation-sweep-not-in-facts ||| SunturnBody.cpp ||| StaffComponent->SetRelativeLocationAndRotation(AnchorLoc, StaffQuat); ||| StaffComponent->SetRelativeLocationAndRotation(AnchorLoc, StaffQuat, false); ||| 0 ||| (too many arguments to function call|no matching function for call to .*SetRelativeLocationAndRotation)
getskeleton-result-is-const ||| SunturnBody.cpp ||| if (const USkeleton* Skel = SkinnedAsset->GetSkeleton()) ||| if (USkeleton* Skel = SkinnedAsset->GetSkeleton()) ||| 0 ||| (cannot initialize a variable of type .USkeleton \*. with an rvalue of type .const USkeleton \*.|invalid conversion from .const USkeleton\*. to .USkeleton\*.)
getskeleton-non-const-not-in-facts ||| SunturnBody.cpp ||| if (const USkeleton* Skel = SkinnedAsset->GetSkeleton()) ||| if (USkeleton* Skel = const_cast<USkinnedAsset*>(SkinnedAsset)->GetSkeleton()) ||| 0 ||| (cannot initialize a variable of type .USkeleton \*. with an rvalue of type .const USkeleton \*.|invalid conversion from .const USkeleton\*. to .USkeleton\*.)
reference-skeleton-is-const ||| SunturnBody.cpp ||| const FReferenceSkeleton& SkelRef = Skel->GetReferenceSkeleton(); ||| FReferenceSkeleton& SkelRef = Skel->GetReferenceSkeleton(); ||| 0 ||| (binding reference of type .FReferenceSkeleton. to value of type .const FReferenceSkeleton. drops .const. qualifier|binding reference of type .FReferenceSkeleton&. to .const FReferenceSkeleton. discards qualifiers)
play-length-takes-no-argument ||| SunturnBody.cpp ||| double(Seq->GetPlayLength()) ||| double(Seq->GetPlayLength(true)) ||| 0 ||| (too many arguments to function call|no matching function for call to .*GetPlayLength)
anim-extract-float-time-not-in-facts ||| SunturnBody.cpp ||| FAnimExtractContext Ctx(SampleT, false); ||| FAnimExtractContext Ctx(float(SampleT), false); ||| 0 ||| (no matching constructor for initialization of 'FAnimExtractContext'|no matching function for call to .FAnimExtractContext::FAnimExtractContext\(float, bool\))
window-mode-brace-from-int ||| SunturnDirector.cpp ||| UserSettings->SetFullscreenMode(Mode); ||| UserSettings->SetFullscreenMode(EWindowMode::Type{S.WindowMode}); ||| 0 ||| (cannot initialize a value of type 'EWindowMode::Type' with an lvalue of type|invalid conversion from .int32.* to .EWindowMode::Type)
ekeys-key-not-in-facts ||| SunturnPlayerController.cpp ||| WasInputKeyJustPressed(EKeys::V) ||| WasInputKeyJustPressed(EKeys::C) ||| 0 ||| (no member named 'C' in 'EKeys'|'C' is not a member of 'EKeys')
getbonetransform-time-not-in-facts ||| SunturnBody.cpp ||| Seq->GetBoneTransform(Atom, FSkeletonPoseBoneIndex(BodyMap.SkelBoneOf[M]), Ctx, false); ||| Seq->GetBoneTransform(Atom, FSkeletonPoseBoneIndex(BodyMap.SkelBoneOf[M]), SampleT, false); ||| 0 ||| (reference to type 'const FAnimExtractContext' could not bind to an lvalue of type 'double'|cannot convert 'double' to 'const FAnimExtractContext&')
xaxisvector-is-const ||| SunturnBody.cpp ||| const FVector RefFront = (FMath::Abs(StaffZ.Y) < 0.94) ? FVector::YAxisVector : FVector::XAxisVector; ||| FVector::XAxisVector.X = 1.0;\n				const FVector RefFront = (FMath::Abs(StaffZ.Y) < 0.94) ? FVector::YAxisVector : FVector::XAxisVector; ||| 0 ||| (cannot assign to variable 'XAxisVector' with const-qualified type|assignment of member .FVector::X. in read-only object)
bone-indices-without-header ||| SunturnBody.cpp ||| #include "BoneIndices.h" ||| // (include removed by self-test) ||| 0 ||| (incomplete type|invalid use of incomplete type)
isnearlyequal-double-not-in-facts ||| SunturnAudio.cpp ||| FMath::IsNearlyEqual(InMaster, MasterBus) ||| FMath::IsNearlyEqual(double(InMaster), double(MasterBus)) ||| 0 ||| no matching function for call to .*IsNearlyEqual
relative-location-rotator-not-in-facts ||| SunturnBody.cpp ||| StaffComponent->SetRelativeLocationAndRotation(AnchorLoc, StaffQuat); ||| StaffComponent->SetRelativeLocationAndRotation(AnchorLoc, StaffQuat.Rotator()); ||| 0 ||| (no viable conversion from 'FRotator' to 'const FQuat'|cannot convert 'FRotator' to 'const FQuat&')
animextract-looping-argument-not-in-facts ||| SunturnBody.cpp ||| FAnimExtractContext Ctx(SampleT, false); ||| FAnimExtractContext Ctx(SampleT, false, {}, bLoop); ||| 0 ||| (no matching constructor for initialization of 'FAnimExtractContext'|no matching function for call to .FAnimExtractContext::FAnimExtractContext\(double&, bool, <brace-enclosed initializer list>)
join-other-range-not-in-facts ||| SunturnScenery.cpp ||| 		if (Matched == 0 && Diag != nullptr)\n		{\n ||| 		if (Matched == 0 && Diag != nullptr)\n		{\n			const FString SelfTestParts[2] = { Entry.Slot, Entry.Slot };\n			Diag->Info(FString::Join(SelfTestParts, TEXT(", ")));\n ||| 0 ||| (reference to type 'const TArray<FString>' could not bind to an lvalue of type 'const FString\[2\]'|cannot convert 'const FString \[2\]' to 'const TArray<FString>&')
transform-times-quat-not-in-facts ||| SunturnSkelTest.cpp ||| RefPose[Index] * Dump.RefComp[Parent] ||| RefPose[Index] * Dump.RefComp[Parent].GetRotation() ||| 0 ||| (invalid operands to binary expression .*FTransform.* and 'FQuat'|no match for .operator\*. .*FTransform.* and 'FQuat')
transform-times-scalar-not-in-facts ||| SunturnSkelTest.cpp ||| RefPose[Index] * Dump.RefComp[Parent] ||| RefPose[Index] * 2.0 ||| 0 ||| (invalid operands to binary expression .*FTransform.* and 'double'|no match for .operator\*. .*FTransform.* and 'double')
EOF
)

# Baseline: the unmodified sources, every file, with the lint (same copy layout as a case).
BASE="$WORK/_baseline"
mkdir -p "$BASE/src"
cp -r "$SRC/Shell" "$BASE/src/Shell"
cp -r "$SRC/Core" "$BASE/src/Core"
cp "$SRC/Sunturn.Build.cs" "$BASE/src/"
MOCK_SRC="$BASE/src" MOCK_LOGS="$BASE/logs" bash "$HERE/../mock_compile.sh" >"$BASE/out.txt" 2>&1
BASE_RC=$?
# the lint part of the baseline output (everything from the first lint line on)
grep -E '^(WARN|ERROR) |^uht_lint:' "$BASE/out.txt" >"$BASE/lint.txt" 2>/dev/null || true

TOTAL=0
CAUGHT=0
RED_TARGETS=""
printf '%-46s %-26s %-8s %s\n' "case" "file" "result" "evidence"
printf '%-46s %-26s %-8s %s\n' "----" "----" "------" "--------"
while IFS= read -r line; do
	[ -z "$line" ] && continue
	TOTAL=$((TOTAL + 1))
	name="$(awk -F' \\|\\|\\| ' '{print $1}' <<<"$line")"
	file="$(awk -F' \\|\\|\\| ' '{print $2}' <<<"$line")"
	dir="$WORK/$name"
	mkdir -p "$dir/src"
	cp -r "$SRC/Shell" "$dir/src/Shell"
	cp -r "$SRC/Core" "$dir/src/Core"   # the shell includes Core/st_json.h (read only)
	cp "$SRC/Sunturn.Build.cs" "$dir/src/"
	if ! "$PY" - "$line" "$dir/src/Shell/$file" <<'PYEOF'
import sys
f = sys.argv[1].split(" ||| ")
old, new = f[2].replace("\\n", "\n"), f[3].replace("\\n", "\n")
p = sys.argv[2]
s = open(p, encoding="utf-8").read()
if old not in s:
    print("anchor not found: %r" % old[:60]); sys.exit(1)
open(p, "w", encoding="utf-8").write(s.replace(old, new, 1))
PYEOF
	then
		printf '%-46s %-26s %-8s %s\n' "$name" "$file" "BROKEN" "mutation anchor not found (update selftest.sh)"
		continue
	fi
	use_lint="$(awk -F' \\|\\|\\| ' '{print $5}' <<<"$line")"
	want="$(awk -F' \\|\\|\\| ' '{print $6}' <<<"$line")"
	logglob="$(awk -F' \\|\\|\\| ' '{print $7}' <<<"$line")"
	target="$file"
	case "$file" in *.h) target="${file%.h}.cpp" ;; esac
	flags=(--no-lint)
	[ "$use_lint" = 1 ] && flags=()
	MOCK_SRC="$dir/src" MOCK_LOGS="$dir/logs" bash "$HERE/../mock_compile.sh" "${flags[@]}" "$target" >"$dir/out.txt" 2>&1
	rc=$?
	tbase="$(basename "$target" .cpp)"
	if [ -n "$logglob" ]; then
		# shellcheck disable=SC2086  # the glob must expand
		hit="$(cat "$dir"/logs/$logglob 2>/dev/null | grep -E -m1 -- "$want" | sed 's|^.*/Shell/||' | cut -c1-110)"
		# shellcheck disable=SC2086
		basehit="$(cat "$BASE"/logs/${logglob/#\*/$tbase} 2>/dev/null | grep -E -m1 -- "$want" | cut -c1-110)"
	else
		hit="$(cat "$dir/out.txt" "$dir"/logs/*.log 2>/dev/null | grep -E -m1 -- "$want" | sed 's|^.*/Shell/||' | cut -c1-110)"
		basehit="$(cat "$BASE"/logs/"$tbase".*.log 2>/dev/null | grep -E -m1 -- "$want" | cut -c1-110)"
		# a lint case prints the lint of the whole copy: its text must be new there too
		[ "$use_lint" = 1 ] && [ -z "$basehit" ] && basehit="$(grep -E -m1 -- "$want" "$BASE/lint.txt" 2>/dev/null | cut -c1-110)"
	fi
	# does the target pass unmodified? (every baseline run of the file, and the lint for a lint case)
	red=0
	if cat "$BASE"/logs/"$tbase".*.log.status 2>/dev/null | grep -qv PASS; then red=1; fi
	if ! ls "$BASE"/logs/"$tbase".*.log.status >/dev/null 2>&1; then red=1; fi
	if [ "$use_lint" = 1 ] && grep -q '^ERROR ' "$BASE/lint.txt" 2>/dev/null; then red=1; fi
	if [ -n "$basehit" ]; then
		printf '%-46s %-26s %-8s %s\n' "$name" "$file" "VACUOUS" "already in the unmodified run: $basehit"
	elif [ $rc -ne 0 ] && [ -n "$hit" ]; then
		CAUGHT=$((CAUGHT + 1))
		if [ $red = 1 ]; then
			printf '%-46s %-26s %-8s %s\n' "$name" "$file" "CAUGHT*" "$hit"
			case " $RED_TARGETS " in *" $target "*) ;; *) RED_TARGETS="$RED_TARGETS $target" ;; esac
		else
			printf '%-46s %-26s %-8s %s\n' "$name" "$file" "CAUGHT" "$hit"
		fi
	else
		printf '%-46s %-26s %-8s %s\n' "$name" "$file" "MISSED" "rc=$rc; see $dir/out.txt"
	fi
done <<<"$CASES"

# One more case, on the facts instead of the shell: the lint check facts-evidence (check_evidence.py) must
# report a build-evidence line whose number has slipped by one. It reads git history, so it is run (and
# counted) only where the commit it cites is available; an extract without history skips it.
EV_COMMIT=e4f322c
EV_OLD='Shell/SunturnProbeKf1.cpp:50 '
EV_NEW='Shell/SunturnProbeKf1.cpp:51 '
name="facts-evidence-slipped-line"
file="docs/ue_api_facts.json"
if git -C "$REPO" cat-file -e "$EV_COMMIT^{commit}" 2>/dev/null; then
	TOTAL=$((TOTAL + 1))
	dir="$WORK/$name"
	mkdir -p "$dir"
	"$PY" "$HERE/check_evidence.py" --repo "$REPO" >"$dir/base.txt" 2>&1
	brc=$?
	if ! "$PY" - "$REPO/docs/ue_api_facts.json" "$dir/facts.json" "$EV_OLD" "$EV_NEW" <<'PYEOF'
import sys
s = open(sys.argv[1], encoding="utf-8").read()
if sys.argv[3] not in s:
    print("anchor not found: %r" % sys.argv[3]); sys.exit(1)
open(sys.argv[2], "w", encoding="utf-8").write(s.replace(sys.argv[3], sys.argv[4], 1))
PYEOF
	then
		printf '%-46s %-26s %-8s %s\n' "$name" "$file" "BROKEN" "mutation anchor not found (update selftest.sh)"
	else
		"$PY" "$HERE/check_evidence.py" --repo "$REPO" --facts "$dir/facts.json" >"$dir/out.txt" 2>&1
		rc=$?
		want='ERROR \[facts-evidence\].*Max3.*does not contain'
		hit="$(grep -E -m1 -- "$want" "$dir/out.txt" | cut -c1-110)"
		basehit="$(grep -E -m1 -- "$want" "$dir/base.txt" | cut -c1-110)"
		if [ -n "$basehit" ]; then
			printf '%-46s %-26s %-8s %s\n' "$name" "$file" "VACUOUS" "already in the unmodified run: $basehit"
		elif [ $rc -ne 0 ] && [ -n "$hit" ] && [ $brc -eq 0 ]; then
			CAUGHT=$((CAUGHT + 1))
			printf '%-46s %-26s %-8s %s\n' "$name" "$file" "CAUGHT" "$hit"
		else
			printf '%-46s %-26s %-8s %s\n' "$name" "$file" "MISSED" "rc=$rc, unmodified rc=$brc; see $dir/out.txt"
		fi
	fi
else
	printf '%-46s %-26s %-8s %s\n' "$name" "$file" "SKIPPED" "commit $EV_COMMIT is not available here (no git history): not counted"
fi

# One more case on the lint's own input (the repair after the integration's review, item 14): with the audio catalogue
# missing (tools/ci/gate.sh --head once extracted the commit without it) retired-sound must turn red, never pass silently.
# The lint reads the real sources against a folder that has everything it reads but the catalogue.
name="audio-catalogue-missing"
file="Sunturn/SourceAssets/audio"
TOTAL=$((TOTAL + 1))
dir="$WORK/$name"
mkdir -p "$dir/repo/docs" "$dir/repo/Sunturn"
cp "$REPO/docs/ue_api_facts.json" "$dir/repo/docs/"
cp -r "$REPO/Sunturn/Config" "$REPO/Sunturn/Sunturn.uproject" "$dir/repo/Sunturn/"
"$PY" "$HERE/uht_lint.py" --src "$SRC" --repo "$dir/repo" --no-compile >"$dir/out.txt" 2>&1
rc=$?
want='ERROR \[retired-sound\].*the audio catalogue could not be read'
hit="$(grep -E -m1 -- "$want" "$dir/out.txt" | cut -c1-110)"
basehit="$(grep -E -m1 -- "$want" "$BASE/lint.txt" 2>/dev/null | cut -c1-110)"
if [ -n "$basehit" ]; then
	printf '%-46s %-26s %-8s %s\n' "$name" "$file" "VACUOUS" "already in the unmodified run: $basehit"
elif [ $rc -ne 0 ] && [ -n "$hit" ]; then
	CAUGHT=$((CAUGHT + 1))
	printf '%-46s %-26s %-8s %s\n' "$name" "$file" "CAUGHT" "$hit"
else
	printf '%-46s %-26s %-8s %s\n' "$name" "$file" "MISSED" "rc=$rc; see $dir/out.txt"
fi

# leave the stub tree generated for the real sources again
"$PY" "$HERE/gen_stubs.py" --quiet

echo
if [ -n "$RED_TARGETS" ]; then
	echo "* target does not pass the mock compile unmodified (baseline: $BASE/out.txt):$RED_TARGETS"
	echo "  These cases are counted because their expected text appears only with the injected error;"
	echo "  the non-zero exit alone would prove nothing there. Fix the shell file (or the stubs) first."
fi
echo "baseline (unmodified sources): $(tail -n 1 "$BASE/out.txt") [rc=$BASE_RC]"
echo "selftest: $CAUGHT / $TOTAL injected errors caught"
[ "$CAUGHT" -eq "$TOTAL" ]
