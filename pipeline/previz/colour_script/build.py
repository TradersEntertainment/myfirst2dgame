"""Render the colour-script block-out frames (Blender Cycles, CPU) as multilayer EXR with light-group passes.

One process renders the beats one after another (never two renders at once). Each beat: a fresh empty scene,
the block-out street of Muvakkit Yokusu (KF1's street as simple masses: a row of lime-washed houses on the
plane y = 3, the blue door, the bakery and its outside stair, the shop, the landing stair, the tower behind,
a second row up the hill), the figures as simple masses, the beat's lights. The camera never sees the world
(film transparent): the far land and the sky are painted by post.py from the vista round's hour keys.

Light groups (one EXR pass each; post.py sets their gains, which is the same as setting the lights'
intensities, because light adds): sun, moon, sky, pools, pract, win.

Run from pipeline/ (nice, two threads):
  nice -n 10 /opt/sunturn/venv/bin/python -m previz.colour_script.build --only CS01 --samples 16
"""
import argparse
import math
import os
import sys
import time

import bpy
import mathutils

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(os.path.dirname(HERE)))
from previz.colour_script import beats as B  # noqa: E402
from previz.colour_script import hourkeys as HK  # noqa: E402

OUT = "/tmp/sunturn-colour/exr"
GROUPS = ("sun", "moon", "sky", "pools", "pract", "win")
_GAIN = {}


def G(group):
    """Light-group gain baked into the final render (from post.py's balance file); 1.0 on a balance pass."""
    return float(_GAIN.get(group, 1.0))

# camera rigs: (x, y, z), yaw (compass deg, 0 = north = +y), pitch (deg), focal mm (36 mm sensor), letterbox
CAMS = {
    "game": dict(pos=(0.0, -19.0, 2.4), yaw=0.0, pitch=7.0, focal=30.0, letterbox=None),
    "poster": dict(pos=(0.0, -31.0, 3.0), yaw=0.0, pitch=10.5, focal=30.0, letterbox=2.39),
    "high": dict(pos=(4.0, -21.0, 16.0), yaw=0.0, pitch=-24.0, focal=28.0, letterbox=None),
    # the belfry's fixed camera (STORY 27.2, 40.6): high, east of the bus stop, looking west down the street to it
    # (SAATLI 2.1: the street climbs west from the square to the bus stop; the tower stands at the square). The
    # block-out row is extended east under it; the stop ~47 m away (the block-out's street is shorter than
    # SAATLI's 113 m), a 40 mm lens, the stop in the lower third, the sky in the top quarter.
    "belfry": dict(pos=(62.0, -4.0, 14.0), yaw=-80.0, pitch=-6.0, focal=40.0, letterbox=None),
}
CAM_X = {"CS05": -10.5, "CS06": -10.0, "CS08": 4.0, "CS09": -1.5, "CS12": 10.0, "CS11": 1.0, "CS14": -0.5,
         "CS16": 0.5, "CS02": 9.0, "CS13": 8.0, "CS01": -1.0, "CS04": -0.5, "CS10": 1.0}

# surfaces (base colour sRGB, roughness): ART_DIRECTION 3.2 / 4.3 row "P Saatli" and "F Saatli"
MAT = {
    "lime": ("#D6D0C3", 0.9), "lime2": ("#CFC7B6", 0.9), "lime3": ("#C9C3B8", 0.9), "lime_ochre": ("#C8B79C", 0.9),
    "cobble": ("#5E5B55", 0.85), "timber": ("#7B766C", 0.8), "roof": ("#94705F", 0.85),
    "shutter": ("#6C7563", 0.8), "stone": ("#8A8378", 0.9), "glass_dark": ("#22252A", 0.25),
    "door_dark": ("#2B2722", 0.8), "blue_door": ("#41637A", 0.7), "dial": ("#D9D3C4", 0.6),
    "coat": ("#3B3631", 0.9), "scarf": ("#922B2F", 0.9), "skin": ("#9C7A66", 0.7), "linen": ("#D3CBBB", 0.9),
    "girl_coat": ("#55504A", 0.9), "karalti": ("#0D0E11", 1.0), "sleeper": ("#CFC8B8", 0.9),
    "neigh": ("#5A554E", 0.9), "headscarf": ("#D8D2C4", 0.9), "bus": ("#6E6F6C", 0.5), "iron": ("#3B3A39", 0.6),
    "cloth": ("#E2DED4", 0.95), "fig": ("#4F5A3E", 0.9), "olive": ("#5E6150", 0.95), "awning": ("#7A6A58", 0.9), "interior": ("#6A5A48", 0.9),
}


