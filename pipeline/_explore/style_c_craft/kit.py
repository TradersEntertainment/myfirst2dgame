"""SUNTURN style C - craft kit: bmesh primitives, per-asset painted swatch atlas, glTF-safe materials.

Design rule that makes the look survive export: **the scene renders with exactly the materials that
are exported** - one baked base-colour atlas per asset (painted in numpy per part, with gradient,
contact dirt, fibres and stitches), plain Principled factors (roughness, sheen), emissive factors,
alpha-mask foliage. No vertex colours, no procedural shader nodes anywhere in the scene.
"""
import math
import os
import bpy
import bmesh
import numpy as np
from mathutils import Matrix, Vector, Euler, noise
from PIL import Image

import texgen as T

SCRATCH = '/tmp/sunturn-style-c_craft'
TEXDIR = os.path.join(SCRATCH, 'tex')
os.makedirs(TEXDIR, exist_ok=True)

# ------------------------------------------------------------------ transforms

def M(loc=(0, 0, 0), rot=(0, 0, 0), scale=(1, 1, 1)):
    if not hasattr(scale, '__len__'):
        scale = (scale, scale, scale)
    return Matrix.LocRotScale(Vector(loc), Euler([math.radians(a) for a in rot]), Vector(scale))


def xform(bm, mat):
    bmesh.ops.transform(bm, matrix=mat, verts=bm.verts)
    return bm

# ------------------------------------------------------------------ primitives (all return bmesh)

def box(sx, sy, sz, bevel=0.04, seg=2, base=True):
    """Box sx*sy*sz. base=True puts the bottom at z=0, else centred."""
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    xform(bm, Matrix.Diagonal((sx, sy, sz, 1)))
    if bevel > 0:
        b = min(bevel, 0.45 * min(sx, sy, sz))
        bmesh.ops.bevel(bm, geom=list(bm.edges) + list(bm.verts), offset=b, segments=seg,
                        affect='EDGES', profile=0.5, clamp_overlap=True)
    if base:
        xform(bm, Matrix.Translation((0, 0, sz / 2)))
    return bm


def sphere(r, u=16, v=10, scale=(1, 1, 1)):
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=u, v_segments=v, radius=r)
    xform(bm, Matrix.Diagonal((*scale, 1)))
    return bm


def ico(r, sub=2, scale=(1, 1, 1)):
    bm = bmesh.new()
    bmesh.ops.create_icosphere(bm, subdivisions=sub, radius=r)
    xform(bm, Matrix.Diagonal((*scale, 1)))
    return bm


def lathe(profile, seg=16, cap_bottom=True, cap_top=True, phase=0.0):
    """profile: list of (radius, z) bottom -> top. Returns closed solid of revolution."""
    bm = bmesh.new()
    rings = []
    for (r, z) in profile:
        ring = []
        for i in range(seg):
            a = 2 * math.pi * i / seg + phase
            ring.append(bm.verts.new((r * math.cos(a), r * math.sin(a), z)))
        rings.append(ring)
    for k in range(len(rings) - 1):
        a, b = rings[k], rings[k + 1]
        for i in range(seg):
            j = (i + 1) % seg
            bm.faces.new((a[i], a[j], b[j], b[i]))
    if cap_bottom and profile[0][0] > 1e-4:
        bm.faces.new(list(reversed(rings[0])))
    if cap_top and profile[-1][0] > 1e-4:
        bm.faces.new(rings[-1])
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
    bm.normal_update()
    return bm


def cyl(r1, r2, h, seg=12, bevel=0.0):
    if bevel > 0:
        b = min(bevel, 0.4 * min(r1, r2, h / 2))
        prof = [(r1 - b, 0), (r1 - b * 0.3, b * 0.3), (r1, b), (r2, h - b), (r2 - b * 0.3, h - b * 0.3), (r2 - b, h)]
    else:
        prof = [(r1, 0), (r2, h)]
    return lathe(prof, seg)


