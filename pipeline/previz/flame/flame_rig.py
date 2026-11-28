"""The flame card rig in Blender (FLAME_BOOK.md §5): runs inside bpy.

    rig = FlameRig('lantern', base_s=(x, y, z), band='sunset', seed=3, tex_res=(64, 72))
    rig.update(view, time_s)          # view = a FlameView dict from flame_model (lean, height, ...)

Per flame: two camera-facing cards (body + mantle, 2 mm apart, the mantle behind), a wick, one point light
at the flame's centroid that follows the lean, the smoke thread (a ribbon rebuilt per frame), and the hour
glass of its prop (emission falls off with the distance from the flame and follows the same intensity).
The cards' texture is `flame_model.shade_card` evaluated with the FlameView's parameters and written into
the image every frame: Blender and the engine material (ST_FlameCard.ush) evaluate the same function.

Props: the door lantern and Lokum's lantern are the real assets (.glb); the taper, the pole head, the oil
bracket lamp, the oven mouth, the match, the lighter and the two electric lamps are built here in code.
Scene space S (metres, +X right, +Y up, +Z into the screen) -> Blender (x, z, y).
"""
import math
import os
import sys

import bpy
import bmesh
import numpy as np
from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import flame_model as fm  # noqa: E402

REPO = os.path.normpath(os.path.join(HERE, '..', '..', '..'))
MESHES = os.path.join(REPO, 'Sunturn', 'SourceAssets', 'meshes')


def S2B(p):
    return Vector((p[0], p[2], p[1]))


def srgb(h):
    return tuple(float(v) for v in fm.srgb_lin(h))


# ------------------------------------------------------------------------------------------------ materials
def principled(name, hexc, rough=0.7, metal=0.0, emit=None, emit_nits=0.0, alpha=1.0, trans=0.0):
    m = bpy.data.materials.new(name)
    bs = m.node_tree.nodes['Principled BSDF']
    bs.inputs['Base Color'].default_value = (*srgb(hexc), 1)
    bs.inputs['Roughness'].default_value = rough
    bs.inputs['Metallic'].default_value = metal
    if emit:
        bs.inputs['Emission Color'].default_value = (*srgb(emit), 1)
        bs.inputs['Emission Strength'].default_value = emit_nits
    if trans:
        bs.inputs['Transmission Weight'].default_value = trans
    if alpha < 1.0:
        bs.inputs['Alpha'].default_value = alpha
    return m


def glass_band_mat(name, band_hex, nits, center_b, falloff=0.06, floor=0.25, tint='#C8D0C8'):
    """The hour glass: transparent + a little gloss, emission in the band colour strongest at the flame's
    height and falling off with the distance from it (the glass is lit by its flame, not a lamp shade).
    Returns (material, nodes to drive: 'nits' Value, 'center' Combine XYZ)."""
    m = bpy.data.materials.new(name)
    nt = m.node_tree
    nt.nodes.clear()
    out = nt.nodes.new('ShaderNodeOutputMaterial')
    tr = nt.nodes.new('ShaderNodeBsdfTransparent')
    tr.inputs['Color'].default_value = (*srgb(tint), 1)
    gl = nt.nodes.new('ShaderNodeBsdfGlossy')
    gl.inputs['Roughness'].default_value = 0.1
    lw = nt.nodes.new('ShaderNodeLayerWeight')
    lw.inputs['Blend'].default_value = 0.1
    mx = nt.nodes.new('ShaderNodeMixShader')
    nt.links.new(lw.outputs['Fresnel'], mx.inputs['Fac'])
    nt.links.new(tr.outputs[0], mx.inputs[1])
    nt.links.new(gl.outputs[0], mx.inputs[2])
    geo = nt.nodes.new('ShaderNodeNewGeometry')
    cen = nt.nodes.new('ShaderNodeCombineXYZ')
    cen.inputs['X'].default_value, cen.inputs['Y'].default_value, cen.inputs['Z'].default_value = center_b
    sub = nt.nodes.new('ShaderNodeVectorMath')
    sub.operation = 'DISTANCE'
    nt.links.new(geo.outputs['Position'], sub.inputs[0])
    nt.links.new(cen.outputs[0], sub.inputs[1])
    # f = floor + (1 - floor) * exp(-(d / falloff)^2)
    dv = nt.nodes.new('ShaderNodeMath'); dv.operation = 'DIVIDE'; dv.inputs[1].default_value = falloff
    nt.links.new(sub.outputs['Value'], dv.inputs[0])
    sq = nt.nodes.new('ShaderNodeMath'); sq.operation = 'MULTIPLY'
    nt.links.new(dv.outputs[0], sq.inputs[0]); nt.links.new(dv.outputs[0], sq.inputs[1])
    ng = nt.nodes.new('ShaderNodeMath'); ng.operation = 'MULTIPLY'; ng.inputs[1].default_value = -1.0
    nt.links.new(sq.outputs[0], ng.inputs[0])
    ex = nt.nodes.new('ShaderNodeMath'); ex.operation = 'EXPONENT'
    nt.links.new(ng.outputs[0], ex.inputs[0])
    ma = nt.nodes.new('ShaderNodeMath'); ma.operation = 'MULTIPLY_ADD'
    ma.inputs[1].default_value = 1.0 - floor
    ma.inputs[2].default_value = floor
    nt.links.new(ex.outputs[0], ma.inputs[0])
    nv = nt.nodes.new('ShaderNodeValue'); nv.outputs[0].default_value = nits
    mul = nt.nodes.new('ShaderNodeMath'); mul.operation = 'MULTIPLY'
    nt.links.new(ma.outputs[0], mul.inputs[0]); nt.links.new(nv.outputs[0], mul.inputs[1])
    em = nt.nodes.new('ShaderNodeEmission')
    em.inputs['Color'].default_value = (*srgb(band_hex), 1)
    nt.links.new(mul.outputs[0], em.inputs['Strength'])
    ad = nt.nodes.new('ShaderNodeAddShader')
    nt.links.new(mx.outputs[0], ad.inputs[0])
    nt.links.new(em.outputs[0], ad.inputs[1])
    nt.links.new(ad.outputs[0], out.inputs['Surface'])
    m.blend_method = 'BLEND' if hasattr(m, 'blend_method') else None
    return m, {'nits': nv, 'center': cen, 'base_nits': nits, 'emission': em}


