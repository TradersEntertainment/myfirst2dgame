#!/usr/bin/env python3
"""One true audio catalogue for GÜNDÖNDÜ / SUNTURN.

    manifest (Sunturn/SourceAssets/audio/audio_manifest.json, the truth: files, tags, verdicts, retired list)
      -> Sunturn/Content/Sunturn/Data/audio.json  (what the core reads; generated, do not hand-edit)

Usage (Python env: /opt/sunturn/venv/bin/python):
    build_catalogue.py                  # write audio.json from the manifest
    build_catalogue.py --check          # checks (files, retired words, archive, sizes, dangling ids in game data)
    build_catalogue.py --qa             # qa.py's measurement + cross-check on the ACTIVE files only
    build_catalogue.py --triage-table   # print the triage table (markdown) used in docs/audio/TRIAGE.md
    build_catalogue.py --apply-triage   # one-time: move retired files to _archive_storybook/, rewrite manifest
    build_catalogue.py --repoint-plan   # print the data re-point table (legacy id -> what the data should use)

Statuses: keep (right in kind; still needs a human verdict), provisional (a placeholder for previews and the
maquette until replaced), held (retired by content but still referenced by live game data: stays active until
the data is re-pointed, then retire), retired (moved to _archive_storybook/, out of the catalogue).
The audio direction is docs/AUDIO_DIRECTION.md; the reasons per id are in docs/audio/TRIAGE.md.
"""
from __future__ import annotations

import argparse
import json
import math
import os
import re
import shutil
import sys

REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
AUDIO = os.path.join(REPO, "Sunturn", "SourceAssets", "audio")
ARCHIVE_NAME = "_archive_storybook"
ARCHIVE = os.path.join(AUDIO, ARCHIVE_NAME)
MANIFEST = os.path.join(AUDIO, "audio_manifest.json")
DATA = os.path.join(REPO, "Sunturn", "Content", "Sunturn", "Data")
CATALOGUE = os.path.join(DATA, "audio.json")
SOUNDS_JSON = os.path.join(REPO, "pipeline", "audio", "sounds.json")
TUNED_LIMIT_MB = 25.0

# The storybook vocabulary (docs/quality/audio.md §5). Matched as whole words, case-insensitive, in prompts and
# notes of every ACTIVE entry. Kept here, in code, so that the direction documents stay free of the words.
RETIRED_WORDS = [
    "kalimba", "music box", "music-box", "celesta", "glass harmonica", "toy piano", "pizzicato", "tiptoe",
    "cartoon", "whistling exhale", "whistle", "cheerful", "children", "child", "cosy", "cozy", "playful",
    "magical", "picture book", "tiny", "cute", "comic", "comically", "funny", "joyful", "happy", "happily",
    "lullaby", "fanfare", "sparkle", "sparkles", "shimmer", "jingle", "aurora", "incense",
    "sweet", "friendly",   # added 2026-11-28 (review): the pet register is the storybook register
]
WORD_RE = re.compile(r"\b(" + "|".join(re.escape(w) for w in RETIRED_WORDS) + r")\b", re.I)

# A retired word in an active prompt is a PROBLEM. The only way out besides re-prompting is the director's written
# sign-off, cited here as {id: (words, "where it is signed")}. Empty: nothing is signed (2026-11-28). The earlier
# self-granted exceptions (candle_catch, shutter_clack: "tiny") were removed on review; they now fail until the
# director signs them (request R7, docs/audio/TRIAGE.md §6) or the two sounds are re-prompted.
DIRECTOR_SIGNED_EXCEPTIONS: dict = {}

