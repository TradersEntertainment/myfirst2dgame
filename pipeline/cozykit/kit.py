"""The play line's KIT: stage 1's generated pieces (pipeline/playkit/out/) as assets of the project.

usage (from pipeline/, with the venv's python: needs numpy and pillow):
  python -m cozykit.kit [--manifest playkit/out/manifest.json] [--out <root>] [--no-catalog]
    --out R        write meshes / previews / lab_kit.json under R instead of the repository (tests)
    --no-catalog   do not merge the pk_* entries into Content/Sunturn/Data/assets.json

The same road as the backdrop cards (cozykit/cards.py): one GLB and one sidecar per asset in
Sunturn/SourceAssets/meshes/kit/ (set folder "kit", ids pk_* as stage 1 named them), profile "kit" (LIT: the
piece's own base colour, normal and metallic-roughness maps, imported with the glTF importer's own material),
a preview JPG under previews/assets/kit/ and the assets.json entries. Then the lab's data: lab_kit.json beside
the manifest (feel_tool probe-json --kit reads it, as it reads the strip's lab_cards.json).

What it does to stage 1's files (pure Python: no Blender; byte-stable for the same input):
  - names: node and mesh are the asset id; every material slot is named in the slot vocabulary by the piece it
    came from (opaque_iron: the lamp post; opaque_bracket: the bell bracket's arm; opaque_bronze: the bell;
    opaque_sign: the shop sign; opaque_lantern: the wall lantern; opaque_stone: the bollard, the step street and
    the garden wall);
  - only the assets the lab places (manifest "placements" and "ground") are written;
  - the GROUND's mirrored and turned tiles are BAKED as assets of their own (no negative scale reaches the
    engine): scale (-1, 1) -> <id>_mx (mirrored across x), (1, -1) -> <id>_my (flipped), (-1, -1) -> <id>_mxy
    (turned 180 degrees about the face normal: no mirror). Positions and normals are reflected; a mirror (an
    odd number of reflected axes) reverses every triangle's winding so the front stays the front. Unreal builds
    the tangents from the mirrored geometry at import (the files carry none);
  - the ground stays between the manifest's limits (x 52.4 .. 93.0, stage 1's coverage): a tile that runs more
    than 0.10 m past a limit is cut there (triangles whose centre lies past it are dropped) and baked as an asset
    of its own, <variant id>_<w|e>[n]<cm from its origin to the cut; n: on its -x side>; past the limits the east end and the void stay
    as stage 2a left them (the strip's own cards);
  - the cards the kit's ground covers (pipeline/backdrop/serit/lab_cards.json: a front face or a top lying wholly
    inside the limits) are named in lab_kit.json "covers": the lab hides them only when every ground tile is there.
Ground fix (2026-11-29, after PC round Kit: the strip's block, drawn in front of the wall, hid 82 % of its rubble):
  - the TOP tiles stand so that their walking surface (the highest point in each 2 cm cell seen from above) is at the
    rule's lane top on average: each tile's y is the lane top less its own mean surface (the cells within 5 cm of its
    median: the stair's nose turning down is not walked on). Before: +0.3 .. +3.1 cm by tile, +1.8 cm on average;
    and the crowns of single stones that stood more than CROWN_M above the tile's mean surface are BAKED down to it
    (her feet stand on the rule's surface; the stone keeps its own relief of a centimetre or two);
  - the WALL tiles stand WALL_LIFT higher than stage 1 put them, so that their top reaches up behind the slabs' nose
    (stage 1 left the wall's top under the nose in only two columns of three: a thin dark gap), and are laid along x by
    their solid width (lay_walls: stage 1's 9.687 m pitch left their ragged ends 0.2 to 0.4 m apart); the first one is
    cut straight at the ground's west limit, the void's lip, through the garden wall's own pier, which is its west end;
    the last one stands with its pier's solid face on the east limit, keeping that pier's own end stones (up to 0.17 m
    past it), and is cut on its west side behind the pier of the one before;
  - lab_kit.json "bed": where the lab's dark bed stands when the ground is complete, in place of the strip's block
    it covers (that block's front face at z -0.80 cut through the wall's rubble): its front behind the wall tiles'
    deepest point, its top under the top tiles' lowest walked point (feel_tool probe-json builds it from the block).
"""
import hashlib
import io
import json
import os
import sys

import numpy as np

from . import KIT_VERSION
from . import glb as glbmod
from . import paths, sidecar
from . import profile as profmod

SET = 'kit'
ID_PREFIX = 'pk'
PROFILE = 'kit'
CATEGORY = 'kit'
GROUND_X = (52.4, 93.0)          # stage 1's coverage (playkit/ground.py layout(52.4, 93.0, ...))
# kinds the lab moves although the manifest's 'moving' is false (they ring / jolt when struck; the sidecar's tag)
LAB_MOVING_KINDS = ('lamp_post', 'lamp_post_plain', 'bollard')
CUT_SLACK = 0.10                 # a tile may overhang a limit by this much uncut
LANE_Y = -0.46                   # the rule's lane top (the strip's block top; stage 1's table "lane_y")
CROWN_M = 0.025                  # ground fix: a top tile's stone crowns are baked down to this above its mean surface
WALL_LIFT = 0.04                 # ground fix: the wall tiles stand this much higher than stage 1's layout
WALL_OVERLAP = 0.06              # ground fix: neighbouring wall tiles' solid ends overlap this much (lay_walls)
WALL_END_SLACK = 0.25           # ground fix: the last wall tile's pier keeps its own end stones this far past the east limit
WALL_SOLID = 0.85                # ground fix: a column of a wall tile is solid when this much of its height is stone
BED_GAP = 0.02                   # ground fix: the bed's front this far behind the wall tiles' deepest point
SURFACE_CELL = 0.02              # the cell of the walking surface (m)
# ground fix, item 5: the strike marks (metal worn bright where a pole has struck it for years) on the pieces' own surface
TABLE = os.path.join(paths.PIPELINE_DIR, 'playkit', 'out', 'play_line_table.json')   # stage 1's rule points per thing
MARK_POINTS = {'post': ('bar', 'crown', 'bracket'), 'lantern': ('port',), 'bollard': ('cap',), 'bell': ('bell',),
               'board': ('board',)}
