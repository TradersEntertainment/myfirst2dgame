# -*- coding: utf-8 -*-
"""Pass K: the backdrop cards (SourceAssets/meshes/bkd/bkd_<street>_<layer>_<n>.glb -> config.BACKDROP_ROOT/<id>/).

A card is one flat quad whose glTF material shows the street picture by its own light (emissive texture,
base colour black, KHR_materials_emissive_strength; a house-row card cuts its picture's alpha out with
alphaMode MASK). The importer brings it in like every other mesh, into a folder of its own; after the
import this module logs what came with it (the line the PC helper looks for):

    backdrop card bkd_gurup_front_0: 2 textures (...), material emit_card (parent ...); wanted compression TC_BC7

THE FALLBACK (if the picture's own light does not come through Epic's importer: the card black, or lit
grey): in the editor's Python console (Output Log -> Python), no new build:

    import sunturn_setup.cards as c; c.use_unlit_cards()      # every card shows its picture through M_Sunturn_Card
    import sunturn_setup.cards as c; c.use_imported_cards()   # back to the importer's own material

use_unlit_cards gives every card a MaterialInstanceConstant MI_<id>_Card of the setup's unlit masked
material M_Sunturn_Card (materials.py "card": Picture x EmissiveFactor x EmissiveStrength -> emissive,
Picture.A -> opacity mask at 0.5) with the card's imported picture as Picture, and puts it on the card's
mesh (slot emit_card keeps its name, so the game's per-card nits still reach EmissiveStrength). Saved at
once.

A CARD WITH ITS OWN MATERIAL IS NEVER IMPORTED AGAIN (the PC's phase 1 round, 2026-12-02): a card that has an
MI_<id>_Card (made here, or by the PC's own 2K-picture repair) keeps it. An import empties the card's folder first
and puts the importer's emit_card with the GLB's own picture back on the mesh: the round's setup did that to the 17
chapter cards bkd_ch*, and six of them showed their older 1376 px paintings. The runner asks own_card_material()
before it imports a card and keeps the card as it is when the answer is a material (even with force=True; the log
says so). To import a changed card all the same: delete its MI_<id>_Card first, then run use_unlit_cards() again.
"""
from __future__ import annotations

import unreal

from . import config
from .log import LOG
from .ueutil import asset_exists, assets_in, getp, load, path_of, setp, to_str

TEXTURE_CLASS = "Texture2D"
MESH_CLASS = "StaticMesh"
CARD_MI_CLASS = "MaterialInstanceConstant"


def _card_folders():
    """{asset id: folder} of every card the importer brought in (from the folders under BACKDROP_ROOT)."""
    out = {}
    for a in assets_in(config.BACKDROP_ROOT, recursive=True, rescan=True):
        if a["class"] != MESH_CLASS:
            continue
        rest = a["package_name"][len(config.BACKDROP_ROOT) + 1:]
        aid = rest.split("/", 1)[0]
        if aid and aid not in out:
            out[aid] = "%s/%s" % (config.BACKDROP_ROOT, aid)
    return out


def _parts(folder):
    """(mesh path, [texture paths], [material instance paths]) inside one card folder."""
    mesh = ""
    tex = []
    mis = []
    for a in assets_in(folder, recursive=True, rescan=True):
        if a["class"] == MESH_CLASS and not mesh:
            mesh = a["object_path"]
        elif a["class"] == TEXTURE_CLASS:
            tex.append(a["object_path"])
        elif a["class"] == CARD_MI_CLASS:
            mis.append(a["object_path"])
    return mesh, sorted(tex), sorted(mis)


def _slot_materials(mesh):
    try:
        return list(mesh.get_editor_property("static_materials") or [])
    except Exception as exc:
        LOG.warn("static_materials of %s unreadable: %s" % (path_of(mesh), exc))
        return []


def card_material_name(asset_id):
    """The name of a card's own material (use_unlit_cards makes it in the card's folder): MI_<id>_Card."""
    return "MI_%s_Card" % asset_id


def card_materials():
    """{card id: object path} of every card material MI_<id>_Card anywhere under BACKDROP_ROOT (one registry listing;
    nothing is loaded)."""
    out = {}
    for a in assets_in(config.BACKDROP_ROOT, recursive=True, rescan=True):
        name = a["asset_name"]
        if a["class"] == CARD_MI_CLASS and name.startswith("MI_") and name.endswith("_Card") and len(name) > 8:
            out.setdefault(name[3:-5], a["object_path"])
    return out