# ------------------------------------------------------------------------------------------------ the verdicts
# Every manifest id gets exactly one verdict and a reason (prompt words, place, timbre, data use).
KEEP = {
    "tun_clock_tick": "synth escapement; F and private clocks only (T7: never before F in Saatli's street)",
    "tun_clock_tock": "synth escapement; the dry 'tock' of a fixed flame / refusal (ACTION §6.1); F clocks",
    "tun_clock_tick_loop": "synth 1 beat/s loop: F only (the reserved peak, the clock ticking)",
    "tun_wind_gust_1": "synth wind gust, neutral; weather:poyraz/lodos scatter",
    "tun_wind_gust_2": "synth wind gust, neutral; weather scatter",
    "tun_wind_gust_3": "synth wind gust, neutral; weather scatter",
    "tun_wind_gust_4": "synth wind gust, neutral; weather scatter",
}
PROVISIONAL = {
    "amb_pro_town_hush": "neutral prompt (pre-dawn hush, far sea); 27.4 s: too short for S-4 (<120 s) -> replace in town-clock-ambience",
    "amb_pro_crickets": "neutral prompt; plausible early October; 27.4 s loop",
    "amb_pro_workshop_room": "neutral room tone for the workshop/clock room; 27.4 s loop",
    "loop_cmn_fountain": "neutral; Saatli's fountain/trough",
    "loop_cmn_lantern_flame": "neutral; his lantern and the oil brackets (fire voice v0)",
    "loop_cmn_small_fire": "neutral; the bakery oven mouth, a stove",
    "loop_cmn_stream": "neutral; gutter run-off after rain",
    "loop_cmn_pouring_water": "neutral; Fatma's can, a hose at noon",
    "sfx_cmn_candle_catch": "neutral; fire voice 'catch' v0",
    "sfx_cmn_cart_roll": "neutral; a handcart (P1-P2 body only)",
    "sfx_cmn_cat_meow": "the ginger cat; prompt says 'sweet' -> listen first",
    "sfx_cmn_cat_purr": "the cat at her supper (§0c dry humour)",
    "sfx_cmn_crank": "the grocer's awning crank / the tower's crank lifted and hung back",
    "sfx_cmn_door_wood": "workshop door, house doors",
    "sfx_cmn_gate_latch": "the tower gate, P's stair gate",
    "sfx_cmn_key_turn": "neutral",
    "sfx_cmn_lever": "neutral",
    "sfx_cmn_match_strike": "his matchbox (P1, the cover)",
    "sfx_cmn_page_turn": "the notebook",
    "sfx_cmn_pencil_scribble": "Lale's one line in her own hand",
    "sfx_cmn_pickup": "neutral cloth grab",
    "sfx_cmn_pigeon_flurry": "the world answer (A7.7: pigeons off a cornice)",
    "sfx_cmn_pottery_clink": "plates, pots on the steps",
    "sfx_cmn_putdown": "referenced by game.json hour_light.sounds.knee; neutral",
    "sfx_cmn_shell_hide": "Lokum's withdrawal (S-5); spectrogram ambiguous -> listen",
    "sfx_kap_rooster_crow": "roosters are in Saatli's tan; place-neutral take (rename sfx_sat_rooster_01 when replaced)",
    "sfx_kzy_shutter_clack": "a wooden shutter closing with a latch: the neighbour's shutter (KF1); journey id, neutral sound",
    "sfx_nil_water_pour": "water from a jar: Fatma's can; journey id, neutral sound",
    "sfx_prg_clockwork_ratchet": "winding ratchet: the tower's crank in F, the workshop clocks",
    "sfx_prg_gear_click": "the watch repairer's bench in the workshop",
    "tun_bell_lokum_1": "Lokum's bell v0 (synth A6); re-render heavier, brass on a lantern (S-5)",
    "tun_bell_lokum_2": "Lokum's bell v0", "tun_bell_lokum_3": "Lokum's bell v0", "tun_bell_lokum_4": "Lokum's bell v0",
    "tun_bell_lokum_5": "Lokum's bell v0", "tun_bell_lokum_6": "Lokum's bell v0",
    "tun_astrolabe_tick_1": "astrolabe ratchet tick (brass, synth)", "tun_astrolabe_tick_2": "astrolabe ratchet tick",
    "tun_astrolabe_tick_3": "astrolabe ratchet tick", "tun_astrolabe_tick_4": "astrolabe ratchet tick",
    "tun_astrolabe_tick_5": "astrolabe ratchet tick",
    "tun_astrolabe_arc_limit": "padded stop, not an error sound",
    "ui_back": "two muted plucks; instrument-world UI v0",
    "ui_menu_move": "soft wooden tik",
    "ui_not_yet": "wooden tock-tock, no fail sound",
    "ui_select": "two plucks; referenced by probe data; check it is not a rising reward figure",
}
HELD = {  # retired by content, still referenced by live data -> active until re-pointed
    "amb_kap_dawn_chorus": "journey place (Kapadokya); a spring-like chorus is wrong for October; game.json band 'dawn' voice + probes use it",
    "amb_nil_palms_insects": "journey place (Nil); cicadas are wrong for October in Saatli; game.json band 'day' voice uses it",
    "amb_prg_evening_city": "journey place (Prag); prompt carries a retired word; game.json band 'sunset' voice uses it",
    "tun_chime_glass_c6": "glass chime (retired timbre); game.json lens note", "tun_chime_glass_d6": "glass chime; game.json lens note",
    "tun_chime_glass_e6": "glass chime; game.json lens note", "tun_chime_glass_g6": "glass chime; game.json lens note",
    "tun_chime_glass_a6": "glass chime; game.json lens note",
    "sfx_prg_gas_lamp_ignite": "Saatli's lamps are oil, not gas; game.json hour_light.sounds.lamp_catch uses it",
    "sfx_cmn_step_stone": "a child's boots (prompt); sandbox_hour's footstep surface uses sfx_cmn_step_stone_01",
}


