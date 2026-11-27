"""clay.scene -- the 'Yol Kenari' (Roadside) test diorama, moods, game camera and render entry.

build_scene(mood) builds everything procedurally; render_mood(mood, out_png) renders through the
TECH_SPEC 8 game camera and runs clay.post (height fog, bloom, grade, AgX display transform).
"""
import math
import os
import time

import bpy
import numpy as np
from mathutils import Matrix, Vector

from . import buildings as B
from . import characters as CH
from . import core as C
from . import nature as N
from . import post as P
from . import props as PR

SCRATCH = "/tmp/sunturn-style-a_clay"

# --------------------------------------------------------------------------------------------
# moods (one key light each; values on the TECH_SPEC 7 relative scale)
# --------------------------------------------------------------------------------------------

def _dir(v):
    v = np.asarray(v, float)
    return v / np.linalg.norm(v)


MOODS = {
    "dawn": dict(
        to_sun=_dir((-0.82, 0.22, 0.3)), sun_col=(1.0, 0.62, 0.38), sun_power=9.0, sun_angle=2.5,
        amb_col=(0.42, 0.42, 0.72), amb_power=0.4,
        sky=[(0.0, "#f2b993"), (0.05, "#efc2a6"), (0.18, "#c4a6c6"), (0.45, "#7f86bd"), (1.0, "#5562a6")],
        sky_power=1.0, sun_glow=("#ffd09a", 2.2, 6.0), stars=0.0, moon=False,
        window=1.6, lamp=2.5, lamp_w=8.0, candle_w=1.2, window_w=6.0,
        fog=dict(density=0.0045, falloff=0.06, base_h=0.0, colour="#d9b7b8", sun_power=1.4, sun_exp=6,
                 sun_colour="#ffbf8a", start=6.0, max_dist=700.0, mist_density=0.06, mist_falloff=1.0,
                 mist_h=0.0, mist_start=14.0, max_opacity=0.8),
        exposure=0.4, grade=dict(sat=1.25, shadow_tint=(0.94, 0.95, 1.08), highlight_tint=(1.05, 1.0, 0.94)),
        bloom=dict(threshold=2.5, strength=0.3), samples=56),
    "night": dict(
        to_sun=_dir((-0.3, 0.85, 0.45)), sun_col=(0.6, 0.72, 1.0), sun_power=0.7, sun_angle=1.0,
        amb_col=(0.1, 0.14, 0.32), amb_power=0.26,
        sky=[(0.0, "#2b3a6a"), (0.06, "#25305e"), (0.25, "#18204a"), (1.0, "#0c1230")],
        sky_power=1.0, sun_glow=("#8fa4d8", 0.5, 30.0), stars=1.0, moon=True,
        window=4.5, lamp=9.0, lamp_w=150.0, candle_w=7.0, window_w=30.0,
        fog=dict(density=0.004, falloff=0.06, base_h=0.0, colour="#2a3766", sun_power=0.0, start=6.0,
                 max_dist=700.0, mist_density=0.012, mist_falloff=1.0, mist_h=0.0, mist_start=14.0, max_opacity=0.75),
        exposure=1.35, grade=dict(sat=1.08, shadow_tint=(0.92, 0.97, 1.1), highlight_tint=(1.08, 1.0, 0.9)),
        bloom=dict(threshold=1.2, strength=0.55), samples=96),
    "noon": dict(
        to_sun=_dir((-0.32, 0.3, 0.9)), sun_col=(1.0, 0.96, 0.9), sun_power=8.5, sun_angle=2.0,
        amb_col=(0.5, 0.62, 0.9), amb_power=0.85,
        sky=[(0.0, "#d9e3ea"), (0.06, "#bcd3ea"), (0.3, "#82abde"), (1.0, "#4f7cc6")],
        sky_power=1.0, sun_glow=("#ffffff", 0.0, 8.0), stars=0.0, moon=False,
        window=0.0, lamp=0.0, lamp_w=0.0, candle_w=0.3, window_w=0.0,
        fog=dict(density=0.003, falloff=0.05, base_h=0.0, colour="#c6d3e2", sun_power=0.0, start=8.0,
                 max_dist=700.0, max_opacity=0.7),
        exposure=-0.55, grade=dict(sat=1.04, shadow_tint=(0.95, 0.98, 1.06), highlight_tint=(1.03, 1.0, 0.96)),
        bloom=dict(threshold=4.0, strength=0.15), samples=48),
}

