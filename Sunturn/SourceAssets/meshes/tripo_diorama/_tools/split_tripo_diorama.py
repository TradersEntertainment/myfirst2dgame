"""Fit one generated (Tripo) building to the living-diorama slot and cut it into two halves.

    python -I split_tripo_diorama.py --config <building.json> [--report <out.json>]
                                     [--out-dir <folder>] [--work-dir <folder>]

What it does, in Blender coordinates (+X right, +Y away from the camera, +Z up; the facade faces -Y):
  1. imports the GLB, welds the UV-seam duplicates, trims stray ground, turns the facade to -Y (yaw_deg);
  2. scales it so the BODY of the facade is CONTRACT.body_width wide (or the whole outline, see
     fit_width); a building that is then too tall for the camera's frame is made smaller as a whole
     (height_fit "uniform": the facade keeps its proportions) or, on request, only pressed down;
     the depth is squeezed or stretched toward the slot's wall block.  The ground line goes on Z = 0,
     the seam on X = 0 and the front wall on Y = front_wall_y, so the mesh origin is the slot's pivot;
  3. adds a foundation ("ground skirt") under everything the building stands on, from just below the
     ground line down to Z = -skirt_depth, so the building never floats where the ground steps down
     (bridges, canal, fjord) and nothing of the foundation shows above ground;
  4. cuts it at X = 0 into <id>_L (X < 0) and <id>_R (X > 0);
  5. covers each cut with a brass-framed panel (rectangles laid over the true cross-section; the half
     is covered, not watertight) and carries that panel back to the room's depth, where the closed
     building hides it, so that in the open pose the two cut faces are the side walls of the room
     pk_dio_*_in (which has none); lays a thin gilded strip along the outer seam;
  6. writes the generator's own vertex normals back onto its surface (cutting and welding lose them);
  7. exports <id>_L.glb and <id>_R.glb (glTF +Y up) with the generator's own PBR textures untouched.

The config is JSON; see DEFAULTS below for every key.  Relative paths in it are read from the
config file's own folder.  The foundation, the cut panel and the strip are built by code: stand-ins
around the generated building, not generated pieces.
"""
import argparse
import json
import math
import os
import sys

import bpy  # must come first: the bpy wheel only exposes bmesh / mathutils after it is imported
import bmesh
import numpy as np
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree

# --------------------------------------------------------------------------------------------
# The slot contract (Blender metres), measured from the procedural stand-ins the slots were built
# with (kit_scenery/pk_dio_*_{L,R,in}.glb) and from the game code (SunturnProbeDemo.cpp AddDio /
# the open pose), so that the new halves line up with the interior room pk_dio_*_in.
# --------------------------------------------------------------------------------------------
CONTRACT = {
    "body_width": 5.30,        # stand-in wall block: X -2.65 .. +2.65
    "front_wall_y": -1.475,    # stand-in main wall face (plinth -1.55, trims to -1.64, cornice -1.775)
    "back_wall_y": 1.475,      # stand-in back wall; a deeper half swings into the room's gears when open
    "height_range": (5.35, 5.90),   # roof included: the play camera's frame ends 5.9-6.1 m above the walkway
    "skirt_depth": 3.20,       # stand-in: 2.40, which the camera can see under (frame bottom -2.4 .. -3.0 m,
                               # canal / fjord water 2.69 m under the higher slot), so the new halves go deeper
    "open_slide": 2.28,        # open pose: each half slides this far along X ...
    "open_yaw_deg": 15.0,      # ... and swings by this angle about its origin (L -15, R +15 about Z)
    "room_y_shift": 0.15,      # pk_dio_*_in is drawn 0.15 m deeper than the halves' origin
    "room_box": (-2.35, 2.35, 0.0, 5.49),   # pk_dio_*_in seen from the front: x0, x1, z0, z1
    # The room has a floor, a ceiling and a back wall but no side walls: the stand-ins' cut plates
    # (Y -1.475 .. +1.45, Z 0 .. 5.4) were its sides in the open pose.  The new cut faces reach as far.
    "room_front_y": -0.60,     # front edge of the room's floor and ceiling as drawn (-0.75 in its file, 0.15 deeper)
    "room_side_back_y": 1.45,
    "room_side_top_z": 5.40,
    # The play camera, seen from the slot's pivot: 15.8 m in front of the play plane, the slot 4.6 m
    # behind that plane; 2.3 m above the walkway (1.7 m above the higher of the two slots of a chapter);
    # the frame is about 8 m half-wide at the slot.  Used to keep the room-side panel out of sight
    # while the building is closed.
    "camera_dist": 20.4,
    "camera_heights": (1.4, 2.3, 3.2),
    "camera_offsets": (0.5, 1.5, 2.5, 3.5, 4.5, 5.5, 6.5, 7.5, 8.5),
    # What the order asked for, for the record (the fit reports against these): total width about
    # 5.3 m, height about 5.6 m, ground skirt to -2.2 m.
    "ordered": {"total_width_m": 5.3, "height_m": 5.6, "skirt_bottom_m": -2.2},
}

DEFAULTS = {
    "id": None,                 # e.g. "pk_dio_kap"
    "src": None,                # the generator's GLB (raw meshopt GLB or the decoded copy)
    "out_dir": None,            # where <id>_L.glb / <id>_R.glb are written
    "work_dir": None,           # where the seam / foundation pictures and the report are written
    "trim_planes_raw": None,    # [[cx, cy, cz, nx, ny, nz], ...] raw units BEFORE the yaw: cut away the normal's side
    "yaw_deg": 0.0,             # rotation about Z applied next, so that the facade faces -Y
    "mirror_x": False,          # mirror the building left-right (rarely useful)
    "ground_cut_raw_z": None,   # raw Z below which everything is cut away (a ground slab the generator added)
    "fit_width": "body",        # "body": the wall block is body_width wide; "total": the whole outline is
    "body_width": None,         # override CONTRACT.body_width (also the target of fit_width "total")
    "body_band": [0.10, 0.45],  # height band (fractions of total height) used to measure the body
    "body_edges_raw": None,     # [left, right] in raw (post-yaw) units; overrides the automatic measure
    "front_back_raw": None,     # [front, back] in raw (post-yaw) units; overrides the automatic measure
    "seam_offset": 0.0,         # metres; moves the seam away from the body centre (+ = to the right)
    "front_wall_y": None,       # override CONTRACT.front_wall_y (a building with deep eaves stands further back)
    "stretch_y": "auto",        # depth correction after the uniform scale ("auto" = fit the wall block)
    "stretch_z": "auto",        # height correction ("auto" = see height_fit); a number is taken as given
    "height_fit": "uniform",    # a building too tall for the frame: "uniform" makes the whole building smaller
                                # (its facade keeps its proportions), "stretch" presses only the height
    "stretch_y_limits": [0.55, 1.35],
    "stretch_z_limits": [0.85, 1.18],
    "ground_percentile": 0.0,   # 0 = lowest vertex is the ground line
    "ground_offset": 0.0,       # metres added after grounding (+ lifts the building)
    "skirt_ref_z": 0.35,        # the foundation's footprint is everything the building covers, seen from above,
                                # between the ground and this height (boulders, steps and the wall ring together)
    "skirt_top_z": -0.01,       # the foundation ends here, just under the ground line
    "skirt_close_m": 0.12,      # notches and gaps narrower than twice this are bridged
    "skirt_px_m": 0.01,         # raster the footprint is measured on
    "skirt_inset": 0.0,         # pull the footprint in by this much
    "skirt_min_area_frac": 0.2, # separate patches smaller than this fraction of the biggest get no foundation
    "skirt_depth": None,        # override CONTRACT.skirt_depth
    "room_side": True,          # carry the cut face back to the room's depth (see CONTRACT.room_side_*)
    "room_side_back_y": None,   # override CONTRACT.room_side_back_y
    "room_side_top_z": None,    # override CONTRACT.room_side_top_z
    "stray_max_verts": 200,     # loose flakes of ground wash up to this size are removed
    "keep_source_normals": True,   # write the generator's vertex normals back after the cutting
    "found_rgb": [0.74, 0.69, 0.60],   # sRGB 0..1 stone colour of the foundation
    "found_tile_m": 1.6,        # one repeat of the foundation picture in metres
    "found_style": "ashlar",    # "ashlar" = dressed stone courses, "rock" = one weathered rock face
    "weld_dist": 2.0e-5,        # in raw units (the raw model fits a unit cube)
    "seam_strip_proud": 0.018,  # how far the gilded strip stands off the surface
    "seam_strip_width": 0.028,  # width of the strip on each half
    "seam_ppm": 200,            # pixels per metre of the cut-face picture
    "cap_row_m": 0.01,          # height of the rectangles the cut face is built from
    "frame_m": 0.09,            # brass frame width on the cut face
    "panel_rgb": [0.20, 0.11, 0.07],   # sRGB 0..1 of the panel inside the frame
    "brass_rgb": [0.86, 0.66, 0.30],   # sRGB 0..1
    "export_image_quality": 95,
}

SWATCH = 16   # rows at the top of the cut-face picture kept as plain brass


def log(*a):
    print("[split]", *a, flush=True)


