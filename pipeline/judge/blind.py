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
  <results>/blind_report.jpg/.json. Identity intents can be scoped to a subject (see "Subject scoping"); an
  answer that cannot be split is not scored and fails the sheet loudly. The tallies are aids; the sentences
  printed in full under each mark are the evidence.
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
from . import thresholds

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

BANNED_PAIRS = {  # per discipline: words a viewer must NOT reach for, as (English, Turkish) pairs of one idea
    "frame": [
        (["cartoon", "cartoonish", "cartoony"], ["çizgi film", "karikatür"]),
        (["children's=", "kids=", "kid's=", "kids'=", "children's game", "kids' game", "child's play"],
         ["çocuk oyunu", "çocuklar için"]),
        (["cute"], ["sevimli", "şirin"]),
        (["cozy", "cosy"], ["sıcacık"]),
        (["toy", "toylike"], ["oyuncak"]),
        (["storybook", "fairy-tale", "fairytale", "fable"], ["masal", "masalsı", "masal kitabı"]),
    ],
    "motion": [
        (["cute"], ["sevimli", "şirin"]),
        (["warrior"], ["savaşçı"]),
        (["bouncy"], ["zıp zıp", "zıplayan", "hoplayan"]),
        (["floaty"], ["süzülen", "uçuşan"]),
        (["robot", "robotic"], ["robot", "robotik"]),
    ],
    "fx": [
        (["fireflies", "firefly"], ["ateş böceği"]),
        (["magic", "magical"], ["sihir", "sihirli", "büyü", "büyülü"]),
        (["glitter", "glittery"], ["simli", "sim="]),
        (["sparkle", "sparkly"], ["pırıltı", "pırıl pırıl"]),
        (["fairy"], ["peri"]),
    ],
    "karalti": [
        (["monster"], ["canavar"]),
        (["creature"], ["yaratık"]),
        (["ghost", "spectre", "specter"], ["hayalet", "hortlak"]),
        (["demon", "devil"], ["iblis", "şeytan"]),
        (["zombie"], ["zombi"]),
        (["beast"], ["vahşi hayvan", "canavar"]),
    ],
}
BANNED = {d: [w for en, tr in pairs for w in en + tr] for d, pairs in BANNED_PAIRS.items()}
BANNED = {d: [w for k, w in enumerate(ws) if w not in ws[:k]] for d, ws in BANNED.items()}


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
4. Score: `cd pipeline && /opt/sunturn/venv/bin/python -m judge blind score --results {results} --intent F`
   where F is a subject-scoped intent file (`pipeline/judge/intents/kf1_a_frame.json` is the worked example;
   without `--intent`, `intent.json` beside the key, else the key). An identity mark (woman / man) with no
   `subject` is REFUSED: no tally, the check `blind.identity_unscoped` fails, exit 1. Read `blind_report.jpg`. The tallies are aids; the evidence is the sentences: every counted, unclear and
   "about someone else" sentence is printed in full under its mark, per viewer. A red "could not split" row
   means an answer was not scored (exit code 1): fix its markers or split it by hand. Read
   `docs/quality/JUDGE_KIT.md` → "Reading a blind sheet". Then delete the neutral folder.

