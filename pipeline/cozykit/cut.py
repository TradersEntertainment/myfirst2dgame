"""The ingest's cut step (the rework's generation plan, "Linux-side work" before round A): what code may do to a
generated piece besides the yaw, the scale and the origin (rework_generation_plan.md section 10: "slices, tiles,
mirrored copies and tints of generated pieces: fitting by code, not stand-ins"). Blender side (bmesh), called by
cozykit.ingest on the fitted object; every box is given in FRACTIONS of the object's bounds as prep.py's boxes are
(x right, y depth with 0 = the front, z up; 0 = min, 1 = max), so it does not depend on the generator's unit scale.

  trim / slice   keep_box: the faces inside a box, CUT at its six planes (bmesh bisect: a face that crosses a plane is
                 split there, its UVs interpolated), so the piece ends in clean planar ends: copies of a tile abut
                 without gaps or overlaps (a quay wall, a beam, a floor board), and a slice is a clean part of its piece
                 (the vault band of a tower bay, a pilaster over a gate, one shelf of a shelf unit, a strip of a wall).
                 The cut ends stay open (a tile's end is hidden by its neighbour; a slice is placed against a wall).
  slot boxes     assign_slot_box: the faces whose centre lies in a box take a slot of their own (the pogo bulb's glass
                 into emit_bulb, its brass cage staying opaque): a copy of their material named __slotbox_<slot>, the
                 same pictures (the ingest encodes them once).
  repeat band    repeat_band: a band of the piece's height repeated (a chain made longer by copies of its own links,
                 as the kit's sign chains were): cut at the band's two planes, everything under the band moved down by
                 the copies' length, the band's faces copied into the gap. The top (an origin at the hang ring) stays.
  origin         set_origin: "ground" (the lowest point on z 0 at the footprint's centre: the contract's V15) or "top"
                 (the middle of the bounds in x and depth, at the top: a piece walked on its top, a lamp hung from its
                 ring); the sidecar then says origin "custom".
"""
import numpy as np

from . import vocab


class CutError(Exception):
    pass


def bounds(ob):
    co = np.array([v.co[:] for v in ob.data.vertices], dtype=np.float64)
    if not len(co):
        raise CutError('%s holds no vertex' % ob.name)
    return co.min(0), co.max(0)


def frac_box(ob, box):
    """[x0, y0, z0, x1, y1, z1] in fractions of the object's bounds -> (lo, hi) in its own coordinates."""
    if not (isinstance(box, (list, tuple)) and len(box) == 6):
        raise CutError('a box is [x0, y0, z0, x1, y1, z1] (fractions of the bounds), got %r' % (box,))
    lo, hi = bounds(ob)
    ext = np.maximum(hi - lo, 1e-9)
    a = lo + ext * np.array([float(v) for v in box[:3]])
    b = lo + ext * np.array([float(v) for v in box[3:]])
    if np.any(b <= a):
        raise CutError('box %r is empty (every max must be above its min)' % (box,))
    return a, b


def _bisect(bm, co, no, clear_inner, clear_outer):
    import bmesh
    geom = list(bm.verts) + list(bm.edges) + list(bm.faces)
    bmesh.ops.bisect_plane(bm, geom=geom, dist=1e-6, plane_co=co, plane_no=no, clear_inner=clear_inner,
                           clear_outer=clear_outer)


def keep_box(ob, box):
    """Keep what lies inside the box (fractions), cut cleanly at its planes. Returns the triangles kept (after the
    export's triangulation, roughly: faces of n corners count n - 2). Raises when nothing is left."""
    import bmesh
    a, b = frac_box(ob, box)
    lo, hi = bounds(ob)
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    eps = 1e-7
    for i in range(3):
        axis = [0.0, 0.0, 0.0]
        axis[i] = 1.0
        if a[i] > lo[i] + eps:      # remove what lies under the box's low plane (the plane's negative side)
            p = [0.0, 0.0, 0.0]
            p[i] = float(a[i])
            _bisect(bm, p, axis, True, False)
        if b[i] < hi[i] - eps:      # remove what lies over its high plane (the positive side)
            p = [0.0, 0.0, 0.0]
            p[i] = float(b[i])
            _bisect(bm, p, axis, False, True)
    loose = [v for v in bm.verts if not v.link_faces]
    if loose:
        bmesh.ops.delete(bm, geom=loose, context='VERTS')
    if not bm.faces:
        bm.free()
        raise CutError('%s: nothing of the piece lies in the box %r' % (ob.name, list(box)))
    tris = sum(len(f.verts) - 2 for f in bm.faces)
    bm.to_mesh(ob.data)
    bm.free()
    ob.data.update()
    return tris