def tube(points, radii, seg=8, cap=True):
    """Swept tube through 3D points with per-point radius; writes its own 0..1 UVs (u around, v along)."""
    bm = bmesh.new()
    uv = bm.loops.layers.uv.new('UVMap')
    pts = [Vector([float(c) for c in p]) for p in points]
    rings = []
    prev_n = None
    L = [0.0]
    for i in range(1, len(pts)):
        L.append(L[-1] + (pts[i] - pts[i - 1]).length)
    for i, p in enumerate(pts):
        t = (pts[min(i + 1, len(pts) - 1)] - pts[max(i - 1, 0)]).normalized()
        if prev_n is None:
            ref = Vector((0, 0, 1)) if abs(t.z) < 0.9 else Vector((1, 0, 0))
            n = t.cross(ref).normalized()
        else:
            n = (prev_n - t * prev_n.dot(t)).normalized()
        prev_n = n
        b = t.cross(n)
        ring = []
        for k in range(seg):
            a = 2 * math.pi * k / seg
            ring.append(bm.verts.new(p + float(radii[i]) * (math.cos(a) * n + math.sin(a) * b)))
        rings.append(ring)
    tot = L[-1] if L[-1] > 0 else 1
    for i in range(len(rings) - 1):
        for k in range(seg):
            k2 = (k + 1) % seg
            f = bm.faces.new((rings[i][k], rings[i][k2], rings[i + 1][k2], rings[i + 1][k]))
            us = [abs((k / seg) * 2 - 1), abs((((k + 1) / seg) if k2 else 1.0) * 2 - 1)]
            vals = [(us[0], L[i] / tot), (us[1], L[i] / tot), (us[1], L[i + 1] / tot), (us[0], L[i + 1] / tot)]
            for l, (u, v) in zip(f.loops, vals):
                l[uv].uv = (u, v)
    if cap:
        f = bm.faces.new(list(reversed(rings[0])))
        for l in f.loops: l[uv].uv = (0.5, 0.01)
        f = bm.faces.new(rings[-1])
        for l in f.loops: l[uv].uv = (0.5, 0.99)
    bm.normal_update()
    return bm


def extrude_poly(poly, thickness, bevel=0.03, seg=2):
    """2D polygon in the XZ plane (front view), extruded along +Y by thickness, front face at y=0."""
    bm = bmesh.new()
    vs = [bm.verts.new((x, 0, z)) for (x, z) in poly]
    f = bm.faces.new(vs)
    bm.normal_update()
    if f.normal.y > 0:
        f.normal_flip()
    r = bmesh.ops.extrude_face_region(bm, geom=[f])
    nv = [e for e in r['geom'] if isinstance(e, bmesh.types.BMVert)]
    bmesh.ops.translate(bm, vec=(0, thickness, 0), verts=nv)
    bm.normal_update()
    if bevel > 0:
        bmesh.ops.bevel(bm, geom=list(bm.edges), offset=bevel, segments=seg, affect='EDGES',
                        profile=0.5, clamp_overlap=True)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    return bm


def wonk(bm, amp=0.03, scale=1.0, seed=0, lean=(0, 0), taper=0.0, zref=None):
    """Hand-made irregularity: low-frequency noise + slight lean + taper."""
    off = Vector((seed * 13.1, seed * 7.7, seed * 3.3))
    zs = [v.co.z for v in bm.verts] or [0]
    z0, z1 = min(zs), max(zs)
    h = max(z1 - z0, 1e-6)
    for v in bm.verts:
        d = noise.noise_vector(v.co / scale + off)
        t = (v.co.z - z0) / h
        v.co += Vector(d) * amp
        v.co.x += lean[0] * t * h
        v.co.y += lean[1] * t * h
        if taper:
            s = 1 - taper * t
            v.co.x *= s
            v.co.y *= s
    bm.normal_update()
    return bm

