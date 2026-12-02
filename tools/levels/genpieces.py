"""The generated pieces in place of the stand-ins (the rework's generation plan, docs/design/env/
rework_generation_plan.json "coverage"; round A: docs/handoff/briefs/rework_gen_roundA_pc.md).

A chapter description's "pieces" names, for the stand-ins it covers, the generated piece that replaces each and how it
is fitted into the stand-in's box (the bare table's words: `build.py <n> --bare`, the plan's coverage). The builder
places a piece only when it is PRESENT: its cozykit sidecar is in Sunturn/SourceAssets/meshes/<set>/<asset>.asset.json
beside its .glb and is not a code-built stand-in ("standin": true). While a piece is missing, its stand-in box stays as
before, so the chapter file is byte for byte what it was until the pieces arrive (build.py --check, the lab's suite and
every record are unchanged by this module until then). Once the PC has ingested a round's pieces (their sidecars in the
repository), `build.py <n>` writes them in, `--check` holds again, and `--bare` lists only what is still missing.

Presentation only: a piece is a static (asset, pos, scale, and pitch for a piece stood on its edge); collision, strike
points, foes and reach are the modules' and never change. Sizes come from the piece's own sidecar (its bounds in scene
space S: x across, y up, z depth; its origin at (0, 0, 0)), so a piece is fitted as it was generated.

A rule ("pieces": {"rules": [...]}), matched in order to a stand-in by its "needs" words (and, when given, one of the
"what" words it must contain):
  asset       the generated piece (a slice the ingest cut from one is a piece of its own: pk_ege_tower_bay_band)
  fit         "span"  copies across the box, as few as keep their uniform scale within "scale" [min, max] (default
                      [0.7, 1.25]); none fits: "else" (another rule: a crop of the piece), else the stand-in stays
              "tile"  columns across the box, n = round(width / (scale x the piece's width)) (at least one), uniformly
                      scaled to fill it exactly ("columns": "ceil": the given scale kept, the row centred, overhanging);
                      "rows": "ceil" stacks copies up from the bottom (uniform), "exact" stacks round(...) of them and
                      stretches them to the box's height (refused past "max_stretch", default 1.35); "layers": "ceil"
                      repeats them in depth to fill the box's depth (a floor seen from above)
              "fill"  one copy filling the box across and up (its depth scaled with its width): a pier over a gate, a
                      bench she stands on (its top on the collision's floor); refused past "max_stretch"
              "row"   copies of a fixed "scale" (or the box's height: "scale": "height") standing in a row with "gap"
                      metres between them, centred (a row of tall clock cases)
              "disc"  one copy whose height is the disc's diameter, centred on it (a clock movement on the wall)
              "edge"  one copy stood on its edge facing the camera ("pitch": -90: a gear's teeth along the floor),
                      scaled to the box's width
  y           "bottom" (default) | "top" | {"bottom": y} | {"top": y} (absolute metres); "dy" moves it (metres)
  z           "front" (default: the piece's front on the box's front) | "back" | "middle" | {"front": z} | {"middle": z}
  mirror      true: every other copy mirrored across x (against repetition); "all": every copy (the hall's east pier)
  keep_standin  the stand-in stays too (the water: a surface, not an object, until the shell draws one)
"""
import json
import math
import os

from geom import r4

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
MESHES = os.path.join(REPO, 'Sunturn', 'SourceAssets', 'meshes')
SIDECAR_FORMAT = 'cozykit-sidecar/1'


