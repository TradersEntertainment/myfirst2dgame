"""The blind-viewer protocol, generalised from pipeline/_explore/hour_light/blind.py and BLIND_ROUND1.md.

    python -m judge blind prepare --discipline frame --item previews/kf1/pass_10_A.jpg [--item ...]
                                  --viewers 5 --results previews/judge/blind_kf1 [--seed 7]
    python -m judge blind score   --results previews/judge/blind_kf1

prepare
  1. copies every item, re-encoded (all metadata dropped) and renamed 1.jpg, 2.jpg ... in a shuffled order,
     into a NEUTRAL folder /tmp/v<6 hex>/ (no path or file name names the game, the project or the test);
  2. writes, in that folder, nothing but the pictures; the viewer prompt (fixed open questions in Turkish and
     English, unprompted questions first, then prompted ones) goes into <results>/PROMPT.txt;
  3. writes the key (which number is which item, the discipline, the banned words, the intent words) to
     <results>/key.json, outside the neutral folder;
  4. writes <results>/RUN.md: how the director starts each viewer (a fresh agent with no project context:
     Agent tool, subagent type "Explore"; one viewer per agent; the prompt verbatim; answers pasted verbatim
     into <results>/answers/V<n>.txt).
score
  reads answers/V*.txt, finds banned words and intent words as WHOLE words with Turkish / English endings
  (see "scoring" below), skips negated uses, splits each answer by question number and counts every intent
  only on its own questions, Part 1 (unprompted) apart from Part 2 (prompted). Intents come from
  <results>/intent.json (else the key); an intent with a "pass" entry is a check against thresholds.json
  (e.g. blind.woman_part1 >= 0.8), so the sheet can fail. Writes <results>/scores.json and
  <results>/blind_report.jpg/.json. The director still reads the quoted clauses on the sheet.
"""
import argparse
import glob
import json
import os
import random
import re
import secrets
import shutil

from PIL import Image, ImageDraw

from . import sheet as S

# ---------------------------------------------------------------- the fixed questions

PREAMBLE = {
    "tr": "Bu klasördeki resimlere bakmanızı istiyoruz: {folder}\nResimleri dosya numarası sırasıyla açın. Size ne olduklarını söylemiyoruz; "
          "kendi sözlerinizle, açık yüreklilikle cevap verin. Doğru cevap yok. Önce Bölüm 1'i tüm resimler için cevaplayın, sonra Bölüm 2'yi okuyun.",
    "en": "Please look at the pictures in this folder: {folder}\nOpen them in file-number order. We are not telling you what they are; "
          "answer in your own words and be frank. There are no right answers. Answer Part 1 for every picture first; only then read Part 2.",
}

QUESTIONS = {
    "frame": {
        "unprompted": [
            ("Ne görüyorsunuz; ne oluyor?", "What do you see; what is happening?"),
            ("Gözünüz önce nereye gidiyor, sonra nereye?", "Where does your eye go first, and then where?"),
            ("Bu ne tür bir şeyden olabilir; kimin için yapılmış?", "What could this be from; who is it made for?"),
            ("Bitmiş mi görünüyor? Bitmemiş, boş ya da yapay duran yer var mı?", "Does it look finished? Is any part unfinished, empty or artificial?"),
        ],
        "prompted": [
            ("Günün hangi saati, yılın hangi zamanı; nereden anlıyorsunuz?", "What time of day and of year is it; how can you tell?"),
            ("Resimdeki kişi(ler) kim olabilir: yaş, cinsiyet, ne yapıyor?", "Who might the person or people be: age, sex, what are they doing?"),
            ("Küçük çocuklar için mi, gençler mi, yetişkinler mi?", "Is it for small children, teenagers or adults?"),
            ("1 (birinin ilk 3B sahnesi) ile 10 (bildiğiniz en güzel atmosferik oyunlar) arasında kaç verirsiniz; en çok neyi değiştirmek puanı yükseltir?",
             "From 1 (someone's first 3D scene) to 10 (the best-looking atmospheric games you know), what score; which one change would raise it most?"),
        ],
    },
    "motion": {
        "unprompted": [
            ("Bu kişi ne yapıyor?", "What is this person doing?"),
            ("Ne kadar ağır ya da hafif; kaç yaşında olabilir?", "How heavy or light are they; how old might they be?"),
            ("Ruh hali ne?", "What is their mood?"),
        ],
        "prompted": [
            ("Hareketin yapay ya da bozuk göründüğü bir an var mı (kayan ayak, sıçrama, takılma)?",
             "Is there a moment where the motion looks artificial or broken (a sliding foot, a jump, a hitch)?"),
        ],
    },
    "fx": {
        "unprompted": [
            ("Her harfin karesinde ne görüyorsunuz?", "What do you see in each lettered square?"),
            ("Işık veren bir şey varsa, bu ne tür bir ışık kaynağı?", "If something gives light, what kind of light source is it?"),
        ],
        "prompted": [
            ("Alev mi, ampul mü?", "A flame or a bulb?"),
            ("Işığın rengini tek sözcükle adlandırın.", "Name the colour of the light in one word."),
        ],
    },
    "karalti": {
        "unprompted": [
            ("Bu nedir ya da kimdir?", "What or who is this?"),
            ("Ne hissettiriyor?", "What does it make you feel?"),
        ],
        "prompted": [
            ("Bir insana mı, bir şeye mi benziyor; neden?", "Is it more like a person or a thing; why?"),
        ],
    },
}

