"""figure.py - which body the game wears, in ONE place.

The test body is round 2's lale_r2_h1 (the owner rejected her as the heroine on 2026-11-29; she stays the body every
tool is tested on). A NEW FIGURE: set SOURCE to its rigged GLB and TAG to a short name (HEIGHT if her stature
differs) - or pass --source / --tag to the scripts - and follow the recipe at the end of
docs/handoff/reports/body__stage1_PROGRESS.md. Nothing else in pipeline/body names a file of a figure.
Everything a figure has is derived from SOURCE by code: her rest file REST (pipeline/body/rest_<TAG>.json: her
bones, her measures for the lab, her skirt's and braid's bones when she has them), her rigged body for the engine
(pipeline/body/out/<TAG>/), her sprites (WORK).
"""
import os
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
SOURCE = os.path.join(REPO, 'pipeline', '_explore', 'lale_round2', 'lale_r2_h1', 'rigged.glb')
TAG = 'h1'
HEIGHT = 1.66          # metres, the stature of LALE.md (the generator normalises to a 1-unit box)
WORK = os.environ.get('BODY_WORK', '/tmp/sunturn_body_work')
DUMP_TOOL = os.environ.get('BODY_DUMP', '/tmp/sunturn_body_build/body_dump')
RECORD = os.path.join(REPO, 'Sunturn', 'Content', 'Sunturn', 'Data', 'feel_playthrough_breath_replay.txt')
PY = '/opt/sunturn/venv/bin/python'
FEEL_TOOL = os.path.join(REPO, 'native', 'demo', 'build', 'gcc20', 'feel_tool')
OUT = os.path.join(HERE, 'out')
# the lamp-lighter's staff with the clock at its head (the owner's ask, round 3: in place of the plain pole); fitted to
# the lab's pole by code at draw time (wear.py fit_staff): the shaft's length only is scaled, the lantern cage at the
# pole's tip (where its flame burns), the clock just under it
STAFF = os.path.join(REPO, 'pipeline', '_explore', 'lale_round3', 'r3_staff', 'model_2k.glb')
STAFF_HEAD = 0.95      # metres per unit of the generated staff's head (its clock 0.17 m across; the shaft 1.5 cm thick)


def rest_path(tag=None):
    """The figure's rest file: the one file Blender, the lab's measures and the game's solve read."""
    return os.path.join(HERE, 'rest_%s.json' % (tag or TAG))


REST = rest_path()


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
