#!/usr/bin/env bash
# native/ue_stubs/selftest.sh - mutation self-test of the mock compile (run: native/mock_compile.sh --selftest).
#
# Each case copies the shell sources to /tmp/sunturn-stubs/selftest/<case>/, injects ONE deliberate
# error into a file that passes the mock compile unmodified, runs native/mock_compile.sh on the
# copy, and requires (1) a non-zero exit and (2) the expected diagnostic in the compiler logs or
# the lint output. The real tree is never modified. Exit status 0 only if every case is caught.
set -u

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
SRC="$REPO/Sunturn/Source/Sunturn"
WORK="/tmp/sunturn-stubs/selftest"
PY="${PYTHON:-python3}"
rm -rf "$WORK"
mkdir -p "$WORK"

# case | file | old text (first occurrence is replaced) | new text | lint? | expected regex [| log glob]
# (fields separated by ' ||| '; \n in old/new means a newline). The optional log glob limits where the
# expected text is searched (e.g. '*.clang++.cand_a.log': only the candidate-(a) run may report it).
CASES=$(cat <<'EOF'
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
rumble-candidate-b-selected ||| SunturnPlayerController.cpp ||| 	constexpr EPath CompiledRumblePath = SelectPath<APlayerController, FInputApp, FInputValues>(); ||| 	constexpr EPath CompiledRumblePath = SelectPath<APlayerController, FInputApp, FInputValues>();\n	static_assert(CompiledRumblePath != EPath::InputInterface, "selftest: candidate b selected"); ||| 0 ||| selftest: candidate b selected ||| *.clang++.cand_b.log
rumble-both-prefers-a ||| SunturnPlayerController.cpp ||| 	constexpr EPath CompiledRumblePath = SelectPath<APlayerController, FInputApp, FInputValues>(); ||| 	constexpr EPath CompiledRumblePath = SelectPath<APlayerController, FInputApp, FInputValues>();\n#if defined(STUB_CANDIDATE_FORCE_FEEDBACK_A) && defined(STUB_CANDIDATE_FORCE_FEEDBACK_B)\n	static_assert(CompiledRumblePath != EPath::DynamicForceFeedback, "selftest: both declared, a preferred");\n#endif ||| 0 ||| selftest: both declared, a preferred ||| *.clang++.cand_ab.log
rumble-neither-falls-back ||| SunturnPlayerController.cpp ||| 	constexpr EPath CompiledRumblePath = SelectPath<APlayerController, FInputApp, FInputValues>(); ||| 	constexpr EPath CompiledRumblePath = SelectPath<APlayerController, FInputApp, FInputValues>();\n	static_assert(CompiledRumblePath != EPath::None, "selftest: fallback selected"); ||| 0 ||| selftest: fallback selected ||| *.g++.format.log
rumble-candidate-a-wrong-arguments ||| SunturnPlayerController.cpp ||| 					static_cast<void>(Controller.PlayDynamicForceFeedback(0.0f, 0.0f, bLargeMotors, bSmallMotors, bLargeMotors, ||| 					static_cast<void>(Controller.PlayDynamicForceFeedback(0.0f, bLargeMotors, bSmallMotors, bLargeMotors, ||| 0 ||| (no matching member function for call to 'PlayDynamicForceFeedback'|too few arguments) ||| *.clang++.cand_a.log
rumble-candidate-b-wrong-field ||| SunturnPlayerController.cpp ||| 			Values.RightSmall = High;\n			Input-> ||| 			Values.RightSmal = High;\n			Input-> ||| 0 ||| no member named 'RightSmal' ||| *.clang++.cand_b.log
EOF
)

TOTAL=0
CAUGHT=0
printf '%-36s %-26s %-8s %s\n' "case" "file" "result" "evidence"
printf '%-36s %-26s %-8s %s\n' "----" "----" "------" "--------"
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
		printf '%-36s %-26s %-8s %s\n' "$name" "$file" "BROKEN" "mutation anchor not found (update selftest.sh)"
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
	if [ -n "$logglob" ]; then
		# shellcheck disable=SC2086  # the glob must expand
		hit="$(cat "$dir"/logs/$logglob 2>/dev/null | grep -E -m1 -- "$want" | sed 's|^.*/Shell/||' | cut -c1-110)"
	else
		hit="$(cat "$dir/out.txt" "$dir"/logs/*.log 2>/dev/null | grep -E -m1 -- "$want" | sed 's|^.*/Shell/||' | cut -c1-110)"
	fi
	if [ $rc -ne 0 ] && [ -n "$hit" ]; then
		CAUGHT=$((CAUGHT + 1))
		printf '%-36s %-26s %-8s %s\n' "$name" "$file" "CAUGHT" "$hit"
	else
		printf '%-36s %-26s %-8s %s\n' "$name" "$file" "MISSED" "rc=$rc; see $dir/out.txt"
	fi
done <<<"$CASES"

# leave the stub tree generated for the real sources again
"$PY" "$HERE/gen_stubs.py" --quiet

echo
echo "selftest: $CAUGHT / $TOTAL injected errors caught"
[ "$CAUGHT" -eq "$TOTAL" ]