def retire_reason(s: dict, prompt: str) -> str:
    sid, cat = s["id"], s["category"]
    hits = sorted({m.group(1).lower() for m in WORD_RE.finditer(prompt + " " + s.get("note", ""))})
    words = f"; words: {', '.join(hits)}" if hits else ""
    place = {"kap": "Kapadokya", "nil": "Nil", "prg": "Prag", "jpn": "Japonya", "kzy": "Kuzey", "fin": "old finale",
             "pro": "old prologue"}.get(s.get("chapter", ""), "")
    if cat == "music":
        return "generated storybook score; music never carries the theme (S-2); no score before SCORE.md" + words
    if sid.startswith("sfx_cmn_step_"):
        return "footsteps prompted as a child's boots" + words
    if sid in ("sfx_cmn_hop", "sfx_cmn_land"):
        return "a child's jump/landing" + words
    if sid == "sfx_cmn_snore":
        return "comic snore + whistle (the snore stays in the game: a new plain take is needed)" + words
    if sid == "loop_cmn_clock_tick":
        return "generated tick: no pulse before F (T7); the synth escapement replaces it"
    if sid.startswith(("tun_kalimba", "tun_music_box", "tun_chime_glass", "tun_incense_chime")):
        return "retired toy/glass/temple timbre (A1)"
    if sid in ("tun_aurora_pad", "tun_beam_hum", "tun_lens_caught", "tun_lens_caught_short", "tun_astrolabe_window_found"):
        return "glass swell / reward chord of the journey's light-caught moment (A1, A2)"
    if sid in ("tun_astrolabe_raise", "tun_astrolabe_lower", "tun_astrolabe_turn_loop"):
        return "astrolabe motion with a glass shimmer layer (A1); re-render as dry brass (the ticks stay)"
    if sid.startswith("tun_bell_bronze"):
        return "the Japonya temple bell (journey place)"
    if sid.startswith("tun_bell_town"):
        return "old town bell and an un-themed quarter phrase: replaced by the theme's bells (THEME.md), F only"
    if sid.startswith("tun_bell_small"):
        return "shop bells tuned to the retired C-pentatonic; the iron/brass set is re-rendered in the theme's pitch set"
    if sid in ("ui_checkpoint",):
        return "C-E-G arpeggio: a reward figure (A2)"
    if sid in ("ui_title_whisper", "ui_page_turn"):
        return "UI with a glass shimmer layer (A1)"
    if place and place not in ("old prologue",):
        return f"journey place ({place})" + words
    return "not needed in Saatli" + words


def load_prompts() -> dict:
    try:
        return {s["id"]: s.get("prompt", "") for s in json.load(open(SOUNDS_JSON, encoding="utf-8"))["sounds"]}
    except OSError:
        return {}


def verdict(s: dict, prompts: dict) -> tuple[str, str]:
    sid = s["id"]
    if sid in KEEP:
        return "keep", KEEP[sid]
    if sid in PROVISIONAL:
        return "provisional", PROVISIONAL[sid]
    if sid in HELD:
        return "held", HELD[sid]
    return "retired", retire_reason(s, prompts.get(sid, ""))


