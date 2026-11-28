"""Geometry helpers for the Ters Lale figure: lofted tubes, open lofted panels, an ovoid head, materials.
No generated humans: every surface here is a loft or a deformed primitive placed by hand-written rules."""
import math

import bpy
from mathutils import Vector


def V(p):
    return Vector(p)


def smoothstep(a, b, x):
    if b == a:
        return 1.0 if x >= b else 0.0
    t = max(0.0, min(1.0, (x - a) / (b - a)))
    return t * t * (3 - 2 * t)


def lerp(a, b, t):
    return a + (b - a) * t


def rot_about(v, axis, ang):
    """Rodrigues: rotate vector v about unit axis by ang (radians)."""
    k = axis.normalized()
    return v * math.cos(ang) + k.cross(v) * math.sin(ang) + k * (k.dot(v)) * (1 - math.cos(ang))


def perp(v, ref):
    """Component of ref perpendicular to v, normalised (falls back to any perpendicular)."""
    v = v.normalized()
    r = ref - v * ref.dot(v)
    if r.length < 1e-6:
        r = Vector((0, 0, 1)) if abs(v.z) < 0.9 else Vector((1, 0, 0))
        r = r - v * r.dot(v)
    return r.normalized()


def link(ob):
    bpy.context.scene.collection.objects.link(ob)
    return ob


def mesh_obj(name, verts, faces, mats, mat_idx=None, smooth=True):
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(v) for v in verts], [], faces)
    me.update()
    for m in mats:
        me.materials.append(m)
    if smooth:
        me.polygons.foreach_set('use_smooth', [True] * len(me.polygons))
    if mat_idx is not None:
        me.polygons.foreach_set('material_index', mat_idx)
    me.update()
    return link(bpy.data.objects.new(name, me))


def subsurf(ob, lv=1):
    m = ob.modifiers.new('sub', 'SUBSURF')
    m.levels = lv
    m.render_levels = lv
    return m


def catmull(pts, n=4):
    """Catmull-Rom through pts (Vectors), n samples per span."""
    pts = [V(p) for p in pts]
    if len(pts) < 3:
        out = []
        for i in range(len(pts) - 1):
            for k in range(n):
                out.append(pts[i].lerp(pts[i + 1], k / n))
        out.append(pts[-1])
        return out
    ext = [pts[0] * 2 - pts[1]] + pts + [pts[-1] * 2 - pts[-2]]
    out = []
    for i in range(1, len(ext) - 2):
        p0, p1, p2, p3 = ext[i - 1], ext[i], ext[i + 1], ext[i + 2]
        for k in range(n):
            t = k / n
            t2, t3 = t * t, t * t * t
            out.append(0.5 * ((2 * p1) + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t2 + (-p0 + 3 * p1 - 3 * p2 + p3) * t3))
    out.append(pts[-1])
    return out


def tube(name, pts, radii, mat, n=12, ref=None, caps=True, closed=False, sub=1, ell=None):
    """A lofted tube along pts. radii: one float per point, or (ra, rb) for an ellipse whose ra axis lies
    along `ref` (a Vector or a list of Vectors, one per point) made perpendicular to the path."""
    pts = [V(p) for p in pts]
    m = len(pts)
    if closed:
        tang = [(pts[(i + 1) % m] - pts[(i - 1) % m]).normalized() for i in range(m)]
    else:
        tang = []
        for i in range(m):
            a = pts[max(0, i - 1)]
            b = pts[min(m - 1, i + 1)]
            d = b - a
            tang.append(d.normalized() if d.length > 1e-9 else Vector((0, 0, 1)))
    # reference frames: given ref, else parallel transport
    axes = []
    if ref is not None:
        refs = ref if isinstance(ref, (list, tuple)) and len(ref) == m and not isinstance(ref[0], (int, float)) else [V(ref)] * m
        for i in range(m):
            axes.append(perp(tang[i], V(refs[i])))
    else:
        a = perp(tang[0], Vector((0, 0, 1)) if abs(tang[0].z) < 0.9 else Vector((1, 0, 0)))
        for i in range(m):
            a = perp(tang[i], a)
            axes.append(a)
    verts, faces = [], []
    for i in range(m):
        r = radii[i]
        ra, rb = (r, r) if isinstance(r, (int, float)) else r
        a = axes[i]
        b = tang[i].cross(a)
        for k in range(n):
            t = 2 * math.pi * k / n
            verts.append(pts[i] + a * (ra * math.cos(t)) + b * (rb * math.sin(t)))
    rows = m if not closed else m
    for i in range(rows - 1 + (1 if closed else 0)):
        i2 = (i + 1) % m
        for k in range(n):
            k2 = (k + 1) % n
            faces.append((i * n + k, i * n + k2, i2 * n + k2, i2 * n + k))
    if caps and not closed:
        c0 = len(verts)
        r0 = radii[0] if isinstance(radii[0], (int, float)) else max(radii[0])
        verts.append(pts[0] - tang[0] * r0 * 0.5)
        c1 = len(verts)
        r1 = radii[-1] if isinstance(radii[-1], (int, float)) else max(radii[-1])
        verts.append(pts[-1] + tang[-1] * r1 * 0.5)
        for k in range(n):
            k2 = (k + 1) % n
            faces.append((c0, k2, k))
            faces.append((c1, (m - 1) * n + k, (m - 1) * n + k2))
    ob = mesh_obj(name, verts, faces, [mat])
    if sub:
        subsurf(ob, sub)
    return ob