def drop_unused_slots(ob):
    """Remove the material slots no face uses any more (a slice without the bulb's glass), the faces' indices remapped
    (the contract: every slot used, V08)."""
    me = ob.data
    used = sorted(set(p.material_index for p in me.polygons))
    if len(used) == len(me.materials):
        return 0
    remap = {old: k for k, old in enumerate(used)}
    idx = [remap[p.material_index] for p in me.polygons]
    mats = [me.materials[i] for i in used]
    n = len(me.materials) - len(used)
    me.materials.clear()
    for m in mats:
        me.materials.append(m)
    for p, k in zip(me.polygons, idx):
        p.material_index = k
    return n


def assign_slot_box(ob, box, slot):
    """The faces whose centre lies inside the box (fractions) take the slot `slot`: their material is copied as
    __slotbox_<slot> (the same pictures), which the ingest's material step turns into that slot. Returns the faces."""
    import bpy
    if not vocab.slot_ok(slot):
        raise CutError('slot %r is not in the vocabulary' % slot)
    a, b = frac_box(ob, box)
    me = ob.data
    name = '__slotbox_' + slot
    target = None
    for i, m in enumerate(me.materials):
        if m is not None and m.name == name:
            target = i
    n = 0
    centres = np.zeros(len(me.polygons) * 3)
    me.polygons.foreach_get('center', centres)
    centres = centres.reshape(-1, 3)
    inside = np.all((centres >= a) & (centres <= b), axis=1)
    if not inside.any():
        raise CutError('%s: no face has its centre in the slot box %r (%s)' % (ob.name, list(box), slot))
    source = None
    for p, flag in zip(me.polygons, inside):
        if not flag or p.material_index == target:
            continue
        if source is None:
            source = p.material_index
        elif p.material_index != source:
            # the slot's material is a copy of ONE source material (its pictures): faces of two would wear the wrong one
            raise CutError('%s: the slot box %r takes faces of two materials; make it smaller (one material per box)'
                           % (ob.name, list(box)))
        if target is None:
            src = me.materials[p.material_index] if p.material_index < len(me.materials) else None
            m = src.copy() if src is not None else bpy.data.materials.new(name)
            m.name = name
            me.materials.append(m)
            target = len(me.materials) - 1
        p.material_index = target
        n += 1
    me.update()
    return n


def repeat_band(ob, band, add_m=None, copies=None):
    """A band [z0, z1] (fractions of the height) repeated `copies` times (or as many as fit in add_m metres) under
    itself: cut at its two planes, everything under the band moved down by copies x its height, the band's faces
    copied into the gap. Returns (copies, metres added)."""
    import bmesh
    if not (isinstance(band, (list, tuple)) and len(band) == 2):
        raise CutError('a band is [z0, z1] (fractions of the height), got %r' % (band,))
    lo, hi = bounds(ob)
    z0 = lo[2] + (hi[2] - lo[2]) * float(band[0])
    z1 = lo[2] + (hi[2] - lo[2]) * float(band[1])
    p = z1 - z0
    if p <= 1e-6:
        raise CutError('band %r is empty' % (band,))
    if copies is None:
        if add_m is None:
            raise CutError('repeat: give "add_m" (metres) or "copies"')
        copies = int(round(float(add_m) / p))
    copies = int(copies)
    if copies <= 0:
        return 0, 0.0
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    for z in (z0, z1):
        geom = list(bm.verts) + list(bm.edges) + list(bm.faces)
        bmesh.ops.bisect_plane(bm, geom=geom, dist=1e-6, plane_co=(0.0, 0.0, z), plane_no=(0.0, 0.0, 1.0))
    eps = 1e-6
    band_faces = []
    below_faces = []
    for f in bm.faces:
        c = f.calc_center_median()
        if z0 - eps <= c.z <= z1 + eps:
            band_faces.append(f)
        elif c.z < z0:
            below_faces.append(f)
    if not band_faces:
        bm.free()
        raise CutError('%s: no face lies in the band %r' % (ob.name, list(band)))
    # the copies first, from the band as it is (its own faces never move)
    copies_geom = []
    for k in range(1, copies + 1):
        dup = bmesh.ops.duplicate(bm, geom=band_faces)
        copies_geom.append(([g for g in dup['geom'] if isinstance(g, bmesh.types.BMVert)], k))
    # the band and what lies under it share their vertices on the band's lower plane: part them there, so moving the
    # lower part down leaves the band whole (else its faces stretch down with it)
    seam = [e for e in bm.edges if abs(e.verts[0].co.z - z0) < eps and abs(e.verts[1].co.z - z0) < eps]
    if seam:
        bmesh.ops.split_edges(bm, edges=seam)
    band_verts = set(v for f in band_faces for v in f.verts)
    below = set(v for f in below_faces for v in f.verts if v not in band_verts)
    drop = copies * p
    for v in below:
        v.co.z -= drop
    for verts, k in copies_geom:
        bmesh.ops.translate(bm, verts=verts, vec=(0.0, 0.0, -k * p))
    bm.to_mesh(ob.data)
    bm.free()
    ob.data.update()
    return copies, drop