# --------------------------------------------------------------------------------------------
# camera (TECH_SPEC 8)
# --------------------------------------------------------------------------------------------

CAM_FOV_Y = 24.7
CAM_DIST = 16.0
CAM_H = 2.6
AIM_H = 1.6


def game_camera(cx=0.0, dist=CAM_DIST, height=CAM_H, aim_h=AIM_H, fov_y=CAM_FOV_Y, aperture=0.22,
                focus_y=0.0, name="game_cam"):
    """Perspective game camera. 'aperture' is the virtual aperture *diameter* in metres:
    a big virtual sensor => a shallow, miniature-like depth of field focused on the play plane."""
    cam = bpy.data.objects.get(name)
    if cam is None:
        cam = bpy.data.objects.new(name, bpy.data.cameras.new(name))
        C.link(cam)
    cd = cam.data
    cd.sensor_fit = "VERTICAL"
    cd.sensor_height = 24.0
    cd.angle_y = math.radians(fov_y)
    cd.clip_start = 0.5
    cd.clip_end = 3000.0
    cam.location = (cx, -dist, height)
    target = Vector((cx, 0.0, aim_h))
    cam.rotation_euler = (target - cam.location).to_track_quat("-Z", "Y").to_euler()
    cd.dof.use_dof = True
    fwd = (target - cam.location).normalized()
    cd.dof.focus_distance = (Vector((cx, focus_y, aim_h)) - cam.location).dot(fwd)
    cd.dof.aperture_fstop = max(cd.lens / 1000.0 / aperture, 0.01)
    cd.dof.aperture_blades = 0
    bpy.context.scene.camera = cam
    return cam


# --------------------------------------------------------------------------------------------
# world: sky gradient for camera rays, ambient 'sky light' for everything else, stars
# --------------------------------------------------------------------------------------------