# ------------------------------------------------------------------------------------------------ tags
def tags_for(s: dict, status: str) -> list[str]:
    sid, cat = s["id"], s["category"]
    t = ["ui"] if cat == "ui" else ["diegetic"]
    if sid.startswith("amb_pro_town_hush"):
        t += ["face:tan", "face:gece"]
    if sid == "amb_pro_crickets":
        t += ["face:gece", "calendar:ilk_gunler"]
    if sid.startswith("tun_clock_tick"):   # the escapement: F only. NOT tun_clock_tock, the refusal (ACTION 6.1)
        t += ["calendar:f_only"]
    if sid.startswith("tun_wind_gust"):
        t += ["weather:poyraz", "weather:lodos"]
    if sid == "sfx_kap_rooster_crow":
        t += ["face:tan"]
    return t


def files_of(s: dict) -> list[str]:
    return list(s.get("variants") or [s["file"]])


def db_to_gain(db: float) -> float:
    return round(10 ** (db / 20.0), 3)


def catalogue_entries(s: dict) -> dict:
    """One manifest entry -> one or more audio.json entries (variants become <id>_01.. ids)."""
    cat = s["category"]
    bus = {"ambience": "ambience", "music": "music", "ui": "ui", "voice": "voice"}.get(cat, "sfx")
    if s["id"].startswith("tun_astrolabe"):
        bus = "sfx"
    gain_db = s.get("suggested_base_gain_db")
    gain = db_to_gain(gain_db) if gain_db is not None else float(s.get("base_gain", 0.8))
    base = {"category": bus, "gain": max(0.0, min(gain, 4.0))}
    if s.get("loop"):
        base["loop"] = True
    pv = s.get("pitch_variance")
    if pv is None:
        pv = 0.08 if "_step_" in s["id"] else (0.04 if bus == "sfx" and s.get("source") != "synth" else 0.0)
    if pv:
        base["pitch_var"] = round(float(pv), 3)
    if bus == "sfx":
        base["positional"] = True
        base["radius"] = float((s.get("spatial") or {}).get("radius_m", 12))
    if not s.get("loop") and s.get("duration_s"):
        base["length"] = round(float(s["duration_s"]), 3)
    out = {}
    if s.get("variants"):
        for i, f in enumerate(s["variants"], 1):
            out[f"{s['id']}_{i:02d}"] = dict(base, file="audio/" + f)
    else:
        out[s["id"]] = dict(base, file="audio/" + s["file"])
    return out


# ------------------------------------------------------------------------------------------------ commands
def load_manifest() -> dict:
    return json.load(open(MANIFEST, encoding="utf-8"))


def save_json(path: str, doc: dict, compact_children: bool = False):
    if compact_children:
        lines = ['{', '  "format": 1,', '  "sounds": {']
        items = list(doc["sounds"].items())
        for i, (k, v) in enumerate(items):
            lines.append(f'    "{k}": {json.dumps(v, ensure_ascii=False)}' + ("," if i < len(items) - 1 else ""))
        lines += ["  }", "}"]
        text = "\n".join(lines) + "\n"
    else:
        text = json.dumps(doc, indent=1, ensure_ascii=False) + "\n"
    tmp = path + ".tmp"
    with open(tmp, "w", encoding="utf-8") as fh:
        fh.write(text)
    os.replace(tmp, path)


