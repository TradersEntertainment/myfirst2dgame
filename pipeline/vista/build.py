"""Build a vista in Blender (bpy module, Cycles CPU) and bake its layers as relightable plates.

Every depth layer is rendered ALONE (the other layers stay in the scene, invisible to the camera but
casting shadows) through the same camera, into one multilayer EXR with the passes the compositor and
the engine need: alpha, albedo (Diffuse Color), lighting by the key light (Diffuse Direct, i.e. the
sun or moon with shadows), ambient occlusion, normal, position (W), emission (window ids).

    plates/<layer>__<light>.exr      light = 'k<i>' (key light i of the spec) or 'none'

Run through `python -m vista.run` (it calls build_and_bake in this process; bpy is a module here).
"""
import math
import os
import time

import numpy as np

from . import land, world, near

LAYER_EXR_CODEC = 'ZIP'


# ---------------------------------------------------------------------------------------------
# camera geometry shared with the compositor (no bpy)
# ---------------------------------------------------------------------------------------------

class Cam(object):
    def __init__(self, c, width, overscan=0.0):
        self.pos = np.array(c['pos_W'], float)
        self.yaw, self.pitch, self.vfov = float(c['yaw']), float(c['pitch']), float(c['vfov'])
        self.aspect = float(c['aspect'])
        self.w0 = int(width)
        self.h = int(round(width / self.aspect))
        self.overscan = float(overscan)
        self.w = int(round(self.w0 * (1 + overscan)))
        self.ty = math.tan(math.radians(self.vfov) / 2)
        self.tx0 = self.ty * self.aspect
        y, p = math.radians(self.yaw), math.radians(self.pitch)
        self.f = np.array([math.sin(y) * math.cos(p), math.cos(y) * math.cos(p), math.sin(p)])
        self.r = np.array([math.cos(y), -math.sin(y), 0.0])
        self.u = np.cross(self.r, self.f)
        self.hfov0 = math.degrees(2 * math.atan(self.tx0))

    def pixel_dirs(self):
        j = np.arange(self.w) + 0.5
        i = np.arange(self.h) + 0.5
        x = (2.0 * j / self.w0 - 1.0) * self.tx0
        y = (1.0 - 2.0 * i / self.h) * self.ty
        Y, X = np.meshgrid(y, x, indexing='ij')
        d = self.f + X[..., None] * self.r + Y[..., None] * self.u
        return d / np.linalg.norm(d, axis=-1, keepdims=True)

    def project(self, P):
        """W points (...,3) -> pixel x, y, depth along the axis, distance."""
        v = np.asarray(P, float) - self.pos
        z = v @ self.f
        zz = np.where(z > 1e-6, z, 1e-6)
        x = (v @ self.r) / zz
        y = (v @ self.u) / zz
        px = (x / self.tx0 + 1.0) * 0.5 * self.w0 - 0.5
        py = (1.0 - y / self.ty) * 0.5 * self.h - 0.5
        return px, py, z, np.linalg.norm(v, axis=-1)

    def az_range(self, margin=4.0):
        half = math.degrees(math.atan(self.tx0 * (1 + 2 * self.overscan))) if self.overscan else self.hfov0 / 2
        left = self.yaw - self.hfov0 / 2 - margin
        right = self.yaw + (half if self.overscan else self.hfov0 / 2) + margin
        if self.overscan:
            # the overscan extends to the right only: right edge direction
            xr = (2.0 * self.w / self.w0 - 1.0) * self.tx0
            ang = math.degrees(math.atan2(xr, 1.0))
            right = self.yaw + ang + margin
        return left, right

    def drop(self, P):
        d = np.hypot(P[..., 0] - self.pos[0], P[..., 1] - self.pos[1])
        return land.apparent_drop(d)


# ---------------------------------------------------------------------------------------------
# terrain: a polar band per layer (its resolution follows the pixel size), with land-cover colours
# ---------------------------------------------------------------------------------------------

