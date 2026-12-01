"""Compose the request texts, measure them and look for words that must not be sent to the generator.

    python -I check_prompts.py

Two files are checked: _cfg/prompts.json (the Studio MCP requests, up to 2000 code points per text) and
_cfg/prompts_api.json (the same requests shortened for the OpenAPI: prompt up to 1024 characters, negative
prompt up to 255).  The rules themselves are in prompt_rules.py, which tripo_api.py uses too.
_cfg/prompts_final.json (the exact Studio strings to send) is written only when no problem was found in
either file, and it is left untouched when it already holds the same texts.
"""
import importlib.util
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
CFG = os.path.join(os.path.dirname(HERE), "_cfg")
OUT = os.path.join(CFG, "prompts_final.json")


def load_beside(name):
    """Import a module that lies beside this file by its path ('python -I' leaves the script's folder out of
    sys.path).  No __pycache__ is left in the round folder."""
    spec = importlib.util.spec_from_file_location(name, os.path.join(HERE, name + ".py"))
    mod = importlib.util.module_from_spec(spec)
    keep = sys.dont_write_bytecode
    sys.dont_write_bytecode = True
    try:
        spec.loader.exec_module(mod)
    finally:
        sys.dont_write_bytecode = keep
    return mod


rules = load_beside("prompt_rules")
LIMIT = rules.STUDIO_LIMIT   # Unicode code points, the generator's limit for prompt_text and negative_prompt


def main():
    for stream in (sys.stdout, sys.stderr):
        if hasattr(stream, "reconfigure"):
            stream.reconfigure(encoding="utf-8", errors="replace")   # the console is cp1254: it cannot show every banned word
    with open(os.path.join(CFG, "prompts.json"), "r", encoding="utf-8") as fh:
        cfg = json.load(fh)
    final = {"params": cfg["params"], "buildings": {}}
    ok = True
    for bid, b in sorted(cfg["buildings"].items(), key=lambda kv: kv[1]["order"]):
        prompt, negative = rules.compose(cfg, b)
        problems = rules.problems(prompt, negative, LIMIT, LIMIT, b["idempotency_key"])
        final["buildings"][bid] = {"order": b["order"], "idempotency_key": b["idempotency_key"],
                                   "prompt_text": prompt, "negative_prompt": negative,
                                   "prompt_code_points": len(prompt), "negative_code_points": len(negative)}
        print(f"{bid}: prompt {len(prompt)} cp, negative {len(negative)} cp, key {b['idempotency_key']} -> "
              + ("OK" if not problems else "PROBLEMS: " + "; ".join(problems)))
        ok = ok and not problems
    api_path = os.path.join(CFG, "prompts_api.json")
    if os.path.isfile(api_path):
        with open(api_path, "r", encoding="utf-8") as fh:
            api = json.load(fh)
        p_limit, n_limit = rules.API_PROMPT_LIMIT, rules.API_NEGATIVE_LIMIT
        for bid, b in api["buildings"].items():
            prompt, negative = rules.compose(api, b)
            problems = rules.problems(prompt, negative, p_limit, n_limit)
            print(f"{bid} (OpenAPI): prompt {len(prompt)}/{p_limit}, negative {len(negative)}/{n_limit} -> "
                  + ("OK" if not problems else "PROBLEMS: " + "; ".join(problems)))
            ok = ok and not problems
    else:
        print("no _cfg/prompts_api.json: only the Studio requests were checked")
    print(rules.account_note())
    if not ok:
        print("NOT written (problems above):", OUT)
        sys.exit(1)
    text = json.dumps(final, indent=2, ensure_ascii=False)
    old = None
    if os.path.isfile(OUT):
        with open(OUT, "r", encoding="utf-8") as fh:
            old = fh.read()
    if old == text:
        print("unchanged:", OUT)
    else:
        tmp = OUT + ".tmp"
        with open(tmp, "w", encoding="utf-8") as fh:
            fh.write(text)
        os.replace(tmp, OUT)
        print("written:" if old is None else "written (the texts differ from the earlier file):", OUT)
    sys.exit(0)


if __name__ == "__main__":
    main()
