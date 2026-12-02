"""Deterministic JSON text for the level builder, and the merge that keeps what the builder does not own.

The chapter files (Content/Sunturn/Data/probe_*.json) are read by the shell, the lab (st_feel_lab read_probe_feel) and the
tools; they are hand-tuned in places (texts, looks, the look block, the camera). The builder writes only the members it
owns and keeps every other member's text byte for byte: `merge_object_text` finds the top-level members of an object's
text by scanning it (strings and escapes respected, brackets counted), replaces the owned ones in place and appends the
owned ones the file did not have, in the order given.

Numbers: `num` writes a float with at most 4 decimals, no trailing zeros and never "-0", so the same description gives
the same bytes on every machine (Python's float formatting of a rounded value is exact for these magnitudes).
"""
import json

INDENT = '  '


def num(v):
    """A number as the builder writes it: integers plainly, floats rounded to 4 decimals without trailing zeros."""
    if isinstance(v, bool):
        raise TypeError('a bool is not a number')
    if isinstance(v, int):
        return str(v)
    r = round(float(v), 4)
    if r == 0.0:
        return '0'
    s = '%.4f' % r
    s = s.rstrip('0').rstrip('.')
    return s


def text(s):
    return json.dumps(s, ensure_ascii=False)


def compact(v):
    """One value on one line: objects keep their key order, lists their order."""
    if isinstance(v, dict):
        return '{' + ', '.join(text(k) + ': ' + compact(x) for k, x in v.items()) + '}'
    if isinstance(v, (list, tuple)):
        return '[' + ', '.join(compact(x) for x in v) + ']'
    if isinstance(v, bool):
        return 'true' if v else 'false'
    if v is None:
        return 'null'
    if isinstance(v, (int, float)):
        return num(v)
    if isinstance(v, str):
        return text(v)
    raise TypeError('cannot write %r' % (v,))


def block(v, level=1, wide=80):
    """A value written over lines: an object one member per line, a list of objects or lists one entry per line,
    anything short on one line. level: the indent of the value's own members."""
    one = compact(v)
    if len(one) <= wide or not isinstance(v, (dict, list, tuple)):
        return one
    pad = INDENT * level
    end = INDENT * (level - 1)
    if isinstance(v, dict):
        parts = [pad + text(k) + ': ' + block(x, level + 1, wide) for k, x in v.items()]
        return '{\n' + ',\n'.join(parts) + '\n' + end + '}'
    parts = [pad + block(x, level + 1, wide) if isinstance(x, (dict, list, tuple)) and len(compact(x)) > 200
             else pad + compact(x) for x in v]
    return '[\n' + ',\n'.join(parts) + '\n' + end + ']'


# ---- scanning an object's text for its members ----

def _skip_ws(s, i):
    while i < len(s) and s[i] in ' \t\r\n':
        i += 1
    return i


def _string_end(s, i):
    """s[i] is '"': the index just past the closing quote."""
    i += 1
    while i < len(s):
        c = s[i]
        if c == '\\':
            i += 2
            continue
        if c == '"':
            return i + 1
        i += 1
    raise ValueError('unterminated string')


def _value_end(s, i):
    """The index just past the JSON value starting at s[i]."""
    c = s[i]
    if c == '"':
        return _string_end(s, i)
    if c in '{[':
        depth = 0
        while i < len(s):
            c = s[i]
            if c == '"':
                i = _string_end(s, i)
                continue
            if c in '{[':
                depth += 1
            elif c in '}]':
                depth -= 1
                if depth == 0:
                    return i + 1
            i += 1
        raise ValueError('unbalanced brackets')
    j = i
    while j < len(s) and s[j] not in ',}] \t\r\n':
        j += 1
    return j


def members(obj_text):
    """[(key, value_text)] of the top-level members of an object's text, in order, values verbatim."""
    s = obj_text
    i = _skip_ws(s, 0)
    if i >= len(s) or s[i] != '{':
        raise ValueError('not an object')
    i += 1
    out = []
    while True:
        i = _skip_ws(s, i)
        if s[i] == '}':
            return out
        if s[i] != '"':
            raise ValueError('expected a key at %d' % i)
        k_end = _string_end(s, i)
        key = json.loads(s[i:k_end])
        i = _skip_ws(s, k_end)
        if s[i] != ':':
            raise ValueError('expected : at %d' % i)
        i = _skip_ws(s, i + 1)
        v_end = _value_end(s, i)
        out.append((key, s[i:v_end]))
        i = _skip_ws(s, v_end)
        if s[i] == ',':
            i += 1
        elif s[i] != '}':
            raise ValueError('expected , or } at %d' % i)


def reindent(value_text, from_level, to_level):
    """A member's verbatim text moved from one indent level to another (only its continuation lines move)."""
    if from_level == to_level:
        return value_text
    lines = value_text.split('\n')
    old = INDENT * from_level
    new = INDENT * to_level
    out = [lines[0]]
    for ln in lines[1:]:
        out.append(new + ln[len(old):] if ln.startswith(old) else ln)
    return '\n'.join(out)


def write_object(pairs, level=1):
    """An object from (key, value_text) pairs, one member per line at `level`."""
    pad = INDENT * level
    end = INDENT * (level - 1)
    if not pairs:
        return '{}'
    return '{\n' + ',\n'.join(pad + text(k) + ': ' + v for k, v in pairs) + '\n' + end + '}'


def merge_object_text(obj_text, owned, level=1):
    """The object's text with the owned members replaced (in place) or appended (in `owned`'s order); every other member
    is kept byte for byte. owned: [(key, value_text)] already written at `level + 1`'s indent; a value_text of None
    removes that member."""
    have = members(obj_text)
    owned_map = dict(owned)
    pairs = []
    seen = set()
    for k, v in have:
        if k in owned_map:
            seen.add(k)
            if owned_map[k] is not None:
                pairs.append((k, owned_map[k]))
        else:
            pairs.append((k, v))
    for k, v in owned:
        if k not in seen and v is not None:
            pairs.append((k, v))
    return write_object(pairs, level)