def own_card_material(asset_id, mesh_paths, listed=None):
    """The object path of the card's own material MI_<id>_Card, or "" when it has none: one under BACKDROP_ROOT
    (listed: card_materials(), passed in by a caller that asks for several cards), else one on the slots of the card's
    mesh at any of mesh_paths (the manifest's entry, the import state's record), wherever that material lives."""
    found = (card_materials() if listed is None else listed).get(asset_id, "")
    if found:
        return found
    want = card_material_name(asset_id)
    for mesh_path in mesh_paths:
        mesh = load(mesh_path) if mesh_path and asset_exists(mesh_path) else None
        for sm in _slot_materials(mesh) if mesh is not None else []:
            mi = getp(sm, "material_interface", default=None, quiet=True)
            path = path_of(mi) if mi is not None else ""
            if path and path.rsplit("/", 1)[-1].split(".", 1)[0] == want:
                return path
    return ""


def card_mesh(asset_id):
    """The StaticMesh in the card's own folder (BACKDROP_ROOT/<id>/), or ""."""
    mesh, _tex, _mis = _parts("%s/%s" % (config.BACKDROP_ROOT, asset_id))
    return mesh


def after_import(asset_id, folder):
    """One log line per card after its import: textures, material, the compression the cards want."""
    mesh_path, tex, _mis = _parts(folder)
    mesh = load(mesh_path) if mesh_path else None
    mats = []
    for sm in _slot_materials(mesh) if mesh is not None else []:
        mi = getp(sm, "material_interface", default=None, quiet=True)
        parent = getp(mi, "parent", default=None, quiet=True) if mi is not None else None
        mats.append("%s (parent %s)" % (to_str(getp(sm, "material_slot_name", default="", quiet=True)),
                                        path_of(parent) or "?"))
    LOG.info("backdrop card %s: %d textures (%s), material %s; wanted compression %s (PC helper: confirm, "
             "not set by the setup)" % (asset_id, len(tex), ", ".join(p.rsplit("/", 1)[-1] for p in tex) or "none",
                                         ", ".join(mats) or "?", config.BACKDROP_TEXTURE_COMPRESSION))


def after_kit_import(asset_id, folder):
    """Stage 2: one log line per kit piece after its import (the line the PC helper looks for), the same reading as a
    card's: its textures and each slot's material with its parent (the glTF importer's lit material, never emissive):

        kit piece pk_post_full_a: 6 textures (...), materials opaque_iron (parent ...), opaque_bracket (parent ...); lit
    """
    mesh_path, tex, _mis = _parts(folder)
    mesh = load(mesh_path) if mesh_path else None
    mats = []
    for sm in _slot_materials(mesh) if mesh is not None else []:
        mi = getp(sm, "material_interface", default=None, quiet=True)
        parent = getp(mi, "parent", default=None, quiet=True) if mi is not None else None
        mats.append("%s (parent %s)" % (to_str(getp(sm, "material_slot_name", default="", quiet=True)),
                                        path_of(parent) or "?"))
    LOG.info("kit piece %s: %d textures (%s), materials %s; lit (base colour, normal, metallic-roughness)"
             % (asset_id, len(tex), ", ".join(p.rsplit("/", 1)[-1] for p in tex) or "none", ", ".join(mats) or "?"))
    _kit_data_textures(asset_id, tex)