def build_world(m):
    w = bpy.data.worlds.get("sky") or bpy.data.worlds.new("sky")
    bpy.context.scene.world = w
    nt = w.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    Nn, Lk = nt.nodes, nt.links
    out = Nn.new("ShaderNodeOutputWorld")
    tc = Nn.new("ShaderNodeTexCoord")
    nrm = Nn.new("ShaderNodeVectorMath"); nrm.operation = "NORMALIZE"
    Lk.new(tc.outputs["Generated"], nrm.inputs[0])
    sep = Nn.new("ShaderNodeSeparateXYZ"); Lk.new(nrm.outputs[0], sep.inputs[0])
    mr = Nn.new("ShaderNodeMapRange"); mr.clamp = True
    mr.inputs["From Min"].default_value = -0.02; mr.inputs["From Max"].default_value = 0.6
    Lk.new(sep.outputs["Z"], mr.inputs["Value"])
    ramp = Nn.new("ShaderNodeValToRGB")
    els = ramp.color_ramp.elements
    stops = m["sky"]
    els[0].position, els[0].color = stops[0][0], tuple(C.hexc(stops[0][1])) + (1,)
    els[1].position, els[1].color = stops[-1][0], tuple(C.hexc(stops[-1][1])) + (1,)
    for pos, col in stops[1:-1]:
        e = els.new(pos)
        e.color = tuple(C.hexc(col)) + (1,)
    Lk.new(mr.outputs["Result"], ramp.inputs["Fac"])
    # sun / moon glow
    dot = Nn.new("ShaderNodeVectorMath"); dot.operation = "DOT_PRODUCT"
    Lk.new(nrm.outputs[0], dot.inputs[0]); dot.inputs[1].default_value = tuple(m["to_sun"])
    mx = Nn.new("ShaderNodeMath"); mx.operation = "MAXIMUM"; mx.inputs[1].default_value = 0.0
    Lk.new(dot.outputs["Value"], mx.inputs[0])
    pw = Nn.new("ShaderNodeMath"); pw.operation = "POWER"; pw.inputs[1].default_value = m["sun_glow"][2]
    Lk.new(mx.outputs[0], pw.inputs[0])
    gm = Nn.new("ShaderNodeMath"); gm.operation = "MULTIPLY"; gm.inputs[1].default_value = m["sun_glow"][1]
    Lk.new(pw.outputs[0], gm.inputs[0])
    gcol = Nn.new("ShaderNodeVectorMath"); gcol.operation = "SCALE"
    gcol.inputs[0].default_value = tuple(C.hexc(m["sun_glow"][0]))
    Lk.new(gm.outputs[0], gcol.inputs["Scale"])
    add = Nn.new("ShaderNodeVectorMath"); add.operation = "ADD"
    Lk.new(ramp.outputs["Color"], add.inputs[0]); Lk.new(gcol.outputs[0], add.inputs[1])
    cur = add.outputs[0]
    if m["stars"]:
        vor = Nn.new("ShaderNodeTexVoronoi"); vor.inputs["Scale"].default_value = 260.0
        vor.feature = "F1"
        Lk.new(nrm.outputs[0], vor.inputs["Vector"])
        st = Nn.new("ShaderNodeMapRange"); st.clamp = True
        st.inputs["From Min"].default_value = 0.09; st.inputs["From Max"].default_value = 0.02
        Lk.new(vor.outputs["Distance"], st.inputs["Value"])
        sepc = Nn.new("ShaderNodeSeparateColor"); Lk.new(vor.outputs["Color"], sepc.inputs[0])
        thr = Nn.new("ShaderNodeMath"); thr.operation = "GREATER_THAN"; thr.inputs[1].default_value = 0.72
        Lk.new(sepc.outputs[0], thr.inputs[0])
        bright = Nn.new("ShaderNodeMath"); bright.operation = "MULTIPLY"
        Lk.new(st.outputs["Result"], bright.inputs[0]); Lk.new(thr.outputs[0], bright.inputs[1])
        hz = Nn.new("ShaderNodeMapRange"); hz.clamp = True
        hz.inputs["From Min"].default_value = 0.03; hz.inputs["From Max"].default_value = 0.25
        Lk.new(sep.outputs["Z"], hz.inputs["Value"])
        b2 = Nn.new("ShaderNodeMath"); b2.operation = "MULTIPLY"
        Lk.new(bright.outputs[0], b2.inputs[0]); Lk.new(hz.outputs["Result"], b2.inputs[1])
        b3 = Nn.new("ShaderNodeMath"); b3.operation = "MULTIPLY"; b3.inputs[1].default_value = 9.0 * m["stars"]
        Lk.new(b2.outputs[0], b3.inputs[0])
        sc = Nn.new("ShaderNodeVectorMath"); sc.operation = "SCALE"
        sc.inputs[0].default_value = (0.9, 0.93, 1.0)
        Lk.new(b3.outputs[0], sc.inputs["Scale"])
        add2 = Nn.new("ShaderNodeVectorMath"); add2.operation = "ADD"
        Lk.new(cur, add2.inputs[0]); Lk.new(sc.outputs[0], add2.inputs[1])
        cur = add2.outputs[0]
    bg_cam = Nn.new("ShaderNodeBackground")
    Lk.new(cur, bg_cam.inputs["Color"]); bg_cam.inputs["Strength"].default_value = m["sky_power"]
    bg_amb = Nn.new("ShaderNodeBackground")
    bg_amb.inputs["Color"].default_value = tuple(m["amb_col"]) + (1,)
    bg_amb.inputs["Strength"].default_value = m["amb_power"]
    lp = Nn.new("ShaderNodeLightPath")
    mix = Nn.new("ShaderNodeMixShader")
    Lk.new(lp.outputs["Is Camera Ray"], mix.inputs["Fac"])
    Lk.new(bg_amb.outputs[0], mix.inputs[1]); Lk.new(bg_cam.outputs[0], mix.inputs[2])
    Lk.new(mix.outputs[0], out.inputs["Surface"])
    w.mist_settings.start = 0.0
    w.mist_settings.depth = 1000.0
    w.mist_settings.falloff = "LINEAR"
    return w