BANNED = {  # per discipline: words a viewer must NOT reach for (stems; Turkish and English)
    "frame": ["cartoon", "children's=", "kids=", "kid's=", "cute", "cozy", "cosy", "toy", "storybook", "çocuk oyunu",
              "sevimli", "masal"],
    "motion": ["cute", "warrior", "bouncy", "floaty", "robot", "sevimli", "savaşçı", "zıp zıp"],
    "fx": ["fireflies", "firefly", "magic", "magical", "glitter", "sparkle", "fairy", "ateş böceği", "sihir", "büyü", "simli", "pırıltı"],
    "karalti": ["monster", "creature", "ghost", "demon", "zombie", "beast", "canavar", "yaratık", "hayalet", "iblis", "şeytan"],
}


def prompt_text(discipline, folder):
    q = QUESTIONS[discipline]
    out = [PREAMBLE["tr"].format(folder=folder), PREAMBLE["en"].format(folder=folder), ""]
    out.append("Bölüm 1 · Part 1")
    for k, (tr, en) in enumerate(q["unprompted"], 1):
        out.append("%d. %s / %s" % (k, tr, en))
    out.append("")
    out.append("Bölüm 2 · Part 2 (Bölüm 1'i bitirdikten sonra okuyun · read only after finishing Part 1)")
    for k, (tr, en) in enumerate(q["prompted"], len(q["unprompted"]) + 1):
        out.append("%d. %s / %s" % (k, tr, en))
    out.append("")
    out.append("Cevaplarınızı resim numarasıyla ve soru numarasıyla verin. · Answer by picture number and question number.")
    return "\n".join(out)


def neutral_folder(root="/tmp"):
    while True:
        p = os.path.join(root, "v" + secrets.token_hex(3))
        if not os.path.exists(p):
            os.makedirs(p)
            return p


def prepare(items, discipline, results, viewers=5, seed=None, max_w=1920, intent=None, folder=None):
    """items: list of image paths (or (path, label)). Returns (folder, key)."""
    rnd = random.Random(seed)
    items = [(i, os.path.basename(i)) if isinstance(i, str) else tuple(i) for i in items]
    order = list(range(len(items)))
    rnd.shuffle(order)
    folder = folder or neutral_folder()
    for f in glob.glob(os.path.join(folder, "*")):
        os.remove(f)
    key = {"discipline": discipline, "folder": folder, "viewers": viewers, "pictures": {},
           "command": "python -m judge blind prepare --discipline %s %s --viewers %d --results %s" % (
               discipline, " ".join("--item " + i for i, _ in items), viewers, results),
           "banned": BANNED[discipline], "intent": intent or {}}
    for n, k in enumerate(order, 1):
        src, label = items[k]
        im = Image.open(src).convert("RGB")
        if im.width > max_w:
            im = im.resize((max_w, int(round(im.height * max_w / im.width))), Image.LANCZOS)
        im.save(os.path.join(folder, "%d.jpg" % n), quality=92)          # re-encoded: no metadata
        key["pictures"][str(n)] = {"source": os.path.relpath(src, S_REPO()) if src.startswith(S_REPO()) else src, "label": label}
    os.makedirs(os.path.join(results, "answers"), exist_ok=True)
    with open(os.path.join(results, "key.json"), "w", encoding="utf-8") as f:
        json.dump(key, f, indent=1, ensure_ascii=False)
    with open(os.path.join(results, "PROMPT.txt"), "w", encoding="utf-8") as f:
        f.write(prompt_text(discipline, folder) + "\n")
    with open(os.path.join(results, "RUN.md"), "w", encoding="utf-8") as f:
        f.write(RUN_MD.format(folder=folder, viewers=viewers, results=results, discipline=discipline))
    return folder, key