def after_rework_import(asset_id, folder, set_name):
    """The rework's sets (combatfx in Gen/CombatFx, props in Gen/Props, the foes' and keepers' parts in Gen/Foes, the
    generated street and dungeon pieces in Gen/Env and Gen/Mem): one log line per asset after its import, the kit's
    reading (its textures, each slot's material with its parent), each emit_* slot marked as emissive with the
    EmissiveStrength it arrived with (the shell sets EmissiveFactor and EmissiveStrength per slot):

        combatfx pk_fx_slash_arc: 1 textures (...), materials emit_slash (parent ..., emissive, EmissiveStrength 8.0)
        props pk_prop_crate: 2 textures (...), materials opaque_wood (parent ...), opaque_iron (parent ...)
        env pk_ege_balcony: 3 textures (...), materials opaque (parent ...)

    A generated piece (props, env, mem: cozykit.ingest) brings the generator's normal and ORM pictures: data, read and
    logged as the kit's (`env textures pk_ege_balcony: pk_ege_balcony_opaque_normal (compression ..., srgb False ...)`);
    a code-built prop has none (`props textures pk_prop_barrel: no normal or ORM texture`).
    """
    mesh_path, tex, _mis = _parts(folder)
    mesh = load(mesh_path) if mesh_path else None
    mats = []
    for sm in _slot_materials(mesh) if mesh is not None else []:
        mi = getp(sm, "material_interface", default=None, quiet=True)
        parent = getp(mi, "parent", default=None, quiet=True) if mi is not None else None
        slot = to_str(getp(sm, "material_slot_name", default="", quiet=True))
        extra = ""
        if slot.startswith("emit_"):
            nits = None
            for p in (getp(mi, "scalar_parameter_values", default=None, quiet=True) or []) if mi is not None else []:
                info = getp(p, "parameter_info", default=None, quiet=True)
                if info is not None and to_str(getp(info, "name", default="", quiet=True)) == "EmissiveStrength":
                    nits = getp(p, "parameter_value", default=None, quiet=True)
            extra = ", emissive, EmissiveStrength %s" % ("?" if nits is None else ("%.1f" % float(nits)))
        mats.append("%s (parent %s%s)" % (slot, path_of(parent) or "?", extra))
    LOG.info("%s %s: %d textures (%s), materials %s"
             % (set_name, asset_id, len(tex), ", ".join(p.rsplit("/", 1)[-1] for p in tex) or "none",
                ", ".join(mats) or "?"))
    if set_name in config.FOES_SETS:
        # the generated creatures' parts carry their normal and ORM maps (cozykit.parts names them NormalGL_* and
        # ORM_* like the kit's): data, not colour
        _kit_data_textures(asset_id, tex, "foes")
        if mesh is not None:
            _foe_emissive_add(asset_id, mesh)
    elif set_name in config.PROPS_SETS + config.ENV_SETS + config.MEM_SETS:
        # the rework's generated pieces carry the generator's normal and ORM maps (cozykit.ingest's names)
        _kit_data_textures(asset_id, tex, set_name)


def _foe_emissive_add(asset_id, mesh):
    """Ruling 30 (docs/design/REWORK_2026_12.md): the hit's white-gold flash and the elders' tint reach a generated part
    through an emissive add that every part's material gets at import, driven by the shell's dynamic material instances
    (SunturnScenery.cpp ApplyPartLook: EmissiveFactor, EmissiveStrength, BaseColorFactor). The glTF importer's material
    instance already has the emissive factor; on each opaque slot (an emit_* slot keeps its own light) the factor is set
    to black, so the part shows nothing at rest, and the emissive picture, when the instance has that parameter, to the
    engine's white square, so the factor alone adds light. One log line per part (the PC round reports it):

        foes emissive add pk_foe_moth_body: opaque (EmissiveFactor black, EmissiveTexture white); ...
    """
    lib = unreal.MaterialEditingLibrary
    white = load(config.FOES_EMISSIVE_WHITE)
    parts = []
    for sm in _slot_materials(mesh):
        slot = to_str(getp(sm, "material_slot_name", default="", quiet=True))
        mi = getp(sm, "material_interface", default=None, quiet=True)
        if slot.startswith("emit_"):
            parts.append("%s (an emit slot: kept)" % slot)
            continue
        if mi is None or not isinstance(mi, unreal.MaterialInstanceConstant):
            parts.append("%s (not a material instance: no emissive add, the flash will not show)" % slot)
            continue
        try:
            vectors = [to_str(n) for n in (lib.get_vector_parameter_names(mi) or [])]
            textures = [to_str(n) for n in (lib.get_texture_parameter_names(mi) or [])]
        except Exception as exc:
            parts.append("%s (parameters unreadable: %s)" % (slot, exc))
            continue
        if config.FOES_EMISSIVE_FACTOR not in vectors:
            parts.append("%s (no %s: the flash will not show; vectors %s)" % (slot, config.FOES_EMISSIVE_FACTOR,
                                                                             ", ".join(vectors) or "none"))
            continue
        done = []
        try:
            lib.set_material_instance_vector_parameter_value(mi, config.FOES_EMISSIVE_FACTOR, unreal.LinearColor(0.0, 0.0, 0.0, 1.0))
            done.append("%s black" % config.FOES_EMISSIVE_FACTOR)
            if config.FOES_EMISSIVE_TEXTURE in textures and white is not None:
                lib.set_material_instance_texture_parameter_value(mi, config.FOES_EMISSIVE_TEXTURE, white)
                done.append("%s white" % config.FOES_EMISSIVE_TEXTURE)
            elif config.FOES_EMISSIVE_TEXTURE in textures:
                done.append("%s unchanged (%s not loadable)" % (config.FOES_EMISSIVE_TEXTURE, config.FOES_EMISSIVE_WHITE))
            lib.update_material_instance(mi)
            unreal.EditorAssetLibrary.save_loaded_asset(mi, False)
        except Exception as exc:
            parts.append("%s (failed: %s)" % (slot, exc))
            continue
        parts.append("%s (%s)" % (slot, ", ".join(done)))
    LOG.info("foes emissive add %s: %s" % (asset_id, "; ".join(parts) or "no slots"))


