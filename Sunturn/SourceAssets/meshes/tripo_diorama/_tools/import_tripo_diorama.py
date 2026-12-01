# -*- coding: utf-8 -*-
"""Import the generated (Tripo) hero-building halves of the living dioramas into Unreal and point the
game's slots pk_dio_<cc>_L / pk_dio_<cc>_R at them.  The meshes keep the generator's own PBR materials
(base colour, normal, ORM textures at their native size): nothing is re-routed to a project master.

Run it in the editor, off-screen (use _tools\\ue_silent.ps1 -Mode import, which adds the watchdog):

  $env:SUNTURN_SETUP_DISABLE = '1'
  & "D:\\Epic Games\\UE_5.8\\Engine\\Binaries\\Win64\\UnrealEditor-Cmd.exe" "C:\\Sunturn\\Sunturn\\Sunturn.uproject" `
      -ExecutePythonScript="C:\\Sunturn\\Sunturn\\SourceAssets\\meshes\\tripo_diorama\\_tools\\import_tripo_diorama.py" `
      -nop4 -nosplash -unattended -nosound -RenderOffScreen

(Not as a -run=pythonscript commandlet: that has no StaticMeshEditorSubsystem, so Nanite cannot be
switched off there and the game would draw the coarse Nanite fallback mesh; every building fails
there, with that as its error.)  The log is Saved\\Logs\\Sunturn.log; nothing is printed to stdout in
this mode.

What it reads
  SUNTURN_TRIPO_DIORAMA_JOBS  (optional) path of a JSON job file:
        {"jobs": [{"slot": "pk_dio_ege", "L": "C:/.../pk_dio_ege_L.glb", "R": "C:/.../pk_dio_ege_R.glb"}]}
        It imports into /Game/Sunturn/Gen/TripoDiorama.  A trial that must stay out of that folder says
        "test": true beside "jobs" and goes to /Game/Sunturn/Gen/TripoDioramaTest; the slots then show the
        trial meshes.  "dest_root" may be written out, but only as the root that belongs to the run.
  Without it: every building of ..\\manifest.json that has "halves" on record.
  SUNTURN_TRIPO_DIORAMA_ONLY  (optional) ids, comma separated: only these buildings (or jobs).

Before anything is deleted or imported the whole list is checked: each slot is pk_dio_ plus three of
a-z 0-9, both GLBs of each building are there and whole, the destination root is one of the two above,
every id of the filter is known, the game's manifest and the backup can be read.  One thing wrong:
nothing is touched and the result says ok = false.

What it writes
  /Game/Sunturn/Gen/TripoDiorama/<slot>_<L|R>/...        the meshes, materials and textures
  Content/Sunturn/Data/gen_manifest.json                 meshes.<slot>_L / <slot>_R now name the new meshes
  ..\\_work\\ue_import_result.json                         what was imported, read back from the editor,
                                                         and what was refused or failed
  ..\\_work\\gen_manifest_before_tripo_diorama.json        the entries this script replaced the first time
                                                         (restore_standins.py puts them back)

Per mesh it follows the project's own importer (Content/Python/sunturn_setup): default Interchange glTF
stack, then no collision, Nanite off (so LOD0 is the real mesh and no material needs the Nanite usage
flag), the instanced-mesh usage on the material instances, data textures as data (NormalGL_ = normal
map with the green channel flipped, ORM_ / _ORM = linear masks).  The R half is then pointed at the L
half's materials, so the two halves share one set of textures.

One building is one step.  Both halves are imported, fixed and held against their source files (LOD0
has the triangles of the GLB, the bounds are real, Nanite is off, the texture settings are in); only
when both passed are meshes.<slot>_L and meshes.<slot>_R switched, together.  A building that fails is
reported ("failed" in the result) and the others carry on.  So that the game's manifest does not name
an asset this script deleted, a slot whose entries point into the folders a re-import is about to
empty is put on its backed-up stand-ins first (as far as their .uasset files exist) and stays there
if the import fails; the manifest is written after every building, not only at the end.
"""
import json
import math
import os
import re
import struct
import sys
import time
import traceback

import unreal

try:
    HERE = os.path.dirname(os.path.abspath(__file__))
except NameError:               # some ways of running a script in the editor do not define __file__
    HERE = r"C:\Sunturn\Sunturn\SourceAssets\meshes\tripo_diorama\_tools"
ROUND_DIR = os.path.dirname(HERE)
ROUND_MANIFEST = os.path.join(ROUND_DIR, "manifest.json")
WORK_DIR = os.path.join(ROUND_DIR, "_work")
RESULT_PATH = os.path.join(WORK_DIR, "ue_import_result.json")
BACKUP_PATH = os.path.join(WORK_DIR, "gen_manifest_before_tripo_diorama.json")
CONTENT_DIR = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir())
GEN_MANIFEST = os.path.join(CONTENT_DIR, "Sunturn", "Data", "gen_manifest.json")
DEFAULT_DEST_ROOT = "/Game/Sunturn/Gen/TripoDiorama"
TEST_DEST_ROOT = "/Game/Sunturn/Gen/TripoDioramaTest"      # only for a job file that says "test": true
SLOT_RE = re.compile(r"^pk_dio_[a-z0-9]{3}$")
SLOT_KEY_RE = re.compile(r"^pk_dio_[a-z0-9]{3}_[LR]$")     # the slots' keys in the game's manifest
RESULT = {}                     # filled by main(); the last lines of this file write it whatever happens