LAB_POINT = {'cap': 'top', 'board': 'sign'}     # the table's name -> the lab's strike point name
MARK_RADII = (0.04, 0.07, 0.10)  # how far from the rule's point (in x / y) the piece's surface is looked for, nearest first
MARK_PROUD = 0.003               # the mark's middle this far in front of the surface (it is 4 mm thick)
DEFAULT_MANIFEST = os.path.join(paths.PIPELINE_DIR, 'playkit', 'out', 'manifest.json')
LAB_CARDS = os.path.join(paths.PIPELINE_DIR, 'backdrop', 'serit', 'lab_cards.json')
PIECE_RENDERS = os.path.join(paths.REPO, 'previews', 'feel_lab', 'kit', 'pieces')
ROUND1 = os.path.join(paths.PIPELINE_DIR, '_explore', 'street_kit', 'round1')

# the slot of a material by the round-1 piece its textures came from
PIECE_SLOT = {'env_lamp_post': 'opaque_iron', 'env_bell_bracket': 'opaque_bracket', 'env_shop_sign': 'opaque_sign',
              'env_wall_lantern_arm': 'opaque_lantern', 'env_bollard_chain': 'opaque_stone',
              'env_step_street': 'opaque_stone', 'env_garden_gate': 'opaque_stone'}
OWN_SLOT = {'pk_bell_bronze': 'opaque_bronze'}     # materials stage 2 made (playkit/fit.py darken_bell)
VARIANTS = {(1, 1): '', (-1, 1): '_mx', (1, -1): '_my', (-1, -1): '_mxy'}
MOVING_ROLES = ('lantern', 'bell', 'board')
# roles the lab draws as moving parts (FeelLab::world_view) and the strike point each hangs on / stands under
POINT_OF_ROLE = {'post': 'bar', 'lantern': 'port', 'bollard': 'top', 'bell': 'bell', 'board': 'sign'}


class KitError(Exception):
    pass


def kit_id_of(asset):
    if not asset.startswith(ID_PREFIX + '_'):
        raise KitError('%s: a kit id starts with %s_' % (asset, ID_PREFIX))
    return asset


def material_piece_map():
    """{material name: round-1 piece id} from the round-1 files' own material names."""
    out = {}
    for pid in PIECE_SLOT:
        d = os.path.join(ROUND1, pid)
        if not os.path.isdir(d):
            continue
        for f in sorted(os.listdir(d)):
            if f.endswith('.glb'):
                try:
                    g = glbmod.read_glb(os.path.join(d, f))
                except (OSError, glbmod.GlbError):
                    continue
                for m in g.json.get('materials', []):
                    out.setdefault(m.get('name', ''), pid)
    return out


def slot_name(mat_name, pieces):
    base = mat_name.split('.', 1)[0] if mat_name.startswith('tripo_material_') else mat_name
    if base in OWN_SLOT:
        return OWN_SLOT[base]
    if base in pieces:
        return PIECE_SLOT[pieces[base]]
    raise KitError('material %r: no round-1 piece has it (cozykit/kit.py PIECE_SLOT)' % mat_name)


# ------------------------------------------------------------------------------------------------
# geometry
# ------------------------------------------------------------------------------------------------

def read_prims(g):
    """[(pos (n,3), nrm (n,3), uv (n,2), idx (m,3), material)] in glTF space."""
    out = []
    mesh = g.json['meshes'][0]
    for p in mesh['primitives']:
        if p.get('mode', 4) != 4:
            raise KitError('a primitive is not triangles')
        a = p['attributes']
        extra = sorted(k for k in a if k not in ('POSITION', 'NORMAL', 'TEXCOORD_0'))
        if extra:
            raise KitError('unexpected attributes %s' % extra)
        pos = np.asarray(g.accessor(a['POSITION'])[0], np.float64).reshape(-1, 3)
        nrm = np.asarray(g.accessor(a['NORMAL'])[0], np.float64).reshape(-1, 3)
        uv = np.asarray(g.accessor(a['TEXCOORD_0'])[0], np.float64).reshape(-1, 2)
        idx = np.asarray(g.accessor(p['indices'])[0], np.int64).reshape(-1, 3)
        out.append([pos, nrm, uv, idx, p.get('material', 0)])
    return out


def mirror(prims, sx, sy):
    """Reflect x (sx -1) and / or y (sy -1), glTF space (= scene x, y). An odd number of reflections reverses the
    winding."""
    k = np.array([sx, sy, 1.0])
    flip = (sx < 0) != (sy < 0)
    out = []
    for pos, nrm, uv, idx, m in prims:
        i2 = idx[:, [0, 2, 1]] if flip else idx
        out.append([pos * k, nrm * k, uv, i2, m])
    return out


