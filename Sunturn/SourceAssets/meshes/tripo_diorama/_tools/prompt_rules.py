"""The rules for the request texts of this round, in one place: how a request is put together from a
prompts file, how long it may be, and which words must never reach the generator.

Used by check_prompts.py and tripo_api.py.  Both load this file by its path, because 'python -I' leaves
the script's own folder out of sys.path.
"""
import os
import re

STUDIO_LIMIT = 2000         # Unicode code points, the Studio MCP's limit for prompt_text and negative_prompt
API_PROMPT_LIMIT = 1024     # characters, the OpenAPI v3 limit for "prompt"
API_NEGATIVE_LIMIT = 255    # characters, the OpenAPI v3 limit for "negative_prompt"

# Project, owner, town and character names, game terms and real studios (docs/ART_DIRECTION.md 549-551,
# docs/design/canon.json and today's on-screen strings): none may reach the generator.  The Windows account
# name of this PC belongs to the list too.  It is read when the check runs (account_names), so that the name
# itself is not written in a file that goes into the repository.
BANNED = [
    "gündöndü", "gundondu", "sunturn", "saatli", "lale", "lokum", "sabri", "feride", "rahmi", "sevim", "cevdet",
    "elif", "hayri", "hilmi", "fatma", "meliha", "ismail", "saniye", "nebahat", "kevser", "selahattin", "gülten",
    "stavros", "hıdır", "hidir", "cemal", "ladislav", "věra", "vera", "bohumil", "marta", "shōkei", "shokei",
    "signe", "halvor", "tradersentertainment", "myfirst2dgame", "ghibli", "miyazaki", "totoro", "kiki",
    "diorama", "pop-up", "dollhouse", "cutaway", "storybook",
]
# Form words: banned in the prompt, allowed in the negative prompt (there they say what must NOT come out).
NEGATIVE_ONLY = ("cutaway", "diorama", "pop-up", "dollhouse", "storybook")
ACCOUNT_LABEL = "<the Windows account name of this PC>"


def account_names():
    """The Windows account name of this PC in lower case, as USERNAME and as the last part of USERPROFILE
    spell it.  A name shorter than three characters is left out: as a whole-word test it would only raise
    false alarms (account_note says so when that happens)."""
    profile = os.environ.get("USERPROFILE", "").rstrip("\\/")
    names = []
    for value in (os.environ.get("USERNAME", ""), re.split(r"[\\/]", profile)[-1]):
        value = value.strip().lower()
        if len(value) >= 3 and value not in names:
            names.append(value)
    return names


def account_note():
    """One line for the check's output: whether the account-name part of the list is in force.  Never the name."""
    count = len(account_names())
    if count:
        return f"banned words: {len(BANNED)} fixed entries + the Windows account name of this PC ({count} spelling(s), read at run time)"
    return (f"banned words: {len(BANNED)} fixed entries; NO account name could be read from USERNAME / USERPROFILE "
            "(unset, or shorter than 3 characters), so that word is not checked")


def banned_hits(prompt, negative, extra=""):
    """The banned words found in one request, as they may be shown.  'extra' is any other text that travels with
    the request (the Studio idempotency key).  Whole words only, case ignored; the form words are looked for in
    the prompt alone, every other word in the prompt, the negative prompt and 'extra'."""
    low = prompt.lower()
    everywhere = low + " " + negative.lower() + " " + extra.lower()
    hits = []
    for word, shown in [(w, w) for w in BANNED] + [(w, ACCOUNT_LABEL) for w in account_names() if w not in BANNED]:
        text = low if word in NEGATIVE_ONLY else everywhere
        if re.search(r"(?<!\w)" + re.escape(word) + r"(?!\w)", text) and shown not in hits:
            hits.append(shown)
    return hits


def compose(cfg, building):
    """(prompt, negative prompt) of one building of a prompts file, exactly as they are sent."""
    prompt = building["prompt"].strip() + " " + cfg["style_clause"].strip()
    negative = cfg["negative_common"].strip() + ", " + building["negative_extra"].strip()
    return prompt, negative


def problems(prompt, negative, prompt_limit, negative_limit, extra=""):
    """Everything that is wrong with one request (an empty list: it may be sent)."""
    found = []
    for label, text, limit in (("prompt", prompt, prompt_limit), ("negative", negative, negative_limit)):
        if len(text) > limit:
            found.append(f"{label} is {len(text)} code points (limit {limit})")
    for word in banned_hits(prompt, negative, extra):
        found.append(f"banned word '{word}'")
    if any(c in prompt or c in negative for c in "\r\n"):
        found.append("line break in a request text")
    return found
