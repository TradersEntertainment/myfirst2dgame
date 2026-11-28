"""The one clip list's guard (lale-body part A, 2026-11-28).

    cd pipeline && /opt/sunturn/venv/bin/python -m charmotion.clip_list_check [--list ../docs/design/anim/clip_list.json] [--json out.json]

Reads docs/design/anim/clip_list.json and every binding place that names a clip, extracts the names by a fixed rule per
place (below), and resolves each name for its character (lale, lokum, karalti) against the list's ids, aliases, request
names and retired ids. Names in delegated places (townsfolk, the girl, the cat) are counted and checked only for clashes.

Exit 0 when: zero orphans (a name that resolves to nothing), zero ambiguous names (resolves to two live entries), zero
duplicate ids per character, no retired id also live, every live clip has its fields and at least one source, every
event inside its clip's frames. Exit 1 otherwise; the report lists each problem with the place it came from.

Extraction rules (each is a place in a binding document; if a document moves a heading, the rule reports "place not
found" and fails: the list and the documents must be kept together):
  code   Sunturn/Source/Sunturn/Core/st_player.h   player_clip_names (lale) and companion_clip_names (lokum) literals
  code   Sunturn/Source/Sunturn/Core/st_anim.h      the clip-name contract comment ("Lale ..." / "Lokum ..." lines)
  ACTION 9.1   items separated by '·'                          lale
  ACTION 9.2   backticked ids; the 'Tier 2:' items split by ';'  lale
  ACTION 9.3   bold names                                       lokum
  ACTION 9.4   the list after 'held poses:' split by ','       karalti
  LALE 4       the '**Clips:**' sentence split by ';'           lale
  LALE 11      backticked ids in 'Clip list additions'          lale
  SLICE_V3 5   backticked ids per table row (Lale / karaltı rows; other rows delegated)
  HOUSEHOLDS   'Lale's story clips' items split by ','  (lale); backticked ids in every 'Clips' paragraph (delegated)
  CORE_DELTA   10.8 'One clip contract' backticks (lale) and the M2 row (lale before 'Lokum', lokum after)
  QUALITY_BAR  0b 'cute clips (...)' backticks: must resolve to RETIRED lale ids
  animation-acting P1 item 2 'Retire the rail-era names' backticks: must resolve to RETIRED ids (any character)
A phrase is normalised: lower case, parentheses removed, 'the ' dropped at the start, '-' and '_' read as spaces.
"""
import argparse
import json
import os
import re
import sys

PKG = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(PKG))
D = lambda *p: os.path.join(REPO, *p)

NON_CLIP = re.compile(r"[/.]|^st_|_clip_names$|^set_spring_weight$|^feel$")


def norm(s):
    s = re.sub(r"\([^)]*\)", " ", s)
    s = s.replace("*", "").replace("`", "").replace("_", " ").replace("-", " ")
    s = re.sub(r"[^a-z0-9ığüşöçİ/=' ]", " ", s.lower())
    s = re.sub(r"\s+", " ", s).strip()
    s = re.sub(r"^(the|a) ", "", s)
    return s


def read(path):
    with open(path, encoding="utf-8") as f:
        return f.read()


def section(text, start_pat, end_pat):
    m = re.search(start_pat, text, re.M)
    if not m:
        return None
    rest = text[m.end():]
    e = re.search(end_pat, rest, re.M)
    return rest[:e.start()] if e else rest


def backticks(s):
    return [t for t in re.findall(r"`([^`\n]+)`", s) if not NON_CLIP.search(t)]