def load_config():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]
    p = argparse.ArgumentParser()
    p.add_argument("--config", required=True)
    p.add_argument("--report", default=None)
    p.add_argument("--out-dir", default=None, help="write the halves here instead of the config's out_dir (trial runs)")
    p.add_argument("--work-dir", default=None, help="write the pictures and the report here instead of the config's work_dir")
    a = p.parse_args(argv)
    cfg_path = os.path.abspath(a.config)
    with open(cfg_path, "r", encoding="utf-8") as f:
        user = json.load(f)
    cfg = dict(DEFAULTS)
    unknown = [k for k in user if k not in DEFAULTS and not k.startswith("_")]
    if unknown:
        raise SystemExit(f"unknown config keys: {unknown}")
    cfg.update({k: v for k, v in user.items() if not k.startswith("_")})
    for k in ("id", "src", "out_dir", "work_dir"):
        if not cfg[k]:
            raise SystemExit(f"config key '{k}' is required")
    base = os.path.dirname(cfg_path)
    for k in ("src", "out_dir", "work_dir"):
        if not os.path.isabs(cfg[k]):
            cfg[k] = os.path.normpath(os.path.join(base, cfg[k]))
    if a.out_dir:
        cfg["out_dir"] = os.path.abspath(a.out_dir)
    if a.work_dir:
        cfg["work_dir"] = os.path.abspath(a.work_dir)

    problems = []
    for key, allowed in (("fit_width", ("body", "total")), ("found_style", ("ashlar", "rock")),
                         ("height_fit", ("uniform", "stretch"))):
        if cfg[key] not in allowed:
            problems.append(f"{key} must be one of {allowed}, not {cfg[key]!r}")
    for key in ("stretch_y", "stretch_z"):
        v = cfg[key]
        if v != "auto" and not (isinstance(v, (int, float)) and not isinstance(v, bool) and v > 0):
            problems.append(f"{key} must be \"auto\" or a positive number, not {v!r}")
    for key in ("body_edges_raw", "front_back_raw"):
        v = cfg[key]
        if v is not None and not (len(v) == 2 and v[1] > v[0]):
            problems.append(f"{key} must be [smaller, larger], not {v!r}")
    if not os.path.isfile(cfg["src"]):
        problems.append(f"src does not exist: {cfg['src']}")
    if problems:
        raise SystemExit("config: " + "; ".join(problems))
    cfg["_report_path"] = a.report
    cfg["_round"] = os.path.dirname(base)      # the round folder: the report names files relative to it
    return cfg


def rel_to_round(cfg, path):
    """A path as the report shows it: relative to the round folder when it lies inside it."""
    try:
        rel = os.path.relpath(path, cfg["_round"])
    except ValueError:
        return path
    return path if rel.startswith("..") else rel.replace(os.sep, "/")


# --------------------------------------------------------------------------------------------
# import
# --------------------------------------------------------------------------------------------
def import_joined(path):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=path)
    meshes = [o for o in bpy.data.objects if o.type == "MESH"]
    if not meshes:
        raise SystemExit(f"{path}: no mesh")
    for o in bpy.data.objects:
        o.select_set(o.type == "MESH")
    bpy.context.view_layer.objects.active = meshes[0]
    if len(meshes) > 1:
        bpy.ops.object.join()
    obj = bpy.context.view_layer.objects.active
    # bake the object transform (glTF Y-up -> Blender Z-up lives in the node/object matrix)
    obj.data.transform(obj.matrix_world)
    obj.matrix_world = Matrix.Identity(4)
    for o in list(bpy.data.objects):
        if o is not obj:
            bpy.data.objects.remove(o, do_unlink=True)
    return obj


def bm_from(obj, weld_dist):
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    n0 = len(bm.verts)
    bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=weld_dist)
    bm.verts.ensure_lookup_table()
    bm.edges.ensure_lookup_table()
    bm.faces.ensure_lookup_table()
    open_edges = sum(1 for e in bm.edges if len(e.link_faces) == 1)
    nonman = sum(1 for e in bm.edges if len(e.link_faces) > 2)
    log(f"welded {n0} -> {len(bm.verts)} verts; faces={len(bm.faces)} open_edges={open_edges} nonmanifold_edges={nonman}")
    return bm, {"verts_before_weld": n0, "verts": len(bm.verts), "faces": len(bm.faces),
                "open_edges": open_edges, "nonmanifold_edges": nonman}


def coords(bm):
    return np.array([v.co[:] for v in bm.verts], dtype=np.float64)


def islands(bm):
    """The connected pieces of the mesh, each as a list of its vertices."""
    seen = set()
    pieces = []
    for v in bm.verts:
        if v in seen:
            continue
        stack = [v]
        seen.add(v)
        piece = []
        while stack:
            cur = stack.pop()
            piece.append(cur)
            for e in cur.link_edges:
                o = e.other_vert(cur)
                if o not in seen:
                    seen.add(o)
                    stack.append(o)
        pieces.append(piece)
    return pieces


def count_islands(bm):
    return sorted((len(p) for p in islands(bm)), reverse=True)


def remove_strays(bm, max_verts, test):
    """Delete the loose pieces of at most max_verts vertices for which test(piece) holds.
    Returns their vertex counts."""
    gone = []
    doomed = []
    for piece in islands(bm):
        if len(piece) <= max_verts and test(piece):
            gone.append(len(piece))
            doomed.extend(piece)
    if doomed:
        bmesh.ops.delete(bm, geom=doomed, context="VERTS")
    return sorted(gone, reverse=True)


# --------------------------------------------------------------------------------------------
# the generator's own shading normals
# --------------------------------------------------------------------------------------------
def capture_source(mesh):
    """Positions, triangles and vertex normals of the generator's mesh as it was delivered.

    The generator stores one shading normal per vertex, and its normal map was made for them.
    Welding, cutting and the bmesh round trip lose them, so they are kept here and written back
    onto the finished halves (keep_source_normals)."""
    nv = len(mesh.vertices)
    co = np.empty(nv * 3, dtype=np.float32)
    mesh.vertices.foreach_get("co", co)
    nl = len(mesh.loops)
    lv = np.empty(nl, dtype=np.int32)
    mesh.loops.foreach_get("vertex_index", lv)
    cn = np.empty(nl * 3, dtype=np.float32)
    mesh.corner_normals.foreach_get("vector", cn)
    vn = np.zeros((nv, 3), dtype=np.float64)
    np.add.at(vn, lv, cn.reshape(-1, 3).astype(np.float64))
    mesh.calc_loop_triangles()
    tri = np.empty(len(mesh.loop_triangles) * 3, dtype=np.int32)
    mesh.loop_triangles.foreach_get("vertices", tri)
    return {"co": co.reshape(-1, 3).astype(np.float64), "vn": vn, "tri": tri.reshape(-1, 3)}


def source_in_fitted_space(src, m):
    """The captured mesh carried through the fit matrix m (normals by its inverse transpose)."""
    lin = np.array(m.to_3x3(), dtype=np.float64)
    co = src["co"] @ lin.T + np.array(m.translation, dtype=np.float64)
    vn = src["vn"] @ np.linalg.inv(lin)          # rows n^T L^-1 == (L^-T n)^T
    ln = np.linalg.norm(vn, axis=1)
    ok = ln > 1e-12
    vn[ok] /= ln[ok][:, None]
    vn[~ok] = 0.0
    tri = src["tri"][:, ::-1] if np.linalg.det(lin) < 0 else src["tri"]
    return {"co": co, "vn": vn, "tri": tri, "bvh": BVHTree.FromPolygons(co.tolist(), tri.tolist())}


def keep_source_normals(mesh, gen_slots, src, tol):
    """Give the generator-material faces of `mesh` the generator's own normals back.

    For every corner the normal is read off the delivered surface at that point (interpolated inside
    the triangle it lies on), so vertices made by a cut get the right one too.  A corner whose face
    looks away from what the surface says there (a fill face of a trim, the other sheet of a
    double-sided leaf) keeps Blender's computed normal.  Faces of other materials are not touched."""
    nl = len(mesh.loops)
    lv = np.empty(nl, dtype=np.int32)
    mesh.loops.foreach_get("vertex_index", lv)
    nv = len(mesh.vertices)
    co = np.empty(nv * 3, dtype=np.float32)
    mesh.vertices.foreach_get("co", co)
    co = co.reshape(-1, 3).astype(np.float64)
    npoly = len(mesh.polygons)
    pm = np.empty(npoly, dtype=np.int32)
    mesh.polygons.foreach_get("material_index", pm)
    pt = np.empty(npoly, dtype=np.int32)
    mesh.polygons.foreach_get("loop_total", pt)
    ps = np.empty(npoly, dtype=np.int32)
    mesh.polygons.foreach_get("loop_start", ps)
    pn = np.empty(npoly * 3, dtype=np.float32)
    mesh.polygon_normals.foreach_get("vector", pn)
    pn = pn.reshape(-1, 3).astype(np.float64)
    lp = np.empty(nl, dtype=np.int64)            # the polygon of every corner
    for i in range(npoly):
        lp[ps[i]:ps[i] + pt[i]] = i
    gen = np.isin(pm[lp], np.array(gen_slots, dtype=np.int32))
    idx = np.flatnonzero(gen)
    sco, svn, stri, bvh = src["co"], src["vn"], src["tri"], src["bvh"]

    def at(pos, ti):
        a, b, c = stri[ti]
        pa = sco[a]
        v0 = sco[b] - pa
        v1 = sco[c] - pa
        v2 = np.array(pos, dtype=np.float64) - pa
        d00 = v0 @ v0
        d01 = v0 @ v1
        d11 = v1 @ v1
        d20 = v2 @ v0
        d21 = v2 @ v1
        den = d00 * d11 - d01 * d01
        if den < 1e-30:
            n = svn[a] + svn[b] + svn[c]
        else:
            v = (d11 * d20 - d01 * d21) / den
            w = (d00 * d21 - d01 * d20) / den
            n = (1.0 - v - w) * svn[a] + v * svn[b] + w * svn[c]
        ln = float(np.linalg.norm(n))
        return n / ln if ln > 1e-9 else None

    vn = np.full((nv, 3), np.nan)
    for vi in np.unique(lv[idx]):
        hit = bvh.find_nearest(Vector(co[vi]), tol)
        if hit[0] is not None:
            n = at(hit[0], hit[2])
            if n is not None:
                vn[vi] = n
    out = np.zeros((nl, 3), dtype=np.float64)    # a zero vector keeps Blender's own normal
    cand = vn[lv[idx]]
    with np.errstate(invalid="ignore"):
        good = np.einsum("ij,ij->i", cand, pn[lp[idx]]) > 0.1
    out[idx[good]] = cand[good]
    second = 0
    for li in idx[~good]:
        nf = pn[lp[li]]
        best, best_dot = None, 0.1
        for pos, tnorm, ti, _dist in bvh.find_nearest_range(Vector(co[lv[li]]), tol):
            d = float(tnorm.x * nf[0] + tnorm.y * nf[1] + tnorm.z * nf[2])
            if d > best_dot:
                n = at(pos, ti)
                if n is not None and float(n @ nf) > 0.1:
                    best, best_dot = n, d
        if best is not None:
            out[li] = best
            second += 1
    kept = np.linalg.norm(out[idx], axis=1) > 0.5
    mesh.normals_split_custom_set(out.tolist())
    mesh.update()
    back = np.empty(nl * 3, dtype=np.float32)
    mesh.corner_normals.foreach_get("vector", back)
    back = back.reshape(-1, 3).astype(np.float64)
    want = out[idx[kept]]
    dots = np.clip(np.einsum("ij,ij->i", back[idx[kept]], want), -1.0, 1.0)
    off = np.degrees(np.arccos(dots)) if dots.size else np.zeros(1)
    return {"corners": int(idx.size), "from_the_generator": int(kept.sum()),
            "of_those_by_second_look": int(second), "kept_computed": int(idx.size - kept.sum()),
            "read_back_max_deg": round(float(off.max()), 3),
            "read_back_over_1deg": int((off > 1.0).sum())}