def apply_triage():
    doc = load_manifest()
    if doc.get("retired"):
        print("triage already applied (manifest has a 'retired' list); nothing to do")
        return
    prompts = load_prompts()
    active, retired, moved = [], [], 0
    for s in doc["sounds"]:
        st, why = verdict(s, prompts)
        if st == "retired":
            new_files = []
            for f in files_of(s):
                src = os.path.join(AUDIO, f)
                dst_rel = f"{ARCHIVE_NAME}/{f}"
                dst = os.path.join(AUDIO, dst_rel)
                os.makedirs(os.path.dirname(dst), exist_ok=True)
                if os.path.exists(src):
                    shutil.move(src, dst)
                    moved += 1
                new_files.append(dst_rel)
            r = dict(s)
            r["status"] = "retired"
            r["retired_reason"] = why
            r["retired_on"] = "2026-11-27"
            if s.get("variants"):
                r["variants"] = new_files
                r["file"] = new_files[0]
            else:
                r["file"] = new_files[0]
            retired.append(r)
        else:
            a = dict(s)
            a["status"] = st
            a["status_reason"] = why
            a["tags"] = tags_for(s, st)
            a.setdefault("heard_by", None)
            a.setdefault("verdict", None)
            a.setdefault("licence", "elevenlabs-terms (ledger row pending)" if s.get("source") == "elevenlabs" else "own (synthesised in-project)")
            active.append(a)
    doc["version"] = 2
    doc["direction"] = "docs/AUDIO_DIRECTION.md"
    doc["sounds"] = active
    doc["retired"] = retired
    save_json(MANIFEST, doc)
    print(f"active {len(active)} (keep {sum(a['status']=='keep' for a in active)}, provisional "
          f"{sum(a['status']=='provisional' for a in active)}, held {sum(a['status']=='held' for a in active)}); "
          f"retired {len(retired)}; files moved {moved}")


def retire(ids, reason):
    """Move active entries to the retired list and their files into the archive (moves, never deletions)."""
    doc = load_manifest()
    keep, moved = [], 0
    for s in doc["sounds"]:
        if s["id"] not in ids:
            keep.append(s)
            continue
        new_files = []
        for f in files_of(s):
            dst_rel = f"{ARCHIVE_NAME}/{f}"
            src, dst = os.path.join(AUDIO, f), os.path.join(AUDIO, dst_rel)
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            if os.path.exists(src):
                shutil.move(src, dst)
                moved += 1
            new_files.append(dst_rel)
        r = dict(s)
        r.pop("tags", None)
        r["status"], r["retired_reason"], r["retired_on"] = "retired", reason, "2026-11-28"
        r["file"] = new_files[0]
        if s.get("variants"):
            r["variants"] = new_files
        doc["retired"].append(r)
    missing = set(ids) - {s["id"] for s in doc["sounds"]}
    if missing:
        raise SystemExit(f"not active: {', '.join(sorted(missing))}")
    doc["sounds"] = keep
    save_json(MANIFEST, doc)
    print(f"retired {len(ids)}; files moved {moved}")


def build():
    doc = load_manifest()
    sounds = {}
    for s in sorted(doc["sounds"], key=lambda e: e["id"]):
        if s.get("status") == "retired":
            continue
        sounds.update(catalogue_entries(s))
    save_json(CATALOGUE, {"format": 1, "sounds": dict(sorted(sounds.items()))}, compact_children=True)
    print(f"wrote {os.path.relpath(CATALOGUE, REPO)}: {len(sounds)} ids from {len(doc['sounds'])} active manifest entries")


# ---- dangling ids in game data (field-aware: sound fields only, not asset names) ----
SOUND_KEYS = {"sound", "surface"}


def data_refs() -> list[tuple[str, str, str]]:
    """(file, json path, id) for every audio reference in Content/Sunturn/Data/**, except audio.json itself and the
    golden frame dumps in slice/ (their 'names' lists are recorded output, not references)."""
    refs = []

    def walk(v, path, rel):
        if isinstance(v, dict):
            for k, x in v.items():
                p = path + [k]
                if isinstance(x, str):
                    parent = path[-1] if path else ""
                    if k in SOUND_KEYS:
                        refs.append((rel, "/".join(p), x, "surface" if k == "surface" else "sound"))
                    elif k == "note" and "lenses" in path:
                        refs.append((rel, "/".join(p), x, "sound"))
                    elif k == "voice" and "bands" in path:
                        refs.append((rel, "/".join(p), x, "sound"))
                    elif k == "voice" and "lines" in path:
                        refs.append((rel, "/".join(p), x, "voice"))
                    elif parent in ("sounds", "ui_sounds") or (parent == "ambience" and k in ("day", "night")):
                        refs.append((rel, "/".join(p), x, "sound"))
                else:
                    walk(x, p, rel)
        elif isinstance(v, list):
            for i, x in enumerate(v):
                walk(x, path + [f"[{i}]"], rel)

    for root, _, fs in os.walk(DATA):
        for f in sorted(fs):
            if not f.endswith(".json"):
                continue
            full = os.path.join(root, f)
            rel = os.path.relpath(full, DATA).replace(os.sep, "/")
            if rel in ("audio.json", "assets.json") or rel.startswith(("slice/", "loc/", "rigs/", "clips/")):
                continue
            try:
                walk(json.load(open(full, encoding="utf-8")), [], rel)
            except (OSError, ValueError) as e:
                print(f"WARN cannot read {rel}: {e}")
    return refs