If the neutral folder is gone (a reboot clears /tmp), prepare again with the command in `key.json` → "command".
"""


# ---------------------------------------------------------------- scoring
#
# Tallies are aids; the quoted sentences are the evidence. Every counted, unclear and excluded sentence is
# printed in full on the sheet under its mark, per viewer.
#
# Matching is on whole words. A word list entry is
#   "kadın"          the word with no ending or with one of the common Turkish / English endings below
#                    (kadın, kadını, kadınlar, kadın'ın ... but never kızıl for "kız"),
#   "adam="          the word exactly,
#   "pencere{de,deki,den}"   only these endings ("{,s}" allows none or -s),
#   "clock face"     a phrase: consecutive words, each matched as above ("fairy-tale" = "fairy tale").
# Letters are folded before matching (İ/I -> i, ı -> i, ü -> u, ö -> o) so vowel harmony needs one ending list.
# Clauses end at . , ; : ! ? ( ) and at "but" / "ama" / "fakat" / "ancak"; sentences end at . ! ? ; and line ends.
# Negation: a hit is "negated" when one negator governs it from close by: at most NEG_NEAR (3) words before it
# in the clause ("not aimed at small children", "too dark for kids", "rather than cartoonish") or a Turkish
# negator just after it ("çocuklar için değil"), unless the entry itself holds the negation ("not for
# children"). A negator 4..7 words away, or two negators (a double negative), make it "unclear" (shown; a
# banned word with an unclear negation counts against the check). Phrases that affirm ("there is no doubt it
# is a storybook scene", "nobody would deny it looks like a toy") never negate. English negators look forward
# only ("made for kids, not adults" does not negate "kids"). An intent may list "credit_if_negated" entries: their NEGATED use is
# a hit ("not aimed at small children" credits "adults, not small children").
# Qualified banned words: a banned hit right after "older" / "big" / "büyük" ... ("older kids could enjoy it")
# is a FLAG: shown, never counted.
# Hedges: a counted hit next to "or" / "maybe" / "perhaps" / "belki" / "ya da" ... ("a round clock or sign") is
# marked hedged; it still counts, and the sheet says how many viewers hedged.
#
# Splitting: answers are split by the viewer's own markers: "5.", "5)", "Q5", "Soru 5", "5. soru",
# "1.5" / "2.5" (picture.question or part.question: the second number is the question), "Picture 1, question 5",
# letters "a)" "b." (only when no number marker exists), headings "PICTURE 1" / "Resim 1", "Part 2" / "Bölüm 2".
# Numbers 1..4 under a Part 2 heading are read as the viewer restarting the count (Part 2's 1 = question 5).
# An answer that cannot be split (no marker, the same question starting twice, a Part 2 heading with no Part 2
# question, fewer than half the questions found, a question number going back, three or more lines numbered in
# a form the splitter does not read ("A1:", "(1)", "Answer one ->"), more than PREAMBLE_MAX characters before
# the first marker) is NOT scored: a red "could not split" row, the
# blind.split_failures check fails and the command exits 1. Its hits are listed as unclear.
#
# Subject scoping (identity intents): an intent may name a "subject":
#   {"name": "the heroine", "cues": [...], "others": {"the neighbour": [...]}, "rivals": [...]}
# A hit is COUNTED only when its clause names a cue of the subject and no cue of another person and no rival
# word (a word for another person, e.g. "man" / "he" for the woman intent), or, when the clause names no cue,
# when its sentence does so. A clause or sentence that names only another person's cues makes the hit "about
# someone else" (shown, not counted). Anything else (no cue at all, cues of both, a rival in the sentence) is
# "unclear": shown, never counted as a pass. "strong_cues" (a subset of the cues): when given, a count also needs
# one of them in the sentence ("long coat", "hat", "under the lantern"); generic cues alone ("stands",
# "doorway") make it unclear. "contradicted_by": [intent names]: a counted hit of one of them in the same answer
# (the viewer calls the heroine a man) turns this intent's counted hits to unclear. A legacy "unless_in_clause"
# list works on the whole sentence; an identity intent with a pass mark and no subject is REFUSED (its tally is
# n/a and the check blind.identity_unscoped fails).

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
# Negators that govern what FOLLOWS them (English, and Turkish "hiç" / "asla") and what PRECEDES them (Turkish
# "değil", "yok" ...). "too" negates only through "for" ("too dark for kids"; "too cute" is not a denial);
# "rather" only as "rather than". "made for kids, not adults" does not negate "kids".
NEG_BEFORE_WORDS = frozenset(fold(w) for w in [
    "not", "no", "never", "nothing", "isn't", "isnt", "aren't", "arent", "doesn't", "doesnt", "don't", "dont",
    "wasn't", "won't", "cannot", "can't", "cant", "without", "nor", "neither", "hardly", "instead", "unlike",
    "nobody", "none", "hic", "hiç", "asla", "hicbir", "hiçbir"])
NEG_AFTER_WORDS = frozenset(fold(w) for w in [
    "degil", "değil", "degildir", "değildir", "degiller", "değiller", "olmayan", "olmadigi", "olmadığı", "yok",
    "fazla", "yerine"])
NEGATORS = NEG_BEFORE_WORDS | NEG_AFTER_WORDS | frozenset(["too", "rather"])
# Phrases built of negators that AFFIRM ("there is no doubt it is a storybook scene", "nobody would deny it looks
# like a toy village"): their words never negate anything.
AFFIRMERS = ["no doubt", "without doubt", "without a doubt", "beyond doubt", "no question", "not in doubt",
             "nobody would deny", "no one would deny", "nobody can deny", "no one can deny", "nobody could deny",
             "can't deny", "cannot deny", "cant deny", "could not deny", "couldn't deny", "can't help", "cannot help",
             "not only", "nothing but", "no wonder", "none other than", "never been more", "nothing less than",
             "şüphe yok", "şüphesiz", "kuşkusuz", "kuşku yok", "inkar edilemez", "yadsınamaz", "hiç şüphe"]
NEG_NEAR = 3      # at most this many words between a negator and the hit: negated; farther (to NEG_BEFORE): unclear
QUALIFIERS = frozenset(fold(w) for w in ["older", "old", "big", "bigger", "grown", "teenage", "büyük", "buyuk"])
HEDGES = frozenset(fold(w) for w in ["or", "maybe", "perhaps", "possibly", "seems", "seem", "might", "belki", "sanki",
                                     "ya", "veya", "yahut", "galiba", "herhalde", "muhtemelen"])
LIST_JOINERS = frozenset(["or", "and", "nor", "ve", "veya", "ya"])
CLAUSE = re.compile(r"[.,;:!?()\n]+|\s(?:but|ama|fakat|ancak)\s")
SENTENCE = re.compile(r"(?<=[.!?;])\s+|\n+")
NEG_BEFORE, NEG_AFTER = 7, 3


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


def _positions(toks, entries):
    """[(entry, start, length)] of every whole-word match of the entries in a token list."""
    out = []
    for e in entries:
        pat = _parse_entry(e)
        n = len(pat)
        if not n:
            continue
        for i in range(len(toks) - n + 1):
            if all(_word_match(toks[i + k], pat[k][0], pat[k][1]) for k in range(n)):
                out.append((e, i, n))
    return out


def _has(text, entries):
    return bool(entries) and bool(_positions(tokens(text), entries))


def _negation(seq, i, n, list_start=None):
    """seq: the tokens before and including the hit's clause (an inherited list lead first); the hit is
    seq[i:i+n]. -> ("none" | "negated" | "unclear" | "affirmed", note).
    negated: one negator governs the hit from close by (NEG_NEAR words); unclear: a negator farther away
    (up to NEG_BEFORE words) or two negators (a double negative); affirmed: the only negators belong to a
    phrase that affirms ("no doubt", "nobody would deny")."""
    masked = set()
    for e, a, m in _positions(seq, AFFIRMERS):
        masked |= set(range(a, a + m))
    anchor = i if list_start is None else list_start     # an inherited list negation is measured to the list
    found = []                                           # (distance, word)
    for j in range(max(0, i - NEG_BEFORE), i):
        w = seq[j]
        if j in masked:
            continue
        if w in NEG_BEFORE_WORDS:
            found.append((max(0, anchor - j - 1), w))
        elif w == "too" and "for" in seq[j + 1:i]:
            found.append((0, w))                          # "too dark for kids"
        elif w == "rather" and j + 1 < len(seq) and seq[j + 1] == "than":
            found.append((max(0, anchor - j - 2), w))
    for j in range(i + n, min(len(seq), i + n + NEG_AFTER)):
        if seq[j] in NEG_AFTER_WORDS and j not in masked:
            found.append((j - i - n, seq[j]))
    if not found:
        aff = [j for j in masked if j < i]
        return ("affirmed", "an affirming phrase, not a denial") if aff else ("none", "")
    if len(found) >= 2:
        return "unclear", "two negators (%s): a double negative is not parsed" % ", ".join(w for _, w in found)
    d, w = found[0]
    if d <= NEG_NEAR:
        return "negated", ""
    return "unclear", "'%s' stands %d words away: its scope is not parsed" % (w, d)


def scan(text, entries, negation=True):
    """Every whole-word hit of the entries in text, as dicts: entry, clause, sentence (both in full),
    negation ("none" / "negated" / "unclear" / "affirmed", see _negation) with negated = (negation ==
    "negated"), qualified ("older kids"), hedged ("a clock or sign")."""
    hits = []
    for sent in SENTENCE.split(text):
        if not sent.strip():
            continue
        prev = []
        for clause in CLAUSE.split(sent):
            toks = tokens(clause)
            if not toks:
                continue
            # a short clause that continues a list ("nothing childish, bright or cartoonish") inherits the
            # negation of the clause before it, measured to the start of the list
            lead = prev if (len(toks) <= 3 and any(w in LIST_JOINERS for w in toks)) else []
            taken = set()
            for e, i, n in sorted(_positions(toks, entries), key=lambda x: (-x[2], x[1])):
                if taken & set(range(i, i + n)):
                    continue          # "adult" inside "adults", "clock" inside "wall clock": one hit
                taken |= set(range(i, i + n))
                self_neg = any(st in NEGATORS for st, _ in _parse_entry(e))
                if negation and not self_neg:
                    seq = lead + toks
                    neg, neg_note = _negation(seq, len(lead) + i, n,
                                              list_start=(len(lead) - 1 if lead else None))
                else:
                    neg, neg_note = "none", ""
                near = toks[max(0, i - 2):i] + toks[i + n:i + n + 2]
                hits.append({"entry": e, "clause": clause.strip(), "sentence": " ".join(sent.split()),
                             "negation": neg, "negation_note": neg_note, "negated": neg == "negated",
                             "qualified": any(w in QUALIFIERS for w in toks[max(0, i - 2):i]),
                             "hedged": any(w in HEDGES for w in near) or "gibi" in near})
            prev = toks
    return hits


def find_hits(text, entries, negation=True):
    """Whole-word hits of the entries in text: list of (entry, clause, negated). Clauses are whole."""
    return [(h["entry"], h["clause"], h["negated"]) for h in scan(text, entries, negation)]


# ------------------------------------------------ splitting a viewer's answer by question

_LEAD = r"^\s*[#>*_\-\s•·]*(?:\*\*)?\s*"
PIC_HEAD = re.compile(_LEAD + r"(?:picture|image|photo|resim|görsel|gorsel|fotoğraf|fotograf)\s*(?:no\.?\s*)?(\d{1,2})"
                      r"\s*(?:\*\*)?\s*[:.\-–—)]*\s*(?:\*\*)?\s*$", re.I)
PART_HEAD = re.compile(_LEAD + r"(?:part|bölüm|bolum|section|kısım|kisim)\s*(1|2|one|two|bir|iki)\b", re.I)
PQ_WORDS = re.compile(_LEAD + r"(?:picture|image|resim|görsel|gorsel)\s*(\d{1,2})\s*[,;/·\-–—]?\s*"
                      r"(?:question|soru|q|s)\s*\.?\s*(\d{1,2})\s*(?:\*\*)?\s*(?:[.):\-–—]|$)?", re.I)
PQ_NUM = re.compile(_LEAD + r"(\d{1,2})\.(\d{1,2})(?![\d/])\s*(?:\*\*)?\s*(?:[.):\-–—](?!\d))?")
Q_TR = re.compile(_LEAD + r"(\d{1,2})\s*\.\s*soru\b\s*(?:\*\*)?\s*[.:)\-–—]?", re.I)
Q_ONLY = re.compile(_LEAD + r"(?:(?:soru|question|q|s)\s*\.?\s*)?(\d{1,2})\s*(?:\*\*)?\s*(?:[.):\-–—](?![\d/])|\*\*|$)", re.I)
Q_HEAD = re.compile(r"^\s*#{1,6}\s*(\d{1,2})(?![.\d/])\b")
Q_LETTER = re.compile(_LEAD + r"(?:\(([a-h])\)|([a-h])[.)])\s+(?=\S)", re.I)
NUMWORD = {"1": 1, "2": 2, "one": 1, "two": 2, "bir": 1, "iki": 2}
# lines that LOOK like a question marker the splitter does not read ("A1:", "(1)", "Answer one ->",
# "Cevap 2 -"): three or more of one kind are a numbering scheme, and an answer numbered that way is not scored
_SPELLED = r"(?:one|two|three|four|five|six|seven|eight|bir|iki|üç|uc|dört|dort|beş|bes|altı|alti|yedi|sekiz)"
UNKNOWN_MARK = [
    ("'<letters><n>:'", re.compile(_LEAD + r"([a-zçğıöşü]{1,10})\s?-?\s?(\d{1,2})\s*(?:\*\*)?\s*[:.)\-–—>]", re.I)),
    ("'(n)'", re.compile(_LEAD + r"\((\d{1,2})\)")),
    ("'<word> <spelled number>'", re.compile(_LEAD + r"([a-zçğıöşü]{1,10})\s+" + _SPELLED + r"\b\s*[:.)\-–—>]", re.I)),
]
PREAMBLE_MAX = 400        # characters of text before the first marker beyond which the split is not trusted


def _marker(line, letters):
    """-> (form, picture or None, number, end) or None."""
    for form, rx in (("picture, question", PQ_WORDS), ("p.q", PQ_NUM), ("n. soru", Q_TR), ("q", Q_ONLY),
                     ("heading", Q_HEAD)):
        m = rx.match(line)
        if m:
            if form in ("picture, question", "p.q"):
                return form, int(m.group(1)), int(m.group(2)), m.end()
            return form, None, int(m.group(1)), m.end()
    if letters:
        m = Q_LETTER.match(line)
        if m:
            return "letter", None, ord((m.group(1) or m.group(2)).lower()) - ord("a") + 1, m.end()
    return None


def split_answers(text, n_unprompted, n_questions, n_pictures=1):
    """-> (segments, info). segments: list of dicts {q, part, picture, text} (q None = text before any marker);
    info: {"ok": bool, "reason": str, "forms": [...], "found": [q ...], "notes": [...]}.
    ok is False when the answer cannot be split; the caller must then not score it (see the comment above)."""
    lines = text.splitlines()
    letters = not any(_marker(ln, False) for ln in lines)
    segs, cur, buf = [], {"q": None, "part": 1, "picture": 1}, []
    part_ctx, picture, forms, notes, seen, dup = 1, 1, [], [], {}, []
    part2_heading = False
    unknown = {}                  # kind -> lines that look like a marker the splitter does not read
    last_q, backwards = {}, []    # per picture: the last question number; markers that went back

    def flush():
        segs.append(dict(cur, text="\n".join(buf)))

    for ln in lines:
        m = PIC_HEAD.match(ln)
        if m:
            flush()
            buf, picture, part_ctx = [], int(m.group(1)), 1
            cur = {"q": None, "part": 1, "picture": picture}
            continue
        mk = _marker(ln, letters)
        if mk:
            form, p, qn, end = mk
            raw = qn
            if 1 <= qn <= n_questions:
                if part_ctx == 2 and qn <= n_unprompted and qn + n_unprompted <= n_questions:
                    qn += n_unprompted
                    if "restart" not in notes:
                        notes.append("restart")
                pic = p if (p is not None and n_pictures > 1) else picture
                flush()
                buf = [ln[end:]]
                cur = {"q": qn, "part": 1 if qn <= n_unprompted else 2, "picture": pic}
                if form not in forms:
                    forms.append(form)
                k = (pic, qn)
                seen[k] = seen.get(k, 0) + 1
                if seen[k] == 2:
                    dup.append((pic, qn, raw, ln.strip()[:40]))
                if qn < last_q.get(pic, 0) and seen[k] == 1:
                    backwards.append((pic, last_q[pic], qn, ln.strip()[:40]))
                last_q[pic] = max(last_q.get(pic, 0), qn)
                continue
        m = PART_HEAD.match(ln)
        if m and len(ln.strip()) <= 90:
            flush()
            part_ctx = NUMWORD[m.group(1).lower()]
            part2_heading = part2_heading or part_ctx == 2
            buf = []
            cur = {"q": None, "part": part_ctx, "picture": picture}
            continue
        if not mk:
            for kind, rx in UNKNOWN_MARK:
                if rx.match(ln):
                    unknown.setdefault(kind, []).append(ln.strip()[:30])
                    break
        buf.append(ln)
    flush()
    segs = [s for s in segs if s["text"].strip()]
    found = sorted({s["q"] for s in segs if s["q"] is not None})
    info = {"ok": True, "reason": "", "forms": forms, "found": found, "notes": notes}
    need = (n_questions + 1) // 2
    scheme = [(k, v) for k, v in unknown.items() if len(v) >= 3]
    first = next((k for k, s in enumerate(segs) if s["q"] is not None), len(segs))
    preamble = sum(len(s["text"].strip()) for s in segs[:first])
    if scheme:
        k, v = scheme[0]
        info.update(ok=False, reason="numbered in a form the splitter does not read (%s: %s)" % (
            k, ", ".join("'%s'" % x for x in v[:3])))
    elif not found:
        info.update(ok=False, reason="no question markers found")
    elif dup:
        pic, qn, raw, ln = dup[0]
        info.update(ok=False, reason="question %d starts more than once (picture %d; marker '%s'): the numbering "
                    "was not understood" % (qn, pic, ln))
    elif backwards:
        pic, a, b, ln = backwards[0]
        info.update(ok=False, reason="question %d comes after question %d (picture %d; marker '%s'): the "
                    "numbering was not understood" % (b, a, pic, ln))
    elif part2_heading and not any(q > n_unprompted for q in found):
        info.update(ok=False, reason="a Part 2 heading but no Part 2 question found")
    elif min(len({s["q"] for s in segs if s["q"] is not None and s["picture"] == p}) for p in
             {s["picture"] for s in segs if s["q"] is not None}) < need:
        per = {}
        for sg in segs:
            if sg["q"] is not None:
                per.setdefault(sg["picture"], set()).add(sg["q"])
        info.update(ok=False, reason="only questions %s of %d found" % (
            found if len(per) == 1 else "; ".join("picture %d: %s" % (p, sorted(v)) for p, v in sorted(per.items())),
            n_questions))
    elif preamble > PREAMBLE_MAX:
        info.update(ok=False, reason="%d characters before the first question marker: the answer may be numbered "
                    "in a form the splitter does not read" % preamble)
    if not info["ok"]:
        return [{"q": None, "part": None, "picture": 1, "text": text}], info
    return segs, info


# ------------------------------------------------ subject scoping

def _referent(text, subj, exclude):
    """'own' / 'other:<name>' / 'both' / 'rival' / 'none' for the cues named in a clause or sentence.
    exclude: the hit's own words (a hit word never counts as its own cue)."""
    toks = tokens(text)
    keep = lambda e: [x for x in _positions(toks, e) if (x[1], x[2]) not in exclude]
    own = bool(keep(subj.get("cues", [])))
    others = [name for name, cues in subj.get("others", {}).items() if keep(cues)]
    rival = bool(keep(subj.get("rivals", [])))
    if others and not own:
        return "other:" + others[0]
    if own and others:
        return "both"
    if own and rival:
        return "rival"
    if own:
        return "own"
    return "rival" if rival else "none"


