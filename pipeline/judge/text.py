"""Text meter and lint (narrative N-02 essentials; QUALITY_BAR N-3, N-8).

    python -m judge text notebook docs/design/NOTEBOOK.md --out previews/judge/text/notebook
    python -m judge text loc Sunturn/Content/Sunturn/Data/loc --out previews/judge/text/loc

notebook: the spoken lines are the blockquote lines ("> ...") that are not italic (italic = the English).
A bold line is Lale's; every other spoken line is the grandfather's. Per line: words, syllables (Turkish:
one per vowel a e ı i o ö u ü â î û), voice seconds at the rates of text_rules.json [P]. Lint on the
Turkish lines: banned and retired-frame words (both languages; names held for later towns warn only), typography (straight double quotes,
straight apostrophes, "..." instead of the ellipsis, double spaces, a space before , . ; : ? !, the
exclamation mark, clock times written 05:17 instead of 05.17).
loc: key parity between tr.json and en.json, empty strings, the same lint on every string.
"""
import argparse
import json
import os
import re

from PIL import Image, ImageDraw

from . import sheet as S


def _read_json(p):
    with open(p, encoding="utf-8") as f:
        return json.load(f)


def _lines(p):
    with open(p, encoding="utf-8") as f:
        return f.read().splitlines(True)

HERE = os.path.dirname(os.path.abspath(__file__))
VOWELS = set("aeıioöuüâîûAEIİOÖUÜÂÎÛ")


def rules():
    with open(os.path.join(HERE, "text_rules.json"), encoding="utf-8") as f:
        return json.load(f)


def syllables_tr(s):
    return sum(1 for ch in s if ch in VOWELS)


def words(s):
    return re.findall(r"[\wÂÎÛâîûçğıöşüÇĞİÖŞÜ’'-]+", s)


TYPO = [
    ("straight double quote", re.compile(r'"')),
    ("straight apostrophe", re.compile(r"(?<=\w)'(?=\w)")),
    ("three dots instead of …", re.compile(r"\.\.\.")),
    ("double space", re.compile(r"\S  +\S")),
    ("space before punctuation", re.compile(r"\s[,.;:?!](\s|$)")),
    ("exclamation mark", re.compile(r"!")),
    ("clock time with a colon (TR: 05.17)", re.compile(r"\b\d{1,2}:\d{2}\b")),
]


def lint_line(s, lang, R):
    hits = []
    low = s.lower()
    for kind, key in (("retired", "retired_frame"), ("held", "held_for_later_towns")):
        for w in R.get(key, []):
            if re.search(r"(?<!\w)%s" % re.escape(w.lower()), low):
                hits.append((kind, w))
    for w in R["banned"].get(lang, []) + (R["banned"]["en"] if lang == "tr" else []):
        if re.search(r"(?<!\w)%s(?!\w)" % re.escape(w.lower()), low):
            hits.append(("banned", w))
    typo = []
    for name, rx in TYPO:
        if name.startswith("clock") and lang != "tr":
            continue
        if rx.search(s):
            typo.append(name)
    feel = [w for w in R.get("feeling_words_tr", []) if lang == "tr" and re.search(r"(?<!\w)%s" % re.escape(w), low)]
    return hits, typo, feel


def parse_notebook(path):
    """[(section, speaker, text)] for the spoken Turkish lines."""
    out = []
    sec = ""
    for raw in _lines(path):
        line = raw.rstrip("\n")
        if line.startswith("## "):
            sec = line[3:].strip()
            continue
        if not line.startswith(">"):
            continue
        t = line.lstrip(">").strip()
        if not t or t.startswith("*") and not t.startswith("**"):
            continue
        speaker = "lale" if t.startswith("**") else "grandfather"
        t = t.strip("*").strip()
        if t:
            out.append((sec, speaker, t))
    return out


def bar_chart(groups, w=900, h=200):
    im = Image.new("RGB", (w, h), (16, 16, 18))
    d = ImageDraw.Draw(im)
    if not groups:
        return im
    mx = max(v for _, v in groups) or 1
    bw = (w - 20) / len(groups)
    f = S.font(10)
    for k, (name, v) in enumerate(groups):
        x = 10 + k * bw
        d.rectangle([x + 3, h - 40 - (h - 60) * v / mx, x + bw - 3, h - 40], fill=(200, 170, 110))
        d.text((x + 3, h - 38), name[:14], font=f, fill=(170, 170, 170))
        d.text((x + 3, h - 52 - (h - 60) * v / mx), "%.1f" % v, font=f, fill=(220, 220, 220))
    return im


