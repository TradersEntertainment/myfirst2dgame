# Author-friendly JSON: objects one key per line, arrays of scalars (and short arrays of short
# scalar arrays) on one line. Output is strict JSON (json.loads round-trips it).
import json
def _scalar(v): return not isinstance(v, (dict, list))
def _inline(v):
    if isinstance(v, list) and all(_scalar(x) for x in v): return True
    if isinstance(v, list) and all(isinstance(x, list) and all(_scalar(y) for y in x) for x in v):
        return len(json.dumps(v)) <= 100
    if isinstance(v, dict) and all(_scalar(x) or _inline(x) for x in v.values()):
        return len(json.dumps(v, ensure_ascii=False)) <= 100
    return False
def _fmt(v, ind):
    pad = "  " * ind
    if _scalar(v) or _inline(v):
        return json.dumps(v, ensure_ascii=False)
    if isinstance(v, dict):
        if not v: return "{}"
        items = [f'{pad}  {json.dumps(k, ensure_ascii=False)}: {_fmt(x, ind + 1)}' for k, x in v.items()]
        return "{\n" + ",\n".join(items) + "\n" + pad + "}"
    if not v: return "[]"
    items = [pad + "  " + _fmt(x, ind + 1) for x in v]
    return "[\n" + ",\n".join(items) + "\n" + pad + "]"
def dumps(v):
    s = _fmt(v, 0) + "\n"
    assert json.loads(s) == v
    return s
