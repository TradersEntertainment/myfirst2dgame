"""Render Hour Garden frames with a switchable cue stack.

usage (inside the venv python):
  python render.py --frames T0d,T1,... --layers all|1|1,2,3,5,6 --res 960x540 --spp 24 \
                   --out /tmp/sunturn-hourlight/renders --tag baseline [--cfg '{"day": {...}}'] [--cfgfile f.json]

Layers (MECHANIC 4): 1 state changes (always on), 2 mote ring, 3 pool light in the band colour,
5 lantern / lamp glass in the band colour, 6 optional dressing (ground disc, "little sun").
Extra look-dev switches live in the cfg (rim, sun_patch, ...), off in the baseline.
"""
import argparse
import copy
import json
import math
import os
import random
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build as BL  # noqa: E402  (sets up paths, imports bpy)
import bpy  # noqa: E402
from mathutils import Vector  # noqa: E402

import sbk  # noqa: E402
import look as LK  # noqa: E402
import hourgarden as HG  # noqa: E402

# ------------------------------------------------------------------------------------------
# cue values. BASELINE = the design's own values (MECHANIC 4, CORE_DELTA 1.1, 3, 4.2, 4.3)
# ------------------------------------------------------------------------------------------
BASE = {
    'common': dict(
        mote_per_m=6.5, mote_min=8, mote_max=24, mote_size=0.025,
        light_blend=0.7, light_cd_lokum=12.0, light_cd_lamp=25.0, light_radius=0.03,
        glass_nits=12.0, window_nits=10.0, window_spill=2.0,
        disc_on=True, little_sun_on=False, little_sun_cd=60.0, little_sun_dist=8.0,
        little_sun_inner=12.0, little_sun_outer=16.0, little_sun_day=False,
        quiet_light_tint=True,
        rim=0.0, rim_power=3.0, fill_cd=0.0, figure=False,
        mist=0.0, mist_h=0.9, sun_dir={}, little_sun_soft=0.15, sky_fill_w=0.0, sky_fill_bands=['dawn', 'day', 'sunset'], little_sun_aim=None, fixes=False,
        mist_bands=['predawn', 'dawn'],
        mote_ring_frac=0.7, mote_float_h=1.6,
        mote_scale_jitter=(0.6, 1.4),
    ),
    'day': dict(mote_count_mul=1.5, mote_scale=2.0, mote_emit=25.0, disc_strength=0.15),
    'night': dict(mote_count_mul=1.0, mote_scale=1.0, mote_emit=8.0, disc_strength=0.35, little_sun_on=True),
}


def merged_cfg(over):
    c = copy.deepcopy(BASE)
    for k, v in (over or {}).items():
        c.setdefault(k, {}).update(v)
    return c


def params(cfg, day):
    p = dict(cfg['common'])
    p.update(cfg['day' if day else 'night'])
    return p


# little-sun directions (Blender, towards the sun) by band
SUN_DIR = {'dawn': (-0.95, -0.10, 0.28), 'day': (-0.40, -0.40, 0.82), 'sunset': (0.9, -0.15, 0.3), 'predawn': (-0.95, 0.1, 0.12)}


# ------------------------------------------------------------------------------------------
def show(ob, on):
    ob.hide_render = not on
    ob.hide_viewport = not on


def mote_mesh():
    me = bpy.data.meshes.get('hg_mote')
    if me is None:
        import bmesh
        bm = bmesh.new()
        bmesh.ops.create_icosphere(bm, subdivisions=2, radius=0.5)
        me = bpy.data.meshes.new('hg_mote'); bm.to_mesh(me); bm.free()
        for p in me.polygons:
            p.use_smooth = True
    return me


