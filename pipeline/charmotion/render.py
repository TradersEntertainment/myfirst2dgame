"""Blender renders driven by the core's joint dump (no Blender animation, no Blender physics): every
frame, each bone of the armature is set from the dump's world transform of the joint of the same
name (scene S -> Blender with st_coords' to_blender_* conversion), then Cycles renders.

    python -m charmotion.render strips   [--dump D] [--variant springs]   contact sheets + silhouettes
    python -m charmotion.render weights                                   heat pictures, skeleton
    python -m charmotion.render film     [--dump D] [--res 960x540] [--samples 16]
    python -m charmotion.render still --dump D --t 3.2 --out x.png         one frame (development)

Cameras: side-on (she runs toward screen right), long lens. Strips use an orthographic camera that
follows the pelvis (equivalent to the game's long lens at 16 m), the film a perspective camera at 16 m.
"""
import argparse
import json
import math
import os
import sys
import time

import bpy  # noqa: F401
import numpy as np
from mathutils import Matrix, Quaternion, Vector
from PIL import Image, ImageDraw, ImageFont

from . import common

PREV = common.PREVIEWS


# ------------------------------------------------------------------------------------- scene
def open_build(tag=""):
    path = os.path.join(common.work_dir(tag), "lale_build.blend")
    bpy.ops.wm.open_mainfile(filepath=path)
    arm = bpy.data.objects["lale_rig"]
    return arm


def figure_objects():
    out = []
    for o in bpy.data.objects:
        if o.type == "MESH" and o.parent is not None and o.parent.name == "lale_rig":
            out.append(o)
    return out


def set_visibility(mode="draft", coat="long", bag=False):
    """mode draft: our evening figure. coat long|knee|before (generator weights)."""
    for o in figure_objects():
        hide = False
        if o.name == "lale_body":
            hide = coat != "long"
        elif o.name == "lale_body_knee":
            hide = coat != "knee"
        elif o.name == "lale_body_before":
            hide = coat != "before"
        elif o.name.startswith("lale_bag"):
            hide = not bag
        o.hide_render = hide
        o.hide_viewport = hide


def setup_render(res=(480, 640), samples=12, transparent=False):
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    try:
        sc.cycles.denoiser = "OPENIMAGEDENOISE"
    except Exception:
        pass
    sc.cycles.max_bounces = 4
    sc.cycles.diffuse_bounces = 2
    sc.cycles.glossy_bounces = 2
    sc.cycles.transparent_max_bounces = 4
    sc.render.threads_mode = "FIXED"
    sc.render.threads = 2
    sc.render.resolution_x, sc.render.resolution_y = res
    sc.render.resolution_percentage = 100
    sc.render.film_transparent = transparent
    sc.render.image_settings.file_format = "PNG"
    sc.render.image_settings.color_mode = "RGBA" if transparent else "RGB"
    sc.view_settings.view_transform = "AgX" if "AgX" in [v for v in ("AgX",)] else "Filmic"
    return sc


def world(color=(0.2, 0.2, 0.21), strength=1.0):
    sc = bpy.context.scene
    w = bpy.data.worlds.get("cm_world") or bpy.data.worlds.new("cm_world")
    sc.world = w
    w.use_nodes = True
    bg = w.node_tree.nodes["Background"]
    bg.inputs[0].default_value = (*color, 1)
    bg.inputs[1].default_value = strength


def add_light(name, kind, loc, rot=(0, 0, 0), energy=3.0, color=(1, 1, 1), size=0.5):
    ob = bpy.data.objects.get(name)
    if ob is None:
        ld = bpy.data.lights.new(name, kind)
        ob = bpy.data.objects.new(name, ld)
        bpy.context.scene.collection.objects.link(ob)
    ob.data.energy = energy
    ob.data.color = color
    if kind in ("AREA",):
        ob.data.size = size
    if kind in ("POINT", "SPOT"):
        ob.data.shadow_soft_size = size
    ob.location = loc
    ob.rotation_euler = rot
    return ob


def plane(name, size, loc, rot, rgb, rough=0.9):
    ob = bpy.data.objects.get(name)
    if ob is None:
        bpy.ops.mesh.primitive_plane_add(size=1)
        ob = bpy.context.active_object
        ob.name = name
        m = bpy.data.materials.new(name + "_m")
        m.use_nodes = True
        p = m.node_tree.nodes["Principled BSDF"]
        p.inputs["Base Color"].default_value = (*rgb, 1)
        p.inputs["Roughness"].default_value = rough
        ob.data.materials.append(m)
    ob.scale = (size[0], size[1], 1)
    ob.location = loc
    ob.rotation_euler = rot
    return ob


