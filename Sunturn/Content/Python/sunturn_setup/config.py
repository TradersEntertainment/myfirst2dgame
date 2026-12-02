# -*- coding: utf-8 -*-
"""Paths, content roots and tunables for the Sunturn editor setup.

Everything that names a folder lives here so the other modules never build
paths on their own. File-system paths are computed from the Unreal project
directory (asked from the engine), never from the current working directory.

Owner note (Turkish/English): bu dosyada sadece ayarlar var. / Only settings here.
"""
from __future__ import annotations

import os

# Version of this setup package. Bump SETUP_VERSION when the import recipe
# changes in a way that requires re-importing everything (state files written by
# an older version are then ignored).
PACKAGE_VERSION = "1.0.0"
SETUP_VERSION = 1
MANIFEST_VERSION = 1          # gen_manifest.json "version" (shared with the C++ shell)

# --- Unreal content roots (long package paths) ------------------------------
GEN_ROOT = "/Game/Sunturn/Gen"
MESH_ROOT = GEN_ROOT + "/Meshes"          # one folder per asset: MESH_ROOT/<assetId>/
AUDIO_ROOT = GEN_ROOT + "/Audio"          # flat folder of SoundWaves
MATERIALS_ROOT = GEN_ROOT + "/Materials"  # enhancement materials
# Pass K: the backdrop cards (the street's picture tiles, cozykit/cards.py) get a content folder of their
# own, one sub-folder per card: BACKDROP_ROOT/<assetId>/. The friends' cook moves MESH_ROOT out and leaves
# this folder in place (docs/handoff/briefs/feel_lab_pc_roundK.md).
BACKDROP_ROOT = GEN_ROOT + "/Backdrops"
BACKDROP_SETS = ("bkd",)                  # SourceAssets/meshes/<set>/ folders whose meshes are cards
# The texture compression wanted on the cards' pictures (no banding in the dark dusk gradients). The setup
# does NOT set it yet: the enum is not in docs/ue_api_facts.json; the PC helper confirms it by hand.
BACKDROP_TEXTURE_COMPRESSION = "TC_BC7"
# The fallback material's default picture (an engine texture; a texture parameter needs one to compile).
CARD_DEFAULT_TEXTURE = "/Engine/EngineResources/DefaultTexture.DefaultTexture"



# Stage 2 of the play line from generated pieces: the kit (lamp posts, lanterns, bollards, the bell, sign boards and
# posts, door lamps, the ground's tiles; cozykit/kit.py) gets a content folder of its own, one sub-folder per piece:
# KIT_ROOT/<assetId>/. Like the cards it stays in place when the friends' cook moves Gen/Meshes out, so the owner's
# zip carries it. Its materials are the glTF importer's own (lit: base colour, normal, metallic-roughness).
KIT_ROOT = GEN_ROOT + "/Kit"
KIT_SETS = ("kit",)                       # SourceAssets/meshes/<set>/ folders whose meshes are kit pieces
# The kit's data textures, by the glTF image name's prefix: (prefix, wanted compression, wanted flip of the green
# channel). Both are linear data, so the setup clears their sRGB; compression and the flip are read and logged against
# these wanted values for the PC helper to confirm (the compression enum is not in the facts; the flip is the
# translator's to make, since a GL normal map flipped twice is as wrong as one not flipped). glTF normal maps are
# OpenGL (+Y up); Unreal reads DirectX, so the wanted flip is True.
KIT_DATA_TEXTURES = (("NormalGL_", "TC_NORMALMAP", True), ("ORM_", "TC_MASKS", False))