def classify_hit(hit, spec):
    """-> ("counted" | "unclear" | "other" | "negated", note)."""
    neg = hit.get("negation", "negated" if hit.get("negated") else "none")
    if hit["entry"] in spec.get("credit_if_negated", []):
        # "not aimed at small children" credits the intent; a plain "for small children" never does; a far or
        # double negation is unclear, never a credit
        if neg == "negated":
            return "counted", "negated use credited"
        if neg == "unclear":
            return "unclear", "negation unclear: " + hit.get("negation_note", "")
        return "negated", ""
    if neg == "negated":
        return "negated", ""
    if neg == "unclear":
        return "unclear", "negation unclear: " + hit.get("negation_note", "")
    if spec.get("unless_in_clause") and _has(hit["sentence"], spec["unless_in_clause"]):
        return "other", "sentence names %s" % "/".join(spec["unless_in_clause"][:2])
    subj = spec.get("subject")
    if not subj:
        return "counted", ""
    # the hit word's own token span in the clause / sentence is not a cue
    def span(text):
        return {(i, n) for e, i, n in _positions(tokens(text), [hit["entry"]])}
    r = _referent(hit["clause"], subj, span(hit["clause"]))
    where = "clause"
    if r in ("none", "rival"):
        rs = _referent(hit["sentence"], subj, span(hit["sentence"]))
        if r == "none" or rs.startswith("other:"):
            r, where = rs, "sentence"
    if r == "own":
        # a word for another person anywhere in the sentence ("he looks up, either at the woman or at the
        # lantern"): two people are in play and the clause cue may belong to the other one
        sp = span(hit["sentence"])
        if [x for x in _positions(tokens(hit["sentence"]), subj.get("rivals", [])) if (x[1], x[2]) not in sp]:
            return "unclear", "the sentence also speaks of another person"
        # a generic cue ("stands", "doorway", "street") fits anyone in the picture: a count needs a cue that
        # locks the sentence to this person ("long coat", "hat", "under the lantern")
        strong = subj.get("strong_cues")
        if strong is not None:
            hit_strong = [x for x in _positions(tokens(hit["sentence"]), strong) if (x[1], x[2]) not in sp]
            if not hit_strong:
                return "unclear", "only a generic cue (%s) points to %s" % (
                    "/".join(e for e, _, _ in _positions(tokens(hit["sentence"]), subj.get("cues", []))[:3]),
                    subj.get("name", "the subject"))
        return "counted", ""
    if r.startswith("other:"):
        return "other", "the %s is about %s" % (where, r[6:])
    if r == "both":
        return "unclear", "the %s names %s and another person" % (where, subj.get("name", "the subject"))
    if r == "rival":
        return "unclear", "two people in the %s" % where
    return "unclear", "nothing in the sentence says who"