def camera(name="cm_cam", ortho=None, lens=None):
    ob = bpy.data.objects.get(name)
    if ob is None:
        ob = bpy.data.objects.new(name, bpy.data.cameras.new(name))
        bpy.context.scene.collection.objects.link(ob)
    if ortho:
        ob.data.type = "ORTHO"
        ob.data.ortho_scale = ortho
    else:
        ob.data.type = "PERSP"
        ob.data.lens = lens or 85
    ob.data.sensor_fit = "VERTICAL"
    ob.data.sensor_height = 24
    ob.data.clip_end = 200
    ob.rotation_euler = (math.pi / 2, 0, 0)  # looks along +Y (Blender) = into the screen (S +Z)
    bpy.context.scene.camera = ob
    return ob


def studio(ground=True):
    """Neutral stage for strips: mid-grey, soft key from the camera side, a cool rim from behind."""
    world((0.16, 0.165, 0.18), 1.0)
    add_light("cm_key", "AREA", (-2.5, -4.0, 3.5), (math.radians(55), 0, math.radians(-30)), 900, (1, 0.97, 0.92), 3)
    add_light("cm_rim", "AREA", (2.0, 3.5, 2.5), (math.radians(-60), 0, math.radians(150)), 500, (0.75, 0.85, 1.0), 2)
    if ground:
        plane("cm_ground", (60, 8), (0, 2, 0), (0, 0, 0), (0.09, 0.09, 0.1))


# ------------------------------------------------------------------------------------- dump
class Dump:
    def __init__(self, path):
        with open(path) as f:
            js = json.load(f)
        self.js = js
        self.names = [j["name"] for j in js["joints"]]
        self.parents = [j["parent"] for j in js["joints"]]
        self.samples = js["samples"]
        self.t = np.array([s["t"] for s in self.samples])
        self.fps = js["fps"]
        self.J = np.array([s["j"] for s in self.samples], dtype=np.float32)  # frames x joints x 10

    def index(self, t):
        return int(np.argmin(np.abs(self.t - t)))

    def pos(self, i, name):
        return self.J[i, self.names.index(name), :3]


def s2b_pos(p):
    return Vector((float(p[0]), float(p[2]), float(p[1])))


def s2b_quat(q):
    return Quaternion((float(q[3]), float(-q[0]), float(-q[2]), float(-q[1])))


class Poser:
    def __init__(self, arm, names):
        self.arm = arm
        self.bones = []
        idx = {n: i for i, n in enumerate(names)}
        for pb in arm.pose.bones:
            b = pb.bone
            if b.name not in idx:
                continue
            rest = b.matrix_local.copy()
            rrot = rest.to_3x3().to_4x4()
            prest = b.parent.matrix_local.copy() if b.parent else None
            self.bones.append((pb, idx[b.name], rest, rrot, prest, b.parent.name if b.parent else None))
        # parents first
        order = {b.name: i for i, b in enumerate(self._ordered(arm))}
        self.bones.sort(key=lambda x: order[x[0].name])

    @staticmethod
    def _ordered(arm):
        out = []

        def walk(b):
            out.append(b)
            for c in b.children:
                walk(c)
        for b in arm.data.bones:
            if b.parent is None:
                walk(b)
        return out

    def apply(self, row):
        M = {}
        for pb, j, rest, rrot, prest, parent in self.bones:
            r = row[j]
            Mb = Matrix.Translation(s2b_pos(r[:3])) @ s2b_quat(r[3:7]).to_matrix().to_4x4() @ rrot
            M[pb.name] = Mb
            if parent is None:
                basis = rest.inverted() @ Mb
            else:
                basis = (prest.inverted() @ rest).inverted() @ M[parent].inverted() @ Mb
            pb.matrix_basis = basis
        bpy.context.view_layer.update()


# ------------------------------------------------------------------------------------- strips
def render_to(path):
    bpy.context.scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    return Image.open(path).convert("RGBA")


def label(img, text, xy=(6, 4), fill=(235, 235, 235)):
    d = ImageDraw.Draw(img)
    d.text(xy, text, fill=fill)
    return img