def card_mat(name, img, transmit=0.55):
    """The flame card: emission = the texture's RGB (nits), background attenuated by coverage (alpha):
    light only adds; the dark zone and the body take a little of what is behind them."""
    m = bpy.data.materials.new(name)
    nt = m.node_tree
    nt.nodes.clear()
    out = nt.nodes.new('ShaderNodeOutputMaterial')
    tx = nt.nodes.new('ShaderNodeTexImage')
    tx.image = img
    tx.interpolation = 'Linear'
    tx.extension = 'CLIP'
    em = nt.nodes.new('ShaderNodeEmission')
    em.inputs['Strength'].default_value = 1.0
    nt.links.new(tx.outputs['Color'], em.inputs['Color'])
    inv = nt.nodes.new('ShaderNodeMath'); inv.operation = 'MULTIPLY_ADD'
    inv.inputs[1].default_value = -transmit
    inv.inputs[2].default_value = 1.0
    nt.links.new(tx.outputs['Alpha'], inv.inputs[0])
    tr = nt.nodes.new('ShaderNodeBsdfTransparent')
    cc = nt.nodes.new('ShaderNodeCombineColor')
    for ch in ('Red', 'Green', 'Blue'):
        nt.links.new(inv.outputs[0], cc.inputs[ch])
    nt.links.new(cc.outputs[0], tr.inputs['Color'])
    ad = nt.nodes.new('ShaderNodeAddShader')
    nt.links.new(tr.outputs[0], ad.inputs[0])
    nt.links.new(em.outputs[0], ad.inputs[1])
    nt.links.new(ad.outputs[0], out.inputs['Surface'])
    return m


def smoke_mat(name):
    """A smoke thread: a little grey scattering, opacity from the ribbon's colour attribute."""
    m = bpy.data.materials.new(name)
    nt = m.node_tree
    nt.nodes.clear()
    out = nt.nodes.new('ShaderNodeOutputMaterial')
    at = nt.nodes.new('ShaderNodeVertexColor')
    at.layer_name = 'op'
    sep = nt.nodes.new('ShaderNodeSeparateColor')
    nt.links.new(at.outputs['Color'], sep.inputs[0])
    df = nt.nodes.new('ShaderNodeBsdfDiffuse')
    df.inputs['Color'].default_value = (0.45, 0.45, 0.47, 1)
    tl = nt.nodes.new('ShaderNodeBsdfTranslucent')
    tl.inputs['Color'].default_value = (0.40, 0.40, 0.42, 1)
    mx0 = nt.nodes.new('ShaderNodeMixShader'); mx0.inputs['Fac'].default_value = 0.6
    nt.links.new(df.outputs[0], mx0.inputs[1]); nt.links.new(tl.outputs[0], mx0.inputs[2])
    tr = nt.nodes.new('ShaderNodeBsdfTransparent')
    mx = nt.nodes.new('ShaderNodeMixShader')
    nt.links.new(sep.outputs['Red'], mx.inputs['Fac'])
    nt.links.new(tr.outputs[0], mx.inputs[1])
    nt.links.new(mx0.outputs[0], mx.inputs[2])
    nt.links.new(mx.outputs[0], out.inputs['Surface'])
    return m


