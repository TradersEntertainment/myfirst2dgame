#!/usr/bin/env bash
# native/mock_compile.sh - syntax-check every Unreal shell .cpp against stub headers generated from
# docs/ue_api_facts.json, with clang++ and g++, in two text modes, plus the UHT/UBT-ish lint.
#
#   native/mock_compile.sh                 all files under Sunturn/Source/Sunturn/Shell/
#   native/mock_compile.sh A.cpp B.cpp     only these (paths or bare file names)
#   native/mock_compile.sh --selftest      mutation self-test (native/ue_stubs/selftest.sh)
#   native/mock_compile.sh --no-lint       skip uht_lint.py
#
# Modes:  wide     = TCHAR is char16_t, TEXT("x") is u"x" (narrow/wide mix-ups fail)
#         format   = TCHAR is char, UE_LOG / FString::Printf carry a printf format attribute
#         fallback = clang++, wide, -DSTUB_FALLBACK_BRANCHES: the engine API the shell reaches only behind a
#                    C++20 requires-check is hidden, so the fallback branch is compiled (TECH_SPEC 9.6: both
#                    branches must compile). Only for files that contain "requires".
#         cand-a / cand-b = clang++, wide, with the UNSURE "candidate" engine API of one candidate set declared
#                    (facts members with "candidate": "<tag>", declared in the stubs inside #ifdef
#                    STUB_CANDIDATE_<TAG>): cand-a = force_feedback_a + app_focus, cand-b = force_feedback_b +
#                    app_focus (feel lab phase 0, two force-feedback candidates). The normal runs declare no
#                    candidate, so they compile the fallback. Only for files that contain "requires".
#         cand-ab  = clang++, wide, BOTH candidate sets declared (the likely real engine: IInputInterface
#                    exists everywhere): the shell must still prefer candidate (a). Only with "requires".
# Exit status: 0 when every compile and the lint pass, 1 otherwise.
# Environment: MOCK_JOBS (default 2), MOCK_LOGS (default /tmp/sunturn-stubs/logs),
#              MOCK_SRC (default <repo>/Sunturn/Source/Sunturn; the self-test points it at a copy).
set -u

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/.." && pwd)"
STUBS="$HERE/ue_stubs"
SRC="${MOCK_SRC:-$REPO/Sunturn/Source/Sunturn}"
LOGS="${MOCK_LOGS:-/tmp/sunturn-stubs/logs}"
JOBS="${MOCK_JOBS:-2}"
PY="${PYTHON:-python3}"
LINT=1

if [ "${1:-}" = "--selftest" ]; then
	exec bash "$STUBS/selftest.sh"
fi
FILES=()
for a in "$@"; do
	case "$a" in
		--no-lint) LINT=0 ;;
		*) FILES+=("$a") ;;
	esac
done

# 1. regenerate the stub tree (and the .generated.h stand-ins for the shell headers in $SRC)
"$PY" "$STUBS/gen_stubs.py" --quiet --shell "$SRC/Shell" || { echo "mock_compile: gen_stubs.py failed"; exit 1; }

