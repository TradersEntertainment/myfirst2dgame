"""Checks the NPC round's request texts with the diorama round's one rule module (prompt_rules.py).

    python -I check_npc_prompts.py

Prints each NPC's composed request (lengths and problems) and exits 1 when anything is wrong.  Reads only.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROUND = os.path.dirname(HERE)
sys.path.insert(0, os.path.normpath(os.path.join(ROUND, "..", "tripo_diorama", "_tools")))
import prompt_rules  # noqa: E402


def compose(cfg, npc):
    prompt = npc["prompt"].strip() + " " + cfg["style_clause"].strip()
    negative = cfg["negative_common"].strip() + ", " + npc["negative_extra"].strip()
    return prompt, negative


def main():
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    with open(os.path.join(ROUND, "_cfg", "prompts.json"), encoding="utf-8") as fh:
        cfg = json.load(fh)
    print(prompt_rules.account_note())
    bad = 0
    for npc_id, npc in sorted(cfg["npcs"].items(), key=lambda kv: kv[1]["order"]):
        prompt, negative = compose(cfg, npc)
        found = prompt_rules.problems(prompt, negative, prompt_rules.STUDIO_LIMIT, prompt_rules.STUDIO_LIMIT,
                                      extra=npc["idempotency_key"])
        bad += bool(found)
        print(f"{npc_id}: prompt {len(prompt)} / negative {len(negative)} code points: {'OK' if not found else '; '.join(found)}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
