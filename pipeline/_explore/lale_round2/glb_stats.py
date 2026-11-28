#!/usr/bin/env python3
"""glb_stats.py - print what a GLB (binary glTF 2.0) contains, with no third-party modules.

Usage:  python glb_stats.py FILE.glb [FILE2.glb ...] [--json]

Per file: size, meshes / primitives / materials, triangles and vertices, textures (pixel size and
encoding, read from the embedded image bytes), skins (joint count and names), animation clips
(name, length, key-frame count, fps estimate), and the bounding box. The box is taken from the
POSITION accessors' min / max, transformed by the node hierarchy (TRS or matrix) of every node that
uses the mesh, so it is in glTF scene units (metres, +Y up). --json prints one JSON object per file.
"""
import json
import math
import os
import struct
import sys

COMPONENT_SIZE = {5120: 1, 5121: 1, 5122: 2, 5123: 2, 5125: 4, 5126: 4}


def read_glb(path):
    with open(path, "rb") as f:
        data = f.read()
    magic, version, length = struct.unpack_from("<III", data, 0)
    if magic != 0x46546C67:
        raise ValueError("not a GLB file (bad magic)")
    offset, gltf, binary = 12, None, b""
    while offset < min(length, len(data)):
        chunk_len, chunk_type = struct.unpack_from("<II", data, offset)
        chunk = data[offset + 8: offset + 8 + chunk_len]
        if chunk_type == 0x4E4F534A:      # JSON
            gltf = json.loads(chunk.decode("utf-8"))
        elif chunk_type == 0x004E4942:    # BIN
            binary = chunk
        offset += 8 + chunk_len
    if gltf is None:
        raise ValueError("no JSON chunk")
    return version, gltf, binary


def image_info(blob):
    """(encoding, width, height) from PNG / JPEG / WebP bytes."""
    if blob[:8] == b"\x89PNG\r\n\x1a\n":
        w, h = struct.unpack(">II", blob[16:24])
        return "png", w, h
    if blob[:2] == b"\xff\xd8":
        i = 2
        while i < len(blob) - 9:
            if blob[i] != 0xFF:
                i += 1
                continue
            marker = blob[i + 1]
            if marker in (0xC0, 0xC1, 0xC2, 0xC3, 0xC5, 0xC6, 0xC7, 0xC9, 0xCA, 0xCB, 0xCD, 0xCE, 0xCF):
                h, w = struct.unpack(">HH", blob[i + 5:i + 9])
                return "jpeg", w, h
            seg = struct.unpack(">H", blob[i + 2:i + 4])[0]
            i += 2 + seg
        return "jpeg", 0, 0
    if blob[:4] == b"RIFF" and blob[8:12] == b"WEBP":
        kind = blob[12:16]
        if kind == b"VP8 ":
            w, h = struct.unpack("<HH", blob[26:30])
            return "webp", w & 0x3FFF, h & 0x3FFF
        if kind == b"VP8L":
            b = blob[21:25]
            w = 1 + (((b[1] & 0x3F) << 8) | b[0])
            h = 1 + (((b[3] & 0x0F) << 10) | (b[2] << 2) | ((b[1] & 0xC0) >> 6))
            return "webp", w, h
        if kind == b"VP8X":
            w = 1 + int.from_bytes(blob[24:27], "little")
            h = 1 + int.from_bytes(blob[27:30], "little")
            return "webp", w, h
        return "webp", 0, 0
    if blob[:4] == b"\xabKTX":
        return "ktx2", 0, 0
    return "unknown", 0, 0


def mat_mul(a, b):
    return [[sum(a[i][k] * b[k][j] for k in range(4)) for j in range(4)] for i in range(4)]


def node_matrix(node):
    if "matrix" in node:
        m = node["matrix"]          # column-major
        return [[m[c * 4 + r] for c in range(4)] for r in range(4)]
    tx, ty, tz = node.get("translation", [0, 0, 0])
    qx, qy, qz, qw = node.get("rotation", [0, 0, 0, 1])
    sx, sy, sz = node.get("scale", [1, 1, 1])
    r = [[1 - 2 * (qy * qy + qz * qz), 2 * (qx * qy - qz * qw), 2 * (qx * qz + qy * qw)],
         [2 * (qx * qy + qz * qw), 1 - 2 * (qx * qx + qz * qz), 2 * (qy * qz - qx * qw)],
         [2 * (qx * qz - qy * qw), 2 * (qy * qz + qx * qw), 1 - 2 * (qx * qx + qy * qy)]]
    return [[r[0][0] * sx, r[0][1] * sy, r[0][2] * sz, tx],
            [r[1][0] * sx, r[1][1] * sy, r[1][2] * sz, ty],
            [r[2][0] * sx, r[2][1] * sy, r[2][2] * sz, tz],
            [0, 0, 0, 1]]