# The rework of 1 December (docs/design/REWORK_2026_12.md section 16): two more sets made by code
# (pipeline/cozykit/fxprops.py), each with a content folder of its own, one sub-folder per asset, imported like kit
# pieces (the glTF importer's own materials; an effect's emit_* slot keeps its EmissiveFactor and EmissiveStrength,
# which the shell sets per slot). Both are under GEN_ROOT, which is cooked (DirectoriesToAlwaysCook; only Gen/Meshes
# and Gen/Exp are never cooked), so the packaged game carries them.
#   combatfx: the slash arc, the shock ring, the sun crescent, the dust puff, the ember, the feather, the smoke orb,
#             the spanner, the saw wheel (pk_fx_*)
#   props:    the arena gate, the pogo bulb, the weight plate, the plate door, the gear platform, the crate, the barrel,
#             the ground lamp (pk_prop_*; code-built stand-ins until generated pieces replace them)
COMBATFX_ROOT = GEN_ROOT + "/CombatFx"
COMBATFX_SETS = ("combatfx",)
PROPS_ROOT = GEN_ROOT + "/Props"
PROPS_SETS = ("props",)
# The foes' and keepers' moving parts (pipeline/cozykit/parts.py cuts the fitted generated models into
# pk_foe_<kind>_<part> and pk_keeper<n>_<part>, set "foes"): cooked like the rest of Gen, never into Gen/Meshes.
FOES_ROOT = GEN_ROOT + "/Foes"
FOES_SETS = ("foes",)
# The rework's generation rounds (docs/design/env/rework_generation_plan.json, rounds A - E): the generated street and
# dungeon pieces (Tripo, fitted on the owner's PC by cozykit.ingest with profile "gen") get content folders of their
# own, one sub-folder per piece, imported like the kit's (the glTF importer's own lit materials; the normal and ORM
# pictures are data: cozykit.ingest names them <id>_<slot>_normal and _orm, read by INGEST_DATA_TEXTURES below):
#   env: a country's street pieces (pk_ege_*, pk_kap_*, pk_jpn_*, pk_prg_*, pk_kzy_*: balconies, arcades, walls, ...)
#   mem: the memory dungeons' pieces (pk_mem_*: the clockwork wall, the beams, the floors, the furniture)
# Without a root of their own they would land in Gen/Meshes, which the package never cooks. The round's props keep
# their ids and their set (props, Gen/Props): a generated crate replaces the code-built one in its own folder.
ENV_ROOT = GEN_ROOT + "/Env"
ENV_SETS = ("env",)
MEM_ROOT = GEN_ROOT + "/Mem"
MEM_SETS = ("mem",)
# cozykit.ingest's picture names (<asset id>_<slot>_<kind>, docs/COZYKIT.md 4) by their ending: (suffix, wanted
# compression, wanted flip of the green channel), read and logged like KIT_DATA_TEXTURES (an OpenGL normal map).
INGEST_DATA_TEXTURES = (("_normal", "TC_NORMALMAP", True), ("_orm", "TC_MASKS", False))
# Ruling 30: every foe or keeper part's opaque slot gets an emissive add at import (cards._foe_emissive_add): the glTF
# material instance's emissive factor set to black and its emissive picture to the engine's white square, so the shell's
# dynamic instance lights the part by the factor alone (the hit's flash, the elders' tint). The names are the glTF
# importer's (EmissiveFactor is VERIFIED by round 5's cards; EmissiveTexture is UNSURE: the PC round's log line says
# whether the instance has it); the white square is an engine texture (UNSURE path; a missing one is logged).
FOES_EMISSIVE_FACTOR = "EmissiveFactor"
FOES_EMISSIVE_TEXTURE = "EmissiveTexture"
FOES_EMISSIVE_WHITE = "/Engine/EngineResources/WhiteSquareTexture.WhiteSquareTexture"
# set folders -> their content root, for every set that is not imported into MESH_ROOT
SET_ROOTS = (
    (BACKDROP_SETS, BACKDROP_ROOT),
    (KIT_SETS, KIT_ROOT),
    (COMBATFX_SETS, COMBATFX_ROOT),
    (PROPS_SETS, PROPS_ROOT),
    (FOES_SETS, FOES_ROOT),
    (ENV_SETS, ENV_ROOT),
    (MEM_SETS, MEM_ROOT),
)


# Body stage 2: the heroine's skinned body (pipeline/cozykit/body.py writes SourceAssets/bodies/<assetId>.fbx and .glb:
# one figure, two routes to the engine). One folder per body, BODY_ROOT/<assetId>/; under Gen, so it is cooked
# (DirectoriesToAlwaysCook) and stays in place when the friends' cook moves Gen/Meshes out. The routes are tried in
# this order, each with the project's default Interchange stack (an AssetImportTask without options: the import that
# made a SkeletalMesh from a skinned FBX in PC rounds 7 and 11); the first that makes a SkeletalMesh wins and the log
# names it with its bone count. gen_manifest.json lists it in "skeletal" (written only when there is one).
BODY_ROOT = GEN_ROOT + "/Body"
BODY_DIR = "bodies"                       # SourceAssets/<BODY_DIR>/
BODY_ROUTES = ("fbx", "glb")              # file extension = route name, in the order they are tried