def hex_lin(h):
    s = HK.hex_to_srgb(h)
    return [float(v) for v in HK._lin(s)]


def mat(name, wet=False):
    key = name + ("_wet" if wet else "")
    if key in bpy.data.materials:
        return bpy.data.materials[key]
    hx, rough = MAT[name]
    m = bpy.data.materials.new(key)
    m.use_nodes = True
    bsdf = m.node_tree.nodes["Principled BSDF"]
    c = hex_lin(hx)
    if wet and name in ("cobble", "stone", "roof"):
        c = [v * 0.55 for v in c]
        rough = 0.12
    bsdf.inputs["Base Color"].default_value = c + [1.0]
    bsdf.inputs["Roughness"].default_value = rough
    return m


def emit_mat(key, hx, strength):
    m = bpy.data.materials.new(key)
    m.use_nodes = True
    nt = m.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    em = nt.nodes.new("ShaderNodeEmission")
    em.inputs["Color"].default_value = hex_lin(hx) + [1.0]
    em.inputs["Strength"].default_value = strength
    nt.links.new(em.outputs[0], out.inputs[0])
    return m


def box(name, x0, x1, y0, y1, z0, z1, material, index=0, group=None):
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2))
    o = bpy.context.active_object
    o.name = name
    o.scale = (abs(x1 - x0), abs(y1 - y0), abs(z1 - z0))
    o.data.materials.append(material)
    o.pass_index = index
    if group:
        o.lightgroup = group
    return o


def cyl(name, x, y, z0, h, r, material, verts=12):
    bpy.ops.mesh.primitive_cylinder_add(vertices=verts, radius=r, depth=h, location=(x, y, z0 + h / 2))
    o = bpy.context.active_object
    o.name = name
    o.data.materials.append(material)
    return o


def cone(name, x, y, z0, h, r1, r2, material):
    bpy.ops.mesh.primitive_cone_add(vertices=16, radius1=r1, radius2=r2, depth=h, location=(x, y, z0 + h / 2))
    o = bpy.context.active_object
    o.name = name
    o.data.materials.append(material)
    return o


def sphere(name, x, y, z, r, material):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=12, ring_count=8, radius=r, location=(x, y, z))
    o = bpy.context.active_object
    o.name = name
    o.data.materials.append(material)
    return o


# --------------------------------------------------------------------------------------------- the set
HOUSES = [  # x0, x1, height, material, name
    (-24.0, -16.0, 7.0, "lime2", "row_w"),
    (-16.0, -9.0, 6.4, "lime", "bakery"),
    (-9.0, -4.0, 7.6, "lime_ochre", "h_b"),
    (-4.0, 3.0, 6.0, "lime", "sabri"),
    (3.0, 9.0, 7.0, "lime3", "shop"),
    (9.0, 16.0, 8.4, "lime2", "landing"),
    (16.0, 26.0, 6.8, "lime", "row_e"),
]