def additive_disc_mat(name, color, strength, falloff=2.0):
    m = bpy.data.materials.new(name)
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = nt.nodes.new('ShaderNodeOutputMaterial')
    tc = nt.nodes.new('ShaderNodeTexCoord')
    sub = nt.nodes.new('ShaderNodeVectorMath'); sub.operation = 'SUBTRACT'; sub.inputs[1].default_value = (0.5, 0.5, 0)
    nt.links.new(tc.outputs['UV'], sub.inputs[0])
    ln = nt.nodes.new('ShaderNodeVectorMath'); ln.operation = 'LENGTH'
    nt.links.new(sub.outputs[0], ln.inputs[0])
    r2 = nt.nodes.new('ShaderNodeMath'); r2.operation = 'MULTIPLY'; r2.inputs[1].default_value = 2.0
    nt.links.new(ln.outputs['Value'], r2.inputs[0])
    sq = nt.nodes.new('ShaderNodeMath'); sq.operation = 'POWER'; sq.inputs[1].default_value = 2.0
    nt.links.new(r2.outputs[0], sq.inputs[0])
    om = nt.nodes.new('ShaderNodeMath'); om.operation = 'SUBTRACT'; om.inputs[0].default_value = 1.0; om.use_clamp = True
    nt.links.new(sq.outputs[0], om.inputs[1])
    pw = nt.nodes.new('ShaderNodeMath'); pw.operation = 'POWER'; pw.inputs[1].default_value = falloff
    nt.links.new(om.outputs[0], pw.inputs[0])
    st = nt.nodes.new('ShaderNodeMath'); st.operation = 'MULTIPLY'; st.inputs[1].default_value = strength
    nt.links.new(pw.outputs[0], st.inputs[0])
    em = nt.nodes.new('ShaderNodeEmission'); em.inputs['Color'].default_value = (*color, 1)
    nt.links.new(st.outputs[0], em.inputs['Strength'])
    tr = nt.nodes.new('ShaderNodeBsdfTransparent')
    add = nt.nodes.new('ShaderNodeAddShader')
    nt.links.new(tr.outputs[0], add.inputs[0]); nt.links.new(em.outputs[0], add.inputs[1])
    nt.links.new(add.outputs[0], out.inputs[0])
    return m


def ground_disc(g, center, reach, color, strength):
    n_r, n_a = 10, 48
    verts, faces, uvs = [Vector((center.x, center.y, BL.gh(center.x, center.y) + 0.035))], [], []
    for i in range(1, n_r + 1):
        for j in range(n_a):
            a = 2 * math.pi * j / n_a; r = reach * i / n_r
            x = center.x + math.cos(a) * r; y = center.y + math.sin(a) * r
            verts.append(Vector((x, y, BL.gh(x, y) + 0.035)))
    def vid(i, j):
        return 0 if i == 0 else 1 + (i - 1) * n_a + (j % n_a)
    uvof = lambda v: ((v.x - center.x) / (2 * reach) + 0.5, (v.y - center.y) / (2 * reach) + 0.5)
    fl = []
    for i in range(n_r):
        for j in range(n_a):
            if i == 0:
                f = (vid(0, 0), vid(1, j), vid(1, j + 1))
            else:
                f = (vid(i, j), vid(i + 1, j), vid(i + 1, j + 1), vid(i, j + 1))
            fl.append(f)
            uvs += [uvof(verts[k]) for k in f]
    ob = sbk.obj_from_pydata('hour_disc', [tuple(v) for v in verts], fl, uvs, additive_disc_mat('hg.disc', color, strength))
    ob.visible_shadow = False; ob.visible_diffuse = False; ob.visible_glossy = False
    return BL.link_dyn(g, ob)


def mist_texture():
    import numpy as np
    import texgen as tg
    p = os.path.join(sbk.TEX_DIR, 'hg_mist.png')
    if not os.path.exists(p):
        rng = np.random.default_rng(41)
        h, w = 128, 512
        n = tg.value_noise(h, w, 6, rng, 4)
        t = np.linspace(-1, 1, h, dtype=np.float32)[:, None]
        xs = np.linspace(-1, 1, w, dtype=np.float32)[None, :]
        a = np.clip(1 - np.abs(t) ** 1.5, 0, 1) ** 1.4 * np.clip(1 - xs ** 2, 0, 1) ** 1.6 * (0.5 + 0.7 * n)
        tg.save(np.concatenate([np.ones((h, w, 3), np.float32), np.clip(a, 0, 1)[..., None]], -1), 'hg_mist.png')
    return sbk.load_image(p)


