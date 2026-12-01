"""Numeric checks on the finished halves.  Reads GLB files only; writes nothing but its report.

    python -I check_halves.py [--halves-dir <folder>] [--only pk_dio_ege pk_dio_kap ...] [--report <out.json>]

For every building it loads <id>_L.glb and <id>_R.glb (default: the round folder) and the room
../kit_scenery/<id>_in.glb, and answers, in the game's own terms (single-sided faces, the play camera
15.8 m in front of the play plane, the slot 4.6 m behind it):

  1. file     three primitives M_<id>_tripo / _found / _seam with normals and one UV set, no tangents;
              L lies in X <= 0 and R in X >= 0; the generated surface starts at the ground and the
              foundation ends under it.
  2. closed   can a play camera see any part of a cut panel?  It must not: the panel (and the part of
              it that walls the room's side) is for the open pose only.
  3. open     can a play camera look through the room's inside at the backdrop?  Halves slid 2.28 m and
              swung 15 degrees, the room drawn 0.15 m deeper, as the game does.  The room has no side
              walls of its own: the two cut panels are its sides.

Exit code 0 when every building passes, 1 when one does not, 2 when a file is missing or unreadable.
Blender's Python is needed only for its ray-casting tree (mathutils); no scene is touched.
"""
import argparse
import json
import math
import os
import struct
import sys

import bpy  # noqa: F401  (the bpy wheel exposes mathutils only after it is imported)
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

HERE = os.path.dirname(os.path.abspath(__file__))
ROUND = os.path.dirname(HERE)
KIT = os.path.normpath(os.path.join(ROUND, "..", "kit_scenery"))
BUILDINGS = ("pk_dio_ege", "pk_dio_kap", "pk_dio_jpn", "pk_dio_prg", "pk_dio_kzy")

# the game's numbers (SunturnProbeDemo.cpp DrawFeelDioramasAndScenery, st_feel_lab camera)
OPEN_SLIDE = 2.28
OPEN_YAW_DEG = 15.0
ROOM_Y_SHIFT = 0.15
CAM_DIST = 15.8 + 4.60          # camera to the slot's pivot along Y
CAM_HEIGHT = 2.30               # above the walkway the heroine stands on
CAM_TARGET_HEIGHT = 1.82
CAM_VFOV_DEG = 25.0
SLOT_ABOVE_WALKWAY = (0.0, 0.6)   # the two slots of a chapter: level with the walkway, and 0.6 m above it
# the room's inside as drawn: between floor and ceiling slab, from the slabs' front edge to the back wall
ROOM_INSIDE = ((-2.30, -0.75 + ROOM_Y_SHIFT, 0.28), (2.30, 2.22 + ROOM_Y_SHIFT, 5.21))

CLOSED_OFFSETS = [0.25 + 0.5 * i for i in range(18)]            # 0.25 .. 8.75 m to the side
CLOSED_HEIGHTS = (1.4, 1.85, 2.3, 2.75, 3.2, 3.8)               # camera above the slot's ground
CLOSED_CELL = 0.04
OPEN_OFFSETS = (-6.0, -4.0, -2.0, 0.0, 2.0, 4.0, 6.0)
OPEN_IMAGE = (480, 270)
LIMIT_PANEL_SEEN_M2 = 0.005
LIMIT_LEAK_M2 = 0.02


# ---------------------------------------------------------------- GLB reading (no importer needed)
def read_glb(path):
    with open(path, "rb") as fh:
        data = fh.read()
    magic, _version, length = struct.unpack_from("<4sII", data, 0)
    if magic != b"glTF":
        raise ValueError(f"{path}: not a GLB file")
    off = 12
    js = None
    binc = b""
    while off + 8 <= length:
        clen, ctype = struct.unpack_from("<I4s", data, off)
        chunk = data[off + 8:off + 8 + clen]
        off += 8 + clen
        if ctype == b"JSON":
            js = json.loads(chunk.decode("utf-8"))
        elif ctype == b"BIN\x00":
            binc = chunk
    if js is None:
        raise ValueError(f"{path}: no JSON chunk")
    return js, binc


