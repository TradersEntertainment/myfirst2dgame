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
  reads answers/V*.txt, finds banned words (whole words and stems, Turkish and English, per discipline) and
  intent words from the key, and writes <results>/scores.json and a sheet <results>/blind_report.jpg/.json.
  A banned word is counted wherever it appears, even in a denial ("not a monster"): telling use from denial
  is left to the director, who reads the quoted sentence on the sheet.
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
    "frame": ["cartoon", "children's", "kids", "cute", "cozy", "cosy", "toy", "storybook", "çocuk oyunu", "sevimli", "masal"],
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
   `blind_report.jpg`. Then delete the neutral folder.

If the neutral folder is gone (a reboot clears /tmp), prepare again with the command in `key.json` → "command".
"""


# ---------------------------------------------------------------- scoring

def _stem_hits(text, words):
    low = text.lower()
    hits = []
    for w in words:
        # a word is a stem (Turkish suffixes follow it) unless it ends with "=": then it must end there too
        pat = r"(?<!\w)%s(?!\w)" % re.escape(w[:-1].lower()) if w.endswith("=") else r"(?<!\w)%s" % re.escape(w.lower())
        for m in re.finditer(pat, low):
            a = max(0, low.rfind("\n", 0, m.start()) + 1)
            b = low.find("\n", m.end())
            hits.append((w, text[a:b if b > 0 else None].strip()[:160]))
    return hits


def score(results):
    key = json.load(open(os.path.join(results, "key.json"), encoding="utf-8"))
    files = sorted(glob.glob(os.path.join(results, "answers", "V*.txt")))
    rows = []
    for f in files:
        t = open(f, encoding="utf-8").read()
        banned = _stem_hits(t, key["banned"])
        intents = {name: len(_stem_hits(t, words)) > 0 for name, words in key.get("intent", {}).items()}
        rows.append({"viewer": os.path.basename(f)[:-4], "chars": len(t), "banned": banned, "intent": intents})
    out = {"discipline": key["discipline"], "viewers": len(rows), "rows": rows,
           "banned_viewers": sum(1 for r in rows if r["banned"]),
           "intent_counts": {k: sum(1 for r in rows if r["intent"].get(k)) for k in key.get("intent", {})}}
    with open(os.path.join(results, "scores.json"), "w", encoding="utf-8") as f:
        json.dump(out, f, indent=1, ensure_ascii=False)
    sh = S.Sheet("Blind round · " + key["discipline"], "%d viewers answered · %s" % (len(rows), results), panel_w=900)
    for k, v in out["intent_counts"].items():
        sh.info("%-28s %d / %d viewers" % (k, v, len(rows)))
    sh.info("viewers using a banned word: %d / %d" % (out["banned_viewers"], len(rows)))
    for r in rows:
        for w, line in r["banned"][:3]:
            sh.info("%s banned '%s': %s" % (r["viewer"], w, line[:110]))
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