def _clip(pos, nrm, uv, idx, x0, keep_ge):
    """Clip triangles against the plane x = x0 (glTF x), keeping x >= x0 (keep_ge) or x <= x0. A triangle that crosses
    the plane is cut along it (Sutherland-Hodgman on its three corners; position, normal and uv interpolated, the
    winding kept), so the cut is a straight edge with nothing past it."""
    side = (pos[:, 0] - x0) * (1.0 if keep_ge else -1.0)
    inside = side >= -1e-9
    n_in = inside[idx].sum(1)
    out_idx = [idx[n_in == 3]]
    pos_l, nrm_l, uv_l = [pos], [nrm], [uv]
    n = len(pos)
    new_tris = []
    for tri in idx[(n_in > 0) & (n_in < 3)]:
        poly = []
        for k in range(3):
            a, b = int(tri[k]), int(tri[(k + 1) % 3])
            if inside[a]:
                poly.append(a)
            if inside[a] != inside[b]:
                t = side[a] / (side[a] - side[b])
                p = pos[a] + t * (pos[b] - pos[a])
                p[0] = x0                                   # exactly on the plane
                pos_l.append(p[None])
                nrm_l.append((nrm[a] + t * (nrm[b] - nrm[a]))[None])
                uv_l.append((uv[a] + t * (uv[b] - uv[a]))[None])
                poly.append(n)
                n += 1
        for k in range(1, len(poly) - 1):
            new_tris.append((poly[0], poly[k], poly[k + 1]))
    if new_tris:
        out_idx.append(np.asarray(new_tris, np.int64))
    return np.concatenate(pos_l), np.concatenate(nrm_l), np.concatenate(uv_l), np.concatenate(out_idx).reshape(-1, 3)


def cut(prims, x_lo, x_hi):
    """Clip every triangle to x_lo .. x_hi (glTF x; +-1e9 = no limit on that side), then drop the vertices nobody uses.
    (Stage 2 repair: it used to keep or drop whole triangles by their centre, which left a ragged edge reaching up to
    half a triangle past the limit.)"""
    out = []
    for pos, nrm, uv, idx, m in prims:
        if x_lo > -1e8:
            pos, nrm, uv, idx = _clip(pos, nrm, uv, idx, x_lo, True)
        if x_hi < 1e8:
            pos, nrm, uv, idx = _clip(pos, nrm, uv, idx, x_hi, False)
        if not len(idx):
            continue
        # a sliver thinner than a micrometre along the cut adds nothing: dropped (its area is zero)
        e1, e2 = pos[idx[:, 1]] - pos[idx[:, 0]], pos[idx[:, 2]] - pos[idx[:, 0]]
        keep = idx[np.linalg.norm(np.cross(e1, e2), axis=1) > 1e-12]
        if not len(keep):
            continue
        used = np.unique(keep)
        remap = -np.ones(len(pos), np.int64)
        remap[used] = np.arange(len(used))
        out.append([pos[used], nrm[used], uv[used], remap[keep], m])
    if not out:
        raise KitError('the cut left nothing')
    return out


def x_extent(prims):
    return (min(float(p[0][:, 0].min()) for p in prims), max(float(p[0][:, 0].max()) for p in prims))


def _samples(prims, spacing=0.01):
    """Points on every triangle (glTF space), no farther apart than about `spacing` along any edge."""
    out = []
    for pos, nrm, uv, idx, m in prims:
        tri = pos[idx]
        edge = np.max(np.linalg.norm(tri[:, [1, 2, 0]] - tri, axis=2), 1)
        need = np.maximum(1, np.ceil(edge / spacing)).astype(int)
        for n in np.unique(need):
            sel = tri[need == n]
            bary = np.array([(i / n, j / n, 1.0 - (i + j) / n) for i in range(n + 1) for j in range(n + 1 - i)])
            out.append(np.einsum('kb,tbc->tkc', bary, sel).reshape(-1, 3))
    return np.concatenate(out)


def walking_surface(prims, offset=(0.0, 0.0, 0.0), cell=SURFACE_CELL):
    """The surface seen from above: per cell of `cell` m in scene x / z, the highest point. Returns (n, 3) scene points
    (x, y, z = -glTF z) moved by `offset`."""
    p = _samples(prims)
    p = np.stack([p[:, 0] + offset[0], p[:, 1] + offset[1], -p[:, 2] + offset[2]], 1)
    key = np.floor(p[:, 0] / cell).astype(np.int64) * 1000003 + np.floor(p[:, 2] / cell).astype(np.int64)
    order = np.lexsort((-p[:, 1], key))
    k = key[order]
    first = np.r_[True, k[1:] != k[:-1]]
    return p[order][first]


def front_surface(prims):
    """Points on every triangle that faces the camera (scene normal toward -z), in scene space (x, y, -glTF z)."""
    out = []
    for pos, nrm, uv, idx, m in prims:
        tri = pos[idx]
        n = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0])
        n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-12)
        keep = n[:, 2] > 0.3              # glTF +z is the scene's -z: toward the camera
        if keep.any():
            out.append(_samples([[pos, nrm, uv, idx[keep], m]], spacing=0.005))
    if not out:
        return np.zeros((0, 3))
    p = np.concatenate(out)
    return np.stack([p[:, 0], p[:, 1], -p[:, 2]], 1)


def mark_on(front, target):
    """The mark for a rule point at `target` (x, y in the piece's frame): the piece's surface nearest the camera within
    MARK_RADII of it (the feature where the pole strikes), MARK_PROUD in front of it. None: no surface there."""
    for r in MARK_RADII:
        sel = np.hypot(front[:, 0] - target[0], front[:, 1] - target[1]) <= r
        if sel.any():
            q = front[sel][int(np.argmin(front[sel, 2]))]
            return [round(float(q[0]), 4), round(float(q[1]), 4), round(float(q[2]) - MARK_PROUD, 4)]
    return None