eal = unreal.EditorAssetLibrary


def say(msg):
    unreal.log("[tripo_diorama] %s" % msg)


def warn(msg):
    unreal.log_warning("[tripo_diorama] %s" % msg)


def read_bytes(path):
    with open(path, "rb") as fh:
        return fh.read()


def parse_json(raw, strict=False):
    """JSON bytes as data (a byte order mark is tolerated).  strict: NaN and Infinity are an error, as
    they are for the game's reader."""
    def refuse(token):
        raise ValueError("%s is not JSON" % token)
    return json.loads(raw.decode("utf-8-sig"), parse_constant=refuse if strict else None)


def read_json(path, strict=False):
    return parse_json(read_bytes(path), strict)


def json_layout(raw):
    """How JSON bytes lie on disk, so a rewrite keeps it: (indent, line end, final line end, ASCII only)."""
    if raw.startswith(b"\xef\xbb\xbf"):
        raw = raw[3:]
    found = re.match(rb"\s*[\[{][ \t]*\r?\n([ \t]+)\S", raw)
    return (found.group(1).decode("ascii") if found else 2, "\r\n" if b"\r\n" in raw else "\n",
            raw.endswith(b"\n"), raw.isascii())


def json_bytes(data, layout=None):
    """Strict JSON as bytes.  NaN and Infinity raise here, before any file is touched: the game's reader
    refuses a whole file for one of them.  layout: from json_layout(); without it indent 2 and the
    platform's line ends, as this script always wrote."""
    indent, line_end, final, ascii_only = layout or (2, os.linesep, False, False)
    text = json.dumps(data, indent=indent, ensure_ascii=ascii_only, allow_nan=False)
    return (text + ("\n" if final else "")).replace("\n", line_end).encode("utf-8")


def write_file(path, payload):
    """Bytes onto the disk through a temporary file and os.replace: a stopped run leaves the old file whole."""
    os.makedirs(os.path.dirname(path), exist_ok=True)
    tmp = path + ".tmp"
    with open(tmp, "wb") as fh:
        fh.write(payload)
        fh.flush()
        try:
            os.fsync(fh.fileno())
        except OSError:
            pass
    for attempt in range(4):
        try:
            os.replace(tmp, path)
            return
        except OSError:             # a virus scanner or a viewer can hold the target for a moment
            if attempt == 3:
                try:
                    os.remove(tmp)
                except OSError:
                    pass
                raise
            time.sleep(0.2 * (attempt + 1))


def write_json(path, data, layout=None):
    write_file(path, json_bytes(data, layout))


def write_result(result):
    """The result file is always written: a number that is not finite goes in as text."""
    def plain(value):
        if isinstance(value, dict):
            return {str(k): plain(v) for k, v in value.items()}
        if isinstance(value, (list, tuple, set)):
            return [plain(v) for v in value]
        if isinstance(value, float) and not math.isfinite(value):
            return str(value)
        return value if isinstance(value, (str, int, float, bool, type(None))) else str(value)
    write_json(RESULT_PATH, plain(result))


def asset_file(object_path):
    """The .uasset behind /Game/<package path>.<object name> ("" when it is not project content)."""
    package = str(object_path or "").split(".", 1)[0]
    if not package.startswith("/Game/") or package.endswith("/"):
        return ""
    return os.path.join(CONTENT_DIR, *package[len("/Game/"):].split("/")) + ".uasset"


def asset_on_disk(entry):
    """True when a manifest entry names a .uasset that is in the project's Content folder."""
    path = asset_file(entry.get("path")) if isinstance(entry, dict) else ""
    return bool(path) and os.path.isfile(path)


def under(path, folder):
    """True when an object path lies inside a content folder (Unreal paths do not mind case)."""
    return str(path or "").lower().startswith(folder.lower() + "/")


def ours(path):
    """True for an asset under one of the two roots this script imports into."""
    return under(path, DEFAULT_DEST_ROOT) or under(path, TEST_DEST_ROOT)


def glb_triangles(path):
    """Triangles of a GLB, counted in its JSON chunk: over the mesh primitives, the indices accessor's
    count / 3 (the vertex count / 3 where a primitive has no indices).  Raises ValueError with the reason
    when the file is not a whole GLB of triangle lists."""
    size = os.path.getsize(path)
    with open(path, "rb") as fh:
        head = fh.read(20)
        if head[:4] != b"glTF":
            raise ValueError("it does not start with the bytes 'glTF'")
        if len(head) < 20:
            raise ValueError("it ends inside its header")
        _version, length = struct.unpack("<II", head[4:12])
        chunk_len, chunk_type = struct.unpack("<I4s", head[12:20])
        if length != size:
            raise ValueError("its header says %d bytes, the file has %d (cut off?)" % (length, size))
        if chunk_type != b"JSON" or chunk_len > size - 20:
            raise ValueError("its first chunk is not a whole JSON chunk")
        try:
            js = json.loads(fh.read(chunk_len).decode("utf-8"))
        except ValueError as exc:
            raise ValueError("its JSON chunk cannot be read (%s)" % exc)
    try:
        accessors = js.get("accessors") or []
        tris = 0
        for mesh in js.get("meshes") or []:
            for prim in mesh.get("primitives") or []:
                if prim.get("mode", 4) != 4:
                    raise ValueError("it has a primitive that is not a triangle list (mode %s)" % prim.get("mode"))
                which = prim["indices"] if "indices" in prim else prim["attributes"]["POSITION"]
                tris += int(accessors[which]["count"]) // 3
    except (AttributeError, IndexError, KeyError, TypeError) as exc:
        raise ValueError("its JSON chunk is not a glTF scene (%s: %s)" % (type(exc).__name__, exc))
    return tris