def _short(value):
    """An enum or a value as its member name ("TextureCompressionSettings.TC_NORMALMAP" and
    "<TextureCompressionSettings.TC_NORMALMAP: 1>" -> "TC_NORMALMAP")."""
    text = to_str(value).strip().strip("<>").split(":", 1)[0] if value is not None else ""
    return text.rsplit(".", 1)[-1] if text else "?"


def _kit_data_textures(asset_id, tex, label="kit"):
    """Stage 2: the normal and ORM pictures are data, not colour. Clears their sRGB (saved at once) and logs, per
    texture, the compression, sRGB and green flip as read back, beside the wanted values (the PC helper confirms):

        kit textures pk_post_full_a: NormalGL_... (compression TC_NORMALMAP, srgb False, flip_green True; wanted
        TC_NORMALMAP, srgb False, flip_green True), ORM_... (...)
    """
    parts = []
    for path in tex:
        name = path.rsplit("/", 1)[-1].split(".", 1)[0]
        want = None
        for prefix, comp, flip in config.KIT_DATA_TEXTURES:
            if name.startswith(prefix):
                want = (comp, flip)
        # the rework's generated pieces (cozykit.ingest): <asset id>_<slot>_normal, <asset id>_<slot>_orm
        for suffix, comp, flip in config.INGEST_DATA_TEXTURES:
            if want is None and name.endswith(suffix):
                want = (comp, flip)
        if want is None:
            continue
        t = load(path)
        if t is None:
            parts.append("%s (not loadable)" % name)
            continue
        changed = ""
        if getp(t, "srgb", default=None, quiet=True) is not False:
            if setp(t, "srgb", False, quiet=True):
                changed = " (srgb set False)"
                try:
                    unreal.EditorAssetLibrary.save_loaded_asset(t, False)
                except Exception as exc:
                    LOG.warn("save_loaded_asset(%s) failed: %s" % (path, exc))
            else:
                changed = " (srgb could not be set)"
        parts.append("%s (compression %s, srgb %s, flip_green %s%s; wanted %s, srgb False, flip_green %s)" % (
            name, _short(getp(t, "compression_settings", default=None, quiet=True)),
            _short(getp(t, "srgb", default=None, quiet=True)),
            _short(getp(t, "flip_green_channel", default=None, quiet=True)), changed, want[0], want[1]))
    LOG.info("%s textures %s: %s" % (label, asset_id, ", ".join(parts) or "no normal or ORM texture"))


def set_kit_normal_flip(flip):
    """The kit's normal-map fallback (PC helper, editor's Python console, no new build): if a close still shows the
    stone and the iron lit from below, the green channel of the GL normal maps is the wrong way round:

        import sunturn_setup.cards as c; c.set_kit_normal_flip(True)    # or False, to undo

    Sets flip_green_channel on every NormalGL_ texture under KIT_ROOT, saves it. Returns the number changed."""
    return _set_normal_flip(config.KIT_ROOT, "kit", flip)


def set_body_normal_flip(flip):
    """The same fallback for the heroine's body (body stage 2): her NormalGL_ picture is OpenGL-green as the kit's,
    and the FBX route (tried first) does not flip it on import. If her coat and leather look lit from below:

        import sunturn_setup.cards as c; c.set_body_normal_flip(True)   # or False, to undo

    Sets flip_green_channel on every NormalGL_ texture under BODY_ROOT, saves it. Returns the number changed."""
    return _set_normal_flip(config.BODY_ROOT, "body", flip)