def place_marks(pieces, prims_of, table, log=print):
    """Every piece that carries a strike point gets "marks": [{"point": "<thing>.<point>", "at": [x, y, z]}], its origin's
    frame (a hung part's origin is its pivot; the mark swings with it)."""
    things = {t['id']: t for t in table.get('things', [])}
    lane = float(table.get('lane_y', LANE_Y))
    n = 0
    for p in pieces:
        names = MARK_POINTS.get(p['role'])
        t = things.get(p['thing'])
        if names is None or t is None:
            continue
        foot = t.get('foot') or [t.get('at_x', 0.0), lane]
        front = front_surface(prims_of[p['asset']])
        marks = []
        for name in names:
            if name not in t.get('rule', {}):
                continue
            dx, dy = t['rule'][name]
            target = (foot[0] + dx - p['pos'][0], foot[1] + dy - p['pos'][1])
            at = mark_on(front, target)
            if at is None:
                raise KitError('%s at %s: no surface of the piece within %.2f m of %s.%s' % (p['asset'], p['pos'], MARK_RADII[-1], p['thing'], name))
            marks.append(dict(point='%s.%s' % (p['thing'], LAB_POINT.get(name, name)), at=at))
            n += 1
        if marks:
            p['marks'] = marks
    log('marks: %d strike marks on the pieces\' own surface' % n)


def walked_mean(surface):
    """A top tile's mean walking height (its own frame): the cells within 5 cm of its median (the stair's nose turning
    down at its front edge is not walked on)."""
    y = surface[:, 1]
    keep = y >= np.median(y) - 0.05
    return float(y[keep].mean())


def crown(prims, limit):
    """Bake every vertex standing above `limit` (glTF y) down to it, its normal turned up (a worn flat crown). Returns
    (prims, number of vertices moved)."""
    out, moved = [], 0
    for pos, nrm, uv, idx, m in prims:
        hi = pos[:, 1] > limit
        if hi.any():
            pos = pos.copy()
            nrm = nrm.copy()
            pos[hi, 1] = limit
            nrm[hi] = (0.0, 1.0, 0.0)
            moved += int(hi.sum())
        out.append([pos, nrm, uv, idx, m])
    return out, moved


def pack(aid, src, prims, pieces):
    """The asset's GLB: the source's materials and pictures (bytes unchanged), our geometry and names."""
    js = src.json
    mats_used = sorted(set(m for *_, m in prims))
    mat_index = {m: i for i, m in enumerate(mats_used)}
    tex_used = []
    mats = []
    seen_slots = set()
    for m in mats_used:
        mat = json.loads(json.dumps(js['materials'][m]))
        name = slot_name(mat.get('name', ''), pieces)
        if name in seen_slots:
            raise KitError('%s: two materials would both be %s' % (aid, name))
        seen_slots.add(name)
        mat['name'] = name
        mat.pop('extras', None)
        mat.pop('doubleSided', None)
        mat.pop('alphaMode', None)

        def remap_tex(d):
            t = d['index']
            if t not in tex_used:
                tex_used.append(t)
            d['index'] = tex_used.index(t)
            d.pop('texCoord', None) if d.get('texCoord', 0) == 0 else None
        for key in ('normalTexture', 'occlusionTexture', 'emissiveTexture'):
            if key in mat:
                remap_tex(mat[key])
        pbr = mat.get('pbrMetallicRoughness', {})
        for key in ('baseColorTexture', 'metallicRoughnessTexture'):
            if key in pbr:
                remap_tex(pbr[key])
        mats.append(mat)
    images = []
    for t in tex_used:
        src_img = js['textures'][t]['source']
        im = js['images'][src_img]
        images.append((im.get('name', '%s_%d' % (aid, len(images))), im['mimeType'], src.image_bytes(src_img)))
    plist = []
    for pos, nrm, uv, idx, m in prims:
        n = np.linalg.norm(nrm, axis=1, keepdims=True)
        nrm = nrm / np.where(n > 0, n, 1.0)
        plist.append({'pos': [float(v) for v in np.round(pos.astype(np.float32), 6).ravel()],
                      'nrm': [float(v) for v in nrm.astype(np.float32).ravel()],
                      'uv': [float(v) for v in uv.astype(np.float32).ravel()],
                      'idx': [int(v) for v in idx.ravel()], 'material': mat_index[m]})
    return glbmod.write_glb(aid, plist, mats, images=images, generator='cozykit kit (playkit stage 1 pieces)')


# ------------------------------------------------------------------------------------------------
# plan: what the lab places, and the assets that needs
# ------------------------------------------------------------------------------------------------