def load_jobs():
    """What this run is asked to do: {"mode", "test", "dest_root", "jobs", "skipped", "problems"}.

    Only the job file or the round's manifest is read here; check_jobs() looks at the rest.  "problems"
    holds what is wrong with the request itself."""
    only = [s for s in re.split(r"[,;\s]+", os.environ.get("SUNTURN_TRIPO_DIORAMA_ONLY", "")) if s]
    plan = {"mode": "manifest", "test": False, "dest_root": DEFAULT_DEST_ROOT, "jobs": [], "skipped": [],
            "problems": []}
    problems = plan["problems"]
    known = set()                   # every name the filter may use
    job_file = os.environ.get("SUNTURN_TRIPO_DIORAMA_JOBS", "").strip()
    if job_file:
        plan["mode"] = "job file"
        try:
            data = read_json(job_file)
        except Exception as exc:
            problems.append("job file %s cannot be read: %s" % (job_file, exc))
            return plan
        if not isinstance(data, dict) or not isinstance(data.get("jobs"), list):
            problems.append('job file %s: it has to be {"jobs": [...]}' % job_file)
            return plan
        test = data.get("test", False)
        if not isinstance(test, bool):
            problems.append('job file %s: "test" has to be true or false, not %r' % (job_file, test))
        plan["test"] = test is True
        plan["dest_root"] = data.get("dest_root") or (TEST_DEST_ROOT if plan["test"] else DEFAULT_DEST_ROOT)
        for n, job in enumerate(data["jobs"], 1):
            if not isinstance(job, dict) or not all(isinstance(job.get(k), str) and job[k] for k in ("slot", "L", "R")):
                problems.append('job file %s: job %d needs "slot", "L" and "R" as text' % (job_file, n))
                continue
            known.add(job["slot"])
            if not only or job["slot"] in only:
                plan["jobs"].append({"slot": job["slot"], "L": job["L"], "R": job["R"],
                                     "recorded_L": job.get("tris_L"), "recorded_R": job.get("tris_R")})
    else:
        try:
            buildings = read_json(ROUND_MANIFEST).get("buildings") or {}
            if not isinstance(buildings, dict):
                raise ValueError('"buildings" is not an object')
        except Exception as exc:
            problems.append("%s cannot be read: %s" % (ROUND_MANIFEST, exc))
            return plan
        for bid, b in sorted(buildings.items()):
            slot = b.get("slot", bid) if isinstance(b, dict) else None
            if not isinstance(slot, str):
                problems.append("%s: manifest.json has no usable record of it" % bid)
                continue
            known.update((bid, slot))
            if only and bid not in only and slot not in only:
                continue
            halves = b.get("halves") if isinstance(b.get("halves"), dict) else {}
            job = {"slot": slot}
            for side in ("L", "R"):
                half = halves.get(side) if isinstance(halves.get(side), dict) else {}
                name = half.get("file")
                job[side] = os.path.join(ROUND_DIR, name) if isinstance(name, str) and name else ""
                job["recorded_" + side] = half.get("triangles")
            if job["L"] or job["R"]:
                plan["jobs"].append(job)
            elif only:
                problems.append("%s: the filter names it, but manifest.json has no halves on record for it" % bid)
            else:
                plan["skipped"].append(bid)
                say("skip %s: manifest.json has no halves on record for it yet" % bid)
    unknown = [name for name in only if name not in known]
    if unknown:
        problems.append("the filter names what this run does not know: %s (known: %s)"
                        % (", ".join(unknown), ", ".join(sorted(known)) or "nothing"))
    return plan


def check_jobs(plan):
    """Everything that can be known before the first delete.  Returns the problems; with one of them
    nothing may be touched.  On the way each job gets tris_L / tris_R, counted in its GLBs."""
    problems = list(plan["problems"])
    want_root = TEST_DEST_ROOT if plan["test"] else DEFAULT_DEST_ROOT
    if plan["dest_root"] != want_root:
        problems.append("destination root %r is refused: %s imports into %s and nowhere else"
                        % (plan["dest_root"], 'a job file with "test": true' if plan["test"] else "this run", want_root))
    seen = set()
    for job in plan["jobs"]:
        slot = job["slot"]
        if not SLOT_RE.fullmatch(slot):
            problems.append("%r is not a diorama slot (pk_dio_ and three of a-z 0-9)" % slot)
        if slot in seen:
            problems.append("%s is listed twice" % slot)
        seen.add(slot)
        for side in ("L", "R"):
            glb = job[side]
            try:
                if not glb or not os.path.isfile(glb):
                    raise ValueError("the file is not there")
                job["tris_" + side] = glb_triangles(glb)
                if job["tris_" + side] <= 0:
                    raise ValueError("it holds no triangle")
            except (ValueError, OSError) as exc:
                problems.append("%s_%s: source %s cannot be used: %s" % (slot, side, glb or "(none on record)", exc))
        if job["L"] and os.path.normcase(os.path.abspath(job["L"])) == os.path.normcase(os.path.abspath(job["R"] or "?")):
            problems.append("%s: L and R are the same file" % slot)
    return problems