# --------------------------------------------------------------------------------------------
# fit
# --------------------------------------------------------------------------------------------
def dominant_plane(bm, axis, sign, z_lo, z_hi, lo, hi):
    """Where does the biggest flat wall that looks along sign*axis sit?

    Area-weighted histogram of the faces whose normal points along sign*axis, within a height band.
    Returns (coordinate, share of that-facing area in the winning 3 bins) or None.
    """
    vals, wts = [], []
    for f in bm.faces:
        if f.normal[axis] * sign < 0.85:
            continue
        c = f.calc_center_median()
        if not (z_lo <= c.z <= z_hi):
            continue
        vals.append(c[axis])
        wts.append(f.calc_area())
    if len(vals) < 16:
        return None
    hist, edges = np.histogram(np.array(vals), bins=240, range=(lo, hi), weights=np.array(wts))
    smooth = np.convolve(hist, np.ones(3), mode="same")
    i = int(np.argmax(smooth))
    total = float(np.sum(wts))
    return float((edges[i] + edges[i + 1]) * 0.5), float(smooth[i] / total) if total > 0 else 0.0


def band_extents(co, z_lo, z_hi, axis):
    """Median over thin slabs of the min / max along an axis (ignores a balcony or an awning)."""
    slabs = 36
    mins, maxs = [], []
    for i in range(slabs):
        a = z_lo + (z_hi - z_lo) * i / slabs
        b = z_lo + (z_hi - z_lo) * (i + 1) / slabs
        m = (co[:, 2] >= a) & (co[:, 2] < b)
        if m.sum() < 8:
            continue
        mins.append(co[m, axis].min())
        maxs.append(co[m, axis].max())
    if not mins:
        raise SystemExit("body band is empty; check body_band")
    return float(np.median(mins)), float(np.median(maxs))


def measure_body(bm, co, band):
    """Left / right / front / back of the wall block in raw units, and how each was found."""
    z0 = co[:, 2].min()
    h = co[:, 2].max() - z0
    z_lo = z0 + band[0] * h
    z_hi = z0 + band[1] * h
    lo = co.min(axis=0)
    hi = co.max(axis=0)
    out = {}
    how = {}
    ext_x = band_extents(co, z_lo, z_hi, 0)
    ext_y = band_extents(co, z_lo, z_hi, 1)
    for name, axis, sign, fallback in (("left", 0, -1.0, ext_x[0]), ("right", 0, 1.0, ext_x[1]),
                                       ("front", 1, -1.0, ext_y[0]), ("back", 1, 1.0, ext_y[1])):
        dp = dominant_plane(bm, axis, sign, z_lo, z_hi, lo[axis], hi[axis])
        if dp is not None and dp[1] >= 0.25:
            out[name] = dp[0]
            how[name] = f"wall plane ({dp[1] * 100:.0f}% of that-facing area)"
        else:
            out[name] = fallback
            share = f"{dp[1] * 100:.0f}%" if dp else "none"
            how[name] = f"outline median (no dominant wall plane: {share})"
    return out, how


def clamp(v, lo, hi):
    return max(lo, min(hi, v))


def cut_away(bm, plane_co, plane_no):
    """Remove everything on the side plane_no points to and close the cut. Returns (cut edges, fill faces)."""
    geom = bm.verts[:] + bm.edges[:] + bm.faces[:]
    res = bmesh.ops.bisect_plane(bm, geom=geom, dist=1e-7, plane_co=plane_co, plane_no=plane_no,
                                 clear_outer=True, clear_inner=False)
    cut_edges = [g for g in res["geom_cut"] if isinstance(g, bmesh.types.BMEdge)]
    filled = bmesh.ops.triangle_fill(bm, use_beauty=True, use_dissolve=False, edges=cut_edges, normal=plane_no)
    return len(cut_edges), sum(1 for g in filled["geom"] if isinstance(g, bmesh.types.BMFace))


def fit(bm, cfg, rep):
    """Turn, scale and place the building.  Returns the 4x4 matrix that carries the delivered mesh
    (as imported) to its place in the slot."""
    total = Matrix.Identity(4)

    def apply(mat):
        nonlocal total
        bm.transform(mat)
        total = mat @ total

    for plane in cfg["trim_planes_raw"] or []:
        # in the file's own raw frame, before the yaw: a stray sheet of ground beside the building,
        # or a part of the back that would reach into the room
        n_cut, n_fill = cut_away(bm, Vector(plane[:3]), Vector(plane[3:6]).normalized())
        rep.setdefault("trims", []).append({"plane": plane, "cut_edges": n_cut, "fill_faces": n_fill})
        log("trim:", json.dumps(rep["trims"][-1]))
    yaw = math.radians(cfg["yaw_deg"])
    if abs(yaw) > 1e-9:
        apply(Matrix.Rotation(yaw, 4, "Z"))
    if cfg["mirror_x"]:
        apply(Matrix.Scale(-1.0, 4, Vector((1, 0, 0))))
        bmesh.ops.reverse_faces(bm, faces=bm.faces[:])
    if cfg["ground_cut_raw_z"] is not None:
        zc = float(cfg["ground_cut_raw_z"])
        n_cut, n_fill = cut_away(bm, Vector((0, 0, zc)), Vector((0, 0, -1)))
        rep["ground_cut"] = {"raw_z": zc, "cut_edges": n_cut, "fill_faces": n_fill}
        log("ground cut:", json.dumps(rep["ground_cut"]))
    bm.normal_update()
    co = coords(bm)
    raw_min = co.min(axis=0)
    raw_max = co.max(axis=0)
    body, how = measure_body(bm, co, cfg["body_band"])
    if cfg["body_edges_raw"]:
        body["left"], body["right"] = cfg["body_edges_raw"]
        how["left"] = how["right"] = "given in the config"
    if cfg["front_back_raw"]:
        body["front"], body["back"] = cfg["front_back_raw"]
        how["front"] = how["back"] = "given in the config"
    target_w = cfg["body_width"] or CONTRACT["body_width"]
    if cfg["fit_width"] == "total":
        raw_w = float(raw_max[0] - raw_min[0])
        seam_mid = float(raw_min[0] + raw_max[0]) * 0.5
    else:
        raw_w = body["right"] - body["left"]
        seam_mid = (body["left"] + body["right"]) * 0.5
    s = target_w / raw_w
    ground = float(np.percentile(co[:, 2], cfg["ground_percentile"])) if cfg["ground_percentile"] > 0 else float(raw_min[2])
    raw_h = float(raw_max[2] - ground)
    h_lo, h_hi = CONTRACT["height_range"]
    shrink = 1.0
    if cfg["stretch_z"] == "auto":
        if raw_h * s > h_hi and cfg["height_fit"] == "uniform":
            shrink = h_hi / (raw_h * s)       # too tall: the whole building a little smaller, proportions kept
            s *= shrink
            sz = 1.0
        elif raw_h * s < h_lo:
            sz = clamp(h_lo / (raw_h * s), *cfg["stretch_z_limits"])
        elif raw_h * s > h_hi:
            sz = clamp(h_hi / (raw_h * s), *cfg["stretch_z_limits"])
        else:
            sz = 1.0
    else:
        sz = float(cfg["stretch_z"])
    seam_raw = seam_mid + cfg["seam_offset"] / s
    height_scaled = raw_h * s

    depth_target = CONTRACT["back_wall_y"] - CONTRACT["front_wall_y"]
    depth_scaled = (body["back"] - body["front"]) * s
    if cfg["stretch_y"] == "auto":
        sy = clamp(depth_target / depth_scaled, *cfg["stretch_y_limits"])
    else:
        sy = float(cfg["stretch_y"])

    # seam / front wall / ground to the origin, scale, then put the front wall on its plane
    apply(Matrix.Translation(Vector((-seam_raw, -body["front"], -ground))))
    apply(Matrix.Diagonal(Vector((s, s * sy, s * sz, 1.0))))
    front_wall_y = cfg["front_wall_y"] if cfg["front_wall_y"] is not None else CONTRACT["front_wall_y"]
    apply(Matrix.Translation(Vector((0.0, front_wall_y, cfg["ground_offset"]))))
    bm.normal_update()

    # flakes of the generator's ground wash that the ground cut left lying loose around the foot
    strays = remove_strays(bm, int(cfg["stray_max_verts"]), lambda piece: max(v.co.z for v in piece) < 0.05)

    co = coords(bm)
    lo = co.min(axis=0)
    hi = co.max(axis=0)
    rep["fit"] = {
        "yaw_deg": cfg["yaw_deg"],
        "fit_width": cfg["fit_width"],
        "height_fit": cfg["height_fit"] if cfg["stretch_z"] == "auto" else "stretch_z given",
        "raw_bounds_min": [round(float(x), 5) for x in raw_min],
        "raw_bounds_max": [round(float(x), 5) for x in raw_max],
        "raw_body": {k: round(v, 5) for k, v in body.items()},
        "raw_body_found_by": how,
        "uniform_scale": round(s, 5),
        "shrunk_to_fit_height": round(shrink, 4),
        "stretch_y": round(sy, 4),
        "stretch_z": round(sz, 4),
        "scale_xyz": [round(s, 4), round(s * sy, 4), round(s * sz, 4)],
        "seam_offset_m": cfg["seam_offset"],
        "body_width_m": round((body["right"] - body["left"]) * s, 3),
        "total_width_m": round(float(hi[0] - lo[0]), 3),
        "body_depth_before_stretch_m": round(depth_scaled, 3),
        "body_depth_m": round(depth_scaled * sy, 3),
        "height_before_stretch_m": round(height_scaled, 3),
        "height_m": round(float(hi[2]), 3),
        "bounds_min_m": [round(float(x), 3) for x in lo],
        "bounds_max_m": [round(float(x), 3) for x in hi],
        "loose_flakes_removed_vertex_counts": strays,
        "matrix_rows": [[round(float(x), 7) for x in row] for row in total],
    }
    warn = []
    if not (h_lo - 0.02 <= hi[2] <= h_hi + 0.02):
        warn.append(f"height {hi[2]:.2f} m is outside {h_lo}-{h_hi} m")
    if abs(depth_scaled * sy - depth_target) > 0.05:
        warn.append(f"body depth {depth_scaled * sy:.2f} m differs from the slot's {depth_target:.2f} m")
    if lo[1] < -2.60:
        warn.append(f"the front reaches Y = {lo[1]:.2f} m; the walkway's props begin about 2.6 m in front of the slot origin")
    if hi[1] > CONTRACT["back_wall_y"] + 0.10:
        warn.append(f"the back reaches Y = {hi[1]:.2f} m; a half deeper than {CONTRACT['back_wall_y']} m swings toward the room's gears when open")
    if cfg["fit_width"] == "body" and not cfg["body_edges_raw"]:
        for side in ("left", "right"):
            if how[side].startswith("outline median"):
                warn.append(f"the body's {side} edge has no wall plane and was taken from the outline: check the seam and the width")
    for key, val in (("stretch_y", sy), ("stretch_z", sz)):
        lim = cfg[key + "_limits"]
        if cfg[key] != "auto" and not (lim[0] <= val <= lim[1]):
            warn.append(f"{key} {val} was given by hand and is outside the usual {lim[0]}-{lim[1]}")
    if abs(sz - 1.0) > 0.02:
        warn.append(f"the facade is not to scale: height x{sz:.3f} against the width")
    if hi[0] - lo[0] > target_w + 1.0:
        warn.append(f"total width {hi[0] - lo[0]:.2f} m with eaves and planting (the order says about {CONTRACT['ordered']['total_width_m']} m)")
    rep["fit"]["front_wall_y_m"] = front_wall_y
    rep["fit"]["warnings"] = warn
    log("fit:", json.dumps(rep["fit"]))
    return total


