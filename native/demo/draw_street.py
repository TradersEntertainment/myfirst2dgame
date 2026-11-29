"""Pass K: what the engine camera should see with the street behind the strip (the PC helper's reference).

usage: /opt/sunturn/venv/bin/python native/demo/draw_street.py [x ...]      (default 35 54 62 70)
writes previews/feel_lab/street_behind_<x>.jpg (1920 x 1080).
       ... draw_street.py --dressed [x ...]   (pass S; default 35 42 54 62 70)
writes previews/feel_lab/strip_dressed_<x>.jpg (the view beside the engine's round-L still nearest to x) and
strip_dressed_<x>_full.jpg (the view alone, 1920 x 1080).
       ... draw_street.py --dressed --clean --out <dir> [--fig x,y,h,#rrggbb] [--sides] x [x ...]
writes <dir>/frame_<x>.png only (pass S stage 2a, the jury's frames): the view with no words on it; --fig puts
her stand-in (a 0.45 m wide box of height h, feet at x, y) in place of the body-tinted box; --sides also draws the
side faces of the strip's blocks the camera sees (the end wall's west face, the steps' flanks), darker.
Pass S2a round 2: cards may lie ("facing": "up" for the lane's tops, "west" for the flanks the camera sees; see
cozykit/cards.py); they are drawn in their planes, in a painter's order (the lane's back card, the tops lowest first,
the flanks, the faces); a post standing behind the lane's back card shows only above that card's outline.

Drawn from the lab's own data only: probe_feel.json ("backdrop" cards, "statics", "lab".camera, the HUD's
words), the strip's solid blocks (feel_tool dump-strip, for the height she stands at) and the picture tiles
the cards were made from (pipeline/backdrop/gurup/backdrop.json, the same ids as cozykit/cards.py). The
camera is the lab's at rest (TECH_SPEC 8: 21 m before the play plane, 2.6 m above her feet, aimed 1.9 m above
them, vertical FOV 24.7). Cards are drawn far to near with their picture's alpha as a cut-out at 0.5; the
strip's engine shapes flat in their tint, darkened x0.8 for the dusk light (a sketch of the colours, NOT a
lighting prediction: the engine lights them by the dusk sky and the lamps); the figure is a 0.45 x 1.7 m
box in the body's tint. The cards are shown at the picture's own values (nits tuned so the dusk exposure
shows them as authored; feel_lab__K_final.md).
"""
import io
import json
import math
import os
import struct
import subprocess
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
DATA = os.path.join(REPO, 'Sunturn', 'Content', 'Sunturn', 'Data')
BACKDROP = os.path.join(REPO, 'pipeline', 'backdrop', 'gurup', 'backdrop.json')
STRIP = os.path.join(REPO, 'pipeline', 'backdrop', 'serit', 'backdrop.json')     # pass S: the strip's stone cards
STILLS = os.path.join(REPO, 'docs', 'handoff', 'pc_runs', '2026-11-29', 'feel_lab_roundL')
# Pass S: the engine's stills of round L and the camera x each was taken at, found by matching each still's house
# row against these composites (x 28..86 in 0.5 m steps; best normalised correlation, see feel_lab__S_PROGRESS.md)
STILL_X = {'body_03_l1_run.jpg': 53.0, 'body_04_l2_apex.jpg': 54.5, 'body_07_l5_landing.jpg': 57.5,
           'body_08_b3_take_younger.jpg': 58.0, 'goal_end_plate.jpg': 66.5}
KIT_RENDERS = os.path.join(REPO, 'previews', 'feel_lab', 'kit', 'pieces')     # stage 1's renders of the pieces
KIT_MESHES = os.path.join(REPO, 'Sunturn', 'SourceAssets', 'meshes', 'kit')    # the kit's sidecars (their bounds)
NEAR = 1.5     # cards nearer than this (the strip's own faces) are drawn after the strip's shapes
OUT = os.path.join(REPO, 'previews', 'feel_lab')
W, H = 1920, 1080
DUSK = 0.8


def card_files():
    """asset id -> picture file, for the street's tiles (bkd_gurup_<layer>_<n>) and, pass S, the strip's own
    faces (bkd_serit_<n>, cozykit/strip.py): the ids cozykit/cards.py gives."""
    out = {}
    for street, path in (('gurup', BACKDROP), ('serit', STRIP)):
        if not os.path.exists(path):
            continue
        with open(path, encoding='utf-8') as f:
            doc = json.load(f)
        n = {}
        for t in doc['tiles']:
            k = n.get(t['layer'], 0)
            n[t['layer']] = k + 1
            aid = 'bkd_%s_%d' % (street, k) if t['layer'] == 'strip' else 'bkd_%s_%s_%d' % (street, t['layer'], k)
            out[aid] = os.path.join(os.path.dirname(path), t['file'])
    return out