class GenPieces:
    """The description's rules and the generated pieces present on disk."""

    def __init__(self, desc, meshes=None):
        sec = desc.get('pieces') or {}
        self.rules = list(sec.get('rules', []))
        self.meshes = meshes or os.environ.get('SUNTURN_LEVELS_MESHES') or MESHES
        self._bounds = {}
        for r in self.rules:
            if 'needs' not in r or 'asset' not in r:
                raise ValueError('a pieces rule names its "needs" and its "asset": %r' % (r,))
            if r.get('fit', 'span') not in ('span', 'tile', 'fill', 'row', 'disc', 'edge'):
                raise ValueError('pieces rule for %s: fit %r unknown' % (r['asset'], r.get('fit')))

    # ---- what is on disk ----
    def bounds(self, asset):
        """(lo, hi) of a present generated piece in scene space S, or None (missing, or a code-built stand-in)."""
        if asset in self._bounds:
            return self._bounds[asset]
        found = None
        if os.path.isdir(self.meshes):
            for s in sorted(os.listdir(self.meshes)):
                path = os.path.join(self.meshes, s, asset + '.asset.json')
                if not os.path.isfile(path) or not os.path.isfile(os.path.join(self.meshes, s, asset + '.glb')):
                    continue
                with open(path, encoding='utf-8') as f:
                    sc = json.load(f)
                if sc.get('format') != SIDECAR_FORMAT or sc.get('standin'):
                    continue
                b = sc['bounds']
                found = ([float(v) for v in b['min']], [float(v) for v in b['max']])
                break
        self._bounds[asset] = found
        return found

    def rule_for(self, needs, what):
        for r in self.rules:
            if r['needs'] != needs:
                continue
            words = r.get('what')
            if words and not any(w in what for w in words):
                continue
            return r
        return None

    # ---- placing ----
    def place(self, pc, box, needs, what, disc=None):
        """Statics for the stand-in `box` (x0, x1, y0, y1, z0, z1) of `needs` when its rule's piece is present:
        [(asset, pos, scale, pitch)], or None (no rule, the piece missing, or no fit within the rule's limits)."""
        r = self.rule_for(needs, what)
        while r is not None:
            b = self.bounds(r['asset'])
            out = fit(r, b, box, disc) if b is not None else None
            if out:
                return r, out
            r = r.get('else')
            if r is not None:
                r = dict(r, needs=needs)
        return None


def named_assets(desc):
    """Every asset a description's "pieces" may place (its rules' and their "else" alternatives'): the only new statics a
    chapter file may name besides its own scenery and the engine's shapes."""
    out = set()
    for r in (desc.get('pieces') or {}).get('rules', []):
        while r:
            out.add(r['asset'])
            r = r.get('else')
    return out


def _scaled(lo, hi, sx, sy, sz):
    """The bounds of a copy scaled by (sx, sy, sz) about its origin (a negative sx mirrors it)."""
    xs = sorted((lo[0] * sx, hi[0] * sx))
    return (xs[0], lo[1] * sy, lo[2] * sz), (xs[1], hi[1] * sy, hi[2] * sz)


def _pitched(lo, hi, pitch):
    """The bounds after the shell's pitch about x (+Y toward +Z; -90: the top turned to the camera)."""
    if pitch == 0:
        return lo, hi
    if pitch == -90:
        return (lo[0], lo[2], -hi[1]), (hi[0], hi[2], -lo[1])
    if pitch == 90:
        return (lo[0], -hi[2], lo[1]), (hi[0], -lo[2], hi[1])
    raise ValueError('pitch %r: 0, -90 or 90' % (pitch,))


def _anchor_y(r, box, slo, shi):
    """pos.y so that the copy's scaled bounds (slo, shi) sit as the rule says in the box."""
    y = r.get('y', 'bottom')
    dy = float(r.get('dy', 0.0))
    if isinstance(y, dict):
        if 'top' in y:
            return float(y['top']) - shi[1] + dy
        return float(y['bottom']) - slo[1] + dy
    if y == 'top':
        return box[3] - shi[1] + dy
    return box[2] - slo[1] + dy


def _anchor_z(r, box, slo, shi):
    z = r.get('z', 'front')
    if isinstance(z, dict):
        if 'middle' in z:
            return float(z['middle']) - 0.5 * (slo[2] + shi[2])
        return float(z['front']) - slo[2]
    if z == 'back':
        return box[5] - shi[2]
    if z == 'middle':
        return 0.5 * (box[4] + box[5]) - 0.5 * (slo[2] + shi[2])
    return box[4] - slo[2]