def assets_under(folder):
    """[(object_path, class_name, asset_name)] of everything under a content folder."""
    out = []
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    try:
        registry.scan_paths_synchronous([folder], True)
    except Exception:
        pass
    for path in eal.list_assets(folder, recursive=True, include_folder=False) or []:
        obj_path = str(path)
        obj = unreal.load_asset(obj_path)
        if obj is None:
            continue
        out.append((obj.get_path_name(), obj.get_class().get_name(), obj.get_name()))
    return out


def clear_folder(folder):
    """Empty a destination folder. Returns True when nothing is left in it.

    It matters: importing a GLB into a folder that still holds a material or texture of the same name
    keeps the OLD material / texture and only rebuilds the mesh (Interchange reuses existing assets),
    so a second version of a building would wear the first version's pictures.

    Only <root>/pk_dio_<cc>_<L|R> under one of this script's two roots is ever emptied; check_jobs() has
    made sure of that before, and this is the same test again right where the delete is."""
    root, _, name = folder.rpartition("/")
    if root not in (DEFAULT_DEST_ROOT, TEST_DEST_ROOT) or not SLOT_KEY_RE.fullmatch(name):
        raise RuntimeError("refusing to empty %s: it is not a slot folder of this set" % folder)
    if not eal.does_directory_exist(folder):
        return True
    try:
        eal.delete_directory(folder)
    except Exception as exc:
        warn("could not clear %s: %s" % (folder, exc))
    left = assets_under(folder)
    if left:
        warn("%s still holds %d assets after the delete" % (folder, len(left)))
    return not left


def fresh_folder(folder):
    """The folder itself when it could be emptied, else the first free <folder>_vN."""
    if clear_folder(folder):
        return folder
    for n in range(2, 50):
        cand = "%s_v%d" % (folder, n)
        if not eal.does_directory_exist(cand) or not assets_under(cand):
            warn("importing into %s instead" % cand)
            return cand
    raise RuntimeError("no free folder next to %s" % folder)


def import_glb(glb, dest):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", glb)
    task.set_editor_property("destination_path", dest)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("replace_existing_settings", True)
    task.set_editor_property("save", True)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    return [str(p) for p in (task.get_editor_property("imported_object_paths") or [])]


def fix_mesh(mesh):
    """No collision, Nanite off. Returns notes; raises when Nanite is not shown to be off.

    Nanite must be off: the glTF parent materials are engine content without the Nanite usage flag, so
    the engine refuses the Nanite proxy and draws the coarse Nanite FALLBACK mesh as LOD0 (a 46,000
    triangle half came out as 9,000).  The StaticMeshEditorSubsystem exists only in the editor proper
    (-ExecutePythonScript), not in the -run=pythonscript commandlet; without it the building fails
    here.  The triangle check is in check_half(): LOD0 against the count read from the GLB.
    """
    notes = []
    name = mesh.get_name()
    sub = None
    why = ""
    try:
        sub = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    except Exception as exc:
        why = " (%s)" % exc
    if sub is None:
        raise RuntimeError("%s: NO StaticMeshEditorSubsystem%s, so Nanite cannot be switched off; run the import "
                           "in the editor (-ExecutePythonScript), not as a commandlet" % (name, why))
    try:
        sub.remove_collisions(mesh)
    except Exception as exc:
        notes.append("remove_collisions failed: %s" % exc)
    try:
        nanite = sub.get_nanite_settings(mesh)
        was = bool(nanite.get_editor_property("enabled"))
        if was:
            nanite.set_editor_property("enabled", False)
            sub.set_nanite_settings(mesh, nanite, True)
        still = bool(sub.get_nanite_settings(mesh).get_editor_property("enabled"))     # read back from the mesh
    except Exception as exc:
        raise RuntimeError("%s: Nanite could not be switched off: %s" % (name, exc))
    if still:
        raise RuntimeError("%s: Nanite is still on after it was switched off" % name)
    notes.append("nanite was %s -> off" % ("on" if was else "off"))
    return notes


ISM_USAGE_BIT = 1 << 7     # EMaterialUsage::MATUSAGE_InstancedStaticMeshes (as in sunturn_setup.importer)