# --------------------------------------------------------------------------------------------
# foundation ("ground skirt")
# --------------------------------------------------------------------------------------------
def chain_edges(edges):
    """Chain edges into polylines. Returns a list of (verts, closed)."""
    adj = {}
    for e in edges:
        a, b = e.verts
        adj.setdefault(a, []).append((e, b))
        adj.setdefault(b, []).append((e, a))
    visited = set()
    chains = []
    # open chains first (start at their ends), then whatever is left is closed
    starts = [v for v, n in adj.items() if len(n) == 1] + list(adj.keys())
    for start in starts:
        for first_edge, nxt in adj[start]:
            if first_edge in visited:
                continue
            visited.add(first_edge)
            pts = [start, nxt]
            prev, cur = start, nxt
            closed = False
            while cur is not start:
                cand = [(e, o) for e, o in adj[cur] if e not in visited]
                if not cand:
                    break
                if len(cand) > 1:      # a junction: go straight on
                    d0 = cur.co - prev.co
                    if d0.length > 1e-12:
                        d0 = d0.normalized()

                        def straightness(eo, d0=d0, cur=cur):
                            d1 = eo[1].co - cur.co
                            return -d0.dot(d1.normalized()) if d1.length > 1e-12 else 0.0

                        cand.sort(key=straightness)
                e, o = cand[0]
                visited.add(e)
                prev, cur = cur, o
                pts.append(cur)
            if cur is start and len(pts) > 3:
                closed = True
                pts.pop()
            chains.append((pts, closed))
    return chains


def disk(radius_px):
    """A round structuring element for the picture morphology."""
    r = int(math.ceil(radius_px))
    yy, xx = np.mgrid[-r:r + 1, -r:r + 1]
    return (xx * xx + yy * yy) <= radius_px * radius_px + 1e-9


def trace_outlines(field, level=0.5):
    """Closed outlines of the region field >= level (marching squares, linear interpolation).

    `field` must be below `level` all along its border.  Returns a list of (n, 2) arrays of
    (column, row) positions in sample coordinates."""
    inside = field >= level
    code = (inside[:-1, :-1] * 8 + inside[:-1, 1:] * 4 + inside[1:, 1:] * 2 + inside[1:, :-1] * 1).astype(np.int32)
    pts = {}
    links = {}

    def cross(key):
        if key not in pts:
            kind, r, c = key
            if kind == 0:         # the edge between samples (r, c) and (r, c + 1)
                f0, f1 = field[r, c], field[r, c + 1]
                pts[key] = (c + (level - f0) / (f1 - f0), float(r))
            else:                 # the edge between samples (r, c) and (r + 1, c)
                f0, f1 = field[r, c], field[r + 1, c]
                pts[key] = (float(c), r + (level - f0) / (f1 - f0))
        return key

    # corner bits: 8 = top left, 4 = top right, 2 = bottom right, 1 = bottom left
    table = {1: (("L", "B"),), 2: (("B", "R"),), 3: (("L", "R"),), 4: (("T", "R"),), 6: (("T", "B"),),
             7: (("T", "L"),), 8: (("T", "L"),), 9: (("T", "B"),), 11: (("T", "R"),), 12: (("L", "R"),),
             13: (("B", "R"),), 14: (("L", "B"),)}
    for r, c in np.argwhere((code > 0) & (code < 15)):
        r = int(r)
        c = int(c)
        k = int(code[r, c])
        edge = {"T": (0, r, c), "B": (0, r + 1, c), "L": (1, r, c), "R": (1, r, c + 1)}
        if k in (5, 10):          # a saddle: the middle decides which two corners belong together
            mid = 0.25 * (field[r, c] + field[r, c + 1] + field[r + 1, c + 1] + field[r + 1, c]) >= level
            if (k == 5) == bool(mid):
                pairs = (("T", "L"), ("B", "R"))
            else:
                pairs = (("T", "R"), ("L", "B"))
        else:
            pairs = table[k]
        for e0, e1 in pairs:
            k0 = cross(edge[e0])
            k1 = cross(edge[e1])
            links.setdefault(k0, []).append(k1)
            links.setdefault(k1, []).append(k0)
    loops = []
    seen = set()
    for start in links:
        if start in seen:
            continue
        loop = [start]
        seen.add(start)
        cur = start
        while True:
            step = next((k for k in links[cur] if k not in seen), None)
            if step is None:
                break
            seen.add(step)
            loop.append(step)
            cur = step
        if len(loop) >= 8:
            loops.append(np.array([pts[k] for k in loop], dtype=np.float64))
    return loops


def simplify_closed(pts, tol):
    """Douglas-Peucker on a closed outline ((n, 2) array): drops the points that lie within tol of
    the line through their neighbours, keeps the order."""
    n = len(pts)
    if n < 8:
        return pts
    far = int(np.argmax(((pts - pts[0]) ** 2).sum(axis=1)))
    keep = np.zeros(n, dtype=bool)
    keep[0] = keep[far] = True
    stack = [(0, far), (far, n)]
    while stack:
        a, b = stack.pop()
        if b - a < 2:
            continue
        pa = pts[a]
        seg = pts[b % n] - pa
        length = math.hypot(seg[0], seg[1])
        idx = np.arange(a + 1, b)
        rel = pts[idx % n] - pa
        if length < 1e-12:
            dist = np.hypot(rel[:, 0], rel[:, 1])
        else:
            dist = np.abs(rel[:, 0] * seg[1] - rel[:, 1] * seg[0]) / length
        k = int(np.argmax(dist))
        if dist[k] > tol:
            m = int(idx[k])
            keep[m % n] = True
            stack.append((a, m))
            stack.append((m, b))
    return pts[keep]


def footprint_mask(bm, z_top, x0, y0, w, h, px):
    """Everything the mesh covers, seen from above, between its lowest point and z_top.

    A boolean picture; pixel (row, col) is centred on (x0 + (col + 0.5) px, y0 + (row + 0.5) px)."""
    from PIL import Image, ImageDraw

    part = bm.copy()
    geom = part.verts[:] + part.edges[:] + part.faces[:]
    bmesh.ops.bisect_plane(part, geom=geom, dist=1e-6, plane_co=(0, 0, z_top), plane_no=(0, 0, 1),
                           clear_outer=True, clear_inner=False)
    img = Image.new("L", (w, h), 0)
    d = ImageDraw.Draw(img)
    for f in part.faces:
        poly = [((v.co.x - x0) / px, (v.co.y - y0) / px) for v in f.verts]
        d.polygon(poly, fill=255)
        d.line(poly + [poly[0]], fill=255, width=1)     # a wall seen edge-on still leaves its line
    part.free()
    return np.asarray(img) > 127


