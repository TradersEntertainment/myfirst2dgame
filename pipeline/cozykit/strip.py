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
FACE_Z = -0.8              # pass S2a: the strip's blocks' front (a 'beyond' face stands in that plane)
CAP_PROUD = 0.01           # pass S2a: a cap card stands this much further forward than its face's card
# pass S2a round 2: cards that lie (cozykit.cards "facing"): the tops the camera looks down on, the west flanks it sees
TOP_LIFT = 0.006           # a top card lies this far over its block's top (the 1 cm top skin reaches +4 mm)
TOP_MAX = 3.0              # a block whose top is higher than this is seen from below (the gate pier): no top card
FLANK_SHADE = (0.9, 0.84, 0.76)    # a west flank: out of the south sky, toward the afterglow (darker, a little warm)
FLANK_LIP = 0.12           # m: the edge course along a low flank's top (the kerb picture's stone)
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


def pictures(src_doc, src_dir):
    """[(wall, kerb, wall rect, kerb x0, valid rects)]: the wall picture and, pass S stage 2a, the east one
    (strip.json "wall_e" / "kerb_e", previz/street/strip.py --assemble-east). A face is cut from the first picture
    whose rendered parts hold it whole, so the faces of the old stretch keep their old picture byte for byte."""
    import numpy as np
    from PIL import Image
    out = []
    for wk, kk in (('wall', 'kerb'), ('wall_e', 'kerb_e')):
        if wk not in src_doc:
            continue
        wall = np.asarray(Image.open(os.path.join(src_dir, src_doc[wk]['file'])).convert('RGB'), np.float32) / 255.0
        kerb = np.asarray(Image.open(os.path.join(src_dir, src_doc[kk]['file'])).convert('RGB'), np.float32) / 255.0
        out.append((wall, kerb, src_doc[wk]['rect'], src_doc[kk]['rect'][0], src_doc[wk]['valid']))
    return out


def in_valid(valid, x0, x1, y0, y1):
    probe = [(x, y0 + (y1 - y0) * k / 40.0) for x in (x0, 0.5 * (x0 + x1), x1) for k in range(41)]
    return all(any(v[0] - 1e-6 <= x <= v[1] + 1e-6 and v[2] - 1e-6 <= y <= v[3] + 1e-6 for v in valid) for x, y in probe)


def patches(src_doc, src_dir):
    """[(picture, rect, blend)] pass S2a round 2: pictures laid over every face cut from another picture, with a
    crossfade over blend (x): the wall rendered again east of the finished stretch (strip.json "patches")."""
    import numpy as np
    from PIL import Image
    out = []
    for p in src_doc.get('patches', []):
        img = np.asarray(Image.open(os.path.join(src_dir, p['file'])).convert('RGB'), np.float32) / 255.0
        out.append((img, [float(v) for v in p['rect']], [float(v) for v in p['blend']]))
    return out


def lay_patches(tile, pats, ppm, x0, x1, y0, y1):
    """The face x0..x1, y0..y1 (tile: its pixels) with the patches laid over it, column weight 0 west of blend[0],
    1 east of blend[1]; rows outside a patch's rect keep the tile."""
    import numpy as np
    for img, (px0, px1, py0, py1), (b0, b1) in pats:
        if x1 <= b0 or x0 >= px1 or y1 <= py0 or y0 >= py1:
            continue
        h, w = tile.shape[:2]
        xs = x0 + (np.arange(w) + 0.5) / ppm
        ys = y1 - (np.arange(h) + 0.5) / ppm
        wgt = np.clip((xs - b0) / max(b1 - b0, 1e-6), 0, 1) * ((xs >= px0) & (xs <= px1))
        rows = (ys >= py0 - 1e-6) & (ys <= py1 + 1e-6)
        cols = np.nonzero(wgt > 0)[0]
        rr = np.nonzero(rows)[0]
        if not len(cols) or not len(rr):
            continue
        c_src = np.clip(np.round((xs[cols] - px0) * ppm - 0.5).astype(int), 0, img.shape[1] - 1)
        r_src = np.clip(np.round((py1 - ys[rr]) * ppm - 0.5).astype(int), 0, img.shape[0] - 1)
        src = img[np.ix_(r_src, c_src)]
        cur = tile[np.ix_(rr, cols)]
        ww = wgt[cols][None, :, None]
        tile[np.ix_(rr, cols)] = cur * (1 - ww) + src * ww
    return tile