# 2. the file list
if [ ${#FILES[@]} -eq 0 ]; then
	mapfile -t FILES < <(find "$SRC/Shell" -maxdepth 1 -name '*.cpp' | sort)
else
	for i in "${!FILES[@]}"; do
		f="${FILES[$i]}"
		[ -f "$f" ] || f="$SRC/Shell/$(basename "$f")"
		[ -f "$f" ] || { echo "mock_compile: no such file: ${FILES[$i]}"; exit 1; }
		FILES[$i]="$(cd "$(dirname "$f")" && pwd)/$(basename "$f")"
	done
fi

# 3. flags. Warning policy = errors (see native/ue_stubs/README.md for the MSVC mapping).
COMMON=(-std=c++20 -fsyntax-only -fno-exceptions -fno-rtti
	-I"$STUBS/include" -I"$STUBS/include/uht" -I"$SRC"
	-Werror -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers
	-Wshadow -Wundef -Wformat=2 -Wreturn-type -Wunused-variable -Wuninitialized
	-Wfloat-conversion -Wsign-conversion
	-Wdeprecated-declarations -Werror=deprecated-declarations)
# Deprecated engine API (facts members with "deprecated": "<version>") is declared [[deprecated]] in the
# stubs; using it is an error here because Unreal removes deprecated API about two releases later.
CLANG_EXTRA=(-Wshadow-all -Wshorten-64-to-32 -Wimplicit-float-conversion -Wsometimes-uninitialized
	-Wno-unused-private-field)
GCC_EXTRA=(-Wmaybe-uninitialized)

rm -rf "$LOGS"
mkdir -p "$LOGS"

JOBLIST="$LOGS/jobs.txt"
: >"$JOBLIST"
for f in "${FILES[@]}"; do
	for cc in clang++ g++; do
		for mode in wide format; do
			printf '%s %s %s\n' "$cc" "$mode" "$f" >>"$JOBLIST"
		done
	done
	if grep -q 'requires' "$f"; then
		printf '%s %s %s\n' clang++ fallback "$f" >>"$JOBLIST"
		printf '%s %s %s\n' clang++ cand_a "$f" >>"$JOBLIST"
		printf '%s %s %s\n' clang++ cand_b "$f" >>"$JOBLIST"
		printf '%s %s %s\n' clang++ cand_ab "$f" >>"$JOBLIST"
	fi
done

# xargs cannot see bash arrays: re-declare them inside each job.
xargs -P "$JOBS" -L 1 bash -c '
	COMMON=('"$(printf '%q ' "${COMMON[@]}")"')
	CLANG_EXTRA=('"$(printf '%q ' "${CLANG_EXTRA[@]}")"')
	GCC_EXTRA=('"$(printf '%q ' "${GCC_EXTRA[@]}")"')
	cc="$0"; mode="$1"; f="$2"
	extra=(); def=()
	if [ "$cc" = clang++ ]; then extra=("${CLANG_EXTRA[@]}"); else extra=("${GCC_EXTRA[@]}"); fi
	# format mode: TCHAR is char only to get printf checking; comparisons of a TCHAR with UTF-16
	# constants (surrogates) are meaningless there, so those two range warnings are off in that mode.
	[ "$mode" = format ] && def=(-DSTUB_FORMAT_MODE -Wno-type-limits -Wno-tautological-constant-out-of-range-compare)
	[ "$mode" = format ] && [ "$cc" = g++ ] && def=(-DSTUB_FORMAT_MODE -Wno-type-limits)
	[ "$mode" = fallback ] && def=(-DSTUB_FALLBACK_BRANCHES)
	[ "$mode" = cand_a ] && def=(-DSTUB_CANDIDATE_FORCE_FEEDBACK_A -DSTUB_CANDIDATE_APP_FOCUS)
	[ "$mode" = cand_b ] && def=(-DSTUB_CANDIDATE_FORCE_FEEDBACK_B -DSTUB_CANDIDATE_APP_FOCUS)
	[ "$mode" = cand_ab ] && def=(-DSTUB_CANDIDATE_FORCE_FEEDBACK_A -DSTUB_CANDIDATE_FORCE_FEEDBACK_B -DSTUB_CANDIDATE_APP_FOCUS)
	log="'"$LOGS"'/$(basename "$f" .cpp).$cc.$mode.log"
	if "$cc" "${COMMON[@]}" "${extra[@]}" "${def[@]}" "$f" >"$log" 2>&1; then echo PASS >"$log.status"; else echo FAIL >"$log.status"; fi
' <"$JOBLIST"

# 4. table
FAILS=0
printf '\n%-34s %-11s %-11s %-11s %-11s %-11s %-11s %-11s %-11s\n' "file" "clang/wide" "clang/fmt" "gcc/wide" "gcc/fmt" "fallback" "cand-a" "cand-b" "cand-ab"
printf '%-34s %-11s %-11s %-11s %-11s %-11s %-11s %-11s %-11s\n' "----" "----------" "---------" "--------" "-------" "--------" "------" "------" "-------"
for f in "${FILES[@]}"; do
	b="$(basename "$f" .cpp)"
	row=()
	for cc in clang++ g++; do
		for mode in wide format; do
			s="$(cat "$LOGS/$b.$cc.$mode.log.status" 2>/dev/null || echo MISSING)"
			if [ "$s" != PASS ]; then
				n="$(grep -c 'error' "$LOGS/$b.$cc.$mode.log" 2>/dev/null || echo 0)"
				s="FAIL($n)"
				FAILS=$((FAILS + 1))
			fi
			row+=("$s")
		done
	done
	for mode in fallback cand_a cand_b cand_ab; do
		if grep -q 'requires' "$f"; then
			s="$(cat "$LOGS/$b.clang++.$mode.log.status" 2>/dev/null || echo MISSING)"
			if [ "$s" != PASS ]; then
				n="$(grep -c 'error' "$LOGS/$b.clang++.$mode.log" 2>/dev/null || echo 0)"
				s="FAIL($n)"
				FAILS=$((FAILS + 1))
			fi
			row+=("$s")
		else
			row+=("-")
		fi
	done
	printf '%-34s %-11s %-11s %-11s %-11s %-11s %-11s %-11s %-11s\n' "$(basename "$f")" "${row[@]}"
done
echo "(logs: $LOGS/<file>.<compiler>.<mode>.log; FAIL(n) = number of lines mentioning 'error';"
echo " fallback = clang++ with the requires-guarded engine API hidden; cand-a / cand-b = clang++ with one set of"
echo " UNSURE candidate engine API declared (facts \"candidate\"); cand-ab = both sets declared (a must win);"
echo " these four only for files that use requires)"

# 5. lint
LINT_RC=0
if [ "$LINT" = 1 ]; then
	echo
	"$PY" "$STUBS/uht_lint.py" --src "$SRC" --repo "$REPO" || LINT_RC=1
fi

if [ "$FAILS" -ne 0 ] || [ "$LINT_RC" -ne 0 ]; then
	echo "mock_compile: FAILED ($FAILS compile runs failed, lint rc=$LINT_RC)"
	exit 1
fi
echo "mock_compile: all passed"
exit 0
