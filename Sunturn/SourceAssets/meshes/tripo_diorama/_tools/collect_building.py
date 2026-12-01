"""Write one building's facts into ..\\manifest.json from the files on disk.

    python -I collect_building.py <building id> [--status ready] [--note "..."]

Reads _cfg/<id>.json (the fit settings), _work/<id>_split_report.json (the fit and the halves), the raw generator
file and the paid call that made it (paid_calls in manifest.json), and stores them under buildings.<id>.
The request texts are taken from the call's own "request" record when it has one (tripo_api.py writes it at
submit time).  The older calls have none: for them the texts are put together from _cfg/prompts_final.json
(the Studio MCP calls) or _cfg/prompts_api.json (the OpenAPI calls).  The raw file may carry its old name
<id>_tripo_raw.glb or the new one with a leading dot.  Nothing is written when the raw file lies outside the
round folder or when no paid call can be named for it.
"""
import argparse
import hashlib
import json
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROUND = os.path.dirname(HERE)
MANIFEST = os.path.join(ROUND, "manifest.json")

CHAPTERS = {
    "pk_dio_ege": ("I", "Saatli (Aegean town)", "probe_feel"),
    "pk_dio_kap": ("II", "Kapadokya", "probe_chapter2"),
    "pk_dio_jpn": ("III", "Kyoto", "probe_chapter3"),
    "pk_dio_prg": ("IV", "Prag (canal city)", "probe_chapter4"),
    "pk_dio_kzy": ("V", "Kuzey (fjord)", "probe_chapter5"),
}