def mist_cards(g, ground_c, reach, color, strength, hgt):
    """Band-coloured ground mist in the pool: additive cards, soft on every edge (adds light only)."""
    img = mist_texture()
    m = bpy.data.materials.new('hg.poolmist')
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = nt.nodes.new('ShaderNodeOutputMaterial')
    ti = nt.nodes.new('ShaderNodeTexImage'); ti.image = img
    mul = nt.nodes.new('ShaderNodeMath'); mul.operation = 'MULTIPLY'; mul.inputs[1].default_value = strength
    nt.links.new(ti.outputs['Alpha'], mul.inputs[0])
    em = nt.nodes.new('ShaderNodeEmission'); em.inputs['Color'].default_value = (*color, 1)
    nt.links.new(mul.outputs[0], em.inputs['Strength'])
    tr = nt.nodes.new('ShaderNodeBsdfTransparent')
    add = nt.nodes.new('ShaderNodeAddShader')
    nt.links.new(tr.outputs[0], add.inputs[0]); nt.links.new(em.outputs[0], add.inputs[1])
    nt.links.new(add.outputs[0], out.inputs[0])
    for k, (dy, w, zc, hh) in enumerate([(-0.9, 1.7, 0.35, 0.7), (0.2, 2.0, 0.45, 0.9), (1.3, 1.6, 0.6, 1.0)]):
        c = Vector((ground_c.x + (k - 1) * 0.25, ground_c.y + dy, BL.gh(ground_c.x, ground_c.y + dy) + zc * hgt / 0.9))
        ob = sbk.emissive_card(f'poolmist{k}', tuple(c), (reach * w, hh * hgt / 0.9), color, 1.0, image=img)
        ob.data.materials.clear(); ob.data.materials.append(m)
        ob.visible_diffuse = False; ob.visible_glossy = False; ob.visible_shadow = False
        BL.link_dyn(g, ob)


def rim_copy(mat, color, strength, power):
    key = f'{mat.name}__rim_{color[0]:.3f}{color[1]:.3f}{color[2]:.3f}_{strength:.2f}'
    m = bpy.data.materials.get(key)
    if m is not None:
        return m
    m = mat.copy(); m.name = key
    nt = m.node_tree
    bs = nt.nodes.get('Principled BSDF')
    if bs is None:
        return mat
    lw = nt.nodes.new('ShaderNodeLayerWeight'); lw.inputs['Blend'].default_value = 0.5
    pw = nt.nodes.new('ShaderNodeMath'); pw.operation = 'POWER'; pw.inputs[1].default_value = power
    nt.links.new(lw.outputs['Facing'], pw.inputs[0])
    mul = nt.nodes.new('ShaderNodeMath'); mul.operation = 'MULTIPLY'; mul.inputs[1].default_value = strength
    nt.links.new(pw.outputs[0], mul.inputs[0])
    # keep any existing emission (windows) by adding
    old_s = bs.inputs['Emission Strength'].default_value
    if old_s > 0 and not bs.inputs['Emission Color'].links:
        return mat
    for l in list(bs.inputs['Emission Color'].links):
        nt.links.remove(l)
    bs.inputs['Emission Color'].default_value = (*color, 1)
    nt.links.new(mul.outputs[0], bs.inputs['Emission Strength'])
    return m


def set_rim(ob, color, strength, power):
    for slot in ob.material_slots:
        if slot.material is None:
            continue
        base = slot.material
        if '__rim_' in base.name:
            base = bpy.data.materials.get(base.name.split('__rim_')[0])
        slot.link = 'OBJECT'
        slot.material = rim_copy(base, color, strength, power) if strength > 0 else base


def clear_rims(g):
    for ob in bpy.data.objects:
        if ob.type != 'MESH':
            continue
        for slot in ob.material_slots:
            if slot.link == 'OBJECT':
                mat = slot.material
                slot.link = 'DATA'
                _ = mat