def terrain_band(cam, r0, r1, az_step=0.05, dr_rel=0.006, el_cut=True):
    a0, a1 = cam.az_range(margin=3.0)
    na = int((a1 - a0) / az_step) + 2
    nr = max(2, int(math.log(r1 / r0) / dr_rel) + 2)
    az = np.linspace(a0, a1, na)
    rr = r0 * np.exp(np.linspace(0, math.log(r1 / r0), nr))
    R, A = np.meshgrid(rr, np.radians(az), indexing='ij')
    X = cam.pos[0] + R * np.sin(A)
    Y = cam.pos[1] + R * np.cos(A)
    H = land.relief(X, Y)
    H2, riser, band = land.terraces(X, Y, H)
    H = H2
    # slope for cover (finite differences on the grid, metres)
    gy, gx = np.gradient(H)
    dr = np.gradient(rr)[:, None]
    darc = R * math.radians(az_step)
    slope = np.hypot(gy / dr, gx / np.maximum(darc, 1e-3))
    col = terrain_albedo(X, Y, H, slope, riser, R)
    Z = H - land.apparent_drop(R)
    V = np.stack([X, Y, Z], -1).reshape(-1, 3)
    idx = np.arange(nr * na).reshape(nr, na)
    a = idx[:-1, :-1].ravel()
    b = idx[:-1, 1:].ravel()
    c = idx[1:, 1:].ravel()
    d = idx[1:, :-1].ravel()
    F = np.concatenate([np.stack([a, b, c], 1), np.stack([a, c, d], 1)])
    # drop faces wholly below the sea (the sea is drawn by the compositor) and faces far below frame
    hv = H.ravel()
    keep = (hv[F] > 0.3).any(1)
    if el_cut:
        el = np.degrees(np.arctan2(Z.ravel() - cam.pos[2], R.ravel()))
        bottom = cam.pitch - cam.vfov / 2 - 6.0
        keep &= (el[F] > bottom).any(1)
    F = F[keep]
    return V, F, col.reshape(-1, 3)


def _parcels(X, Y, seed, size):
    """Field parcels: a jittered, slightly rotated grid; one hash per parcel."""
    ang = 0.35
    u = X * math.cos(ang) + Y * math.sin(ang)
    v = -X * math.sin(ang) + Y * math.cos(ang)
    iu = np.floor(u / size[0] + 0.3 * land.vnoise(v / 300.0, u / 300.0, seed))
    iv = np.floor(v / size[1] + 0.3 * land.vnoise(u / 260.0, v / 260.0, seed + 1))
    return land._hash2(iu, iv, seed)