def S_REPO():
    return os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


RUN_MD = """# Blind round — how to run it

Discipline: `{discipline}` · viewers: {viewers} · neutral folder: `{folder}` (pictures only).

1. Start {viewers} fresh agents, **one per viewer**, with no project context: Agent tool, subagent type
   `Explore` (it does not receive the project's instruction file). Never mention the project, the game or
   its folders in any message; do not say what the pictures are or what the test is for.
2. Give each the text of `PROMPT.txt` **verbatim** (nothing before, nothing after). Ask for plain text.
3. Paste each answer **verbatim** into `answers/V1.txt` … `answers/V{viewers}.txt` (first line may say the
   agent id and the time; nothing else added).
4. Score: `cd pipeline && /opt/sunturn/venv/bin/python -m judge blind score --results {results}` and read
   `blind_report.jpg` (intents and pass marks come from `intent.json` beside the key when it exists; every
   quoted clause is on the sheet, so read them before you trust a tally). Then delete the neutral folder.

If the neutral folder is gone (a reboot clears /tmp), prepare again with the command in `key.json` → "command".
"""


# ---------------------------------------------------------------- scoring
#
# Matching is on whole words. A word list entry is
#   "kadın"          the word with no ending or with one of the common Turkish / English endings below
#                    (kadın, kadını, kadınlar, kadın'ın ... but never kızıl for "kız"),
#   "adam="          the word exactly,
#   "pencere{de,deki,den}"   only these endings ("{,s}" allows none or -s),
#   "clock face"     a phrase: consecutive words, each matched as above.
# Letters are folded before matching (İ/I -> i, ı -> i, ü -> u, ö -> o) so vowel harmony needs one ending list.
# A hit is NOT counted when a negation stands in the same clause within three words before or after it
# ("not a children's game", "çocuklar için değil", "too dark for kids"), unless the entry itself holds the
# negation ("not for children"). Clauses end at . , ; : ! ? and at "but" / "ama" / "fakat".
# Answers are split by question number; each intent is counted only on the answers to its own questions,
# Part 1 (unprompted) and Part 2 (prompted) apart. Text without question numbers counts as Part 2 only.
# An intent may name "unless_in_clause" entries: a hit in a clause that also holds one of them is not
# counted (the woman at the window is not Lale).

def fold(text):
    t = text.replace("İ", "i").replace("I", "i").lower()
    return t.replace("ı", "i").replace("ü", "u").replace("ö", "o").replace("’", "'")


TR_ENDINGS = ("", "lar", "ler", "i", "u", "a", "e", "ya", "ye", "yi", "yu", "in", "un", "nin", "nun", "da", "de",
              "ta", "te", "dan", "den", "tan", "ten", "la", "le", "yla", "yle", "ca", "ce", "ki", "dir", "dur",
              "tir", "tur", "di", "du", "ydi", "ydu", "im", "um", "si", "su", "sin", "sun", "sini", "sina", "sine",
              "sinin", "sinda", "sinde", "sindan", "sinden", "siyla", "siyle", "nda", "nde", "ndan", "nden", "na",
              "ne", "ni", "nu", "lari", "leri", "lara", "lere", "larin", "lerin", "larda", "lerde", "lardan",
              "lerden", "larla", "lerle", "lardir", "lerdir", "deki", "daki", "teki", "taki", "cik", "cuk")