# ------------------------------------------------------------------------------------------
def apply_frame(g, name, layers, cfg, extra=None):
    """Set every state, cue layer and the sky for frame `name`."""
    extra = extra or {}
    g.clear_dynamic()
    clear_rims(g)
    st = HG.frame_state(name, fixes=bool(cfg['common'].get('fixes')))
    sky = st['sky']
    mood = BL.mood_of(sky)
    day = mood == 'noon'
    P = params(cfg, day)
    # --- sky ---
    m = dict(BL.MOODS[mood])
    m.update(extra.get('mood', {}))
    LK.world_sky(m)
    sun = LK.add_sun(m)
    BL.link_dyn(g, sun)
    for k in ('noon', 'blue'):
        for o in g.h[f'bd_{k}']:
            show(o, k == mood)
    sm = bpy.data.materials.get('hg.smoke')
    if sm is not None:   # smoke scatters the sky: a faint self-light at the blue hour so it reads
        bs = sm.node_tree.nodes.get('Principled BSDF')
        bs.inputs['Emission Color'].default_value = (0.42, 0.45, 0.62, 1) if not day else (1, 1, 1, 1)
        bs.inputs['Emission Strength'].default_value = 0.0 if day else 0.22
        bs.inputs['Base Color'].default_value = (0.66, 0.68, 0.76, 1) if day else (0.9, 0.9, 0.92, 1)
    # --- layer 1: every object of the place by its local hour ---
    for oid, o in st['objects'].items():
        c = g.cot[o['cottage']]
        kind, s = o['kind'], o['state']
        if kind == 'window':
            lit = s == 'lit'
            win = c['win_mat']
            if lit:
                BL.set_emit(win, BL.hexlin('#ffb45a'), P['window_nits'] * BL.NIT, base=(0.9, 0.7, 0.4))
                gl = c['glass']
                ctr = sum((v.co for v in gl.data.vertices), Vector()) / len(gl.data.vertices)
                a = LK.area_light(f'spill{oid}', ctr + Vector((0, -0.35, 0)), (math.radians(-90), 0, 0), 0.85,
                                  (1.0, 0.68, 0.36), P['window_nits'] * BL.NIT * math.pi * 0.74 * P['window_spill'])
                BL.link_dyn(g, a)
            else:
                BL.set_emit(win, (0, 0, 0), 0.0, base=(0.07, 0.09, 0.13) if not day else (0.10, 0.13, 0.18))
            continue
        variants = c[kind]
        for vk, vob in variants.items():
            if vk.startswith('_'):
                continue
            show(vob, vk == s)
    for oid, o in st['objects'].items():   # optional extra track: a figure at the window 05:00-08:30
        if o['kind'] == 'window':
            show(g.cot[o['cottage']]['figure'], bool(P.get('figure')) and HG.between(o['hour'], 5.0, 8.5))
    for ci in (1, 2, 3):
        show(g.cot[ci]['wall'], any(oc['id'] == f'wall_{ci}' for oc in st['occluders']))
    # --- sources: lamps and Lokum ---
    lit_lamps = {s['id']: s for s in st['pools'] if s['kind'] == 'prop'}
    lok = [s for s in st['pools'] if s['id'] == 'lokum']
    for ci in (1, 2, 3):
        L = g.cot[ci]['lamp']
        s = lit_lamps.get(f'lamp_{ci}')
        show(L['flame'], s is not None)
        if s is None:
            BL.set_emit(L['glass_mat'], (0, 0, 0), 0.0, base=(0.72, 0.7, 0.62))
    for mode, d in g.lokum.items():
        on = bool(lok) and ((mode == 'settled') == lok[0]['settled'])
        for ob in d['objs']:
            show(ob, on)
            if on:
                p = BL.B(*lok[0]['base'])
                ob.location = (p.x, p.y, p.z)
    # --- cue layers per pool ---
    pools = []
    for s in st['pools']:
        band = HG.band_of(s['hour'])
        tint = HG.band_color(s['hour'])
        if s['id'] == 'lokum':
            d = g.lokum['settled' if s['settled'] else 'walk']
            fp = Vector(d['flame']) + Vector(BL.B(*s['base']))
            fp.z -= 0.0
        else:
            fp = Vector(g.cot[int(s['id'][-1])]['lamp']['pos'])
        pools.append((s, band, tint, fp))
    for s, band, tint, fp in pools:
        quiet = s['quiet']
        # layer 5: glass
        glass_col = tint if 5 in layers else BL.CANDLE_WARM
        gstr = P['glass_nits'] * BL.NIT
        if s['id'] == 'lokum':
            BL.set_emit(g.lokum_glass, glass_col, gstr * 1.4)
        else:
            L = g.cot[int(s['id'][-1])]['lamp']
            BL.set_emit(L['glass_mat'], glass_col, gstr, base=tuple(0.5 + 0.5 * c for c in glass_col))
        # layer 3: the light of the flame
        if 3 in layers:
            tint_used = tint if (not quiet or P['quiet_light_tint']) else BL.CANDLE_WARM
            col = tuple(BL.CANDLE_WARM[i] * (1 - P['light_blend']) + tint_used[i] * P['light_blend'] for i in range(3))
            cd = P['light_cd_lokum'] if s['id'] == 'lokum' else P['light_cd_lamp']
            if not s['settled']:
                cd *= 0.6   # kisik alev
            pl = LK.point_light(f'pool_light_{s["id"]}', fp, col, cd * BL.CD, radius=P['light_radius'])
            BL.link_dyn(g, pl)
            if P.get('fill_cd', 0) > 0 and not quiet:
                # a soft band-coloured fill from the front, above the pool (look-dev)
                f2 = LK.point_light(f'pool_fill_{s["id"]}', fp + Vector((0, -1.2, 1.4)), tint, P['fill_cd'] * BL.CD, radius=0.8)
                BL.link_dyn(g, f2)
        if quiet:
            continue
        ground_c = Vector((fp.x, fp.y, BL.gh(fp.x, fp.y)))
        reach = s['reach']
        # layer 2: the mote ring
        if 2 in layers:
            n = HG.mote_count(reach, day, P['mote_per_m'], P['mote_min'], P['mote_max'], P['mote_count_mul'])
            mat = BL.emit_mat(f'hg.mote{band}', tint, P['mote_emit'])
            rng = random.Random(1000 + band * 31 + int(fp.x * 10))
            me = mote_mesh()
            for i in range(n):
                ph = rng.random()
                ang = 2 * math.pi * (i + rng.uniform(-0.3, 0.3)) / n + 0.15 * 3.0
                if rng.random() < P['mote_ring_frac']:
                    rr = reach * rng.uniform(0.88, 1.02)
                    hgt = rng.uniform(0.05, 0.55)
                else:
                    rr = reach * math.sqrt(rng.uniform(0.05, 0.8))
                    hgt = rng.uniform(0.3, P['mote_float_h'])
                x = ground_c.x + math.cos(ang) * rr; y = ground_c.y + math.sin(ang) * rr
                tw = P['mote_scale_jitter'][0] + (P['mote_scale_jitter'][1] - P['mote_scale_jitter'][0]) * (0.5 + 0.5 * math.sin(ph * 6.283))
                size = P['mote_size'] * P['mote_scale'] * tw
                ob = bpy.data.objects.new(f'mote_{s["id"]}_{i}', me)
                ob.data.materials.clear() if ob.data.materials and False else None
                if not me.materials:
                    me.materials.append(mat)
                ob.material_slots[0].link = 'OBJECT'; ob.material_slots[0].material = mat
                ob.location = (x, y, BL.gh(x, y) + hgt)
                ob.scale = (size, size, size)
                ob.visible_shadow = False
                bpy.context.scene.collection.objects.link(ob)
                BL.link_dyn(g, ob)
        # layer 6: dressing
        if 6 in layers:
            if P['disc_on'] and P['disc_strength'] > 0:
                ground_disc(g, ground_c, reach, tint, P['disc_strength'])
            bname = HG.BANDS[band][0]
            ls_ok = P['little_sun_on'] and bname in SUN_DIR and (not day or P['little_sun_day'])
            if ls_ok and s['settled']:
                d = Vector(P['sun_dir'].get(bname, SUN_DIR[bname])).normalized()
                aim = ground_c.copy()
                if P.get('little_sun_aim'):
                    back, up = P['little_sun_aim']
                    aim = Vector((ground_c.x, ground_c.y + min(back, 2.8 - ground_c.y), ground_c.z + up))
                pos = aim + d * P['little_sun_dist']
                ld = bpy.data.lights.new('little_sun', 'SPOT')
                ld.energy = P['little_sun_cd'] * BL.CD
                ld.color = tuple(0.5 + 0.5 * c for c in tint)
                ld.spot_size = math.radians(2 * P['little_sun_outer'])
                ld.spot_blend = (P['little_sun_outer'] - P['little_sun_inner']) / P['little_sun_outer']
                ld.shadow_soft_size = P['little_sun_soft']
                ob = bpy.data.objects.new('little_sun', ld)
                ob.location = pos
                ob.rotation_euler = (aim - pos).to_track_quat('-Z', 'Y').to_euler()
                bpy.context.scene.collection.objects.link(ob)
                BL.link_dyn(g, ob)
            if P.get('sky_fill_w', 0) > 0 and bname in P['sky_fill_bands'] and not day:
                # that hour's sky over the pool: a big soft light from above (adds light only)
                skyc = (0.62, 0.78, 1.0) if bname == 'day' else (1.0, 0.72, 0.78)
                a = LK.area_light('pool_sky', ground_c + Vector((0, -0.6, 4.5)), (0, 0, 0), 3.2, skyc, P['sky_fill_w'])
                a.data.shape = 'DISK'
                BL.link_dyn(g, a)
            if P.get('mist', 0) > 0 and s['settled'] and bname in P['mist_bands']:
                mist_cards(g, ground_c, reach, tint, P['mist'], P['mist_h'])
        # look-dev: band-coloured rim on the objects that live by this pool's hour
        if P.get('rim', 0) > 0:
            for oid, o in st['objects'].items():
                if o['src'] != s['id']:
                    continue
                c = g.cot[o['cottage']]
                kind = o['kind']
                obs = []
                if kind == 'window':
                    continue
                for vk, vob in c[kind].items():
                    if not vob.hide_render or vk.startswith('_'):
                        obs.append(vob)
                for ob in obs:
                    set_rim(ob, tint, P['rim'], P['rim_power'])
    return st, mood, P