# ------------------------------------------------ scoring a round

def _intent_spec(v):
    return v if isinstance(v, dict) else {"words": v}


PERSON_WORDS = ["woman", "women", "man=", "men=", "girl", "boy", "lady", "gentleman", "guy", "she=", "he=", "her=",
                "him=", "his=", "male", "female", "kadın", "adam", "erkek", "kız", "oğlan", "hanım", "bayan", "bey="]


def is_unscoped_identity(spec):
    """An intent with a pass mark that asks who a person is (its words name a sex or a pronoun) but has no
    "subject": its tally would count words said of any person in the picture, so it is refused (n/a, and the
    check blind.identity_unscoped fails)."""
    if not spec.get("pass") or spec.get("subject"):
        return False
    return any(_has(re.sub(r"[={}]", " ", w), PERSON_WORDS) for w in spec.get("words", []))


def banned_list(discipline, key_banned=()):
    out = list(key_banned or [])
    for w in BANNED.get(discipline, []):
        if w not in out:
            out.append(w)
    return out


def score(results, intent_path=None):
    """Score a round folder; writes scores.json and blind_report.jpg/.json beside it. -> the scores dict."""
    return score_sheet(results, intent_path)[0]


def score_sheet(results, intent_path=None):
    """-> (scores dict, the Sheet)."""
    key = json.load(open(os.path.join(results, "key.json"), encoding="utf-8"))
    ip = intent_path or os.path.join(results, "intent.json")
    intents = json.load(open(ip, encoding="utf-8")) if os.path.exists(ip) else key.get("intent", {})
    intent_src = ip if os.path.exists(ip) else "key.json"
    intents = {k: _intent_spec(v) for k, v in intents.items() if not k.startswith("_")}
    q = QUESTIONS[key["discipline"]]
    nu, nq = len(q["unprompted"]), len(q["unprompted"]) + len(q["prompted"])
    n_pics = max(1, len(key.get("pictures", {})) or 1)
    banned_words = banned_list(key["discipline"], key.get("banned"))
    files = sorted(glob.glob(os.path.join(results, "answers", "V*.txt")))
    rows = []
    for f in files:
        t = open(f, encoding="utf-8").read()
        segs, sinfo = split_answers(t, nu, nq, n_pics)
        banned = {"counted": [], "flag": [], "negated": [], "unclear": []}
        for h in scan(t, banned_words):
            if h["negation"] == "negated":
                st = "negated"
            elif h["negation"] == "unclear":
                st = "unclear"            # a far or double negation: shown and counted against the check
            elif h["qualified"]:
                st = "flag"
            else:
                st = "counted"
            banned[st].append({"entry": h["entry"], "sentence": h["sentence"],
                               "note": h["negation_note"] or ("an affirming phrase, not a denial"
                                                              if h["negation"] == "affirmed" else "")})
        row = {"viewer": os.path.basename(f)[:-4], "chars": len(t), "split": sinfo, "numbered": sinfo["ok"],
               "banned": [(b["entry"], b["sentence"]) for b in banned["counted"]],
               "banned_notes": [b["note"] for b in banned["counted"]],
               "banned_unclear": [(b["entry"], b["sentence"], b["note"]) for b in banned["unclear"]],
               "banned_flag": [(b["entry"], b["sentence"]) for b in banned["flag"]],
               "banned_negated": [(b["entry"], b["sentence"]) for b in banned["negated"]], "intent": {}}
        for name, spec in intents.items():
            qs = spec.get("questions")
            hits = []
            for sg in segs:
                qn = sg["q"]
                if sinfo["ok"]:
                    if qn is None:
                        continue      # preamble text is not an answer to any question
                    if qs is not None and qn not in qs:
                        continue
                for h in scan(sg["text"], spec["words"]):
                    status, note = classify_hit(h, spec)
                    if not sinfo["ok"]:
                        status, note = "unclear", "answer could not be split; not scored"
                    if status == "negated":
                        continue
                    hits.append({"q": qn, "part": sg["part"], "picture": sg["picture"], "entry": h["entry"],
                                 "status": status, "note": note, "hedged": h["hedged"] and status == "counted",
                                 "sentence": h["sentence"]})
            row["intent"][name] = {"hits": hits}
        # one viewer cannot read the same person as both: "contradicted_by" names an intent whose COUNTED hit
        # in the same answer turns this intent's counted hits to unclear (a woman named in one sentence while
        # the heroine is called a man in another is not evidence that the heroine reads as a woman)
        for name, spec in intents.items():
            for other in spec.get("contradicted_by", []):
                oc = [h for h in row["intent"].get(other, {}).get("hits", []) if h["status"] == "counted"]
                if not oc:
                    continue
                for h in row["intent"][name]["hits"]:
                    if h["status"] == "counted":
                        h["status"], h["hedged"] = "unclear", False
                        h["note"] = "this viewer calls the same person '%s' elsewhere (Q%s: \"%s\")" % (
                            oc[0]["entry"].rstrip("="), oc[0]["q"], oc[0]["sentence"][:90])
        for name in intents:
            hits = row["intent"][name]["hits"]
            c = [h for h in hits if h["status"] == "counted"]
            row["intent"][name] = {
                "part1": any(h["part"] == 1 for h in c), "part2": any(h["part"] == 2 for h in c), "any": bool(c),
                "unclear": bool([h for h in hits if h["status"] == "unclear"]) and not c,
                "other": bool([h for h in hits if h["status"] == "other"]),
                "hedged": any(h["hedged"] for h in c), "hits": hits}
        rows.append(row)
    n = len(rows)
    parts = ("part1", "part2", "any", "unclear", "other", "hedged")
    counts = {k: {p: sum(1 for r in rows if r["intent"][k][p]) for p in parts} for k in intents}
    split_fail = [r["viewer"] for r in rows if not r["split"]["ok"]]
    unscoped = [k for k, spec in intents.items() if is_unscoped_identity(spec)]
    for k in unscoped:
        counts[k]["unscoped"] = True
    banned_v = sum(1 for r in rows if r["banned"])
    banned_u = sum(1 for r in rows if r["banned_unclear"] and not r["banned"])
    out = {"discipline": key["discipline"], "viewers": n, "intent_source": intent_src, "rows": rows,
           "split_failures": split_fail, "banned_words": banned_words,
           "banned_viewers": banned_v, "banned_unclear_viewers": banned_u,
           "banned_flagged_viewers": sum(1 for r in rows if r["banned_flag"] and not r["banned"]),
           "unscoped_identity": unscoped,
           # an identity mark that is not subject-scoped has no tally: its raw word count includes other people
           "intent_counts": {k: (None if k in unscoped else c["any"]) for k, c in counts.items()},
           "intent_parts": counts}
    sh = _sheet(key, results, intents, rows, counts, out)
    out["pass"] = sh.passed
    with open(os.path.join(results, "scores.json"), "w", encoding="utf-8") as f:
        json.dump(out, f, indent=1, ensure_ascii=False)
    sh.data.update(out)
    sh.write(os.path.join(results, "blind"))
    return out, sh