def mesh_root_for(category):
    """The content root of a mesh by its SourceAssets/meshes/<set>/ folder (MESH_ROOT for every other set)."""
    for sets, root in SET_ROOTS:
        if category in sets:
            return root
    return MESH_ROOT


def mesh_folder(category, asset_id):
    """The setup's own folder for one mesh: <root of its set>/<asset id>/ (what an import empties and fills)."""
    return "%s/%s" % (mesh_root_for(category), asset_id)


def mesh_roots():
    """Every content root a mesh may be imported into (MESH_ROOT first)."""
    return (MESH_ROOT,) + tuple(root for _sets, root in SET_ROOTS)


# The folders under GEN_ROOT that the packaged game never cooks (Config/DefaultGame.ini: GEN_ROOT is in
# DirectoriesToAlwaysCook, these two in DirectoriesToNeverCook). A manifest entry anywhere else under GEN_ROOT has a
# cooked home, and the setup never moves such an id into a folder of its own (runner, "kept where they are"): the PC's
# phase 1 round (2026-12-02) saw a full run move the hand-imported hero buildings, rooms, kits and creatures from
# Gen/TripoDiorama, Gen/Kit and Gen/TripoEnemies into Gen/Meshes, which the game's package never carries.
NEVER_COOKED_ROOTS = (MESH_ROOT, GEN_ROOT + "/Exp")


def is_cooked_path(object_path):
    """True for an asset under GEN_ROOT outside NEVER_COOKED_ROOTS (the packaged game carries it)."""
    path = str(object_path or "")
    return path.startswith(GEN_ROOT + "/") and not any(path.startswith(r + "/") for r in NEVER_COOKED_ROOTS)


# A run of named sets (sunturn_setup.run_blocking(sets=["combatfx", "props", "foes", "kit"]); the rework's generation
# round A: sets=["props", "env", "mem"]): only the folders SourceAssets/meshes/<set>/ are scanned and imported, and their entries are merged into the existing manifest; every
# other entry, the sounds, the bodies, the enhancement materials and every other asset stay as they are. A set name is
# a folder name of lowercase letters, digits and "_", not starting with "_" (such folders are never scanned).
SET_NAME_PATTERN = r"^[a-z0-9][a-z0-9_]*$"


# --- Source file types -------------------------------------------------------
MESH_EXTS = (".glb",)
AUDIO_EXTS = (".wav", ".ogg")             # .wav wins when both exist for one id

# Audio categories (sub-folder names) treated as looping when the audio manifest
# does not say otherwise.
LOOPING_CATEGORIES = ("music", "ambience", "loops")

# --- Tick-driven runner tunables --------------------------------------------
# (init_unreal.py has its own start-up wait: it must not import this package
# before the editor is ready.)
# How many import jobs may be advanced per editor tick, and how long (seconds of
# wall clock) one tick may spend on them before yielding back to the editor.
IMPORTS_PER_TICK = 3
TICK_TIME_BUDGET_S = 0.75
# Every N jobs the runner writes a progress line into the log...
PROGRESS_EVERY = 10
# ...and at least every this many seconds (wall clock) while it is busy, so the
# Output Log never goes quiet during a long import.
PROGRESS_INTERVAL_S = 5.0
# gen_manifest.json is also written while importing (not only at the end): once
# right after the meshes, once after the sounds the probe scene plays, and then
# every N other sounds. The game can be tried before the whole setup finished.
MANIFEST_EVERY_AUDIO = 25

