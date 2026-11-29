"""figure.py - which body the study wears, in ONE place.

The stand-in is round 2's lale_r2_h1 (the director's pick of round 2: single-breasted coat, the knot, ~40 deg arms).
When the "ters lale" figure comes back from the owner's PC, change SOURCE (and HEIGHT if her stature differs);
nothing else in pipeline/body names a file of a figure.
"""
import os
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
SOURCE = os.path.join(REPO, 'pipeline', '_explore', 'lale_round2', 'lale_r2_h1', 'rigged.glb')
HEIGHT = 1.66          # metres, the stature of LALE.md (the generator normalises to a 1-unit box)
WORK = os.environ.get('BODY_WORK', '/tmp/sunturn_body_work')
DUMP_TOOL = os.environ.get('BODY_DUMP', '/tmp/sunturn_body_build/body_dump')
RECORD = os.path.join(REPO, 'Sunturn', 'Content', 'Sunturn', 'Data', 'feel_playthrough_breath_replay.txt')
PY = '/opt/sunturn/venv/bin/python'


def decoded_source(src=None):
    """The generator's GLB is meshopt-compressed; Blender's importer needs it plain (cozykit's Node decoder)."""
    src = src or SOURCE
    os.makedirs(WORK, exist_ok=True)
    tag = os.path.basename(os.path.dirname(src)) + '_' + os.path.splitext(os.path.basename(src))[0]
    dst = os.path.join(WORK, tag + '_plain.glb')
    if not os.path.exists(dst) or os.path.getmtime(dst) < os.path.getmtime(src):
        tool = os.path.join(REPO, 'pipeline', 'cozykit', 'tools', 'gltf_decode.mjs')
        subprocess.run(['nice', '-n', '19', 'node', tool, src, dst], check=True)
    return dst