EN_ENDINGS = ("s", "es", "'s", "s'")
ENDINGS = frozenset(TR_ENDINGS + EN_ENDINGS)
NEGATORS = frozenset(fold(w) for w in ["not", "no", "never", "nothing", "isn't", "isnt", "aren't", "doesn't", "don't", "without",
                      "nor", "neither", "hardly", "too", "rather", "instead", "unlike",
                      "degil", "değil", "degildir", "değildir", "degiller", "değiller", "olmayan", "olmadigi",
                      "olmadığı", "yok", "hic", "hiç", "asla", "fazla", "yerine"])
CLAUSE = re.compile(r"[.,;:!?\n]+|\s(?:but|ama|fakat|ancak)\s")


def tokens(text):
    return [w.strip("'") for w in re.findall(r"[a-zçğşâîû0-9']+", fold(text)) if w.strip("'")]


def _parse_entry(entry):
    """-> list of (stem, allowed endings or None for the default set) per word of the entry."""
    out = []
    for w in entry.replace("-", " ").split():
        m = re.match(r"^(.*?)\{(.*)\}$", w)
        if m:
            out.append((fold(m.group(1)), frozenset(fold(x) for x in m.group(2).split(","))))
        elif w.endswith("="):
            out.append((fold(w[:-1]), frozenset([""])))
        else:
            out.append((fold(w), None))
    return out


def _word_match(tok, stem, ends):
    if not tok.startswith(stem):
        return False
    rest = tok[len(stem):].lstrip("'")
    return rest in (ends if ends is not None else ENDINGS)


def find_hits(text, entries, negation=True):
    """Whole-word hits of the entries in text: list of (entry, clause, negated)."""
    hits = []
    for clause in CLAUSE.split(text):
        toks = tokens(clause)
        if not toks:
            continue
        for e in entries:
            pat = _parse_entry(e)
            self_neg = any(st in NEGATORS for st, _ in pat)
            n = len(pat)
            for i in range(len(toks) - n + 1):
                if all(_word_match(toks[i + k], pat[k][0], pat[k][1]) for k in range(n)):
                    win = toks[max(0, i - 3):i] + toks[i + n:i + n + 3]
                    neg = negation and not self_neg and any(w in NEGATORS for w in win)
                    hits.append((e, clause.strip()[:160], neg))
    return hits


QMARK = re.compile(r"^\s*[#>*_\-\s]*(?:(?:soru|question|q|s)\s*\.?\s*)?(\d{1,2})\s*(?:[.):\-–—]|\*\*|/|$)", re.I)
PART2 = re.compile(r"^\s*[#>*_\-\s]*(?:bölüm|bolum|part)\s*2\b", re.I)


def split_answers(text, n_unprompted, n_questions):
    """-> list of (question number or None, part 1 or 2, text). A question marker is a line that starts with a
    number 1..n (optionally 'Soru' / 'Question' / 'Q' and markdown). Text before any marker belongs to Part 1
    only when markers exist and no Part 2 heading came first; with no markers at all, everything is Part 2."""
    segs, q, part, buf, any_marker = [], None, 1, [], False
    for line in text.splitlines():
        m = QMARK.match(line)
        if m and 1 <= int(m.group(1)) <= n_questions:
            segs.append((q, part, "\n".join(buf)))
            buf, q = [line[m.end():]], int(m.group(1))
            part = 1 if q <= n_unprompted else 2
            any_marker = True
            continue
        if PART2.match(line):
            segs.append((q, part, "\n".join(buf)))
            buf, q, part = [], None, 2
            continue
        buf.append(line)
    segs.append((q, part, "\n".join(buf)))
    if not any_marker:
        return [(None, 2, text)], False
    return [s for s in segs if s[2].strip()], True


def _intent_spec(v):
    return v if isinstance(v, dict) else {"words": v}