def render_frames(frames, layers, cfg, res, spp, out_dir, tag, extra=None):
    g = BL.Garden()
    t = time.time()
    g.build()
    print(f'built in {time.time() - t:.1f}s, objects {len(bpy.data.objects)}')
    os.makedirs(out_dir, exist_ok=True)
    paths = []
    for fn in frames:
        st, mood, P = apply_frame(g, fn, layers, cfg, extra)
        m = dict(BL.MOODS[mood]); m.update((extra or {}).get('mood', {}))
        LK.setup_render(res, spp, threads=2, exposure=m['exposure'], look=m.get('look', 'AgX - Medium High Contrast'))
        bpy.context.scene.camera = g.cam
        path = os.path.join(out_dir, f'{tag}_{fn}.png')
        t = time.time()
        LK.render(path)
        print(f'[{fn}] {mood} layers={sorted(layers)} -> {path} ({time.time() - t:.0f}s)', flush=True)
        paths.append(path)
    return paths


def render_variants(vfile, res, spp, out_dir):
    """vfile: JSON list of {tag, frames, layers, cfg, extra}. One build, many renders."""
    vs = json.load(open(vfile))
    g = BL.Garden()
    g.build()
    os.makedirs(out_dir, exist_ok=True)
    for v in vs:
        cfg = merged_cfg(v.get('cfg', {}))
        layers = parse_layers(v.get('layers', 'all'))
        extra = v.get('extra')
        for fn in v['frames'].split(','):
            st, mood, P = apply_frame(g, fn, layers, cfg, extra)
            m = dict(BL.MOODS[mood]); m.update((extra or {}).get('mood', {}))
            LK.setup_render(tuple(v.get('res', res)), v.get('spp', spp), threads=2, exposure=m['exposure'],
                            look=m.get('look', 'AgX - Medium High Contrast'))
            bpy.context.scene.camera = g.cam
            path = os.path.join(out_dir, f"{v['tag']}_{fn}.png")
            t = time.time()
            LK.render(path)
            print(f"[{v['tag']} {fn}] -> {path} ({time.time() - t:.0f}s)", flush=True)


