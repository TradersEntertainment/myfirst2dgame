# -*- coding: utf-8 -*-
"""Find out what an import really created, and describe it for the manifest.

We never guess asset names: the importer decides them (they can differ from the
file name between engine versions). Instead we ask the asset registry what is in
the destination folder, pick the StaticMesh / SoundWave by class, and read the
data we need (bounds, material slot names) from the loaded asset.
"""
from __future__ import annotations

import math

import unreal

from .log import LOG
from .ueutil import assets_in, getp, load, path_of, to_str

MESH_CLASS = "StaticMesh"
SOUND_CLASS = "SoundWave"


def classes_summary(assets):
    """{"StaticMesh": 1, "Texture2D": 2} as a short text for log lines."""
    counts = {}
    for a in assets:
        counts[a["class"]] = counts.get(a["class"], 0) + 1
    if not counts:
        return "nothing"
    return ", ".join("%s x%d" % (k, counts[k]) for k in sorted(counts))


def _triangles(object_path):
    mesh = load(object_path)
    if mesh is None:
        return -1
    try:
        return int(mesh.get_num_triangles(0))   # facts: StaticMesh.get_num_triangles (VERIFIED)
    except Exception:
        return -1


def pick_static_mesh(assets, asset_id):
    """Choose the StaticMesh for asset_id among the assets of its folder.

    Rules (UE_API_FACTS §6.6): exactly one -> it; several -> the one whose name
    equals the id (case-insensitive), then one whose name contains the id, else
    the one with most triangles. Returns (object_path or None, note).
    """
    meshes = [a for a in assets if a["class"] == MESH_CLASS]
    if not meshes:
        return None, "no StaticMesh among: %s" % classes_summary(assets)
    if len(meshes) == 1:
        m = meshes[0]
        note = "" if m["asset_name"].lower() == asset_id.lower() else \
            "mesh is named %r (file id %r)" % (m["asset_name"], asset_id)
        return m["object_path"], note
    low = asset_id.lower()
    exact = [m for m in meshes if m["asset_name"].lower() == low]
    if exact:
        return exact[0]["object_path"], "%d meshes in folder; picked exact name" % len(meshes)
    contains = [m for m in meshes if low in m["asset_name"].lower()]
    if len(contains) == 1:
        return contains[0]["object_path"], "%d meshes in folder; picked name containing id" % len(meshes)
    pool = contains or meshes
    best = max(pool, key=lambda m: _triangles(m["object_path"]))
    return best["object_path"], "%d meshes in folder; picked the largest" % len(meshes)


def bounds_from_origin_extent(origin, extent, what):
    """[minx, miny, minz, maxx, maxy, maxz] (cm) from a box origin and half-extent.

    origin / extent: three raw values each (anything float() accepts).
    Returns None only when a value is not a number at all (unreadable bounds).
    A NaN or infinite value (a broken mesh) does not drop the mesh: that axis
    becomes [0.0, 0.0] and a warning names the mesh. The manifest must never
    hold NaN / Infinity (the C++ reader rejects the whole file), and zeroing
    the whole axis keeps min <= max.
    """
    bad_axes = []
    lo, hi = [], []
    for i, axis in enumerate("xyz"):
        try:
            oi, ei = float(origin[i]), float(extent[i])
        except Exception:
            return None
        mn, mx = oi - ei, oi + ei
        if not all(math.isfinite(v) for v in (oi, ei, mn, mx)):
            bad_axes.append(axis)
            mn, mx = 0.0, 0.0
        lo.append(round(mn, 3))
        hi.append(round(mx, 3))
    if bad_axes:
        LOG.warn("%s: non-finite bounds on axis %s; written as 0.0 (check the mesh in Blender)"
                 % (what, ", ".join(bad_axes)))
    return lo + hi


def _material_details(mi):
    """Path, parent and parameter names of one material (for the details file)."""
    info = {"material": path_of(mi), "parent": "", "scalars": [], "vectors": [], "textures": []}
    parent = getp(mi, "parent", default=None, quiet=True)   # MaterialInstance.parent (VERIFIED)
    if parent is not None:
        info["parent"] = path_of(parent)
    mel = unreal.MaterialEditingLibrary
    for key, fn_name in (("scalars", "get_scalar_parameter_names"),
                         ("vectors", "get_vector_parameter_names"),
                         ("textures", "get_texture_parameter_names")):
        try:
            names = getattr(mel, fn_name)(mi) or []
            info[key] = sorted(to_str(n) for n in names)
        except Exception as exc:
            LOG.warn("%s(%s) failed: %s" % (fn_name, info["material"], exc))
    return info