# ------------------------------------------------------------------------------------------------ geometry
def link(ob):
    bpy.context.scene.collection.objects.link(ob)
    return ob


def mesh_ob(name, bm, mat, parent=None):
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    ob = link(bpy.data.objects.new(name, me))
    if mat is not None:
        me.materials.append(mat)
    if parent is not None:
        ob.parent = parent
    for p in me.polygons:
        p.use_smooth = True
    return ob


def cyl(name, r, h, mat, loc_s, segs=16, r2=None, cap=True):
    """A cylinder standing on +Y (S) with its base at loc_s."""
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=cap, segments=segs, radius1=r, radius2=r if r2 is None else r2, depth=h)
    bmesh.ops.translate(bm, vec=Vector((0, 0, h / 2)), verts=bm.verts)
    ob = mesh_ob(name, bm, mat)
    ob.location = S2B(loc_s)
    return ob


def lathe(name, prof, mat, loc_s, segs=24):
    """prof: [(r, y)] from the bottom; revolved about +Y (S)."""
    bm = bmesh.new()
    rings = []
    for (r, y) in prof:
        ring = []
        for i in range(segs):
            a = 2 * math.pi * i / segs
            ring.append(bm.verts.new((r * math.cos(a), r * math.sin(a), y)))
        rings.append(ring)
    for k in range(len(rings) - 1):
        for i in range(segs):
            j = (i + 1) % segs
            bm.faces.new((rings[k][i], rings[k][j], rings[k + 1][j], rings[k + 1][i]))
    ob = mesh_ob(name, bm, mat)
    ob.location = S2B(loc_s)
    return ob


def box(name, size_s, mat, loc_s):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    bmesh.ops.scale(bm, vec=Vector((size_s[0], size_s[2], size_s[1])), verts=bm.verts)
    ob = mesh_ob(name, bm, mat)
    ob.location = S2B(loc_s)
    return ob


def import_glb(path):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=path)
    new = [o for o in bpy.data.objects if o not in before]
    meshes = [o for o in new if o.type == 'MESH']
    for o in new:
        if o.type != 'MESH':
            bpy.data.objects.remove(o, do_unlink=True)
    ob = meshes[0]
    ob.parent = None
    ob.matrix_world = Matrix.Identity(4)
    return ob


def asset(aid, pos_s, yaw=0.0):
    ob = import_glb(os.path.join(MESHES, aid.split('_', 1)[0], aid + '.glb'))
    ob.matrix_world = Matrix.Translation(S2B(pos_s)) @ Matrix.Rotation(math.radians(yaw), 4, 'Z')
    return ob


# ------------------------------------------------------------------------------------------------ the rig
WARM = '#FFB46B'


