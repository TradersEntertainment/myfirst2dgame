#!/usr/bin/env bash
# Recreates the content-pipeline Python environment (Blender as a module + helpers).
set -euo pipefail
VENV="${SUNTURN_VENV:-/opt/sunturn/venv}"
if [ ! -x "$VENV/bin/python" ]; then
  mkdir -p "$(dirname "$VENV")"
  python3 -m venv "$VENV"
fi
"$VENV/bin/pip" install -q --upgrade pip
"$VENV/bin/pip" install -q bpy numpy pillow scipy soundfile fonttools brotli jsonschema
"$VENV/bin/python" -c "import bpy; print('bpy', bpy.app.version_string)"
