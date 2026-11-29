"""The strip wears the street (feel lab pass S, stage 1: the stone; brief docs/handoff/briefs/feel_lab_passS_strip_stone.md).

usage (from pipeline/, with the venv's python: needs pillow, numpy):
  python -m cozykit.strip [--src ../previews/street/strip/strip.json] [--tool ../native/demo/build/gcc20/feel_tool]
                          [--probe ../Sunturn/Content/Sunturn/Data/probe_feel.json] [--out <root>] [--no-catalog]
then `make -C ../native/demo probe_feel street_previews` (probe_feel.json gains the cards; the composites).

What it does, with no coordinate typed by hand:
  - the strip's blocks come from the generator itself (`feel_tool dump-strip`: x0, x1, y0, y1, z0, z1, look,
    solid); the height each block is DRAWN to (the west end wall stops at y 4) and the void's dark back come from
    the statics feel_tool wrote into probe_feel.json (the statics do not depend on the cards);
  - every front face the game camera sees (every solid block that is not the void; the picture's rows reach down
    to y -4, below which the camera never looks) gets one card: the wall picture (previz/street/strip.py: the
    retaining wall in the round-3 dusk, graded like the house tiles) cut at that face's own place, the kerb
    picture laid along its top edge (0.18 m, its worn lip at the face's top), a dark joint where a step's kerb
    ends against a lower neighbour;
  - the cut in the lane (the void) gets the same stone, darker, on the face of its back that the camera sees;
  - writes pipeline/backdrop/serit/: one JPEG tile per card + backdrop.json (cards.py's tile format, layer
    'strip') and builds the assets bkd_serit_<n> through cozykit.cards (GLB, sidecar, preview, assets.json);
  - writes pipeline/backdrop/serit/lab_cards.json: the cards in probe_feel.json's own "backdrop" format
    (x / y = the middle of the lower edge, z = a hair (1 cm) in front of the face, nits = the house row's), which
    `feel_tool probe-json --strip` adds to the lab's backdrop list (far to near).
"""
import json
import os
import subprocess
import sys

from . import paths

STREET = 'serit'
PICTURE_Y0 = -4.0          # the wall picture's lowest row (the camera never looks below it)
HAIR = 0.01                # a card stands this far in front of its face
GAP_DARK = 0.55            # the stone inside the cut in the lane
NITS = 1.8                 # measured in the engine (PC round S, 2026-11-29): at the house row's 1.1 the wall came out at
                           # half the composite's brightness (7.2 against 13.7); 1.8 gives 13.5. The street cards stay 1.1.
JOINT_DARK = 0.55          # the kerb's end against a lower step: a joint, 1 cm
DEFAULT_SRC = os.path.join(paths.REPO, 'previews', 'street', 'strip', 'strip.json')
DEFAULT_TOOL = os.path.join(paths.REPO, 'native', 'demo', 'build', 'gcc20', 'feel_tool')
DEFAULT_PROBE = os.path.join(paths.REPO, 'Sunturn', 'Content', 'Sunturn', 'Data', 'probe_feel.json')
DEST = os.path.join(paths.PIPELINE_DIR, 'backdrop', STREET)


class StripError(Exception):
    pass


def _close(a, b, eps=1e-3):
    return abs(a - b) < eps


