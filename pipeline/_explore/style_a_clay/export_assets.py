"""Export proof, step 1: build hero tree, cottage and Lale's puppet parts, bake and export them
to GLB exactly per TECH_SPEC 6.1, then verify every file by parsing it back.

usage: /opt/sunturn/venv/bin/python export_assets.py
writes: /tmp/sunturn-style-a_clay/glb/*.glb, rig_lale.json, export_report.json
"""
import json
import math
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import bpy  # noqa: E402
from mathutils import Matrix, Vector  # noqa: E402

from clay import buildings as B  # noqa: E402
from clay import characters as CH  # noqa: E402
from clay import core as C  # noqa: E402
from clay import export as E  # noqa: E402
from clay import nature as N  # noqa: E402

OUT = "/tmp/sunturn-style-a_clay/glb"

LALE_BUDGET = {"head": (3000, 512), "hat": (1400, 256), "torso": (1800, 512), "pack": (1800, 256),
               "braid": (600, 128), "pelvis": (500, 128), "astrolabe": (400, 128)}
LALE_DEFAULT = (700, 128)


def main():
    os.makedirs(OUT, exist_ok=True)
    report = []
    t0 = time.time()
    C.reset_scene()

    def run(src, asset_id, budget, tex, origin=None):
        t = time.time()
        hi_tris = C.tri_count(src)
        lo, img = E.make_export_mesh(src, asset_id, budget, tex_px=tex, out_dir=OUT)
        if origin is not None:
            lo.data.transform(Matrix.Translation(-Vector(origin)))
        path = E.export_glb(lo, os.path.join(OUT, asset_id + ".glb"))
        E.patch_foliage_mask(path)
        rep = E.verify_glb(path, budget)
        rep["authoring_triangles"] = hi_tris
        rep["texture_px"] = tex
        rep["seconds"] = round(time.time() - t, 1)
        report.append(rep)
        print("[export] %-26s hi %7d -> %5d tris, %4dpx, %6.1f KB, ok=%s, %.1fs" % (
            asset_id, hi_tris, rep["triangles"], tex, rep["kb"], rep["ok"], rep["seconds"]))
        bpy.data.objects.remove(lo)
        return rep

    # ---- hero tree: trunk ('opaque') + canopy ('foliage') as ONE mesh
    t, can = N.hero_tree("tree_hero")
    tree = C.join([t, can], "tree_src")
    run(tree, "kap_tree_hero", 7000, 1024)
    bpy.data.objects.remove(tree)
    # ---- cottage: 'opaque' + 'emit_window'
    cot = B.cottage("cottage_src")
    run(cot, "kap_cottage", 20000, 1024)
    bpy.data.objects.remove(cot)
    # ---- Lale: one GLB per rigid part, origin at the joint pivot; rig json with pivots/parents
    P = CH.build_lale()
    rig = {"id": "lale", "space": "blender_B (x right, y depth, z up), metres, rest pose", "joints": []}
    for part, ob in P.parts.items():
        mw = ob.matrix_world.copy()
        ob.parent = None
        ob.matrix_world = mw
    bpy.context.view_layer.update()
    for part, ob in P.parts.items():
        pivot = tuple(ob.matrix_world.translation)
        rig["joints"].append({"part": part, "asset": "chr_lale_" + part, "pivot": [round(v, 5) for v in pivot],
                              "parent": P.parent[part]})
        budget, tex = LALE_BUDGET.get(part, LALE_DEFAULT)
        run(ob, "chr_lale_" + part, budget, tex, origin=pivot)
    with open(os.path.join(OUT, "rig_lale.json"), "w") as f:
        json.dump(rig, f, indent=1)
    with open(os.path.join(OUT, "export_report.json"), "w") as f:
        json.dump(report, f, indent=1)
    tot = sum(r["triangles"] for r in report if r["file"].startswith("chr_lale"))
    kb = sum(r["kb"] for r in report if r["file"].startswith("chr_lale"))
    print("[export] Lale total: %d tris, %.1f KB in %d parts" % (tot, kb, len(P.parts)))
    print("[export] all ok: %s  (%.1fs)" % (all(r["ok"] for r in report), time.time() - t0))


if __name__ == "__main__":
    main()
