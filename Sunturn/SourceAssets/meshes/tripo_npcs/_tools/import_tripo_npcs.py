"""Unreal import of the fitted townspeople (run INSIDE the editor: -ExecutePythonScript, off-screen).

Reads ../manifest.json (npcs.<id>.fitted = the fitted GLB's file name in ../), imports each into
/Game/Sunturn/Gen/TripoNpcs/<id>/ (that folder only: emptied first), switches collision and Nanite off, sets the
normal / ORM pictures as data, checks LOD0 against the GLB's own triangle count, and points
meshes.<id> of Content/Sunturn/Data/gen_manifest.json at the new mesh.  The game's manifest keeps its layout
(indent 2, its line ends) and is written through a temporary file.  Result: ../_work/ue_import_result.json.

Environment: SUNTURN_TRIPO_NPCS_ONLY = "pk_npc_ege,pk_npc_kap" narrows the list (empty: all with a fitted file).
"""
import json
import math
import os
import re
import struct
import traceback

import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
ROUND_DIR = os.path.dirname(HERE)
ROUND_MANIFEST = os.path.join(ROUND_DIR, "manifest.json")
RESULT_PATH = os.path.join(ROUND_DIR, "_work", "ue_import_result.json")
CONTENT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir())
GEN_MANIFEST = os.path.join(CONTENT_DIR, "Sunturn", "Data", "gen_manifest.json")
DEST_ROOT = "/Game/Sunturn/Gen/TripoNpcs"
ID_RE = re.compile(r"^pk_npc_[a-z0-9]{3}$")
eal = unreal.EditorAssetLibrary


def say(msg):
    unreal.log("[tripo_npcs] " + msg)


def glb_triangles(path):
    with open(path, "rb") as fh:
        data = fh.read()
    if data[:4] != b"glTF":
        raise RuntimeError("%s is not a GLB file" % os.path.basename(path))
    length = struct.unpack_from("<I", data, 12)[0]
    js = json.loads(data[20:20 + length].decode("utf-8"))
    tris = 0
    for mesh in js.get("meshes", []):
        for prim in mesh.get("primitives", []):
            if "indices" in prim:
                tris += js["accessors"][prim["indices"]]["count"] // 3
            else:
                tris += js["accessors"][prim["attributes"]["POSITION"]]["count"] // 3
    return tris


def write_json_atomic(path, data, crlf=False, indent=2, final_newline=True):
    text = json.dumps(data, indent=indent, ensure_ascii=False, allow_nan=False)
    if final_newline:
        text += "\n"
    if crlf:
        text = text.replace("\r\n", "\n").replace("\n", "\r\n")
    tmp = path + ".tmp"
    with open(tmp, "w", encoding="utf-8", newline="") as fh:
        fh.write(text)
    os.replace(tmp, path)


def fix_mesh(mesh):
    sub = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    if sub is None:
        raise RuntimeError("no StaticMeshEditorSubsystem: run in the editor (-ExecutePythonScript), not as a commandlet")
    notes = []
    try:
        sub.remove_collisions(mesh)
    except Exception as exc:
        notes.append("remove_collisions failed: %s" % exc)
    nanite = sub.get_nanite_settings(mesh)
    was = bool(nanite.get_editor_property("enabled"))
    if was:
        nanite.set_editor_property("enabled", False)
        sub.set_nanite_settings(mesh, nanite, True)
    if bool(sub.get_nanite_settings(mesh).get_editor_property("enabled")):
        raise RuntimeError("Nanite is still on")
    notes.append("nanite was %s -> off" % ("on" if was else "off"))
    return notes


def fix_textures(folder):
    out = {}
    for path in eal.list_assets(folder, recursive=True, include_folder=False):
        data = unreal.EditorAssetLibrary.find_asset_data(path)
        if str(data.get_editor_property("asset_class_path").get_editor_property("asset_name")) != "Texture2D":
            continue
        name = str(data.get_editor_property("asset_name"))
        tex = unreal.load_asset(path)
        want = None
        if name.startswith("NormalGL_"):
            want = {"compression_settings": unreal.TextureCompressionSettings.TC_NORMALMAP, "srgb": False,
                    "flip_green_channel": True}
        elif name.startswith("ORM_") or name.endswith("_ORM"):
            want = {"compression_settings": unreal.TextureCompressionSettings.TC_MASKS, "srgb": False}
        changed = []
        if want:
            for key, value in want.items():
                if tex.get_editor_property(key) != value:
                    tex.set_editor_property(key, value)
                    changed.append(key)
            if changed:
                # set_editor_property already sends the edit notifications (Texture2D has no post_edit_change)
                eal.save_loaded_asset(tex, False)
        out[name] = {"changed": changed, "compression_settings": str(tex.get_editor_property("compression_settings")),
                     "srgb": bool(tex.get_editor_property("srgb"))}
    return out