def describe_mesh(object_path):
    """Read bounds and slots of a StaticMesh. Returns (entry, details, error).

    entry   = {"path", "slots", "bounds_cm"}   (manifest format)
    details = extra diagnostics (triangles, per-slot material + parameter names)
    """
    mesh = load(object_path)
    if mesh is None:
        return None, None, "could not load %s" % object_path
    if not isinstance(mesh, unreal.StaticMesh):
        return None, None, "%s is not a StaticMesh" % object_path
    # Bounds: StaticMesh.get_bounds() -> BoxSphereBounds(origin, box_extent), cm,
    # mesh-local (VERIFIED). min = origin - extent, max = origin + extent.
    bounds_cm = None
    try:
        b = mesh.get_bounds()
        o = getp(b, "origin")
        e = getp(b, "box_extent")
        bounds_cm = bounds_from_origin_extent([getp(o, k) for k in ("x", "y", "z")],
                                              [getp(e, k) for k in ("x", "y", "z")],
                                              object_path)
    except Exception as exc:
        LOG.warn("get_bounds(%s) failed: %s" % (object_path, exc))
    if bounds_cm is None:
        return None, None, "could not read bounds of %s" % object_path

    slots = []
    slot_details = []
    static_materials = getp(mesh, "static_materials", default=None)
    if static_materials is None:
        return None, None, "could not read material slots of %s" % object_path
    for index, sm in enumerate(static_materials):
        name = to_str(getp(sm, "material_slot_name", default=None, quiet=True))
        imported = to_str(getp(sm, "imported_material_slot_name", default=None, quiet=True))
        if not name or name == "None":
            name = imported if imported and imported != "None" else "slot%d" % index
        slots.append(name)
        d = {"slot": name, "imported_slot": imported}
        mi = getp(sm, "material_interface", default=None, quiet=True)
        if mi is not None:
            d.update(_material_details(mi))
        else:
            d["material"] = ""
        slot_details.append(d)
    triangles = -1
    try:
        triangles = int(mesh.get_num_triangles(0))
    except Exception:
        pass
    entry = {"path": object_path, "slots": slots, "bounds_cm": bounds_cm}
    details = {"triangles": triangles, "slots": slot_details}
    return entry, details, None


def pick_sound(assets_now, before, asset_id, hints):
    """Choose the SoundWave created for asset_id in the flat audio folder.

    assets_now: registry listing of the audio folder after the import
    before:     set of object paths that existed before the import
    hints:      object paths reported by the import task (may be empty)
    Order: a hinted SoundWave -> a SoundWave that is new -> (only if nothing new
    appeared) one whose name equals the id. Returns (object_path or None, note).
    """
    waves = [a for a in assets_now if a["class"] == SOUND_CLASS]
    by_path = dict((a["object_path"], a) for a in waves)
    hinted = []
    for h in hints or []:
        h = to_str(h)
        # imported_object_paths may hold "/Game/A/B" or "/Game/A/B.B"
        cand = h if "." in h.rsplit("/", 1)[-1] else "%s.%s" % (h, h.rsplit("/", 1)[-1])
        if cand in by_path:
            hinted.append(cand)
    if len(hinted) == 1:
        return hinted[0], ""
    new = [a for a in waves if a["object_path"] not in before]
    if len(new) == 1:
        return new[0]["object_path"], ""
    low = asset_id.lower()
    if len(new) > 1:
        same = [a for a in new if a["asset_name"].lower() == low]
        pick = same[0] if same else new[0]
        return pick["object_path"], "%d new SoundWaves appeared; picked %s" % (len(new), pick["asset_name"])
    same = [a for a in waves if a["asset_name"].lower() == low]
    if len(same) == 1:
        return same[0]["object_path"], "no new SoundWave; matched existing one by name"
    return None, "no SoundWave found for %s (folder has %s)" % (asset_id, classes_summary(assets_now))


def list_folder(package_path):
    """Everything under one of our small mesh folders (forced rescan: cheap there)."""
    return assets_in(package_path, recursive=True, rescan=True)


def list_audio_folder(package_path, rescan=False):
    """The flat audio folder, normally WITHOUT a forced rescan.

    A forced rescan re-reads every package already in the folder; doing that for
    each of ~240 sounds made the first import stutter for minutes. Freshly
    imported sounds are in memory, and get_assets_by_path lists in-memory assets
    when include_only_on_disk_assets is False (the default; UE 5.8 Python
    reference, AssetRegistry.get_assets_by_path). rescan=True is the rare fallback.
    """
    return assets_in(package_path, recursive=False, rescan=rescan)
