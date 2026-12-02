#!/usr/bin/env bash
# tools/ci/gate.sh - the Linux gate: one command, one table, red blocks the hand-off to the PC helper.
# QUALITY_BAR §10 T-6 / technology-production P01 (B28). Read-only on the repository.
#
#   tools/ci/gate.sh                 check the working tree as it is (what CI does on a fresh checkout)
#   tools/ci/gate.sh --head          check the COMMIT: git-archive HEAD into a scratch folder and run every
#                                    step there (the owner's PC builds the commit, not this working tree;
#                                    use this before naming a PC round while other agents are editing)
#                                    In this mode the step tree-wt ALSO checks the working tree against HEAD:
#                                    a needed file that is on disk here but untracked (round 8's
#                                    st_world_hour.cpp) cannot be seen from the extract, and the mock compile
#                                    is -fsyntax-only and never links, so only tree-wt catches it
#   tools/ci/gate.sh --head --plant  as --head, plus one planted untracked-but-needed file
#                                    (Shell/SunturnPlantedGate.cpp + a dangling include) in a scratch COPY of
#                                    the working tree's build inputs (never in the working tree itself):
#                                    tree-wt MUST turn red (proof that the gate catches round 8)
#   tools/ci/gate.sh --fast          one compiler configuration (gcc20) instead of six; no mock self-test
#   tools/ci/gate.sh --only a,b      run only these steps (names in the table)
#   tools/ci/gate.sh --keep          keep the --head extract (path printed)
#
# Steps (in order): tree, tree-wt (--head only), snapshot (working-tree mode only), core, mock, mock-selftest, setup, data,
# sim-check, sim-clips, solve, assets, toolchain.
# Environment: GATE_JOBS (default 2), GATE_NICE (default 10), GATE_PY (python with jsonschema; default
# /opt/sunturn/venv/bin/python if present, else python3), GATE_TMP (scratch root; default $TMPDIR or /tmp).
# Exit: 0 all green, 1 any red, 2 usage. Logs: <scratch>/gate-logs/<step>.log and the mock compile's
# per-file logs <scratch>/mock-logs/ (paths printed; kept after the run, a few MB; delete old sunturn-gate-run.* yourself).
set -u

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../.." && pwd)"
JOBS="${GATE_JOBS:-2}"
NICE="${GATE_NICE:-10}"
if [ -n "${GATE_PY:-}" ]; then PY="$GATE_PY"
elif [ -x /opt/sunturn/venv/bin/python ]; then PY=/opt/sunturn/venv/bin/python
else PY=python3; fi
TMPROOT="${GATE_TMP:-${TMPDIR:-/tmp}}"

MODE=worktree; PLANT=0; FAST=0; ONLY=""; KEEP=0
while [ $# -gt 0 ]; do
  case "$1" in
    --head) MODE=head ;;
    --plant) PLANT=1 ;;
    --fast) FAST=1 ;;
    --only) shift; ONLY="${1:-}" ;;
    --keep) KEEP=1 ;;
    -h|--help) sed -n '2,29p' "$0"; exit 0 ;;
    *) echo "gate: unknown argument $1"; exit 2 ;;
  esac
  shift
done
if [ "$PLANT" = 1 ] && [ "$MODE" != head ]; then
  echo "gate: --plant only works with --head (it never writes into the working tree)"; exit 2
fi

WORK="$(mktemp -d "$TMPROOT/sunturn-gate-run.XXXXXX")" || exit 2
LOGS="$WORK/gate-logs"; mkdir -p "$LOGS"
REV="$(git -C "$REPO" rev-parse --short HEAD 2>/dev/null || echo unknown)"