class Checker:
    def __init__(self, lst):
        self.lst = lst
        self.problems = []
        self.found = []        # (character, name, place, resolved)
        self.delegated = {}
        self.index = {}        # character -> normalised name -> set of entries
        self.retired = {}
        for c in lst["clips"]:
            for nm in [c["id"]] + c.get("aliases", []):
                self.index.setdefault(c["character"], {}).setdefault(norm(nm), set()).add(c["id"])
        for ch, rq in lst.get("request_names", {}).items():
            if ch.startswith("_"):
                continue
            for nm, targets in rq.items():
                self.index.setdefault(ch, {}).setdefault(norm(nm), set()).add("request:" + nm)
        for r in lst["retired"]:
            self.retired.setdefault(r["character"], {})[norm(r["id"])] = r

    def resolve(self, ch, name, place, must_be_retired=False):
        n = norm(name)
        chars = [ch] if ch != "any" else list(set(list(self.index) + list(self.retired)))
        hits, ret = set(), None
        for c in chars:
            if n.endswith(" ") or name.endswith("*"):
                pre = norm(name.rstrip("*"))
                hits |= {e for k, v in self.index.get(c, {}).items() if k.startswith(pre) for e in v}
                for k, r in self.retired.get(c, {}).items():
                    if k.startswith(pre):
                        ret = r
            else:
                hits |= self.index.get(c, {}).get(n, set())
                ret = ret or self.retired.get(c, {}).get(n)
        if must_be_retired:
            ok = ret is not None
            self.found.append((ch, name, place, "retired" if ok else "NOT RETIRED"))
            if not ok:
                self.problems.append("%s: '%s' (%s) must be in the retired list" % (place, name, ch))
            return
        if not hits and not ret:
            self.found.append((ch, name, place, "ORPHAN"))
            self.problems.append("%s: orphan '%s' (%s): not an id, alias, request name or retired id" % (place, name, ch))
        elif len(hits) > 1 and not name.endswith("*"):
            self.found.append((ch, name, place, "AMBIGUOUS " + ",".join(sorted(hits))))
            self.problems.append("%s: '%s' (%s) resolves to several entries: %s" % (place, name, ch, sorted(hits)))
        else:
            self.found.append((ch, name, place, ",".join(sorted(hits)) if hits else "retired:" + ret["id"]))

    def need(self, sec, place):
        if sec is None:
            self.problems.append("%s: place not found (heading moved?)" % place)
            return False
        return True

    # ---------------------------------------------------------------- sources
    def code(self):
        h = read(D("Sunturn", "Source", "Sunturn", "Core", "st_player.h"))
        for arr, ch in (("player_clip_names", "lale"), ("companion_clip_names", "lokum")):
            m = re.search(arr + r"\[\]\s*=\s*\{(.*?)\};", re.sub(r"//[^\n]*", "", h), re.S)
            if not self.need(m, "st_player.h " + arr):
                continue
            for nm in re.findall(r'"([a-z0-9_]+)"', m.group(1)):
                self.resolve(ch, nm, "st_player.h " + arr)
        a = read(D("Sunturn", "Source", "Sunturn", "Core", "st_anim.h"))
        blk = section(a, r"^// -+ clip-name contract", r"^// Suggested layering")
        if self.need(blk, "st_anim.h clip-name contract"):
            ch = None
            for line in blk.splitlines():
                body = line.lstrip("/ ")
                m = re.match(r"(Lale|Lokum)\b(.*)", body)
                if m:
                    ch = m.group(1).lower()
                    body = m.group(2)
                    body = re.sub(r"\((player|companion)_clip_names\):", " ", body)
                elif not line.startswith("//         "):
                    ch = None if not body.startswith(("New", "Lale", "Lokum")) else ch
                    continue
                if ch:
                    for nm in re.findall(r"\b[a-z][a-z0-9]*(?:_[a-z0-9]+)*\b", body):
                        self.resolve(ch, nm, "st_anim.h contract")

    def action(self):
        t = read(D("docs", "design", "ACTION.md"))
        s = section(t, r"^### 9\.1 ", r"^### 9\.2 ")
        if self.need(s, "ACTION 9.1"):
            body = " ".join(l for l in s.splitlines()[1:] if l.strip())
            for item in body.split("·"):
                self.resolve("lale", item, "ACTION 9.1")
        s = section(t, r"^### 9\.2 ", r"^### 9\.3 ")
        if self.need(s, "ACTION 9.2"):
            for nm in backticks(s):
                self.resolve("lale", nm, "ACTION 9.2")
            m = re.search(r"Tier 2:(.*?)\n\n", s, re.S)
            if self.need(m, "ACTION 9.2 Tier 2"):
                for item in re.sub(r"\([^)]*\)", " ", re.sub(r"\s+", " ", m.group(1))).strip(" .").split(";"):
                    self.resolve("lale", item, "ACTION 9.2 Tier 2")
        s = section(t, r"^### 9\.3 ", r"^### 9\.4 ")
        if self.need(s, "ACTION 9.3"):
            for nm in re.findall(r"\*\*([^*]+)\*\*", s):
                self.resolve("lokum", nm, "ACTION 9.3")
        s = section(t, r"^### 9\.4 ", r"^### 9\.5 ")
        if self.need(s, "ACTION 9.4"):
            m = re.search(r"held poses:(.*?)\.", s, re.S)
            if self.need(m, "ACTION 9.4 held poses"):
                for item in re.sub(r"\s+", " ", m.group(1)).split(","):
                    self.resolve("karalti", item, "ACTION 9.4")

    def lale(self):
        t = read(D("docs", "design", "character", "LALE.md"))
        s = section(t, r"^## 4\. ", r"^## 5\. ")
        if self.need(s, "LALE 4"):
            m = re.search(r"\*\*Clips:\*\*(.*?)\.\s", s, re.S)
            if self.need(m, "LALE 4 Clips"):
                for item in re.sub(r"\s+", " ", m.group(1)).split(";"):
                    self.resolve("lale", item.split(",")[0], "LALE 4")
        s = section(t, r"^## 11\. ", r"^## 12\. ")
        if self.need(s, "LALE 11"):
            m = re.search(r"Clip list additions:\*\*(.*?)\n- ", s, re.S)
            if self.need(m, "LALE 11 additions"):
                for nm in backticks(m.group(1)):
                    self.resolve("lale", nm, "LALE 11")

    def slice_v3(self):
        t = read(D("docs", "design", "saatli", "SLICE_V3.md"))
        s = section(t, r"^## 5\. People and clips", r"^## 6\. ")
        if not self.need(s, "SLICE_V3 5"):
            return
        for line in s.splitlines():
            if not line.startswith("| **"):
                continue
            who = line.split("|")[1]
            cells = "|".join(line.split("|")[3:])
            toks = backticks(cells)
            if "Lale" in who:
                for nm in toks:
                    self.resolve("lale", nm, "SLICE_V3 5 Lale")
            elif "karaltı" in who:
                for nm in toks:
                    self.resolve("karalti", nm, "SLICE_V3 5 " + who.strip(" *"))
            else:
                self.delegated.setdefault("townsfolk", set()).update(toks)

    def households(self):
        t = read(D("docs", "design", "saatli", "HOUSEHOLDS.md"))
        m = re.search(r"\*\*Lale's story clips\*\* \(beyond ACTION's Tier 1\):(.*?)\*\*Data", t, re.S)
        if self.need(m, "HOUSEHOLDS Lale's story clips"):
            for item in re.sub(r"\([^)]*\)", " ", re.sub(r"\s+", " ", m.group(1))).strip(" .").split(","):
                if item.strip():
                    self.resolve("lale", item, "HOUSEHOLDS Lale")
        for m in re.finditer(r"\*\*Clips \(([^)]*)\)\.\*\*(.*?)(?:\n\*\*|\n\n|\*\*Lale's)", t, re.S):
            who = "the girl" if "girl" in m.group(1) else "townsfolk"
            self.delegated.setdefault(who, set()).update(backticks(m.group(2)))

    def core_delta(self):
        t = read(D("docs", "design", "CORE_DELTA.md"))
        m = re.search(r"\*\*One clip contract:\*\*(.*?)\n- ", t, re.S)
        if self.need(m, "CORE_DELTA 10.8"):
            for nm in backticks(m.group(1)):
                self.resolve("lale", nm, "CORE_DELTA 10.8")
        m = re.search(r"^\| M2 \|(.*?)\|", t, re.M)
        if self.need(m, "CORE_DELTA M2 row"):
            a, _, b = m.group(1).partition("; Lokum")
            for nm in backticks(a):
                self.resolve("lale", nm, "CORE_DELTA M2")
            for nm in backticks(b):
                self.resolve("lokum", nm, "CORE_DELTA M2")

    def refuse_lists(self):
        t = read(D("docs", "QUALITY_BAR.md"))
        m = re.search(r"cute clips \(([^)]*)\)", t)
        if self.need(m, "QUALITY_BAR 0b cute clips"):
            for nm in backticks(m.group(1)):
                self.resolve("lale", nm, "QUALITY_BAR 0b", must_be_retired=True)
        t = read(D("docs", "quality", "animation-acting.md"))
        m = re.search(r"Retire the rail-era names \((.*?)\)", t, re.S)
        if self.need(m, "animation-acting P1 retire list"):
            for nm in backticks(m.group(1)):
                self.resolve("any", nm, "animation-acting P1", must_be_retired=True)

    def structure(self):
        seen = {}
        need = ("id", "character", "owner", "tier", "layer", "frames_60hz", "events", "body_state", "sources", "gate", "status")
        for c in self.lst["clips"]:
            k = (c["character"], c["id"])
            if k in seen:
                self.problems.append("duplicate id %s/%s" % k)
            seen[k] = c
            for f in need:
                if f not in c:
                    self.problems.append("%s/%s: field '%s' missing" % (k + (f,)))
            if not c.get("sources"):
                self.problems.append("%s/%s: no source" % k)
            fr = c.get("frames_60hz")
            for e in c.get("events", []):
                if fr is not None and not (0 <= e["frame"] <= fr):
                    self.problems.append("%s/%s: event %s at frame %s outside 0..%s" % (k + (e["name"], e["frame"], fr)))
            if norm(c["id"]) in self.retired.get(c["character"], {}):
                self.problems.append("%s/%s: both live and retired" % k)
        for ch, idx in self.index.items():
            for nm, ents in idx.items():
                live = {e for e in ents if not e.startswith("request:")}
                if len(live) > 1:
                    self.problems.append("%s: name '%s' belongs to %s" % (ch, nm, sorted(live)))
        for (ch, nm), r in [((r["character"], r["id"]), r) for r in self.lst["retired"]]:
            if not r.get("reason"):
                self.problems.append("retired %s/%s: no reason" % (ch, nm))
        # delegated names must not reuse a retired Lale name by accident
        for who, names in self.delegated.items():
            for nm in names:
                if norm(nm) in self.retired.get("lale", {}) and nm in ("hop", "cheer", "wave", "paint"):
                    self.problems.append("delegated %s uses a retired children's clip name '%s'" % (who, nm))

    def run(self):
        for f in (self.code, self.action, self.lale, self.slice_v3, self.households, self.core_delta, self.refuse_lists, self.structure):
            f()
        return not self.problems


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--list", default=D("docs", "design", "anim", "clip_list.json"))
    ap.add_argument("--json", default="")
    ap.add_argument("--verbose", action="store_true")
    a = ap.parse_args(argv)
    lst = json.load(open(a.list, encoding="utf-8"))
    ck = Checker(lst)
    ok = ck.run()
    chars = {}
    for c in lst["clips"]:
        chars[c["character"]] = chars.get(c["character"], 0) + 1
    print("clip_list_check: %d live clips %s, %d retired; %d names read from %d places; delegated: %s" % (
        len(lst["clips"]), chars, len(lst["retired"]), len(ck.found), len({p for _, _, p, _ in ck.found}),
        {k: len(v) for k, v in ck.delegated.items()}))
    if a.verbose:
        for ch, nm, place, res in ck.found:
            print("  %-26s %-8s %-40s -> %s" % (place, ch, nm.strip()[:40], res))
    orphans = [p for p in ck.problems if "orphan" in p]
    print("orphans: %d; other problems: %d" % (len(orphans), len(ck.problems) - len(orphans)))
    for p in ck.problems:
        print("  PROBLEM", p)
    if a.json:
        json.dump({"ok": ok, "found": ck.found, "problems": ck.problems, "delegated": {k: sorted(v) for k, v in ck.delegated.items()}},
                  open(a.json, "w"), indent=1, ensure_ascii=False)
    print("RESULT", "OK" if ok else "FAIL")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