class Cam:
    def __init__(self, x, feet_y, cam):
        self.p = np.array([x, feet_y + cam['height'], -cam['distance']])
        t = np.array([x, feet_y + cam['target_height'], 0.0])
        f = t - self.p
        self.f = f / np.linalg.norm(f)
        self.r = np.array([1.0, 0.0, 0.0])
        self.u = np.array([0.0, self.f[2], -self.f[1]])
        self.fpx = (H / 2.0) / math.tan(math.radians(cam['fov_v']) / 2.0)

    def project(self, q):
        d = np.asarray(q, dtype=float) - self.p
        zc = d @ self.f
        return (W / 2.0 + (d @ self.r) / zc * self.fpx, H / 2.0 - (d @ self.u) / zc * self.fpx), zc


def perspective_coeffs(dst, src):
    """PIL PERSPECTIVE coefficients mapping output pixels (dst quad) to input pixels (src quad)."""
    a = []
    b = []
    for (x, y), (u, v) in zip(dst, src):
        a.append([x, y, 1, 0, 0, 0, -u * x, -u * y])
        a.append([0, 0, 0, x, y, 1, -v * x, -v * y])
        b += [u, v]
    return np.linalg.solve(np.array(a, dtype=float), np.array(b, dtype=float)).tolist()


def card_corners(card):
    """The picture's TL, TR, BR, BL corners in scene metres (pass S2a round 2: cards that lie, cozykit.cards facing)."""
    f = card.get('facing', 'front')
    x, y, z, w, h = card['x'], card['y'], card['z'], card['width'], card['height']
    if f == 'up':          # flat: x middle, y its height, z its near edge; the picture's top row is the far edge
        return [(x - w / 2, y, z + h), (x + w / 2, y, z + h), (x + w / 2, y, z), (x - w / 2, y, z)]
    if f == 'west':        # side-on toward -x: x its plane, y its foot, z its near edge; the left column is the far edge
        return [(x, y + h, z + w), (x, y + h, z), (x, y, z), (x, y, z + w)]
    if f == 'east':
        return [(x, y + h, z), (x, y + h, z + w), (x, y, z + w), (x, y, z)]
    x0, x1 = x - w / 2.0, x + w / 2.0
    return [(x0, y + h, z), (x1, y + h, z), (x1, y, z), (x0, y, z)]


def draw_card(canvas, cam, card, path, depth=None):
    pic = Image.open(path).convert('RGBA')
    pw, ph = pic.size
    corners = card_corners(card)   # image TL, TR, BR, BL
    if card.get('facing', 'front') == 'west' and cam.p[0] >= card['x']:
        return                     # its back: single-sided, the camera does not see it
    if card.get('facing', 'front') == 'east' and cam.p[0] <= card['x']:
        return
    dst = [cam.project(c)[0] for c in corners]
    coeffs = perspective_coeffs(dst, [(0, 0), (pw, 0), (pw, ph), (0, ph)])
    layer = pic.transform((W, H), Image.PERSPECTIVE, coeffs, Image.BILINEAR)
    a = np.array(layer)
    a[..., 3] = np.where(a[..., 3] >= 128, 255, 0)   # the cut-out (alphaMode MASK, 0.5)
    canvas.alpha_composite(Image.fromarray(a))
    if depth is not None:
        depth.add_card(card, a[..., 3] > 0)


class Depth:
    """What the draft has drawn so far, as the engine's depth buffer sees it: per pixel, the distance along the camera's
    forward axis to the nearest drawn surface (inf: nothing). The ground's tiles are drawn with a depth test against it
    (ground fix, 2026-11-29: the painter's order hid that the strip's block cut through the wall tiles; the engine's
    depth test did not). The boxes are whole boxes (all six faces, as the engine's cube), the cards their cut-out planes."""

    def __init__(self, cam):
        self.cam = cam
        self.z = np.full((H, W), np.inf, np.float32)
        self._rays = None

    def rays(self):
        """(H, W, 3) ray directions through the pixels' centres, scaled so their forward component is 1."""
        if self._rays is None:
            c = self.cam
            xs = (np.arange(W) + 0.5 - W / 2.0) / c.fpx
            ys = (np.arange(H) + 0.5 - H / 2.0) / c.fpx
            self._rays = (c.f[None, None, :] + xs[None, :, None] * c.r[None, None, :] -
                          ys[:, None, None] * c.u[None, None, :])
        return self._rays

    def _window(self, corners):
        """The pixel rectangle the given scene points project into (clipped to the frame), or None."""
        xs, ys = [], []
        for q in corners:
            (sx, sy), zc = self.cam.project(q)
            if zc <= 0.1:
                return (0, W, 0, H)
            xs.append(sx)
            ys.append(sy)
        x0, x1 = max(0, int(math.floor(min(xs))) - 1), min(W, int(math.ceil(max(xs))) + 2)
        y0, y1 = max(0, int(math.floor(min(ys))) - 1), min(H, int(math.ceil(max(ys))) + 2)
        if x1 <= x0 or y1 <= y0:
            return None
        return (x0, x1, y0, y1)

    def add_box(self, pos, scale):
        cx, y0, cz = pos
        w, h, d = scale
        lo = np.array([cx - w / 2.0, y0, cz - d / 2.0])
        hi = np.array([cx + w / 2.0, y0 + h, cz + d / 2.0])
        win = self._window([(x, y, z) for x in (lo[0], hi[0]) for y in (lo[1], hi[1]) for z in (lo[2], hi[2])])
        if win is None:
            return
        x0, x1, y0p, y1p = win
        d3 = self.rays()[y0p:y1p, x0:x1]
        p = self.cam.p
        with np.errstate(divide='ignore', invalid='ignore'):
            t1 = (lo - p) / d3
            t2 = (hi - p) / d3
        tn = np.nanmax(np.minimum(t1, t2), axis=2)
        tf = np.nanmin(np.maximum(t1, t2), axis=2)
        hit = (tn <= tf) & (tf > 0.1)
        t = np.where(tn > 0.1, tn, tf)
        sub = self.z[y0p:y1p, x0:x1]
        np.minimum(sub, np.where(hit, t, np.inf).astype(np.float32), out=sub)

    def add_card(self, card, mask):
        f = card.get('facing', 'front')
        axis, at = {'front': (2, card['z']), 'up': (1, card['y'])}.get(f, (0, card['x']))
        d3 = self.rays()
        with np.errstate(divide='ignore', invalid='ignore'):
            t = (at - self.cam.p[axis]) / d3[..., axis]
        t = np.where(mask & (t > 0.1), t, np.inf).astype(np.float32)
        np.minimum(self.z, t, out=self.z)


