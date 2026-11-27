"""The asset contract in one place (pure Python, no bpy): material-slot vocabulary, categories
and their triangle budgets, layers, sway modes, socket names, texture and size rules.

Everything that checks or produces an asset (materials, export, sidecar, validate, catalog)
reads these tables, so a rule changes in exactly one place. Sources: TECH_SPEC 6.1,
DATA_FORMATS 3.2, pipeline/schemas/assets.schema.json, and the decisions in docs/COZYKIT.md.
"""
import re

KIT_NAME = 'cozykit'
SIDECAR_FORMAT = 'cozykit-sidecar/1'

# ---------------------------------------------------------------------------------------------
# material slots (TECH_SPEC 6.1, extended 2026-11-27 with one optional _<tag> suffix)
# ---------------------------------------------------------------------------------------------
# The word before the first underscore selects the runtime behaviour.
SLOT_BEHAVIOURS = ('opaque', 'foliage', 'glass', 'water', 'glow', 'emit')
SLOT_RE = re.compile(r'^((opaque|foliage|glass|water|glow)(_[a-z0-9]+)?|emit_[a-z0-9]+)$')
MAX_SLOTS = 3


def slot_behaviour(name):
    """'opaque_metal' -> 'opaque', 'emit_lamp' -> 'emit', 'foliage' -> 'foliage'."""
    return name.split('_', 1)[0]


def slot_ok(name):
    return bool(SLOT_RE.match(name or ''))


# ---------------------------------------------------------------------------------------------
# categories and triangle budgets (TECH_SPEC 6.1; entries marked + are cozykit extensions)
# ---------------------------------------------------------------------------------------------
BUDGETS = {
    'hero_prop': 15000,
    'building': 20000,
    'prop_medium': 4000,
    'prop_small': 1200,
    'tree': 7000,
    'shrub': 3000,          # + bushes, hedges, vines, moss caps (card foliage smaller than a tree)
    'tuft': 120,            # grass / flower tuft
    'far_silhouette': 800,
    'landform': 20000,      # + rocks, terrain pieces, fairy chimneys (landform specialist)
    'calibration': 20000,   # + the verified calibration set (cal_*)
    'placeholder': 2000,    # + tmp_*
}
CATEGORIES = tuple(BUDGETS)

LAYERS = ('fore', 'play', 'close', 'mid', 'distant')   # DATA_FORMATS 3.2 / assets.schema.json
SWAY = ('none', 'canopy', 'tuft', 'cloth')

SOCKET_RE = re.compile(r'^(light|hang|sit|emit|interact)(_[a-z0-9]+)?$')
SOCKET_KEYS = ('pos', 'yaw', 'rot', 'color', 'cd', 'radius')   # assets.schema.json
LIGHT_CD_RANGE = (0.5, 2000.0)
LIGHT_RADIUS_RANGE = (0.1, 60.0)

ID_RE = re.compile(r'^[a-z0-9_]+$')

# ---------------------------------------------------------------------------------------------
# glTF rules
# ---------------------------------------------------------------------------------------------
ALLOWED_EXTENSIONS = ('KHR_materials_emissive_strength',)
TEX_MAX_PX = 1024
TEX_TYPICAL_PX = 512
SIZE_GUIDE_BYTES = 400 * 1024          # above: warning, needs sidecar "size_reason"
SIZE_HARD_BYTES = 2 * 1024 * 1024      # above: error, always
BOUNDS_TOL_M = 0.001                   # sidecar bounds vs geometry
GROUND_TOL_M = (-0.10, 0.002)          # allowed min y (S) for origin "ground"
FOOTPRINT_SLAB_M = 0.10                # vertices within this height of the lowest point
FRONT_S = (0.0, 0.0, -1.0)             # front faces the camera: -Z in S, -Y in Blender
CARD_FRONT_SHARE = 0.80                # share of foliage triangles whose front faces the camera

# Scene space S <-> Blender B <-> glTF G (Blender exporter, +Y up)
#   B = (S.x, S.z, S.y)      G = (B.x, B.z, -B.y)      so  S = (G.x, G.y, -G.z)


def b_to_s(v):
    return (float(v[0]), float(v[2]), float(v[1]))


def s_to_b(v):
    return (float(v[0]), float(v[2]), float(v[1]))


def g_to_s(v):
    return (float(v[0]), float(v[1]), -float(v[2]))