def caps(src_doc):
    """[('cap', x0, x1, y0, y1, None)] pass S stage 2a: stones that stand proud of a face (the gate pier's cap)."""
    return [('cap',) + tuple(float(v) for v in c['rect']) + (None,) for c in src_doc.get('caps', [])]


def cut(src_doc, src_dir, fs):
    """[(tile image, face)] the pictures for every face."""
    import numpy as np
    ppm = float(src_doc['ppm'])
    pics = pictures(src_doc, src_dir)
    pats = patches(src_doc, src_dir)
    pier = src_doc.get('pier', {}).get('x')
    out = []
    for f in fs:
        kind, x0, x1, y0, y1, z = f
        src = [p for p in pics if in_valid(p[4], x0, x1, y0, y1)]
        if not src:
            raise StripError('%s x %.2f..%.2f y %.2f..%.2f lies outside the wall pictures\' rendered parts %s' % (
                kind, x0, x1, y0, y1, [p[4] for p in pics]))
        wall, kerb, (wx0, wx1, wy0, wy1), kx0, valid = src[0]
        c0, c1 = int(round((x0 - wx0) * ppm)), int(round((x1 - wx0) * ppm))
        r0, r1 = int(round((wy1 - y1) * ppm)), int(round((wy1 - y0) * ppm))
        tile = wall[r0:r1, c0:c1].copy()
        tile = lay_patches(tile, pats, ppm, x0, x1, y0, y1)
        if kind == 'gap':
            tile *= GAP_DARK
        elif kind == 'cap' or (pier and x0 >= pier[0] - 1e-3 and x1 <= pier[1] + 1e-3):
            pass                                                # the pier carries its own dressed blocks and cap
        else:
            kc0, kc1 = int(round((x0 - kx0) * ppm)), int(round((x1 - kx0) * ppm))
            kr = min(kerb.shape[0], tile.shape[0])
            keep = tile[:kr].copy()
            tile[:kr] = kerb[:kr, kc0:kc1]                     # its worn lip at the face's top
            for k2, a0, a1, b0, b1, _z in fs:                  # pass S2a: where a face stands on this one, no kerb
                if k2 == 'face' and abs(b0 - y1) < 1e-3 and a1 > x0 and a0 < x1:
                    q0, q1 = int(round((max(a0, x0) - x0) * ppm)), int(round((min(a1, x1) - x0) * ppm))
                    tile[:kr, q0:q1] = keep[:, q0:q1]
            jw = max(1, int(round(0.01 * ppm)))
            for side, x in (('left', x0), ('right', x1)):
                nb = neighbour_top(fs, x, side)
                if nb is None or nb < y1 - 0.02:                # the kerb's end shows: a joint
                    cols = slice(0, jw) if side == 'left' else slice(tile.shape[1] - jw, tile.shape[1])
                    tile[:kr, cols] *= JOINT_DARK
        out.append((np.clip(tile, 0, 1), f))
    return out, ppm


def top_at(fs, x, skip=None):
    """The highest top of the faces standing over x (the blocks' drawn tops), or None."""
    best = None
    for f in fs:
        if f is skip or f[0] != 'face' or not (f[1] - 1e-6 <= x <= f[2] + 1e-6):
            continue
        best = f[4] if best is None else max(best, f[4])
    return best