def accessor(js, binc, index):
    acc = js["accessors"][index]
    view = js["bufferViews"][acc["bufferView"]]
    dtype = {5120: np.int8, 5121: np.uint8, 5122: np.int16, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}[acc["componentType"]]
    width = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}[acc["type"]]
    start = view.get("byteOffset", 0) + acc.get("byteOffset", 0)
    item = np.dtype(dtype).itemsize * width
    stride = view.get("byteStride") or item
    if stride == item:
        arr = np.frombuffer(binc, dtype=dtype, count=acc["count"] * width, offset=start)
    else:
        raw = np.frombuffer(binc, dtype=np.uint8, count=(acc["count"] - 1) * stride + item, offset=start)
        idx = (np.arange(acc["count"])[:, None] * stride + np.arange(item)[None, :]).ravel()
        arr = raw[idx].view(dtype)
    return arr.reshape(acc["count"], width)


def node_matrix(node):
    if "matrix" in node:
        return np.array(node["matrix"], dtype=np.float64).reshape(4, 4).T
    m = np.eye(4)
    if "scale" in node:
        m = np.diag(list(node["scale"]) + [1.0]) @ m
    if "rotation" in node:
        x, y, z, w = node["rotation"]
        r = np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w), 0],
                      [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w), 0],
                      [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y), 0],
                      [0, 0, 0, 1]], dtype=np.float64)
        m = r @ m
    if "translation" in node:
        t = np.eye(4)
        t[:3, 3] = node["translation"]
        m = t @ m
    return m


GLTF_TO_BLENDER = np.array([[1, 0, 0, 0], [0, 0, -1, 0], [0, 1, 0, 0], [0, 0, 0, 1]], dtype=np.float64)


def load_mesh(path):
    """Triangles of a GLB in Blender metres (+X right, +Y away from the camera, +Z up).
    Returns (positions (n, 3), triangles (m, 3), material name per triangle, per-primitive facts)."""
    js, binc = read_glb(path)
    pos_all, tri_all, mat_all, prims = [], [], [], []
    count = 0

    def walk(index, parent):
        nonlocal count
        node = js["nodes"][index]
        m = parent @ node_matrix(node)
        if "mesh" in node:
            for prim in js["meshes"][node["mesh"]]["primitives"]:
                attrs = prim["attributes"]
                pos = accessor(js, binc, attrs["POSITION"]).astype(np.float64)
                pos = (np.c_[pos, np.ones(len(pos))] @ (GLTF_TO_BLENDER @ m).T)[:, :3]
                if "indices" in prim:
                    tri = accessor(js, binc, prim["indices"]).astype(np.int64).reshape(-1, 3)
                else:
                    tri = np.arange(len(pos), dtype=np.int64).reshape(-1, 3)
                name = js["materials"][prim["material"]]["name"] if "material" in prim else ""
                prims.append({"material": name, "triangles": int(len(tri)), "attributes": sorted(attrs)})
                pos_all.append(pos)
                tri_all.append(tri + count)
                mat_all.extend([name] * len(tri))
                count += len(pos)
        for child in node.get("children", []):
            walk(child, m)

    scene = js["scenes"][js.get("scene", 0)]
    for root in scene["nodes"]:
        walk(root, np.eye(4))
    return np.vstack(pos_all), np.vstack(tri_all), np.array(mat_all), prims