def stats(path):
    version, g, binary = read_glb(path)
    accessors = g.get("accessors", [])
    views = g.get("bufferViews", [])
    meshes = g.get("meshes", [])
    out = {"file": os.path.basename(path), "file_bytes": os.path.getsize(path), "gltf_version": version,
           "generator": g.get("asset", {}).get("generator", ""),
           "meshes": len(meshes), "primitives": 0, "materials": len(g.get("materials", [])),
           "material_names": [m.get("name", "") for m in g.get("materials", [])],
           "nodes": len(g.get("nodes", [])), "triangles": 0, "vertices": 0,
           "extensions_used": g.get("extensionsUsed", []),
           "textures": [], "bbox_min": None, "bbox_max": None, "bbox_size": None,
           "skins": len(g.get("skins", [])), "animations": len(g.get("animations", []))}
    mesh_tris = []
    for mesh in meshes:
        tris = 0
        for prim in mesh.get("primitives", []):
            out["primitives"] += 1
            pos = prim.get("attributes", {}).get("POSITION")
            vcount = accessors[pos]["count"] if pos is not None else 0
            out["vertices"] += vcount
            mode = prim.get("mode", 4)
            n = accessors[prim["indices"]]["count"] if "indices" in prim else vcount
            if mode == 4:
                tris += n // 3
            elif mode in (5, 6):
                tris += max(0, n - 2)
        mesh_tris.append(tris)
    for i, img in enumerate(g.get("images", [])):
        info = {"index": i, "name": img.get("name", ""), "mime": img.get("mimeType", "")}
        if "bufferView" in img:
            v = views[img["bufferView"]]
            blob = binary[v.get("byteOffset", 0): v.get("byteOffset", 0) + v["byteLength"]]
            enc, w, h = image_info(blob)
            info.update({"encoding": enc, "width": w, "height": h, "bytes": v["byteLength"]})
        else:
            info.update({"encoding": "external", "uri": img.get("uri", "")[:60]})
        out["textures"].append(info)
    # Bounding box through the node hierarchy; triangles counted per mesh instance.
    lo = [math.inf] * 3
    hi = [-math.inf] * 3
    nodes = g.get("nodes", [])
    scenes = g.get("scenes", [])
    roots = scenes[g.get("scene", 0)]["nodes"] if scenes else list(range(len(nodes)))
    instanced_tris = 0
    stack = [(r, [[1, 0, 0, 0], [0, 1, 0, 0], [0, 0, 1, 0], [0, 0, 0, 1]]) for r in roots]
    while stack:
        idx, parent = stack.pop()
        node = nodes[idx]
        world = mat_mul(parent, node_matrix(node))
        if "mesh" in node:
            instanced_tris += mesh_tris[node["mesh"]]
            for prim in meshes[node["mesh"]].get("primitives", []):
                pos = prim.get("attributes", {}).get("POSITION")
                if pos is None or "min" not in accessors[pos]:
                    continue
                mn, mx = accessors[pos]["min"], accessors[pos]["max"]
                for cx in (mn[0], mx[0]):
                    for cy in (mn[1], mx[1]):
                        for cz in (mn[2], mx[2]):
                            p = [sum(world[r][c] * v for c, v in enumerate((cx, cy, cz, 1))) for r in range(3)]
                            lo = [min(a, b) for a, b in zip(lo, p)]
                            hi = [max(a, b) for a, b in zip(hi, p)]
        for child in node.get("children", []):
            stack.append((child, world))
    # Skins: joint count and names (node names), root joint.
    out["skin_details"] = []
    for skin in g.get("skins", []):
        joints = skin.get("joints", [])
        out["skin_details"].append({
            "name": skin.get("name", ""), "joint_count": len(joints),
            "root": nodes[skin["skeleton"]].get("name", "") if "skeleton" in skin else "",
            "joints": [nodes[j].get("name", "#%d" % j) for j in joints]})
    # Animations: clip name, channel count, length (max input time) and key-frame count.
    out["animation_details"] = []
    for anim in g.get("animations", []):
        length, keys = 0.0, 0
        for sampler in anim.get("samplers", []):
            acc = accessors[sampler["input"]]
            if "max" in acc:
                length = max(length, float(acc["max"][0]))
            keys = max(keys, acc["count"])
        out["animation_details"].append({"name": anim.get("name", ""), "channels": len(anim.get("channels", [])),
                                         "length_s": round(length, 3), "keyframes": keys,
                                         "fps_estimate": round((keys - 1) / length, 1) if length > 0 and keys > 1 else None})
    out["triangles"] = instanced_tris if instanced_tris else sum(mesh_tris)
    if lo[0] != math.inf:
        out["bbox_min"] = [round(v, 4) for v in lo]
        out["bbox_max"] = [round(v, 4) for v in hi]
        out["bbox_size"] = [round(b - a, 4) for a, b in zip(lo, hi)]
    return out


def main(argv):
    as_json = "--json" in argv
    files = [a for a in argv if a != "--json"]
    if not files:
        print(__doc__)
        return 2
    for path in files:
        try:
            s = stats(path)
        except Exception as exc:   # report and continue with the next file
            print("%s: ERROR %s" % (path, exc))
            continue
        if as_json:
            print(json.dumps(s))
            continue
        print("== %s  (%.2f MB, generator %s)" % (s["file"], s["file_bytes"] / 1048576.0, s["generator"]))
        print("   meshes %d, primitives %d, materials %d %s, nodes %d, skins %d, animations %d"
              % (s["meshes"], s["primitives"], s["materials"], s["material_names"], s["nodes"], s["skins"], s["animations"]))
        print("   triangles %d, vertices %d" % (s["triangles"], s["vertices"]))
        for t in s["textures"]:
            print("   texture %d %s: %s %sx%s (%s bytes)" % (t["index"], t["name"], t.get("encoding"), t.get("width"), t.get("height"), t.get("bytes")))
        print("   bbox min %s max %s size %s (glTF units, +Y up)" % (s["bbox_min"], s["bbox_max"], s["bbox_size"]))
        if s["extensions_used"]:
            print("   extensions %s" % s["extensions_used"])
        for sk in s["skin_details"]:
            print("   skin %r: %d joints, root %r" % (sk["name"], sk["joint_count"], sk["root"]))
            print("     joints: %s" % ", ".join(sk["joints"]))
        for an in s["animation_details"]:
            print("   animation %r: %.3f s, %d keyframes (~%s fps), %d channels"
                  % (an["name"], an["length_s"], an["keyframes"], an["fps_estimate"], an["channels"]))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
