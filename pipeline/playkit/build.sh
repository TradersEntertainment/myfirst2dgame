#!/usr/bin/env bash
# playkit: rebuild everything (decode, table, fit, ground, check sheet, per-piece renders, frames, export,
# composites; stage 2: the kit as the project's assets, cozykit/kit.py). From the repository root:
#   bash pipeline/playkit/build.sh
# Every Blender step runs under nice -n 19 with one thread (common.THREADS), one at a time. ~45 min on 1 CPU thread.
# SUNTURN_RENDER_DEVICE=GPU uses a GPU when there is one. SAMPLES_FRAME / SAMPLES_PIECE override the sample counts.
set -euo pipefail
cd "$(dirname "$0")/.."
PY=/opt/sunturn/venv/bin/python
NICE="nice -n 19"
SF=${SAMPLES_FRAME:-48}
SP=${SAMPLES_PIECE:-32}
XS=${XS:-"54 60 62 70 72 79 80"}
mkdir -p playkit/_cache/dec
for id in env_lamp_post env_wall_lantern_arm env_shop_sign env_bell_bracket env_bollard_chain env_step_street env_garden_gate; do
  [ -f playkit/_cache/dec/$id.glb ] || SUNTURN_TRIPO_TOOLS=${SUNTURN_TRIPO_TOOLS:-/tmp/sunturn-tripo-tools} $NICE node cozykit/tools/gltf_decode.mjs \
      _explore/street_kit/round1/$id/model_2k.glb playkit/_cache/dec/$id.glb > /dev/null
done
$PY -B -m playkit.table
$NICE $PY -B -m playkit.fit
$NICE $PY -B -m playkit.ground build
$NICE $PY -B -m playkit.check
$NICE $PY -B -m playkit.render pieces $SP
$PY -B -m playkit.sheet
for x in $XS; do $NICE $PY -B -m playkit.render frame $x $SF; done
for x in $XS; do $NICE $PY -B -m playkit.render ground $x $SF; done
$NICE $PY -B -m playkit.export
$PY -B -m playkit.compose $XS
$PY -B -m playkit.compose --ground $XS
# stage 2: the kit as assets of the project (Sunturn/SourceAssets/meshes/kit/, sidecars, the mirrored ground baked,
# pipeline/playkit/out/lab_kit.json for feel_tool probe-json); pure Python, no Blender
$PY -B -m cozykit.kit
