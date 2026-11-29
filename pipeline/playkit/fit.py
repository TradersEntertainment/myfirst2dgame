"""Step 2: ingest and fit the iron, by code. Every asset is built from round 1 pieces; no rule point moves.

    nice -n 19 /opt/sunturn/venv/bin/python -m playkit.fit        (from pipeline/; needs _cache/dec, out/play_line_table.json)

Writes _cache/kit.blend (one object per asset, origin at its foot or its pivot, Blender frame: front -Y, up +Z)
and _cache/fit.json (per asset: kind, source pieces, pivot, size, the rule points it was fitted to and where the
fitted mesh's own feature lies, measured on the result).

How each kind is made (piece frames: the pieces normalised to their true size, front -Y, centred, foot z 0):
  lamp post (full)  env_lamp_post cut in five: foot (plinth, cast base, collar), a length of the fluted shaft
                    (cut, not stretched: the shaft is uniform), the collar with the ladder cross-bar (its bar's
                    centre on the rule's bar), a second shaft length up to the lantern, and the head scaled so its
                    finial tip is the crown and its cage's middle the port. The head is cut again: the cage (frame
                    and struts) is the moving lantern, hung at the rule's pivot; the roof, finial and the thin inner
                    stem stay on the post. The pale burner inside the cage is cut away (our flame shows there).
                    Its sign bracket (rule point x+0.45, G+2.1) is an arm cut from a second piece: the bell
                    bracket's arm, the shop sign's arm or the wall lantern's scroll arm (three variants).
  lamp post (plain) the same without the finial and without an arm (posts 5 and 6 have no crown and no bracket).
  bollard           env_bollard_chain at 0.60 m (its rounded top is the cap), three turns.
  bell              env_bell_bracket cut at the hanger: the bell, its clapper, pull chain and the hanger link are
                    the moving part (pivot where the link meets the arm); the bracket's arm goes on a gallows post
                    made from the lamp post's foot and shaft; its straight bar is lengthened to the rule's offset.
  sign              env_shop_sign cut at the chains: the board and its chains move; the chains are lengthened by
                    stacking copies of the piece's own chain to the rule's drop; the arm goes on its own post.
  door lamp         zone 3 dressing: a short lamp post column with the whole wall lantern arm on top (panes cut).
"""
import hashlib
import json
import math
import os
import sys

import numpy as np

from . import bl
from . import common as C

SEED = 'sunturn-playkit-1'

# piece frames: true sizes (pipeline/previz/street/pieces.json, read only) and the features measured on them
LAMP = dict(pid='env_lamp_post', h=4.0, base=(0.0, 0.93), shaft=(1.33, 2.53), collar_bar=(2.70, 3.06), bar_z=3.015,
            head=(3.06, 4.0), roof=3.60, finial_base=3.80, tip=4.0, cage_mid=3.40, stem_r=0.045)
S_COL = 0.75          # the column's scale (shaft 0.09 m across; the lab's shaft is 0.10)
BELLB = dict(pid='env_bell_bracket', h=0.6, axis_x=-0.114, hang_z=0.50, bell_mid=0.31, bar_z=0.51, wall_x=0.20,
             stretch=(-0.092, -0.062))
SIGNP = dict(pid='env_shop_sign', w=0.9, board_top=0.37, chain_top=0.465, chain_x=(-0.363, 0.286), bar_z=0.49, wall_x=0.432, board_cx=-0.035,
             board_mid=0.18, stretch=(-0.30, -0.10))
WLA = dict(pid='env_wall_lantern_arm', w=0.8, wall_x=-0.385, bar_z=0.61, tip_x=0.40, lantern_x=(0.12, 0.42),
           lantern_top=0.44)
BOLL = dict(pid='env_bollard_chain', h=0.7)


# ------------------------------------------------------------------------------------------------
def load_true(pid, axis, metres, name):
    """Import a piece at its true size: centred in x/y, foot at z 0."""
    from mathutils import Matrix
    ob = bl.import_piece(pid, name)
    co = bl.coords(ob)
    lo, hi = co.min(0), co.max(0)
    cur = (hi - lo)[2] if axis == 'h' else (hi - lo)[0]
    bl.apply_matrix(ob, Matrix.Scale(metres / float(cur), 4))
    co = bl.coords(ob)
    lo, hi = co.min(0), co.max(0)
    bl.apply_matrix(ob, Matrix.Translation((-(lo[0] + hi[0]) / 2, -(lo[1] + hi[1]) / 2, -lo[2])))
    return ob