def fit(r, b, box, disc=None):
    """The copies of one rule's piece (bounds b) in the box: [(asset, (x, y, z), (sx, sy, sz), pitch)] or None."""
    lo, hi = b
    pitch = int(r.get('pitch', -90 if r.get('fit') == 'edge' else 0))
    lo, hi = _pitched(lo, hi, pitch)
    w, h, d = hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2]
    if w <= 1e-6 or h <= 1e-6 or d <= 1e-6:
        return None
    x0, x1, y0, y1, z0, z1 = box
    L, H, D = x1 - x0, y1 - y0, z1 - z0
    kind = r.get('fit', 'span')
    cols = []          # (centre x, sx, sy, sz)
    rows = [0.0]       # offsets in y from the first row (scaled heights)
    layers = [0.0]     # offsets in z
    if kind == 'span':
        smin, smax = r.get('scale', [0.7, 1.25])
        n = max(1, int(math.ceil(L / (smax * w) - 1e-9)))
        s = L / (n * w)
        if s < smin - 1e-9:
            return None
        cols = [(x0 + (i + 0.5) * L / n, s, s, s) for i in range(n)]
    elif kind == 'tile':
        s0 = float(r.get('scale', 1.0))
        if r.get('columns', 'round') == 'ceil':
            n = max(1, int(math.ceil(L / (s0 * w) - 1e-9)))
            s = s0
            left = 0.5 * (x0 + x1) - 0.5 * n * s * w
            cols = [(left + (i + 0.5) * s * w, s, s, s) for i in range(n)]
        else:
            n = max(1, int(round(L / (s0 * w))))
            s = L / (n * w)
            cols = [(x0 + (i + 0.5) * L / n, s, s, s) for i in range(n)]
        mode = r.get('rows')
        if mode == 'ceil':
            m = max(1, int(math.ceil(H / (s * h) - 1e-9)))
            rows = [j * s * h for j in range(m)]
        elif mode == 'exact':
            m = max(1, int(round(H / (s * h))))
            sy = H / (m * h)
            if max(sy / s, s / sy) > float(r.get('max_stretch', 1.35)):
                return None
            cols = [(cx, sx, sy, sz) for cx, sx, _sy, sz in cols]
            rows = [j * sy * h for j in range(m)]
        if r.get('layers') == 'ceil':
            k = max(1, int(math.ceil(D / (s * d) - 1e-9)))
            layers = [j * s * d for j in range(k)]
    elif kind == 'fill':
        sx = L / w
        sy = H / h
        if max(sx / sy, sy / sx) > float(r.get('max_stretch', 1.35)):
            return None
        cols = [(0.5 * (x0 + x1), sx, sy, sx)]
    elif kind == 'row':
        sc = r.get('scale', 1.0)
        s = H / h if sc == 'height' else float(sc)
        gap = float(r.get('gap', 0.5))
        n = max(1, int(math.floor((L + gap) / (s * w + gap) + 1e-9)))
        span = n * s * w + (n - 1) * gap
        left = 0.5 * (x0 + x1) - 0.5 * span
        cols = [(left + i * (s * w + gap) + 0.5 * s * w, s, s, s) for i in range(n)]
    elif kind == 'disc':
        if disc is None:
            return None
        gx, gy, gr, gz = disc
        s = 2.0 * gr / h
        return [(r['asset'], (gx - s * 0.5 * (lo[0] + hi[0]), gy - s * 0.5 * (lo[1] + hi[1]),
                              gz - s * 0.5 * (lo[2] + hi[2])), (s, s, s), pitch)]
    elif kind == 'edge':
        s = L / w
        cols = [(0.5 * (x0 + x1), s, s, s)]
    out = []
    for i, (cx, sx, sy, sz) in enumerate(cols):
        mx = -1.0 if r.get('mirror') == 'all' or (r.get('mirror') and i % 2 == 1) else 1.0
        slo, shi = _scaled(lo, hi, mx * sx, sy, sz)
        x = cx - 0.5 * (slo[0] + shi[0])
        y = _anchor_y(r, box, slo, shi)
        z = _anchor_z(r, box, slo, shi)
        for oy in rows:
            for oz in layers:
                out.append((r['asset'], (x, y + oy, z + oz), (mx * sx, sy, sz), pitch))
    return out


def place_statics(pc, placed):
    """Write a placement's copies as statics of the Piece (no tint: a generated piece wears its own pictures)."""
    rule, copies = placed
    for asset, (x, y, z), (sx, sy, sz), pitch in copies:
        pc.static(asset, x, y, z, scale=(sx, sy, sz), pitch=pitch or None)
    return rule, len(copies)


def describe(rows):
    """The table of the stand-ins a generated piece took the place of (build.py --pieces), markdown."""
    by = {}
    for p in rows:
        k = (p['needs'], p['asset'])
        e = by.setdefault(k, {'spans': [], 'copies': 0, 'fit': p['fit']})
        e['spans'].append((p['x0'], p['x1']))
        e['copies'] += p['copies']
    lines = ['| needs (now a generated piece) | piece | fit | copies | x ranges |', '|---|---|---|---:|---|']
    for (needs, asset), e in sorted(by.items(), key=lambda kv: min(a for a, _ in kv[1]['spans'])):
        spans = ', '.join('%s - %s' % (r4(a), r4(b)) for a, b in sorted(e['spans']))
        lines.append('| %s | %s | %s | %d | %s |' % (needs, asset, e['fit'], e['copies'], spans))
    return '\n'.join(lines)
