"""Catalogue: assets.json entries (DATA_FORMATS 3.2) from cozykit sidecars.

usage (from pipeline/):
  python -m cozykit.catalog --out <file>              write the fragment {"format": 1, "assets": {...}}
  python -m cozykit.catalog --merge-into <assets.json> update a catalogue in place
  options: --root <R>   read sidecars under R/Sunturn/SourceAssets/meshes (default: the repository)
           --check      validate the result against pipeline/schemas/assets.schema.json
           --dry-run    print what --merge-into would change, write nothing
Default fragment location: pipeline/cozykit/catalog/assets.cozykit.json.

Ownership: the catalogue owns the ids of every set that has generators in pipeline/assets/<set>/
(except cal). Owned entries are replaced in place, new ones are appended, and owned entries whose
sidecar disappeared are removed. Every other entry (cal_*, tmp_*, hand-written ones) is kept byte
for byte, including its formatting and position. Only sidecars with "format": "cozykit-sidecar/1"
are read (the calibration set's sidecars are not cozykit's).
"""
import json
import os
import sys

from . import paths, vocab
from .sidecar import catalog_entry


def owned_sets():
    from .registry import list_sets
    return list_sets()


def collect(root=None):
    """{id: sidecar} for every cozykit sidecar under <root>/Sunturn/SourceAssets/meshes/*/."""
    base = os.path.join(paths.out_root(root), 'Sunturn', 'SourceAssets', 'meshes')
    out = {}
    if not os.path.isdir(base):
        return out
    for s in sorted(os.listdir(base)):
        d = os.path.join(base, s)
        if not os.path.isdir(d):
            continue
        for f in sorted(os.listdir(d)):
            if not f.endswith('.asset.json'):
                continue
            with open(os.path.join(d, f), encoding='utf-8') as fh:
                sc = json.load(fh)
            if sc.get('format') == vocab.SIDECAR_FORMAT:
                out[sc['assetId']] = sc
    return out


def entries(root=None):
    return {aid: catalog_entry(sc) for aid, sc in sorted(collect(root).items())}


def entry_text(entry):
    return json.dumps(entry, separators=(', ', ': '), ensure_ascii=False)


def fragment_text(ents):
    lines = ['{', '  "format": 1,', '  "assets": {']
    items = sorted(ents.items())
    for i, (aid, e) in enumerate(items):
        lines.append('    %s: %s%s' % (json.dumps(aid), entry_text(e), ',' if i < len(items) - 1 else ''))
    lines += ['  }', '}']
    return '\n'.join(lines) + '\n'


# ---------------------------------------------------------------------------------------------
# text-preserving merge
# ---------------------------------------------------------------------------------------------

def _skip_ws(t, i):
    while i < len(t) and t[i] in ' \t\r\n':
        i += 1
    return i


def _end_of_string(t, i):
    assert t[i] == '"'
    i += 1
    while t[i] != '"':
        i += 2 if t[i] == '\\' else 1
    return i + 1


def _end_of_value(t, i):
    """Index just past the JSON value starting at i."""
    c = t[i]
    if c == '"':
        return _end_of_string(t, i)
    if c in '{[':
        depth = 0
        while True:
            c = t[i]
            if c == '"':
                i = _end_of_string(t, i)
                continue
            if c in '{[':
                depth += 1
            elif c in '}]':
                depth -= 1
                if depth == 0:
                    return i + 1
            i += 1
    while i < len(t) and t[i] not in ',}] \t\r\n':
        i += 1
    return i


def _object_members(t, open_i):
    """Members of the object whose '{' is at open_i: [(key, lead_start, key_start, value_end)], close index."""
    i = open_i + 1
    members = []
    lead_start = i
    while True:
        i = _skip_ws(t, i)
        if t[i] == '}':
            return members, i
        key_start = i
        key_end = _end_of_string(t, i)
        key = json.loads(t[key_start:key_end])
        i = _skip_ws(t, key_end)
        assert t[i] == ':'
        i = _skip_ws(t, i + 1)
        vend = _end_of_value(t, i)
        members.append((key, lead_start, key_start, vend))
        i = _skip_ws(t, vend)
        if t[i] == ',':
            i += 1
            lead_start = i
        elif t[i] == '}':
            return members, i
        else:
            raise ValueError('unexpected %r at %d' % (t[i], i))