def keep_faces(src, mask, name):
    """A new object with only the masked faces of src (src unchanged)."""
    cp = bl.duplicate(src, name)
    bl.delete_faces(cp, ~mask)
    return cp


def xform(ob, fn):
    co = bl.coords(ob)
    bl.set_coords(ob, fn(co))


def join(obs, name):
    bpy = bl.bpy_()
    obs = [o for o in obs if o is not None and len(o.data.polygons)]
    bpy.ops.object.select_all(action='DESELECT')
    for o in obs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = obs[0]
    if len(obs) > 1:
        bpy.ops.object.join()
    ob = bpy.context.view_layer.objects.active
    ob.name = name
    return ob


def rot_z(co, deg):
    a = math.radians(deg)
    c, s = math.cos(a), math.sin(a)
    out = co.copy()
    out[:, 0] = c * co[:, 0] - s * co[:, 1]
    out[:, 1] = s * co[:, 0] + c * co[:, 1]
    return out


def mirror_x(ob):
    """Mirror in x and flip the faces so normals stay outward."""
    from mathutils import Matrix
    bl.apply_matrix(ob, Matrix.Scale(-1, 4, (1, 0, 0)))
    import bmesh
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bmesh.ops.reverse_faces(bm, faces=bm.faces[:])
    bm.to_mesh(ob.data)
    bm.free()
    ob.data.update()


def stretch_x(co, x0, x1, extra):
    """Lengthen toward -x: points left of x0 move by -extra; points in [x0, x1] are stretched linearly."""
    out = co.copy()
    x = co[:, 0]
    left = x < x0
    mid = (x >= x0) & (x <= x1)
    out[left, 0] = x[left] - extra
    out[mid, 0] = x1 - (x1 - x[mid]) * (x1 - x0 + extra) / (x1 - x0)
    return out


# ------------------------------------------------------------------------------------------------
class Lamp:
    """The lamp post piece and its cuts (piece frame, 4 m)."""

    def __init__(self):
        self.src = load_true(LAMP['pid'], 'h', LAMP['h'], 'src_lamp')
        self.ce, self.nr, self.ar = bl.face_arrays(self.src)
        a = bl.face_albedo(self.src)
        self.lum = a.mean(1)
        self.sat = a.max(1) - a.min(1)
        self.s_head = (C_POST['crown'] - C_POST['port']) / (LAMP['tip'] - LAMP['cage_mid'])

    def band(self, z0, z1, name, extra=None):
        m = (self.ce[:, 2] >= z0) & (self.ce[:, 2] < z1)
        if extra is not None:
            m &= extra
        return keep_faces(self.src, m, name)

    def head_z(self, zp):
        return C_POST['crown'] + (zp - LAMP['tip']) * self.s_head

    def column(self, name, top, yaw, with_bar=True, shaft_phase=0.0):
        """Foot, shaft lengths, (collar + cross-bar with the bar's centre at the rule's bar), shaft to `top`."""
        parts = []
        b0, b1 = LAMP['base']
        base = self.band(b0, b1, name + '_base')
        xform(base, lambda co: co * S_COL)
        parts.append(base)
        z = b1 * S_COL
        sh0, sh1 = LAMP['shaft']

        def shaft_to(z_from, z_to, tag):
            pieces = []
            zz = z_from
            k = 0
            while zz < z_to - 1e-3:
                L = min(z_to - zz, (sh1 - sh0) * S_COL)
                p0 = sh0 + (shaft_phase * (sh1 - sh0 - L / S_COL) if L / S_COL < sh1 - sh0 else 0.0)
                seg = self.band(p0, p0 + L / S_COL + 0.01, '%s_%s%d' % (name, tag, k))
                off = zz
                xform(seg, lambda co, p0=p0, off=off: np.column_stack([co[:, 0] * S_COL, co[:, 1] * S_COL, (co[:, 2] - p0) * S_COL + off]))
                pieces.append(seg)
                zz += L
                k += 1
            return pieces

        if with_bar:
            c0, c1 = LAMP['collar_bar']
            bar_at = C_POST['bar']
            zc0 = bar_at + (c0 - LAMP['bar_z']) * S_COL
            parts += shaft_to(z, zc0, 's1_')
            cb = self.band(c0, c1, name + '_bar')
            xform(cb, lambda co: np.column_stack([co[:, 0] * S_COL, co[:, 1] * S_COL, bar_at + (co[:, 2] - LAMP['bar_z']) * S_COL]))
            parts.append(cb)
            z = bar_at + (c1 - LAMP['bar_z']) * S_COL
        parts += shaft_to(z, top, 's2_')
        ob = join(parts, name)
        if yaw:
            xform(ob, lambda co: rot_z(co, yaw))
        return ob

    def collar_top(self, name, z_at):
        """The upper collar (no bar) as a column's top, its bottom at z_at."""
        c0 = LAMP['collar_bar'][0]
        cb = self.band(c0, 2.97, name)
        xform(cb, lambda co: np.column_stack([co[:, 0] * S_COL, co[:, 1] * S_COL, (co[:, 2] - c0) * S_COL + z_at]))
        return cb

    def head(self, name, finial=True):
        """(static cap: roof, finial, inner stem) and (moving cage), both in the post frame (foot origin)."""
        h0, h1 = LAMP['head']
        ce = self.ce
        inhead = (ce[:, 2] >= h0) & (ce[:, 2] <= h1 + 0.01)
        r = np.hypot(ce[:, 0], ce[:, 1])
        burner = inhead & (r < 0.075) & (ce[:, 2] > 3.20) & (ce[:, 2] < 3.60)      # the vase-shaped burner and its stem
        # stage 2: the burner's top collar (a ring r 0.06-0.12 standing on the cage's top plate, z 3.535-3.589: the
        # fragment stage 1 left inside pk_lantern_a, and inside pk_lantern_b, the same cage turned) goes with it; the
        # plate itself (z >= 3.589) and the frame (r >= 0.20 at that height) stay
        burner |= inhead & (r >= 0.055) & (r < 0.125) & (ce[:, 2] > 3.53) & (ce[:, 2] < 3.589)
        stem = inhead & (r < LAMP['stem_r']) & ~burner & (ce[:, 2] < LAMP['roof'])
        roof = inhead & (ce[:, 2] >= LAMP['roof'])
        if not finial:
            roof &= ce[:, 2] < LAMP['finial_base']
        cage = inhead & (ce[:, 2] < LAMP['roof']) & ~stem & ~burner
        cap = keep_faces(self.src, roof | stem, name + '_cap')
        lan = keep_faces(self.src, cage, name + '_cage')
        f = lambda co: np.column_stack([co[:, 0] * self.s_head, co[:, 1] * self.s_head, self.head_z(co[:, 2])])
        xform(cap, f)
        xform(lan, f)
        return cap, lan, int(burner.sum())