def solid_extent(prims, sx, cell=SURFACE_CELL, full=WALL_SOLID):
    """A wall tile's solid width: the outermost columns (cell wide, in x after the mirror sx) in which at least `full` of
    its height is stone. Its ends are ragged (the rubble's edge stones are round), 15 to 20 cm deep."""
    p = _samples(prims)
    ix = np.floor(p[:, 0] * sx / cell).astype(np.int64)
    iy = np.floor(p[:, 1] / cell).astype(np.int64)
    rows = int(iy.max() - iy.min() + 1)
    cols, counts = np.unique(np.unique(ix * 1000003 + (iy - iy.min()))//1000003, return_counts=True)
    solid = cols[counts >= full * rows]
    if not len(solid):
        raise KitError('a wall tile with no solid column')
    return float(solid.min() * cell), float((solid.max() + 1) * cell)


def lay_walls(man):
    """Ground fix: the wall tiles' x, west to east (stage 1's variants and order kept): the first one's solid west edge on
    the ground's west limit (the garden wall's own pier is that tile's west end: it stands at the void's lip), each next
    one's solid west edge WALL_OVERLAP before the solid east edge of the one before (stage 1 laid them 9.687 m apart by
    their full width of 9.70 m, so their ragged ends left dark gaps 0.2 to 0.4 m wide). The LAST one stands by its solid
    east edge on the ground's east limit (its pier there: the kit's wall ends on a pier against the strip's coursed wall,
    with its own end stones, not a cut through the rubble) and is cut on its west side where the one before ends (behind
    that one's pier). Returns {index in manifest ground: (x, west cut x or None)}."""
    walls = sorted((k for k, g in enumerate(man.get('ground', [])) if g.get('part') == 'wall'),
                   key=lambda k: man['ground'][k]['at'][0])
    out, ext = {}, {}
    west = GROUND_X[0]
    for n, k in enumerate(walls):
        g = man['ground'][k]
        sx = int(round(g['scale'][0]))
        key = (g['asset'], sx)
        if key not in ext:
            ext[key] = solid_extent(read_prims(glbmod.read_glb(source_path(man, g['asset']))), sx)
        lo, hi = ext[key]
        if n == len(walls) - 1 and n > 0:
            x = round(GROUND_X[1] - hi, 3)
            if x + lo > west:
                raise KitError('the wall tiles leave x %.2f .. %.2f open' % (west, x + lo))
            out[k] = (x, round(west, 3))
            west = GROUND_X[1]
        else:
            out[k] = (round(west - lo, 3), None)
            west = out[k][0] + hi - WALL_OVERLAP
    if walls and west + WALL_OVERLAP < GROUND_X[1]:
        raise KitError('the wall tiles end at x %.2f, short of the ground\'s east limit %.1f' % (west + WALL_OVERLAP, GROUND_X[1]))
    return out


def plan(man, lab_cards=None):
    """(assets {id: recipe}, pieces [lab entries], covers [card ids]). A recipe: source asset, mirror (sx, sy),
    cut (x_lo, x_hi in the asset's own frame, or None)."""
    assets = {}
    pieces = []
    for p in man['placements']:
        aid = kit_id_of(p['asset'])
        assets.setdefault(aid, dict(source=aid, mirror=(1, 1), cut=None))
        e = dict(asset=aid, thing=p['thing'], role=p['role'], pos=[round(float(v), 4) for v in p['at']])
        if p['role'] in POINT_OF_ROLE:
            e['point'] = '%s.%s' % (p['thing'], POINT_OF_ROLE[p['role']])
        pieces.append(e)
    src_ext = {}
    ground = []
    wall_x = lay_walls(man)
    for k, g in enumerate(man.get('ground', [])):
        base = kit_id_of(g['asset'])
        s = list(g['scale'])
        sx, sy = int(round(s[0])), int(round(s[1])) if g.get('part') == 'wall' else 1
        if g.get('part') != 'wall' and len(s) > 2 and int(round(s[2])) != 1:
            raise KitError('%s: a top tile turned in z is not baked (scale %s)' % (base, s))
        vid = base + VARIANTS[(sx, sy)]
        if base not in src_ext:
            src_ext[base] = x_extent(read_prims(glbmod.read_glb(source_path(man, base))))
        lo, hi = src_ext[base]
        lo, hi = (lo, hi) if sx > 0 else (-hi, -lo)
        inner_at = None
        x, inner_cut = wall_x.get(k, (float(g['at'][0]), None))   # ground fix: a wall tile laid by its solid width (lay_walls)
        cut_lo, cut_hi, name = None, None, vid
        if inner_cut is not None:
            # the last wall tile: cut where the one before it ends; its east end keeps its own stones past the limit
            cut_lo = inner_cut - x
            name = '%s_w%s%03d' % (vid, 'n' if cut_lo < 0 else '', int(round(abs(cut_lo) * 100)))
            inner_at = inner_cut
        elif x + lo < GROUND_X[0] - CUT_SLACK:
            cut_lo = GROUND_X[0] - x
            name = '%s_w%s%03d' % (vid, 'n' if cut_lo < 0 else '', int(round(abs(cut_lo) * 100)))
        if x + hi > GROUND_X[1] + (WALL_END_SLACK if inner_cut is not None else CUT_SLACK):
            cut_hi = GROUND_X[1] - x
            name = '%s_e%s%03d' % (vid, 'n' if cut_hi < 0 else '', int(round(abs(cut_hi) * 100)))
        if cut_lo is not None and cut_hi is not None:
            raise KitError('%s at %.3f runs past both limits' % (base, x))
        recipe = dict(source=base, mirror=(sx, sy),
                      cut=None if cut_lo is None and cut_hi is None else (cut_lo if cut_lo is not None else -1e9,
                                                                          cut_hi if cut_hi is not None else 1e9))
        if inner_at is not None:
            recipe['inner'] = round(inner_at, 3)   # the cut is where the wall tile before it ends, not a ground limit
        if g.get('part') != 'wall':
            recipe['crown'] = CROWN_M        # ground fix: the stones' crowns baked down (build)
        if name in assets and assets[name] != recipe:
            raise KitError('%s: two different recipes' % name)
        assets[name] = recipe
        ground.append(dict(asset=name, thing='ground', role='wall' if g.get('part') == 'wall' else 'top',
                           pos=[round(x, 4)] + [round(float(v), 4) for v in g['at'][1:]]))
    pieces.extend(ground)
    covers = covered_cards(lab_cards) if lab_cards else []
    return assets, pieces, covers


def stand_ground(pieces, walk, back, log=print):
    """Ground fix: stand the ground's tiles (pieces changed in place) and return the bed ({"front_z", "top_y"}).
    A top tile's y: the lane top less its own mean walking height (from the manifest's -0.46 at its nose's top edge); a wall
    tile's: WALL_LIFT above the manifest's. The bed: its front BED_GAP behind the deepest point of any wall tile, its top
    1 cm under the lowest walked point of the top tiles over its depth."""
    walls = [p for p in pieces if p['role'] == 'wall']
    tops = [p for p in pieces if p['role'] == 'top']
    if not walls or not tops:
        return None
    for p in tops:
        p['pos'][1] = round(LANE_Y - walk[p['asset']][0], 4)
    for p in walls:
        p['pos'][1] = round(p['pos'][1] + WALL_LIFT, 4)
    front = max(p['pos'][2] + back[p['asset']] for p in walls) + BED_GAP
    low = None
    for p in tops:
        s = walk[p['asset']][1]
        z = s[:, 2] + p['pos'][2]
        x = s[:, 0] + p['pos'][0]
        sel = (z >= front) & (x >= GROUND_X[0]) & (x <= GROUND_X[1])
        if sel.any():
            y = float(s[sel, 1].min()) + p['pos'][1]
            low = y if low is None else min(low, y)
    top = (low if low is not None else LANE_Y) - 0.01
    means = sorted(set(round(100 * walk[p['asset']][0], 1) for p in tops))
    log('ground: top tiles lowered by %.1f .. %.1f cm onto the lane top; wall tiles raised %.0f cm; bed front z %.3f, top y %.3f' %
        (means[0], means[-1], 100 * WALL_LIFT, front, top))
    return dict(front_z=round(front, 3), top_y=round(top, 3))


def covered_cards(lab_cards):
    """The strip's cards the kit's ground stands in front of: a front face (z <= -0.8) or a top lying wholly inside
    the limits, at the lane (top -0.46)."""
    out = []
    for c in lab_cards.get('backdrop', []):
        x0, x1 = c['x'] - c['width'] / 2.0, c['x'] + c['width'] / 2.0
        if x0 < GROUND_X[0] - 0.01 or x1 > GROUND_X[1] + 0.01:
            continue
        facing = c.get('facing', 'front')
        front = facing == 'front' and c['z'] <= -0.8 and abs(c['y'] + c['height'] - (-0.46)) < 0.02
        top = facing == 'up' and abs(c['y'] - (-0.46)) < 0.02
        if front or top:
            out.append(c['asset'])
    return out


def foreign(mesh_dir, aid):
    """True when <aid> in the kit's folder was written by another tool (its sidecar names another generator)."""
    p = os.path.join(mesh_dir, aid + '.asset.json')
    if not os.path.exists(p):
        return False
    try:
        with open(p, encoding='utf-8') as f:
            gen = json.load(f).get('generator', '')
    except (OSError, ValueError, AttributeError):
        return False
    return bool(gen) and gen != 'pipeline/cozykit/kit.py'


def source_path(man, aid):
    for a in man['assets']:
        if a['asset'] == aid:
            return os.path.join(paths.REPO, a['file'])
    return os.path.join(paths.PIPELINE_DIR, 'playkit', 'out', 'meshes', aid + '.glb')


def manifest_asset(man, aid):
    for a in man['assets']:
        if a['asset'] == aid:
            return a
    raise KitError('%s is not in the manifest' % aid)


class _Spec:
    def __init__(self, aid, origin, notes, size_reason, moving):
        # 'moving': the lab draws it as a moving part (a swing, a ring or a jolt: kit_role_moving in st_feel_lab.cpp),
        # so it must never be given static mobility; 'static': it stands still
        self.id = aid
        self.set = SET
        self.profile = PROFILE
        self.category = CATEGORY
        self.tags = ['kit', 'playkit', 'moving' if moving else 'static']
        self.layer = 'play'
        self.sway = 'none'
        self.origin = origin
        self.budget = profmod.get(PROFILE).budgets[CATEGORY]
        self.notes = notes
        self.size_reason = size_reason


def preview(aid, source, prims, mirror_xy, out_path):
    """Stage 1's render of the piece (previews/feel_lab/kit/pieces/<source>.png) when there is one (mirrored like
    the asset), else a flat front view of the geometry (grey by the normal's facing): 512 px on a grey checker."""
    from PIL import Image, ImageDraw
    from .export import write_if_changed
    src = os.path.join(PIECE_RENDERS, source + '.png')
    if os.path.exists(src):
        im = Image.open(src).convert('RGBA')
        if mirror_xy[0] < 0:
            im = im.transpose(Image.FLIP_LEFT_RIGHT)
        if mirror_xy[1] < 0:
            im = im.transpose(Image.FLIP_TOP_BOTTOM)
        bbox = im.getchannel('A').getbbox() if im.mode == 'RGBA' else None
        if bbox:
            im = im.crop(bbox)
    else:
        allp = np.concatenate([p[0] for p in prims])
        lo, hi = allp.min(0), allp.max(0)
        plan_view = (hi[1] - lo[1]) < 0.4 * (hi[2] - lo[2])     # a top tile: seen from above (x across, scene z up)
        ax = 2 if plan_view else 1
        span = max(hi[0] - lo[0], hi[ax] - lo[ax], 1e-3)
        k = 480.0 / span
        w, h = int((hi[0] - lo[0]) * k) + 16, int((hi[ax] - lo[ax]) * k) + 16
        im = Image.new('RGBA', (w, h), (0, 0, 0, 0))
        dr = ImageDraw.Draw(im)
        tris = []
        for pos, nrm, uv, idx, m in prims:
            for t in idx:
                depth = pos[t, 1].mean() if plan_view else -pos[t, 2].mean()   # higher / nearer drawn last
                facing = -nrm[t, 1].mean() if plan_view else -nrm[t, 2].mean()
                tris.append((-depth if plan_view else depth, pos[t][:, [0, ax]], facing))
        tris.sort(key=lambda t: -t[0])
        for _, p2, nz in tris:
            g = int(70 + 130 * max(0.0, -nz))
            dr.polygon([(8 + (x - lo[0]) * k, h - 8 - (y - lo[ax]) * k) for x, y in p2], fill=(g, g - 6, g - 14, 255))
    im.thumbnail((480, 480))
    bg = Image.new('RGBA', (512, 512), (96, 96, 96, 255))
    px = bg.load()
    for y in range(512):
        for x in range(512):
            if ((x // 16) + (y // 16)) % 2:
                px[x, y] = (128, 128, 128, 255)
    bg.alpha_composite(im, ((512 - im.size[0]) // 2, (512 - im.size[1]) // 2))
    buf = io.BytesIO()
    bg.convert('RGB').save(buf, 'JPEG', quality=88)
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    write_if_changed(out_path, buf.getvalue())


def build(manifest_path=DEFAULT_MANIFEST, out_root=None, catalog=True, log=print):
    """Build every asset the lab places, its sidecar and preview, and lab_kit.json. Returns (ids, errors)."""
    from .export import write_if_changed
    from .validate import check_file
    with open(manifest_path, encoding='utf-8') as f:
        man = json.load(f)
    cards = None
    if os.path.exists(LAB_CARDS):
        with open(LAB_CARDS, encoding='utf-8') as f:
            cards = json.load(f)
    assets, pieces, covers = plan(man, cards)
    P = profmod.get(PROFILE)
    with open(os.path.abspath(__file__), 'rb') as f:
        tool_bytes = f.read()
    mat_pieces = material_piece_map()
    mesh_dir = paths.mesh_dir(SET, out_root)
    os.makedirs(mesh_dir, exist_ok=True)
    ids, errors = [], []
    walk = {}      # top tile -> (its mean walking height, its walking surface), its own frame
    prims_of = {}  # asset -> its geometry as written (the strike marks are found on it)
    back = {}      # wall tile -> the scene z of its deepest point, its own frame
    for aid in sorted(assets):
        r = assets[aid]
        spath = source_path(man, r['source'])
        with open(spath, 'rb') as f:
            src_bytes = f.read()
        src = glbmod.read_glb(src_bytes)
        prims = read_prims(src)
        sx, sy = r['mirror']
        if (sx, sy) != (1, 1):
            prims = mirror(prims, sx, sy)
        if r['cut'] is not None:
            prims = cut(prims, r['cut'][0], r['cut'][1])
        crowned = 0
        if r.get('crown') is not None:
            # ground fix: a top tile's crowns down to CROWN_M above its mean walking surface, then that mean measured again
            # (the lab's data stands the tile on the lane by it)
            prims, crowned = crown(prims, walked_mean(walking_surface(prims)) + r['crown'])
            surf = walking_surface(prims)
            walk[aid] = (walked_mean(surf), surf)
        else:
            back[aid] = max(float((-p[0][:, 2]).max()) for p in prims)    # scene z of its deepest point
        prims_of[aid] = prims
        raw = pack(aid, src, prims, mat_pieces)
        a = manifest_asset(man, r['source'])
        moving = bool(a.get('moving'))
        ground = a.get('kind') in ('wall_tile', 'top_tile', 'coping_tile')
        origin = 'custom' if (moving or ground) else 'ground'
        how = []
        if (sx, sy) != (1, 1):
            how.append({(-1, 1): 'mirrored across x', (1, -1): 'flipped (mirrored across y)',
                        (-1, -1): 'turned 180 degrees about the face normal'}[(sx, sy)] + ' (baked)')
        if r['cut'] is not None:
            lo, hi = r['cut']
            if r.get('inner') is not None:
                how.append('cut at x %+.3f m of its origin (x %.2f: where the wall tile before it ends, behind that one\'s pier)' % (lo, r['inner']))
            else:
                how.append('cut at x %+.3f m of its origin (the ground\'s %s limit, x %.1f)' %
                           (lo if lo > -1e8 else hi, 'west' if lo > -1e8 else 'east', GROUND_X[0] if lo > -1e8 else GROUND_X[1]))
        if crowned:
            how.append('%d vertices of its stones\' crowns baked down to %.1f cm above its mean walking surface' % (crowned, 100 * r['crown']))
        notes = 'playkit %s (%s)%s; origin %s; %s' % (r['source'], a.get('kind'), (': ' + ', '.join(how)) if how else '',
                                                      'the pivot' if moving else ('its centre on its front plane' if a.get('kind') == 'wall_tile'
                                                                                  else ('the nose\'s top edge' if ground else 'the foot')),
                                                      a.get('note', ''))
        size_reason = 'the piece\'s own 1024 px colour, normal and ORM pictures (one or two pieces)' if len(raw) > P.size_guide_bytes else None
        spec = _Spec(aid, origin, notes, size_reason, moving or a.get('kind') in LAB_MOVING_KINDS)
        glb_path = os.path.join(mesh_dir, aid + '.glb')
        wrote = write_if_changed(glb_path, raw)
        h_src = hashlib.sha1(tool_bytes + json.dumps(r, sort_keys=True).encode() + src_bytes).hexdigest()
        an = sidecar.analyse(glbmod.read_glb(raw))
        sc = sidecar.make_sidecar(spec, glb_path, raw, an, paths.preview_rel(SET, aid), 'pipeline/cozykit/kit.py', h_src,
                                  KIT_VERSION, {})
        write_if_changed(os.path.join(mesh_dir, aid + '.asset.json'), sidecar.dumps(sc))
        preview(aid, r['source'], prims, (sx, sy), os.path.join(paths.preview_dir(SET, out_root), aid + '.jpg'))
        rep = check_file(glb_path, expect_set=ID_PREFIX)
        log('%s %-26s %6d tris %2d slots %6.2f MB%s' % ('wrote' if wrote else 'same ', aid, an['triangles'], len(an['materials']),
                                                       len(raw) / 1e6, ('  [%s]' % '; '.join(how)) if how else ''))
        for c, m in rep.errors:
            log('      error %s %s' % (c, m))
            errors.append('%s %s %s' % (aid, c, m))
        for c, m in rep.warnings:
            if not (c == 'V13' and 'preview' in m):
                log('      warn  %s %s' % (c, m))
        ids.append(aid)
    # assets of this set the lab no longer places (an asset another tool of the kit's road wrote stays: her staff,
    # cozykit/staff.py, is in this folder so that the setup imports it where the kit is cooked)
    for f in sorted(os.listdir(mesh_dir)):
        stem = f.split('.', 1)[0]
        if stem not in ids and not foreign(mesh_dir, stem) and (f.endswith('.glb') or f.endswith('.asset.json')):
            os.remove(os.path.join(mesh_dir, f))
            log('removed %s (the lab no longer places it)' % f)
    pdir = paths.preview_dir(SET, out_root)
    for f in sorted(os.listdir(pdir)) if os.path.isdir(pdir) else []:
        if f.endswith('.jpg') and f[:-4] not in ids and not foreign(mesh_dir, f[:-4]):
            os.remove(os.path.join(pdir, f))
    bed = stand_ground(pieces, walk, back, log)
    if os.path.exists(TABLE):
        with open(TABLE, encoding='utf-8') as f:
            place_marks(pieces, prims_of, json.load(f), log)
    lab = dict(about='The play line\'s kit for the lab (cozykit/kit.py from %s): every iron thing of the strip and the ground '
                     'between x %.1f and %.1f names its asset (Sunturn/SourceAssets/meshes/kit/) and the origin it is drawn at, '
                     'scene metres. role post / lantern / bollard / bell / board: drawn by the lab as moving parts at their strike '
                     'point ("point"; a moving part\'s origin is its pivot, the position given is the rest pose); gallows / '
                     'sign_post / door_lamp / wall / top: statics at "pos", unit scale, no rotation (a top tile stands with its mean '
                     'walking surface on the lane top, a wall tile %.2f m above stage 1\'s place, its top behind the slabs\' nose). '
                     'covers: the strip\'s cards the ground stands in front of (hidden only when every ground tile is imported). '
                     'marks: where a piece carries a strike point, the strike mark on its own surface toward the camera (its '
                     'origin\'s frame; the lab draws a small worn-brass mark there). '
                     'bed: front_z / top_y of the dark bed the lab draws in place of the strip\'s block under the ground '
                     'when it is complete (behind the wall tiles\' deepest point, under the top tiles\' lowest walked point). '
                     'feel_tool probe-json --kit reads this file.' % (paths.rel_to_repo(manifest_path), GROUND_X[0], GROUND_X[1], WALL_LIFT),
               variants_seed=man.get('variants_seed', ''), ground_x=list(GROUND_X), covers=covers, bed=bed, pieces=pieces)
    lab_path = os.path.join(os.path.dirname(os.path.abspath(manifest_path)) if out_root is None else
                            os.path.join(paths.out_root(out_root)), 'lab_kit.json')
    write_if_changed(lab_path, (json.dumps(lab, indent=1, ensure_ascii=False) + '\n').encode('utf-8'))
    log('lab_kit.json: %d pieces (%d ground), covers %s -> %s' % (len(pieces), sum(1 for p in pieces if p['thing'] == 'ground'),
                                                                  ', '.join(covers) or 'none', paths.rel_to_repo(lab_path)))
    if catalog and not errors:
        merge_catalog(out_root, log)
    return ids, errors


def merge_catalog(out_root=None, log=print):
    """Replace / add / remove the pk_* entries of assets.json (every other entry is kept byte for byte)."""
    from . import catalog as cat
    from .export import write_if_changed
    ents = {aid: e for aid, e in cat.entries(out_root).items() if aid.startswith(ID_PREFIX + '_')}
    target = os.path.join(paths.out_root(out_root), 'Sunturn', 'Content', 'Sunturn', 'Data', 'assets.json')
    if not os.path.exists(target):
        log('assets.json: %s not found, not merged' % target)
        return
    with open(target, encoding='utf-8') as f:
        text = f.read()
    merged, rep = cat.merge_text(text, ents, {ID_PREFIX})
    write_if_changed(target, merged)
    log('assets.json: %s' % ', '.join('%s %d' % kv for kv in sorted(rep.items())))


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)

    def opt(name, default=None):
        if name in argv:
            i = argv.index(name)
            v = argv[i + 1]
            del argv[i:i + 2]
            return v
        return default
    manifest = opt('--manifest', DEFAULT_MANIFEST)
    out_root = opt('--out')
    catalog = '--no-catalog' not in argv
    try:
        ids, errors = build(manifest, out_root, catalog)
    except (KitError, OSError, ValueError, KeyError, glbmod.GlbError) as e:
        print('kit: %s' % e)
        return 1
    print('kit: %d assets, %d errors' % (len(ids), len(errors)))
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main())