def notebook_sheet(path):
    R = rules()
    rate = R["voice_rate_syll_per_s"]
    lines = parse_notebook(path)
    per_sec = {}
    hits, typos, feels = [], [], []
    secs_total = 0.0
    for sec, who, t in lines:
        sy = syllables_tr(t)
        secs = sy / rate[who]
        secs_total += secs
        per_sec.setdefault(sec.split("·")[0].strip()[:14] or "?", [0, 0.0])
        per_sec[sec.split("·")[0].strip()[:14] or "?"][0] += 1
        per_sec[sec.split("·")[0].strip()[:14] or "?"][1] += secs / 60
        h, ty, fe = lint_line(t, "tr", R)
        hits += [(sec, t[:50], k, w) for k, w in h]
        typos += [(sec, t[:50], n) for n in ty]
        feels += [(sec, t[:50], w) for w in fe]
    # retired words may also sit in the section headings the page shows
    for raw in _lines(path):
        if raw.startswith("## "):
            for k, w in lint_line(raw[3:], "tr", R)[0]:
                hits.append((raw[3:].strip()[:40], "(heading)", k, w))
    held = [h for h in hits if h[2] == "held"]
    hits = [h for h in hits if h[2] != "held"]
    sh = S.Sheet("Text meter · notebook", "%s · %d spoken Turkish lines" % (path, len(lines)), panel_w=900)
    sh.panel(bar_chart([(k, v[1]) for k, v in per_sec.items()]), "voice minutes per section (rates [P] %s)" % rate)
    sh.check("text.voiced_lines", len(lines), label="voiced lines")
    sh.check("text.voice_minutes", round(secs_total / 60, 2), label="voice minutes")
    sh.check("text.banned_hits", len(hits), label="banned / retired-frame words",
             note="; ".join(sorted({w for *_, w in hits}))[:120])
    sh.check("text.typography_hits", len(typos), label="Turkish typography",
             note="; ".join(sorted({n for *_, n in typos}))[:120])
    if held:
        sh.info("WARN held for later towns (STORY_V3, not counted): %d hits · %s" % (
            len(held), "; ".join(sorted({w for *_, w in held}))[:110]))
    for f in feels[:10]:
        sh.info("names a feeling? [%s] %s ... (%s)" % f)
    sh.data.update({"lines": len(lines), "voice_minutes": secs_total / 60, "per_section": per_sec,
                    "hits": hits, "held": held, "typography": typos, "feelings": feels})
    return sh


def loc_sheet(loc_dir):
    R = rules()
    tr = _read_json(os.path.join(loc_dir, "tr.json"))
    en = _read_json(os.path.join(loc_dir, "en.json"))
    ts, es = tr.get("strings", tr), en.get("strings", en)
    only_tr = sorted(set(ts) - set(es))
    only_en = sorted(set(es) - set(ts))
    empty = sorted([("tr", k) for k, v in ts.items() if not str(v).strip()] + [("en", k) for k, v in es.items() if not str(v).strip()])
    hits, typos = [], []
    for lang, table in (("tr", ts), ("en", es)):
        for k, v in table.items():
            h, ty, _ = lint_line(str(v), lang, R)
            hits += [(lang, k, kind, w) for kind, w in h]
            typos += [(lang, k, n) for n in ty]
    held = [h for h in hits if h[2] == "held"]
    hits = [h for h in hits if h[2] != "held"]
    sh = S.Sheet("Text meter · localisation", "%s · %d tr keys, %d en keys" % (loc_dir, len(ts), len(es)), panel_w=900)
    sh.check("text.loc_missing", len(only_tr) + len(only_en) + len(empty), label="key parity and empty strings",
             note="only tr %d, only en %d, empty %d" % (len(only_tr), len(only_en), len(empty)))
    sh.check("text.banned_hits", len(hits), label="banned / retired-frame strings",
             note=", ".join("%s:%s(%s)" % (l, k, w) for l, k, _, w in hits[:8]))
    sh.check("text.typography_hits", len(typos), label="typography", note=", ".join("%s:%s %s" % t for t in typos[:5]))
    for l, k, kind, w in hits[:30]:
        sh.info("%-8s %s %-32s %s" % (kind, l, k, w))
    for l, k, kind, w in held[:10]:
        sh.info("WARN held for later towns (not counted) %s %-32s %s" % (l, k, w))
    sh.data.update({"only_tr": only_tr, "only_en": only_en, "empty": empty, "hits": hits, "held": held, "typography": typos})
    return sh


def main(argv=None):
    ap = argparse.ArgumentParser(prog="judge text")
    ap.add_argument("tool", choices=["notebook", "loc"])
    ap.add_argument("path")
    ap.add_argument("--out", required=True)
    a = ap.parse_args(argv)
    sh = notebook_sheet(a.path) if a.tool == "notebook" else loc_sheet(a.path)
    jpg, _ = sh.write(a.out)
    for c in sh.checks:
        print("%-5s %-36s %s  %s" % ({True: "PASS", False: "FAIL", None: "n/a"}[c["pass"]], c["label"], S.fmt(c["value"]), c["note"]))
    print(jpg)
    return 0 if sh.passed else 1
