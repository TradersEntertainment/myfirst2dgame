"""Write the Unreal side of the round into ..\\manifest.json: what the import left in the project
(_work/ue_import_result.json) and which in-engine stills exist (verify/*.jpg).

    python -I collect_ue.py [--check] [--logs <folder>]

Stills are named <cc>_ch<N>_<state>.jpg; the states are closed, parted, inside, parted_w, parted_e, closed_b
(make_verify_sheet.py says what each one shows). Every still in verify/ is listed with its bytes, its size in
pixels and the switches of the run that took it. The switches come from that run's engine log, which
ue_silent.ps1 keeps as Saved/TripoDiorama/logs/<cc>_ch<N>_<state>.log (its line "LogInit: Command Line: ...");
only the -Sunturn* switches, -ResX / -ResY and -RenderOffScreen are kept, so no path of this machine gets into
the manifest. A state that was not shot is not an error: it is named under "missing".
--check prints the same list and writes nothing; --logs reads the logs from another folder.
"""
import argparse
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROUND = os.path.dirname(HERE)
MANIFEST = os.path.join(ROUND, "manifest.json")
VERIFY = os.path.join(ROUND, "verify")
PROJECT = os.path.normpath(os.path.join(ROUND, "..", "..", ".."))
LOGS = os.path.join(PROJECT, "Saved", "TripoDiorama", "logs")
TAGS = {"pk_dio_ege": "ege_ch1", "pk_dio_kap": "kap_ch2", "pk_dio_jpn": "jpn_ch3", "pk_dio_prg": "prg_ch4", "pk_dio_kzy": "kzy_ch5"}
STATES = ("closed", "parted", "inside", "parted_w", "parted_e", "closed_b")
STILL = re.compile(r"^([a-z0-9]+_ch\d+)_(" + "|".join(sorted(STATES, key=len, reverse=True)) + r")\.jpg$")
COMMAND_LINE = "LogInit: Command Line:"
TOKEN = re.compile(r'(?:"[^"]*"|\S)+')
KEPT = re.compile(r"^-(Sunturn\w*|ResX|ResY|RenderOffScreen)(?:=(.*))?$", re.IGNORECASE | re.DOTALL)
SCREENSHOT = re.compile(r'Tracing Screenshot "[^"]*" taken with size: (\d+) x (\d+)')
HOW = ("_tools/ue_silent.ps1 -Mode shot: UnrealEditor.exe -game, off-screen, one still per run; \"switches\" is what "
       "that run's command line carried (-Sunturn*, -ResX / -ResY, -RenderOffScreen), read from the engine log in \"log\"")


def jpeg_size(path):
    """(width, height) from a JPEG's frame header; None when the file is not a readable JPEG."""
    try:
        with open(path, "rb") as fh:
            if fh.read(2) != b"\xff\xd8":
                return None
            while True:
                byte = fh.read(1)
                while byte and byte != b"\xff":
                    byte = fh.read(1)
                while byte == b"\xff":                      # fill bytes before a marker
                    byte = fh.read(1)
                if not byte:
                    return None
                marker = byte[0]
                if marker == 0x01 or 0xD0 <= marker <= 0xD9:    # markers that carry no length
                    continue
                length = int.from_bytes(fh.read(2), "big")
                if length < 2:                                  # also the end of the file
                    return None
                if 0xC0 <= marker <= 0xCF and marker not in (0xC4, 0xC8, 0xCC):     # a frame header
                    frame = fh.read(5)
                    if len(frame) < 5:
                        return None
                    return int.from_bytes(frame[3:5], "big"), int.from_bytes(frame[1:3], "big")
                fh.seek(length - 2, 1)
    except OSError:
        return None


def kept_switches(command_line):
    """The -Sunturn* switches, -ResX / -ResY and -RenderOffScreen of an Unreal command line, in its order.
    A value that is a path is written as <path>."""
    kept = []
    for token in TOKEN.findall(command_line):
        m = KEPT.match(token)
        if not m:
            continue
        value = (m.group(2) or "").strip('"')
        if "\\" in value or "/" in value or re.match(r"^[A-Za-z]:", value):
            token = "-" + m.group(1) + "=<path>"
        kept.append(token)
    return kept