if [ "$MODE" = head ]; then
  TREE="$WORK/tree"; mkdir -p "$TREE"
  # Only what the steps need; pipeline/_explore and previews are left out (hundreds of MB, no checks).
  if ! git -C "$REPO" archive HEAD -- Sunturn native pipeline tools docs/ue_api_facts.json \
        ':(exclude)pipeline/_explore' ':(exclude)Sunturn/SourceAssets/audio' | tar -x -C "$TREE"; then
    echo "gate: git archive of HEAD failed"; exit 2
  fi
  # The audio catalogue alone (the sounds stay out, about 120 MB): uht_lint's retired-sound check reads it; without it that
  # check cannot run (an error since the repair after the integration's review, item 14) and its self-test case is missed.
  if ! git -C "$REPO" archive HEAD -- Sunturn/SourceAssets/audio/audio_manifest.json | tar -x -C "$TREE"; then
    echo "gate: git archive of HEAD's audio catalogue (Sunturn/SourceAssets/audio/audio_manifest.json) failed"; exit 2
  fi
  # tree-wt reads the working tree's build inputs; with --plant it reads a scratch copy of them instead
  WT="$REPO"
  if [ "$PLANT" = 1 ]; then
    WT="$WORK/wtcopy"; mkdir -p "$WT/Sunturn/Content"
    ( cd "$REPO" && cp -a Sunturn/Source Sunturn/Config "$WT/Sunturn/" && cp -a Sunturn/*.bat Sunturn/Sunturn.uproject "$WT/Sunturn/" \
        && cp -a Sunturn/Content/Python "$WT/Sunturn/Content/" && mkdir -p "$WT/Sunturn/Content/Sunturn" \
        && cp -a Sunturn/Content/Sunturn/Data "$WT/Sunturn/Content/Sunturn/" ) || { echo "gate: copy for --plant failed"; exit 2; }
    printf '#include "Core/st_planted_missing_gate.h"\nint sunturn_planted_gate() { return 1; }\n' \
      > "$WT/Sunturn/Source/Sunturn/Shell/SunturnPlantedGate.cpp"
  fi
else
  TREE="$REPO"
fi

want() { [ -z "$ONLY" ] || case ",$ONLY," in *",$1,"*) return 0 ;; *) return 1 ;; esac; }

NAMES=(); RESULTS=(); TIMES=(); NOTES=()
run_step() {   # name, note, command...
  local name="$1" note="$2"; shift 2
  want "$name" || return 0
  local t0 t1 rc
  t0=$(date +%s)
  printf '  %-14s ... ' "$name"
  ( cd "$TREE" && nice -n "$NICE" "$@" ) > "$LOGS/$name.log" 2>&1
  rc=$?
  t1=$(date +%s)
  NAMES+=("$name"); TIMES+=("$((t1 - t0))"); NOTES+=("$note")
  if [ $rc -eq 0 ]; then RESULTS+=("green"); echo "green ($((t1 - t0)) s)"
  else RESULTS+=("RED"); echo "RED ($((t1 - t0)) s, exit $rc) - $LOGS/$name.log"; tail -n 6 "$LOGS/$name.log" | sed 's/^/        | /'
  fi
}

echo "gate: mode $MODE, HEAD $REV, tree $TREE, jobs $JOBS, nice $NICE, python $PY"
BUILD="$WORK/native-build"

# 1. every file the shell build needs is in the commit (round 8 broke three times on this)
run_step tree "needed files in HEAD" python3 "$REPO/tools/ci/tree_complete.py" --repo "$REPO" --root "$TREE"
# 1b. --head only: the working tree (or its planted copy) vs HEAD - a needed file left untracked on disk
if [ "$MODE" = head ]; then
  run_step tree-wt "untracked needed files" python3 "$REPO/tools/ci/tree_complete.py" --repo "$REPO" --root "$WT"
fi
# 2. working tree only: nothing under Source/native differs from HEAD (the existing Makefile target)
if [ "$MODE" = worktree ]; then
  run_step snapshot "Source+native == HEAD" make --no-print-directory -C "$REPO/native" snapshot-check
fi
# 3. the core: lint + six configurations (or gcc20 alone with --fast)
if [ "$FAST" = 1 ]; then
  run_step core "lint + gcc20" bash -c "python3 native/lint_core.py Sunturn/Source/Sunturn/Core && make --no-print-directory -C native BUILD='$BUILD' JOBS=$JOBS test-one CONFIG=gcc20"
else
  run_step core "lint + 6 configs" make --no-print-directory -C native BUILD="$BUILD" JOBS="$JOBS" test
fi
# 4-5. the shell against stubs generated from the engine facts, and the stubs' mutation self-test
run_step mock "shell vs stubs" env MOCK_JOBS="$JOBS" MOCK_LOGS="$WORK/mock-logs" bash native/mock_compile.sh
if [ "$FAST" = 0 ]; then
  run_step mock-selftest "mutations caught" env MOCK_JOBS="$JOBS" MOCK_LOGS="$WORK/mock-selftest-logs" bash native/mock_compile.sh --selftest
fi
# 6. the editor setup (Python) against the strict fake unreal module
run_step setup "editor setup tests" "$PY" pipeline/tests/test_setup.py
# 7. the data: schemas + the core's own validator (V1..V18)
# (validate_data.py builds its own tool into <tree>/native/build; in --head mode that is the extract)
run_step data "schemas + V1..V18" "$PY" pipeline/validate_data.py
# 8-10. st_sim (built once into the scratch build folder)
SIM="$BUILD/st_sim"
run_step sim-check "st_sim --check-data" bash -c "make --no-print-directory -C native BUILD='$BUILD' '$SIM' >/dev/null && '$SIM' --data Sunturn/Content/Sunturn/Data --check-data"
run_step sim-clips "st_sim --check-clips" bash -c "make --no-print-directory -C native BUILD='$BUILD' '$SIM' >/dev/null && '$SIM' --data Sunturn/Content/Sunturn/Data --check-clips"
run_step solve "st_sim --solve-all" bash -c "make --no-print-directory -C native BUILD='$BUILD' '$SIM' >/dev/null && '$SIM' --data Sunturn/Content/Sunturn/Data --solve-all --quiet"
# 11. every committed mesh passes the kit's contract validator (stdlib only)
run_step assets "cozykit validate" bash -c "cd pipeline && python3 -m cozykit.validate ../Sunturn/SourceAssets/meshes --quiet"
# 12. the pinned toolchain (docs/TOOLCHAIN.md) against what the PC helper last reported
run_step toolchain "pins vs PC report" python3 "$REPO/tools/version.py" toolchain-check --repo "$REPO"

# ---- summary table ----
echo
echo "| step | result | seconds | what |"
echo "|---|---|---:|---|"
red=0; total=0
for i in "${!NAMES[@]}"; do
  echo "| ${NAMES[$i]} | ${RESULTS[$i]} | ${TIMES[$i]} | ${NOTES[$i]} |"
  total=$((total + TIMES[$i]))
  [ "${RESULTS[$i]}" = RED ] && red=$((red + 1))
done
echo "| **total** | $([ $red -eq 0 ] && echo '**green**' || echo "**RED ($red)**") | $total | mode $MODE, HEAD $REV$([ "$PLANT" = 1 ] && echo ', planted file') |"
echo
echo "gate: logs in $LOGS"
if [ "$MODE" = head ] && [ "$KEEP" = 0 ]; then
  rm -rf "$TREE" "$BUILD" "$WORK/wtcopy"
  echo "gate: extract and build folders removed (logs kept, including $WORK/mock-logs)"
fi
[ $red -eq 0 ] && exit 0 || exit 1
