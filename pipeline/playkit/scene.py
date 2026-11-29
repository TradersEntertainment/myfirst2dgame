"""The play line as Blender sees it: the fitted assets placed where the lab's data has its things, the game camera
and the dusk light. Used by render.py (per piece and per frame).

Placement (scene frame -> Blender (x, z, y)): posts, bollards and gallows stand on the lane at their foot; the
moving parts (lanterns, bells, boards) hang at their pivot, at rest. Variants are chosen along the strip by a
seeded choice that never repeats a neighbour's (SEED in fit.py).
The light, as the street's cards are lit at dusk (pipeline/previz/street/render.py 'gurup', read only): a sky that
is cool and brightest overhead, rose and dim at the horizon, dark below; a low rose rim from the west (az 262);
the lit lamps' flames as warm point lights in their hour's colour (st_feel_lab.cpp hour_colour).
"""
import hashlib
import math
import os

from . import common as C

SEED = 'sunturn-playkit-1'
FPS_V = 24.7
CAM_DIST = 21.0
CAM_H = 2.6
AIM_H = 1.9
FLAME_W = 45.0          # watts per flame (a look decision, judged on the frames)
SKY = dict(up=(0.16, 0.22, 0.42), horizon=(0.30, 0.20, 0.22), down=(0.025, 0.022, 0.02), strength=0.45)
RIM = dict(rgb=(1.0, 0.48, 0.38), strength=1.6, az=262.0, alt=4.0)
EXPOSURE = 0.0