def read_log(path):
    """(switches, screenshot size) of one engine log: the kept switches of its command line as one text, and
    the size of the screenshot that run took. Each is None when the log does not say (or is not there)."""
    try:
        with open(path, "rb") as fh:
            raw = fh.read()
    except OSError:
        return None, None
    text = raw.decode("utf-16" if raw[:2] in (b"\xff\xfe", b"\xfe\xff") else "utf-8-sig", errors="replace")
    switches = None
    for line in text.splitlines():
        at = line.find(COMMAND_LINE)
        if at >= 0:
            switches = " ".join(kept_switches(line[at + len(COMMAND_LINE):]))
            break
    shot = SCREENSHOT.search(text)
    return switches, ((int(shot.group(1)), int(shot.group(2))) if shot else None)


def still_facts(name, logs, earlier):
    """One still of verify/: file, bytes, size in pixels, and the switches of the run that took it."""
    path = os.path.join(VERIFY, name)
    tag = os.path.splitext(name)[0]
    size = jpeg_size(path)
    facts = {"file": "verify/" + name, "bytes": os.path.getsize(path),
             "width": size[0] if size else None, "height": size[1] if size else None}
    notes = [] if size else ["not a readable JPEG"]
    log = os.path.join(logs, tag + ".log")
    switches, shot = read_log(log)
    if switches is None:
        same_file = isinstance(earlier, dict) and earlier.get("switches") and earlier.get("bytes") == facts["bytes"]
        facts["switches"] = earlier["switches"] if same_file else None
        facts["log"] = earlier.get("log") if same_file else None
        notes.append("switches kept from the earlier record: the log of this run is not there now" if same_file else
                     f"no engine log of this run ({tag}.log with a command line): its switches are not known")
    else:
        inside = os.path.normcase(os.path.abspath(log)).startswith(os.path.normcase(PROJECT) + os.sep)
        facts["switches"] = switches
        facts["log"] = os.path.relpath(log, PROJECT).replace(os.sep, "/") if inside else os.path.basename(log)
        named = [t.split("=", 1)[1] for t in switches.split() if t.lower().startswith("-sunturnshotname=")]
        if named and named[0] != tag:
            notes.append(f"the log is of a run named {named[0]}")
        if shot is None:
            notes.append("the log has no 'Tracing Screenshot' line: it does not show that this run took the still")
        elif size and shot != size:
            notes.append(f"the run's screenshot was {shot[0]} x {shot[1]}, the still is {size[0]} x {size[1]}")
    if notes:
        facts["note"] = "; ".join(notes)
    return facts


def show(facts):
    pixels = f"{facts['width']} x {facts['height']}" if facts["width"] else "size not read"
    print(f"{os.path.basename(facts['file']):22s} {facts['bytes']:8d} bytes  {pixels:11s}  "
          f"{facts['switches'] if facts['switches'] is not None else '(switches not known)'}")
    if facts.get("note"):
        print(f"{'':22s} NOTE: {facts['note']}")


def load(path):
    try:
        with open(path, "r", encoding="utf-8") as fh:
            return json.load(fh)
    except (OSError, ValueError) as exc:
        raise SystemExit(f"collect_ue: cannot read {path} ({type(exc).__name__}: {exc}); nothing written")