def back_top(card, files, x):
    """The height of a cut-out front card's picture at x: its highest opaque row there (None: no picture)."""
    path = files.get(card['asset'])
    if not path or not os.path.exists(path):
        return None
    a = np.asarray(Image.open(path).convert('RGBA'))[..., 3]
    col = int((x - (card['x'] - card['width'] / 2.0)) / card['width'] * a.shape[1])
    col = min(max(col, 0), a.shape[1] - 1)
    rows = np.nonzero(a[:, col] >= 128)[0]
    if not len(rows):
        return None
    return card['y'] + card['height'] * (1.0 - rows[0] / float(a.shape[0]))


def hexrgb(h, k=1.0):
    h = h.lstrip('#')
    return tuple(int(min(255, int(h[i:i + 2], 16) * k)) for i in (0, 2, 4))


# Pass S: the lane's top skin (a 1 cm cube) in the composites with the dusk engine's own response, measured in round K2
# for #313D44 (it came out (27, 27.4, 27.7)): per channel, so the tops can be judged against the kerb card under them.
K2_RESPONSE = (27.0 / 49.0, 27.4 / 61.0, 27.7 / 68.0)


SIDE = 0.55    # pass S2a (--sides): a block's flank, turned from the sky, darker than its front


def draw_box(dr, cam, pos, scale, tint, k=DUSK, response=None, sides=False):
    cx, y0, cz = pos
    w, h, d = scale
    x0, x1, y1 = cx - w / 2, cx + w / 2, y0 + h
    z0, z1 = cz - d / 2, cz + d / 2
    col = hexrgb(tint, k)
    top = hexrgb(tint, k * 1.08)
    if response is not None:
        col = top = tuple(int(min(255, c * r)) for c, r in zip(hexrgb(tint), response))
    front = [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0)]
    lid = [(x0, y1, z0), (x1, y1, z0), (x1, y1, z1), (x0, y1, z1)]
    faces = [(lid, top)]
    if sides:
        flank = hexrgb(tint, k * SIDE)
        if cam.p[0] < x0:
            faces.append(([(x0, y0, z0), (x0, y0, z1), (x0, y1, z1), (x0, y1, z0)], flank))
        elif cam.p[0] > x1:
            faces.append(([(x1, y0, z0), (x1, y0, z1), (x1, y1, z1), (x1, y1, z0)], flank))
    faces.append((front, col))
    for face, c in faces:
        pts = []
        for q in face:
            (sx, sy), zc = cam.project(q)
            if zc <= 0.1:
                return
            pts.append((sx, sy))
        dr.polygon(pts, fill=c)