def faces(blocks, statics, voids):
    """[(kind, x0, x1, y0, y1, z)] the faces the camera sees: kind 'face' (a block's front) or 'gap' (the void's back)."""
    out = []
    for b in blocks:
        if not b['solid'] or b['look'] == 'void' or b.get('round'):
            continue
        cx = 0.5 * (b['x0'] + b['x1'])
        cz = 0.5 * (b['z0'] + b['z1'])
        drawn = [st for st in statics if st['asset'] == 'shape_cube' and _close(st['pos'][0], cx) and _close(st['pos'][2], cz)
                 and _close(st['pos'][1], b['y0']) and _close(st['scale'][0], b['x1'] - b['x0'])]
        if len(drawn) != 1:
            raise StripError('block x %.2f..%.2f: %d statics drawn for it in probe_feel.json (want 1)' % (b['x0'], b['x1'], len(drawn)))
        top = drawn[0]['pos'][1] + drawn[0]['scale'][1]
        y0 = max(b['y0'], PICTURE_Y0)
        if top - y0 > 0.01:
            out.append(('face', b['x0'], b['x1'], y0, top, b['z0']))
    for v in voids:
        x0, x1 = v['min'][0], v['max'][0]
        back = [st for st in statics if st['asset'] == 'shape_cube' and st.get('shadows') is False and
                _close(st['pos'][0], 0.5 * (x0 + x1)) and _close(st['scale'][0], x1 - x0)]
        if len(back) != 1:
            raise StripError('void x %.2f..%.2f: its dark back not found in probe_feel.json statics' % (x0, x1))
        st = back[0]
        out.append(('gap', x0, x1, max(st['pos'][1], PICTURE_Y0), st['pos'][1] + st['scale'][1], st['pos'][2] - st['scale'][2] / 2))
    out.sort(key=lambda f: (f[1], f[3]))
    return out


def neighbour_top(fs, x, side_of, eps=1e-3):
    """The top of the face that meets x from the given side ('left' ends at x, 'right' starts at x), or None."""
    best = None
    for k, x0, x1, y0, y1, z in fs:
        if k != 'face':
            continue
        if (side_of == 'left' and abs(x1 - x) < eps) or (side_of == 'right' and abs(x0 - x) < eps):
            best = y1 if best is None else max(best, y1)
    return best