def strip_frames(dump, poser, times, cell=(240, 330), view_h=2.5, title="", out=None, silhouette=True,
                 samples=10, ground_y=0.0):
    sc = setup_render(cell, samples, transparent=True)
    cam = camera(ortho=view_h * cell[0] / cell[1] if cell[0] > cell[1] else view_h)
    cam.data.sensor_fit = "VERTICAL"
    cam.data.ortho_scale = view_h
    cells, sils = [], []
    tmp = common.scratch("cell.png")
    for t in times:
        i = dump.index(t)
        poser.apply(dump.J[i])
        px = float(dump.pos(i, "pelvis")[0])
        cam.location = (px, -20.0, ground_y + view_h / 2 - 0.12)
        hy = float(dump.pos(i, "pelvis")[1])
        for ln, off in (("cm_key", (-2.5, -4.0, 2.6)), ("cm_rim", (2.0, 3.5, 1.6))):
            lo = bpy.data.objects.get(ln)
            if lo is not None:
                lo.location = (px + off[0], off[1], hy + off[2])
        im = render_to(tmp)
        bg = Image.new("RGBA", im.size, (40, 41, 46, 255))
        d = ImageDraw.Draw(bg)
        gy = int(cell[1] * (1.0 - 0.12 / view_h))
        d.line([(0, gy), (cell[0], gy)], fill=(80, 80, 84), width=1)
        comp = Image.alpha_composite(bg, im)
        label(comp, "%.3fs" % dump.t[i], (4, cell[1] - 14), (200, 200, 200))
        cells.append(comp.convert("RGB"))
        a = np.array(im)[:, :, 3]
        sil = np.where(a > 128, 0, 238).astype(np.uint8)
        s = Image.fromarray(sil).convert("RGB")
        ImageDraw.Draw(s).line([(0, gy), (cell[0], gy)], fill=(160, 160, 160), width=1)
        sils.append(s)
    W = cell[0] * len(cells)
    H = cell[1] + 20
    sheet = Image.new("RGB", (W, H * (2 if silhouette else 1)), (30, 30, 34))
    for k, c in enumerate(cells):
        sheet.paste(c, (k * cell[0], 20))
        if silhouette:
            sheet.paste(sils[k], (k * cell[0], H + 20))
    label(sheet, title)
    if out:
        sheet.save(out)
    return sheet


def ghost_frame(dump, poser, times, out, title="", view=(1600, 420), samples=10, lines=True):
    """One wide frame: ghosts of the figure along the path; the arcs of pelvis, head and braid tip."""
    t0, t1 = times[0], times[-1]
    i0, i1 = dump.index(t0), dump.index(t1)
    xs = dump.J[i0:i1 + 1, dump.names.index("pelvis"), 0]
    x_lo, x_hi = float(xs.min()) - 1.2, float(xs.max()) + 1.2
    view_w = x_hi - x_lo
    view_h = view_w * view[1] / view[0]
    if view_h < 2.6:
        view_h = 2.6
        view_w = view_h * view[0] / view[1]
    sc = setup_render(view, samples, transparent=True)
    cam = camera()
    cam.data.type = "ORTHO"
    cam.data.sensor_fit = "HORIZONTAL"
    cam.data.ortho_scale = view_w
    cx = 0.5 * (x_lo + x_hi)
    cy = view_h / 2 - 0.15
    cam.location = (cx, -20.0, cy)
    acc = None
    tmp = common.scratch("ghost.png")
    n = len(times)
    for k, t in enumerate(times):
        i = dump.index(t)
        poser.apply(dump.J[i])
        im = render_to(tmp)
        a = np.array(im).astype(np.float32)
        alpha = 0.35 + 0.65 * (k == n - 1 or k == 0)
        a[:, :, 3] *= alpha if k not in (0, n - 1) else 1.0
        layer = Image.fromarray(a.astype(np.uint8))
        acc = layer if acc is None else Image.alpha_composite(acc, layer)
    bg = Image.new("RGBA", acc.size, (38, 39, 44, 255))
    comp = Image.alpha_composite(bg, acc).convert("RGB")
    d = ImageDraw.Draw(comp)
    sx = view[0] / view_w

    def proj(p):
        return (view[0] / 2 + (p[0] - cx) * sx, view[1] / 2 - (p[1] - cy) * sx)
    gy = proj((0, 0))[1]
    d.line([(0, gy), (view[0], gy)], fill=(90, 90, 95), width=1)
    if lines:
        for name, col in (("pelvis", (255, 210, 80)), ("head", (120, 220, 255)), (tip_name(dump), (255, 90, 70))):
            if name not in dump.names:
                continue
            j = dump.names.index(name)
            pts = [proj(dump.J[i, j, :3]) for i in range(i0, i1 + 1)]
            d.line(pts, fill=col, width=2)
        d.text((8, view[1] - 16), "arcs: pelvis (yellow), head (blue), braid fold (red)", fill=(220, 220, 220))
    d.text((8, 6), title, fill=(240, 240, 240))
    comp.save(out)
    return comp