def allow_instancing(mi):
    """The glTF parents are engine content without the instanced-mesh usage; give the instance its own."""
    # Kept on purpose: it is harmless, and the halves keep working if a later draw path instances them.
    try:
        bpo = mi.get_editor_property("base_property_overrides")
        mask = int(bpo.get_editor_property("override_usage_flags"))
        flags = int(bpo.get_editor_property("usage_flags"))
        if (mask & ISM_USAGE_BIT) and (flags & ISM_USAGE_BIT):
            return "instancing usage already set"
        bpo.set_editor_property("override_usage_flags", mask | ISM_USAGE_BIT)
        bpo.set_editor_property("usage_flags", flags | ISM_USAGE_BIT)
        mi.set_editor_property("base_property_overrides", bpo)
        unreal.MaterialEditingLibrary.update_material_instance(mi)
        return "instancing usage set"
    except Exception as exc:
        return "instancing usage not set: %s" % exc


def fix_textures(folder):
    """Data pictures are data. Returns {name: settings read back}; "failed" in one of them names what
    could not be applied (the caller fails the building for it)."""
    out = {}
    for path, cls, name in assets_under(folder):
        if cls != "Texture2D":
            continue
        tex = unreal.load_asset(path)
        want = None
        if name.startswith("NormalGL_"):
            want = {"compression_settings": unreal.TextureCompressionSettings.TC_NORMALMAP, "srgb": False,
                    "flip_green_channel": True}
        elif name.startswith("ORM_") or name.endswith("_ORM"):
            want = {"compression_settings": unreal.TextureCompressionSettings.TC_MASKS, "srgb": False}
        changed = []
        failed = []
        if want:
            for key, value in want.items():
                try:
                    if tex.get_editor_property(key) != value:
                        tex.set_editor_property(key, value)
                        if tex.get_editor_property(key) != value:
                            raise RuntimeError("the value did not stay")
                        changed.append(key)
                except Exception as exc:
                    changed.append("%s FAILED (%s)" % (key, exc))
                    failed.append(key)
            if changed:
                try:
                    tex.post_edit_change()
                except Exception:
                    pass
                if eal.save_loaded_asset(tex, False) is False:
                    failed.append("save")
        info = {"changed": changed}
        if failed:
            info["failed"] = failed
        for key in ("compression_settings", "srgb", "flip_green_channel"):
            try:
                info[key] = str(tex.get_editor_property(key))
            except Exception:
                info[key] = "?"
        try:
            info["size"] = [int(tex.blueprint_get_size_x()), int(tex.blueprint_get_size_y())]
        except Exception:
            info["size"] = None
        out[name] = info
    return out


def describe(mesh):
    """Manifest entry {path, slots, bounds_cm} plus details, read back from the asset.

    Raises when the bounds are not finite or enclose nothing: one NaN in the game's manifest makes its
    reader refuse the whole file, and a box without size means there is no building in the mesh."""
    b = mesh.get_bounds()
    o = b.get_editor_property("origin")
    e = b.get_editor_property("box_extent")
    try:
        real = all(math.isfinite(float(v)) for v in (o.x, o.y, o.z, e.x, e.y, e.z))
    except (TypeError, ValueError):
        real = False
    if not real or min(e.x, e.y, e.z) <= 0:
        raise RuntimeError("%s: its bounds are %s: origin (%s, %s, %s), half size (%s, %s, %s)"
                           % (mesh.get_name(), "empty" if real else "not finite", o.x, o.y, o.z, e.x, e.y, e.z))
    bounds = [round(o.x - e.x, 1), round(o.y - e.y, 1), round(o.z - e.z, 1),
              round(o.x + e.x, 1), round(o.y + e.y, 1), round(o.z + e.z, 1)]
    slots = []
    mats = []
    for i, sm in enumerate(mesh.get_editor_property("static_materials") or []):
        name = str(sm.get_editor_property("material_slot_name"))
        if not name or name == "None":
            name = str(sm.get_editor_property("imported_material_slot_name"))
        if not name or name == "None":
            name = "slot%d" % i
        slots.append(name)
        mi = sm.get_editor_property("material_interface")
        parent = ""
        blend = ""
        if mi is not None:
            try:
                p = mi.get_editor_property("parent")
                parent = p.get_path_name() if p is not None else ""
            except Exception:
                pass
            try:
                blend = str(mi.get_blend_mode())
            except Exception:
                pass
        mats.append({"slot": name, "material": mi.get_path_name() if mi is not None else "", "parent": parent,
                     "blend_mode": blend})
    try:
        tris = int(mesh.get_num_triangles(0))
    except Exception:
        tris = -1
    try:
        lods = int(mesh.get_num_lods())
    except Exception:
        lods = -1
    entry = {"path": mesh.get_path_name(), "slots": slots, "bounds_cm": bounds}
    return entry, {"triangles_lod0": tris, "lods": lods, "materials": mats}


def check_half(asset_id, mesh, want, info):
    """Read one imported half back and hold it against its source file. Returns its manifest entry.

    Raises when the bounds are unusable (describe), when LOD0 does not have the triangles of the GLB
    within max(50, 1 %) (the Nanite fallback mesh is a fraction of them), or when the mesh is not saved."""
    entry, details = describe(mesh)
    info.update(details)
    info["entry"] = entry
    info["triangles_expected"] = want
    got = details["triangles_lod0"]
    if want <= 0 or abs(got - want) > max(50, want * 0.01):
        raise RuntimeError("%s: LOD0 has %d triangles, the source has %d (Nanite fallback mesh? "
                           "run the import in the editor, not as a commandlet)" % (asset_id, got, want))
    if not asset_on_disk(entry):
        raise RuntimeError("%s: the imported mesh is not on disk (%s)"
                           % (asset_id, asset_file(entry["path"]) or entry["path"]))
    return entry