def build_set(beat, rng):
    wet = bool(beat.get("rain"))
    # street (cobble) and the low wall / step line
    belfry = beat["camera"] == "belfry"
    # the street; there are no houses on its near (south) side: a parapet with fig branches and the drop to the
    # olive terraces (SAATLI 2.1). Only the belfry sees past the parapet, so only there is the street cut at it.
    if belfry:
        box("street", -40, 120, -5.2, 3.0, -0.2, 0.0, mat("cobble", wet))
        box("parapet", -40, 120, -5.6, -5.2, -0.2, 0.85, mat("stone", wet))
        box("terraces", -60, 130, -60, -5.6, -9.0, -6.0, mat("olive", wet))
        # olive trees on the terraces below the parapet (dark crowns), so the drop reads as land, not a floor
        for k in range(70):
            ox, oy = -40.0 + 160.0 * rng.random(), -9.0 - 45.0 * rng.random()
            sphere("olive_%d" % k, ox, oy, -4.6, 1.5 + 0.7 * rng.random(), mat("fig"))
    else:
        box("street", -40, 27, -30, 3.0, -0.2, 0.0, mat("cobble", wet))
    box("kerb", -40, 120 if belfry else 40, 2.4, 3.0, 0.0, 0.14, mat("stone", wet))
    win_frac, win_kind = beat["windows"]
    lit_mat = emit_mat("win_lit", B.PRACT["tv" if win_kind == "tv" else "window"], 1.0 * G("win"))
    warm_mat = emit_mat("win_warm", B.PRACT["window"], 1.0 * G("win"))
    houses = list(HOUSES)
    if belfry:
        # the street on toward the square, under the belfry (block-out only; SAATLI 2.1 x 0 -> 124)
        x = 26.0
        k = 0
        while x < 104.0:
            w = 5.0 + 3.5 * rng.random()
            houses.append((x, x + w, 5.8 + 2.4 * rng.random(), ("lime", "lime2", "lime3", "lime_ochre")[k % 4],
                           "e%d" % k))
            x += w
            k += 1
    for x0, x1, h, m, nm in houses:
        box("wall_" + nm, x0, x1, 3.0, 9.0, 0.0, h, mat(m), index=1)
        box("roof_" + nm, x0 - 0.2, x1 + 0.2, 2.6, 9.0, h, h + 0.35, mat("roof", wet))
        box("plinth_" + nm, x0, x1, 2.92, 3.0, 0.0, 0.45, mat("stone", wet))
        # upper windows
        n = max(1, int((x1 - x0) / 2.6))
        for i in range(n):
            cx = x0 + (i + 0.5) * (x1 - x0) / n
            lit = rng.random() < win_frac
            m_w = (lit_mat if (win_kind == "tv" and rng.random() < 0.5) else warm_mat) if lit else mat("glass_dark")
            box("win_%s_%d" % (nm, i), cx - 0.45, cx + 0.45, 2.94, 3.02, h - 2.6, h - 1.2, m_w,
                group="win" if lit else None)
            box("shut_%s_%d" % (nm, i), cx - 0.95, cx - 0.5, 2.94, 3.0, h - 2.7, h - 1.1, mat("shutter"))
    # Sabri's workshop: the blue door, the step (seki), the child's stool, the lantern bracket, the window over it
    door_open = bool(beat.get("door_open"))
    if door_open:
        box("door_hole", -0.55, 0.55, 2.95, 4.0, 0.0, 2.2, mat("interior"))
        box("door_leaf", 0.55, 0.62, 2.0, 3.0, 0.0, 2.2, mat("blue_door"))
    else:
        box("blue_door", -0.55, 0.55, 2.93, 3.0, 0.0, 2.2, mat("blue_door"))
    box("seki", 0.9, 2.8, 2.3, 3.0, 0.0, 0.45, mat("stone", wet))
    box("stool", 2.95, 3.3, 2.5, 2.85, 0.0, 0.3, mat("timber"))
    box("bracket", B.LANTERN_X - 0.05, B.LANTERN_X + 0.05, 2.55, 3.0, B.LANTERN_Z + 0.25, B.LANTERN_Z + 0.32,
        mat("iron"))
    # the bakery: kneading-room door (lit inside when the beat asks), the outside stair up its left side
    bakery_lit = beat["id"] in ("CS01", "CS05", "CS06", "CS10")
    box("bakery_door", B.BAKERY_DOOR_X - 0.7, B.BAKERY_DOOR_X + 0.7, 2.94, 3.0, 0.0, 2.3,
        emit_mat("bakery_in", B.PRACT["bulb"], 1.0 * G("win")) if bakery_lit else mat("door_dark"),
        group="win" if bakery_lit else None)
    for i in range(10):
        box("stair_%d" % i, -15.6 + i * 0.4, -15.2 + i * 0.4, 2.0, 3.0, 0.0, 0.32 * (i + 1), mat("stone", wet))
    box("stair_landing", -11.6, -9.4, 2.0, 3.0, 3.0, 3.2, mat("stone", wet))
    # the shop (Cevdet): shop front, awning, door
    box("shop_front", 3.6, 8.4, 2.92, 3.0, 0.0, 2.6, mat("door_dark"))
    box("awning", 3.4, 8.6, 1.8, 3.0, 2.8, 2.9, mat("awning", wet))
    # Meliha's landing: an outside stair to a landing at z 3.6 on the landing house
    for i in range(9):
        box("lstair_%d" % i, 9.6 + i * 0.36, 9.96 + i * 0.36, 2.0, 3.0, 0.0, 0.4 * (i + 1), mat("stone", wet))
    box("landing", 12.8, 15.0, 2.0, 3.0, 3.6, 3.8, mat("stone", wet))
    box("landing_door", 13.3, 14.3, 2.93, 3.0, 3.8, 5.9, mat("door_dark"))
    # electric street lamp (2004): pole and arm
    box("pole", 8.95, 9.05, 0.9, 1.0, 0.0, 4.8, mat("iron"))
    box("arm", 8.95, 9.05, 0.95, 1.6, 4.7, 4.78, mat("iron"))
    # bus stop at the top of the street: shelter and bench
    box("stop_roof", B.BUS_STOP_X - 1.4, B.BUS_STOP_X + 1.4, -1.9, -0.3, 2.5, 2.6, mat("iron"))
    box("stop_back", B.BUS_STOP_X - 1.4, B.BUS_STOP_X + 1.4, -0.4, -0.3, 0.0, 2.5, mat("timber"))
    box("stop_bench", B.BUS_STOP_X - 1.0, B.BUS_STOP_X + 1.0, -0.9, -0.4, 0.4, 0.48, mat("timber"))
    # the tower behind (stone), the dial on its south face
    if not belfry:
        box("tower", -5.5, -1.5, 13.0, 17.0, 0.0, 24.0, mat("stone"), index=2)
        box("belfry_cap", -5.9, -1.1, 12.6, 17.4, 24.0, 24.6, mat("roof"))
        bpy.ops.mesh.primitive_cylinder_add(vertices=32, radius=1.1, depth=0.1, location=(-3.5, 12.94, 19.0),
                                            rotation=(math.pi / 2, 0, 0))
        bpy.context.active_object.data.materials.append(mat("dial"))
    # the second row, up the hill (y 22-34, standing on rising ground)
    x = -40.0
    k = 0
    while x < (112.0 if belfry else 40.0):
        w = 4.0 + 4.0 * rng.random()
        base = 3.5 + 0.8 * rng.random()
        h = base + 5.0 + 3.5 * rng.random()
        mm = ("lime", "lime2", "lime3", "lime_ochre")[k % 4]
        box("row2_%d" % k, x, x + w - 0.3, 24.0, 32.0, 0.0, h, mat(mm), index=3)
        box("row2r_%d" % k, x - 0.2, x + w - 0.1, 23.7, 32.0, h, h + 0.4, mat("roof", wet))
        if rng.random() < win_frac * 1.2:
            cx = x + w / 2
            box("row2w_%d" % k, cx - 0.4, cx + 0.4, 23.94, 24.0, h - 2.4, h - 1.2, warm_mat, group="win")
        x += w
        k += 1
    if beat.get("cloths"):
        # white cloths hung across the street (Meliha's "Beyaz")
        for i, cx in enumerate((7.0, 9.6, 12.0, 14.6, 17.0)):
            zt = 5.4 - 0.15 * i
            box("cloth_%d" % i, cx - 0.8, cx + 0.8, -0.4 - 0.9 * (i % 2), -0.36 - 0.9 * (i % 2), zt - 1.6, zt,
                mat("cloth"))
        box("line", 5.0, 19.0, -0.8, -0.78, 5.42, 5.45, mat("iron"))


