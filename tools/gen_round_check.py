#!/usr/bin/env python3
"""gen_round_check.py - before a generation round's pieces are imported: would any of them collide with what is already
on the PC, and how was the chapters' own scenery made? (docs/design/env/rework_generation_plan.md section 11, checks 1
and 2; docs/handoff/briefs/rework_gen_roundA_pc.md)

    python -I tools/gen_round_check.py --round A
        [--manifest <gen_manifest.json>]     default: Sunturn/Content/Sunturn/Data/gen_manifest.json (missing: skipped)
        [--meshes <SourceAssets/meshes>]     default: Sunturn/SourceAssets/meshes
        [--data <Content/Sunturn/Data>]      default: Sunturn/Content/Sunturn/Data

1. The round's ids: every intent in SourceAssets/meshes/tripo_rework/_cfg/round<R>/<id>.json, its slices with it, and
   the set it goes to (props, env, mem). An id COLLIDES when
     - a .glb of that name is in a meshes folder other than its own set's (kit_scenery, kit_organic, kit_world, ...):
       a full run of the setup would see the id twice and keep the first file;
     - gen_manifest.json has an entry for it outside the setup's own folder for its set (Gen/Props/<id>/,
       Gen/Env/<id>/, Gen/Mem/<id>/): a run of the named sets keeps an entry with a cooked home of its own and never
       imports the generated piece over it ("kept where they are").
   A prop's own entry under Gen/Props/<id>/ is its code-built stand-in: replaced in place, not a collision.
2. The chapters' scenery (check 1, a minute's reading, no credits): every static the chapter files name that is not an
   engine shape, with where its .glb is (folder), its cozykit sidecar's generator and whether it says "standin", and
   its manifest entry's folder. Code-built ones are stand-ins too (DIRECTOR_NOTES 54), the ground she walks on first:
   the plan's round Z.

Exit code: 0 = no collision (the import may go on), 2 = a collision (each is named; stop the round and report it),
1 = a file or the command line is wrong. Plain Python 3, no Unreal.
"""
import argparse
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
MESHES = os.path.join(REPO, "Sunturn", "SourceAssets", "meshes")
DATA = os.path.join(REPO, "Sunturn", "Content", "Sunturn", "Data")
ROOTS = {"props": "/Game/Sunturn/Gen/Props", "env": "/Game/Sunturn/Gen/Env", "mem": "/Game/Sunturn/Gen/Mem"}
CHAPTER_FILES = ("probe_feel.json", "probe_chapter2.json", "probe_chapter3.json", "probe_chapter4.json",
                 "probe_chapter5.json")


class Problem(Exception):
    pass


def load_json(path):
    try:
        with open(path, "rb") as fh:
            return json.loads(fh.read().decode("utf-8-sig"))
    except (OSError, ValueError) as exc:
        raise Problem("%s: %s" % (path, exc))


def round_ids(meshes, rnd):
    """{id: set} of a round's pieces and their slices (the intents)."""
    folder = os.path.join(meshes, "tripo_rework", "_cfg", "round%s" % rnd)
    if not os.path.isdir(folder):
        raise Problem("no intents for round %s: %s" % (rnd, folder))
    ids = {}
    for name in sorted(os.listdir(folder)):
        if not name.endswith(".json"):
            continue
        it = load_json(os.path.join(folder, name))
        st = it.get("set")
        if st not in ROOTS:
            raise Problem("%s: set %r (props, env or mem)" % (name, st))
        ids[it["id"]] = st
        for s in it.get("slices") or []:
            ids[s["id"]] = st
    if not ids:
        raise Problem("no intents in %s" % folder)
    return ids


def glbs(meshes):
    """{id: [folder relative to meshes]} of every .glb the setup would scan ("_" and "." folders and dot-files skipped)
    and, apart, of every .glb at all (a dot-file or one in a working folder is listed for the scenery's table)."""
    seen = {}
    for folder, dirs, files in os.walk(meshes):
        dirs[:] = sorted(d for d in dirs if not d.startswith(("_", ".")))
        for f in sorted(files):
            if f.lower().endswith(".glb") and not f.startswith("."):
                rel = os.path.relpath(folder, meshes).replace(os.sep, "/")
                seen.setdefault(f[:-4], []).append(rel)
    return seen