def hour_colour(hour_min):
    h = 0 if hour_min < 0 else (hour_min // 60) % 24
    if h >= 21 or h < 4:
        return (0.55, 0.62, 1.0)
    if h < 10:
        return (1.0, 0.72, 0.55)
    if h < 16:
        return (1.0, 0.90, 0.70)
    return (1.0, 0.50, 0.18)


def _pick(key, n, avoid=None):
    h = hashlib.sha256((SEED + ':' + key).encode()).digest()
    order = sorted(range(n), key=lambda i: h[i])
    for i in order:
        if i != avoid:
            return i
    return order[0]


def placements(table, fit):
    """[(asset, scene position of its origin, thing id, role)] for the whole line, and the lit flames."""
    out = []
    lamps = []
    z = C.PLANE_Z
    prev = {}
    full_v, plain_v, lan_v, boll_v = 'abc', 'ab', 'ab', 'abc'
    for t in table['things']:
        k = t['kind']
        if k in ('lamp_post', 'lamp_post_plain'):
            x = t['foot'][0]
            vs = full_v if k == 'lamp_post' else plain_v
            i = _pick(t['id'], len(vs), prev.get(k))
            prev[k] = i
            out.append(('pk_post_%s_%s' % ('full' if k == 'lamp_post' else 'plain', vs[i]), (x, C.G, z), t['id'], 'post'))
            j = _pick(t['id'] + '.lantern', len(lan_v), prev.get('lan'))
            prev['lan'] = j
            out.append(('pk_lantern_' + lan_v[j], (x, C.G + t['moving'][0]['pivot'][1], z), t['id'], 'lantern'))
            if t['lamp']['lit']:
                lamps.append(dict(id=t['id'], at=(x, C.G + 2.22, z - 0.13), rgb=hour_colour(t['lamp']['hour'])))
        elif k == 'bollard':
            i = _pick(t['id'], len(boll_v), prev.get(k))
            prev[k] = i
            out.append(('pk_bollard_' + boll_v[i], (t['foot'][0], C.G, z), t['id'], 'bollard'))
        elif k == 'bell':
            px = t['foot'][0]
            out.append(('pk_gallows_' + t['id'], (px, C.G, z), t['id'], 'gallows'))
            pv = t['moving'][0]['pivot']
            out.append(('pk_bell', (px + pv[0], C.G + pv[1], z), t['id'], 'bell'))
        elif k == 'sign':
            sp = next(s for s in fit['sign_posts'] if s['id'] == t['id'])
            if sp['asset'] not in prev.setdefault('signposts', set()):
                prev['signposts'].add(sp['asset'])
                out.append((sp['asset'], (sp['post_x'], C.G, z), t['id'], 'sign_post'))
            out.append(('pk_board_' + t['id'], (t['at_x'], C.G + t['moving'][0]['pivot'][1], z), t['id'], 'board'))
    for i, d in enumerate(table['door_lamps']):
        out.append(('pk_door_lamp_' + 'ab'[i % 2], (d['foot'][0], C.G, d['z']), d['id'], 'door_lamp'))
    return out, lamps


def append_assets(bpy, names):
    path = os.path.join(C.CACHE, 'kit.blend')
    with bpy.data.libraries.load(path, link=False) as (src, dst):
        dst.objects = [n for n in src.objects if n in names]
    return {o.name: o for o in dst.objects}


def place(bpy, protos, items, coll=None):
    """Linked duplicates of the prototypes at their scene positions."""
    coll = coll or bpy.context.scene.collection
    obs = []
    for aid, pos, tid, role in items:
        p = protos[aid]
        o = p.copy()
        o.name = '%s@%s' % (aid, tid)
        o.location = C.s_to_b(pos)
        coll.objects.link(o)
        obs.append(o)
    return obs


def world(bpy, sc):
    w = bpy.data.worlds.new('dusk')
    sc.world = w
    w.use_nodes = True
    nt = w.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    tc = nt.nodes.new('ShaderNodeTexCoord')
    sep = nt.nodes.new('ShaderNodeSeparateXYZ')
    ramp = nt.nodes.new('ShaderNodeValToRGB')
    bg = nt.nodes.new('ShaderNodeBackground')
    out = nt.nodes.new('ShaderNodeOutputWorld')
    nt.links.new(tc.outputs['Generated'], sep.inputs[0])
    nt.links.new(sep.outputs['Z'], ramp.inputs['Fac'])
    # Fac is the direction's z in [-1, 1]: clamp maps [0, 1]; below the horizon reads as 0 (dark ground)
    el = ramp.color_ramp.elements
    el[0].position = 0.0
    el[0].color = SKY['down'] + (1.0,)
    el[1].position = 1.0
    el[1].color = SKY['up'] + (1.0,)
    e = el.new(0.04)
    e.color = SKY['horizon'] + (1.0,)
    nt.links.new(ramp.outputs['Color'], bg.inputs['Color'])
    bg.inputs['Strength'].default_value = SKY['strength']
    nt.links.new(bg.outputs['Background'], out.inputs['Surface'])
    ld = bpy.data.lights.new('rim', 'SUN')
    ld.energy = RIM['strength']
    ld.color = RIM['rgb']
    ld.angle = math.radians(1.0)
    lo = bpy.data.objects.new('rim', ld)
    sc.collection.objects.link(lo)
    # the light travels from az 262 (west, a touch south) at alt 4: Blender +Y is north (into the screen)
    az, alt = math.radians(RIM['az']), math.radians(RIM['alt'])
    d = (math.sin(az) * math.cos(alt), math.cos(az) * math.cos(alt), math.sin(alt))   # toward the light
    from mathutils import Vector
    lo.rotation_euler = Vector(d).to_track_quat('Z', 'Y').to_euler()


def flames(bpy, sc, lamps):
    for L in lamps:
        ld = bpy.data.lights.new('flame_' + L['id'], 'POINT')
        ld.energy = FLAME_W
        ld.color = L['rgb']
        ld.shadow_soft_size = 0.04
        lo = bpy.data.objects.new('flame_' + L['id'], ld)
        lo.location = C.s_to_b(L['at'])
        sc.collection.objects.link(lo)


def game_camera(bpy, sc, x, feet_y, res=(1920, 1080), shift=(0.0, 0.0), scale=1.0):
    """The lab's camera at rest (TECH_SPEC 8): 21 m before the play plane, 2.6 m above her feet, aimed 1.9 m above
    them, vertical field of view 24.7 deg. `scale` > 1 renders the same view with more pixels (for close looks),
    `shift` moves the frame (Blender shift units) without changing the perspective."""
    cam = bpy.data.cameras.new('game')
    cam.sensor_fit = 'VERTICAL'
    cam.angle_y = math.radians(FPS_V)
    cam.clip_start = 1.0
    cam.clip_end = 400.0
    cam.shift_x, cam.shift_y = shift
    ob = bpy.data.objects.new('game', cam)
    sc.collection.objects.link(ob)
    sc.camera = ob
    pitch = math.atan2(CAM_H - AIM_H, CAM_DIST)
    ob.location = (x, -CAM_DIST, feet_y + CAM_H)
    ob.rotation_euler = (math.radians(90.0) - pitch, 0.0, 0.0)
    sc.render.resolution_x = int(res[0] * scale)
    sc.render.resolution_y = int(res[1] * scale)
    return ob


def look(bpy, sc):
    sc.render.film_transparent = True
    sc.view_settings.view_transform = 'AgX'
    sc.view_settings.exposure = EXPOSURE
    sc.render.image_settings.file_format = 'PNG'
    sc.render.image_settings.color_mode = 'RGBA'