def import_half(glb, dest, asset_id, info):
    """Import one half and fix it. Returns the mesh; "info" is filled as far as the work got."""
    reported = import_glb(glb, dest)
    found = assets_under(dest)
    meshes = [a for a in found if a[1] == "StaticMesh"]
    if not meshes:
        raise RuntimeError("%s: the import left no StaticMesh in %s (got %s; reported %s)"
                           % (asset_id, dest, [a[1] for a in found], reported))
    if len(meshes) > 1:
        warn("%s: %d meshes in %s, using %s" % (asset_id, len(meshes), dest, meshes[0][2]))
    mesh = unreal.load_asset(meshes[0][0])
    if mesh is None:
        raise RuntimeError("%s: the imported mesh %s did not load" % (asset_id, meshes[0][0]))
    info["notes"] = notes = fix_mesh(mesh)
    for sm in mesh.get_editor_property("static_materials") or []:
        mi = sm.get_editor_property("material_interface")
        if isinstance(mi, unreal.MaterialInstanceConstant) and mi.get_path_name().startswith("/Game/"):
            notes.append("%s: %s" % (mi.get_name(), allow_instancing(mi)))
            eal.save_loaded_asset(mi, False)
    info["textures"] = textures = fix_textures(dest)
    bad = sorted(name for name, tex in textures.items() if tex.get("failed"))
    if bad:
        raise RuntimeError("%s: texture settings could not be applied to %s" % (asset_id, ", ".join(bad)))
    if eal.save_loaded_asset(mesh, False) is False:
        raise RuntimeError("%s: the mesh could not be saved after the fixes (Nanite off would be lost)" % asset_id)
    return mesh


def textures_of(mi):
    """Path names of the textures a material instance sets itself."""
    out = []
    for value in mi.get_editor_property("texture_parameter_values") or []:
        tex = value.get_editor_property("parameter_value")
        if tex is not None:
            out.append(tex.get_path_name())
    return out


def drop_empty_folder(folder):
    """Remove a content folder that holds no asset: none in the registry, no file on disk. True when gone."""
    disk = os.path.join(CONTENT_DIR, *folder[len("/Game/"):].split("/"))
    try:
        unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous([folder], True)
    except Exception:
        pass
    try:
        if eal.list_assets(folder, recursive=True, include_folder=False):
            return False
        if not os.path.isdir(disk) or any(files for _root, _dirs, files in os.walk(disk)):
            return False
        eal.delete_directory(folder)
    except Exception as exc:
        warn("could not remove the empty folder %s: %s" % (folder, exc))
    return not os.path.isdir(disk)


def share_materials(mesh_r, mesh_l, dest_r):
    """Point every slot of R at the material of the same name on L, then drop the copies R gave up.

    Only what belonged to a slot that was really re-pointed goes: R's own material of that slot and the
    textures that material set, as far as they lie in R's folder and nothing still on the R mesh uses
    them.  A material of R without a partner on L keeps its textures.  Afterwards the Materials /
    Textures folders of R are removed when they hold no asset."""
    by_name = {}
    for sm in mesh_l.get_editor_property("static_materials") or []:
        mi = sm.get_editor_property("material_interface")
        if mi is not None:
            by_name[mi.get_name()] = mi
    smats = list(mesh_r.get_editor_property("static_materials") or [])
    given_up = []               # R's own materials of the slots that were re-pointed
    moved = 0
    for sm in smats:
        mi = sm.get_editor_property("material_interface")
        partner = by_name.get(mi.get_name()) if mi is not None else None
        if partner is not None and partner.get_path_name() != mi.get_path_name():
            sm.set_editor_property("material_interface", partner)
            given_up.append(mi)
            moved += 1
    if not moved:
        return "no shared materials (names differ)"
    mesh_r.set_editor_property("static_materials", smats)
    if eal.save_loaded_asset(mesh_r, False) is False:
        raise RuntimeError("%s could not be saved with the L half's materials; its own copies were kept" % mesh_r.get_name())
    in_use = set()              # what the R mesh uses now: none of it may go
    for sm in smats:
        mi = sm.get_editor_property("material_interface")
        if mi is not None:
            in_use.add(mi.get_path_name())
    doomed = [mi.get_path_name() for mi in given_up]
    unlisted = ""
    try:
        free = [path for mi in given_up for path in textures_of(mi)]
        for sm in smats:
            mi = sm.get_editor_property("material_interface")
            if mi is not None:
                in_use.update(textures_of(mi))
        doomed += free
    except Exception as exc:       # which textures are free is not known: leave them all
        unlisted = "; the textures of the old materials were left (they could not be listed: %s)" % exc
    dropped = 0
    folders = []
    for path in dict.fromkeys(doomed):
        if not under(path, dest_r) or path in in_use:
            continue
        package = path.split(".")[0]
        try:
            if eal.delete_asset(package):
                dropped += 1
                if package.rsplit("/", 1)[0] not in folders:
                    folders.append(package.rsplit("/", 1)[0])
        except Exception as exc:
            warn("could not delete %s: %s" % (path, exc))
    emptied = sum(1 for folder in folders if under(folder, dest_r) and drop_empty_folder(folder))
    kept = sum(1 for a in assets_under(dest_r) if a[1] in ("MaterialInstanceConstant", "Material", "Texture2D"))
    return ("%d slots now use the L half's materials; %d duplicate assets removed" % (moved, dropped)
            + ("; %d empty folders removed" % emptied if emptied else "")
            + ("; %d of its own materials and textures kept" % kept if kept else "") + unlisted)