def grid_obj(name, rows, mats, mat_idx=None, sub=1, solid=None, closed_u=False):
    """rows: list of lists of Vectors (same length). Faces wound so the normal is (row tangent) x (down)
    i.e. outward when columns run counter-clockwise seen from above and rows run downward."""
    nr, nc = len(rows), len(rows[0])
    verts = [p for r in rows for p in r]
    faces = []
    for i in range(nr - 1):
        for j in range(nc - (0 if closed_u else 1)):
            j2 = (j + 1) % nc
            faces.append((i * nc + j, (i + 1) * nc + j, (i + 1) * nc + j2, i * nc + j2))
    ob = mesh_obj(name, verts, faces, mats, mat_idx=mat_idx)
    if solid:
        s = ob.modifiers.new('solid', 'SOLIDIFY')
        s.thickness = solid
        s.offset = -1.0
        s.material_offset = 1
        s.material_offset_rim = 1
        s.use_even_offset = True
    if sub:
        subsurf(ob, sub)
    return ob


# ---------------------------------------------------------------------------------------------
# materials (Principled, real reflectance only: nothing on her emits light)
# ---------------------------------------------------------------------------------------------

def hex_lin(h):
    h = h.lstrip('#')
    c = [int(h[i:i + 2], 16) / 255.0 for i in (0, 2, 4)]
    return tuple(x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4 for x in c)


def mat(name, hexcol, rough=0.8, spec=0.35, sheen=0.0, sheen_tint=None, metal=0.0, coat=0.0, sss=0.0, bump=0.0, bump_scale=60.0,
        aniso=0.0):
    m = bpy.data.materials.new(name)
    nt = m.node_tree
    b = nt.nodes['Principled BSDF']
    b.inputs['Base Color'].default_value = (*hex_lin(hexcol), 1)
    b.inputs['Roughness'].default_value = rough
    if 'Specular IOR Level' in b.inputs:
        b.inputs['Specular IOR Level'].default_value = spec
    b.inputs['Metallic'].default_value = metal
    if sheen and 'Sheen Weight' in b.inputs:
        b.inputs['Sheen Weight'].default_value = sheen
        if sheen_tint and 'Sheen Tint' in b.inputs:
            st = b.inputs['Sheen Tint']
            try:
                st.default_value = (*hex_lin(sheen_tint), 1)
            except (TypeError, ValueError):
                pass
        if 'Sheen Roughness' in b.inputs:
            b.inputs['Sheen Roughness'].default_value = 0.35
    if coat and 'Coat Weight' in b.inputs:
        b.inputs['Coat Weight'].default_value = coat
        b.inputs['Coat Roughness'].default_value = 0.3
    if sss and 'Subsurface Weight' in b.inputs:
        b.inputs['Subsurface Weight'].default_value = sss
        b.inputs['Subsurface Radius'].default_value = (0.9, 0.45, 0.3)
        if 'Subsurface Scale' in b.inputs:
            b.inputs['Subsurface Scale'].default_value = 0.004
    if aniso and 'Anisotropic' in b.inputs:
        b.inputs['Anisotropic'].default_value = aniso
    if bump:
        tex = nt.nodes.new('ShaderNodeTexNoise')
        tex.inputs['Scale'].default_value = bump_scale
        tex.inputs['Detail'].default_value = 6.0
        bn = nt.nodes.new('ShaderNodeBump')
        bn.inputs['Strength'].default_value = bump
        bn.inputs['Distance'].default_value = 0.002
        nt.links.new(tex.outputs['Fac'], bn.inputs['Height'])
        nt.links.new(bn.outputs['Normal'], b.inputs['Normal'])
    return m


def mat_stripes(name, a_hex, b_hex, freq=180.0, rough=0.6):
    """Narrow grey-and-cream stripes (the sleeve lining at the turned-back cuffs)."""
    m = bpy.data.materials.new(name)
    nt = m.node_tree
    b = nt.nodes['Principled BSDF']
    b.inputs['Roughness'].default_value = rough
    tc = nt.nodes.new('ShaderNodeTexCoord')
    sep = nt.nodes.new('ShaderNodeSeparateXYZ')
    wave = nt.nodes.new('ShaderNodeTexWave')
    wave.inputs['Scale'].default_value = freq
    ramp = nt.nodes.new('ShaderNodeValToRGB')
    ramp.color_ramp.interpolation = 'CONSTANT'
    ramp.color_ramp.elements[0].color = (*hex_lin(a_hex), 1)
    ramp.color_ramp.elements[1].position = 0.5
    ramp.color_ramp.elements[1].color = (*hex_lin(b_hex), 1)
    nt.links.new(tc.outputs['Object'], wave.inputs['Vector'])
    nt.links.new(wave.outputs['Fac'], ramp.inputs['Fac'])
    nt.links.new(ramp.outputs['Color'], b.inputs['Base Color'])
    return m