def parse_layers(s):
    if s == 'all':
        return {1, 2, 3, 5, 6}
    return {int(x) for x in s.split(',')}


def main():
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
    ap = argparse.ArgumentParser()
    ap.add_argument('--frames', default=','.join(HG.FRAME_ORDER))
    ap.add_argument('--layers', default='all')
    ap.add_argument('--res', default='960x540')
    ap.add_argument('--spp', type=int, default=24)
    ap.add_argument('--out', default='/tmp/sunturn-hourlight/renders')
    ap.add_argument('--tag', default='test')
    ap.add_argument('--cfg', default='')
    ap.add_argument('--cfgfile', default='')
    ap.add_argument('--extra', default='')
    ap.add_argument('--variants', default='')
    a = ap.parse_args(argv)
    if a.variants:
        render_variants(a.variants, tuple(int(v) for v in a.res.split('x')), a.spp, a.out)
        return
    over = {}
    if a.cfgfile:
        over = json.load(open(a.cfgfile))
    if a.cfg:
        for k, v in json.loads(a.cfg).items():
            over.setdefault(k, {}).update(v)
    extra = json.loads(a.extra) if a.extra else None
    res = tuple(int(v) for v in a.res.split('x'))
    render_frames(a.frames.split(','), parse_layers(a.layers), merged_cfg(over), res, a.spp, a.out, a.tag, extra)


if __name__ == '__main__':
    main()
