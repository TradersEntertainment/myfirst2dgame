"""Ingest every KF1 intent (pipeline/assets/{sat,chr,cmn}/ingest/*.json; each names its "source")
through cozykit.ingest. usage (from pipeline/): python previz/kf1/ingest_all.py [ids...] [--out R] [--preview] [--force]"""
import glob
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
PIPE = os.path.normpath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, PIPE)

if __name__ == '__main__':
    argv = sys.argv[1:]
    out = '/tmp/sunturn-kf1/assets'
    if '--out' in argv:
        i = argv.index('--out')
        out = argv[i + 1]
        del argv[i:i + 2]
    flags = [a for a in argv if a.startswith('--')]
    ids = [a for a in argv if not a.startswith('--')]
    from cozykit import ingest
    rc = 0
    for p in sorted(glob.glob(os.path.join(PIPE, 'assets', '*', 'ingest', '*.json'))):
        with open(p) as f:
            it = json.load(f)
        if ids and it['id'] not in ids:
            continue
        src = os.path.normpath(os.path.join(os.path.dirname(p), it['source']))
        rc |= ingest.main([src, '--intent', p, '--out', out] + flags)
    sys.exit(rc)