def terrain_albedo(X, Y, H, slope, riser, R):
    c = land.cover(X, Y, H, slope)
    n = land.vnoise(X / 37.0, Y / 37.0, 3)
    n2 = land.vnoise(X / 9.0, Y / 9.0, 4)
    out = np.zeros(X.shape + (3,))
    # plain fields: ploughed red-brown, cotton stubble, sprouting wheat, an orchard, fallow
    ph = _parcels(X, Y, 11, (160.0, 110.0))
    plough = np.array([0.17, 0.115, 0.075])
    stubble = np.array([0.28, 0.24, 0.16])
    sprout = np.array([0.13, 0.15, 0.075])
    fallow = np.array([0.22, 0.19, 0.13])
    orch = np.array([0.11, 0.115, 0.08])
    field = np.where((ph < 0.3)[..., None], plough, np.where((ph < 0.52)[..., None], stubble,
                     np.where((ph < 0.72)[..., None], sprout, np.where((ph < 0.86)[..., None], fallow, orch))))
    field = field * (0.9 + 0.2 * n)[..., None]
    # olive belt ground: red-brown earth, greening grass; canopy as dots beyond the instanced trees
    earth = np.array([0.20, 0.15, 0.10]) * (0.85 + 0.3 * n)[..., None]
    grass = np.array([0.14, 0.15, 0.09])
    ground = earth * 0.6 + grass * 0.4
    dots = np.clip((n2 - 0.42) * 4.0, 0, 1) * np.clip((R - 1800.0) / 600.0, 0, 1)
    olive = ground * (1 - dots[..., None] * 0.55) + np.array([0.07, 0.08, 0.06]) * dots[..., None] * 0.55
    maquis = np.array([0.065, 0.075, 0.05]) * (0.8 + 0.4 * n2)[..., None]
    # terebinth's wine-red patches in the maquis
    tere = np.clip((land.vnoise(X / 60.0, Y / 60.0, 8) - 0.72) * 5, 0, 1)
    maquis = maquis * (1 - 0.6 * tere[..., None]) + np.array([0.14, 0.06, 0.05]) * 0.6 * tere[..., None]
    pine = np.array([0.08, 0.095, 0.05]) * (0.8 + 0.5 * n2)[..., None]
    rock = np.array([0.40, 0.385, 0.35]) * (0.8 + 0.3 * n)[..., None]
    burn = np.array([0.15, 0.14, 0.13])
    town = np.array([0.24, 0.20, 0.16]) * (0.85 + 0.3 * n2)[..., None]
    reed = np.array([0.30, 0.26, 0.17])
    island = np.array([0.13, 0.13, 0.11]) * (0.8 + 0.3 * n)[..., None] + np.array([0.12, 0.12, 0.11]) * c['rock'][..., None]
    w = {}
    tot = np.zeros(X.shape)
    for k, arr in (('field', field), ('olive', olive), ('maquis', maquis), ('pine', pine)):
        w[k] = c[k]
        out += arr * c[k][..., None]
        tot += c[k]
    out = out / np.maximum(tot, 1e-3)[..., None]
    out = out * (1 - c['burn'][..., None]) + burn * c['burn'][..., None]
    out = out * (1 - c['rock'][..., None]) + rock * c['rock'][..., None]
    out = out * (1 - c['reed'][..., None] * 0.7) + reed * c['reed'][..., None] * 0.7
    tw = np.clip(c['town'], 0, 1)[..., None]
    out = out * (1 - tw) + town * tw
    isl = c['island'][..., None]
    out = out * (1 - isl) + island * isl
    # dry-stone risers: a lighter stone line
    rz = np.clip(riser, 0, 1)[..., None] * 0.85
    out = out * (1 - rz) + np.array([0.33, 0.31, 0.28]) * rz
    # the road on the plain (x ~ -1350, wavy), pale
    road = np.exp(-((X - (-1350.0 + 30.0 * np.sin(Y / 900.0))) / 3.5) ** 2) * (Y > -2500) * (Y < 8800)
    out = out * (1 - road[..., None]) + np.array([0.30, 0.29, 0.27]) * road[..., None]
    # the stream to the sea (dark line with reeds)
    stream = np.exp(-((Y - 90.0 - 15 * np.sin(X / 200.0)) / 4.0) ** 2) * (X < -100)
    out = out * (1 - stream[..., None]) + np.array([0.05, 0.06, 0.06]) * stream[..., None]
    return out


def caster_terrain(cam, radius=14000.0, cell=70.0):
    """Coarse terrain outside the camera's wedge: casts shadows (the ridge on the town at dawn, the
    island on the sea at dusk), never seen."""
    xs = np.arange(cam.pos[0] - radius, cam.pos[0] + radius, cell)
    ys = np.arange(cam.pos[1] - radius, cam.pos[1] + radius, cell)
    X, Y = np.meshgrid(xs, ys, indexing='ij')
    H = land.relief(X, Y, detail=False) - 4.0
    R = np.hypot(X - cam.pos[0], Y - cam.pos[1])
    Z = H - land.apparent_drop(R)
    nx, ny = X.shape
    idx = np.arange(nx * ny).reshape(nx, ny)
    a, b, c, d = idx[:-1, :-1].ravel(), idx[1:, :-1].ravel(), idx[1:, 1:].ravel(), idx[:-1, 1:].ravel()
    F = np.concatenate([np.stack([a, b, c], 1), np.stack([a, c, d], 1)])
    V = np.stack([X, Y, Z], -1).reshape(-1, 3)
    az = np.degrees(np.arctan2(X - cam.pos[0], Y - cam.pos[1])).ravel()
    a0, a1 = cam.az_range(margin=1.0)
    daz = (az - a0 + 180) % 360 - 180
    inwedge = (daz > 0) & (daz < (a1 - a0)) & (R.ravel() < 60000)
    keep = ~inwedge[F].all(1) & (H.ravel()[F] > 0).any(1)
    return V, F[keep]