def import_building(job, dest_root, done):
    """One building: both halves imported, fixed, sharing materials and checked.  Returns the two
    manifest entries {"L": ..., "R": ...}.

    Raises at the first thing that is wrong; "done" then holds what was learned up to there.  The
    caller switches the slot's two entries only when this returns."""
    slot = job["slot"]
    loaded = {}
    for side in ("L", "R"):
        asset_id = "%s_%s" % (slot, side)
        dest = fresh_folder("%s/%s" % (dest_root, asset_id))
        done[side] = {"source": job[side], "folder": dest}
        loaded[side] = (import_half(job[side], dest, asset_id, done[side]), dest)
    done["R"]["shared"] = share_materials(loaded["R"][0], loaded["L"][0], loaded["R"][1])
    return {side: check_half("%s_%s" % (slot, side), loaded[side][0], job["tris_" + side], done[side])
            for side in ("L", "R")}


def standins_back(slot, meshes, backup):
    """Put the two backed-up entries of a slot back, each when the .uasset it names is on disk.
    Returns {"restored": [keys], "not_restored": {key: why}}."""
    out = {"restored": [], "not_restored": {}}
    for key in ("%s_L" % slot, "%s_R" % slot):
        old = backup["meshes"].get(key)
        if not isinstance(old, dict):
            out["not_restored"][key] = "no backed-up entry"
        elif not asset_on_disk(old):
            out["not_restored"][key] = "the backed-up asset is not on disk: %s" % old.get("path")
        else:
            meshes[key] = old
            out["restored"].append(key)
    return out


def entries_state(parked):
    """In words, for the result: where the two entries of a failed building are now."""
    if parked is None:
        return "left as they were: they name assets this import did not touch"
    parts = []
    if parked["restored"]:
        parts.append("put back on the backed-up stand-ins: %s" % ", ".join(parked["restored"]))
    if parked["not_restored"]:
        parts.append("NOT put back: %s" % ", ".join("%s (%s)" % item for item in sorted(parked["not_restored"].items())))
    return "; ".join(parts)


def dangling_slots(meshes):
    """{key: path} of every pk_dio_<cc>_L / _R entry of the game's manifest that names no .uasset on disk."""
    return {key: (entry.get("path") if isinstance(entry, dict) else repr(entry))
            for key, entry in meshes.items() if SLOT_KEY_RE.fullmatch(str(key)) and not asset_on_disk(entry)}


def finish(result, manifest=None):
    write_result(result)
    meshes = manifest.get("meshes") if isinstance(manifest, dict) else None
    say("COMPLETE ok=%s slots=%s errors=%d manifest meshes=%s"
        % (result["ok"], sorted(result["imported"]), len(result["errors"]),
           len(meshes) if isinstance(meshes, dict) else "not read"))


