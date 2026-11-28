"""Shared paths, environment switches and small helpers for the street frame (pipeline/previz/street).

Runs on this Linux machine (Cycles on the CPU, 3 threads) and on the owner's PC (Windows, RTX 3090):
  SUNTURN_RENDER_DEVICE   CPU (default) or GPU (OptiX, then CUDA, HIP, Metal, oneAPI; all threads)
  SUNTURN_RENDER_QUALITY  multiplies every sample count (default 1.0)
  SUNTURN_RENDER_THREADS  CPU threads (default 3: the render slot on the shared Linux machine)
  SUNTURN_NODE            the node executable used to decode meshopt files (default: 'node' on PATH)
  SUNTURN_TRIPO_TOOLS     folder holding the npm packages for gltf_decode.mjs (see that file)
No absolute path is written in this package: everything is joined from this file's folder.
"""
import json
import os

HERE = os.path.dirname(os.path.abspath(__file__))
PIPE = os.path.normpath(os.path.join(HERE, '..', '..'))
REPO = os.path.normpath(os.path.join(PIPE, '..'))
CACHE = os.path.join(HERE, '_cache')                 # git-ignored (.gitignore beside this file)
DEC = os.path.join(CACHE, 'dec')
PREVIEWS = os.path.join(REPO, 'previews', 'street')
PASSES = os.path.join(PREVIEWS, 'passes')
KIT = os.path.join(PIPE, '_explore', 'street_kit', 'round1')
TEST2 = os.path.join(PIPE, '_explore', 'tripo_test2')
TEST3 = os.path.join(PIPE, '_explore', 'tripo_test3')
DECODER = os.path.join(PIPE, 'cozykit', 'tools', 'gltf_decode.mjs')
PIECES_JSON = os.path.join(HERE, 'pieces.json')

DEVICE = os.environ.get('SUNTURN_RENDER_DEVICE', 'CPU').strip().upper()
QUALITY = float(os.environ.get('SUNTURN_RENDER_QUALITY', '1.0') or 1.0)
THREADS = int(os.environ.get('SUNTURN_RENDER_THREADS', '3') or 3)


def srgb(h):
    """'#RRGGBB' -> linear RGB tuple."""
    h = h.lstrip('#')
    c = [int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)]
    return tuple(x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4 for x in c)


def load_pieces():
    with open(PIECES_JSON, encoding='utf-8') as f:
        return json.load(f)


def setup_device(bpy, sc):
    """CPU with THREADS threads, or the first GPU backend that has devices."""
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.render.threads_mode = 'FIXED'
    sc.render.threads = THREADS
    if DEVICE != 'GPU':
        return 'CPU'
    try:
        prefs = bpy.context.preferences.addons['cycles'].preferences
    except (KeyError, AttributeError):
        return 'CPU'
    for kind in ('OPTIX', 'CUDA', 'HIP', 'METAL', 'ONEAPI'):
        try:
            prefs.compute_device_type = kind
        except TypeError:
            continue
        try:
            prefs.refresh_devices()
        except AttributeError:
            prefs.get_devices()
        devs = [d for d in prefs.devices if d.type == kind]
        if devs:
            for d in prefs.devices:
                d.use = (d.type == kind)
            sc.cycles.device = 'GPU'
            sc.render.threads_mode = 'AUTO'
            return kind
    return 'CPU'


def samples(n):
    return max(1, int(round(n * QUALITY)))