# ---------------------------------------------------------------------------------------------
# Blender
# ---------------------------------------------------------------------------------------------

def _bpy():
    import bpy
    return bpy


def make_material(bpy):
    m = bpy.data.materials.new('vista_mat')
    m.use_nodes = True
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = nt.nodes.new('ShaderNodeOutputMaterial')
    att = nt.nodes.new('ShaderNodeAttribute')
    att.attribute_name = 'Col'
    dif = nt.nodes.new('ShaderNodeBsdfDiffuse')
    nt.links.new(att.outputs['Color'], dif.inputs['Color'])
    ate = nt.nodes.new('ShaderNodeAttribute')
    ate.attribute_name = 'Emit'
    em = nt.nodes.new('ShaderNodeEmission')
    em.inputs['Strength'].default_value = 1.0
    nt.links.new(ate.outputs['Color'], em.inputs['Color'])
    add = nt.nodes.new('ShaderNodeAddShader')
    nt.links.new(dif.outputs[0], add.inputs[0])
    nt.links.new(em.outputs[0], add.inputs[1])
    nt.links.new(add.outputs[0], out.inputs['Surface'])
    return m


def make_mesh(bpy, name, V, F, col=None, col_domain='POINT', emit=None, smooth=False, mat=None):
    me = bpy.data.meshes.new(name)
    nv, nf = len(V), len(F)
    me.vertices.add(nv)
    me.vertices.foreach_set('co', V.astype(np.float32).ravel())
    me.loops.add(nf * 3)
    me.loops.foreach_set('vertex_index', F.astype(np.int32).ravel())
    me.polygons.add(nf)
    me.polygons.foreach_set('loop_start', np.arange(0, nf * 3, 3, dtype=np.int32))
    me.update(calc_edges=True)
    if col is not None:
        at = me.attributes.new('Col', 'FLOAT_COLOR', col_domain)
        c4 = np.concatenate([col, np.ones((len(col), 1))], 1).astype(np.float32)
        at.data.foreach_set('color', c4.ravel())
    if emit is not None and np.any(emit > 0):
        at = me.attributes.new('Emit', 'FLOAT_COLOR', 'FACE')
        e4 = np.concatenate([emit, np.ones((len(emit), 1))], 1).astype(np.float32)
        at.data.foreach_set('color', e4.ravel())
    # Blender 4.1+: a mesh without the sharp_face attribute is smooth-shaded, which turns every box
    # into a drum; set it explicitly both ways
    me.polygons.foreach_set('use_smooth', np.full(nf, bool(smooth)))
    if mat is not None:
        me.materials.append(mat)
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def merge_parts(parts, cam):
    V, F, C, E = [], [], [], []
    base = 0
    for p in parts:
        v = p['verts'].copy()
        v[:, 2] -= cam.drop(v)
        V.append(v)
        F.append(p['faces'] + base)
        C.append(p['col'])
        E.append(p['emit'])
        base += len(v)
    if not V:
        return None
    return np.concatenate(V), np.concatenate(F), np.concatenate(C), np.concatenate(E)