# ------------------------------------------------------------------ painted UV projections

def _bbox(bm):
    xs = [v.co.x for v in bm.verts]; ys = [v.co.y for v in bm.verts]; zs = [v.co.z for v in bm.verts]
    return (min(xs), min(ys), min(zs)), (max(xs) - min(xs) or 1, max(ys) - min(ys) or 1, max(zs) - min(zs) or 1)


def project_uv(bm, mode='box', top_band=(0.86, 0.97), axis_center=None):
    """Write 0..1 'part' UVs. v follows height so painted gradients (top light, base dirt) land right."""
    uv = bm.loops.layers.uv.verify()
    (x0, y0, z0), (dx, dy, dz) = _bbox(bm)
    cx = x0 + dx / 2 if axis_center is None else axis_center[0]
    cy = y0 + dy / 2 if axis_center is None else axis_center[1]
    tb0, tb1 = top_band
    for f in bm.faces:
        n = f.normal
        ax = max(range(3), key=lambda i: abs(n[i]))
        for l in f.loops:
            c = l.vert.co
            if mode == 'box':
                if ax == 2:
                    u = (c.x - x0) / dx
                    v = tb0 + (tb1 - tb0) * (c.y - y0) / dy if n.z > 0 else 0.02 + 0.05 * (c.y - y0) / dy
                elif ax == 0:
                    u = (c.y - y0) / dy if n.x > 0 else 1 - (c.y - y0) / dy
                    v = (c.z - z0) / dz
                else:
                    u = (c.x - x0) / dx if n.y < 0 else 1 - (c.x - x0) / dx
                    v = (c.z - z0) / dz
            elif mode == 'cyl':
                u = abs(math.atan2(c.y - cy, c.x - cx)) / math.pi
                v = (c.z - z0) / dz
                if ax == 2 and abs(n.z) > 0.92:
                    u = (c.x - x0) / dx
                    v = tb0 + (tb1 - tb0) * (c.y - y0) / dy if n.z > 0 else 0.03
            elif mode == 'front':
                u = (c.x - x0) / dx
                v = (c.z - z0) / dz
            elif mode == 'top':
                u = (c.x - x0) / dx
                v = (c.y - y0) / dy
            else:
                raise ValueError(mode)
            l[uv].uv = (min(max(u, 0.0), 1.0), min(max(v, 0.0), 1.0))
    return bm


def mark_sharp(bm, angle=38):
    lim = math.radians(angle)
    for f in bm.faces:
        f.smooth = True
    for e in bm.edges:
        if len(e.link_faces) == 2:
            e.smooth = e.calc_face_angle(0) < lim
        else:
            e.smooth = False

# ------------------------------------------------------------------ images

_img_cache = {}


def save_image(name, arr, fmt='JPEG'):
    """Write a texture to disk (JPEG for opaque sRGB base colour, PNG when alpha) and load it."""
    ext = '.jpg' if fmt == 'JPEG' else '.png'
    path = os.path.join(TEXDIR, name + ext)
    a = T.to_uint8(arr)
    if fmt == 'JPEG':
        Image.fromarray(a[..., :3]).save(path, quality=92)
    else:
        Image.fromarray(a).save(path)
    img = bpy.data.images.load(path, check_existing=False)
    img.name = name
    return img