def merge_text(text, new_entries, owned_prefixes):
    """Return (merged text, report dict). new_entries: {id: entry dict} (all owned ids present)."""
    json.loads(text)        # must be valid to begin with
    top_open = _skip_ws(text, 0)
    members, _ = _object_members(text, top_open)
    assets = [m for m in members if m[0] == 'assets']
    if not assets:
        raise ValueError('no "assets" object')
    _, _, key_start, vend = assets[0]
    obj_open = text.index('{', text.index(':', key_start + len('"assets"')))
    items, close_i = _object_members(text, obj_open)

    def owned(aid):
        return aid.split('_', 1)[0] in owned_prefixes

    lead_default = '\n    '
    for (_, ls, ks, _) in items:
        lead_default = text[ls:ks]
        break
    out = []
    seen = set()
    rep = {'kept': 0, 'replaced': 0, 'unchanged': 0, 'added': 0, 'removed': 0}
    for (aid, ls, ks, ve) in items:
        lead = text[ls:ks]
        raw = text[ks:ve]
        if owned(aid):
            if aid in new_entries:
                new_raw = '%s: %s' % (json.dumps(aid), entry_text(new_entries[aid]))
                if json.loads('{%s}' % raw) == {aid: new_entries[aid]}:
                    rep['unchanged'] += 1
                    out.append((lead, raw))
                else:
                    rep['replaced'] += 1
                    out.append((lead, new_raw))
                seen.add(aid)
            else:
                rep['removed'] += 1
        else:
            rep['kept'] += 1
            out.append((lead, raw))
    for aid in sorted(new_entries):
        if aid not in seen:
            rep['added'] += 1
            out.append((lead_default, '%s: %s' % (json.dumps(aid), entry_text(new_entries[aid]))))
    trailing_start = items[-1][3] if items else obj_open + 1
    trailing = text[trailing_start:close_i]
    if not items:
        trailing = '\n  '
    body = ','.join(lead + raw for lead, raw in out)
    merged = text[:obj_open + 1] + body + trailing + text[close_i:]
    check = json.loads(merged)
    for aid, e in new_entries.items():
        if check['assets'].get(aid) != e:
            raise AssertionError('merge lost entry %s' % aid)
    return merged, rep


def schema_check(doc):
    try:
        import jsonschema
    except ImportError:
        return ['jsonschema not installed: schema check skipped']
    with open(os.path.join(paths.SCHEMAS, 'assets.schema.json'), encoding='utf-8') as f:
        schema = json.load(f)
    v = jsonschema.Draft202012Validator(schema)
    return ['%s: %s' % ('/'.join(str(p) for p in e.path), e.message) for e in v.iter_errors(doc)]


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)

    def opt(name):
        if name in argv:
            i = argv.index(name)
            v = argv[i + 1]
            del argv[i:i + 2]
            return v
        return None
    root = opt('--root')
    out = opt('--out')
    merge_into = opt('--merge-into')
    check = '--check' in argv
    dry = '--dry-run' in argv
    ents = entries(root)
    prefixes = set(owned_sets())
    stray = [a for a in ents if a.split('_', 1)[0] not in prefixes]
    if stray:
        print('catalog: ignoring sidecars of sets without generators: %s' % ', '.join(stray))
        ents = {a: e for a, e in ents.items() if a not in stray}
    rc = 0
    if out or not merge_into:
        out = out or paths.CATALOG_FRAGMENT
        text = fragment_text(ents)
        if check:
            errs = schema_check(json.loads(text))
            for e in errs:
                print('schema: %s' % e)
            rc |= 1 if errs and not errs[0].startswith('jsonschema not installed') else 0
        os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
        changed = _write_if_changed(out, text)
        print('catalog: %d entries -> %s (%s)' % (len(ents), out, 'written' if changed else 'unchanged'))
    if merge_into:
        with open(merge_into, encoding='utf-8') as f:
            text = f.read()
        merged, rep = merge_text(text, ents, prefixes)
        if check:
            errs = schema_check(json.loads(merged))
            for e in errs:
                print('schema: %s' % e)
            rc |= 1 if errs and not errs[0].startswith('jsonschema not installed') else 0
        print('merge: kept %(kept)d foreign, %(unchanged)d unchanged, %(replaced)d replaced, %(added)d added, '
              '%(removed)d removed' % rep)
        if dry:
            print('dry run: nothing written')
        elif merged != text:
            _write_if_changed(merge_into, merged)
            print('merge: wrote %s' % merge_into)
        else:
            print('merge: %s already up to date' % merge_into)
    return rc


def _write_if_changed(path, text):
    data = text.encode('utf-8')
    if os.path.exists(path):
        with open(path, 'rb') as f:
            if f.read() == data:
                return False
    with open(path, 'wb') as f:
        f.write(data)
    return True


if __name__ == '__main__':
    sys.exit(main())