def _set_normal_flip(root, label, flip):
    done = 0
    for a in assets_in(root, recursive=True, rescan=True):
        if a["class"] != TEXTURE_CLASS or not a["asset_name"].startswith(config.KIT_DATA_TEXTURES[0][0]):
            continue
        t = load(a["object_path"])
        if t is None or not setp(t, "flip_green_channel", bool(flip)):
            LOG.error("%s texture %s: flip_green_channel not set" % (label, a["object_path"]))
            continue
        try:
            unreal.EditorAssetLibrary.save_loaded_asset(t, False)
        except Exception as exc:
            LOG.warn("save_loaded_asset(%s) failed: %s" % (a["object_path"], exc))
        done += 1
    LOG.info("%s normal maps: %d set to flip_green_channel %s" % (label, done, bool(flip)))
    return done


def _card_material():
    path = "%s/M_Sunturn_Card.M_Sunturn_Card" % config.MATERIALS_ROOT
    mat = load(path) if asset_exists(path) else None
    if mat is None:
        LOG.error("M_Sunturn_Card is missing: run the setup first (import sunturn_setup; sunturn_setup.run())")
    return mat


def _set_mesh_material(mesh, mi):
    arr = _slot_materials(mesh)
    if not arr:
        return False
    for sm in arr:
        setp(sm, "material_interface", mi)
    try:
        mesh.set_editor_property("static_materials", arr)
    except Exception as exc:
        LOG.error("static_materials of %s not written: %s" % (path_of(mesh), exc))
        return False
    try:
        unreal.EditorAssetLibrary.save_loaded_asset(mesh, False)
    except Exception as exc:
        LOG.warn("save_loaded_asset(%s) failed: %s" % (path_of(mesh), exc))
    return True


def use_unlit_cards():
    """The fallback: every card shows its picture through M_Sunturn_Card. Returns the number of cards switched."""
    parent = _card_material()
    if parent is None:
        return 0
    mel = unreal.MaterialEditingLibrary
    done = 0
    for aid, folder in sorted(_card_folders().items()):
        mesh_path, tex, _mis = _parts(folder)
        mesh = load(mesh_path) if mesh_path else None
        picture = load(tex[0]) if tex else None
        if mesh is None or picture is None:
            LOG.error("backdrop card %s: no mesh or no picture in %s" % (aid, folder))
            continue
        name = card_material_name(aid)
        mi_path = "%s/%s.%s" % (folder, name, name)
        mi = load(mi_path) if asset_exists(mi_path) else None
        if mi is None:
            tools = unreal.AssetToolsHelpers.get_asset_tools()
            mi = tools.create_asset(name, folder, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        if mi is None:
            LOG.error("backdrop card %s: %s could not be created" % (aid, mi_path))
            continue
        mel.set_material_instance_parent(mi, parent)
        mel.set_material_instance_texture_parameter_value(mi, "Picture", picture)
        mel.update_material_instance(mi)
        try:
            unreal.EditorAssetLibrary.save_loaded_asset(mi, False)
        except Exception as exc:
            LOG.warn("save_loaded_asset(%s) failed: %s" % (mi_path, exc))
        if _set_mesh_material(mesh, mi):
            done += 1
            LOG.info("backdrop card %s: unlit fallback %s (Picture = %s)" % (aid, path_of(mi), path_of(picture)))
    LOG.info("backdrop cards: %d switched to M_Sunturn_Card (the fallback); the game needs no new build" % done)
    return done


def use_imported_cards():
    """Back to the importer's own material on every card. Returns the number of cards switched back."""
    done = 0
    for aid, folder in sorted(_card_folders().items()):
        mesh_path, _tex, mis = _parts(folder)
        mesh = load(mesh_path) if mesh_path else None
        own = [p for p in mis if not p.rsplit("/", 1)[-1].startswith(card_material_name(aid) + ".")]
        mi = load(own[0]) if own else None
        if mesh is None or mi is None:
            LOG.error("backdrop card %s: the importer's material is not in %s (re-import with sunturn_setup.run(force=True))"
                      % (aid, folder))
            continue
        if _set_mesh_material(mesh, mi):
            done += 1
            LOG.info("backdrop card %s: back to %s" % (aid, path_of(mi)))
    LOG.info("backdrop cards: %d back on the importer's material" % done)
    return done