def light(name, kind, loc, power, colour, radius=0.05, rot=None, size=None, size_y=None, shadow_soft=True):
    ld = bpy.data.lights.new(name, kind)
    ld.energy = power
    ld.color = colour
    if kind in ("POINT", "SPOT"):
        ld.shadow_soft_size = radius
    if kind == "AREA":
        ld.shape = "RECTANGLE"
        ld.size = size or 0.5
        ld.size_y = size_y or 0.5
    ob = bpy.data.objects.new(name, ld)
    C.link(ob, C.get_collection("lights"))
    ob.location = loc
    if rot is not None:
        ob.rotation_euler = rot
    return ob


def build_lights(m, lantern_pos, window_pos, candle_pos):
    sun = bpy.data.lights.new("key", "SUN")
    sun.energy = m["sun_power"]
    sun.color = m["sun_col"]
    sun.angle = math.radians(m["sun_angle"])
    so = bpy.data.objects.new("key", sun)
    C.link(so, C.get_collection("lights"))
    so.rotation_euler = Vector(tuple(-np.asarray(m["to_sun"]))).to_track_quat("-Z", "Y").to_euler()
    if m["lamp_w"]:
        light("lantern_light", "POINT", lantern_pos, m["lamp_w"], (1.0, 0.62, 0.3), radius=0.08)
    if m["window_w"]:
        # the window's light spilling out (a rect light in the window opening, facing the camera side)
        light("window_light", "AREA", window_pos, m["window_w"], (1.0, 0.6, 0.32), size=0.7, size_y=0.7,
              rot=(math.radians(90), 0, 0))
    if m["candle_w"]:
        light("candle_light", "POINT", candle_pos, m["candle_w"], (1.0, 0.6, 0.28), radius=0.02)
    return so


# --------------------------------------------------------------------------------------------
# scene assembly
# --------------------------------------------------------------------------------------------

LAYOUT = dict(
    cottage=(-4.55, 2.75, 0.0), lantern=(-1.35, 1.2, 0.0), crate=(-0.3, 1.45, 0.0),
    tree=(4.4, 2.55, 0.0), bush_a=(3.05, 1.9, 0.0), bush_b=(7.05, 1.55, 0.0), boulder=(6.15, 0.95, 0.0),
    lale=(1.55, -0.12, 0.0), lokum=(0.55, -0.32, 0.0),
)