def sidecar_of(meshes, rel, aid):
    path = os.path.join(meshes, rel, aid + ".asset.json")
    if not os.path.isfile(path):
        return None
    try:
        return load_json(path)
    except Problem:
        return None


def chapter_statics(data):
    out = {}
    for name in CHAPTER_FILES:
        path = os.path.join(data, name)
        if not os.path.isfile(path):
            continue
        root = load_json(path)
        for s in root.get("statics") or []:
            a = s.get("asset", "")
            if a and not a.startswith("shape_"):
                out.setdefault(a, set()).add(name)
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(description="before a generation round's import: collisions, and the scenery's makers")
    ap.add_argument("--round", default="A")
    ap.add_argument("--manifest", default=os.path.join(DATA, "gen_manifest.json"))
    ap.add_argument("--meshes", default=MESHES)
    ap.add_argument("--data", default=DATA)
    a = ap.parse_args(argv)
    try:
        ids = round_ids(a.meshes, a.round)
        manifest = load_json(a.manifest) if os.path.isfile(a.manifest) else None
    except Problem as exc:
        sys.stderr.write("gen_round_check: %s\n" % exc)
        return 1
    found = glbs(a.meshes)
    meshes_m = (manifest or {}).get("meshes") or {}
    problems = []
    print("round %s: %d ids (%s)" % (a.round, len(ids), ", ".join("%s %d" % (s, sum(1 for v in ids.values() if v == s))
                                                                  for s in sorted(set(ids.values())))))
    for aid, st in sorted(ids.items()):
        where = [f for f in found.get(aid, []) if f != st]
        if where:
            problems.append("%s: a .glb of this name is already in meshes/%s (its round's set is %s)"
                            % (aid, ", meshes/".join(where), st))
        e = meshes_m.get(aid)
        path = e.get("path") if isinstance(e, dict) else None
        if isinstance(path, str) and not path.startswith(ROOTS[st] + "/" + aid + "/"):
            problems.append("%s: gen_manifest.json already places it at %s (not %s/%s/): the import would keep that"
                            % (aid, path, ROOTS[st], aid))
    if manifest is None:
        print("gen_manifest.json: not found at %s (only the files were compared)" % a.manifest)
    # check 1: the chapters' scenery
    stat = chapter_statics(a.data)
    print("")
    print("the chapters' scenery (%d ids the chapter files place; check 1 of the plan, section 11):" % len(stat))
    print("| id | chapters | .glb in meshes/ | sidecar generator | standin | manifest folder |")
    print("|---|---|---|---|---|---|")
    counts = {}
    for aid in sorted(stat):
        folders = found.get(aid, [])
        gen, standin = "-", "-"
        for rel in folders:
            sc = sidecar_of(a.meshes, rel, aid)
            if sc is not None:
                gen = str(sc.get("generator") or "?")
                standin = "yes" if sc.get("standin") else "no"
                break
        e = meshes_m.get(aid)
        mpath = e.get("path") if isinstance(e, dict) else None
        mfold = "-"
        if isinstance(mpath, str) and mpath:
            cut = mpath.find("/" + aid + "/")
            mfold = mpath[:cut] if cut > 0 else mpath.rsplit("/", 1)[0]
        chs = ",".join(sorted(re.sub(r"\D", "", c) or "1" for c in stat[aid]))
        print("| %s | %s | %s | %s | %s | %s |" % (aid, chs, ", ".join(folders) or "none", gen, standin, mfold))
        key = folders[0] if folders else "none"
        counts[key] = counts.get(key, 0) + 1
    print("by folder: " + (", ".join("%s %d" % kv for kv in sorted(counts.items())) or "none"))
    print("")
    if problems:
        for p in problems:
            print("COLLISION " + p)
        print("DUR: %d kimlik zaten var; turu durdurun ve rapor edin. / STOP: %d ids already exist; stop the round and "
              "report them." % (len(problems), len(problems)))
        return 2
    print("TAMAM: turun hicbir kimligi baska bir yerde yok. / OK: none of the round's ids is anywhere else.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