# Per-strategy timeouts. Time is measured as the sum of editor tick deltas
# (seconds the editor actually ran) and as a tick count; BOTH must be exceeded
# before a strategy is declared timed out (guards against a frozen/slow editor
# reporting huge deltas or a fast editor reporting tiny ones).
# A "sync" strategy normally finishes inside the import call; the generous
# timeout avoids starting a second strategy while a slow first one still runs.
SYNC_STRATEGY_TIMEOUT_S = 60.0
SYNC_STRATEGY_TIMEOUT_TICKS = 60
# ...but if a sync import call returned and NOTHING at all appeared in the
# destination after this long, the importer silently declined the file.
SYNC_NOTHING_TIMEOUT_S = 10.0
SYNC_NOTHING_TIMEOUT_TICKS = 200
# Interchange "async" import (mesh strategy 3): it really runs in the background.
ASYNC_STRATEGY_TIMEOUT_S = 180.0
ASYNC_STRATEGY_TIMEOUT_TICKS = 60
# Sounds are found without a registry rescan (fast). If a sound has not shown up
# after this many polls, every further Nth poll rescans the audio folder once
# (slow but sure; see discover.py).
AUDIO_RESCAN_EVERY = 10
# .ogg circuit breaker: when SoundFactory does not list .ogg AND this many .ogg
# files in a row produced nothing, the remaining .ogg files are skipped (each
# would only wait for its timeouts). A single bad file never trips it.
OGG_FAIL_STREAK = 2
# The set of assets in a destination folder must stay identical for this many
# consecutive polls before an import is considered finished (Interchange creates
# the mesh, its materials and textures in several steps).
STABLE_POLLS = 2

# Blocking run (runner.run_blocking, the commandlet path that never ticks): the pause
# between two polls of a waiting import (it is also the "tick delta" the timeouts add
# up), and a guard against a phase that never ends (about 14 hours of polling).
BLOCKING_POLL_S = 0.05
BLOCKING_MAX_STEPS = 1000000

# Mesh import strategies in the order they are tried (names defined in importer.py).
MESH_STRATEGIES = ("assettools_default", "assettools_override", "interchange_async")
AUDIO_STRATEGIES = ("soundfactory", "assettools_default")


class Paths(object):
    """Resolved file-system locations. Build with resolve_paths()."""

    def __init__(self, project_dir, saved_dir, log_dir):
        self.project_dir = project_dir
        self.saved_dir = saved_dir
        self.log_dir = log_dir
        self.source_dir = os.path.join(project_dir, "SourceAssets")
        self.mesh_source_dir = os.path.join(self.source_dir, "meshes")
        self.audio_source_dir = os.path.join(self.source_dir, "audio")
        self.body_source_dir = os.path.join(self.source_dir, BODY_DIR)   # body stage 2
        self.audio_manifest = os.path.join(self.audio_source_dir, "audio_manifest.json")
        self.data_dir = os.path.join(project_dir, "Content", "Sunturn", "Data")
        self.manifest_path = os.path.join(self.data_dir, "gen_manifest.json")
        # Read only: its "ambience" / "ui_sounds" ids are imported first (optional file).
        self.probe_path = os.path.join(self.data_dir, "probe.json")
        self.state_path = os.path.join(saved_dir, "SunturnImportState.json")
        self.details_path = os.path.join(saved_dir, "SunturnSetupDetails.json")
        self.log_path = os.path.join(log_dir, "SunturnSetup.log")

    def as_dict(self):
        return dict(self.__dict__)


def _norm(path):
    """Absolute, normalised, OS-native path (keeps non-ASCII characters)."""
    return os.path.normpath(os.path.abspath(path))


def _engine_dir(getter_name, warn):
    """Ask unreal.Paths.<getter_name>() and make it absolute. None on failure."""
    try:
        import unreal  # noqa: WPS433 (only available inside the editor)
        raw = getattr(unreal.Paths, getter_name)()
        full = unreal.Paths.convert_relative_path_to_full(raw)
        if full:
            return _norm(full)
    except Exception as exc:  # pragma: no cover - logged by caller
        warn("unreal.Paths.%s() failed: %s" % (getter_name, exc))
    return None


def resolve_paths(warn=None):
    """Resolve project paths. Engine first; fall back to this file's location.

    This file lives at <Project>/Content/Python/sunturn_setup/config.py, so the
    project directory is three levels above this package directory.
    """
    if warn is None:
        def warn(_msg):
            return None
    project = _engine_dir("project_dir", warn)
    if not project:
        here = os.path.dirname(os.path.abspath(__file__))
        project = _norm(os.path.join(here, "..", "..", ".."))
        warn("project dir taken from the package location: %s" % project)
    saved = _engine_dir("project_saved_dir", warn) or os.path.join(project, "Saved")
    logs = _engine_dir("project_log_dir", warn) or os.path.join(saved, "Logs")
    return Paths(project, saved, logs)