def copies_for_slot(ob, band, slot, metres):
    """How many copies of the band put the middle of a slot's faces `metres` under the top (the pogo bulb's glass
    1.2 m under its hang point, where the view draws its light): (copies, the distance now)."""
    lo, hi = bounds(ob)
    p = (hi[2] - lo[2]) * (float(band[1]) - float(band[0]))
    if p <= 1e-6:
        raise CutError('band %r is empty' % (band,))
    c = slot_centre(ob, slot)
    if c is None:
        raise CutError('%s: no face of slot %r to measure' % (ob.name, slot))
    now = hi[2] - c[2]
    return max(0, int(round((float(metres) - now) / p))), now


def set_origin(ob, origin):
    """Move the object so its origin is where the contract (or the piece) wants it: 'ground' = the lowest point on
    z 0, the footprint's centre on x / y 0 (V15); 'top' = the bounds' middle in x and y, the top on z 0."""
    from . import geo
    co = np.array([v.co[:] for v in ob.data.vertices], dtype=np.float64)
    if origin == 'ground':
        z0 = co[:, 2].min()
        fp = co[co[:, 2] <= z0 + vocab.FOOTPRINT_SLAB_M]
        cx = (fp[:, 0].min() + fp[:, 0].max()) / 2
        cy = (fp[:, 1].min() + fp[:, 1].max()) / 2
        geo.move(ob, loc=(-cx, -cy, -z0))
    elif origin == 'top':
        lo, hi = co.min(0), co.max(0)
        geo.move(ob, loc=(-(lo[0] + hi[0]) / 2, -(lo[1] + hi[1]) / 2, -hi[2]))
    else:
        raise CutError('origin %r: "ground" or "top"' % (origin,))


def slot_centre(ob, slot):
    """The middle of the faces of one slot (Blender space), or None (a light socket at a lamp's glass)."""
    me = ob.data
    idx = [i for i, m in enumerate(me.materials) if m is not None and m.name == slot]
    if not idx:
        return None
    pts = [ob.data.vertices[v].co for p in me.polygons if p.material_index in idx for v in p.vertices]
    if not pts:
        return None
    a = np.array([q[:] for q in pts], dtype=np.float64)
    return tuple(float(v) for v in (a.min(0) + a.max(0)) / 2)


def measured_size_s(ob):
    """The object's size in scene space S (x, up, depth) = Blender (x, z, y): what the sidecar's "size" will say."""
    lo, hi = bounds(ob)
    e = hi - lo
    return [float(e[0]), float(e[2]), float(e[1])]


def check_expect(aid, ob, expect):
    """The view's box for a piece that keeps an id the game already draws (a prop: rework_gen_roundA_pc.md): the fitted
    size in S must be within the tolerance of it on every axis, else the fit is refused (a door turned the wrong way
    is 1.24 m across the screen instead of 0.31). Returns the line the ingest prints."""
    want = expect.get('size')
    if not (isinstance(want, (list, tuple)) and len(want) == 3):
        raise CutError('%s: expect.size is [x, y, z] in metres (scene space: x across, y up, z depth)' % aid)
    tol = expect.get('tolerance', 0.3)
    tols = [float(t) for t in tol] if isinstance(tol, (list, tuple)) else [float(tol)] * 3
    if len(tols) != 3:
        raise CutError('%s: expect.tolerance is one fraction or three (x, y, z)' % aid)
    got = measured_size_s(ob)
    bad = []
    for axis, g, w, t in zip('xyz', got, want, tols):
        if w <= 0:
            continue
        if abs(g - float(w)) > t * float(w):
            bad.append('%s %.3f m against %.3f' % (axis, g, float(w)))
    shown = ('%d %%' % int(round(tols[0] * 100)) if len(set(tols)) == 1
             else '/'.join('%d' % int(round(t * 100)) for t in tols) + ' %')
    line = 'size %s m (the view expects %s, tolerance %s)' % (
        ' x '.join('%.3f' % v for v in got), ' x '.join('%.3f' % float(v) for v in want), shown)
    if bad:
        raise CutError('%s: %s; off on %s: check the yaw (its front must face -Y; %s) and the size measure'
                       % (aid, line, ', '.join(bad), expect.get('note', 'see the intent')))
    return line