class FlameRig:
    """One flame of a type. base_s: the wick top in S. band: a key of flame_model.BANDS or None."""

    def __init__(self, ftype, base_s, band=None, seed=1, tex_res=(64, 72), props=True, prop_pos=None,
                 light_radius=None, shadow=True, card_tilt=0.0):
        self.ftype, self.c = ftype, fm.TYPES[ftype]
        self.base = Vector(base_s)
        self.band = band
        self.seed = seed
        self.res = tex_res
        self.glass = []          # (material handles)
        self.wick_mats = []
        self.hood = None
        self.card_tilt = card_tilt
        H = self.c['H']
        name = '%s_%d' % (ftype, seed)
        self.imgs, self.cards = {}, {}
        self.last_alpha = None
        self.wax = None
        for layer, dz in (('mantle', 0.002), ('body', 0.0)):
            img = bpy.data.images.new('%s_%s' % (name, layer), tex_res[0], tex_res[1], alpha=True, float_buffer=True)
            img.alpha_mode = 'STRAIGHT'
            mat = card_mat('%s_%s' % (name, layer), img)
            x0, x1 = fm.CARD_X[0] * H, fm.CARD_X[1] * H
            y0, y1 = fm.CARD_Y[0] * H, fm.CARD_Y[1] * H
            me = bpy.data.meshes.new('%s_%s' % (name, layer))
            me.from_pydata([(x0, 0, y0), (x1, 0, y0), (x1, 0, y1), (x0, 0, y1)], [], [(0, 1, 2, 3)])
            uv = me.uv_layers.new()
            for li, (u, v) in enumerate([(0, 0), (1, 0), (1, 1), (0, 1)]):
                uv.data[li].uv = (u, v)
            me.materials.append(mat)
            ob = link(bpy.data.objects.new('%s_card_%s' % (name, layer), me))
            ob.location = S2B(self.base) + Vector((0, dz, 0))
            ob.visible_shadow = False
            ob.visible_diffuse = False
            ob.visible_glossy = layer == 'body'
            ob.visible_transmission = False
            self.imgs[layer], self.cards[layer] = img, ob
        # the light (the flame's centroid; follows the lean)
        ld = bpy.data.lights.new(name + '_light', 'POINT')
        # the light's radius is the flame's own width: a flame is not a point, and a point light behind a
        # lantern's cap and base throws the hard-edged cones strangers called "a decal" (KF1 blind round)
        ld.shadow_soft_size = 2.0 * self.c['R'] * H + 0.002
        ld.use_shadow = shadow
        col = srgb(WARM)
        if band and self.c['glass']:
            bc = srgb(fm.BANDS[band])
            # MECHANIC R7: the glass takes the band, the fire stays fire. The light that leaves the glass is
            # tinted at most 50 %, and a cold band (blue, night, predawn) at most 30 %, so a blue lamp's pool
            # never reads as an electric wall light (close-out 2026-11-28; was 70 %)
            wb = 0.30 if band in ('blue', 'night', 'predawn') else 0.50
            col = tuple((1 - wb) * a + wb * b for a, b in zip(col, bc))
        if ftype == 'oven':
            col = srgb('#FF8A3D')
        ld.color = col
        self.light = link(bpy.data.objects.new(name + '_light', ld))
        # the light's own sphere must never be seen through the glass: it IS the blob/bulb of KF1 pass 10
        self.light.visible_transmission = False
        # reflections stay on (wet stone, brass of other things); its own lantern is excluded by light linking
        # (exclude_own): a lantern's back pane must not mirror the light's sphere into the flame
        self._ll = None
        self.light_radius = light_radius
        if light_radius:
            _window(ld, light_radius)
        # wick
        if self.c['wick'] > 0:
            wm = principled(name + '_wick', '#1A1310', rough=0.9, emit='#FF3A0A', emit_nits=0.0)
            self.wick_mats.append(wm)
            wl = 0.006 if ftype != 'oil_lamp' else 0.004
            w = cyl(name + '_wick', self.c['wick'], wl, wm, (self.base.x, self.base.y - wl + 0.001, self.base.z), segs=6)
            if ftype == 'oil_lamp':
                w.scale = (3.5, 0.6, 1.0)          # a flat wick
        # smoke
        self.smoke_mat = smoke_mat(name + '_smoke')
        self.smoke = None
        if props:
            build_prop(self, prop_pos)

    # --------------------------------------------------------------------------------------------
    def exclude_own(self, ob):
        """The flame's light does not light its own lantern / chimney / collar (Blender light linking; in the
        engine: the glass material takes the flame's light as emission, not as a specular light)."""
        if self._ll is None:
            self._ll = bpy.data.collections.new(self.light.name + '_receivers')
            self.light.light_linking.receiver_collection = self._ll
        self._ll.objects.link(ob)
        i = list(self._ll.objects).index(ob)             # collection_objects follow the objects' order
        self._ll.collection_objects[i].light_linking.link_state = 'EXCLUDE'

    # --------------------------------------------------------------------------------------------
    def update(self, v, time_s=0.0):
        p = dict(v)
        lean = float(p['lean'])
        # the card rotates rigidly for leans beyond 0.8 (a running pole); the shader bends the rest
        lim = 0.8
        rot = 0.0
        if abs(lean) > lim:
            rot = math.atan(lean) - math.copysign(math.atan(lim), lean)
            p['lean'] = math.copysign(lim, lean)
        for layer in ('body', 'mantle'):
            rgb, a = fm.shade_card(p, self.ftype, self.res, layer=layer, seed=self.seed, time_s=time_s)
            if layer == 'body':
                self.last_alpha = a if float(v['intensity']) > 0.05 else None     # an unlit card is no flame
            px = np.concatenate([rgb, a[..., None]], -1)[::-1].astype(np.float32)   # Blender rows: bottom first
            self.imgs[layer].pixels.foreach_set(px.ravel())
            self.imgs[layer].update()
            ob = self.cards[layer]
            ob.rotation_euler = (0.0, rot + self.card_tilt, 0.0)
        H = self.c['H']
        lx, ly = p['light_offset']
        self.light.location = S2B((self.base.x + lx, self.base.y + max(ly, 0.3 * H), self.base.z))
        self.light.data.energy = 4 * math.pi * self.c['cd'] * float(v['light'])
        for g in self.glass:
            g['nits'].outputs[0].default_value = g['base_nits'] * float(v['glass'])      # one signal; dark when out
            c = S2B((self.base.x + lx, self.base.y + (0.0 if g.get('wax') else 0.45 * H), self.base.z))
            g['center'].inputs['X'].default_value, g['center'].inputs['Y'].default_value, \
                g['center'].inputs['Z'].default_value = c
        wg = fm.wick_glow(v)
        for wm in self.wick_mats:
            wm.node_tree.nodes['Principled BSDF'].inputs['Emission Strength'].default_value = wg
        if self.hood is not None:
            s, tau = int(v['state']), float(v['state_t'])
            closed = 1.0 if s in (fm.CAP,) and tau > 0 else 0.0
            if s == fm.CAP:
                closed = float(fm.smoothstep(0, fm.T_CAP, tau))     # the lid takes as long as the light
            if s == fm.OUT and v.get('capped'):
                closed = 1.0
            # open: folded right back behind the cup (190 deg), seen edge-on; never standing behind the flame,
            # where its brass, lit by the flame, read as a glowing sphere round it (review 2026-11-28)
            self.hood.rotation_euler = (math.radians(-190) * (1 - closed), 0.0, 0.0)
        self._smoke(v)

    def _smoke(self, v):
        if self.smoke is not None:
            bpy.data.objects.remove(self.smoke, do_unlink=True)
            self.smoke = None
        sp = fm.smoke_path(v.get('smoke_kind'), float(v.get('smoke_t', 99)), seed=self.seed,
                           wind=float(v.get('wind', 0.0)))
        if sp is None:
            return
        pts, wid, op = sp
        bm = bmesh.new()
        lay = bm.loops.layers.color.new('op')
        rows = []
        y0 = self.base.y + 0.004
        for (x, y), w in zip(pts, wid):
            c = Vector((self.base.x + x, self.base.z - 0.001, y0 + y))
            rows.append([bm.verts.new(c + Vector((-w / 2, 0, 0))), bm.verts.new(c), bm.verts.new(c + Vector((w / 2, 0, 0)))])
        for k in range(len(rows) - 1):
            for j in range(2):
                f = bm.faces.new((rows[k][j], rows[k][j + 1], rows[k + 1][j + 1], rows[k + 1][j]))
                for loop in f.loops:
                    vi = loop.vert
                    kk = k if vi in rows[k] else k + 1
                    centre = vi is rows[kk][1]
                    o = op[kk] * (1.0 if centre else 0.0)
                    loop[lay] = (o, o, o, 1.0)
        self.smoke = mesh_ob(self.ftype + '_smoke', bm, self.smoke_mat)
        self.smoke.visible_shadow = False