LIMITS = [
    "It reads words, not meaning: irony, a correction later in the answer ('a man... no, maybe a woman'), or a word "
    "used about the picture's making rather than its content are not understood.",
    "Subject scoping uses cue words the intent file gives (coat, hat, window, headscarf ...): a sentence with no "
    "cue is 'unclear', a cue list that misses a viewer's wording makes a true hit 'unclear' (never a false pass).",
    "Negation: a negator at most three words before the word (or Turkish 'değil' just after) negates it; one "
    "four to seven words away, or two negators, make the hit 'unclear' (banned words: counted against the check); "
    "affirming phrases ('no doubt', 'nobody would deny') are listed by hand, a new idiom of that kind is missed.",
    "An identity mark without a subject is refused (n/a). With a subject, a count needs a cue that locks the "
    "sentence to that person (coat, hat, under the lantern); a viewer who names the right person only with a "
    "generic word (stands, door) is 'unclear', and a viewer who calls the heroine a man anywhere cannot count "
    "for 'woman'.",
    "Hedges are only marked next to the hit ('a clock or sign'); 'it seems' two clauses away is not.",
    "An object word can name the wrong object (a 'lamp' on the ground is counted for 'a lantern'): object marks "
    "are not subject-scoped; read their sentences.",
    "Viewers are agents, not people; they saw the whole prompt at once, so 'unprompted' relies on them "
    "answering Part 1 first.",
]