C_POST = None   # filled from the table (shapes.post)


def arm_bell(src_bell, name):
    """The bell bracket without its bell: (object, piece frame)."""
    ce, _, _ = bl.face_arrays(src_bell)
    return keep_faces(src_bell, ~bell_mask(ce), name)


# Stage 2 (brief play_line_kit_engine, item 1): the bell from verdigris to an old dark bronze, by code. The bell gets a
# material and a base colour image of its own (the gallows' arms keep the bracket's texture); every pixel's luminance
# is laid on a dark bronze ramp, and a little of the original hue's departure from grey stays (a trace of patina in
# the hollows). The image is sRGB as stored (Blender's pixels of a byte image are the file's values / 255).
BRONZE_LO = np.array([0.055, 0.041, 0.028], np.float32)     # the ramp's dark end (sRGB)
BRONZE_HI = np.array([0.50, 0.37, 0.22], np.float32)       # its bright end, a worn edge
PATINA_KEEP = 0.12


def bronze_pixels(px):
    """px: (h, w, 4) sRGB floats. Returns the recoloured copy (alpha kept)."""
    rgb = px[..., :3]
    lum = rgb[..., 0] * 0.2126 + rgb[..., 1] * 0.7152 + rgb[..., 2] * 0.0722
    t = np.clip(lum / max(float(np.percentile(lum, 98)), 1e-3), 0.0, 1.0) ** 1.6
    out = px.copy()
    grey = lum[..., None]
    out[..., :3] = np.clip(BRONZE_LO + (BRONZE_HI - BRONZE_LO) * t[..., None] + PATINA_KEEP * (rgb - grey), 0.0, 1.0)
    return out