def resolves(ref_id: str, kind: str, ids: set[str]) -> bool:
    if kind == "voice":
        return f"{ref_id}_tr" in ids or ref_id in ids
    if ref_id in ids:
        return True
    if kind == "surface":
        return any(i.startswith(ref_id + "_") for i in ids)
    return False


def check() -> int:
    doc = load_manifest()
    prompts = load_prompts()
    probs, notes = [], []
    active = [s for s in doc["sounds"] if s.get("status") != "retired"]
    listed = set()
    for s in active:
        for f in files_of(s):
            listed.add(f)
            if f.startswith(ARCHIVE_NAME + "/"):
                probs.append(f"{s['id']}: active entry points into the archive ({f})")
            if not os.path.exists(os.path.join(AUDIO, f)):
                probs.append(f"{s['id']}: missing file {f}")
        text = prompts.get(s["id"], "") + " " + s.get("note", "")
        hits = sorted({m.group(1).lower() for m in WORD_RE.finditer(text)})
        signed = DIRECTOR_SIGNED_EXCEPTIONS.get(s["id"])
        if hits and signed and set(hits) <= set(signed[0]):
            notes.append(f"signed {s['id']}: '{', '.join(hits)}' accepted by the director ({signed[1]})")
            hits = []
        if hits:
            probs.append(f"{s['id']}: retired word(s) in an active prompt/note: {', '.join(hits)}"
                         + (" (held: goes with the re-point R6)" if s.get("status") == "held" else ""))
        if s.get("status") == "held":
            probs.append(f"{s['id']}: HELD - retired by content but still in the active catalogue (S-1); "
                         "re-point the data (R6), then --retire it")
        if s.get("status") not in ("keep", "provisional", "held"):
            probs.append(f"{s['id']}: status {s.get('status')!r}")
    for r in doc.get("retired", []):
        for f in files_of(r):
            if not f.startswith(ARCHIVE_NAME + "/"):
                probs.append(f"retired {r['id']}: file outside the archive ({f})")
            elif not os.path.exists(os.path.join(AUDIO, f)):
                probs.append(f"retired {r['id']}: archived file missing ({f})")
        orig = [f.split("/", 1)[1] for f in files_of(r) if "/" in f]
        for f in orig:
            if os.path.exists(os.path.join(AUDIO, f)):
                probs.append(f"retired {r['id']}: a copy is back in the active folder ({f}) - did render.py/generate.py re-create it?")
    disk = set()
    for root, dirs, fs in os.walk(AUDIO):
        rel_root = os.path.relpath(root, AUDIO).replace(os.sep, "/")
        if rel_root == ARCHIVE_NAME or rel_root.startswith(ARCHIVE_NAME + "/"):
            continue
        for f in fs:
            if f.endswith((".wav", ".ogg")):
                disk.add(os.path.relpath(os.path.join(root, f), AUDIO).replace(os.sep, "/"))
    for f in sorted(disk - listed):
        probs.append(f"unlisted active file: {f}")
    # catalogue = manifest?
    cat = json.load(open(CATALOGUE, encoding="utf-8"))["sounds"]
    want = {}
    for s in active:
        want.update(catalogue_entries(s))
    if cat != dict(sorted(want.items())):
        probs.append("audio.json is not the build of the manifest (run build_catalogue.py)")
    # sizes
    tuned = sum(os.path.getsize(os.path.join(AUDIO, f)) for f in disk if f.startswith("tuned/")) / 1e6
    total = sum(os.path.getsize(os.path.join(AUDIO, f)) for f in disk) / 1e6
    if tuned >= TUNED_LIMIT_MB:
        probs.append(f"tuned/ is {tuned:.1f} MB (limit {TUNED_LIMIT_MB})")
    # dangling ids
    ids = set(cat)
    dangling = {}
    refs = data_refs()
    for rel, path, rid, kind in refs:
        if not resolves(rid, kind, ids):
            dangling.setdefault(rid, []).append(f"{rel}:{path}")
    held_ids = {s["id"] for s in active if s.get("status") == "held"}
    held_refs = sorted({rid for _, _, rid, kind in refs
                        if any(rid == h or rid.startswith(h + "_") for h in held_ids)})
    counts = {k: sum(1 for s in active if s.get("status") == k) for k in ("keep", "provisional", "held")}
    print(f"active manifest entries: {len(active)}  {counts}")
    print(f"retired: {len(doc.get('retired', []))}  catalogue ids: {len(cat)}  active files: {len(disk)}  "
          f"active size {total:.1f} MB  tuned/ {tuned:.1f} MB")
    print(f"audio references in game data: {len(refs)} ({len({r[2] for r in refs})} distinct ids)")
    print(f"references to HELD sounds (re-point, then retire): {', '.join(held_refs) or 'none'}")
    for n in notes:
        print("NOTE " + n)
    print(f"DANGLING audio ids in Content/Sunturn/Data/**: {len(dangling)}")
    for rid in sorted(dangling):
        print(f"  {rid:28s} <- {'; '.join(dangling[rid][:3])}{' …' if len(dangling[rid]) > 3 else ''}")
    for p in probs:
        print("PROBLEM " + p)
    print("CHECK " + ("FAILED" if probs else "OK (catalogue)") + ("" if not dangling else
          f"; {len(dangling)} dangling id(s) need the data re-pointed (docs/audio/TRIAGE.md §5)"))
    return 1 if (probs or dangling) else 0