def cut(src_doc, src_dir, fs):
    """[(tile image, face)] the pictures for every face."""
    import numpy as np
    from PIL import Image
    ppm = float(src_doc['ppm'])
    wall = np.asarray(Image.open(os.path.join(src_dir, src_doc['wall']['file'])).convert('RGB'), np.float32) / 255.0
    kerb = np.asarray(Image.open(os.path.join(src_dir, src_doc['kerb']['file'])).convert('RGB'), np.float32) / 255.0
    wx0, wx1, wy0, wy1 = src_doc['wall']['rect']
    kx0 = src_doc['kerb']['rect'][0]
    valid = src_doc['wall']['valid']
    out = []
    for f in fs:
        kind, x0, x1, y0, y1, z = f
        probe = [(x, y0 + (y1 - y0) * k / 40.0) for x in (x0, 0.5 * (x0 + x1), x1) for k in range(41)]
        if not all(any(v[0] - 1e-6 <= x <= v[1] + 1e-6 and v[2] - 1e-6 <= y <= v[3] + 1e-6 for v in valid) for x, y in probe):
            raise StripError('%s x %.2f..%.2f y %.2f..%.2f lies outside the wall picture\'s rendered parts %s' % (kind, x0, x1, y0, y1, valid))
        c0, c1 = int(round((x0 - wx0) * ppm)), int(round((x1 - wx0) * ppm))
        r0, r1 = int(round((wy1 - y1) * ppm)), int(round((wy1 - y0) * ppm))
        tile = wall[r0:r1, c0:c1].copy()
        if kind == 'gap':
            tile *= GAP_DARK
        else:
            kc0, kc1 = int(round((x0 - kx0) * ppm)), int(round((x1 - kx0) * ppm))
            kr = min(kerb.shape[0], tile.shape[0])
            tile[:kr] = kerb[:kr, kc0:kc1]                     # its worn lip at the face's top
            jw = max(1, int(round(0.01 * ppm)))
            for side, x in (('left', x0), ('right', x1)):
                nb = neighbour_top(fs, x, side)
                if nb is None or nb < y1 - 0.02:                # the kerb's end shows: a joint
                    cols = slice(0, jw) if side == 'left' else slice(tile.shape[1] - jw, tile.shape[1])
                    tile[:kr, cols] *= JOINT_DARK
        out.append((np.clip(tile, 0, 1), f))
    return out, ppm


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)

    def opt(name, default=None):
        if name in argv:
            i = argv.index(name)
            v = argv[i + 1]
            del argv[i:i + 2]
            return v
        return default
    src = os.path.abspath(opt('--src', DEFAULT_SRC))
    tool = opt('--tool', DEFAULT_TOOL)
    probe = opt('--probe', DEFAULT_PROBE)
    out_root = opt('--out')
    catalog = '--no-catalog' not in argv
    try:
        import numpy as np
        from PIL import Image
        from . import cards
        strip = json.loads(subprocess.check_output([tool, 'dump-strip']))
        if any('z0' not in b for b in strip['blocks']):
            raise StripError('%s dump-strip has no z0/z1: rebuild it (make -C native/demo)' % tool)
        with open(probe, encoding='utf-8') as f:
            pdoc = json.load(f)
        with open(src, encoding='utf-8') as f:
            sdoc = json.load(f)
        fs = faces(strip['blocks'], pdoc['statics'], strip['collision'].get('voids', []))
        tiles, ppm = cut(sdoc, os.path.dirname(src), fs)
        os.makedirs(DEST, exist_ok=True)
        for fn in os.listdir(DEST):
            if fn.startswith(STREET + '_') and fn.endswith('.jpg'):
                os.remove(os.path.join(DEST, fn))
        tl, lab = [], []
        for n, (img, (kind, x0, x1, y0, y1, z)) in enumerate(tiles):
            fn = '%s_%d.jpg' % (STREET, n)
            Image.fromarray((img * 255 + 0.5).astype(np.uint8)).save(os.path.join(DEST, fn), quality=92, subsampling=0)
            zc = round(z - HAIR, 4)
            tl.append(dict(file=fn, layer='strip', rect=[round(x0, 4), round(x1, 4), round(y0, 4), round(y1, 4)], z=zc, ppm=ppm,
                           px=[int(img.shape[1]), int(img.shape[0])],
                           how='%s: cut from %s at its own place%s' % (
                               'the strip\'s block front' if kind == 'face' else 'the back of the cut in the lane, darker',
                               os.path.relpath(src, paths.REPO), ', the kerb along its top' if kind == 'face' else '')))
            lab.append(dict(asset=cards.card_id(STREET, 'strip', n), x=round(0.5 * (x0 + x1), 4), y=round(y0, 4), z=zc,
                            width=round(x1 - x0, 4), height=round(y1 - y0, 4), nits=NITS))
        meta = dict(about='Sunturn feel lab pass S: the strip\'s front faces as the street\'s wall (cozykit/strip.py from '
                          '%s). Metres: +X right, +Y up, z behind the play lane (the faces are at z -0.8).' % os.path.relpath(src, paths.REPO),
                    tiles=tl)
        with open(os.path.join(DEST, 'backdrop.json'), 'w', encoding='utf-8', newline='\n') as f:
            json.dump(meta, f, indent=1, ensure_ascii=False)
            f.write('\n')
        with open(os.path.join(DEST, 'lab_cards.json'), 'w', encoding='utf-8', newline='\n') as f:
            f.write('{\n "about": "Pass S: the strip\'s stone cards for probe_feel.json\'s backdrop list (feel_tool probe-json --strip); '
                    'written by cozykit/strip.py, do not edit by hand (tune nits in probe_feel.json, then here).",\n "backdrop": [\n')
            f.write(',\n'.join('  ' + json.dumps(c, ensure_ascii=False) for c in lab))
            f.write('\n ]\n}\n')
        print('strip: %d faces (%d gap) -> %d cards in %s' % (len(fs), sum(1 for f in fs if f[0] == 'gap'), len(lab), paths.rel_to_repo(DEST)))
        ids, errors = cards.build(os.path.join(DEST, 'backdrop.json'), STREET, out_root, catalog)
    except (StripError, cards.CardError, OSError, ValueError, KeyError, subprocess.CalledProcessError) as e:
        print('strip: %s' % e)
        return 1
    print('strip %s: %d cards, %d errors' % (STREET, len(ids), len(errors)))
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main())