def darken_bell(ob):
    """Give ob (the bell) its own material and base colour image, recoloured to dark bronze. Returns a note."""
    img = bl.base_image(ob)
    if img is None:
        return 'verdigris bronze as generated (no base colour image found: not darkened)'
    mat = ob.data.materials[0].copy()
    mat.name = 'pk_bell_bronze'
    ob.data.materials[0] = mat
    own = img.copy()
    own.name = 'pk_bell_bronze_base'
    for n in mat.node_tree.nodes:
        if n.type == 'TEX_IMAGE' and n.image == img:
            n.image = own
    px = bl.image_pixels(own)
    before = px[..., :3].reshape(-1, 3).mean(0)
    out = bronze_pixels(px)
    own.pixels.foreach_set(out.ravel())
    own.update()
    own.pack()
    after = out[..., :3].reshape(-1, 3).mean(0)
    return ('darkened by code from verdigris (mean sRGB %.2f %.2f %.2f) to an old dark bronze (%.2f %.2f %.2f)'
            % (before[0], before[1], before[2], after[0], after[1], after[2]))


def bell_mask(ce):
    dx = ce[:, 0] - BELLB['axis_x']
    body = (ce[:, 2] < 0.405) & (np.abs(dx) < 0.125)
    link = (ce[:, 2] >= 0.405) & (ce[:, 2] < BELLB['hang_z']) & (np.abs(dx) < 0.035)
    return body | link


def sign_masks(ce):
    wall = ce[:, 0] > 0.40
    board = (ce[:, 2] < SIGNP['board_top']) & ~wall
    near = (np.abs(ce[:, 0] - SIGNP['chain_x'][0]) < 0.025) | (np.abs(ce[:, 0] - SIGNP['chain_x'][1]) < 0.025)
    chains = (ce[:, 2] >= SIGNP['board_top']) & (ce[:, 2] < SIGNP['chain_top']) & near
    return board, chains


def wla_masks(src):
    ce, _, _ = bl.face_arrays(src)
    a = bl.face_albedo(src)
    lum = a.mean(1)
    sat = a.max(1) - a.min(1)
    lx0, lx1 = WLA['lantern_x']
    lantern = (ce[:, 0] > lx0) & (ce[:, 0] < lx1) & (ce[:, 2] < WLA['lantern_top'])
    panes = lantern & (lum > 0.5) & (sat < 0.1)
    plate = (ce[:, 0] < -0.37) & (lum > 0.55)
    return lantern, panes, plate


def place_arm(ob, wall_x, bar_z, tip_x, s, at_x, at_z, mirror):
    """Scale an arm by s about its wall post, mirror it so it points +x if asked, put its wall post centre at
    at_x and its bar at at_z."""
    def f(co):
        out = co.copy()
        x = (co[:, 0] - wall_x) * s
        out[:, 0] = (-x if mirror else x) + at_x
        out[:, 1] = co[:, 1] * s
        out[:, 2] = (co[:, 2] - bar_z) * s + at_z
        return out
    xform(ob, f)


# ------------------------------------------------------------------------------------------------
def measure_post(ob_static, lan, pivot_z, full):
    co = bl.coords(ob_static)
    m = (np.abs(co[:, 0]) > 0.2) & (co[:, 2] > 1.0) & (co[:, 2] < 1.8) & (np.abs(co[:, 1]) < 0.06)
    bar = float(co[m, 2].mean()) if m.sum() else None
    out = dict(bar=[0.0, round(bar, 3)] if bar else None)
    lc = bl.coords(lan)
    out['port'] = [round(float((lc[:, 0].min() + lc[:, 0].max()) / 2), 3), round(float((lc[:, 2].min() + lc[:, 2].max()) / 2 + pivot_z), 3)]
    out['lantern_box'] = [round(float(v), 3) for v in (lc[:, 0].min(), lc[:, 2].min() + pivot_z, lc[:, 0].max(), lc[:, 2].max() + pivot_z)]
    if full:
        top = co[co[:, 2] > co[:, 2].max() - 0.005]
        out['crown'] = [round(float(top[:, 0].mean()), 3), round(float(co[:, 2].max()), 3)]
        arm = co[(co[:, 0] > 0.25) & (co[:, 2] > 1.6) & (co[:, 2] < 2.5)]
        if len(arm):
            out['bracket_tip'] = [round(float(arm[:, 0].max()), 3), round(float(np.median(arm[arm[:, 0] > arm[:, 0].max() - 0.06, 2])), 3)]
    return out


def tag(ob, **kw):
    for k, v in kw.items():
        ob[k] = json.dumps(v) if not isinstance(v, (int, float, str)) else v


def seeded_pick(key, n):
    h = hashlib.sha256((SEED + ':' + key).encode()).digest()
    return h[0] % n