def figure(kind, x, y):
    if kind in ("lale", "girl", "girl_colour"):
        coat = mat("coat") if kind == "lale" else mat("girl_coat")
        hgt = 1.68 if kind == "lale" else 1.62
        cyl(kind + "_body", x, y, 0.0, hgt - 0.24, 0.2, coat)
        sphere(kind + "_head", x, y, hgt - 0.12, 0.11, mat("skin"))
        if kind == "lale":
            cyl("scarf", x, y, hgt - 0.36, 0.12, 0.215, mat("scarf"))
        else:
            box("holdall", x + 0.2, x + 0.6, y - 0.15, y + 0.15, 0.0, 0.35, mat("timber"))
    elif kind == "karalti":
        cone("karalti", x, y, 0.0, 2.3, 0.55, 0.12, mat("karalti"))
        sphere("karalti_head", x, y, 2.28, 0.16, mat("karalti"))
    elif kind == "sleeper":
        cyl("sleeper", x, y, 0.0, 1.45, 0.2, mat("sleeper"))
        sphere("sleeper_head", x, y, 1.56, 0.11, mat("skin"))
    elif kind == "neighbour":
        cyl("neigh", x, y, 0.0, 1.38, 0.22, mat("neigh"))
        sphere("neigh_head", x, y, 1.5, 0.12, mat("headscarf"))
    elif kind == "bus":
        box("bus", x - 6.0, x + 6.0, y - 1.25, y + 1.25, 0.35, 3.2, mat("bus"))
        box("bus_win", x - 5.4, x + 5.0, y - 1.27, y - 1.24, 1.7, 2.6, emit_mat("bus_in", B.PRACT["fluor"], 1.0 * G("pract")),
            group="pract")
        box("bus_door", x - 5.4, x - 4.4, y - 1.28, y - 1.25, 0.4, 2.6, emit_mat("bus_door", B.PRACT["fluor"], 1.0 * G("pract")),
            group="pract")