def score(results):
    key = json.load(open(os.path.join(results, "key.json"), encoding="utf-8"))
    ip = os.path.join(results, "intent.json")
    intents = json.load(open(ip, encoding="utf-8")) if os.path.exists(ip) else key.get("intent", {})
    intents = {k: _intent_spec(v) for k, v in intents.items() if not k.startswith("_")}
    q = QUESTIONS[key["discipline"]]
    nu, nq = len(q["unprompted"]), len(q["unprompted"]) + len(q["prompted"])
    files = sorted(glob.glob(os.path.join(results, "answers", "V*.txt")))
    rows = []
    for f in files:
        t = open(f, encoding="utf-8").read()
        segs, numbered = split_answers(t, nu, nq)
        banned_all = find_hits(t, key["banned"])
        banned = [(w, line) for w, line, neg in banned_all if not neg]
        denied = [(w, line) for w, line, neg in banned_all if neg]
        row = {"viewer": os.path.basename(f)[:-4], "chars": len(t), "numbered": numbered,
               "banned": banned, "banned_negated": denied, "intent": {}}
        for name, spec in intents.items():
            qs = spec.get("questions")
            r = {"part1": [], "part2": []}
            for qn, part, seg in segs:
                if qs is not None and qn is not None and qn not in qs:
                    continue
                if qs is not None and qn is None and part == 1:
                    continue          # preamble text is not an answer to any question
                for w, line, neg in find_hits(seg, spec["words"]):
                    if spec.get("unless_in_clause") and find_hits(line, spec["unless_in_clause"], negation=False):
                        continue      # e.g. "an old woman at the window" is not Lale
                    if not neg:
                        r["part%d" % part].append((qn, w, line))
            row["intent"][name] = {"part1": bool(r["part1"]), "part2": bool(r["part2"]),
                                   "any": bool(r["part1"] or r["part2"]), "hits": r["part1"][:3] + r["part2"][:3]}
        rows.append(row)
    n = len(rows)
    counts = {k: {p: sum(1 for r in rows if r["intent"][k][p]) for p in ("part1", "part2", "any")} for k in intents}
    out = {"discipline": key["discipline"], "viewers": n, "rows": rows,
           "banned_viewers": sum(1 for r in rows if r["banned"]),
           "intent_counts": {k: c["any"] for k, c in counts.items()}, "intent_parts": counts}
    with open(os.path.join(results, "scores.json"), "w", encoding="utf-8") as f:
        json.dump(out, f, indent=1, ensure_ascii=False)
    sh = S.Sheet("Blind round · " + key["discipline"], "%d viewers answered · %s" % (n, results), panel_w=900)
    sh.check("blind.banned_viewers", out["banned_viewers"] if n else None, label="viewers using a banned word",
             note="negated uses ('not a children's game') are not counted; %d viewers" % n)
    for k, spec in intents.items():
        c = counts[k]
        txt = "%s: Part 1 %d/%d, Part 2 %d/%d, any %d/%d" % (k, c["part1"], n, c["part2"], n, c["any"], n)
        pm = spec.get("pass")
        if pm:
            v = c[pm.get("part", "any")] / n if n else None
            sh.check(pm["key"], v, label="%s (%s)" % (k, pm.get("part", "any")), note=txt)
        else:
            sh.info(txt)
    for r in rows:
        if not r["numbered"]:
            sh.info("%s: no question numbers found; all of it counted as Part 2" % r["viewer"])
        for w, line in r["banned"][:3]:
            sh.info("%s banned '%s': %s" % (r["viewer"], w, line[:110]))
        for w, line in r["banned_negated"][:2]:
            sh.info("%s (negated, not counted) '%s': %s" % (r["viewer"], w, line[:100]))
    sh.data.update(out)
    sh.write(os.path.join(results, "blind"))
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(prog="judge blind")
    ap.add_argument("tool", choices=["prepare", "score", "prompt"])
    ap.add_argument("--discipline", default="frame", choices=sorted(QUESTIONS))
    ap.add_argument("--item", action="append", default=[])
    ap.add_argument("--viewers", type=int, default=5)
    ap.add_argument("--results", default="")
    ap.add_argument("--intent", default="", help="JSON file {name: [words...]}")
    ap.add_argument("--seed", type=int, default=None)
    a = ap.parse_args(argv)
    if a.tool == "prompt":
        print(prompt_text(a.discipline, "<folder>"))
        return 0
    if a.tool == "prepare":
        intent = json.load(open(a.intent, encoding="utf-8")) if a.intent else None
        folder, key = prepare(a.item, a.discipline, a.results, a.viewers, a.seed, intent=intent)
        print(folder)
        print(os.path.join(a.results, "PROMPT.txt"))
        return 0
    out = score(a.results)
    print(json.dumps({k: v for k, v in out.items() if k != "rows"}, ensure_ascii=False))
    return 0