def leaf_atlas(name, palettes, seed=0, size=1024, grid=4, shape='round', flowers=0):
    """grid x grid leaf-cluster sprites; row r uses palettes[r % len(palettes)] (dark -> light rows)."""
    if name in _img_cache:
        return _img_cache[name]
    c = size // grid
    out = np.zeros((size, size, 4), np.float32)
    for r in range(grid):
        for k in range(grid):
            pal = palettes[r % len(palettes)]
            fl = flowers if (k == grid - 1 and flowers) else 0
            spr = T.leaf_sprite(c, pal, seed + r * 31 + k, n_leaves=10, shape=shape, flowers=fl)
            out[r * c:(r + 1) * c, k * c:(k + 1) * c] = spr
    # bleed colour into transparent texels so mip/filtering does not halo dark
    a = out[..., 3:4]
    col = out[..., :3]
    from scipy import ndimage as ndi
    w = ndi.gaussian_filter(a[..., 0], 6) + 1e-4
    bleed = np.stack([ndi.gaussian_filter(col[..., i] * a[..., 0], 6) / w for i in range(3)], -1)
    out[..., :3] = np.where(a > 0.5, col, bleed)
    img = save_image(name, out, 'PNG')
    _img_cache[name] = img
    return img


def leaf_cell_uv(row, col, grid=4):
    s = 1.0 / grid
    u0, v1 = col * s, 1 - row * s
    return [(u0, v1 - s), (u0 + s, v1 - s), (u0 + s, v1), (u0, v1)]

# ------------------------------------------------------------------ materials (glTF-safe)


def _principled(mat):
    nt = mat.node_tree
    return nt.nodes['Principled BSDF'], nt


def mat_opaque(name, img=None, color=(0.8, 0.8, 0.8), rough=0.82, sheen=0.0, sheen_rough=0.5,
               metallic=0.0, spec=0.35, vocab='opaque'):
    m = bpy.data.materials.new(name)
    p, nt = _principled(m)
    if img is not None:
        t = nt.nodes.new('ShaderNodeTexImage'); t.image = img; t.interpolation = 'Linear'
        t.location = (-400, 200)
        nt.links.new(t.outputs['Color'], p.inputs['Base Color'])
    else:
        p.inputs['Base Color'].default_value = (*color, 1)
    p.inputs['Roughness'].default_value = rough
    p.inputs['Metallic'].default_value = metallic
    p.inputs['Specular IOR Level'].default_value = spec
    if sheen > 0:
        p.inputs['Sheen Weight'].default_value = sheen
        p.inputs['Sheen Roughness'].default_value = sheen_rough
        p.inputs['Sheen Tint'].default_value = (1, 1, 1, 1)
    m['vocab'] = vocab
    return m


def mat_emit(name, color, strength, base=(0.9, 0.7, 0.4), vocab='emit_lamp', img=None):
    m = bpy.data.materials.new(name)
    p, nt = _principled(m)
    p.inputs['Base Color'].default_value = (*base, 1)
    p.inputs['Roughness'].default_value = 0.4
    p.inputs['Emission Color'].default_value = (*color, 1)
    p.inputs['Emission Strength'].default_value = strength
    if img is not None:
        t = nt.nodes.new('ShaderNodeTexImage'); t.image = img
        nt.links.new(t.outputs['Color'], p.inputs['Base Color'])
        nt.links.new(t.outputs['Color'], p.inputs['Emission Color'])
    m['vocab'] = vocab
    m['emit_base'] = strength
    return m


def mat_foliage(name, img, rough=0.75, sheen=0.25):
    m = bpy.data.materials.new(name)
    p, nt = _principled(m)
    t = nt.nodes.new('ShaderNodeTexImage'); t.image = img; t.location = (-500, 200)
    nt.links.new(t.outputs['Color'], p.inputs['Base Color'])
    rd = nt.nodes.new('ShaderNodeMath'); rd.operation = 'ROUND'; rd.location = (-250, 0)
    nt.links.new(t.outputs['Alpha'], rd.inputs[0])
    nt.links.new(rd.outputs[0], p.inputs['Alpha'])
    p.inputs['Roughness'].default_value = rough
    p.inputs['Specular IOR Level'].default_value = 0.25
    if sheen:
        p.inputs['Sheen Weight'].default_value = sheen
        p.inputs['Sheen Roughness'].default_value = 0.6
    m.use_backface_culling = False
    try:
        m.blend_method = 'CLIP'
    except Exception:
        pass
    m['vocab'] = 'foliage'
    return m