# ------------------------------------------------------------------------------------------------
def build():
    global C_POST
    bpy = bl.bpy_()
    from mathutils import Matrix
    table = C.load_json(C.TABLE_JSON)
    C_POST = table['shapes']['post']
    bl.reset()
    kitcol = bpy.data.collections.new('kit')
    bpy.context.scene.collection.children.link(kitcol)
    assets = {}

    def done(ob, aid, kind, sources, pivot, rule, fitted, moving=False, note=''):
        for c in list(ob.users_collection):
            c.objects.unlink(ob)
        kitcol.objects.link(ob)
        ob.name = aid
        co = bl.coords(ob)
        lo, hi = co.min(0), co.max(0)
        assets[aid] = dict(asset=aid, kind=kind, moving=moving, sources=sources, pivot=pivot,
                           size=[round(float(v), 3) for v in (hi - lo)], bbox=[[round(float(v), 3) for v in lo], [round(float(v), 3) for v in hi]],
                           rule=rule, fitted=fitted, tris_full=bl.tris(ob), note=note)
        print('asset', aid, assets[aid]['size'], 'tris', assets[aid]['tris_full'], flush=True)

    lamp = Lamp()
    src_bell = load_true(BELLB['pid'], 'h', BELLB['h'], 'src_bell')
    src_sign = load_true(SIGNP['pid'], 'w', SIGNP['w'], 'src_sign')
    src_wla = load_true(WLA['pid'], 'w', WLA['w'], 'src_wla')
    src_boll = load_true(BOLL['pid'], 'h', BOLL['h'], 'src_boll')

    rule_full = dict(bar=[0.0, C_POST['bar']], port=[0.0, C_POST['port']], crown=[0.0, C_POST['crown']], bracket=C_POST['bracket'])
    rule_plain = dict(bar=[0.0, C_POST['bar']], port=[0.0, C_POST['port']])
    piv = C_POST['lantern_pivot']
    lantern_z0 = lamp.head_z(LAMP['head'][0])

    # --- the lanterns (moving, origin at the pivot) ---------------------------------------------------
    for v, yaw in (('a', 0), ('b', 90)):
        cap, cage, nburn = lamp.head('tmp_head_' + v)
        bpy.data.objects.remove(cap, do_unlink=True)
        xform(cage, lambda co, yaw=yaw: rot_z(co, yaw) - np.array([0.0, 0.0, piv], np.float32))
        lc = bl.coords(cage)
        done(cage, 'pk_lantern_' + v, 'lantern', ['env_lamp_post'], [0.0, piv],
             dict(port=[0.0, C_POST['port'] - piv]),
             dict(port=[round(float((lc[:, 0].min() + lc[:, 0].max()) / 2), 3), round(float((lc[:, 2].min() + lc[:, 2].max()) / 2), 3)]),
             moving=True, note='the lamp post head\'s cage (frame and struts), its burner (%d faces) cut away; hung at the '
                               'rule\'s pivot; roof and finial stay on the post' % nburn)

    # --- the posts -------------------------------------------------------------------------------
    arm_src = {}
    arm_src['A'] = arm_bell(src_bell, 'arm_bell_src')
    b, ch = sign_masks(bl.face_arrays(src_sign)[0])
    arm_src['B'] = keep_faces(src_sign, ~(b | ch), 'arm_sign_src')
    lm, pm, plate = wla_masks(src_wla)
    arm_src['C'] = keep_faces(src_wla, ~(lm | plate), 'arm_wla_src')
    arm_geo = {'A': (BELLB['wall_x'], BELLB['bar_z'], -0.15, 'env_bell_bracket'),
               'B': (SIGNP['wall_x'], SIGNP['bar_z'], -0.45, 'env_shop_sign'),
               'C': (WLA['wall_x'], WLA['bar_z'], WLA['tip_x'], 'env_wall_lantern_arm')}
    bx, bz = C_POST['bracket']
    stem_top = lantern_z0 + 0.02
    variants = [('a', 0, 'A', 0.0), ('b', 90, 'B', 0.5), ('c', 180, 'C', 1.0)]
    for v, yaw, arm, phase in variants:
        col = lamp.column('pk_post_full_' + v, stem_top, yaw, True, phase)
        cap, cage, _ = lamp.head('tmp_h', finial=True)
        bpy.data.objects.remove(cage, do_unlink=True)
        if yaw:
            xform(cap, lambda co, yaw=yaw: rot_z(co, yaw))
        wall_x, bar_z, tip_x, apid = arm_geo[arm]
        a = bl.duplicate(arm_src[arm], 'arm_' + v)
        mirror = tip_x < wall_x            # every arm must point +x
        s = (bx + 0.02 - 0.06) / abs(tip_x - wall_x)
        place_arm(a, wall_x, bar_z, tip_x, s, 0.06, bz, mirror)
        if mirror:
            # mirrored geometry: flip faces
            import bmesh
            bm = bmesh.new(); bm.from_mesh(a.data); bmesh.ops.reverse_faces(bm, faces=bm.faces[:]); bm.to_mesh(a.data); bm.free()
        ob = join([col, cap, a], 'pk_post_full_' + v)
        lan = bpy.data.objects['pk_lantern_a']
        fitted = measure_post(ob, lan, piv, True)
        done(ob, 'pk_post_full_' + v, 'lamp_post', ['env_lamp_post', apid], [0.0, 0.0], rule_full, fitted,
             note='column turned %d deg, shaft cut at phase %.1f, arm from %s scaled %.2f' % (yaw, phase, apid, s))
    for v, yaw, phase in (('a', 270, 0.3), ('b', 90, 0.8)):
        col = lamp.column('pk_post_plain_' + v, stem_top, yaw, True, phase)
        cap, cage, _ = lamp.head('tmp_h', finial=False)
        bpy.data.objects.remove(cage, do_unlink=True)
        if yaw:
            xform(cap, lambda co, yaw=yaw: rot_z(co, yaw))
        ob = join([col, cap], 'pk_post_plain_' + v)
        fitted = measure_post(ob, bpy.data.objects['pk_lantern_a'], piv, False)
        done(ob, 'pk_post_plain_' + v, 'lamp_post_plain', ['env_lamp_post'], [0.0, 0.0], rule_plain, fitted,
             note='no finial (no crown point) and no arm (no bracket point); column turned %d deg' % yaw)

    # --- bollards -----------------------------------------------------------------------------------
    hb = table['shapes']['bollard']['h']
    for v, yaw in (('a', 0), ('b', 150), ('c', -100)):
        ob = bl.duplicate(src_boll, 'pk_bollard_' + v)
        s = hb / BOLL['h']
        xform(ob, lambda co, s=s, yaw=yaw: rot_z(co * s, yaw))
        co = bl.coords(ob)
        done(ob, 'pk_bollard_' + v, 'bollard', ['env_bollard_chain'], [0.0, 0.0], dict(cap=[0.0, hb]),
             dict(cap=[round(float(co[co[:, 2] > co[:, 2].max() - 0.01, 0].mean()), 3), round(float(co[:, 2].max()), 3)]),
             note='the piece at %.3f (0.60 m), turned %d deg' % (s, yaw))

    # --- bells: the moving bell (one asset) and a gallows per bell ------------------------------------
    bshape = table['shapes']['bell']
    s_bell = bshape['pivot_above'] / (BELLB['hang_z'] - BELLB['bell_mid'])
    ce_b, _, _ = bl.face_arrays(src_bell)
    bell = keep_faces(src_bell, bell_mask(ce_b), 'pk_bell')
    xform(bell, lambda co: np.column_stack([(co[:, 0] - BELLB['axis_x']) * s_bell, co[:, 1] * s_bell, (co[:, 2] - BELLB['hang_z']) * s_bell]))
    bronze = darken_bell(bell)
    done(bell, 'pk_bell', 'bell', ['env_bell_bracket'], [0.0, 0.0], dict(bell=[0.0, -bshape['pivot_above']]),
         dict(bell=[0.0, round(float((BELLB['bell_mid'] - BELLB['hang_z']) * s_bell), 3)],
              mouth_y=round(float((0.22 - BELLB['hang_z']) * s_bell), 3), width=round(float(0.214 * s_bell), 3)),
         moving=True, note='bell, clapper, pull chain and ring and the hanger link, at %.2f; %s' % (s_bell, bronze))
    for t in table['things']:
        if t['kind'] != 'bell':
            continue
        off = -t['rule']['bell'][0]                     # bell x - post x
        pivot_rel = t['moving'][0]['pivot'][1]           # above the lane
        arm_z = pivot_rel + (BELLB['bar_z'] - BELLB['hang_z']) * s_bell
        col = lamp.column('g_' + t['id'], arm_z + 0.12, seeded_pick(t['id'], 4) * 90, False, 0.4)
        top = lamp.collar_top('g_top_' + t['id'], arm_z + 0.10)
        a = bl.duplicate(arm_src['A'], 'g_arm_' + t['id'])
        natural = (BELLB['wall_x'] - BELLB['axis_x']) * s_bell     # wall post to the bell's axis
        reach = abs(off) - 0.06                                    # the wall post sits on the column's face
        extra = max(0.0, (reach - natural) / s_bell)
        xform(a, lambda co, extra=extra: stretch_x(co, BELLB['stretch'][0], BELLB['stretch'][1], extra))
        place_arm(a, BELLB['wall_x'], BELLB['bar_z'], -0.15, s_bell, 0.0, arm_z, False)
        xform(a, lambda co: co + np.array([-0.06, 0.0, 0.0], np.float32))   # wall post on the column's west face
        if off < 0:          # the bell is east of the post: mirror the arm
            mirror_x(a)
        ob = join([col, top, a], 'pk_gallows_' + t['id'])
        co = bl.coords(ob)
        hook = co[(co[:, 2] > arm_z - 0.05) & (co[:, 2] < arm_z + 0.05)]
        tipx = float(hook[:, 0].min() if off > 0 else hook[:, 0].max())
        done(ob, 'pk_gallows_' + t['id'], 'bell_gallows', ['env_lamp_post', 'env_bell_bracket'], [0.0, 0.0],
             dict(bell_pivot=[-off, pivot_rel]), dict(arm_bar=[round(-off, 3), round(arm_z, 3)], arm_tip_x=round(tipx, 3)),
             note='post %.2f m %s of the bell; the bracket\'s straight bar lengthened by %.2f m' % (abs(off), 'east' if off > 0 else 'west', extra * s_bell))

    # --- signs: a board per sign (moving) and a post per sign --------------------------------------
    sshape = table['shapes']['sign']
    s_sign = 0.75
    ce_s, _, _ = bl.face_arrays(src_sign)
    bmask, cmask = sign_masks(ce_s)
    chain_len = (SIGNP['chain_top'] - SIGNP['board_top']) * s_sign
    for t in table['things']:
        if t['kind'] != 'sign':
            continue
        pivot_rel = t['moving'][0]['pivot'][1]
        board_rel = t['rule']['board'][1]
        need = pivot_rel - board_rel                           # pivot to the board's centre
        natural = (SIGNP['chain_top'] - SIGNP['board_mid']) * s_sign
        extra = max(0.0, need - natural)
        bd = keep_faces(src_sign, bmask, 'sb_' + t['id'])
        xform(bd, lambda co: np.column_stack([(co[:, 0] - SIGNP['board_cx']) * s_sign, co[:, 1] * s_sign,
                                              (co[:, 2] - SIGNP['chain_top']) * s_sign - extra]))
        parts = [bd]
        n = int(math.ceil(extra / chain_len)) + 1
        k = (extra + chain_len) / (n * chain_len)
        for j in range(n):
            c = keep_faces(src_sign, cmask, 'sc_%s_%d' % (t['id'], j))
            xform(c, lambda co, j=j: np.column_stack([(co[:, 0] - SIGNP['board_cx']) * s_sign, co[:, 1] * s_sign,
                                                      ((co[:, 2] - SIGNP['chain_top']) * s_sign) * k - j * chain_len * k]))
            parts.append(c)
        ob = join(parts, 'pk_board_' + t['id'])
        co = bl.coords(ob)
        bco = co[co[:, 2] < -extra - (SIGNP['chain_top'] - SIGNP['board_top']) * s_sign + 0.01]
        done(ob, 'pk_board_' + t['id'], 'sign_board', ['env_shop_sign'], [0.0, 0.0], dict(board=[0.0, -need]),
             dict(board=[round(float((bco[:, 0].min() + bco[:, 0].max()) / 2), 3), round(float((bco[:, 2].min() + bco[:, 2].max()) / 2), 3)],
                  board_size=[round(float(bco[:, 0].max() - bco[:, 0].min()), 3), round(float(bco[:, 2].max() - bco[:, 2].min()), 3)]),
             moving=True, note='board at %.2f; its two chains lengthened to %.2f m by %d copies of the piece\'s own chain' % (s_sign, extra + chain_len, n))
    # posts for the signs. sign_1 and sign_2 (x 72.2 / 73.7) share one post between them at x 72.95, as the lab's
    # own comment has it, with the shop sign's arm both ways (its straight bar lengthened): one post for two signs
    # keeps x 70.5 - 72 from becoming a fence (post 6, the high bell's post at 71.2). sign_3 and sign_4 each get a
    # post 0.40 m from the board's centre: west of sign_3 (clear of bollard 6), east of sign_4 (clear of the lane
    # bell's post at 79.4).
    sign_posts = []
    signs = {t['id']: t for t in table['things'] if t['kind'] == 'sign'}
    wall_off = (SIGNP['wall_x'] - SIGNP['board_cx']) * s_sign
    groups = [('pair_1_2', ['sign_1', 'sign_2'], None), ('sign_3', ['sign_3'], -1), ('sign_4', ['sign_4'], 1)]
    for gid, ids, side in groups:
        ts = [signs[i] for i in ids]
        pivot_rel = ts[0]['moving'][0]['pivot'][1]
        arm_z = pivot_rel + (SIGNP['bar_z'] - SIGNP['chain_top']) * s_sign
        if side is None:
            post_x = round(0.5 * (ts[0]['at_x'] + ts[1]['at_x']), 3)
        else:
            post_x = round(ts[0]['at_x'] + side * (wall_off + 0.05), 3)
        col = lamp.column('sg_' + gid, arm_z + 0.14, seeded_pick(gid + 'y', 4) * 90, False, 0.6)
        top = lamp.collar_top('sg_top_' + gid, arm_z + 0.12)
        parts = [col, top]
        rule = {}
        stretched = []
        for t in ts:
            dx = t['at_x'] - post_x                     # the board's pivot relative to the post
            a = bl.duplicate(arm_src['B'], 'sg_arm_' + t['id'])
            extra = max(0.0, (abs(dx) - 0.05) / s_sign - (SIGNP['wall_x'] - SIGNP['board_cx']))
            if extra > 0:
                xform(a, lambda co, e=extra: stretch_x(co, SIGNP['stretch'][0], SIGNP['stretch'][1], e))
            place_arm(a, SIGNP['wall_x'], SIGNP['bar_z'], -0.45, s_sign, 0.0, arm_z, False)
            xform(a, lambda co: co + np.array([-0.05, 0.0, 0.0], np.float32))
            if dx > 0:
                mirror_x(a)
            parts.append(a)
            rule[t['id'] + '.board_pivot'] = [round(dx, 3), pivot_rel]
            stretched.append(round(extra * s_sign, 3))
            sign_posts.append(dict(id=t['id'], post_x=post_x, asset='pk_signpost_' + gid))
        ob = join(parts, 'pk_signpost_' + gid)
        done(ob, 'pk_signpost_' + gid, 'sign_post', ['env_lamp_post', 'env_shop_sign'], [0.0, 0.0], rule,
             dict(arm_bar=[0.0, round(arm_z, 3)]),
             note='post at x %.2f carrying %s; the shop sign\'s arm at %.2f, its straight bar lengthened by %s m'
                  % (post_x, ' and '.join(ids), s_sign, stretched))

    # --- door lamps (zone 3 dressing, no rule point) ----------------------------------------------------
    lm, pm, plate = wla_masks(src_wla)
    whole = keep_faces(src_wla, ~(pm | plate), 'dl_arm')
    npanes = int(pm.sum())
    for v, mir in (('a', False), ('b', True)):
        col = lamp.column('dl_col_' + v, 2.30, 90 if mir else 0, False, 0.2)
        top = lamp.collar_top('dl_top_' + v, 2.28)
        a = bl.duplicate(whole, 'dl_arm_' + v)
        s = 0.8 / 0.8
        place_arm(a, WLA['wall_x'], WLA['bar_z'], WLA['tip_x'], 0.75, 0.06, 2.25, False)
        if mir:
            mirror_x(a)
        ob = join([col, top, a], 'pk_door_lamp_' + v)
        done(ob, 'pk_door_lamp_' + v, 'door_lamp_post', ['env_lamp_post', 'env_wall_lantern_arm'], [0.0, 0.0], {}, {},
             note='zone 3 dressing (no strike point): column with the wall lantern arm at 0.75; its white panes (%d faces) cut' % npanes)
    for o in list(bpy.data.objects):
        if o.name not in assets:
            bpy.data.objects.remove(o, do_unlink=True)
    for img in bpy.data.images:
        if img.source == 'FILE' and not img.packed_file:
            img.pack()
    os.makedirs(C.CACHE, exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(C.CACHE, 'kit.blend'), compress=False)
    C.save_json(C.FIT_JSON, dict(assets=assets, sign_posts=sign_posts, s_bell=s_bell, s_sign=s_sign, s_head=lamp.s_head, s_col=S_COL))
    print('wrote kit.blend and fit.json:', len(assets), 'assets')


if __name__ == '__main__':
    build()