def _sheet(key, results, intents, rows, counts, out):
    n = len(rows)
    sh = S.Sheet("Blind round · %s · %d viewers" % (key["discipline"], n),
                 "Tallies are aids; the quoted sentences below are the evidence. Read them before you trust a number.",
                 panel_w=900)
    sh.min_w = 1700
    src = out["intent_source"]
    src = os.path.relpath(os.path.abspath(src), S_REPO()) if src != "key.json" else "key.json"
    sh.info("results: %s · intents: %s · banned words: %d (key + the kit's current list, English and Turkish)" % (
        os.path.relpath(os.path.abspath(results), S_REPO()), src, len(out["banned_words"])), "dim")
    sh.check("blind.split_failures", len(out["split_failures"]) if n else None,
             label="answers that could not be split",
             note=("not scored: " + ", ".join(out["split_failures"])) if out["split_failures"] else
             "every answer split by question")
    unscoped = out["unscoped_identity"]
    sh.check("blind.identity_unscoped", len(unscoped), label="identity marks not scoped to a subject",
             note=("REFUSED, no tally: %s. Pass --intent with a subject-scoped file (e.g. "
                   "pipeline/judge/intents/kf1_a_frame.json)" % "; ".join(unscoped)) if unscoped else
             "every mark about who a person is counts only sentences about that person")
    sh.check("blind.banned_viewers", (out["banned_viewers"] + out["banned_unclear_viewers"]) if n else None,
             label="viewers using a banned word",
             note="%d counted + %d with an unclear negation (far or double: read them); close negations "
                  "('not a fairy tale') are not counted, affirming phrases ('no doubt it is a storybook "
                  "scene') are; qualified uses ('older kids could enjoy it') are flags (%d viewers), not fails" % (
                      out["banned_viewers"], out["banned_unclear_viewers"], out["banned_flagged_viewers"]))
    for k, spec in intents.items():
        pm = spec.get("pass")
        if not pm:
            continue
        c = counts[k]
        if k in unscoped:
            sh.check(pm["key"], None, label="%s (%s)" % (k, pm.get("part", "any")),
                     note="n/a: NOT subject-scoped, so its words said of any person would count; no tally; "
                          "see blind.identity_unscoped")
            continue
        v = c[pm.get("part", "any")] / n if n else None
        # an upper-bound mark ("<= 1/5 call her a man") must not pass because the scorer could not tell: its
        # unclear viewers count against it (a lower-bound mark never counts them)
        upper = thresholds.get(pm["key"]).get("hi") is not None and thresholds.get(pm["key"]).get("lo") is None
        if upper and n:
            v = sum(1 for r in rows if r["intent"][k]["any"] or r["intent"][k]["unclear"]) / n
        # an identity PASS must show the sentence it relied on: no sentence, no verdict
        counted = [h for r in rows for h in r["intent"][k]["hits"] if h["status"] == "counted"]
        if v and any(not h["sentence"].strip() for h in counted):
            v = None
        sh.check(pm["key"], v, label="%s (%s)" % (k, pm.get("part", "any")),
                 note="%s; unclear %d, about someone else %d; %sevidence quoted below" % (
                     _tally(c, n), c["unclear"], c["other"],
                     "an upper bound: unclear viewers count against it; " if upper else ""))
    sh.info("READ THIS FIRST: the tallies are aids; the quoted sentences are the evidence. A PASS on who a "
            "person is stands only on the sentences printed under it. 'unclear' is shown and never counted; "
            "'about someone else' is a sentence about another person (shown, not counted).", "warn")
    sh.info("Splitting", "head")
    for r in rows:
        si = r["split"]
        if si["ok"]:
            sh.info("%s: split by %s; questions %s%s" % (
                r["viewer"], " + ".join(si["forms"]), ",".join(str(x) for x in si["found"]),
                "; numbers under a Part 2 heading read as restarting at 5" if "restart" in si["notes"] else ""), "dim")
        else:
            sh.info("%s: COULD NOT SPLIT (%s). Not scored; its hits are listed as unclear. Fix the markers or "
                    "split it by hand." % (r["viewer"], si["reason"]), "warn")
    for k, spec in intents.items():
        c = counts[k]
        pm = spec.get("pass")
        qs = spec.get("questions")
        if k in unscoped:
            head = "%s [mark %s]: n/a, REFUSED (not subject-scoped: its words said of ANY person would count, so " \
                   "no tally is printed; the sentences below are not evidence about one person)" % (k, pm["key"])
        else:
            head = "%s%s: %s · unclear %d/%d · about someone else %d/%d · hedged %d/%d" % (
                k, " [mark %s]" % pm["key"] if pm else "", _tally(c, n), c["unclear"], n, c["other"], n,
                c["hedged"], n)
        sh.info(head, "warn" if k in unscoped else "head")
        scope = []
        if qs:
            scope.append("questions " + ",".join(str(x) for x in qs))
        if spec.get("subject"):
            scope.append("only sentences about " + spec["subject"].get("name", "the subject"))
            if spec["subject"].get("strong_cues") is not None:
                scope.append("a count needs a cue that locks the sentence to that person (coat, hat, under the "
                             "lantern ...); a generic cue alone (stands, door) is unclear")
        elif spec.get("unless_in_clause"):
            scope.append("NOT subject-scoped (legacy unless_in_clause): hits about another person may be counted")
        if spec.get("contradicted_by"):
            scope.append("unclear when the same viewer's answer counts for: " + "; ".join(spec["contradicted_by"]))
        if spec.get("note"):
            scope.append(spec["note"])
        if scope:
            sh.info("  scope: " + "; ".join(scope), "dim")
        any_line = False
        order = {"counted": 0, "unclear": 1, "other": 2}
        for r in rows:
            merged = {}                       # one line per viewer, sentence and verdict; its words joined
            for h in r["intent"][k]["hits"]:
                mk = (h["status"], h["q"], h["sentence"])
                m = merged.setdefault(mk, dict(h, entries=[]))
                if h["entry"] not in m["entries"]:
                    m["entries"].append(h["entry"])
                m["hedged"] = m["hedged"] or h["hedged"]
            for h in sorted(merged.values(), key=lambda h: (order[h["status"]], h["q"] or 0)):
                any_line = True
                tag = {"counted": "COUNTED", "unclear": "unclear", "other": "about another"}[h["status"]]
                if h["hedged"]:
                    tag += ", hedged"
                where = "Q%s%s" % (h["q"] if h["q"] is not None else "?",
                                   " (P%d)" % h["part"] if h["part"] else "")
                note = " [%s]" % h["note"] if h["note"] else ""
                sh.info("  %s %-17s %s %s: \"%s\"%s" % (r["viewer"], tag, where,
                                                       "/".join("'%s'" % e for e in h["entries"]), h["sentence"], note),
                        "quote" if h["status"] == "counted" else "dim")
        if not any_line:
            sh.info("  (no viewer used any of its words)", "dim")
    sh.info("Banned words (whole answer)", "head")
    for r in rows:
        for (w, line), note in zip(r["banned"], r.get("banned_notes", [""] * len(r["banned"]))):
            sh.info("  %s BANNED  '%s': \"%s\"%s" % (r["viewer"], w, line, " [%s]" % note if note else ""), "warn")
        for w, line, note in r.get("banned_unclear", []):
            sh.info("  %s BANNED? (negation unclear, counted against the check) '%s': \"%s\" [%s]" % (
                r["viewer"], w, line, note), "warn")
        for w, line in r["banned_flag"]:
            sh.info("  %s flag (qualified, not counted) '%s': \"%s\"" % (r["viewer"], w, line), "quote")
        for w, line in r["banned_negated"]:
            sh.info("  %s negated (not counted) '%s': \"%s\"" % (r["viewer"], w, line), "dim")
    sh.info("What the scorer cannot know", "head")
    for t in LIMITS:
        sh.info("  - " + t, "dim")
    return sh