def run_qa() -> int:
    """qa.py's own measure/judge/manifest_check on the active set (qa.py itself walks the archive too)."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import qa  # noqa: E402
    doc = load_manifest()
    active = [s for s in doc["sounds"] if s.get("status") != "retired"]
    by_file = {f: s for s in active for f in files_of(s)}
    disk = set()
    for root, _, fs in os.walk(AUDIO):
        rel_root = os.path.relpath(root, AUDIO).replace(os.sep, "/")
        if rel_root.startswith(ARCHIVE_NAME):
            continue
        for f in fs:
            if f.endswith((".wav", ".ogg")):
                disk.add(os.path.relpath(os.path.join(root, f), AUDIO).replace(os.sep, "/"))
    res = []
    for f in sorted(disk):
        r = qa.measure((f, by_file.get(f)))
        r["status"], r["reasons"] = qa.judge(r, by_file.get(f))
        res.append(r)
    meas = {r["file"]: r for r in res}
    mprob = qa.manifest_check({"sounds": active}, disk, meas)
    for r in res:
        if r["status"] != "PASS":
            print(f"{r['status']:4} {r['file']:48} I={r['lufs']:6.1f} TP={r['true_peak_db']:5.1f}  " + "; ".join(r["reasons"]))
    cnt = {k: sum(r["status"] == k for r in res) for k in ("PASS", "WARN", "FAIL")}
    print("MANIFEST: " + ("; ".join(mprob) if mprob else "consistent"))
    print(f"QA (active set) {len(res)} files {cnt}")
    return 1 if (mprob or cnt["FAIL"]) else 0


def triage_table():
    doc = load_manifest()
    rows = []
    for s in doc["sounds"]:
        rows.append((s["status"], s["id"], s["category"], s.get("status_reason", ""), len(files_of(s))))
    for r in doc.get("retired", []):
        rows.append(("retired", r["id"], r["category"], r.get("retired_reason", ""), len(files_of(r))))
    order = {"keep": 0, "provisional": 1, "held": 2, "retired": 3}
    rows.sort(key=lambda x: (order[x[0]], x[2], x[1]))
    print("| Verdict | Id | Cat. | Files | Reason |")
    print("|---|---|---|---|---|")
    for st, sid, cat, why, n in rows:
        print(f"| {st} | `{sid}` | {cat} | {n} | {why} |")


REPOINT = {  # legacy or held id -> what the data should use now ('' = remove the reference until a new sound exists)
    "tmp_amb_dawn": "amb_pro_town_hush", "tmp_amb_night": "amb_pro_crickets", "tmp_amb_room": "amb_pro_workshop_room",
    "tmp_amb_wind": "amb_pro_town_hush (+ tun_wind_gust_1..4 as scatter)", "tmp_fire_loop": "loop_cmn_small_fire",
    "tmp_kettle_loop": "loop_cmn_pouring_water (until a kettle exists)", "tmp_rooster": "sfx_kap_rooster_crow",
    "tmp_bell": "'' (no bell before F; the fire bell is cold iron: P9 fire-iron-bells)", "tmp_click": "sfx_cmn_gate_latch",
    "tmp_gate_open": "sfx_cmn_gate_latch", "tmp_chime": "'' (reward chime: retired, A2)",
    "tmp_light_caught": "'' (reward swell: retired, A2)", "tmp_pigeons": "sfx_cmn_pigeon_flurry",
    "tmp_step_stone": "'' until fol_lal_step_crepe_* (body-foley)", "tmp_step_wood": "'' until fol_lal_step_crepe_* (body-foley)",
    "tmp_theme": "'' (no score before SCORE.md)", "tmp_finale_theme": "'' (the theme's F chime: THEME.md; bells are F-only data)",
    "tmp_ui_open": "ui_menu_move", "tmp_astrolabe_ratchet": "tun_astrolabe_tick_1",
    "amb_hour_night": "amb_pro_crickets", "amb_hour_sunset": "'' until amb_sat_gurup_* (town-clock-ambience)",
    "amb_hour_evening": "amb_pro_town_hush", "tun_band_shimmer": "'' (glass shimmer: retired, A1)",
    "sfx_cmn_tortoise_settle": "sfx_cmn_shell_hide (until Lokum's foley)", "sfx_cmn_taper_fwip": "sfx_cmn_candle_catch",
    "sfx_cmn_snuff": "'' until the fire voice set (fire-iron-bells)",
    "vo_sbx_open_1": "'' (no voice recorded; notebook-voice)", "vo_sbx_open_2": "'' (notebook-voice)",
    "vo_sbx_close_1": "'' (notebook-voice)",
    "amb_kap_dawn_chorus": "amb_pro_town_hush (dawn) — then retire the held bed",
    "amb_nil_palms_insects": "'' (day voice until amb_sat_ogle_*) — then retire",
    "amb_prg_evening_city": "'' (sunset voice until amb_sat_gurup_*) — then retire",
    "tun_chime_glass_c6": "'' (journey lens notes; lenses are retired with the journey) — then retire",
    "tun_chime_glass_d6": "'' — then retire", "tun_chime_glass_e6": "'' — then retire",
    "tun_chime_glass_g6": "'' — then retire", "tun_chime_glass_a6": "'' — then retire",
    "sfx_prg_gas_lamp_ignite": "sfx_cmn_candle_catch — then retire",
    "sfx_cmn_step_stone_01": "'' until fol_lal_step_crepe_cobble_* (body-foley) — then retire sfx_cmn_step_stone",
    "ui_sounds": "",
}


def repoint_plan():
    refs = data_refs()
    by = {}
    for rel, path, rid, kind in refs:
        by.setdefault(rid, set()).add(rel)
    print("| Id in data | Files | Re-point to |")
    print("|---|---|---|")
    for rid in sorted(by):
        if rid in REPOINT:
            print(f"| `{rid}` | {', '.join(sorted(by[rid]))} | {REPOINT[rid] or '—'} |")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--apply-triage", action="store_true")
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--qa", action="store_true")
    ap.add_argument("--triage-table", action="store_true")
    ap.add_argument("--repoint-plan", action="store_true")
    ap.add_argument("--retire", nargs="+", metavar="ID")
    ap.add_argument("--reason", default="")
    a = ap.parse_args()
    if a.retire:
        if not a.reason:
            raise SystemExit("--retire needs --reason")
        retire(a.retire, a.reason)
        build()
        return 0
    if a.apply_triage:
        apply_triage()
        build()
        return 0
    if a.check:
        return check()
    if a.qa:
        return run_qa()
    if a.triage_table:
        triage_table()
        return 0
    if a.repoint_plan:
        repoint_plan()
        return 0
    build()
    return 0


if __name__ == "__main__":
    sys.exit(main())