def collect_world(spec, cam):
    """All parts of the town relevant to this camera, culled to the view wedge."""
    a0, a1 = cam.az_range(margin=5.0)
    cxy = cam.pos[:2]
    content = spec.get('content', {})
    lit = content.get('windows')

    def cull(x, y):
        return world._in_view(cxy, x, y, 6000, a0, a1)
    parts = []
    t = time.time()
    parts += world.town_houses(lit=lit, cull=cull)
    print('  houses: %d (%.1fs)' % (len(parts), time.time() - t))
    parts.append(world.tower())
    parts += world.mosque()
    parts += world.cemetery()
    parts += world.press_and_gate()
    gr = content.get('olives', {})
    t = time.time()
    og = world.olive_grove(cxy, gr.get('rmin', 40.0), gr.get('rmax', 2200.0), a0, a1,
                           harvest=gr.get('harvest', False), density=gr.get('density', 1.0))
    parts += og
    print('  olives+nets: %d (%.1fs)' % (len(og), time.time() - t))
    if gr.get('harvest'):
        for (tx, ty, tyaw) in gr.get('tractors', []):
            parts.append(world.tractor(tx, ty, tyaw))
    season = content.get('season', {})
    parts += world.plain_planting(cxy, 12000, a0, a1, bare=season.get('poplars_bare', 0.35),
                                  planes_bare=season.get('planes_bare', 0.0))
    parts += world.huts(cxy, 200, 5000, a0, a1)
    # ravine planes and garden trees inside the town
    rng = world.rng_for('town-trees')
    for k in range(70):
        x, y = rng.uniform(-400, 380), rng.uniform(-250, 360)
        if 60 < y < 115 or abs(x) < 45 and abs(y) < 40:
            continue
        if not cull(x, y):
            continue
        if rng.random_sample() < 0.5:
            parts.append(world.olive_tree(rng, x, y, 0.9, trunk=True))
        else:
            parts.append(world.plane_tree(rng, x, y, rng.uniform(7, 11), colours=[(0.16, 0.13, 0.06), (0.12, 0.11, 0.06)]))
    # two old houses' cypresses (the only cypresses outside cemetery and mosque)
    parts.append(world.cypress(world.rng_for('hc1'), 150, 205, 13))
    parts.append(world.cypress(world.rng_for('hc2'), -210, -120, 12))
    # the study's own near dressing
    for item in spec.get('near', []):
        parts += near.build(item, spec)
    # cull parts out of view / behind the camera
    keep = []
    for p in parts:
        a = p['anchor']
        dx, dy = a[0] - cxy[0], a[1] - cxy[1]
        if p.get('tag', '').startswith('near') or world._in_view(cxy, a[0], a[1], 60000, a0, a1):
            keep.append(p)
    return keep


def layer_of(dist, layers):
    for L in layers:
        if L['range'][0] <= dist < L['range'][1]:
            return L['id']
    return None