def point(name, loc, color_lin, power, radius, group):
    ld = bpy.data.lights.new(name, "POINT")
    ld.energy = power
    ld.color = color_lin
    ld.shadow_soft_size = radius
    o = bpy.data.objects.new(name, ld)
    bpy.context.collection.objects.link(o)
    o.location = loc
    o.lightgroup = group
    return o


def sun_lamp(name, alt, az, color_lin, strength, group, angle=0.53):
    ld = bpy.data.lights.new(name, "SUN")
    ld.energy = strength
    ld.color = color_lin
    ld.angle = math.radians(angle)
    o = bpy.data.objects.new(name, ld)
    bpy.context.collection.objects.link(o)
    a, z = math.radians(alt), math.radians(az)
    s = mathutils.Vector((math.sin(z) * math.cos(a), math.cos(z) * math.cos(a), math.sin(a)))
    o.rotation_euler = (-s).to_track_quat("-Z", "Y").to_euler()
    o.lightgroup = group
    return o


def pool_color(band):
    """MECHANIC 4.3: 70 % band colour over candle warm, in linear light."""
    a, b = hex_lin(B.BANDS[band]), hex_lin(B.PRACT["flame"])
    return [0.7 * x + 0.3 * y for x, y in zip(a, b)]


def figs(beat, alt, az):
    """The parapet's fig branches on the near side of the street (SAATLI 2.1): canopies 2.4-5.6 m high on the
    line y = -7, shadow only (the game camera stands south of them). With door_sun, a canopy whose shadow would
    fall on the blue door at the facade line y = 3 is left out (the door catches the first sun)."""
    a, z = math.radians(alt), math.radians(az)
    sx, sy = math.sin(z) * math.cos(a), math.cos(z) * math.cos(a)
    m = mat("fig")
    x = -60.0
    k = 0
    while x < 60.0:
        cx = x + 1.2 * math.sin(k * 2.3)
        shift = -sx * (10.0 / max(-sy, 0.05))       # where its shadow meets the facades (x offset)
        if beat.get("door_sun") and abs(cx + shift - B.BLUE_DOOR_X) < 2.6:
            x += 4.6
            k += 1
            continue
        bpy.ops.mesh.primitive_uv_sphere_add(segments=10, ring_count=6, radius=1.0, location=(cx, -7.0, 4.0))
        o = bpy.context.active_object
        o.scale = (2.1 + 0.4 * math.sin(k), 1.6, 1.6)
        o.data.materials.append(m)
        o.visible_camera = False
        t = cyl("fig_trunk_%d" % k, cx, -7.0, 0.0, 2.8, 0.14, m)
        t.visible_camera = False
        x += 4.6
        k += 1