def make_found_pictures(cfg, work_dir, bid):
    """A tileable picture set for the foundation: painted ashlar courses (or one rock face) in the
    building's stone colour (base colour, ORM, GL normal).  The skirt is in plain view when a half
    slides over the chasm, so it gets a real surface instead of a stretched copy of the wall."""
    from PIL import Image
    from scipy import ndimage

    n = 512
    rng = np.random.default_rng(11)
    stone = np.array(cfg["found_rgb"], dtype=np.float64)
    ashlar = cfg["found_style"] == "ashlar"
    courses = 4
    ch = n // courses
    joint = 4
    height = np.ones((n, n))
    tint = np.ones((n, n, 3))
    if ashlar:
        for c in range(courses):
            y0 = c * ch
            xs = []
            x = int(rng.integers(0, n // 3))
            start = x
            while x < start + n - int(0.2 * n):
                xs.append(x % n)
                x += int(rng.integers(int(0.26 * n), int(0.46 * n)))
            xs = sorted(set(xs))
            for i, xa in enumerate(xs):
                xb = xs[(i + 1) % len(xs)]
                cols = np.arange(xa, xb if xb > xa else xb + n) % n
                value = 1.0 + rng.uniform(-0.07, 0.07)
                hue = 1.0 + rng.uniform(-0.012, 0.012, size=3)
                tint[y0:y0 + ch, cols] = value * hue
                jc = np.arange(xa - joint // 2, xa + joint // 2 + 1) % n
                height[y0:y0 + ch, jc] = 0.0
            rows = np.arange(y0 - joint // 2, y0 + joint // 2 + 1) % n
            height[rows, :] = 0.0
    else:
        # one rock face: soft horizontal strata and pits instead of courses and joints
        rows = np.arange(n)[:, None] / n
        warp = ndimage.gaussian_filter(rng.standard_normal((n, n)), 30, mode="wrap")
        warp /= np.abs(warp).max() + 1e-9
        strata = np.sin((rows * 5.0 + 0.35 * warp) * 2.0 * math.pi)
        tint = tint * (1.0 + 0.07 * strata)[..., None]
        pits = ndimage.gaussian_filter(rng.standard_normal((n, n)), 3.5, mode="wrap")
        pits /= np.abs(pits).max() + 1e-9
        height = np.clip(0.80 + 0.12 * strata + 0.70 * np.minimum(pits, 0.0), 0.0, 1.0)
    h = ndimage.gaussian_filter(height, 1.6, mode="wrap")
    shade = ndimage.gaussian_filter(height, 5.0, mode="wrap")
    lo = ndimage.gaussian_filter(rng.standard_normal((n, n)), 28, mode="wrap")
    lo /= np.abs(lo).max() + 1e-9
    mid = ndimage.gaussian_filter(rng.standard_normal((n, n)), 6, mode="wrap")
    mid /= np.abs(mid).max() + 1e-9
    streak = ndimage.gaussian_filter(rng.standard_normal((n, n)), (2, 16), mode="wrap")
    streak /= np.abs(streak).max() + 1e-9
    col = stone[None, None, :] * tint
    col = col * (1.0 + 0.10 * lo + 0.07 * mid + 0.05 * streak)[..., None]
    col = col * (0.70 + 0.30 * np.clip(shade * 1.1, 0, 1))[..., None]
    d_row = np.roll(h, -1, axis=0) - np.roll(h, 1, axis=0)       # > 0 going down into a block: its lit top edge
    col = col * (1.0 + 0.10 * np.clip(d_row * 3.0, -1, 1))[..., None]
    if ashlar:
        mortar = stone * 0.42
        col = col * h[..., None] + mortar[None, None, :] * (1.0 - h[..., None])
    rgb = (np.clip(col, 0, 1) * 255.0 + 0.5).astype(np.uint8)

    k = 2.2
    d_col = (np.roll(h, -1, axis=1) - np.roll(h, 1, axis=1)) * 0.5
    d_row = (np.roll(h, -1, axis=0) - np.roll(h, 1, axis=0)) * 0.5
    grain = ndimage.gaussian_filter(rng.standard_normal((n, n)), 1.2, mode="wrap") * 0.02
    g_col = (np.roll(grain, -1, axis=1) - np.roll(grain, 1, axis=1)) * 0.5
    g_row = (np.roll(grain, -1, axis=0) - np.roll(grain, 1, axis=0)) * 0.5
    nx = -(d_col + g_col) * k
    ny = (d_row + g_row) * k            # image rows run down, the GL green channel points up
    nz = np.ones_like(nx)
    ln = np.sqrt(nx * nx + ny * ny + nz * nz)
    nrm = np.stack([nx / ln, ny / ln, nz / ln], axis=-1)
    nrm_img = (np.clip(nrm * 0.5 + 0.5, 0, 1) * 255.0 + 0.5).astype(np.uint8)

    orm = np.zeros((n, n, 3), dtype=np.uint8)
    orm[..., 0] = 255
    orm[..., 1] = (np.clip(0.97 - 0.07 * h, 0, 1) * 255.0 + 0.5).astype(np.uint8)
    orm[..., 2] = 0

    os.makedirs(work_dir, exist_ok=True)
    paths = [os.path.join(work_dir, f"T_{bid}_found_{s}.png") for s in ("C", "ORM", "N")]
    Image.fromarray(rgb, "RGB").save(paths[0])
    Image.fromarray(orm, "RGB").save(paths[1])
    Image.fromarray(nrm_img, "RGB").save(paths[2])
    return paths


def build_found_material(bid, colour_path, orm_path, normal_path):
    mat = bpy.data.materials.new(f"M_{bid}_found")
    try:
        mat.use_nodes = True
    except Exception:
        pass
    nt = mat.node_tree
    for node in list(nt.nodes):
        nt.nodes.remove(node)
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    bsdf = nt.nodes.new("ShaderNodeBsdfPrincipled")
    nt.links.new(bsdf.outputs["BSDF"], out.inputs["Surface"])
    tc = nt.nodes.new("ShaderNodeTexImage")
    tc.image = bpy.data.images.load(colour_path)
    tc.image.colorspace_settings.name = "sRGB"
    to = nt.nodes.new("ShaderNodeTexImage")
    to.image = bpy.data.images.load(orm_path)
    to.image.colorspace_settings.name = "Non-Color"
    tn = nt.nodes.new("ShaderNodeTexImage")
    tn.image = bpy.data.images.load(normal_path)
    tn.image.colorspace_settings.name = "Non-Color"
    sep = nt.nodes.new("ShaderNodeSeparateColor")
    nmap = nt.nodes.new("ShaderNodeNormalMap")
    nt.links.new(to.outputs["Color"], sep.inputs["Color"])
    nt.links.new(tc.outputs["Color"], bsdf.inputs["Base Color"])
    nt.links.new(sep.outputs["Green"], bsdf.inputs["Roughness"])
    nt.links.new(sep.outputs["Blue"], bsdf.inputs["Metallic"])
    nt.links.new(tn.outputs["Color"], nmap.inputs["Color"])
    nt.links.new(nmap.outputs["Normal"], bsdf.inputs["Normal"])
    mat.use_backface_culling = True
    return mat


def add_skirt(bm, cfg, rep, found_index):
    """A foundation under everything the building stands on, from skirt_top_z (just under the ground
    line) down to -skirt_depth.

    Its footprint is what the building covers, seen from above, between the ground and skirt_ref_z:
    the boulders, steps and rubble at the foot together with the wall ring above them, with narrow
    notches bridged and the inside filled.  So nothing the building stands on hangs over the drop,
    and because the foundation ends under the ground line none of it shows above ground.  It has a
    top face, straight walls with its own tiling stone material (U runs along the outline, V down
    the wall) and an underside.  The building itself is not touched.
    """
    from scipy import ndimage

    z_ref = float(cfg["skirt_ref_z"])
    z_top = float(cfg["skirt_top_z"])
    px = float(cfg["skirt_px_m"])
    tile = cfg["found_tile_m"]
    depth = cfg["skirt_depth"] if cfg["skirt_depth"] is not None else CONTRACT["skirt_depth"]
    uv_layer = bm.loops.layers.uv.verify()

    co = coords(bm)
    pad = float(cfg["skirt_close_m"]) + 8 * px
    x0 = float(co[:, 0].min()) - pad
    y0 = float(co[:, 1].min()) - pad
    w = int(math.ceil((float(co[:, 0].max()) + pad - x0) / px))
    h = int(math.ceil((float(co[:, 1].max()) + pad - y0) / px))
    raw = footprint_mask(bm, z_ref, x0, y0, w, h, px)
    if not raw.any():
        raise SystemExit("skirt: nothing of the building lies under skirt_ref_z; check it")
    # for the report: everything that stands at the foot, up to 0.6 m (taken before the foundation is added)
    check = ndimage.binary_fill_holes(footprint_mask(bm, max(z_ref, 0.60), x0, y0, w, h, px))
    close_px = float(cfg["skirt_close_m"]) / px
    foot = ndimage.binary_closing(raw, structure=disk(close_px)) if close_px >= 1.0 else raw
    foot = ndimage.binary_fill_holes(foot)
    foot = ndimage.binary_opening(foot, structure=disk(1.5))      # hairlines of loose geometry carry nothing
    if cfg["skirt_inset"] > 0:
        foot = ndimage.binary_erosion(foot, structure=disk(float(cfg["skirt_inset"]) / px))
    labels, count = ndimage.label(foot)
    if count == 0:
        raise SystemExit("skirt: the footprint is empty; check skirt_ref_z and skirt_close_m")
    areas = np.asarray(ndimage.sum(foot, labels, index=np.arange(1, count + 1)), dtype=np.float64) * px * px
    keep_ids = [i + 1 for i, a in enumerate(areas) if a >= cfg["skirt_min_area_frac"] * areas.max()]
    foot = np.isin(labels, keep_ids)

    outlines = []
    for loop in trace_outlines(ndimage.gaussian_filter(foot.astype(np.float64), 1.0), 0.5):
        poly = np.column_stack((x0 + (loop[:, 0] + 0.5) * px, y0 + (loop[:, 1] + 0.5) * px))
        poly = simplify_closed(poly, 0.004)
        if len(poly) < 4:
            continue
        nxt = np.roll(poly, -1, axis=0)
        area = 0.5 * float(np.sum(poly[:, 0] * nxt[:, 1] - nxt[:, 0] * poly[:, 1]))
        if abs(area) < 0.01:
            continue
        outlines.append(poly if area > 0 else poly[::-1])       # counter-clockwise seen from above

    made = 0
    skipped = 0
    for poly in outlines:
        n = len(poly)
        top = [bm.verts.new((float(x), float(y), z_top)) for x, y in poly]
        bot = [bm.verts.new((float(x), float(y), -depth)) for x, y in poly]
        nxt = np.roll(poly, -1, axis=0)
        seg = nxt - poly
        seg_len = np.hypot(seg[:, 0], seg[:, 1])
        out_n = [Vector((seg[i, 1], -seg[i, 0], 0.0)).normalized() if seg_len[i] > 1e-9 else Vector((0, 0, 0))
                 for i in range(n)]
        run = np.concatenate(([0.0], np.cumsum(seg_len)))
        v_top = z_top / tile
        v_bot = -depth / tile
        for i in range(n):
            j = (i + 1) % n
            try:
                f = bm.faces.new((top[i], bot[i], bot[j], top[j]))
            except ValueError:
                skipped += 1
                continue
            f.normal_update()
            if f.normal.dot(out_n[i]) < 0:
                f.normal_flip()
            f.material_index = found_index
            f.smooth = True
            uv_at = {top[i]: (run[i] / tile, v_top), top[j]: (run[i + 1] / tile, v_top),
                     bot[j]: (run[i + 1] / tile, v_bot), bot[i]: (run[i] / tile, v_bot)}
            for loop in f.loops:
                loop[uv_layer].uv = uv_at[loop.vert]
            made += 1
        # shading: round where the outline bends gently, a hard corner where it turns
        for i in range(n):
            e = bm.edges.get((top[i], bot[i]))
            if e is not None and out_n[i - 1].dot(out_n[i]) < math.cos(math.radians(35.0)):
                e.smooth = False
        for ring in (top, bot):
            for i in range(n):
                e = bm.edges.get((ring[i], ring[(i + 1) % n]))
                if e is not None:
                    e.smooth = False
        for ring, up in ((top, True), (bot, False)):
            try:
                f = bm.faces.new(ring)
            except ValueError:
                skipped += 1
                continue
            f.normal_update()
            if (f.normal.z > 0) != up:
                f.normal_flip()
            f.material_index = found_index
            f.smooth = False
            for loop in f.loops:
                loop[uv_layer].uv = (loop.vert.co.x / tile, loop.vert.co.y / tile)
            made += len(bmesh.ops.triangulate(bm, faces=[f], ngon_method="EAR_CLIP")["faces"])
    bm.normal_update()

    # how much of what stands at the foot (up to 0.6 m) has no foundation under it
    bare = check & ~ndimage.binary_dilation(foot, structure=disk(3))
    bare = ndimage.binary_opening(bare, structure=disk(1.5))
    bare_labels, bare_count = ndimage.label(bare)
    bare_areas = sorted((float(a) * px * px for a in ndimage.sum(bare, bare_labels, index=np.arange(1, bare_count + 1))),
                        reverse=True) if bare_count else []
    rep["skirt"] = {"footprint_up_to_z": z_ref, "top_z": z_top, "bottom_z": -depth,
                    "footprint_m2": round(float(foot.sum()) * px * px, 2),
                    "patches": int(count), "patches_used": len(keep_ids),
                    "patch_areas_m2": [round(float(a), 2) for a in sorted(areas, reverse=True)[:6]],
                    "outline_points": [len(p) for p in outlines],
                    "faces": made, "faces_skipped": skipped,
                    "foot_without_foundation_m2": round(sum(bare_areas), 2),
                    "foot_without_foundation_patches_m2": [round(a, 2) for a in bare_areas[:6]]}
    if sum(bare_areas) > 0.10:
        rep["fit"]["warnings"].append(
            f"{sum(bare_areas):.2f} m2 of what stands at the building's foot has no foundation under it "
            f"(largest patch {bare_areas[0]:.2f} m2)")
    # a picture to look at: the footprint from above (the camera is at the bottom of the picture)
    from PIL import Image
    view = np.zeros((h, w, 3), dtype=np.uint8)
    view[check] = (70, 70, 70)            # what stands at the foot, up to 0.6 m
    view[foot] = (190, 190, 190)          # the foundation
    view[raw & ~foot] = (120, 120, 60)    # under skirt_ref_z but left without (a dropped patch)
    view[bare] = (230, 60, 50)            # stands at the foot, no foundation under it
    col0 = int(round((0.0 - x0) / px))
    if 0 <= col0 < w:
        view[:, col0] = (80, 160, 255)    # the seam, X = 0
    os.makedirs(cfg["work_dir"], exist_ok=True)
    Image.fromarray(view[::-1], "RGB").save(os.path.join(cfg["work_dir"], f"{cfg['id']}_footprint.png"))
    log("skirt:", json.dumps(rep["skirt"]))


# --------------------------------------------------------------------------------------------
# cut + seam
# --------------------------------------------------------------------------------------------
def ordered_loops(cut_edges):
    """Chain the cut edges into polylines of (y, z) points. Returns a list of (points, closed)."""
    return [([(p.co.y, p.co.z) for p in pts], closed)
            for pts, closed in chain_edges(cut_edges) if len(pts) >= 3]


def room_side_mask(section, y0, z1, sx, sz, front_y, back_y, top_z, hidden, step=0.02):
    """The part of the cut plane beside the room that the cut face is carried over, so that in the
    open pose it walls the room's side: everything from the room's front edge (front_y) back to
    back_y and from the ground up to top_z that the section does not cover already (behind the
    building, and the pockets of air under its rear eaves and balconies), but only where every play
    camera has the closed building in front of it (hidden(y, z)): nothing of it may show while the
    building is closed.  Returns (picture, m2 wanted, m2 refused as visible)."""
    from scipy import ndimage

    h, w = section.shape
    col_front = max(0, int(round((front_y - y0) * sx)))
    col_back = min(w, int(round((back_y - y0) * sx)))
    row_top = max(SWATCH, int(math.floor(SWATCH + (z1 - top_z) * sz)))
    row_ground = min(h, int(math.ceil(SWATCH + (z1 - 0.0) * sz)))
    want = np.zeros_like(section)
    if col_back > col_front and row_ground > row_top:
        want[row_top:row_ground, col_front:col_back] = True
    want &= ~section
    if not want.any():
        return want, 0.0, 0.0
    # visibility on a coarse grid of step-sized cells, then two cells of margin (the cameras are
    # sampled a metre apart: between two of them a sight line moves by up to about 4 cm back here)
    cy = np.minimum(((np.arange(w) + 0.5) / sx / step).astype(np.int64), int(w / sx / step))
    cz = np.clip(((np.arange(h) - SWATCH + 0.5) / sz / step).astype(np.int64), 0, int(h / sz / step))
    ok = np.ones((int(cz.max()) + 1, int(cy.max()) + 1), dtype=bool)
    rows, cols = np.nonzero(want)
    for iz, iy in np.unique(np.column_stack((cz[rows], cy[cols])), axis=0):
        ok[iz, iy] = hidden(y0 + (iy + 0.5) * step, z1 - (iz + 0.5) * step)
    ok = ndimage.binary_erosion(ok, structure=np.ones((3, 3), dtype=bool), iterations=2, border_value=1)
    ext = want & ok[np.ix_(cz, cy)]
    # only what hangs on to the section, and no slivers sticking out of it (the nooks of the section's
    # own rear outline stay filled: the opening is taken on section and panel together)
    ext = ndimage.binary_propagation(section, mask=section | ext) & ~section
    thin = max(1, int(0.015 * min(sx, sz)))
    ext &= ndimage.binary_opening(section | ext, structure=np.ones((3, 3), dtype=bool), iterations=thin)
    ext = ndimage.binary_propagation(section, mask=section | ext) & ~section
    cell = 1.0 / (sx * sz)
    return ext, float(want.sum()) * cell, float((want & ~ext).sum()) * cell


def make_seam_pictures(loops, cfg, work_dir, bid, hidden=None):
    """Cut-face pictures (base colour, ORM) from the cross-section polylines.

    Returns (colour_path, orm_path, mapping, mask, info): mapping turns (y, z) metres into pixels,
    mask is everything the panel covers as a boolean picture: the cross-section (every loop filled,
    voids closed) and, with room_side, the part behind it that walls the room (see room_side_mask).
    """
    from PIL import Image, ImageDraw
    from scipy import ndimage

    ppm = cfg["seam_ppm"]
    room_side = bool(cfg["room_side"]) and hidden is not None
    back_y = cfg["room_side_back_y"] if cfg["room_side_back_y"] is not None else CONTRACT["room_side_back_y"]
    top_z = cfg["room_side_top_z"] if cfg["room_side_top_z"] is not None else CONTRACT["room_side_top_z"]
    ys = [p[0] for pts, _ in loops for p in pts]
    zs = [p[1] for pts, _ in loops for p in pts]
    pad_m = 0.04
    y0, y1 = min(ys) - pad_m, max(ys) + pad_m
    if room_side:
        y1 = max(y1, back_y + pad_m)
    z0, z1 = min(zs) - pad_m, max(zs) + pad_m

    def pot(n):
        return 1 << max(6, int(math.ceil(math.log2(max(2, n)))))

    w = min(2048, pot(int((y1 - y0) * ppm)))
    h = min(4096, pot(int((z1 - z0) * ppm)))
    # The top SWATCH rows of the picture are plain brass for the gilded strip; the cut face itself is
    # mapped onto the rows below them.
    sx = w / (y1 - y0)
    sz = (h - SWATCH) / (z1 - z0)

    def to_px(y, z):
        return ((y - y0) * sx, SWATCH + (z1 - z) * sz)

    mask_img = Image.new("L", (w, h), 0)
    d = ImageDraw.Draw(mask_img)
    solid = np.zeros((h, w), dtype=bool)       # the material itself: a loop inside a loop is a hollow (even-odd)
    for pts, closed in loops:
        poly = [to_px(y, z) for y, z in pts]
        if len(poly) >= 3:
            d.polygon(poly, fill=255)          # union of every loop: hollows inside are closed too
            d.line(poly + [poly[0]], fill=255, width=2)
            one = Image.new("L", (w, h), 0)
            ImageDraw.Draw(one).polygon(poly, fill=255)
            one = np.asarray(one) > 127
            solid = (solid ^ one) if closed else (solid | one)
    mask = np.asarray(mask_img) > 127
    mask = ndimage.binary_closing(mask, iterations=2)
    # the foundation ends a centimetre under the ground line: the panel runs through
    gap_rows = int(math.ceil(0.014 * sz)) + 2
    mask = ndimage.binary_closing(mask, structure=np.ones((gap_rows, 1), dtype=bool))
    mask = ndimage.binary_fill_holes(mask)
    mask[:SWATCH, :] = False
    info = {"section_m2": round(float(mask.sum()) / (sx * sz), 2)}

    # Hollows of the cross-section.  One that is sealed inside the building is covered like the rest.
    # One that is open air (the space behind a balcony's balusters, under a porch) is left open when a
    # play camera can look into it while the building is closed: a panel standing in that air would
    # show there as a dark sheet.
    opened = []
    if hidden is not None:
        # only real spaces count: at least about 3 cm across (the centimetre between the foundation's
        # top and the building's underside, and slits between two near outlines, stay covered)
        thin = max(2, int(round(0.012 * min(sx, sz))))
        hollow = ndimage.binary_opening(mask & ~solid, structure=np.ones((3, 3), dtype=bool), iterations=thin)
        labels, count = ndimage.label(hollow)
        step = 0.02
        for i in range(1, count + 1):
            part = labels == i
            area = float(part.sum()) / (sx * sz)
            if area < 0.002:
                continue
            rows, cols = np.nonzero(part)
            cells = np.unique(np.column_stack((((rows - SWATCH + 0.5) / sz / step).astype(np.int64),
                                               ((cols + 0.5) / sx / step).astype(np.int64))), axis=0)
            seen = sum(1 for iz, iy in cells if not hidden(y0 + (iy + 0.5) * step, z1 - (iz + 0.5) * step))
            if seen:
                # the whole hollow, with the rim the opening above shaved off
                grown = ndimage.binary_dilation(part, structure=np.ones((3, 3), dtype=bool), iterations=thin + 1) & ~solid
                mask &= ~grown
                c = [px_to_yz({"y0": y0, "z1": z1, "sx": sx, "sz": sz}, float(cols.mean()), float(rows.mean()))]
                opened.append({"m2": round(area, 3), "at_y_z_m": [round(c[0][0], 2), round(c[0][1], 2)],
                               "cells_seen": int(seen), "cells": int(len(cells))})
    info["hollows_left_open"] = opened
    if room_side:
        ext, wanted, refused = room_side_mask(mask, y0, z1, sx, sz, CONTRACT["room_front_y"], back_y, top_z, hidden)
        mask = mask | ext
        info["room_side"] = {"back_y_m": back_y, "top_z_m": top_z, "wanted_m2": round(wanted, 2),
                             "added_m2": round(float(ext.sum()) / (sx * sz), 2),
                             "left_out_as_visible_when_closed_m2": round(refused, 2)}
    mask = ndimage.binary_dilation(mask, iterations=1)   # hide the hairline under the gilded strip
    mask[:SWATCH, :] = False
    dist_m = ndimage.distance_transform_edt(mask, sampling=(1.0 / sz, 1.0 / sx))   # metres, whatever the picture's scale

    rng = np.random.default_rng(7)
    noise = ndimage.gaussian_filter(rng.standard_normal((h, w)), sigma=18)
    noise = noise / (np.abs(noise).max() + 1e-9)
    fine = ndimage.gaussian_filter(rng.standard_normal((h, w)), sigma=2.5)
    fine = fine / (np.abs(fine).max() + 1e-9)

    brass = np.array(cfg["brass_rgb"], dtype=np.float64)
    panel = np.array(cfg["panel_rgb"], dtype=np.float64)
    groove = panel * 0.35
    f = cfg["frame_m"]
    col = np.empty((h, w, 3), dtype=np.float64)
    col[:] = brass
    rough = np.full((h, w), 0.30)
    metal = np.full((h, w), 1.0)

    # brass frame with a soft bevel highlight across its width
    bevel = 0.86 + 0.22 * np.sin(np.clip(dist_m / f, 0, 1) * math.pi)
    col *= (bevel * (1.0 + 0.05 * noise))[..., None]

    inner = dist_m >= f
    col[inner] = groove
    rough[inner] = 0.85
    metal[inner] = 0.0

    pan = dist_m >= f + 0.012
    shade = 1.0 + 0.16 * noise + 0.05 * fine
    # a gentle vignette: slightly lighter toward the middle of the panel
    shade = shade * (0.92 + 0.16 * np.clip(dist_m / 1.2, 0, 1))
    col[pan] = panel * shade[pan][..., None]
    rough[pan] = 0.66
    metal[pan] = 0.0

    pin0 = f + 0.085
    pin = (dist_m >= pin0) & (dist_m < pin0 + 0.014)
    col[pin] = brass * (0.95 + 0.05 * noise[pin])[..., None]
    rough[pin] = 0.30
    metal[pin] = 1.0

    rgb = np.zeros((h, w, 3), dtype=np.uint8)
    rgb[...] = np.clip(col, 0, 1) * 255.0 + 0.5
    # outside the cross-section and in the swatch rows: plain brass (the gilded strip samples the swatch,
    # and texture filtering at the outline can only ever pull in brass)
    rgb[~mask] = np.clip(brass, 0, 1) * 255.0 + 0.5
    orm = np.zeros((h, w, 3), dtype=np.uint8)
    orm[..., 0] = 255
    orm[..., 1] = np.clip(rough, 0, 1) * 255.0 + 0.5
    orm[..., 2] = np.clip(metal, 0, 1) * 255.0 + 0.5
    orm[~mask] = (255, int(0.30 * 255), 255)

    os.makedirs(work_dir, exist_ok=True)
    colour_path = os.path.join(work_dir, f"T_{bid}_seam_C.png")
    orm_path = os.path.join(work_dir, f"T_{bid}_seam_ORM.png")
    Image.fromarray(rgb, "RGB").save(colour_path)
    Image.fromarray(orm, "RGB").save(orm_path)

    mapping = {"y0": y0, "y1": y1, "z0": z0, "z1": z1, "w": w, "h": h, "sx": sx, "sz": sz}
    return colour_path, orm_path, mapping, mask, info


def mask_to_quads(mask, step):
    """Cover a boolean picture with axis-aligned rectangles: rows are taken `step` at a time, each run of
    set pixels in a row band is a rectangle, and equal runs in consecutive bands are merged.
    Returns [(col0, col1, row0, row1)] in pixels (col1 / row1 exclusive)."""
    h, _w = mask.shape
    quads = []
    open_runs = {}
    for r0 in range(0, h, step):
        row = mask[r0:r0 + step].any(axis=0)
        d = np.diff(np.concatenate(([0], row.astype(np.int8), [0])))
        runs = set(zip(np.where(d == 1)[0].tolist(), np.where(d == -1)[0].tolist()))
        for key in list(open_runs):
            if key not in runs:
                quads.append((key[0], key[1], open_runs.pop(key), r0))
        for key in runs:
            if key not in open_runs:
                open_runs[key] = r0
    for key, start in open_runs.items():
        quads.append((key[0], key[1], start, h))
    return quads


def px_to_yz(mapping, col, row):
    return (mapping["y0"] + col / mapping["sx"], mapping["z1"] - (row - SWATCH) / mapping["sz"])


def seam_profile(mask, mapping):
    """Height of the cut face at a few depths (m), for the report: in the open pose the room is 5.49 m
    tall, so a cut face lower than that lets the room's ceiling show above the half."""
    out = {}
    for y in (-1.2, -0.6, 0.0, 0.7, 1.3):
        col = int(round((y - mapping["y0"]) * mapping["sx"]))
        if 0 <= col < mask.shape[1]:
            rows = np.where(mask[:, col])[0]
            out[f"y={y:+.1f}"] = round(px_to_yz(mapping, col, int(rows.min()))[1], 2) if rows.size else None
    return out


def cut_half(bm_full, side):
    """side = 'L' keeps X < 0, 'R' keeps X > 0. Returns (bm, cut_edges)."""
    bm = bm_full.copy()
    geom = bm.verts[:] + bm.edges[:] + bm.faces[:]
    res = bmesh.ops.bisect_plane(bm, geom=geom, dist=1e-6, plane_co=(0, 0, 0), plane_no=(1, 0, 0),
                                 clear_outer=(side == "L"), clear_inner=(side == "R"))
    cut_edges = [g for g in res["geom_cut"] if isinstance(g, bmesh.types.BMEdge)]
    for e in cut_edges:
        for v in e.verts:
            v.co.x = 0.0
    return bm, cut_edges


def add_seam(bm, side, cut_edges, mapping, cap_quads, mask, seam_mat_index, found_mat_index, cfg):
    """Add the cut face (opaque rectangles that cover the panel's picture `mask`) and the gilded strip
    along the outer cut outline.  Returns (strip faces made, cut edges left without a strip)."""
    uv_layer = bm.loops.layers.uv.verify()
    sgn = 1.0 if side == "L" else -1.0        # the cut face of L looks toward +X
    w, h = mapping["w"], mapping["h"]

    # --- the cut face: rectangles over the cross-section (a cover: they are not welded to the shell).
    # It sits a millimetre behind the cut plane, so the strip's flange on the plane never shares a depth with it.
    cap_x = -sgn * 0.001
    for c0, c1, r0, r1 in cap_quads:
        corners = ((c0, r1), (c1, r1), (c1, r0), (c0, r0))
        verts = []
        for col, row in corners:
            y, z = px_to_yz(mapping, col, row)
            verts.append(bm.verts.new((cap_x, y, z)))
        face = bm.faces.new(verts)
        face.normal_update()
        if face.normal.x * sgn < 0:
            face.normal_flip()
        face.material_index = seam_mat_index
        face.smooth = False
        for loop in face.loops:
            col, row = corners[verts.index(loop.vert)]
            loop[uv_layer].uv = (col / w, 1.0 - row / h)

    # --- the gilded strip: follows the outline, stands a little proud of the surface ---
    proud = cfg["seam_strip_proud"]
    width = cfg["seam_strip_width"]
    # every strip face takes a small patch of the plain brass swatch rows (a patch, not one point:
    # a face whose corners share one texture point has no tangent basis)
    quad_uv = ((0.25, 1.0 - 3.0 / h), (0.75, 1.0 - 3.0 / h), (0.75, 1.0 - (SWATCH - 3.0) / h), (0.25, 1.0 - (SWATCH - 3.0) / h))

    def in_panel(y, z):
        col = int((y - mapping["y0"]) * mapping["sx"])
        row = int(SWATCH + (mapping["z1"] - z) * mapping["sz"])
        return 0 <= row < h and 0 <= col < w and bool(mask[row, col])

    normals = {}
    for e in cut_edges:
        outer = [f for f in e.link_faces if f.material_index != seam_mat_index]
        if not outer:
            continue
        n = Vector((0.0, outer[0].normal.y, outer[0].normal.z))
        if n.length < 1e-6:
            # the surface is parallel to the cut here; use the in-plane edge normal instead
            t = (e.verts[1].co - e.verts[0].co)
            n = Vector((0.0, -t.z, t.y))
        if n.length < 1e-9:
            continue
        n.normalize()
        for v in e.verts:
            normals[v] = normals.get(v, Vector((0, 0, 0))) + n
    made = 0
    buried = 0
    cache = {}

    def ring(v):
        if v not in cache:
            n = normals[v]
            n = n.normalized() if n.length > 1e-9 else Vector((0, 0, 0))
            p = v.co
            a = bm.verts.new((0.0, p.y + n.y * proud, p.z + n.z * proud))                # on the cut plane, proud
            b = bm.verts.new((-sgn * width, p.y + n.y * proud, p.z + n.z * proud))       # into the half, proud
            c = bm.verts.new((-sgn * width, p.y - n.y * proud * 0.5, p.z - n.z * proud * 0.5))  # back under the surface
            cache[v] = (a, b, c)
        return cache[v]

    for e in cut_edges:
        v1, v2 = e.verts
        if v1 not in normals or v2 not in normals:
            continue
        outer = [f for f in e.link_faces if f.material_index != seam_mat_index]
        if outer and all(f.material_index == found_mat_index for f in outer):
            continue        # no gilded strip on the foundation: it would hang under the bridges as a gold line
        # An edge whose outward side is covered by the panel is not on the outer outline: the loop
        # round a hollow, the ground line over the foundation, the rear edge the room-side panel
        # continues from.  A strip there would lie as a gold line in the middle of the panel.
        n_mid = normals[v1] + normals[v2]
        if n_mid.length > 1e-9:
            n_mid.normalize()
            mid = (v1.co + v2.co) * 0.5
            reach = proud + 0.012
            if in_panel(mid.y + n_mid.y * reach, mid.z + n_mid.z * reach):
                buried += 1
                continue
        a1, b1, c1 = ring(v1)
        a2, b2, c2 = ring(v2)
        n_ref = Vector((0.0, outer[0].normal.y, outer[0].normal.z)) if outer else None
        for quad_verts, want in (((v1, v2, a2, a1), Vector((sgn, 0, 0))),      # flange on the cut plane
                                 ((a1, a2, b2, b1), n_ref),                      # the visible gilded face
                                 ((b1, b2, c2, c1), Vector((-sgn, 0, 0)))):      # closing face
            try:
                f = bm.faces.new(quad_verts)
            except ValueError:
                continue
            f.normal_update()
            if want is not None and want.length > 1e-9 and f.normal.dot(want) < 0:
                f.normal_flip()
            f.material_index = seam_mat_index
            f.smooth = False
            for loop, uv in zip(f.loops, quad_uv):
                loop[uv_layer].uv = uv
            made += 1
    bm.normal_update()
    return made, buried


# --------------------------------------------------------------------------------------------
# materials / export
# --------------------------------------------------------------------------------------------
def build_seam_material(bid, colour_path, orm_path):
    mat = bpy.data.materials.new(f"M_{bid}_seam")
    try:
        mat.use_nodes = True
    except Exception:
        pass
    nt = mat.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    bsdf = nt.nodes.new("ShaderNodeBsdfPrincipled")
    nt.links.new(bsdf.outputs["BSDF"], out.inputs["Surface"])
    tc = nt.nodes.new("ShaderNodeTexImage")
    tc.image = bpy.data.images.load(colour_path)
    tc.image.colorspace_settings.name = "sRGB"
    to = nt.nodes.new("ShaderNodeTexImage")
    to.image = bpy.data.images.load(orm_path)
    to.image.colorspace_settings.name = "Non-Color"
    sep = nt.nodes.new("ShaderNodeSeparateColor")
    nt.links.new(to.outputs["Color"], sep.inputs["Color"])
    nt.links.new(tc.outputs["Color"], bsdf.inputs["Base Color"])
    nt.links.new(sep.outputs["Green"], bsdf.inputs["Roughness"])
    nt.links.new(sep.outputs["Blue"], bsdf.inputs["Metallic"])
    mat.use_backface_culling = True       # opaque, single-sided (glTF alphaMode OPAQUE)
    return mat


def export_half(bm, name, materials, path, cfg, source=None, gen_slots=(), normal_tol=1e-3):
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    for m in materials:
        mesh.materials.append(m)
    mesh.update()
    normals_info = keep_source_normals(mesh, list(gen_slots), source, normal_tol) if source is not None else None
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    for o in bpy.data.objects:
        o.select_set(o is obj)
    bpy.context.view_layer.objects.active = obj
    os.makedirs(os.path.dirname(path), exist_ok=True)
    bpy.ops.export_scene.gltf(
        filepath=path,
        export_format="GLB",
        use_selection=True,
        export_yup=True,
        export_apply=True,
        export_texcoords=True,
        export_normals=True,
        export_tangents=False,
        export_materials="EXPORT",
        export_image_format="AUTO",
        export_image_quality=cfg["export_image_quality"],
        export_cameras=False,
        export_lights=False,
        export_animations=False,
        export_extras=False,
    )
    co = np.array([v.co[:] for v in mesh.vertices])
    info = {
        "file": os.path.basename(path),
        "bytes": os.path.getsize(path),
        "triangles": int(sum(len(p.vertices) - 2 for p in mesh.polygons)),
        "bounds_min_m": [round(float(x), 3) for x in co.min(axis=0)],
        "bounds_max_m": [round(float(x), 3) for x in co.max(axis=0)],
        "materials": [m.name for m in materials],
    }
    if normals_info is not None:
        info["generator_normals"] = normals_info
    obj.select_set(False)
    return obj, info


def main():
    cfg = load_config()
    bid = cfg["id"]
    rep = {"id": bid, "src": rel_to_round(cfg, cfg["src"]),
           "contract": {k: (list(v) if isinstance(v, tuple) else v) for k, v in CONTRACT.items()}}
    obj = import_joined(cfg["src"])
    source = capture_source(obj.data) if cfg["keep_source_normals"] else None
    base_materials = [m for m in obj.data.materials if m is not None]
    for i, m in enumerate(base_materials):
        m.name = f"M_{bid}_tripo" if i == 0 else f"M_{bid}_tripo{i + 1}"
    bm, stats = bm_from(obj, cfg["weld_dist"])
    rep["mesh"] = stats
    rep["mesh"]["islands_vertex_counts"] = count_islands(bm)[:12]

    fit_matrix = fit(bm, cfg, rep)
    if source is not None:
        source = source_in_fitted_space(source, fit_matrix)
    scale = rep["fit"]["scale_xyz"]
    normal_tol = max(1e-3, 8.0 * cfg["weld_dist"] * max(scale))
    found_mat = build_found_material(bid, *make_found_pictures(cfg, cfg["work_dir"], bid))
    found_index = len(base_materials)            # slots: generator material(s), foundation, seam
    add_skirt(bm, cfg, rep, found_index)

    # what a play camera can see behind the CLOSED building: the room-side panel stays out of that
    bm.faces.ensure_lookup_table()
    closed_building = BVHTree.FromBMesh(bm)
    cams = [Vector((sign * off, -CONTRACT["camera_dist"], height))
            for off in CONTRACT["camera_offsets"] for sign in (-1.0, 1.0) for height in CONTRACT["camera_heights"]]

    def hidden(y, z):
        p = Vector((0.0, y, z))
        for cam in cams:
            d = p - cam
            dist = d.length
            if closed_building.ray_cast(cam, d / dist, dist - 1e-3)[0] is None:
                return False
        return True

    halves = {}
    loops_ref = None
    for side in ("L", "R"):
        hb, cut_edges = cut_half(bm, side)
        halves[side] = (hb, cut_edges)
        if side == "L":
            loops_ref = ordered_loops(cut_edges)
    closed = sum(1 for _, c in loops_ref if c)
    rep["cut"] = {"loops": len(loops_ref), "closed_loops": closed,
                  "loop_point_counts": sorted((len(p) for p, _ in loops_ref), reverse=True)[:12]}
    log("cut:", json.dumps(rep["cut"]))

    colour_path, orm_path, mapping, mask, panel = make_seam_pictures(loops_ref, cfg, cfg["work_dir"], bid, hidden)
    cap_quads = mask_to_quads(mask, max(1, int(round(cfg["cap_row_m"] * mapping["sz"]))))
    rep["seam_picture"] = {"colour": rel_to_round(cfg, colour_path), "orm": rel_to_round(cfg, orm_path),
                           "size": [mapping["w"], mapping["h"]],
                           "pixels_per_m": [round(mapping["sx"], 1), round(mapping["sz"], 1)],
                           "y_range_m": [round(mapping["y0"], 3), round(mapping["y1"], 3)],
                           "z_range_m": [round(mapping["z0"], 3), round(mapping["z1"], 3)],
                           "filled_fraction": round(float(mask.mean()), 4),
                           "cap_rectangles": len(cap_quads),
                           "cut_face_top_m_at_depth": seam_profile(mask, mapping)}
    rep["seam_picture"].update(panel)
    log("seam:", json.dumps({k: rep["seam_picture"][k] for k in ("size", "cap_rectangles", "cut_face_top_m_at_depth")}),
        json.dumps(panel))
    seam_mat = build_seam_material(bid, colour_path, orm_path)
    materials = base_materials + [found_mat, seam_mat]
    seam_index = len(materials) - 1

    rep["halves"] = {}
    for side in ("L", "R"):
        hb, cut_edges = halves[side]
        strip_faces, buried = add_seam(hb, side, cut_edges, mapping, cap_quads, mask, seam_index, found_index, cfg)
        name = f"{bid}_{side}"
        path = os.path.join(cfg["out_dir"], f"{name}.glb")
        _obj, info = export_half(hb, name, materials, path, cfg, source, range(len(base_materials)), normal_tol)
        info["seam_strip_faces"] = strip_faces
        info["cut_edges_without_strip"] = buried
        rep["halves"][side] = info
        log(f"exported {path}: {json.dumps(info)}")
        hb.free()
    bm.free()

    report_path = cfg["_report_path"] or os.path.join(cfg["work_dir"], f"{bid}_split_report.json")
    with open(report_path, "w", encoding="utf-8") as f:
        json.dump(rep, f, indent=2, allow_nan=False)
    log("report:", report_path)
    for line in rep["fit"]["warnings"]:
        log("WARNING:", line)


if __name__ == "__main__":
    main()