# ---------------------------------------------------------------- single-sided ray casting
class World:
    def __init__(self, parts):
        """parts: [(positions, triangles)] already placed."""
        pos, tri = [], []
        count = 0
        for p, t in parts:
            pos.append(p)
            tri.append(t + count)
            count += len(p)
        pos = np.vstack(pos)
        tri = np.vstack(tri)
        # the facing of every triangle from its own winding (glTF: counter-clockwise is the front)
        self.normals = np.cross(pos[tri[:, 1]] - pos[tri[:, 0]], pos[tri[:, 2]] - pos[tri[:, 0]])
        self.tree = BVHTree.FromPolygons(pos.tolist(), tri.tolist())

    def first_front_face(self, origin, direction, limit):
        """Distance to the first face that looks at the ray's origin (back faces are not drawn in the
        game and do not stop the ray), or None within `limit`."""
        o = Vector(origin)
        d = Vector(direction)
        travelled = 0.0
        for _ in range(96):
            hit = self.tree.ray_cast(o, d, limit - travelled)
            if hit[0] is None:
                return None
            n = self.normals[hit[2]]
            if n[0] * d.x + n[1] * d.y + n[2] * d.z < 0.0:
                return travelled + hit[3]
            step = hit[3] + 1e-4
            travelled += step
            if travelled >= limit:
                return None
            o = o + d * step
        return None


def placed(pos, dx=0.0, dy=0.0, yaw_deg=0.0):
    a = math.radians(yaw_deg)
    rot = np.array([[math.cos(a), -math.sin(a), 0.0], [math.sin(a), math.cos(a), 0.0], [0.0, 0.0, 1.0]])
    return pos @ rot.T + np.array([dx, dy, 0.0])


# ---------------------------------------------------------------- the three checks
def check_file(bid, side, pos, tri, mats, prims):
    problems = []
    want = [f"M_{bid}_tripo", f"M_{bid}_found", f"M_{bid}_seam"]
    names = [p["material"] for p in prims]
    if names != want:
        problems.append(f"materials are {names}, expected {want}")
    for p in prims:
        if p["attributes"] != ["NORMAL", "POSITION", "TEXCOORD_0"]:
            problems.append(f"{p['material']}: attributes {p['attributes']}")
    x = pos[:, 0]
    if side == "L" and x.max() > 1e-6:
        problems.append(f"L reaches X = {x.max():.4f}")
    if side == "R" and x.min() < -1e-6:
        problems.append(f"R reaches X = {x.min():.4f}")
    facts = {"triangles": int(len(tri)), "bounds_min_m": [round(float(v), 3) for v in pos.min(axis=0)],
             "bounds_max_m": [round(float(v), 3) for v in pos.max(axis=0)]}
    for key, name in (("generated_surface_min_z", want[0]), ("foundation_max_z", want[1]), ("foundation_min_z", want[1])):
        sel = np.unique(tri[mats == name])
        if sel.size:
            z = pos[sel, 2]
            facts[key] = round(float(z.max() if key == "foundation_max_z" else z.min()), 4)
    if facts.get("generated_surface_min_z", 0.0) < -0.002:
        problems.append(f"generated surface goes below the ground: {facts['generated_surface_min_z']} m")
    if facts.get("foundation_max_z", -1.0) > 0.0:
        problems.append(f"foundation shows above the ground: up to {facts['foundation_max_z']} m")
    return facts, problems


def panel_cells(pos, tri, mats, bid, side):
    """The CLOSED_CELL-sized cells whose centre the cut panel of one half covers: a set of (iy, iz),
    the cell's centre being ((iy + 0.5) cell, (iz + 0.5) cell) in (Y, Z)."""
    seam = tri[mats == f"M_{bid}_seam"]
    xs = np.abs(pos[seam][:, :, 0])
    cap = seam[(xs.max(axis=1) < 0.0015) & (xs.min(axis=1) > 0.0005)]     # the panel sits 1 mm behind the cut plane
    if not len(cap):
        return set()
    p = pos[cap]
    y0, y1 = p[:, :, 1].min(axis=1), p[:, :, 1].max(axis=1)
    z0, z1 = p[:, :, 2].min(axis=1), p[:, :, 2].max(axis=1)
    cells = set()
    c = CLOSED_CELL
    for a, b, lo, hi in zip(y0, y1, z0, z1):
        for iy in range(int(math.ceil(a / c - 0.5)), int(math.floor(b / c - 0.5)) + 1):
            for iz in range(int(math.ceil(lo / c - 0.5)), int(math.floor(hi / c - 0.5)) + 1):
                cells.add((iy, iz))
    return cells