def _window(ld, radius):
    """Unreal's attenuation-radius window (1 - (d/R)^4)^2 on the inverse-square falloff (as KF1)."""
    ld.use_nodes = True
    nt = ld.node_tree
    em = next(n for n in nt.nodes if n.bl_idname == 'ShaderNodeEmission')
    lp = nt.nodes.new('ShaderNodeLightPath')
    d = nt.nodes.new('ShaderNodeMath'); d.operation = 'DIVIDE'; d.inputs[1].default_value = radius
    nt.links.new(lp.outputs['Ray Length'], d.inputs[0])
    p4 = nt.nodes.new('ShaderNodeMath'); p4.operation = 'POWER'; p4.inputs[1].default_value = 4.0
    nt.links.new(d.outputs[0], p4.inputs[0])
    om = nt.nodes.new('ShaderNodeMath'); om.operation = 'SUBTRACT'; om.inputs[0].default_value = 1.0
    om.use_clamp = True
    nt.links.new(p4.outputs[0], om.inputs[1])
    sq = nt.nodes.new('ShaderNodeMath'); sq.operation = 'MULTIPLY'
    nt.links.new(om.outputs[0], sq.inputs[0]); nt.links.new(om.outputs[0], sq.inputs[1])
    nt.links.new(sq.outputs[0], em.inputs['Strength'])


# ------------------------------------------------------------------------------------------------ props
GLASS_NITS = {'panes': 3.5, 'collar': 4.0, 'chimney': 2.0}
GLASS_FALLOFF = {'panes': 0.16, 'collar': 0.05, 'chimney': 0.09}