def build_and_bake(spec, out_dir, width, samples, overscan=0.0, layers_only=None, lights=None,
                   cam_override=None, quick=False):
    bpy = _bpy()
    os.makedirs(out_dir, exist_ok=True)
    camspec = dict(spec['camera'])
    if cam_override:
        camspec.update(cam_override)
    cam = Cam(camspec, width, overscan)
    t0 = time.time()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = samples
    sc.cycles.use_denoising = False
    sc.cycles.max_bounces = 2
    sc.cycles.diffuse_bounces = 1
    sc.render.threads_mode = 'FIXED'
    sc.render.threads = 2
    sc.render.resolution_x, sc.render.resolution_y = cam.w, cam.h
    sc.render.resolution_percentage = 100
    sc.render.film_transparent = True
    sc.render.filter_size = 1.2
    wd = bpy.data.worlds.new('w')
    sc.world = wd
    wd.use_nodes = True
    wd.node_tree.nodes['Background'].inputs[1].default_value = 0.0
    wd.light_settings.distance = spec.get('ao_distance', 9.0)
    vl = sc.view_layers[0]
    for p in ('use_pass_diffuse_color', 'use_pass_diffuse_direct', 'use_pass_emit', 'use_pass_normal',
              'use_pass_position', 'use_pass_ambient_occlusion'):
        setattr(vl, p, True)
    s = sc.render.image_settings
    s.media_type = 'MULTI_LAYER_IMAGE'
    s.file_format = 'OPEN_EXR_MULTILAYER'
    s.exr_codec = LAYER_EXR_CODEC
    s.color_depth = '32'
    # camera
    cd = bpy.data.cameras.new('cam')
    cd.sensor_fit = 'VERTICAL'
    cd.sensor_height = 24.0
    cd.lens = 12.0 / cam.ty
    cd.clip_start = 0.3
    cd.clip_end = 120000.0
    if overscan:
        cd.shift_x = (overscan / 2.0) / (1.0 + overscan)
    co = bpy.data.objects.new('cam', cd)
    sc.collection.objects.link(co)
    sc.camera = co
    co.location = tuple(cam.pos)
    co.rotation_euler = (math.radians(90 + cam.pitch), 0.0, math.radians(-cam.yaw))
    mat = make_material(bpy)
    # geometry
    layers = spec['layers']
    objs = {L['id']: [] for L in layers}
    print('building world ...')
    parts = collect_world(spec, cam)
    by = {L['id']: [] for L in layers}
    for p in parts:
        a = p['anchor']
        if p.get('layer'):
            by[p['layer']].append(p)
            continue
        dist = math.hypot(a[0] - cam.pos[0], a[1] - cam.pos[1])
        lid = layer_of(dist, layers)
        if lid:
            by[lid].append(p)
    for L in layers:
        r0, r1 = L['range']
        if L.get('terrain', True) and r1 > 8:
            tr0 = max(r0, 6.0)
            V, F, C = terrain_band(cam, tr0, r1, az_step=L.get('az_step', 0.05), dr_rel=L.get('dr_rel', 0.006))
            if len(F):
                objs[L['id']].append(make_mesh(bpy, 'terrain_' + L['id'], V, F, C, 'POINT', smooth=True, mat=mat))
        organic = ('olive', 'plane', 'cypress', 'poplar', 'eucalyptus', 'persimmon', 'planebranch')
        for grp, smooth in (([p for p in by[L['id']] if p['kind'] in organic], True),
                            ([p for p in by[L['id']] if p['kind'] not in organic], False)):
            m = merge_parts(grp, cam)
            if m is not None:
                V, F, C, E = m
                objs[L['id']].append(make_mesh(bpy, 'parts_%s_%d' % (L['id'], smooth), V, F, C, 'FACE', emit=E,
                                               smooth=smooth, mat=mat))
        print('  layer %s: %d parts' % (L['id'], len(by[L['id']])))
    V, F = caster_terrain(cam)
    caster = make_mesh(bpy, 'caster', V, F, np.full((len(V), 3), 0.2), 'POINT', mat=mat)
    caster.visible_camera = False
    print('scene built in %.1fs' % (time.time() - t0))
    # key lights
    lights = lights if lights is not None else spec.get('_lights', [])
    lamp = bpy.data.lights.new('key', 'SUN')
    lamp.energy = 1.0
    lamp.angle = math.radians(0.53)
    lo = bpy.data.objects.new('key', lamp)
    sc.collection.objects.link(lo)
    from mathutils import Vector
    written = []
    todo = [L for L in layers if not layers_only or L['id'] in layers_only]
    keys_all = list(enumerate(lights)) if lights else [(None, None)]
    multi = set(spec.get('multi_key_layers', []))
    for L in todo:
        keys = keys_all if L['id'] in multi else keys_all[:1]
        for ob_list_id, obl in objs.items():
            for ob in obl:
                ob.visible_camera = (ob_list_id == L['id'])
        if not objs[L['id']]:
            continue
        for ki, kdir in keys:
            if kdir is None or kdir[2] < -0.02:
                lamp.energy = 0.0
                tag = 'none'
            else:
                lamp.energy = 1.0
                lo.rotation_euler = Vector(kdir).to_track_quat('Z', 'Y').to_euler()
                tag = 'k%d' % ki
            path = os.path.join(out_dir, '%s__%s.exr' % (L['id'], tag))
            sc.render.filepath = path
            t = time.time()
            bpy.ops.render.render(write_still=True)
            print('  rendered %s %s  %.1fs' % (L['id'], tag, time.time() - t))
            written.append(path)
    # camera record and the extras the compositor draws (smoke, rings, wires) with their layers
    import json
    chim = []
    for lid, pl in by.items():
        for p in pl:
            for c in p.get('chimneys', []):
                chim.append(dict(layer=lid, pos=[float(c[0]), float(c[1]), float(c[2] - cam.drop(np.array([c]))[0])],
                                 kind=p['kind']))
    ring = []
    for lid, pl in by.items():
        for p in pl:
            if 'ring' in p:
                ring = dict(layer=lid, pos=[[float(a), float(b), float(c - cam.drop(np.array([[a, b, c]]))[0])] for a, b, c in p['ring']])
    json.dump(dict(camera=camspec, width=cam.w0, height=cam.h, overscan=overscan, lights=lights,
                   layers=[L['id'] for L in layers], chimneys=chim, ring=ring),
              open(os.path.join(out_dir, 'plates.json'), 'w'), indent=1)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    return written