def describe(mesh):
    b = mesh.get_bounds()
    o = b.get_editor_property("origin")
    e = b.get_editor_property("box_extent")
    vals = (o.x, o.y, o.z, e.x, e.y, e.z)
    if not all(math.isfinite(float(v)) for v in vals) or min(e.x, e.y, e.z) <= 0:
        raise RuntimeError("bounds not finite or empty")
    bounds = [round(o.x - e.x, 1), round(o.y - e.y, 1), round(o.z - e.z, 1),
              round(o.x + e.x, 1), round(o.y + e.y, 1), round(o.z + e.z, 1)]
    slots = []
    for i, sm in enumerate(mesh.get_editor_property("static_materials") or []):
        name = str(sm.get_editor_property("material_slot_name"))
        slots.append(name if name and name != "None" else "slot%d" % i)
    return {"path": mesh.get_path_name(), "slots": slots, "bounds_cm": bounds}


def main():
    result = {"ok": False, "imported": {}, "errors": []}
    try:
        with open(ROUND_MANIFEST, encoding="utf-8") as fh:
            man = json.load(fh)
        only = [x.strip() for x in os.environ.get("SUNTURN_TRIPO_NPCS_ONLY", "").split(",") if x.strip()]
        jobs = []
        for npc_id, npc in sorted((man.get("npcs") or {}).items()):
            if not ID_RE.match(npc_id) or not npc.get("fitted"):
                continue
            if only and npc_id not in only:
                continue
            glb = os.path.join(ROUND_DIR, npc["fitted"])
            if not os.path.isfile(glb):
                raise RuntimeError("%s: fitted file missing: %s" % (npc_id, npc["fitted"]))
            jobs.append((npc_id, glb, glb_triangles(glb)))
        unknown = [x for x in only if x not in [j[0] for j in jobs]]
        if unknown:
            raise RuntimeError("unknown or unfitted id(s): %s" % ", ".join(unknown))
        with open(GEN_MANIFEST, "rb") as fh:
            raw = fh.read()
        crlf = b"\r\n" in raw
        gen = json.loads(raw.decode("utf-8-sig"))
        for npc_id, glb, want_tris in jobs:
            dest = "%s/%s" % (DEST_ROOT, npc_id)
            if not dest.startswith(DEST_ROOT + "/"):
                raise RuntimeError("refusing to clear %s" % dest)
            if eal.does_directory_exist(dest):
                eal.delete_directory(dest)
            task = unreal.AssetImportTask()
            task.set_editor_property("filename", glb)
            task.set_editor_property("destination_path", dest)
            task.set_editor_property("automated", True)
            task.set_editor_property("replace_existing", True)
            task.set_editor_property("replace_existing_settings", True)
            task.set_editor_property("save", True)
            unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
            mesh = None
            for path in eal.list_assets(dest, recursive=True, include_folder=False):
                asset = unreal.load_asset(path)
                if isinstance(asset, unreal.StaticMesh):
                    mesh = asset
                    break
            if mesh is None:
                raise RuntimeError("%s: the import left no StaticMesh" % npc_id)
            notes = fix_mesh(mesh)
            if eal.save_loaded_asset(mesh, False) is False:
                raise RuntimeError("%s: the mesh could not be saved" % npc_id)
            textures = fix_textures(dest)
            entry = describe(mesh)
            tris = int(mesh.get_num_triangles(0))
            if abs(tris - want_tris) > max(50, want_tris // 100):
                raise RuntimeError("%s: LOD0 has %d triangles, the GLB %d" % (npc_id, tris, want_tris))
            gen.setdefault("meshes", {})[npc_id] = entry
            result["imported"][npc_id] = {"entry": entry, "triangles_lod0": tris, "triangles_glb": want_tris,
                                          "notes": notes, "textures": textures}
            say("OK %s -> %s tris=%d" % (npc_id, entry["path"], tris))
        write_json_atomic(GEN_MANIFEST, gen, crlf=crlf, final_newline=raw.endswith(b"\n"))
        result["ok"] = True
    except Exception as exc:
        result["errors"].append(str(exc))
        result["trace"] = traceback.format_exc()
        unreal.log_error("[tripo_npcs] FAILED: %s" % exc)
    os.makedirs(os.path.dirname(RESULT_PATH), exist_ok=True)
    write_json_atomic(RESULT_PATH, result)
    say("COMPLETE ok=%s imported=%s errors=%d" % (result["ok"], sorted(result["imported"]), len(result["errors"])))


main()