def main():
    ap = argparse.ArgumentParser(description="Write the Unreal side of the round into manifest.json.")
    ap.add_argument("--check", action="store_true", help="print what would be recorded; write nothing")
    ap.add_argument("--logs", default=LOGS, help="folder of the engine logs <still name>.log (default: Saved/TripoDiorama/logs of the project)")
    a = ap.parse_args()
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(errors="backslashreplace")       # a file name this console cannot show must not stop the tool
    man = load(MANIFEST)
    res = load(os.path.join(ROUND, "_work", "ue_import_result.json"))
    found, other = {}, []
    for name in sorted(os.listdir(VERIFY)) if os.path.isdir(VERIFY) else []:
        m = STILL.match(name)
        if m:
            found.setdefault(m.group(1), {})[m.group(2)] = name
        else:
            other.append(name)
    missing_all = []
    for bid, b in man.get("buildings", {}).items():
        imp = (res.get("imported") or {}).get(b.get("slot", bid))
        if imp:
            ue = {}
            for side in ("L", "R"):
                h = imp[side]
                ue[side] = {
                    "manifest_key": f"{b.get('slot', bid)}_{side}",
                    "path": h["entry"]["path"],
                    "slots": h["entry"]["slots"],
                    "bounds_cm": h["entry"]["bounds_cm"],
                    "triangles_lod0": h.get("triangles_lod0"),
                    "triangles_source": h.get("triangles_expected"),
                    "materials": [{"slot": m["slot"], "material": m["material"], "parent": m["parent"]} for m in h.get("materials", [])],
                    "notes": h.get("notes", []) + ([h["shared"]] if h.get("shared") else []),
                }
                if side == "L":
                    ue[side]["textures"] = {name: {"size": t.get("size"), "compression": t.get("compression_settings"),
                                                  "srgb": t.get("srgb"), "flip_green": t.get("flip_green_channel")}
                                           for name, t in h.get("textures", {}).items()}
            b["ue"] = ue
        tag = TAGS.get(bid)
        if tag:
            old = b.get("verify") if isinstance(b.get("verify"), dict) else {}
            earlier = old.get("stills") if isinstance(old.get("stills"), dict) else {}
            stills = {state: still_facts(found[tag][state], a.logs, earlier.get(state))
                      for state in STATES if state in found.get(tag, {})}
            missing = [state for state in STATES if state not in stills]
            verify = {"stills": stills, "missing": missing, "how": HOW}
            verify.update({k: v for k, v in old.items() if k not in verify})    # what someone else noted here stays
            b["verify"] = verify
            for facts in stills.values():
                show(facts)
            if missing:
                print(f"{tag}: not shot: {', '.join(missing)}")
                missing_all.extend(f"{tag}_{state}" for state in missing)
    strays = sorted(name for tag, states in found.items() if tag not in TAGS.values() for name in states.values())
    if strays:
        print("stills of no building of this round (listed, not recorded):")
        for name in strays:
            show(still_facts(name, a.logs, None))
    if other:
        print("other files in verify (not a still name, not recorded):", ", ".join(other))
    recorded = sum(len(b["verify"]["stills"]) for bid, b in man.get("buildings", {}).items() if bid in TAGS)
    print(f"stills: {recorded} recorded, {len(missing_all)} not shot" + (": " + ", ".join(missing_all) if missing_all else ""))
    old = man.get("ue_import") if isinstance(man.get("ue_import"), dict) else {}
    ue_import = {"script": "_tools/import_tripo_diorama.py (run through _tools/ue_silent.ps1 -Mode import)",
                 "content_root": res.get("dest_root"), "gen_manifest": "Content/Sunturn/Data/gen_manifest.json",
                 "ok": res.get("ok"), "errors": res.get("errors", []),
                 "undo": "_tools/restore_standins.py (rewrites the slot entries from _work/gen_manifest_before_tripo_diorama.json)"}
    ue_import.update({k: v for k, v in old.items() if k not in ue_import})      # what someone else noted here stays
    man["ue_import"] = ue_import
    if a.check:
        print("check only: manifest.json not written")
        return
    tmp = MANIFEST + ".tmp"
    with open(tmp, "w", encoding="utf-8") as fh:
        json.dump(man, fh, indent=2, ensure_ascii=False)
        fh.write("\n")
    os.replace(tmp, MANIFEST)
    print("ue facts written for:", ", ".join(k for k, v in man["buildings"].items() if "ue" in v))


if __name__ == "__main__":
    main()