def lying(src_doc, src_dir, fs, ppm):
    """Pass S2a round 2: [(image, spec)] the tops, the west flanks and the lane's back.
    spec: dict(kind, facing, x, y, z, width, height, rect, plane) in the lab's card convention (cozykit.cards)."""
    import numpy as np
    from PIL import Image
    out = []
    t = src_doc.get('tops')
    if t:
        img = np.asarray(Image.open(os.path.join(src_dir, t['file'])).convert('RGB'), np.float32) / 255.0
        tx0, tx1, tz0, tz1 = [float(v) for v in t['rect']]
        for f in fs:
            kind, x0, x1, y0, y1, z = f
            if kind != 'face' or y1 > TOP_MAX or x1 <= tx0:
                continue
            a = max(x0, tx0)
            # what stands on this top (a face whose foot is this top) hides it: cut it out
            spans = [(a, min(x1, tx1))]
            for g in fs:
                if g is f or g[0] != 'face' or abs(g[3] - y1) > 1e-3:
                    continue
                nxt = []
                for p, q in spans:
                    if g[2] <= p or g[1] >= q:
                        nxt.append((p, q))
                        continue
                    if g[1] > p:
                        nxt.append((p, g[1]))
                    if g[2] < q:
                        nxt.append((g[2], q))
                spans = nxt
            for p, q in spans:
                if q - p < 0.05:
                    continue
                c0, c1 = int(round((p - tx0) * ppm)), int(round((q - tx0) * ppm))
                out.append((img[:, c0:c1].copy(), dict(kind='top', facing='up', x=0.5 * (p + q), y=y1 + TOP_LIFT, z=tz0,
                                                       width=q - p, height=tz1 - tz0, rect=[p, q, tz0, tz1], plane=y1 + TOP_LIFT)))
    fl = src_doc.get('flanks')
    pats = patches(src_doc, src_dir)
    if fl and pats:
        wall, (px0, px1, py0, py1), _b = pats[0]
        kerb = None
        if 'kerb_e' in src_doc:
            kerb = np.asarray(Image.open(os.path.join(src_dir, src_doc['kerb_e']['file'])).convert('RGB'), np.float32) / 255.0
            kx0 = float(src_doc['kerb_e']['rect'][0])
        depth = (t and float(t['rect'][3]) - float(t['rect'][2])) or 2.02
        z0 = (t and float(t['rect'][2])) or FACE_Z - HAIR
        pier = src_doc.get('pier', {}).get('x')
        for f in fs:
            kind, x0, x1, y0, y1, z = f
            if kind != 'face' or x0 < (t and float(t['rect'][0]) or 0.0) or y1 - y0 < 0.05:
                continue
            nb = top_at(fs, x0 - 0.01, skip=f)
            if nb is None or nb > y1 - 0.02:
                continue
            is_pier = pier and abs(x0 - pier[0]) < 1e-3
            src = fl['pier'] if is_pier else fl['rubble']
            top = min(y1, py1) if is_pier else y1 + TOP_LIFT
            c0 = int(round((src[0] - px0) * ppm))
            c1 = c0 + int(round(depth * ppm))
            r0, r1 = int(round((py1 - top) * ppm)), int(round((py1 - nb) * ppm))
            tile = wall[r0:r1, c0:c1].copy()
            if not is_pier and kerb is not None:
                lr = min(tile.shape[0], int(round(FLANK_LIP * ppm)))
                kc0 = int(round((x0 - depth - kx0) * ppm))
                if kc0 >= 0 and kc0 + tile.shape[1] <= kerb.shape[1]:
                    tile[:lr] = kerb[:lr, kc0:kc0 + tile.shape[1]]
            tile = tile * np.asarray(FLANK_SHADE, np.float32)
            w = tile.shape[1]
            tile[:, :] *= np.linspace(0.85, 1.0, w, dtype=np.float32)[None, :, None]   # darker toward the back
            out.append((np.clip(tile, 0, 1), dict(kind='flank', facing='west', x=x0 - HAIR, y=nb, z=z0, width=depth,
                                                  height=top - nb, rect=[z0, z0 + depth, nb, top], plane=x0 - HAIR)))
    b = src_doc.get('back')
    if b:
        im = Image.open(os.path.join(src_dir, b['file'])).convert('RGBA')
        img = np.asarray(im, np.float32) / 255.0
        bx0, bx1, by0, by1 = [float(v) for v in b['rect']]
        out.append((img, dict(kind='back', facing='front', x=0.5 * (bx0 + bx1), y=by0, z=float(b['z']), width=bx1 - bx0,
                              height=by1 - by0, rect=[bx0, bx1, by0, by1], plane=None)))
    return out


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
        cs = caps(sdoc)
        for c in cs:                                            # a cap stands proud of the face it crowns
            under = [f for f in fs if f[0] == 'face' and f[1] <= 0.5 * (c[1] + c[2]) <= f[2]]
            if not under:
                raise StripError('cap x %.2f..%.2f crowns no face' % (c[1], c[2]))
            fs.append(c[:5] + (under[0][5] - CAP_PROUD,))
        for b in sdoc.get('beyond', []):                       # pass S2a: the wall past the gate (a face with no block)
            fs.append(('face',) + tuple(float(v) for v in b['rect']) + (FACE_Z,))
        fs.sort(key=lambda f: (f[1], f[3]))
        tiles, ppm = cut(sdoc, os.path.dirname(src), fs)
        more = lying(sdoc, os.path.dirname(src), fs, ppm)
        os.makedirs(DEST, exist_ok=True)
        for fn in os.listdir(DEST):
            if fn.startswith(STREET + '_') and fn.endswith(('.jpg', '.png')):
                os.remove(os.path.join(DEST, fn))
        tl, lab = [], []
        for n, (img, (kind, x0, x1, y0, y1, z)) in enumerate(tiles):
            fn = '%s_%d.jpg' % (STREET, n)
            Image.fromarray((img * 255 + 0.5).astype(np.uint8)).save(os.path.join(DEST, fn), quality=92, subsampling=0)
            zc = round(z - HAIR, 4)
            tl.append(dict(file=fn, layer='strip', rect=[round(x0, 4), round(x1, 4), round(y0, 4), round(y1, 4)], z=zc, ppm=ppm,
                           px=[int(img.shape[1]), int(img.shape[0])],
                           how='%s: cut from %s at its own place%s' % (
                               {'face': 'the strip\'s block front', 'gap': 'the back of the cut in the lane, darker',
                                'cap': 'a stone of the gate pier proud of its face'}[kind],
                               os.path.relpath(src, paths.REPO), ', the kerb along its top' if kind == 'face' else '')))
            lab.append(dict(asset=cards.card_id(STREET, 'strip', n), x=round(0.5 * (x0 + x1), 4), y=round(y0, 4), z=zc,
                            width=round(x1 - x0, 4), height=round(y1 - y0, 4), nits=NITS))
        # pass S2a round 2: the tops, the flanks, the lane's back (after the faces: the faces keep their ids)
        for k, (img, sp) in enumerate(more):
            n = len(tiles) + k
            alpha = img.shape[2] == 4
            fn = '%s_%d.%s' % (STREET, n, 'png' if alpha else 'jpg')
            im = Image.fromarray((np.clip(img, 0, 1) * 255 + 0.5).astype(np.uint8), 'RGBA' if alpha else 'RGB')
            if alpha:
                im.save(os.path.join(DEST, fn))
            else:
                im.save(os.path.join(DEST, fn), quality=92, subsampling=0)
            r = [round(v, 4) for v in sp['rect']]
            tile = dict(file=fn, layer='strip', rect=r, z=round(sp['z'], 4), ppm=ppm, px=[int(img.shape[1]), int(img.shape[0])],
                        how={'top': 'a top of the lane (pass S2a round 2), lying: cut from the tops picture at its own place '
                                    '(rect x0, x1, z0, z1; the picture\'s top row the far edge)',
                             'flank': 'a west flank the camera sees (pass S2a round 2), side-on: cut from the built flank '
                                      'faces of the wall picture (rect z0, z1, y0, y1; its left column the far edge)',
                             'back': 'the lane\'s back (pass S2a round 2): the raised pavement\'s kerb face and the parapet, '
                                     'cut-out'}[sp['kind']])
            if sp['facing'] != 'front':
                tile['facing'] = sp['facing']
                tile['y' if sp['facing'] == 'up' else 'x'] = round(sp['plane'], 4)
            tl.append(tile)
            c = dict(asset=cards.card_id(STREET, 'strip', n), x=round(sp['x'], 4), y=round(sp['y'], 4), z=round(sp['z'], 4),
                     width=round(sp['width'], 4), height=round(sp['height'], 4), nits=NITS)
            if sp['facing'] != 'front':
                c['facing'] = sp['facing']
            lab.append(c)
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
        print('strip: %d faces (%d gap), %d lying or behind -> %d cards in %s' % (len(fs), sum(1 for f in fs if f[0] == 'gap'), len(more),
                                                                               len(lab), paths.rel_to_repo(DEST)))
        ids, errors = cards.build(os.path.join(DEST, 'backdrop.json'), STREET, out_root, catalog)
    except (StripError, cards.CardError, OSError, ValueError, KeyError, subprocess.CalledProcessError) as e:
        print('strip: %s' % e)
        return 1
    print('strip %s: %d cards, %d errors' % (STREET, len(ids), len(errors)))
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main())