class Kit:
    """Stage 2 (the kit): probe_feel.json "kit" drawn with stage 1's renders of the pieces (previews/feel_lab/kit/pieces/,
    rendered from the game camera at 3x the frame's pixels, cropped to the piece's box plus 1 % of the frame): each render
    is laid into the box its sidecar's bounds project to from this camera, turned about the piece's origin by its swing.
    A piece with no render (a baked variant) is missing: draw() returns False and the caller draws its outline (the
    stand-in shapes, as the engine does with a missing mesh).
    The ground (repair round): its tiles have no render; they are drawn from their own GLB (Sunturn/SourceAssets/meshes/
    kit/<id>.glb), every triangle projected by this camera and filled with its base-colour picture's colour there, shaded
    by a fixed dusk light (drawn, not lit). As in the engine the ground is all or nothing: only when every wall and top
    tile has its GLB are the tiles drawn and the cards they cover (covers) hidden; otherwise the cards alone."""

    def __init__(self, probe):
        k = probe.get('kit') or {}
        self.pieces = k.get('pieces', [])
        self.covers = k.get('covers', [])
        # ground fix: the strip's blocks the ground stands in (drawn only while it is not complete) and its dark bed
        self.ground_stand_in = k.get('ground_stand_in', [])
        self.ground_bed = k.get('ground_bed', [])
        self.cache = {}
        self.meshes = {}
        ground = [p for p in self.pieces if p['role'] in GROUND_ROLES]
        self.ground_complete = bool(ground) and all(os.path.exists(os.path.join(KIT_MESHES, p['asset'] + '.glb')) for p in ground)

    def cards_shown(self, cards):
        """The cards the engine draws: less the covered ones when the ground is complete (cards_not_covered)."""
        if not self.ground_complete:
            return list(cards)
        return [c for c in cards if c['asset'] not in self.covers]

    def _mesh(self, asset):
        """(tris (n,3,3) scene metres about the origin, colour (n,3) 0..255, normals (n,3)) of a kit GLB, or None."""
        if asset not in self.meshes:
            path = os.path.join(KIT_MESHES, asset + '.glb')
            self.meshes[asset] = _read_kit_glb(path) if os.path.exists(path) else None
        return self.meshes[asset]

    def ground_statics(self):
        """The lab's shapes that go with the ground (probe_feel.json kit "ground_stand_in" / "ground_bed", as
        kit_frame_statics gives them): the strip's blocks under the ground when it is not complete, its dark bed when it
        is."""
        g = self.ground_stand_in if not self.ground_complete else self.ground_bed
        return [dict(s) for s in g]

    def draw_ground(self, canvas, cam, response=None, depth=None):
        """Every wall and top tile, with a depth test against what is drawn already (depth: a Depth; None: an empty
        one), as the engine draws them: each triangle is sampled densely in the scene (about 1.6 samples per pixel along
        its longest edge), every sample projected; per pixel the nearest sample wins, and is drawn only where it is nearer
        than depth's surface. Nothing unless the ground is complete. response: per channel, what the dusk engine makes of
        a surface's colour (default K2_RESPONSE, measured in round K2 on the lane's flat top); the fixed light only models
        its relief about that."""
        resp = np.asarray(K2_RESPONSE if response is None else response, dtype=float)
        if not self.ground_complete:
            return
        if depth is None:
            depth = Depth(cam)
        tris, cols = [], []
        half_w = (W / 2.0) / cam.fpx
        for p in self.pieces:
            if p['role'] not in GROUND_ROLES:
                continue
            m = self._mesh(p['asset'])
            if m is None:
                continue
            t, c, n = m
            o = np.asarray(p['pos'], dtype=float)
            # a tile wholly out of the camera's width is skipped
            dx = p['pos'][0] - cam.p[0]
            if abs(dx) - 6.0 > half_w * (p['pos'][2] - cam.p[2]) + 2.0:
                continue
            q = t + o
            cen = q.mean(1)
            facing = np.einsum('ij,ij->i', n, cam.p - cen) > 0.0          # single-sided, as the engine draws them
            light = np.clip(n @ DUSK_LIGHT, 0.0, 1.0)
            shade = (0.6 + 0.6 * light)[:, None] * resp[None, :]
            tris.append(q[facing])
            cols.append(np.clip(c[facing] * shade[facing], 0, 255))
        if not tris:
            return
        q = np.concatenate(tris)
        col = np.concatenate(cols).astype(np.uint8)
        d = q - cam.p
        zc = d @ cam.f
        ok = (zc > 0.1).all(1)
        q, col, zc, d = q[ok], col[ok], zc[ok], d[ok]
        sx = W / 2.0 + (d @ cam.r) / zc * cam.fpx
        sy = H / 2.0 - (d @ cam.u) / zc * cam.fpx
        vis = (sx.max(1) >= 0) & (sx.min(1) <= W) & (sy.max(1) >= 0) & (sy.min(1) <= H)
        q, col, sx, sy = q[vis], col[vis], sx[vis], sy[vis]
        # samples per edge: by the triangle's longest edge on the screen, in a few buckets
        edge = np.max(np.stack([np.hypot(sx[:, a] - sx[:, b], sy[:, a] - sy[:, b]) for a, b in ((0, 1), (1, 2), (2, 0))], 1), 1)
        need = np.ceil(edge * 1.6).astype(int) + 1
        buckets = np.array([2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 64, 96, 128, 192, 256])
        nb = buckets[np.minimum(np.searchsorted(buckets, need), len(buckets) - 1)]
        lins, zs, ids = [], [], []
        for n in np.unique(nb):
            sel = np.nonzero(nb == n)[0]
            bary = np.array([(i / n, j / n, 1.0 - (i + j) / n) for i in range(n + 1) for j in range(n + 1 - i)])
            for s0 in range(0, len(sel), max(1, 2000000 // len(bary))):
                part = sel[s0:s0 + max(1, 2000000 // len(bary))]
                pts = np.einsum('kb,tbc->tkc', bary, q[part]) - cam.p
                z = pts @ cam.f
                px = np.floor(W / 2.0 + (pts @ cam.r) / z * cam.fpx).astype(np.int64)
                py = np.floor(H / 2.0 - (pts @ cam.u) / z * cam.fpx).astype(np.int64)
                ok = (z > 0.1) & (px >= 0) & (px < W) & (py >= 0) & (py < H)
                lins.append((py * W + px)[ok])
                zs.append(z[ok].astype(np.float32))
                ids.append(np.broadcast_to(part[:, None], z.shape)[ok])
        if not lins:
            return
        lin, z, tid = np.concatenate(lins), np.concatenate(zs), np.concatenate(ids)
        order = np.lexsort((z, lin))
        lin, z, tid = lin[order], z[order], tid[order]
        first = np.r_[True, lin[1:] != lin[:-1]]
        lin, z, tid = lin[first], z[first], tid[first]
        win = z < depth.z.ravel()[lin] - 1e-4          # the depth test
        lin, z, tid = lin[win], z[win], tid[win]
        a = np.array(canvas)
        flat = a.reshape(-1, 4)
        flat[lin, :3] = col[tid]
        flat[lin, 3] = 255
        canvas.paste(Image.fromarray(a))
        dz = depth.z.ravel()
        dz[lin] = z

    def _load(self, asset):
        if asset not in self.cache:
            pic = os.path.join(KIT_RENDERS, asset + '.png')
            side = os.path.join(KIT_MESHES, asset + '.asset.json')
            if os.path.exists(pic) and os.path.exists(side):
                with open(side, encoding='utf-8') as f:
                    b = json.load(f)['bounds']
                self.cache[asset] = (Image.open(pic).convert('RGBA'), b['min'], b['max'])
            else:
                self.cache[asset] = None
        return self.cache[asset]

    def has(self, asset):
        return self._load(asset) is not None

    def draw(self, canvas, cam, asset, origin, roll_deg=0.0, k=1.0):
        got = self._load(asset)
        if got is None:
            return False
        pic, lo, hi = got
        xs, ys = [], []
        for cx in (lo[0], hi[0]):
            for cy in (lo[1], hi[1]):
                for cz in (lo[2], hi[2]):
                    (sx, sy), zc = cam.project((origin[0] + cx, origin[1] + cy, origin[2] + cz))
                    if zc <= 0.1:
                        return True
                    xs.append(sx)
                    ys.append(sy)
        x0, x1 = min(xs) - 0.01 * W, max(xs) + 0.01 * W
        y0, y1 = min(ys) - 0.01 * H, max(ys) + 0.01 * H
        w, h = int(round(x1 - x0)), int(round(y1 - y0))
        if w < 2 or h < 2 or x1 < -W or x0 > 2 * W:
            return True
        img = pic.resize((w, h), Image.LANCZOS)
        if k != 1.0:
            a = np.asarray(img).astype(np.float32)
            a[..., :3] *= k
            img = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))
        (px, py), _ = cam.project(origin)
        if abs(roll_deg) > 1e-3:
            # turned about the origin (a hanging part's pivot, a post's foot): counter-clockwise on the screen as in the scene
            pad = int(math.hypot(w, h)) + 4
            big = Image.new('RGBA', (2 * pad, 2 * pad), (0, 0, 0, 0))
            ox, oy = int(round(px - x0)), int(round(py - y0))
            big.alpha_composite(img, (pad - ox, pad - oy))
            big = big.rotate(roll_deg, resample=Image.BICUBIC, center=(pad, pad))
            _paste_clipped(canvas, big, int(round(px)) - pad, int(round(py)) - pad)
        else:
            _paste_clipped(canvas, img, int(round(x0)), int(round(y0)))
        return True


GROUND_ROLES = ('wall', 'top')
# the drafts' fixed light on the ground's tiles: from the lamps' side, above and before the play plane (drawn, not lit)
DUSK_LIGHT = np.array([-0.25, 0.75, -0.6]) / np.linalg.norm([-0.25, 0.75, -0.6])


def _read_kit_glb(path):
    """A kit GLB (cozykit/kit.py: triangles, POSITION / NORMAL / TEXCOORD_0, one base-colour picture per material) as
    (tris (n,3,3), colour (n,3), normal (n,3)) in scene metres about the piece's origin: scene = (gx, gy, -gz). Each
    triangle's colour is its picture's mean over the triangle's corners and centre."""
    with open(path, 'rb') as f:
        data = f.read()
    jl = struct.unpack('<I', data[12:16])[0]
    js = json.loads(data[20:20 + jl])
    bin0 = 20 + jl + 8
    comp = {5126: ('<f4', 4), 5125: ('<u4', 4), 5123: ('<u2', 2), 5121: ('<u1', 1)}
    width = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3}

    def acc(i):
        a = js['accessors'][i]
        bv = js['bufferViews'][a['bufferView']]
        dt, _ = comp[a['componentType']]
        n = a['count'] * width[a['type']]
        off = bin0 + bv.get('byteOffset', 0) + a.get('byteOffset', 0)
        return np.frombuffer(data, dtype=dt, count=n, offset=off).astype(np.float64).reshape(a['count'], -1)

    pics = {}

    def picture(mat):
        tex = (js['materials'][mat].get('pbrMetallicRoughness') or {}).get('baseColorTexture')
        if tex is None:
            return None
        src = js['textures'][tex['index']]['source']
        if src not in pics:
            bv = js['bufferViews'][js['images'][src]['bufferView']]
            raw = data[bin0 + bv.get('byteOffset', 0): bin0 + bv.get('byteOffset', 0) + bv['byteLength']]
            im = Image.open(io.BytesIO(raw)).convert('RGB')
            im.thumbnail((256, 256))
            pics[src] = np.asarray(im).astype(np.float64)
        return pics[src]

    T, C, N = [], [], []
    for p in js['meshes'][0]['primitives']:
        a = p['attributes']
        pos = acc(a['POSITION']) * np.array([1.0, 1.0, -1.0])
        nrm = acc(a['NORMAL']) * np.array([1.0, 1.0, -1.0])
        uv = acc(a['TEXCOORD_0'])
        idx = acc(p['indices']).astype(np.int64).reshape(-1, 3)
        tri = pos[idx]
        n = nrm[idx].sum(1)
        n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
        pic = picture(p.get('material', 0))
        if pic is None:
            col = np.full((len(idx), 3), 128.0)
        else:
            h, w = pic.shape[:2]
            tuv = uv[idx]
            samples = np.concatenate([tuv, tuv.mean(1, keepdims=True)], 1)          # corners and centre
            px = np.clip((samples[..., 0] % 1.0) * w, 0, w - 1).astype(int)
            py = np.clip((samples[..., 1] % 1.0) * h, 0, h - 1).astype(int)
            col = pic[py, px].mean(1)
        T.append(tri)
        C.append(col)
        N.append(n)
    return np.concatenate(T), np.concatenate(C), np.concatenate(N)


def _paste_clipped(canvas, img, x, y):
    """alpha_composite that accepts a position partly off the canvas."""
    cw, ch = canvas.size
    l, t = max(0, -x), max(0, -y)
    r, b = min(img.size[0], cw - x), min(img.size[1], ch - y)
    if r <= l or b <= t:
        return
    canvas.alpha_composite(img.crop((l, t, r, b)), (x + l, y + t))


ALL_ROLES = ('gallows', 'sign_post', 'door_lamp', 'post', 'bollard', 'lantern', 'bell', 'board')


def behind_back_card(p, backs):
    """A piece standing behind one of the lane's back cards (the door lamps at z 1.66 behind bkd_serit_37 at z 1.22):
    drawn before the near cards, so that card covers it below its top, as the engine's depth test does."""
    return any(p['pos'][2] > b['z'] and abs(p['pos'][0] - b['x']) < b['width'] / 2 for b in backs)


def draw_kit_statics(canvas, cam, kit, roles=ALL_ROLES, backs=None, behind=None):
    """Every piece of the given roles at rest (draw_street: the still frame); a missing render draws its stand-in.
    behind: None every piece, True only those behind a back card (backs), False only the others. The ground's tiles
    are drawn by Kit.draw_ground."""
    dr = ImageDraw.Draw(canvas)
    for p in sorted((p for p in kit.pieces if p['role'] in roles), key=lambda p: -p['pos'][2]):
        if behind is not None and behind_back_card(p, backs or []) != behind:
            continue
        if kit.draw(canvas, cam, p['asset'], p['pos']):
            draw_marks(canvas, cam, p)          # ground fix: its strike marks on its own surface, at rest
            continue
        for t in p.get('stand_in', []):
            draw_box(dr, cam, t['pos'], t['scale'], t.get('tint', '#808080'))


def strip_statics(probe, kit=None):
    """The lab's box and cylinder shapes the engine draws, far to near: probe_feel.json "statics" and, with the kit, the
    shapes that go with its ground (Kit.ground_statics: the blocks while the ground is incomplete, its bed when it is)."""
    out = [s for s in probe['statics'] if s['asset'] in ('shape_cube', 'shape_cylinder')]
    if kit is not None:
        out += [s for s in kit.ground_statics() if s['asset'] in ('shape_cube', 'shape_cylinder')]
    out.sort(key=lambda s: -(s['pos'][2] + s['scale'][2] / 2))
    return out


MARK_M = 0.05          # st_feel_lab.h lab_kit_mark_m
MARK_TINT = '#9A7840'  # st_feel_lab.h lab_polish_tint


def draw_mark(canvas, cam, centre, k=DUSK):
    """One strike mark (a flat disc of worn brass, MARK_M across, facing the camera; no outline), drawn flat in its
    colour (the engine lights it: it glints only in a flame's light)."""
    (sx, sy), zc = cam.project(centre)
    if zc <= 0.1:
        return
    (ex, _), _ = cam.project((centre[0] + MARK_M / 2.0, centre[1], centre[2]))
    r = max(0.5, abs(ex - sx))
    ImageDraw.Draw(canvas).ellipse([sx - r, sy - r, sx + r, sy + r], fill=hexrgb(MARK_TINT, k))


def draw_marks(canvas, cam, piece, origin=None, roll_deg=0.0, k=DUSK):
    """A piece's strike marks (probe_feel.json kit "marks": the middle in its origin's frame), turned with it."""
    o = piece['pos'] if origin is None else origin
    c, s_ = math.cos(math.radians(roll_deg)), math.sin(math.radians(roll_deg))
    for m in piece.get('marks', []):
        x, y, z = m['at']
        draw_mark(canvas, cam, (o[0] + x * c - y * s_, o[1] + x * s_ + y * c, o[2] + z), k)


def feet_y(blocks, x):
    best = None
    for b in blocks:
        if b['solid'] and b['x0'] <= x <= b['x1'] and b['y1'] < 3.0 and b['look'] != 'void':
            best = b['y1'] if best is None else max(best, b['y1'])
    return -0.46 if best is None else best


def render(x, probe, strip, files, cards, fonts, dressed=False, clean=False, fig=None, sides=False):
    """The engine camera's view at x (PIL RGBA, W x H) and the feet height used."""
    font_t, font_u = fonts
    cam_p = probe['lab']['camera']
    texts = probe['texts']
    fy = feet_y(strip['blocks'], x)
    cam = Cam(x, fy, cam_p)
    canvas = Image.new('RGBA', (W, H), (20, 22, 30, 255))
    kit = Kit(probe) if dressed and probe.get('kit') else None
    if kit is not None:
        cards = kit.cards_shown(cards)       # the engine hides the ground's cards when every tile is there
    far = [c for c in cards if c['z'] >= NEAR]
    near = [c for c in cards if c['z'] < NEAR]
    for c in far:
        if c['asset'] in files and os.path.exists(files[c['asset']]):
            draw_card(canvas, cam, c, files[c['asset']])
    dr = ImageDraw.Draw(canvas)
    statics = strip_statics(probe, kit)
    depth = Depth(cam) if kit is not None else None
    for s in statics:
        skin = dressed and abs(s['scale'][1] - 0.01) < 1e-6
        draw_box(dr, cam, s['pos'], s['scale'], s.get('tint', '#808080'), response=K2_RESPONSE if skin else None,
                 sides=sides and s['scale'][0] >= 0.5 and not skin)
        if depth is not None:
            depth.add_box(s['pos'], s['scale'])
    # pass S: the strip's faces stand a hair in front of the blocks: drawn over their flat fronts. Pass S2a round 2,
    # painter's order for what a sketch has no depth test for: the lane's back (upright, behind the lane), the tops
    # (lowest first), the flanks, then the faces
    def rank(c):
        f = c.get('facing', 'front')
        if f == 'front' and c['z'] > 0.5:
            return (0, -c['z'], c['x'])
        if f == 'up':
            return (1, c['y'], c['x'])
        if f in ('west', 'east'):
            return (2, 0.0, c['x'])
        return (3, -c['z'], c['x'])
    backs = [c for c in near if c.get('facing', 'front') == 'front' and c['z'] > 0.5]
    if kit is not None:
        # repair round: the pieces behind the lane's back card first, so that card covers them below its top
        draw_kit_statics(canvas, cam, kit, backs=backs, behind=True)
    for c in sorted(near, key=rank):
        if c['asset'] in files and os.path.exists(files[c['asset']]):
            draw_card(canvas, cam, c, files[c['asset']], depth)
    dr = ImageDraw.Draw(canvas)
    # the posts, bollards and their brass stand on the lane behind the faces' plane, never under a face card:
    # drawn again so a card's flat quad (a sketch has no depth test) never covers them; round 2: a post standing
    # behind the lane's back card shows only above that card's top (its picture's own outline is not looked up:
    # the card's rect top at the post, or the pavement's top 0.14 where the card is cut out lower)
    if kit is not None:
        # stage 2: the ground's tiles from their GLBs (when complete), then the pieces (stage 1's renders) where the lab's
        # shapes were; a missing render: the stand-in shapes
        kit.draw_ground(canvas, cam, depth=depth)
        draw_kit_statics(canvas, cam, kit, backs=backs, behind=False)
        dr = ImageDraw.Draw(canvas)
    for s in statics:
        if s['scale'][0] < 0.5 and s['pos'][1] > -1.0 and abs(s['scale'][1] - 0.01) > 1e-6:
            pos, sca = list(s['pos']), list(s['scale'])
            for b in backs:
                if s['pos'][2] > b['z'] and abs(s['pos'][0] - b['x']) < b['width'] / 2:
                    foot = back_top(b, files, s['pos'][0])
                    if foot is not None and foot > pos[1]:
                        sca[1] = max(0.0, pos[1] + sca[1] - foot)
                        pos[1] = foot
            if sca[1] > 0:
                draw_box(dr, cam, pos, sca, s.get('tint', '#808080'))
    # the figure: a 0.45 x 1.7 m box in the body's tint, on the play plane (or the stand-in --fig asks for)
    if fig is None:
        draw_box(dr, cam, (x, fy, 0.0), (0.45, 1.7, 0.3), probe['looks']['body'], k=0.9)
    else:
        draw_box(dr, cam, (fig[0], fig[1], 0.0), (0.45, fig[2], 0.3), fig[3], k=1.0)
    if clean:
        return canvas, fy
    # the HUD's first lines as the shell draws them at dusk (cream on the picture)
    dr.text((48, 30), texts['title'], font=font_t, fill=(244, 233, 208))
    dr.text((48, 72), texts['not_game'] + '   ' + texts['title_en'] + ' · ' + texts['not_game_en'], font=font_u,
            fill=(244, 233, 208))
    return canvas, fy


def main(argv):
    dressed = '--dressed' in argv
    clean = '--clean' in argv
    sides = '--sides' in argv
    argv = [a for a in argv if a not in ('--dressed', '--clean', '--sides')]
    out_dir, fig = None, None
    for opt in ('--out', '--fig'):
        if opt in argv:
            i = argv.index(opt)
            v = argv[i + 1]
            del argv[i:i + 2]
            if opt == '--out':
                out_dir = v
            else:
                a, b, c, d = v.split(',')
                fig = (float(a), float(b), float(c), d)
    xs = [float(a) for a in argv] or ([35.0, 42.0, 54.0, 62.0, 70.0] if dressed else [35.0, 54.0, 62.0, 70.0])
    with open(os.path.join(DATA, 'probe_feel.json'), encoding='utf-8') as f:
        probe = json.load(f)
    tool = os.path.join(HERE, 'build', 'gcc20', 'feel_tool')
    strip = json.loads(subprocess.check_output([tool, 'dump-strip']))
    files = card_files()
    cards = sorted(probe.get('backdrop', []), key=lambda c: (-c['z'], c['x']))
    try:
        fonts = (ImageFont.truetype(os.path.join(DATA, 'fonts', 'title.ttf'), 30),
                 ImageFont.truetype(os.path.join(DATA, 'fonts', 'ui.ttf'), 15))
    except OSError:
        fonts = (ImageFont.load_default(), ImageFont.load_default())
    font_u = fonts[1]
    os.makedirs(OUT, exist_ok=True)
    for x in xs:
        canvas, fy = render(x, probe, strip, files, cards, fonts, dressed, clean, fig, sides)
        if clean:
            os.makedirs(out_dir or OUT, exist_ok=True)
            out = os.path.join(out_dir or OUT, 'frame_%g.png' % x)
            canvas.convert('RGB').save(out)
            print('wrote %s' % out)
            continue
        dr = ImageDraw.Draw(canvas)
        dr.text((W - 360, H - 30), 'reference x = %g m (feet y %.2f) - draw_street.py' % (x, fy), font=font_u, fill=(200, 200, 200))
        if not dressed:
            out = os.path.join(OUT, 'street_behind_%d.jpg' % int(round(x)))
            canvas.convert('RGB').save(out, 'JPEG', quality=90)
            print('wrote %s' % os.path.relpath(out, REPO))
            continue
        # pass S: beside the engine's still of round L nearest to x (the strip as boxes, before this pass)
        name = min(STILL_X, key=lambda k: abs(STILL_X[k] - x)) if STILL_X else None
        pair = Image.new('RGB', (W, H // 2 + 40), (16, 16, 18))
        pair.paste(canvas.convert('RGB').resize((W // 2, H // 2), Image.LANCZOS), (0, 40))
        pd = ImageDraw.Draw(pair)
        pd.text((12, 10), 'pass S (drawn, not lit): x %g, the strip wears the wall' % x, font=font_u, fill=(230, 222, 200))
        if name:
            still = Image.open(os.path.join(STILLS, name)).convert('RGB').resize((W // 2, H // 2), Image.LANCZOS)
            pair.paste(still, (W // 2, 40))
            pd.text((W // 2 + 12, 10), 'engine, round L: %s (camera x ~%g)' % (name, STILL_X[name]), font=font_u, fill=(230, 222, 200))
        out = os.path.join(OUT, 'strip_dressed_%d.jpg' % int(round(x)))
        pair.save(out, 'JPEG', quality=90)
        full = os.path.join(OUT, 'strip_dressed_%d_full.jpg' % int(round(x)))
        canvas.convert('RGB').save(full, 'JPEG', quality=90)
        print('wrote %s (+ _full)' % os.path.relpath(out, REPO))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