def lights(beat, sky):
    s = HK.true_sky(beat["date"], beat["time"])
    keys, desc = sky
    overcast = bool(beat.get("rain"))
    turned = bool(beat.get("sky_override"))
    if s["sun_alt"] > -1.0 and not overcast and not turned:
        alt = max(s["sun_alt"], 0.6)
        col = "#FFB27A" if alt < 5 else ("#FFD9B0" if alt < 22 else "#FFF3E2")
        col = beat.get("sun_hex", col)
        sun_lamp("sun", alt, s["sun_az"], hex_lin(col), 4.0 * G("sun"), "sun")
        if beat.get("caster"):
            # ONE terrain for every frame: CANON's east ridge stands 1.05 deg above the town and shades nothing
            # once the sun is up. A low-sun shadow therefore comes only from a NAMED near mass on the sun's line
            # (beats.py: name, distance toward the sun in m, shade height at the facades), unseen by the camera
            name, dist, zc = beat["caster"]
            run = dist / max(abs(math.sin(math.radians(s["sun_az"]))), 0.2)   # along the ray, not along x
            cut = zc + run * math.tan(math.radians(alt))
            xs = (dist, dist + 8.0) if 0.0 < s["sun_az"] < 180.0 else (-dist - 8.0, -dist)
            b = box("caster", xs[0], xs[1], -400.0, 400.0, 0.0, cut, mat("stone"))
            b.visible_camera = False
        if beat.get("figs"):
            figs(beat, alt, s["sun_az"])
    if s["moon_alt"] > 0 and s["sun_alt"] < -8 and not overcast and not turned:
        sun_lamp("moon", s["moon_alt"], s["moon_az"], hex_lin("#809FD7"), 1.0 * s["moon_illum"] * G("moon"), "moon",
                 angle=1.0)
    # sky dome (world): mean of zenith and the horizon ahead, as light only
    w = bpy.data.worlds.new("sky")
    bpy.context.scene.world = w
    w.use_nodes = True
    bg = w.node_tree.nodes["Background"]
    zl = HK._lin(keys["zen"])
    hl = HK._lin(keys["hN"])
    c = [float(0.5 * a + 0.5 * b) for a, b in zip(zl, hl)]
    if beat["camera"] == "belfry" and -2.0 < s["sun_alt"] < 10.0:
        # the belfry sees the whole sky over the roofs; at sunrise the shade is lit mostly by the blue zenith,
        # not by the warm horizon under the sun (the street cameras see half the dome and keep the mean)
        c = [float(v) for v in zl]
    if (s["sun_alt"] < -6.0 and not turned) or overcast:
        # night and rain: the dome's light carries the night key at the vista key's luminance, so the cool half
        # of the night is light, not grey paint. Rain dusk: ART_DIRECTION 5.2's sky key #8FA3C8; night: #678CCF
        # (OKLCh 0.64 0.11 262), the same hue with about twice the chroma: with #8FA3C8 / #7A93CC a moonlit
        # wall at displayed L 0.2-0.25 measured C 0.015-0.018, under the judge's 0.03 line, and the night was
        # grey (QUALITY_BAR A-2 failed). A look decision for the director: COLOUR_SCRIPT.md section 6
        k = HK._lin(HK.hex_to_srgb("#8FA3C8" if overcast else "#678CCF"))
        Yc = 0.2126 * c[0] + 0.7152 * c[1] + 0.0722 * c[2]
        Yk = 0.2126 * k[0] + 0.7152 * k[1] + 0.0722 * k[2]
        c = [float(v * Yc / Yk) for v in k]
    bg.inputs["Color"].default_value = c + [1.0]
    bg.inputs["Strength"].default_value = 1.0 * G("sky")
    w.lightgroup = "sky"
    for i, (band, x, z, power, reach) in enumerate(beat["pools"]):
        y = 2.7 if z > 0.6 else 1.6
        point("pool_%d" % i, (x, y - 1.0, z), pool_color(band), power * G("pools"), 0.3, "pools")
        # the glass that names the hour (emissive, small)
        g = box("glass_%d" % i, x - 0.09, x + 0.09, y - 0.09, y + 0.09, z - 0.14, z + 0.14,
                emit_mat("glass_%d" % i, B.BANDS[band], 3.0 * G("pools")), group="pools")
        g.visible_shadow = False
    for i, (kind, x, y, z, power) in enumerate(beat["practicals"]):
        point("pract_%d" % i, (x, y, z), hex_lin(B.PRACT[kind]), power * G("pract"), 0.08 if kind != "fluor" else 0.6,
              "pract")
        if kind == "fluor" and z > 3.0:
            # the slope's street lamp: a cold tube under the pole's arm (SAATLI 2.3)
            g = box("tube_%d" % i, x - 0.45, x + 0.45, y - 0.05, y + 0.05, z - 0.04, z + 0.04,
                    emit_mat("tubem_%d" % i, B.PRACT[kind], 4.0 * G("pract")), group="pract")
            g.visible_shadow = False
        if kind in ("bulb", "flame", "tail", "headlamp", "lokma_fire"):
            g = sphere("bulb_%d" % i, x, y, z, 0.06, emit_mat("bulbm_%d" % i, B.PRACT[kind], 6.0 * G("pract")))
            g.lightgroup = "pract"
            g.visible_shadow = False
    if beat.get("smoke"):
        bpy.ops.mesh.primitive_cube_add(size=1.0, location=(-2.0, 0.6, 2.2))
        o = bpy.context.active_object
        o.scale = (7.0, 3.5, 4.4)
        m = bpy.data.materials.new("smoke")
        m.use_nodes = True
        nt = m.node_tree
        nt.nodes.remove(nt.nodes["Principled BSDF"])
        vs = nt.nodes.new("ShaderNodeVolumeScatter")
        vs.inputs["Density"].default_value = 0.035
        nt.links.new(vs.outputs[0], nt.nodes["Material Output"].inputs["Volume"])
        o.data.materials.append(m)
    return s, desc


