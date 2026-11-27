#!/usr/bin/env python3
"""notebook_text.py - extract grandfather's Book of Hours and Lale's lines VERBATIM from
docs/design/NOTEBOOK.md into pipeline/ui/preview_text.json (input of native/build/st_ui_preview).

NOTEBOOK.md is the single source of every line of the book ("wherever a line of the book is quoted
in another document, it is quoted from here, exactly"); the previews never retype a line. Run it
again whenever NOTEBOOK.md changes (render_previews.py does so every time).

Usage: python3 pipeline/ui/notebook_text.py [--notebook docs/design/NOTEBOOK.md] [--out pipeline/ui/preview_text.json]
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]

SECTION = re.compile(r"^## (P|I|IV|IX|X|XII|F) — (.*)$")


def quote_groups(lines: list[str]) -> list[list[str]]:
    """Consecutive '> ' lines form one group."""
    groups: list[list[str]] = []
    cur: list[str] = []
    for ln in lines:
        if ln.startswith(">"):
            cur.append(ln[1:].strip())
        elif cur:
            groups.append(cur)
            cur = []
    if cur:
        groups.append(cur)
    return groups


def unmark(s: str) -> str:
    s = s.strip()
    for m in ("**", "*"):
        if s.startswith(m) and s.endswith(m) and len(s) > 2 * len(m):
            return s[len(m):-len(m)].strip()
    return s


def is_italic(s: str) -> bool:
    return s.startswith("*") and not s.startswith("**")


def parse(md: str) -> dict:
    lines = md.splitlines()
    out: dict = {"source": "docs/design/NOTEBOOK.md", "pages": {}, "headings": {}}
    # The opening of the game (Lale, before any image)
    sections: dict[str, list[str]] = {}
    key = None
    for ln in lines:
        m = SECTION.match(ln)
        if m:
            key = m.group(1)
            sections[key] = []
            continue
        if ln.startswith("## "):
            key = "opening" if ln.startswith("## The opening") else ("headings" if "page headings" in ln else None)
            if key:
                sections[key] = []
            continue
        if key:
            sections[key].append(ln)
    if "opening" in sections:
        g = quote_groups(sections["opening"])
        if g:
            out["opening"] = {"tr": unmark(g[0][0]), "en": unmark(g[0][1]) if len(g[0]) > 1 else ""}
    for ch, body in sections.items():
        if ch in ("opening", "headings"):
            continue
        groups = quote_groups(body)
        page: dict = {"tr": [], "en": [], "lale": None}
        plain = [g for g in groups if not g[0].startswith("**")]
        bold = [g for g in groups if g[0].startswith("**")]
        if plain:
            page["tr"] = [unmark(x) for x in plain[0]]
        if len(plain) > 1 and all(is_italic(x) for x in plain[1]):
            page["en"] = [unmark(x) for x in plain[1]]
        if bold:
            b = bold[-1]
            page["lale"] = {"tr": unmark(b[0]), "en": unmark(b[1]) if len(b) > 1 else ""}
        out["pages"][ch] = page
    for ln in sections.get("headings", []):
        cells = [c.strip() for c in ln.strip().strip("|").split("|")]
        if len(cells) == 4 and re.fullmatch(r"[IVX]+", cells[0]):
            out["headings"][cells[0]] = {"tr": cells[1], "en": cells[2], "v1": cells[3]}
    # Pages that are not debts carry their own names (NOTEBOOK "How the book is made").
    out["headings"]["P"] = {"tr": "Kule Saati", "en": "The Tower Clock", "v1": "told"}
    out["headings"]["F"] = {"tr": "Akşamlar", "en": "Evenings", "v1": "told"}
    return out


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--notebook", default=str(ROOT / "docs/design/NOTEBOOK.md"))
    ap.add_argument("--out", default=str(ROOT / "pipeline/ui/preview_text.json"))
    a = ap.parse_args()
    data = parse(Path(a.notebook).read_text(encoding="utf-8"))
    problems = []
    for ch, p in data["pages"].items():
        if p["tr"] and p["en"] and len(p["tr"]) != len(p["en"]):
            problems.append(f"{ch}: {len(p['tr'])} Turkish lines but {len(p['en'])} English lines")
        if not p["lale"]:
            problems.append(f"{ch}: no line of Lale's found")
    Path(a.out).write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    for pr in problems:
        print("warning:", pr, file=sys.stderr)
    print(f"{a.out}: {len(data['pages'])} pages, {len(data['headings'])} headings")
    return 0


if __name__ == "__main__":
    sys.exit(main())