def mat_unlit(name, img=None, color=(1, 1, 1), strength=1.0, vocab='glow'):
    """Emission-only (sky cards). Exported as black base + emissive texture."""
    m = bpy.data.materials.new(name)
    p, nt = _principled(m)
    p.inputs['Base Color'].default_value = (0, 0, 0, 1)
    p.inputs['Specular IOR Level'].default_value = 0.0
    p.inputs['Roughness'].default_value = 1.0
    if img is not None:
        t = nt.nodes.new('ShaderNodeTexImage'); t.image = img
        nt.links.new(t.outputs['Color'], p.inputs['Emission Color'])
    else:
        p.inputs['Emission Color'].default_value = (*color, 1)
    p.inputs['Emission Strength'].default_value = strength
    m['vocab'] = vocab
    return m

# ------------------------------------------------------------------ the asset builder


class Asset:
    """Collects parts into ONE mesh with ONE painted atlas (+ optional foliage / emissive slots)."""

    def __init__(self, name, tex=1024, rough=0.82, sheen=0.0, seed=0):
        self.name = name
        self.tex = tex
        self.rough = rough
        self.sheen = sheen
        self.seed = seed
        self.bm = bmesh.new()
        self.uv = self.bm.loops.layers.uv.new('UVMap')
        self.swl = self.bm.faces.layers.int.new('sw')
        self.swatches = []        # (name, w, h, painter)
        self.sw_index = {}
        self.mat_names = []       # slot order
        self.mats = {}            # slot -> bpy material (non-atlas slots supplied by caller)

    # swatches ------------------------------------------------------
    def swatch(self, name, painter, w=128, h=None):
        if name in self.sw_index:
            return name
        self.sw_index[name] = len(self.swatches)
        self.swatches.append((name, w, h or w, painter))
        return name

    def slot(self, mat_name, material=None):
        if mat_name not in self.mat_names:
            self.mat_names.append(mat_name)
        if material is not None:
            self.mats[mat_name] = material
        return self.mat_names.index(mat_name)

    # parts -----------------------------------------------------------
    def add(self, bm, swatch=None, proj='box', mat='opaque', at=None, sharp=38, smooth=True):
        """swatch=None means UVs are already final (e.g. leaf atlas cards)."""
        if proj not in ('own', 'keep'):
            project_uv(bm, proj)
        else:
            bm.loops.layers.uv.verify()
        if at is not None:
            xform(bm, at)
        if smooth:
            mark_sharp(bm, sharp)
        else:
            for f in bm.faces:
                f.smooth = False
        si = self.slot(mat)
        sw = -1 if swatch is None else self.sw_index[swatch]
        # copy into the asset bmesh
        me = bpy.data.meshes.new('_tmp')
        bm.to_mesh(me)
        bm.free()
        n0 = len(self.bm.faces)
        self.bm.from_mesh(me)
        bpy.data.meshes.remove(me)
        self.bm.faces.ensure_lookup_table()
        for i in range(n0, len(self.bm.faces)):
            f = self.bm.faces[i]
            f.material_index = si
            f[self.swl] = sw

    def cards(self, cards, mat='foliage'):
        """cards: list of (center, normal, size, spin_deg, (row, col)) leaf-cluster quads."""
        bm = bmesh.new()
        uv = bm.loops.layers.uv.new('UVMap')
        for (c, n, s, spin, cell) in cards:
            c = Vector(c); n = Vector(n).normalized()
            ref = Vector((0, 0, 1)) if abs(n.z) < 0.95 else Vector((1, 0, 0))
            a = n.cross(ref).normalized(); b = n.cross(a)
            ca, sa = math.cos(math.radians(spin)), math.sin(math.radians(spin))
            a, b = a * ca + b * sa, -a * sa + b * ca
            h = s / 2
            # slight cup: corners pulled back along the normal (paper cluster bends)
            vs = [bm.verts.new(c + (-a - b) * h - n * 0.12 * s), bm.verts.new(c + (a - b) * h - n * 0.12 * s),
                  bm.verts.new(c + (a + b) * h - n * 0.12 * s), bm.verts.new(c + (-a + b) * h - n * 0.12 * s)]
            f = bm.faces.new(vs)
            for l, t in zip(f.loops, leaf_cell_uv(*cell)):
                l[uv].uv = t
        self.add(bm, None, 'keep', mat, smooth=False)

    # finish ----------------------------------------------------------
    def _pack(self):
        S = self.tex
        # skyline packer (largest area first)
        order = sorted(range(len(self.swatches)), key=lambda i: -(self.swatches[i][1] * self.swatches[i][2]))
        rects = [None] * len(self.swatches)
        sky = np.zeros(S, np.int64)
        step = 16
        for i in order:
            _, w, h, _ = self.swatches[i]
            best = None
            for x in range(0, S - w + 1, step):
                y = int(sky[x:x + w].max())
                if y + h <= S and (best is None or y < best[1]):
                    best = (x, y)
            if best is None:
                if S >= 1024:
                    raise RuntimeError(f'{self.name}: swatches do not fit {S}px atlas')
                self.tex = S * 2          # grow (spec max 1024)
                return self._pack()
            x, y = best
            sky[x:x + w] = y + h
            rects[i] = (x, y, w, h)
        return rects

    def build(self, location=(0, 0, 0), rot_z=0.0, extra_mats=None):
        img = None
        if self.swatches:
            rects = self._pack()
        S = self.tex
        if self.swatches:
            atlas = np.zeros((S, S, 3), np.float32) + 0.5
            for (name, w, h, painter), (x, y, _, _) in zip(self.swatches, rects):
                a = painter(h, w)
                atlas[y:y + h, x:x + w] = a[:h, :w, :3]
            img = save_image('tx_' + self.name, atlas, 'JPEG')
            pad = 1.5
            uvrect = []
            for (x, y, w, h) in rects:
                u0 = (x + pad) / S; u1 = (x + w - pad) / S
                v0 = 1 - (y + h - pad) / S; v1 = 1 - (y + pad) / S
                uvrect.append((u0, v0, u1 - u0, v1 - v0))
            for f in self.bm.faces:
                si = f[self.swl]
                if si < 0:
                    continue
                u0, v0, du, dv = uvrect[si]
                for l in f.loops:
                    u, v = l[self.uv].uv
                    l[self.uv].uv = (u0 + u * du, v0 + v * dv)
        me = bpy.data.meshes.new(self.name)
        self.bm.to_mesh(me)
        self.bm.free()
        # strip helper attribute so the exported mesh is clean
        if 'sw' in me.attributes:
            me.attributes.remove(me.attributes['sw'])
        obj = bpy.data.objects.new(self.name, me)
        for slot in self.mat_names:
            if slot in self.mats:
                m = self.mats[slot]
            elif slot == 'opaque':
                m = mat_opaque(self.name + '_opaque', img, rough=self.rough, sheen=self.sheen)
            else:
                raise KeyError(f'{self.name}: no material for slot {slot}')
            me.materials.append(m)
        obj.location = location
        obj.rotation_euler.z = math.radians(rot_z)
        bpy.context.scene.collection.objects.link(obj)
        obj['atlas'] = img.filepath if img else ''
        return obj


def tri_count(obj):
    me = obj.data
    me.calc_loop_triangles()
    return len(me.loop_triangles)


def instance(obj, location=(0, 0, 0), rot_z=0.0, scale=1.0, name=None):
    o = bpy.data.objects.new(name or obj.name + '_i', obj.data)
    o.location = location
    o.rotation_euler.z = math.radians(rot_z)
    o.scale = (scale, scale, scale) if not hasattr(scale, '__len__') else scale
    bpy.context.scene.collection.objects.link(o)
    return o