def build_scene(mood="dawn", characters=True, backdrop=True, scatter=True, foreground=True):
    t0 = time.time()
    C.reset_scene()
    m = MOODS[mood]
    sc = bpy.context.scene
    env = C.get_collection("env")
    # ---- play plane & near
    N.ground()
    cx, cy, cz = LAYOUT["cottage"]
    cot = B.cottage("cottage", loc=LAYOUT["cottage"])
    B.cottage_dressing(loc=LAYOUT["cottage"])
    post, glass, lpos = PR.lantern_post(loc=LAYOUT["lantern"])
    x, y, _ = LAYOUT["crate"]
    PR.crate(loc=(x, y, 0.0), rot=0.12)
    PR.cat_sleeping(loc=(x - 0.02, y - 0.02, 0.535), rot=0.25)
    PR.clay_pot("pot_big", h=0.62, r=0.25, kind=1, loc=(x + 0.62, y + 0.12, 0.0), seed=1,
                colour=("#8e4a2e", "#d98a58"), band="#efd7a8")
    PR.clay_pot("pot_mid", h=0.4, r=0.21, kind=0, loc=(x + 1.0, y - 0.18, 0.0), seed=2,
                colour=("#6b4a52", "#c08a7a"), band="#f2dcae")
    PR.clay_pot("pot_small", h=0.22, r=0.17, kind=2, loc=(x + 0.5, y - 0.42, 0.0), seed=3,
                colour=("#3e5e6e", "#6fa3ab"), band="#f3e3c0")
    N.hero_tree("tree_hero", loc=LAYOUT["tree"])
    N.bush("bush_a", loc=LAYOUT["bush_a"], size=(0.95, 0.75, 0.8), seed=41, flowers=("#f6ecd8", 16))
    N.bush("bush_b", loc=LAYOUT["bush_b"], size=(1.2, 0.85, 0.95), seed=43)
    N.boulder("boulder", loc=LAYOUT["boulder"], size=1.35, seed=51)
    PR.picket_fence("fence", -9.5, -7.1, loc=(0, 1.9, 0.0), seed=11)
    if scatter:
        avoid = [(-7.2, -1.9, 1.0, 4.8), (-1.6, -1.1, 1.0, 1.4), (-0.4, 1.3, 0.9, 1.8), (4.1, 4.7, 2.2, 2.9),
                 (5.4, 6.9, 0.4, 1.5), (-0.3, 2.6, -2.7, 0.75)]
        N.scatter_verges(avoid=avoid)
    # ---- near backdrop
    if backdrop:
        N.fairy_chimney("fairy_chimney", loc=(-0.4, 11.0, 0.3), height=6.2, seed=61)
        N.fairy_chimney("fairy_chimney_b", loc=(-9.8, 13.0, 0.35), height=5.6, seed=62, door=False)
        N.fairy_chimney("fairy_chimney_c", loc=(10.8, 14.5, 0.35), height=7.0, seed=63, door=False)
        N.small_tree("tree_small", loc=(-8.6, 7.5, 0.3), seed=31, scale=1.1)
        N.small_tree("tree_small_b", loc=(7.6, 8.0, 0.3), seed=33, scale=0.9)
        PR.stone_wall("stone_wall", -6.0, -0.9, loc=(0, 5.6, 0.18), seed=13)
        PR.stone_wall("stone_wall_b", 1.6, 5.2, loc=(0, 5.9, 0.2), seed=14, height=0.6)
        # ---- mid / far layers
        N.hill_layer("mid_spires", 34, -45, 45, 2.2, 0.8, 101, "#9c7f97", "#e9b99a", spires=7, spire_h=(3.5, 7), res=0.6)
        N.hill_layer("far_hills", 85, -90, 90, 9.0, 3.0, 102, "#8d82a6", "#d7aea4", spires=4, spire_h=(10, 20), res=1.6)
        N.hill_layer("far_ridge", 230, -260, 260, 22.0, 8.0, 103, "#8a88b0", "#c8a9b5", res=4.0)
        # distant volcano silhouette
        volc = C.blobs("volcano", [dict(t="ELLIPSOID", co=(-60, 300, 0), r=60, s=(110, 60, 62)),
                                   dict(t="ELLIPSOID", co=(-60, 300, 40), r=30, s=(45, 30, 30))], res=8.0)
        C.gouache(volc, "#8f8ab3", "#c3a8c2", ao=0.0, noise=0.03, noise_scale=0.02, seed=5)
        C.finish(volc)
        for i, (x, z, s) in enumerate([(-130, 52, 34), (60, 60, 26), (170, 46, 40), (-20, 70, 18)]):
            N.cloud("cloud%d" % i, (x, 520, z), size=s, seed=91 + i)
    # ---- foreground (between camera and path; dark and out of focus)
    if foreground:
        fb = N.bush("fore_bush_l", loc=(-4.6, -5.4, -0.2), size=(1.3, 0.9, 1.0), seed=71, dark="#13251f",
                    mid="#24402f", light="#4d6b3e", loose=10)
        for i, (x, y) in enumerate([(-3.7, -5.0), (3.9, -5.2), (4.7, -5.8), (-5.3, -4.6)]):
            f = N.fern("fern%d" % i, seed=80 + i, fronds=8, length=1.0 + 0.2 * (i % 2))
            C.place(f, (x, y, -0.1), (0, 0, i * 1.3))
        N.boulder("fore_rock", loc=(3.3, -4.8, -0.15), size=0.9, seed=58, moss=True, dark="#3b3140", light="#7a6268")
        N.bush("fore_bush_r", loc=(4.9, -5.0, -0.2), size=(1.0, 0.8, 0.85), seed=73, dark="#13251f",
               mid="#24402f", light="#4d6b3e", loose=6)
    # ---- characters
    candle_pos = (0, 0, 0)
    if characters:
        L = CH.build_lale()
        CH.pose_lale_walk(L)
        L.place(LAYOUT["lale"], 42)
        K = CH.build_lokum()
        CH.pose_lokum_walk(K)
        sh = K.parts["shell"]
        sh.location = (LAYOUT["lokum"][0], LAYOUT["lokum"][1], 0.1)
        sh.rotation_euler.z = math.radians(-18)
        bpy.context.view_layer.update()
        candle_pos = tuple(K.parts["flame"].matrix_world.translation + Vector((0, 0, 0.012)))
    # ---- emissive levels
    C.set_emit_strength("emit_window", m["window"])
    C.set_emit_strength("emit_lamp", m["lamp"])
    C.set_emit_strength("emit_fire", max(m["lamp"], 3.0))
    win = (LAYOUT["cottage"][0] + B.WIN["x"], LAYOUT["cottage"][1] - B.D / 2 - 0.08,
           B.WIN["z"] + B.WIN["h"] / 2)
    build_lights(m, (lpos[0], lpos[1], lpos[2] - 0.02), win, candle_pos)
    if m["moon"]:
        moon_dir = Vector((-0.139, 0.99, 0.125)).normalized()
        mo = C.sphere("moon", 9.0, loc=tuple(Vector((0, -16, 2.6)) + moon_dir * 600), seg=32, rings=16)
        mat = C.mat_emit("emit_moon", "#e8eeff", 6.0, base="#e8eeff")
        C.finish(mo, mat)
        mo.visible_shadow = False
    build_world(m)
    game_camera()
    print("[scene] built %s in %.1fs" % (mood, time.time() - t0))
    return m