def tip_name(dump):
    br = [n for n in dump.names if n.startswith("braid_")]
    return sorted(br)[-1] if br else "head"


# ------------------------------------------------------------------------------------- weights
def weights_pictures(arm, out_dir):
    """Heat pictures: each chain's summed weight on the figure, front / side / back, rest pose."""
    rig = json.load(open(common.rig_path(common.load_spec())))
    chains = {s["name"]: s["joints"] for s in rig["springs"]}
    groups = [("coat_fl", ["coat_fl"]), ("coat_fr", ["coat_fr"]), ("coat_bl", ["coat_bl"]), ("coat_br", ["coat_br"]),
              ("all coat chains", ["coat_"]), ("pelvis", ["pelvis"]), ("thighs (after)", ["thigh"]), ("braid + strands", ["braid", "strand"])]
    body = bpy.data.objects["lale_body"]
    set_visibility()
    for o in figure_objects():
        if o.name not in ("lale_body",) and not o.name.startswith("lale_braid") and not o.name.startswith("lale_leg_repair"):
            o.hide_render = True
    setup_render((300, 420), 8)
    world((0.05, 0.05, 0.06), 1.0)
    add_light("cm_key", "SUN", (0, -5, 5), (math.radians(40), 0, math.radians(-20)), 3.0)
    cam = camera(ortho=1.9)
    sheets = []
    vg_index = {g.index: g.name for g in body.vertex_groups}
    me = body.data
    heat_mat = bpy.data.materials.new("cm_heat")
    heat_mat.use_nodes = True
    nt = heat_mat.node_tree
    nt.nodes.clear()
    attr = nt.nodes.new("ShaderNodeVertexColor")
    attr.layer_name = "heat"
    em = nt.nodes.new("ShaderNodeEmission")
    outn = nt.nodes.new("ShaderNodeOutputMaterial")
    mix = nt.nodes.new("ShaderNodeMixShader")
    dif = nt.nodes.new("ShaderNodeBsdfDiffuse")
    nt.links.new(attr.outputs["Color"], em.inputs["Color"])
    nt.links.new(attr.outputs["Color"], dif.inputs["Color"])
    em.inputs["Strength"].default_value = 0.6
    nt.links.new(em.outputs[0], mix.inputs[1])
    nt.links.new(dif.outputs[0], mix.inputs[2])
    mix.inputs[0].default_value = 0.5
    nt.links.new(mix.outputs[0], outn.inputs[0])
    orig_mats = list(me.materials)
    for title, prefixes in groups:
        w = np.zeros(len(me.vertices))
        for v in me.vertices:
            for g in v.groups:
                nm = vg_index[g.group]
                if any(nm.startswith(p) for p in prefixes):
                    w[v.index] += g.weight
        w = np.clip(w, 0, 1)
        if "heat" in me.color_attributes:
            me.color_attributes.remove(me.color_attributes["heat"])
        ca = me.color_attributes.new("heat", "FLOAT_COLOR", "POINT")
        cols = np.zeros((len(w), 4))
        # dark blue -> red -> yellow
        cols[:, 0] = np.clip(w * 2, 0, 1)
        cols[:, 1] = np.clip(w * 2 - 1, 0, 1) * 0.9
        cols[:, 2] = np.clip(0.35 - w, 0, 1)
        cols[:, 3] = 1
        cols[:, :3] = cols[:, :3] ** 2.2 + 0.01
        ca.data.foreach_set("color", cols.ravel())
        me.materials.clear()
        me.materials.append(heat_mat)
        row = []
        for name, (loc, rot) in (("front", ((0, -10, 0.9), (math.pi / 2, 0, 0))), ("side", ((10, 0, 0.9), (math.pi / 2, 0, math.pi / 2))),
                                 ("back", ((0, 10, 0.9), (math.pi / 2, 0, math.pi)))):
            cam.location = loc
            cam.rotation_euler = rot
            im = render_to(common.scratch("w.png")).convert("RGB")
            label(im, "%s - %s" % (title, name))
            row.append(im)
        sheets.append(row)
    me.materials.clear()
    for m in orig_mats:
        me.materials.append(m)
    W = sum(i.width for i in sheets[0])
    H = sheets[0][0].height
    cols_n = 2
    rows_n = (len(sheets) + 1) // 2
    big = Image.new("RGB", (W * cols_n, H * rows_n), (0, 0, 0))
    for k, row in enumerate(sheets):
        x0 = (k % cols_n) * W
        y0 = (k // cols_n) * H
        for m, im in enumerate(row):
            big.paste(im, (x0 + m * im.width, y0))
    big.save(os.path.join(out_dir, "lale_weights_heat.png"))
    return big


def skeleton_picture(arm, out_dir):
    set_visibility()
    setup_render((520, 760), 12)
    studio(ground=False)
    cam = camera(ortho=1.95)
    out = []
    names = [b.name for b in arm.data.bones]
    for view, loc, rot in (("front", (0, -10, 0.92), (math.pi / 2, 0, 0)), ("side", (10, 0, 0.92), (math.pi / 2, 0, math.pi / 2))):
        cam.location = loc
        cam.rotation_euler = rot
        im = render_to(common.scratch("sk.png")).convert("RGB")
        im = Image.blend(im, Image.new("RGB", im.size, (0, 0, 0)), 0.35)
        d = ImageDraw.Draw(im)
        from bpy_extras.object_utils import world_to_camera_view
        sc = bpy.context.scene

        def P(v):
            c = world_to_camera_view(sc, cam, v)
            return (c.x * im.width, (1 - c.y) * im.height)
        for b in arm.data.bones:
            if b.parent is None:
                continue
            col = (230, 230, 230)
            if b.name.startswith("coat"):
                col = (90, 180, 255)
            elif b.name.startswith(("braid", "strand")):
                col = (255, 90, 70)
            elif b.name.startswith(("bag", "astro", "watch")):
                col = (240, 210, 70)
            elif b.name.startswith(("pole", "hood")):
                col = (200, 150, 80)
            h = b.head_local
            ph = b.parent.head_local
            if any(b.name.startswith(p) for p in ("index", "middle", "ring", "pinky", "thumb")):
                continue
            d.line([P(ph), P(h)], fill=col, width=2)
            d.ellipse([P(h)[0] - 2, P(h)[1] - 2, P(h)[0] + 2, P(h)[1] + 2], fill=col)
        label(im, ("skeleton, front: 80 generated joints (white) + ours: coat (blue), braid/strands (red), astrolabe/watch/bag (yellow), pole prop (brown)") if view == "front" else "skeleton, side")
        out.append(im)
    W = sum(i.width for i in out)
    big = Image.new("RGB", (W, out[0].height))
    x = 0
    for i in out:
        big.paste(i, (x, 0))
        x += i.width
    big.save(os.path.join(out_dir, "lale_skeleton.png"))


# ------------------------------------------------------------------------------------- film
def night_street(arm):
    """A plain dark street strip with a wall; a small warm lantern near the ground that travels with
    her (a test light), and a cool sky rim from behind and above that also follows her."""
    world((0.004, 0.006, 0.012), 1.0)
    plane("cm_ground", (80, 8), (0, 2, 0), (0, 0, 0), (0.06, 0.055, 0.05), 0.8)
    plane("cm_wall", (80, 6), (0, 3.2, 3), (math.pi / 2, 0, 0), (0.07, 0.065, 0.06), 0.95)
    lan = add_light("cm_lantern", "POINT", (0, -0.6, 0.45), (0, 0, 0), 30, (1.0, 0.6, 0.28), 0.05)
    rim = add_light("cm_rim", "SPOT", (0, 1.4, 2.6), (0, 0, 0), 1400, (0.55, 0.68, 1.0), 0.3)
    rim.data.spot_size = math.radians(40)
    rim.data.spot_blend = 0.6
    fill = add_light("cm_fill", "AREA", (0, -6, 3), (math.radians(60), 0, 0), 120, (0.5, 0.6, 0.85), 6)
    sky = add_light("cm_sky", "SUN", (0, 0, 10), (math.radians(-35), 0, math.radians(180)), 0.25, (0.55, 0.65, 1.0))
    for n in ("cm_key", "cm_sun"):
        o = bpy.data.objects.get(n)
        if o:
            bpy.data.objects.remove(o)
    return lan, rim, fill


def aim(ob, target):
    d = Vector(target) - ob.location
    ob.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()


def day_street(arm):
    world((0.55, 0.62, 0.75), 0.9)
    plane("cm_ground", (80, 8), (0, 2, 0), (0, 0, 0), (0.32, 0.29, 0.25), 0.9)
    plane("cm_wall", (80, 6), (0, 2.6, 3), (math.pi / 2, 0, 0), (0.55, 0.5, 0.44), 0.95)
    add_light("cm_sun", "SUN", (0, 0, 10), (math.radians(50), math.radians(10), math.radians(-35)), 4.0, (1.0, 0.95, 0.88))
    for n in ("cm_lantern", "cm_rim", "cm_fill"):
        o = bpy.data.objects.get(n)
        if o:
            bpy.data.objects.remove(o)


def film(dump, poser, out_dir, name, res=(960, 540), samples=16, fps=24, height_frac=0.3, t0=0.0, t1=None,
         day=False, captions=None, max_frames=210):
    t1 = t1 if t1 is not None else float(dump.t[-1])
    times = np.arange(t0, t1, 1.0 / fps)[:max_frames]
    sc = setup_render(res, samples)
    lan = rim = fill = None
    if day:
        day_street(None)
    else:
        lan, rim, fill = night_street(None)
    # perspective long lens from 16 m: frame height so that 1.66 m = height_frac of the frame
    cam = camera(lens=85)
    dist = 16.0
    frame_h = 1.66 / height_frac
    cam.data.lens = 24.0 * dist / frame_h
    fdir = os.path.join(common.SCRATCH, "film_" + name)
    os.makedirs(fdir, exist_ok=True)
    camx = None
    t_start = time.time()
    for k, t in enumerate(times):
        i = dump.index(t)
        poser.apply(dump.J[i])
        px = float(dump.pos(i, "pelvis")[0])
        # the game camera follows with a little lag and a lead in the direction of travel
        target = px + 0.6
        camx = target if camx is None else camx + (target - camx) * 0.25
        cam.location = (camx, -dist, 1.45)
        if lan is not None:
            lan.location = (px + 0.5, -0.35, 0.4)
            hy = float(dump.pos(i, "pelvis")[1])
            rim.location = (px - 0.9, 1.3, hy + 1.9)
            aim(rim, (px, 0.0, hy + 0.5))
            fill.location = (camx, -6.0, 3.0)
        p = os.path.join(fdir, "f%04d.png" % k)
        sc.render.filepath = p
        bpy.ops.render.render(write_still=True)
        if captions:
            im = Image.open(p).convert("RGB")
            cap = captions(t)
            d = ImageDraw.Draw(im)
            d.rectangle([0, res[1] - 22, res[0], res[1]], fill=(0, 0, 0))
            d.text((8, res[1] - 18), cap, fill=(230, 230, 230))
            im.save(p)
        if k == 0:
            print("[film] first frame %.1f s" % (time.time() - t_start), flush=True)
    print("[film] %d frames in %.0f s" % (len(times), time.time() - t_start), flush=True)
    return fdir, len(times)


def encode(fdir, out_mp4, fps=24):
    import subprocess
    cmd = ["nice", "-n", "10", "ffmpeg", "-y", "-loglevel", "error", "-framerate", str(fps), "-i", os.path.join(fdir, "f%04d.png"),
           "-c:v", "libx264", "-pix_fmt", "yuv420p", "-crf", "20", "-threads", "2", out_mp4]
    subprocess.run(cmd, check=True)


# ------------------------------------------------------------------------------------- deliverables
def stack(images, out, gap=6, bg=(20, 20, 24)):
    W = max(i.width for i in images)
    H = sum(i.height for i in images) + gap * (len(images) - 1)
    big = Image.new("RGB", (W, H), bg)
    y = 0
    for im in images:
        big.paste(im, (0, y))
        y += im.height + gap
    big.save(out)
    return big


def strip_no_sil(dump, poser, times, cell, view_h, title, samples=8):
    return strip_frames(dump, poser, times, cell=cell, view_h=view_h, title=title, out=None, silhouette=False, samples=samples)


def deliver(arm, scratch, what):
    """All pictures from one Blender session. Dumps are read from the scratch folder."""
    D = lambda v: Dump(os.path.join(scratch, "d_%s.json" % v))
    out = PREV
    main = D("fix_keyed_proto")
    poser = Poser(arm, main.names)
    T = SEQ_TIMES
    if "pictures" in what:
        skeleton_picture(arm, out)
        weights_pictures(arm, out)
        set_visibility()
    studio()
    if "beforeafter" in what:
        d = D("fix_springs")
        rows = []
        for coat, lab in (("before", "BEFORE: the generator's skin weights (skirt on the thighs, no pelvis)"),
                          ("long", "AFTER: leg influence stripped, skirt on pelvis + 4 panel chains (+ vent)")):
            set_visibility(coat=coat)
            rows.append(strip_frames(d, poser, [3.02, 3.1, 3.19, 3.27], cell=(300, 380), view_h=2.3, title=lab, samples=10))
        set_visibility()
        stack(rows, os.path.join(out, "lale_skirt_weights_before_after_run.png"))
    if "hem" in what:
        rows = []
        times = list(np.linspace(T["run1"][0] + 0.7, T["run1"][0] + 1.4, 8))
        for coat, lab in (("long", "coat as generated: hem 0.37 m (knee joint 0.47 m)"), ("knee", "skirt cut at 0.42 m (design: just below the knee)")):
            set_visibility(coat=coat)
            rows.append(strip_frames(main, poser, times, cell=(130, 230), view_h=1.95, title=lab, samples=8))
        set_visibility()
        stack(rows, os.path.join(out, "lale_coat_length_long_vs_knee_run_gamesize.png"))
    if "variants" in what:
        for clip, (t0, t1, n, vh) in (("run", (3.0, 3.6125, 8, 2.5)), ("jump", (3.92, 4.95, 10, 3.1))):
            rows = []
            for v, lab in (("core_springs", "(a) springs only, the core as it is"),
                           ("core_keyed", "(b) keyed tails + braid, the core's springs as lag (core as it is)"),
                           ("fix_springs", "(a') springs only, core + PROTOTYPE 1-line limit fix"),
                           ("fix_keyed", "(b') keyed + springs, core + PROTOTYPE limit fix"),
                           ("fix_keyed_proto", "(c) keyed + springs + limit fix + PROTOTYPE capsule push-out")):
                d = D(v)
                rows.append(strip_frames(d, poser, list(np.linspace(t0, t1, n)), cell=(200, 290), view_h=vh, title=lab, samples=8))
            stack(rows, os.path.join(out, "lale_compare_%s_variants.png" % clip))
    if "clips" in what:
        spec = [("idle", T["idle2"][0] + 0.1, T["idle2"][1] - 0.02, 8, 2.3),
                ("walk", T["walk"][0] + 0.5, T["walk"][0] + 0.5 + 1.0667, 9, 2.3),
                ("run", T["run1"][0] + 0.7, T["run1"][0] + 0.7 + 0.7, 9, 2.4),
                ("jump", T["jump"][0], T["jump"][1] + 0.02, 12, 3.1),
                ("stop", T["stop"][0], T["stop"][1], 7, 2.6)]
        for name, a, b, n, vh in spec:
            strip_frames(main, poser, list(np.linspace(a, b, n)), cell=(220, 320), view_h=vh, title="%s  (core dump, path c; contact sheet + silhouette)" % name,
                         out=os.path.join(out, "lale_strip_%s.png" % name), samples=8)
        a, b = T["strike"]
        ts = list(np.arange(a - 0.02, b + 0.05, 1 / 120.0))[::2]
        strip_frames(main, poser, ts, cell=(150, 300), view_h=3.3, title="strike_overhead at 120 Hz (every 2nd step; 8-step hit-stop at contact)",
                     out=os.path.join(out, "lale_strip_strike_120hz.png"), samples=8)
    if "ghost" in what:
        a, b = T["run1"][0] + 0.7, T["run1"][0] + 0.7 + 0.7
        ghost_frame(main, poser, list(np.linspace(a, b, 9)), os.path.join(out, "lale_ghost_run.png"), "run, one cycle (0.70 s), core dump path c")
        a, b = T["jump"]
        ghost_frame(main, poser, list(np.linspace(a - 0.15, b + 0.1, 11)), os.path.join(out, "lale_ghost_jump.png"), "running jump: apex 0.95 m at 0.39 s, fall x1.8 (ACTION 2.3)")
    if "slowmo" in what:
        land = T["jump"][0] + 0.68
        strip_frames(main, poser, list(np.arange(land - 0.06, land + 0.34, 1 / 72.0)), cell=(150, 300), view_h=2.6,
                     title="landing, 3x slow (72 Hz): feet, hem, braid", out=os.path.join(out, "lale_slowmo_landing.png"), samples=8)
        a, b = T["strike"]
        strip_frames(main, poser, list(np.arange(a - 0.03, b + 0.25, 1 / 72.0)), cell=(150, 300), view_h=3.3,
                     title="strike, 3x slow (72 Hz)", out=os.path.join(out, "lale_slowmo_strike.png"), samples=8)


SEQ_TIMES = {}


def load_seq_times(scratch):
    """Segment start/end times from the sequence script (same order as charmotion.sequence)."""
    p = os.path.join(scratch, "sequence_keyed.txt")
    t = 0.0
    names = ["idle1", "walk", "run1", "jump", "run2", "stop", "strike", "idle2"]
    k = 0
    for line in open(p):
        line = line.split("#")[0].strip()
        if not line:
            continue
        d = float(line.split()[1])
        SEQ_TIMES[names[k]] = (t, t + d)
        t += d
        k += 1
    # the hit-stop holds 8 steps inside the strike
    SEQ_TIMES["strike"] = (SEQ_TIMES["strike"][0], SEQ_TIMES["strike"][1] + 8 / 120.0)


# ------------------------------------------------------------------------------------- main
def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("what")
    ap.add_argument("--dump", default="")
    ap.add_argument("--tag", default="")
    ap.add_argument("--t", type=float, default=0.0)
    ap.add_argument("--t0", type=float, default=0.0)
    ap.add_argument("--t1", type=float, default=-1)
    ap.add_argument("--n", type=int, default=10)
    ap.add_argument("--out", default="")
    ap.add_argument("--title", default="")
    ap.add_argument("--coat", default="long")
    ap.add_argument("--samples", type=int, default=10)
    ap.add_argument("--res", default="960x540")
    ap.add_argument("--name", default="test")
    ap.add_argument("--day", action="store_true")
    ap.add_argument("--ghost", action="store_true")
    ap.add_argument("--cell", default="240x330")
    ap.add_argument("--view-h", type=float, default=2.5)
    args = ap.parse_args(argv)
    os.makedirs(PREV, exist_ok=True)
    if args.tag:
        common.SCRATCH = common.work_dir(args.tag)
    arm = open_build(args.tag)
    set_visibility(coat=args.coat)
    if args.what == "deliver":
        load_seq_times(common.SCRATCH)
        deliver(arm, common.SCRATCH, args.name.split(","))
        return
    if args.what == "weights":
        weights_pictures(arm, PREV)
        return
    if args.what == "skeleton":
        skeleton_picture(arm, PREV)
        return
    dump = Dump(args.dump)
    poser = Poser(arm, dump.names)
    t1 = args.t1 if args.t1 > 0 else float(dump.t[-1])
    if args.what == "still":
        setup_render(tuple(int(x) for x in args.res.split("x")), args.samples)
        studio()
        i = dump.index(args.t)
        poser.apply(dump.J[i])
        cam = camera(ortho=2.6)
        cam.location = (float(dump.pos(i, "pelvis")[0]), -20, 1.15)
        render_to(args.out)
        return
    if args.what == "strip":
        studio()
        times = list(np.linspace(args.t0, t1, args.n))
        cell = tuple(int(x) for x in args.cell.split("x"))
        if args.ghost:
            ghost_frame(dump, poser, times, args.out, args.title, samples=args.samples)
        else:
            strip_frames(dump, poser, times, cell=cell, view_h=args.view_h, title=args.title, out=args.out, samples=args.samples)
        return
    if args.what == "film":
        res = tuple(int(x) for x in args.res.split("x"))
        fdir, n = film(dump, poser, PREV, args.name, res=res, samples=args.samples, t0=args.t0, t1=t1, day=args.day)
        print(fdir, n)
        return


if __name__ == "__main__":
    main(sys.argv[1:])