def _band_glass(rig, name, falloff=None, floor=0.25, nits=None):
    band = fm.BANDS[rig.band] if rig.band else '#FFE6C8'
    kind = rig.c['glass']
    c = S2B((rig.base.x, rig.base.y + 0.45 * rig.c['H'], rig.base.z))
    if nits is None:
        nits = 1.1 if rig.ftype == 'lokum' else GLASS_NITS[kind]       # Lokum's panes <= 1.2 nits (KF1 review)
    m, h = glass_band_mat(name, band, nits, tuple(c),
                          falloff=falloff or GLASS_FALLOFF[kind], floor=floor)
    rig.glass.append(h)
    return m


def build_prop(rig, prop_pos=None):
    t, b = rig.ftype, rig.base
    brass = principled('brass', '#8A6A3A', rough=0.35, metal=1.0)
    iron = principled('iron', '#2B2A28', rough=0.6, metal=0.8)
    if t in ('lantern', 'lokum'):
        aid, dy = ('sat_door_lantern', 0.117) if t == 'lantern' else ('cmn_lokum_lantern', 0.049)
        ob = asset(aid, (b.x, b.y - dy, b.z))
        gm = _band_glass(rig, rig.ftype + '_glass', floor=0.45)
        for slot in ob.material_slots:
            nm = slot.material.name.split('.')[0] if slot.material else ''
            if nm.startswith('glass'):
                slot.material = gm
            elif nm.startswith('emit_fire'):
                slot.material = invisible()
        rig.prop = ob
        rig.exclude_own(ob)
    elif t == 'taper':
        # the wax is not lit by its own flame (a point light 1 cm away clipped it to pure white, brighter than
        # the flame: an LED stick); its glow near the flame is a small emission that follows the one signal
        wax = wax_mat(rig, 'wax', '#CDBB98')
        L = 0.24
        rig.wax = cyl('taper_wax', 0.0038, L, wax, (b.x, b.y - L, b.z), segs=12)
        rig.exclude_own(rig.wax)
        paper = _band_glass(rig, 'taper_collar', falloff=0.12, floor=0.35, nits=2.5)
        # the paper collar: a short cone of paper round the taper, 9 cm below the flame (a drip guard)
        rig.exclude_own(lathe('taper_collar', [(0.004, 0.0), (0.016, 0.012), (0.019, 0.016)], paper,
                              (b.x, b.y - 0.11, b.z), segs=20))
    elif t == 'pole':
        ash = principled('ash', '#6B5646', rough=0.55)
        cyl('pole_shaft', 0.013, 0.35, ash, (b.x, b.y - 0.40, b.z), segs=12)
        cyl('pole_sleeve', 0.0145, 0.03, brass, (b.x, b.y - 0.08, b.z), segs=14)
        cyl('pole_cup', 0.0225, 0.032, brass, (b.x, b.y - 0.030, b.z), segs=18, cap=True)
        gm = _band_glass(rig, 'pole_collar', falloff=0.05, floor=0.4, nits=4.0)
        rig.exclude_own(cyl('pole_collar', 0.0235, 0.008, gm, (b.x, b.y - 0.050, b.z), segs=18))
        # the slotted lid, hinged at the back (+Z), open by default
        lid_me = bmesh.new()
        bmesh.ops.create_cone(lid_me, cap_ends=True, segments=18, radius1=0.024, radius2=0.021, depth=0.006)
        bmesh.ops.translate(lid_me, vec=Vector((0, -0.024, 0.003)), verts=lid_me.verts)
        hinge = link(bpy.data.objects.new('pole_hinge', None))
        hinge.location = S2B((b.x, b.y + 0.002, b.z + 0.024))
        lid = mesh_ob('pole_lid', lid_me, brass, parent=hinge)
        rig.exclude_own(lid)
        lid.visible_shadow = False        # the open lid stands behind the flame: it must not shadow the wall
        rig.hood = hinge
        # the forged hook beside the cup
        bm = bmesh.new()
        bmesh.ops.create_circle(bm, segments=20, radius=0.035)
        hook_pts = []
        for i in range(15):
            a = math.radians(-90 + 250 * i / 14)
            hook_pts.append((b.x - 0.055 + 0.03 * math.cos(a), b.y + 0.02 + 0.03 * math.sin(a)))
        bm.free()
        for i in range(len(hook_pts) - 1):
            (x0, y0), (x1, y1) = hook_pts[i], hook_pts[i + 1]
            seg = cyl('hook%d' % i, 0.004, math.hypot(x1 - x0, y1 - y0), iron, (x0, y0, b.z), segs=6)
            seg.rotation_euler = (0, math.atan2(x1 - x0, y1 - y0), 0)
        stem = cyl('hook_stem', 0.005, 0.09, iron, (b.x - 0.025, b.y - 0.07, b.z), segs=6)
    elif t == 'oil_lamp':
        tin = principled('tin', '#77756E', rough=0.5, metal=0.7)
        # bracket arm from the wall (at prop_pos or 0.25 m behind)
        wz = prop_pos[2] if prop_pos else b.z + 0.25
        arm = box('lamp_arm', (0.012, 0.012, wz - b.z), iron, (b.x, b.y - 0.07, (wz + b.z) / 2))
        box('lamp_arm2', (0.010, 0.18, 0.010), iron, (b.x, b.y - 0.15, wz - 0.01))
        lathe('lamp_font', [(0.0, 0.0), (0.035, 0.002), (0.042, 0.025), (0.030, 0.045), (0.012, 0.052), (0.0, 0.053)],
              brass, (b.x, b.y - 0.062, b.z))
        cyl('lamp_burner', 0.016, 0.014, brass, (b.x, b.y - 0.012, b.z), segs=14)
        gm = _band_glass(rig, 'lamp_chimney', floor=0.35)
        rig.exclude_own(lathe('lamp_chimney', [(0.020, 0.0), (0.030, 0.012), (0.036, 0.035), (0.032, 0.06),
                                               (0.019, 0.085), (0.016, 0.12), (0.017, 0.15)], gm,
                              (b.x, b.y - 0.004, b.z), segs=24))
        # the pierced-tin crown (the numeral's piercings are not cut in this look-dev)
        lathe('lamp_crown', [(0.024, 0.0), (0.040, 0.02), (0.040, 0.045), (0.012, 0.07), (0.0, 0.075)],
              tin, (b.x, b.y + 0.15, b.z), segs=16)
    elif t == 'oven':
        pass   # the oven mouth is built by the stage (flame_stage.oven_mouth)
    elif t == 'match':
        wood = principled('matchwood', '#C9AE86', rough=0.8)
        char = principled('char', '#16110E', rough=0.9)
        st = cyl('match_stick', 0.0011, 0.046, wood, (b.x, b.y - 0.050, b.z), segs=6)
        cyl('match_char', 0.0012, 0.008, char, (b.x, b.y - 0.006, b.z), segs=6)
        cyl('match_head', 0.0022, 0.005, principled('head', '#3A1E16', rough=0.9), (b.x, b.y - 0.004, b.z), segs=8)
    elif t == 'lighter':
        plastic = principled('lighter_plastic', '#3E6B55', rough=0.25, trans=0.35)
        steel = principled('steel', '#9A9A98', rough=0.3, metal=1.0)
        box('lighter_body', (0.024, 0.065, 0.012), plastic, (b.x, b.y - 0.045, b.z))
        box('lighter_hood', (0.022, 0.012, 0.012), steel, (b.x + 0.002, b.y - 0.006, b.z))
        cw = cyl('lighter_wheel', 0.0045, 0.008, steel, (b.x - 0.007, b.y - 0.004, b.z - 0.004), segs=12)
        cw.rotation_euler = (math.pi / 2, 0, 0)