def sha1(path):
    h = hashlib.sha1()
    with open(path, "rb") as fh:
        for chunk in iter(lambda: fh.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def glb_stats(path):
    with open(path, "rb") as fh:
        _magic, _version, _length = struct.unpack("<4sII", fh.read(12))
        clen, _ctype = struct.unpack("<I4s", fh.read(8))
        js = json.loads(fh.read(clen).decode("utf-8"))
    accs = js.get("accessors", [])
    tris = 0
    verts = 0
    for m in js.get("meshes", []):
        for p in m.get("primitives", []):
            if "indices" in p:
                tris += accs[p["indices"]]["count"] // 3
            if "POSITION" in p.get("attributes", {}):
                verts += accs[p["attributes"]["POSITION"]]["count"]
    bvs = js.get("bufferViews", [])
    images = []
    for im in js.get("images", []):
        bv = bvs[im["bufferView"]] if "bufferView" in im else {}
        images.append({"name": im.get("name"), "mime": im.get("mimeType"), "bytes": bv.get("byteLength")})
    return {"generator": js.get("asset", {}).get("generator"), "extensions_required": js.get("extensionsRequired"),
            "triangles": tris, "vertices": verts, "materials": [m.get("name") for m in js.get("materials", [])],
            "images": images}


def rel(path):
    return os.path.relpath(path, ROUND).replace(os.sep, "/")


def find_raw(src):
    """The raw file the fit settings name: as written, or under its other name (with or without the leading dot).
    A relative path is looked for beside the fit file and under the round folder."""
    starts = [src] if os.path.isabs(src) else [os.path.join(ROUND, "_cfg", src), os.path.join(ROUND, src)]
    tried = []
    for path in starts:
        folder, name = os.path.split(os.path.normpath(path))
        tried += [os.path.join(folder, name), os.path.join(folder, name[1:] if name.startswith(".") else "." + name)]
    for path in tried:
        if os.path.isfile(path):
            return path
    raise SystemExit(f"the raw file of the fit settings does not exist, also not under its other name (with or without "
                     f"the leading dot): {tried[0]}.  Nothing written")


def inside_round(path):
    """True when the file lies in the round folder.  The spellings are evened out first: the same folder typed
    with another letter case must not count as outside."""
    return os.path.normcase(os.path.abspath(path)).startswith(os.path.normcase(os.path.abspath(ROUND)) + os.sep)


def raw_key(path):
    """A raw file's path relative to the round folder, made comparable: case and slashes evened out and the
    leading dot of the name left out (the first five downloads got their dot after the calls were recorded)."""
    folder, name = os.path.split(os.path.normcase(os.path.normpath(path)))
    return os.path.join(folder, name.lstrip("."))


def call_for(man, bid, raw_rel, raw_sha1):
    """The paid call that made this raw file: the one that records the file, else the last successful call of
    the building that records no other file.  Stops when there is none."""
    calls = [c for c in man.get("paid_calls", []) if isinstance(c, dict)]
    named = [c for c in calls if isinstance(c.get("raw_file"), str) and raw_key(c["raw_file"]) == raw_key(raw_rel)]
    if named:
        call = named[-1]
        if call.get("building") != bid:
            raise SystemExit(f"paid call n={call.get('n')} records {raw_rel} as the download of {call.get('building')}, "
                             f"not of {bid}.  Nothing written")
        if call.get("raw_sha1") not in (None, raw_sha1):
            raise SystemExit(f"paid call n={call.get('n')} recorded another sha1 for {raw_rel} than the file has now.  "
                             "Nothing written")
        return call
    free = [c for c in calls if c.get("building") == bid and c.get("status") == "success" and not c.get("raw_file")]
    if not free:
        raise SystemExit(f"no paid call in manifest.json can be named for {raw_rel}: {bid} has no successful call, or "
                         "each of them records another file.  Nothing written")
    return free[-1]


def request_of(call, bid):
    """(params, prompt, negative prompt) of a paid call: its own "request" record when it has one, else what the
    _cfg files compose today (the calls made before tripo_api.py kept the request)."""
    req = call.get("request")
    if isinstance(req, dict) and isinstance(req.get("prompt_text"), str):
        return req.get("params"), req["prompt_text"], req.get("negative_prompt")
    name = "prompts_api.json" if call.get("via") == "api" else "prompts_final.json"
    with open(os.path.join(ROUND, "_cfg", name), "r", encoding="utf-8") as fh:
        pf = json.load(fh)
    b = pf["buildings"].get(bid)
    if b is None:
        raise SystemExit(f"paid call n={call.get('n')} has no \"request\" record and _cfg/{name} holds no texts for {bid}.  "
                         "Nothing written")
    if call.get("via") == "api":
        prompt = b["prompt"].strip() + " " + pf["style_clause"].strip()
        negative = pf["negative_common"].strip() + ", " + b["negative_extra"].strip()
        return pf["params"], prompt, negative
    return pf["params"], b["prompt_text"], b["negative_prompt"]


def main():
    for stream in (sys.stdout, sys.stderr):
        if hasattr(stream, "reconfigure"):
            stream.reconfigure(encoding="utf-8", errors="replace")      # the console is cp1254
    ap = argparse.ArgumentParser()
    ap.add_argument("building")
    ap.add_argument("--status", default="ready")
    ap.add_argument("--note", default="")
    a = ap.parse_args()
    bid = a.building
    with open(MANIFEST, "r", encoding="utf-8") as fh:
        man = json.load(fh)
    with open(os.path.join(ROUND, "_cfg", bid + ".json"), "r", encoding="utf-8") as fh:
        cfg = json.load(fh)
    with open(os.path.join(ROUND, "_work", bid + "_split_report.json"), "r", encoding="utf-8") as fh:
        rep = json.load(fh)
    entry = man.setdefault("buildings", {}).setdefault(bid, {})
    chapter = CHAPTERS.get(bid, ("?", "?", "?"))
    entry.update({"slot": bid, "chapter": chapter[0], "place": chapter[1], "probe_file": chapter[2], "status": a.status})
    if a.note:
        entry["note"] = a.note
    raw = find_raw(cfg["src"])
    if not inside_round(raw):
        raise SystemExit(f"the raw file {raw} lies outside the round folder {ROUND}.  Nothing written")
    source = {"file": rel(raw), "bytes": os.path.getsize(raw), "sha1": sha1(raw)}
    call = call_for(man, bid, source["file"], source["sha1"])
    params, prompt, negative = request_of(call, bid)
    source.update(glb_stats(raw))
    source.update({"made_by": call.get("tool"), "paid_call": call.get("n"), "task_id": call.get("task_id"),
                   "model_id": call.get("model_id"), "credits": call.get("credits"), "params": params,
                   "prompt_text": prompt, "negative_prompt": negative})
    entry["source"] = source
    entry["fit_settings"] = {k: v for k, v in cfg.items() if k not in ("id", "src", "out_dir", "work_dir")}
    entry["fit"] = rep.get("fit")
    entry["mesh"] = rep.get("mesh")
    entry["cut"] = {"loops": rep["cut"]["loops"], "cut_face_top_m_at_depth": rep["seam_picture"]["cut_face_top_m_at_depth"],
                    "cap_rectangles": rep["seam_picture"]["cap_rectangles"]}
    halves = {}
    for side in ("L", "R"):
        h = rep["halves"][side]
        path = os.path.join(ROUND, h["file"])
        halves[side] = {"file": h["file"], "bytes": os.path.getsize(path), "sha1": sha1(path), "triangles": h["triangles"],
                        "bounds_min_m": h["bounds_min_m"], "bounds_max_m": h["bounds_max_m"], "materials": h["materials"]}
    entry["halves"] = halves
    tmp = MANIFEST + ".tmp"
    with open(tmp, "w", encoding="utf-8") as fh:
        json.dump(man, fh, indent=2, ensure_ascii=False)
        fh.write("\n")
    os.replace(tmp, MANIFEST)
    print(f"{bid}: {a.status}; source {source['triangles']} tris; halves {halves['L']['triangles']} + {halves['R']['triangles']} tris, "
          f"{halves['L']['bytes']} + {halves['R']['bytes']} bytes")


if __name__ == "__main__":
    main()