def _tally(c, n):
    return "Part 1 %d/%d, Part 2 %d/%d, any %d/%d" % (c["part1"], n, c["part2"], n, c["any"], n)


def main(argv=None):
    ap = argparse.ArgumentParser(prog="judge blind")
    ap.add_argument("tool", choices=["prepare", "score", "prompt"])
    ap.add_argument("--discipline", default="frame", choices=sorted(QUESTIONS))
    ap.add_argument("--item", action="append", default=[])
    ap.add_argument("--viewers", type=int, default=5)
    ap.add_argument("--results", default="")
    ap.add_argument("--intent", default="", help="JSON file {name: [words...] or {words, questions, subject, pass}}")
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
    out = score(a.results, a.intent or None)
    print(json.dumps({k: v for k, v in out.items() if k not in ("rows", "banned_words")}, ensure_ascii=False))
    if out["split_failures"]:
        print("COULD NOT SPLIT: %s (not scored; see the sheet)" % ", ".join(out["split_failures"]))
    if out["unscoped_identity"]:
        print("IDENTITY MARK NOT SUBJECT-SCOPED, REFUSED: %s (pass --intent with a subject-scoped file, e.g. "
              "judge/intents/kf1_a_frame.json)" % "; ".join(out["unscoped_identity"]))
    return 0 if out["pass"] else 1
