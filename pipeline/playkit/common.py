"""playkit: the play line from generated pieces (stage 1: study and fit). Shared paths and small helpers.

Frames used in this package
  scene (S): metres, +X right, +Y up, +Z into the screen (TECH_SPEC). The play plane of zone 2 is z 0.35.
  Blender (B): +X right, +Y into the screen (= S +Z), +Z up (= S +Y). A piece's front faces -Y (the camera).
             So B = (S.x, S.z, S.y). The game camera looks along B +Y.
  Unreal (U): 100 * (S.x, -S.z, S.y) (CLAUDE.md). The exported GLB files are glTF (+Y up, metres, front +Z
             in glTF = -Y in Blender); Unreal's glTF importer converts glTF to its own axes itself.
Every Blender run is meant to go under `nice -n 19` with one thread (THREADS = 1 by default here).
"""
import json
import os

HERE = os.path.dirname(os.path.abspath(__file__))
PIPE = os.path.normpath(os.path.join(HERE, '..'))
REPO = os.path.normpath(os.path.join(PIPE, '..'))
CACHE = os.path.join(HERE, '_cache')                  # git-ignored (.gitignore beside this file)
DEC = os.path.join(CACHE, 'dec')
NORM = os.path.join(CACHE, 'norm')
OUT = os.path.join(HERE, 'out')
PREV = os.path.join(REPO, 'previews', 'feel_lab', 'kit')
KIT = os.path.join(PIPE, '_explore', 'street_kit', 'round1')
KIT_MANIFEST = os.path.join(KIT, 'manifest.json')
DECODER = os.path.join(PIPE, 'cozykit', 'tools', 'gltf_decode.mjs')
FEEL_TOOL = os.path.join(REPO, 'native', 'demo', 'build', 'gcc20', 'feel_tool')
TABLE_JSON = os.path.join(OUT, 'play_line_table.json')
FIT_JSON = os.path.join(CACHE, 'fit.json')            # what the fit step measured (read by the renders)
PY = '/opt/sunturn/venv/bin/python'
THREADS = int(os.environ.get('SUNTURN_RENDER_THREADS', '1') or 1)
DEVICE = os.environ.get('SUNTURN_RENDER_DEVICE', 'CPU').strip().upper()

G = -0.46            # the lane (zones 2 and 3)
PLANE_Z = 0.35       # zone2_z: the iron stands just behind her plane

# piece id -> (source GLB under round1, yaw degrees about B +Z so the front faces -Y, height or width rule)
# The yaws are pipeline/previz/street/pieces.json's (measured there, read only here).
SOURCES = {
    'env_lamp_post': ('env_lamp_post/model_2k.glb', 0),
    'env_wall_lantern_arm': ('env_wall_lantern_arm/model_2k.glb', -90),
    'env_shop_sign': ('env_shop_sign/model_2k.glb', -90),
    'env_bell_bracket': ('env_bell_bracket/model_2k.glb', -90),
    'env_bollard_chain': ('env_bollard_chain/model_2k.glb', 0),
    'env_step_street': ('env_step_street/model_2k.glb', -90),
    'env_garden_gate': ('env_garden_gate/model_2k.glb', 0),
    'env_house_stone': ('env_house_stone/model_2k.glb', -90),
    'env_house_plaster_stair': ('env_house_plaster_stair/model_2k.glb', -90),
    'env_house_cumba': ('env_house_cumba/model_retry_2k.glb', -90),
}


def src_path(pid):
    return os.path.join(KIT, *SOURCES[pid][0].split('/'))


def dec_path(pid):
    return os.path.join(DEC, pid + '.glb')


def load_json(path):
    with open(path, encoding='utf-8') as f:
        return json.load(f)


def save_json(path, obj):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        json.dump(obj, f, indent=1, ensure_ascii=False)
        f.write('\n')


def s_to_b(p):
    """scene (x, y, z) -> Blender (x, y, z)."""
    return (p[0], p[2], p[1])


def setup_cycles(bpy, sc, samples):
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.render.threads_mode = 'FIXED'
    sc.render.threads = THREADS
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    try:
        sc.cycles.denoiser = 'OPENIMAGEDENOISE'
    except TypeError:
        pass
    if DEVICE == 'GPU':
        try:
            prefs = bpy.context.preferences.addons['cycles'].preferences
            for kind in ('OPTIX', 'CUDA', 'HIP', 'METAL'):
                try:
                    prefs.compute_device_type = kind
                    prefs.refresh_devices()
                except (TypeError, AttributeError):
                    continue
                if any(d.type == kind for d in prefs.devices):
                    for d in prefs.devices:
                        d.use = d.type == kind
                    sc.cycles.device = 'GPU'
                    sc.render.threads_mode = 'AUTO'
                    break
        except KeyError:
            pass