def check_closed(bid, halves):
    """Which cells of each cut panel can a play camera see while the building is closed?

    A cell on the panel's own rim (a neighbour is not panel) is counted apart: there the panel
    overlaps the true outline by a centimetre or so under the gilded strip, in plain brass, and a
    4 cm cell cannot tell that from the strip.  A cell inside the panel that a camera can see is a
    fault: a sheet of panel standing in open air."""
    world = World([(halves["L"][0], halves["L"][1]), (halves["R"][0], halves["R"][1])])
    out = {}
    worst = 0.0
    c = CLOSED_CELL
    for side in ("L", "R"):
        cells = panel_cells(halves[side][0], halves[side][1], halves[side][2], bid, side)
        x = -0.001 if side == "L" else 0.001
        sign = 1.0 if side == "L" else -1.0                # L's panel looks toward +X: only cameras there face it
        cams = [Vector((sign * off, -CAM_DIST, h)) for off in CLOSED_OFFSETS for h in CLOSED_HEIGHTS]
        inside, rim = [], []
        tested = 0
        for iy, iz in sorted(cells):
            if (iz + 0.5) * c <= 0.0:                      # under the ground line the panel is the foundation's own section
                continue
            tested += 1
            p = Vector((x, (iy + 0.5) * c, (iz + 0.5) * c))
            for cam in cams:
                d = p - cam
                dist = d.length
                if world.first_front_face(cam, d / dist, dist - 1e-3) is None:
                    on_rim = any((iy + a, iz + b) not in cells for a in (-1, 0, 1) for b in (-1, 0, 1))
                    (rim if on_rim else inside).append((round(p.y, 2), round(p.z, 2)))
                    break
        area = len(inside) * c * c
        worst = max(worst, area)
        entry = {"panel_cells_above_ground": tested, "inside_cells_a_camera_can_see": len(inside),
                 "seen_inside_m2": round(area, 4), "rim_cells_a_camera_can_see": len(rim)}
        if inside:
            entry["seen_inside_y_z_m"] = [list(v) for v in inside[:60]]
        if rim:
            entry["seen_rim_y_z_m"] = [list(v) for v in rim[:60]]
        out[side] = entry
    return out, worst


def check_open(halves, room):
    parts = [(placed(halves["L"][0], dx=-OPEN_SLIDE, yaw_deg=-OPEN_YAW_DEG), halves["L"][1]),
             (placed(halves["R"][0], dx=OPEN_SLIDE, yaw_deg=OPEN_YAW_DEG), halves["R"][1])]
    if room is not None:
        parts.append((placed(room[0], dy=ROOM_Y_SHIFT), room[1]))
    world = World(parts)
    lo = np.array(ROOM_INSIDE[0])
    hi = np.array(ROOM_INSIDE[1])
    w, h = OPEN_IMAGE
    tan_v = math.tan(math.radians(CAM_VFOV_DEG) * 0.5)
    tan_h = tan_v * w / h
    out = {}
    worst = 0.0
    for above in SLOT_ABOVE_WALKWAY:
        row = {}
        for off in OPEN_OFFSETS:
            cam = np.array([off, -CAM_DIST, CAM_HEIGHT - above])
            target = np.array([off, -4.60, CAM_TARGET_HEIGHT - above])
            fwd = target - cam
            fwd /= np.linalg.norm(fwd)
            right = np.cross(fwd, [0.0, 0.0, 1.0])
            right /= np.linalg.norm(right)
            up = np.cross(right, fwd)
            footprint = (2.0 * tan_v * (hi[1] - cam[1]) / h) ** 2        # one pixel on the room's back wall, m2
            leak = 0
            for py in range(h):
                v = (1.0 - 2.0 * (py + 0.5) / h) * tan_v
                for px in range(w):
                    u = (2.0 * (px + 0.5) / w - 1.0) * tan_h
                    d = fwd + u * right + v * up
                    d /= np.linalg.norm(d)
                    # does the ray pass through the room's inside at all?
                    t0, t1 = -1e30, 1e30
                    for axis in range(3):
                        if abs(d[axis]) < 1e-12:
                            if not (lo[axis] <= cam[axis] <= hi[axis]):
                                t1 = -1.0
                            continue
                        a = (lo[axis] - cam[axis]) / d[axis]
                        b = (hi[axis] - cam[axis]) / d[axis]
                        if a > b:
                            a, b = b, a
                        t0 = max(t0, a)
                        t1 = min(t1, b)
                    if t1 <= max(t0, 0.0) + 1e-9:
                        continue
                    if world.first_front_face(cam, d, 200.0) is None:
                        leak += 1
            area = leak * footprint
            worst = max(worst, area)
            row[f"{off:+.0f}"] = round(area, 3)
        out[f"slot {above:.1f} m above the walkway"] = row
    return out, worst