def wax_mat(rig, name, hexc, peak=5.0, falloff=0.06):
    """Wax: a warm diffuse body plus a soft emission near the flame (translucent wax glows where the flame
    sits), driven like the glass: peak nits x the flame's glass signal, falling off with the distance."""
    m = principled(name, hexc, rough=0.5)
    nt = m.node_tree
    bs = nt.nodes['Principled BSDF']
    bs.inputs['Emission Color'].default_value = (*srgb('#FFB46B'), 1)
    geo = nt.nodes.new('ShaderNodeNewGeometry')
    cen = nt.nodes.new('ShaderNodeCombineXYZ')
    c = S2B((rig.base.x, rig.base.y, rig.base.z))
    cen.inputs['X'].default_value, cen.inputs['Y'].default_value, cen.inputs['Z'].default_value = c
    d = nt.nodes.new('ShaderNodeVectorMath'); d.operation = 'DISTANCE'
    nt.links.new(geo.outputs['Position'], d.inputs[0]); nt.links.new(cen.outputs[0], d.inputs[1])
    dv = nt.nodes.new('ShaderNodeMath'); dv.operation = 'DIVIDE'; dv.inputs[1].default_value = falloff
    nt.links.new(d.outputs['Value'], dv.inputs[0])
    sq = nt.nodes.new('ShaderNodeMath'); sq.operation = 'MULTIPLY'
    nt.links.new(dv.outputs[0], sq.inputs[0]); nt.links.new(dv.outputs[0], sq.inputs[1])
    ng = nt.nodes.new('ShaderNodeMath'); ng.operation = 'MULTIPLY'; ng.inputs[1].default_value = -1.0
    nt.links.new(sq.outputs[0], ng.inputs[0])
    ex = nt.nodes.new('ShaderNodeMath'); ex.operation = 'EXPONENT'
    nt.links.new(ng.outputs[0], ex.inputs[0])
    nv = nt.nodes.new('ShaderNodeValue'); nv.outputs[0].default_value = peak
    mul = nt.nodes.new('ShaderNodeMath'); mul.operation = 'MULTIPLY'
    nt.links.new(ex.outputs[0], mul.inputs[0]); nt.links.new(nv.outputs[0], mul.inputs[1])
    nt.links.new(mul.outputs[0], bs.inputs['Emission Strength'])
    # driven by update() like a glass (its centre is re-set to the flame; the wick top is close enough)
    rig.glass.append({'nits': nv, 'center': cen, 'base_nits': peak, 'emission': None, 'wax': True})
    return m