def setup_render(res=(1600, 900), samples=64, threads=2):
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    cy = sc.cycles
    cy.device = "CPU"
    cy.samples = samples
    cy.use_adaptive_sampling = True
    cy.adaptive_threshold = 0.03
    cy.use_denoising = True
    try:
        cy.denoiser = "OPENIMAGEDENOISE"
    except Exception:
        pass
    cy.max_bounces = 6
    cy.diffuse_bounces = 3
    cy.glossy_bounces = 2
    cy.transmission_bounces = 2
    cy.volume_bounces = 0
    cy.transparent_max_bounces = 4
    cy.caustics_reflective = False
    cy.caustics_refractive = False
    cy.sample_clamp_indirect = 6.0
    cy.blur_glossy = 1.0
    sc.render.threads_mode = "FIXED"
    sc.render.threads = threads
    sc.render.resolution_x, sc.render.resolution_y = res
    sc.render.resolution_percentage = 100
    sc.render.film_transparent = False
    sc.view_layers[0].use_pass_mist = True
    st = sc.render.image_settings
    st.media_type = "MULTI_LAYER_IMAGE"
    st.file_format = "OPEN_EXR_MULTILAYER"
    st.exr_codec = "NONE"
    st.color_depth = "32"
    sc.view_settings.view_transform = "AgX"


def hexlin(h):
    return C.hexc(h)


def render_and_post(m, out_png, painterly=None, tag="frame", fog=True):
    sc = bpy.context.scene
    os.makedirs(SCRATCH, exist_ok=True)
    exr = os.path.join(SCRATCH, tag + ".exr")
    sc.render.filepath = exr
    t = time.time()
    bpy.ops.render.render(write_still=True)
    print("[render] %s %.1fs" % (tag, time.time() - t))
    finish_exr(m, exr, out_png, painterly, fog)


def finish_exr(m, exr, out_png, painterly=None, fog=True):
    sc = bpy.context.scene
    ch = P.read_exr(exr)
    rgb = P.layer_rgb(ch)
    dist = ch["ViewLayer.Mist.Z"] * 1000.0
    cam = sc.camera
    if fog:
        f = dict(m["fog"])
        f["colour"] = hexlin(f["colour"])
        if f.get("sun_power"):
            f["sun_colour"] = hexlin(f["sun_colour"])
            f["sun_dir"] = m["to_sun"]
        rgb, _ = P.height_fog(rgb, dist, cam, f)
    rgb = P.bloom(rgb, **m["bloom"])
    rgb = P.grade(rgb, **m["grade"])
    rgb = P.vignette(rgb, 0.2)
    P.save_display(rgb.astype(np.float32), out_png, sc, exposure=m["exposure"])
    print("[post] wrote", out_png)
    if painterly:
        pr = P.kuwahara(rgb, radius=5, sectors=8, q=8.0)
        pr = P.grade(pr, sat=1.0, contrast=1.03)
        pr = P.paper(pr, 0.02)
        P.save_display(pr.astype(np.float32), painterly, sc, exposure=m["exposure"])
        print("[post] wrote", painterly)
    return rgb