def main():
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    ap = argparse.ArgumentParser()
    ap.add_argument("--halves-dir", default=ROUND)
    ap.add_argument("--only", nargs="*", default=None)
    ap.add_argument("--report", default=None)
    a = ap.parse_args()
    ids = a.only or list(BUILDINGS)
    unknown = [i for i in ids if i not in BUILDINGS]
    if unknown:
        print("unknown building id:", ", ".join(unknown))
        return 2
    report = {"halves_dir": os.path.abspath(a.halves_dir), "limits": {"panel_seen_m2": LIMIT_PANEL_SEEN_M2, "leak_m2": LIMIT_LEAK_M2},
              "buildings": {}}
    failed = False
    for bid in ids:
        entry = {"problems": []}
        halves = {}
        try:
            for side in ("L", "R"):
                halves[side] = load_mesh(os.path.join(a.halves_dir, f"{bid}_{side}.glb"))
            room_path = os.path.join(KIT, f"{bid}_in.glb")
            room = load_mesh(room_path) if os.path.isfile(room_path) else None
        except (OSError, ValueError, KeyError) as exc:
            print(f"{bid}: cannot read: {exc}")
            return 2
        entry["file"] = {}
        for side in ("L", "R"):
            facts, problems = check_file(bid, side, *halves[side])
            entry["file"][side] = facts
            entry["problems"] += [f"{side}: {p}" for p in problems]
        entry["closed_panel"], seen = check_closed(bid, halves)
        if seen > LIMIT_PANEL_SEEN_M2:
            entry["problems"].append(f"closed: a play camera can see {seen:.3f} m2 of the inside of a cut panel")
        if room is None:
            entry["problems"].append("the room file is missing: the open pose was checked without it")
        entry["open_leak_m2_by_camera_offset"], leak = check_open(halves, room)
        if leak > LIMIT_LEAK_M2:
            entry["problems"].append(f"open: a play camera sees through the room ({leak:.3f} m2 at the worst camera)")
        report["buildings"][bid] = entry
        failed = failed or bool(entry["problems"])
        f_l, f_r = entry["file"]["L"], entry["file"]["R"]
        cp = entry["closed_panel"]
        print(f"{bid}: {'FAIL' if entry['problems'] else 'ok'}  triangles {f_l['triangles']}/{f_r['triangles']}  "
              f"foundation top {f_l.get('foundation_max_z')}/{f_r.get('foundation_max_z')} m  "
              f"closed: panel seen inside {cp['L']['seen_inside_m2']}/{cp['R']['seen_inside_m2']} m2, "
              f"rim cells {cp['L']['rim_cells_a_camera_can_see']}/{cp['R']['rim_cells_a_camera_can_see']}  "
              f"open: worst leak {leak:.3f} m2", flush=True)
        for p in entry["problems"]:
            print("    -", p)
    out = a.report or os.path.join(ROUND, "_work", "halves_check.json")
    os.makedirs(os.path.dirname(out), exist_ok=True)
    tmp = out + ".tmp"
    with open(tmp, "w", encoding="utf-8") as fh:
        json.dump(report, fh, indent=2, allow_nan=False)
    os.replace(tmp, out)
    print("report:", out)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