def camera(beat):
    c = CAMS[beat["camera"]]
    x, y, z = c["pos"]
    if beat["camera"] in ("game", "poster", "high"):
        x += CAM_X.get(beat["id"], 0.0)
    cd = bpy.data.cameras.new("cam")
    cd.lens = c["focal"]
    cd.sensor_width = 36.0
    cd.sensor_fit = "HORIZONTAL"
    o = bpy.data.objects.new("cam", cd)
    bpy.context.collection.objects.link(o)
    o.location = (x, y, z)
    yaw, pitch = math.radians(c["yaw"]), math.radians(c["pitch"])
    fwd = mathutils.Vector((math.sin(yaw) * math.cos(pitch), math.cos(yaw) * math.cos(pitch), math.sin(pitch)))
    o.rotation_euler = fwd.to_track_quat("-Z", "Y").to_euler()
    bpy.context.scene.camera = o
    return dict(pos=(x, y, z), yaw=c["yaw"], pitch=c["pitch"], focal=c["focal"], letterbox=c["letterbox"])


def render_beat(beat, res, samples, final=False):
    import json
    import random
    _GAIN.clear()
    if final:
        with open(os.path.join(OUT, beat["id"] + "_balance.json")) as f:
            _GAIN.update(json.load(f)["gains"])
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    rng = random.Random(hash(beat["id"]) & 0xFFFF)
    rng.seed(int(beat["id"][2:]) * 7919)
    s0 = HK.true_sky(beat["date"], beat["time"])
    hh = int(beat["time"][:2]) + int(beat["time"][3:]) / 60.0
    sky = HK.sky_key(s0["sun_alt"], hh < 12.5, s0["moon_alt"], s0["moon_illum"], beat.get("sky_override"),
                     overcast=bool(beat.get("rain")))
    vl = sc.view_layers[0]
    for g in GROUPS:
        vl.lightgroups.add(name=g)
    build_set(beat, rng)
    for kind, x, y in beat["figures"]:
        figure(kind, x, y)
    s, desc = lights(beat, sky)
    cam = camera(beat)
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.cycles.samples = samples
    sc.cycles.use_adaptive_sampling = True
    sc.cycles.adaptive_threshold = 0.03
    # balance pass: no denoiser (the light-group passes are tuned in post); final pass: the balance baked into
    # the lights and OpenImageDenoise on the combined image
    sc.cycles.use_denoising = bool(_GAIN)
    sc.cycles.denoiser = "OPENIMAGEDENOISE"
    sc.cycles.max_bounces = 4
    sc.cycles.diffuse_bounces = 2
    sc.cycles.glossy_bounces = 1
    sc.cycles.sample_clamp_indirect = 2.0
    sc.render.threads_mode = "FIXED"
    sc.render.threads = 2
    sc.render.resolution_x, sc.render.resolution_y = res
    sc.render.resolution_percentage = 100
    sc.render.film_transparent = True
    sc.view_settings.view_transform = "Standard"
    vl.use_pass_object_index = True
    st = sc.render.image_settings
    st.media_type = "MULTI_LAYER_IMAGE"
    st.file_format = "OPEN_EXR_MULTILAYER"
    st.exr_codec = "NONE"
    st.color_depth = "32"
    os.makedirs(OUT, exist_ok=True)
    path = os.path.join(OUT, beat["id"] + ("_final" if final else "") + ".exr")
    sc.render.filepath = path
    t0 = time.time()
    bpy.ops.render.render(write_still=True)
    meta = dict(id=beat["id"], sky=s, sky_desc=desc, camera=cam, res=list(res), samples=samples,
                keys={k: [float(v) for v in c] for k, c in sky[0].items()}, seconds=round(time.time() - t0, 1))
    meta["final"] = bool(final)
    meta["gains_baked"] = dict(_GAIN)
    with open(os.path.join(OUT, beat["id"] + ("_final" if final else "") + ".json"), "w") as f:
        json.dump(meta, f, indent=1)
    print("colour_script: %s rendered in %.0fs (%s)" % (beat["id"], time.time() - t0, desc), flush=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", nargs="*", default=None)
    ap.add_argument("--res", type=int, nargs=2, default=[480, 270])
    ap.add_argument("--samples", type=int, default=24)
    ap.add_argument("--final", action="store_true", help="bake post.py's balance and denoise")
    a = ap.parse_args()
    for b in B.BEATS:
        if a.only and b["id"] not in a.only:
            continue
        render_beat(b, a.res, a.samples, a.final)


if __name__ == "__main__":
    main()