def invisible():
    m = bpy.data.materials.get('invisible')
    if m is None:
        m = bpy.data.materials.new('invisible')
        nt = m.node_tree
        nt.nodes.clear()
        o = nt.nodes.new('ShaderNodeOutputMaterial')
        tr = nt.nodes.new('ShaderNodeBsdfTransparent')
        nt.links.new(tr.outputs[0], o.inputs['Surface'])
    return m


# ------------------------------------------------------------------------------------------------ the counter-examples
def bulb_lamp(pos_s, cd=15.0, nits=40.0, kind='bulb', radius=None):
    """The electric lamp (ART 5.3: a bulb hums, a flame flickers): an enamel shade over a bare 2700 K bulb,
    steady; or Saatli's municipal fluorescent tube (SAATLI 2.2: flat, greenish-white, no glass colour)."""
    if kind == 'bulb':
        enamel = principled('enamel', '#2F4A3C', rough=0.25)
        inner = principled('enamel_in', '#E8E4DA', rough=0.3)
        lathe('shade_out', [(0.012, 0.09), (0.03, 0.08), (0.11, 0.02), (0.15, 0.0)], enamel, (pos_s[0], pos_s[1] - 0.06, pos_s[2]))
        lathe('shade_in', [(0.148, -0.001), (0.108, 0.019), (0.029, 0.079), (0.011, 0.089)], inner,
              (pos_s[0], pos_s[1] - 0.06, pos_s[2]))
        glow = principled('bulb_glass', '#FFD1A0', rough=0.2, emit='#FFD1A0', emit_nits=nits)
        bm = bmesh.new()
        bmesh.ops.create_uvsphere(bm, u_segments=16, v_segments=10, radius=0.03)
        ob = mesh_ob('bulb', bm, glow)
        ob.location = S2B((pos_s[0], pos_s[1] - 0.04, pos_s[2]))
        ob.scale = (1, 1, 1.25)
        ld = bpy.data.lights.new('bulb_light', 'SPOT')
        ld.spot_size = math.radians(130)
        ld.spot_blend = 0.6
        ld.energy = 4 * math.pi * cd
        ld.color = srgb('#FFD1A0')
        ld.shadow_soft_size = 0.03
        lo = link(bpy.data.objects.new('bulb_light', ld))
        lo.location = S2B((pos_s[0], pos_s[1] - 0.05, pos_s[2]))
        lo.rotation_euler = (0, 0, 0)        # spot looks down -Z (Blender) = down
    else:
        cold = principled('tube', '#E2EEE4', rough=0.2, emit='#E2EEE4', emit_nits=nits)
        t = cyl('tube', 0.013, 0.6, cold, (pos_s[0] - 0.3, pos_s[1], pos_s[2]), segs=12)
        t.rotation_euler = (0, math.pi / 2, 0)
        box('tube_fixture', (0.66, 0.03, 0.05), principled('fixture', '#8C8E8A', rough=0.5), (pos_s[0], pos_s[1] + 0.03, pos_s[2] + 0.01))
        ld = bpy.data.lights.new('tube_light', 'AREA')
        ld.shape = 'RECTANGLE'
        ld.size, ld.size_y = 0.6, 0.03
        ld.energy = cd * 4.0
        ld.color = srgb('#E2EEE4')
        lo = link(bpy.data.objects.new('tube_light', ld))
        lo.location = S2B((pos_s[0], pos_s[1] - 0.02, pos_s[2]))
    if radius:
        _window(ld, radius)
    return ld
