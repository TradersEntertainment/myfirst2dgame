"""Print the KF1 asset table (id, source, triangles, textures, .glb size, status) from the sidecars of
the scene's assets, from a meshes root (default: the repository's Sunturn/SourceAssets/meshes).
usage: python asset_table.py [meshes_root] [--md]"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, '..', '..', '..'))
STANDIN = {}       # id -> why it is a stand-in (filled from the scene notes below)


def main():
    a = [x for x in sys.argv[1:] if not x.startswith('--')]
    root = a[0] if a else os.path.join(REPO, 'Sunturn', 'SourceAssets', 'meshes')
    with open(os.path.join(HERE, 'scene.json')) as f:
        sc = json.load(f)
    ids = sorted({p['asset'] for p in sc['placements']})
    rows = []
    for aid in ids:
        sp = os.path.join(root, aid.split('_', 1)[0], aid + '.asset.json')
        if not os.path.exists(sp):
            rows.append((aid, 'MISSING', 0, '', 0, ''))
            continue
        with open(sp) as f:
            s = json.load(f)
        gen = s.get('generator', '')
        src = 'Tripo set 3 + ingest' if '/ingest/' in gen else 'code'
        tex = ', '.join('%s %d' % (t['name'].split('_')[-1], t['size'][0]) for t in s.get('textures', []))
        rows.append((aid, src, s['triangles'], tex, s['fileBytes'], s.get('profile', '')))
    md = '--md' in sys.argv
    if md:
        print('| id | source | triangles | textures | .glb KB |')
        print('|---|---|---|---|---|')
    tot_t = tot_b = 0
    for r in rows:
        tot_t += r[2]
        tot_b += r[4]
        if md:
            print('| `%s` | %s | %d | %s | %.0f |' % (r[0], r[1], r[2], r[3], r[4] / 1024.0))
        else:
            print('%-26s %-22s %7d  %-48s %8.0f KB' % (r[0], r[1], r[2], r[3][:48], r[4] / 1024.0))
    print(('| total | | %d | | %.0f |' if md else 'total %d triangles, %.0f KB') % (tot_t, tot_b / 1024.0))


if __name__ == '__main__':
    main()
