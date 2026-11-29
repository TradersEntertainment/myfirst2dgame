# -*- coding: utf-8 -*-
"""Body stage 2: the heroine's skinned body (SourceAssets/bodies/<id>.fbx | .glb -> config.BODY_ROOT/<id>/).

The import itself is importer.BodyJob: each route (config.BODY_ROUTES: the FBX first, the glTF as exported second) is
one AssetImportTask with the project's default Interchange stack, as PC rounds 7 and 11 imported a skinned FBX; the
first route that leaves a SkeletalMesh in the folder wins. This module finds that mesh, describes it for
gen_manifest.json ("skeletal") and logs the line the PC helper looks for:

    body body_r3_e: route fbx made a SkeletalMesh with 81 bones (/Game/Sunturn/Gen/Body/body_r3_e/...); skeleton ...;
    2 textures (...), 1 materials (...); colour yes, normal yes, ORM no (roughness and metal: the importer's defaults)

The bone count is asked of the engine through calls that are NOT in docs/ue_api_facts.json (each in a try; the first
that answers is named in the line); when none answers the line says "bones unknown" and the game's log gives the count
at start (SunturnBody: "mesh ... N bones", from FReferenceSkeleton::GetNum, verified). Her normal and ORM pictures are
data, as the kit's: their sRGB is cleared by the kit's own rule (cards._kit_data_textures), which also logs the normal
map's flip_green_channel; cards.set_body_normal_flip(True) is the fallback if she looks lit from below.
"""
from __future__ import annotations

import unreal

from . import config
from .discover import classes_summary
from .log import LOG
from .ueutil import getp, load, path_of, to_str

SKELETAL_CLASS = "SkeletalMesh"
SKELETON_CLASS = "Skeleton"
TEXTURE_CLASS = "Texture2D"
MI_CLASS = "MaterialInstanceConstant"


def pick_skeletal(assets, asset_id):
    """The SkeletalMesh for asset_id among the assets of its folder: exactly one -> it; several -> the one named as
    the id, then one whose name contains it, else the first by path. Returns (object path or None, note)."""
    meshes = [a for a in assets if a["class"] == SKELETAL_CLASS]
    if not meshes:
        return None, "no SkeletalMesh among: %s" % classes_summary(assets)
    if len(meshes) == 1:
        return meshes[0]["object_path"], ""
    low = asset_id.lower()
    exact = [m for m in meshes if m["asset_name"].lower() == low]
    if exact:
        return exact[0]["object_path"], "%d skeletal meshes in folder; picked exact name" % len(meshes)
    contains = [m for m in meshes if low in m["asset_name"].lower()]
    pick = (contains or meshes)[0]
    return pick["object_path"], "%d skeletal meshes in folder; picked %s" % (len(meshes), pick["asset_name"])


def bone_count(mesh):
    """(count or -1, how). Asked through calls that are not in the facts: each tried, the first that answers wins."""
    skeleton = getp(mesh, "skeleton", default=None, quiet=True)   # facts: SkeletalMesh.skeleton (read) VERIFIED
    tries = []
    if skeleton is not None:
        def anim_pose():
            ext = getattr(unreal, "AnimPoseExtensions")
            pose = ext.get_reference_pose(skeleton)
            return len(ext.get_bone_names(pose))
        tries.append(("AnimPoseExtensions.get_bone_names(get_reference_pose(skeleton))", anim_pose))
    for how, fn in tries:
        try:
            n = int(fn())
            if n > 0:
                return n, how
        except Exception:
            continue
    return -1, "no Python call answered (the game logs the count at start)"


def describe_skeletal(object_path, route=""):
    """(entry, details, error) of a SkeletalMesh for the manifest: {"path", "route", "bones", "skeleton"}."""
    mesh = load(object_path)
    if mesh is None:
        return None, None, "could not load %s" % object_path
    cls = getattr(unreal, "SkeletalMesh", None)
    if cls is None or not isinstance(mesh, cls):
        return None, None, "%s is not a SkeletalMesh" % object_path
    n, how = bone_count(mesh)
    skeleton = getp(mesh, "skeleton", default=None, quiet=True)
    entry = {"path": object_path, "route": route, "bones": n, "skeleton": path_of(skeleton) if skeleton is not None else ""}
    return entry, {"bones_how": how}, None


def texture_summary(tex):
    """What her pictures came with, by the recipe's names (Color_, NormalGL_, ORM_): e.g. "colour yes, normal yes,
    ORM no (roughness and metal: the importer's defaults)". The FBX route carries no ORM picture (Blender's FBX
    writer has no channel-packed map), the glTF route all three."""
    names = [p.rsplit("/", 1)[-1].split(".", 1)[0] for p in tex]

    def has(prefix):
        return "yes" if any(nm.startswith(prefix) for nm in names) else "no"
    orm = has("ORM_")
    return "colour %s, normal %s, ORM %s%s" % (has("Color_"), has(config.KIT_DATA_TEXTURES[0][0]), orm,
                                              " (roughness and metal: the importer's defaults)" if orm == "no" else "")


def after_body_import(asset_id, folder, route, entry, details):
    """The PC helper's line for the body, and her data textures (normal, ORM) as data (sRGB off), as the kit's."""
    from . import cards
    from .ueutil import assets_in
    assets = assets_in(folder, recursive=True, rescan=True)
    tex = [a["object_path"] for a in assets if a["class"] == TEXTURE_CLASS]
    mis = [a["object_path"] for a in assets if a["class"] == MI_CLASS]
    n = entry.get("bones", -1)
    LOG.info("body %s: route %s made a SkeletalMesh with %s (%s); skeleton %s; %d textures (%s), %d materials (%s); %s"
             % (asset_id, route, ("%d bones" % n) if n > 0 else "bones unknown", entry["path"], entry.get("skeleton") or "?",
                len(tex), ", ".join(p.rsplit("/", 1)[-1].split(".", 1)[0] for p in tex) or "none", len(mis),
                ", ".join(p.rsplit("/", 1)[-1].split(".", 1)[0] for p in mis) or "none", texture_summary(tex)))
    LOG.info("body %s: bone count %s" % (asset_id, (details or {}).get("bones_how", "?")))
    LOG.info("body %s: in the folder: %s" % (asset_id, classes_summary(assets)))
    cards._kit_data_textures(asset_id, sorted(tex))
    mesh = load(entry["path"])
    if mesh is not None:
        try:
            unreal.EditorAssetLibrary.save_loaded_asset(mesh, True)    # facts: save_loaded_asset VERIFIED
        except Exception as exc:
            LOG.warn("save_loaded_asset(%s) failed: %s" % (entry["path"], exc))


def to_route_text(value):
    return to_str(value)
