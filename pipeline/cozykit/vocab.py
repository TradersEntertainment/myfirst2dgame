"""The style-agnostic part of the asset contract (pure Python, no bpy): material-slot vocabulary,
layers, sway modes, socket names, coordinate conventions, geometric tolerances. The numeric
limits (budgets, slot count, texture sizes and kinds, file size) are in a profile (profile.py).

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


def slot_behaviour(name):
    """'opaque_metal' -> 'opaque', 'emit_lamp' -> 'emit', 'foliage' -> 'foliage'."""
    return name.split('_', 1)[0]


def slot_ok(name):
    return bool(SLOT_RE.match(name or ''))


# ---------------------------------------------------------------------------------------------
# categories: their triangle budgets, the slot count, texture and size limits live in a PROFILE
# (cozykit/profile.py, profiles/*.json). Categories are the union over the shipped profiles.
# ---------------------------------------------------------------------------------------------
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