def main():
    plan = load_jobs()
    problems = check_jobs(plan)
    jobs, dest_root = plan["jobs"], plan["dest_root"]
    result = RESULT
    result.update({"ok": True, "dest_root": dest_root, "gen_manifest": GEN_MANIFEST, "imported": {}, "errors": [],
                   "mode": plan["mode"], "test": plan["test"], "skipped": plan["skipped"], "failed": {},
                   "warnings": [], "missing_assets": {}, "gen_manifest_written": False})
    manifest = backup = layout = None
    on_disk = {"manifest": None, "backup": None}        # the bytes of the two files as they are on disk
    if jobs and not problems:
        try:
            on_disk["manifest"] = read_bytes(GEN_MANIFEST)
            manifest = parse_json(on_disk["manifest"], strict=True)
            if not isinstance(manifest, dict) or not isinstance(manifest.setdefault("meshes", {}), dict):
                raise ValueError('it is not {"meshes": {...}, ...}')
            layout = json_layout(on_disk["manifest"])
            if json_bytes(manifest, layout) != on_disk["manifest"]:
                result["warnings"].append("the game's manifest is not laid out the way this script writes; a write "
                                          "changes more of the file than the slot entries (the data stays the same)")
        except Exception as exc:
            problems.append("the game's manifest %s cannot be used: %s" % (GEN_MANIFEST, exc))
        try:
            if os.path.isfile(BACKUP_PATH):
                on_disk["backup"] = read_bytes(BACKUP_PATH)
            backup = parse_json(on_disk["backup"], strict=True) if on_disk["backup"] is not None else {"meshes": {}}
            if not isinstance(backup, dict) or not isinstance(backup.get("meshes"), dict):
                raise ValueError('it is not {"meshes": {...}}')
        except Exception as exc:
            problems.append("the backup %s cannot be used: %s" % (BACKUP_PATH, exc))
    if problems:
        result["ok"] = False
        result["errors"].extend(problems)
        result["note"] = "refused: nothing was deleted, imported or written besides this file"
        for problem in problems:
            warn("REFUSED: %s" % problem)
        finish(result, manifest)
        return
    if not jobs:
        say("nothing to import")
        result["note"] = "nothing to import"
        finish(result)
        return
    meshes = manifest["meshes"]

    def write_backup():
        payload = json_bytes(backup)
        if payload != on_disk["backup"]:
            write_file(BACKUP_PATH, payload)
            on_disk["backup"] = payload

    def write_manifest():
        """The game's manifest as it stands, onto the disk (when that changes the file).  Before every
        write: which slot entries name no .uasset; the last answer is reported in the result."""
        result["missing_assets"] = dangling_slots(meshes)
        payload = json_bytes(manifest, layout)
        if payload != on_disk["manifest"]:
            write_file(GEN_MANIFEST, payload)
            on_disk["manifest"] = payload
            result["gen_manifest_written"] = True

    for job in jobs:
        slot = job["slot"]
        keys = {"L": "%s_L" % slot, "R": "%s_R" % slot}
        before = {key: meshes.get(key) for key in keys.values()}
        folders = ["%s/%s" % (dest_root, key) for key in keys.values()]      # what this import empties
        for side, key in keys.items():
            recorded = job.get("recorded_" + side)
            if isinstance(recorded, int) and recorded != job["tris_" + side]:
                result["warnings"].append("%s: %d triangles are on record for it, its file has %d; the file counts "
                                          "(collect_building.py brings the record up to date)"
                                          % (key, recorded, job["tris_" + side]))
        parked = None           # what standins_back() did for this slot, when it was called
        done = {}
        try:
            if any(under(old.get("path"), folder) for old in before.values() if isinstance(old, dict) for folder in folders):
                # The slot's entries name assets this import is about to delete.  Put the slot on its
                # stand-ins first and write that down, so the game's manifest names no deleted asset
                # whatever ends this run (a failed half, the watchdog).  The new entries come in below,
                # only when both halves passed.
                parked = standins_back(slot, meshes, backup)
                say("%s: its entries name assets this import deletes; until both halves have passed they are %s"
                    % (slot, entries_state(parked)))
                try:
                    write_manifest()
                except Exception as exc:
                    parked = None
                    for key, old in before.items():         # not on disk, so not in memory either
                        if old is None:
                            meshes.pop(key, None)
                        else:
                            meshes[key] = old
                    raise RuntimeError("not started, nothing of it was deleted: the game's manifest could not be "
                                       "written first (%s)" % exc)
            entries = import_building(job, dest_root, done)
            for key, old in before.items():
                if key not in backup["meshes"] and isinstance(old, dict) and not ours(old.get("path")):
                    backup["meshes"][key] = old
            write_backup()                                   # before the entries change, so they are never lost
            for side, key in keys.items():                   # both halves passed: the two entries switch together
                meshes[key] = entries[side]
                say("OK %s -> %s  tris=%s slots=%s bounds_cm=%s" % (key, entries[side]["path"], done[side]["triangles_lod0"],
                                                                     entries[side]["slots"], entries[side]["bounds_cm"]))
            result["imported"][slot] = done
        except Exception as exc:
            if parked is None and (not all(asset_on_disk(meshes.get(key)) for key in keys.values())
                                   or all(meshes.get(key) == backup["meshes"].get(key) for key in keys.values())):
                # The entries name no asset (they did not before the import either), or they are the backed-up
                # ones already.  Only entries of another import whose assets are untouched are left alone.
                parked = standins_back(slot, meshes, backup)
            state = entries_state(parked)
            result["ok"] = False
            result["errors"].append("%s: %s" % (slot, exc))
            result["failed"][slot] = dict(done, error=str(exc), slot_entries=state,
                                          restored=parked["restored"] if parked else [],
                                          not_restored=parked["not_restored"] if parked else {})
            warn("FAILED %s: %s (its slot entries: %s)\n%s" % (slot, exc, state, traceback.format_exc()))
        try:
            write_manifest()        # after every building: what is done stays done if a later one ends the run
        except Exception as exc:
            warn("the game's manifest could not be written after %s (%s); it is tried again at the end" % (slot, exc))
    for write, what in ((write_backup, "the backup of the replaced entries"), (write_manifest, "the game's manifest")):
        try:
            write()
        except Exception as exc:
            result["ok"] = False
            result["errors"].append("%s could not be written: %s" % (what, exc))
            warn(result["errors"][-1])
    for key, path in sorted(result["missing_assets"].items()):
        result["ok"] = False
        result["errors"].append("%s names an asset that is not on disk: %s" % (key, path))
        warn(result["errors"][-1])
    for line in result["warnings"]:
        warn(line)
    finish(result, manifest)


try:
    main()
except Exception as exc:      # never leave the editor without a result file
    warn("FATAL: %s\n%s" % (exc, traceback.format_exc()))
    try:
        RESULT.update({"ok": False, "errors": list(RESULT.get("errors") or []) + ["fatal: %s" % exc],
                       "trace": traceback.format_exc()})
        write_result(RESULT)
    except Exception:
        pass
