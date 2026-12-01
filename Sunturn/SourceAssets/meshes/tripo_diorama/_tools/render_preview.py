"""Render a labelled contact sheet of one or more GLB files with Blender (bpy, headless).

    python -I render_preview.py --glb a.glb [--glb b.glb ...] --out sheet.png
           [--views front,right,back,left,q_left,q_right,top,cut_l,cut_r] [--res 900]
           [--open 1.0]      the game's open pose: objects named *_L / *_R slide 2.28 m * ease and swing
                             15 deg * ease about their origin, objects named *_in sit 0.15 m deeper
                             (and are hidden while ease <= 0.03, as in the game).  The number Blender puts
                             behind a name that is given twice ("pk_dio_ege_L.001") does not count, and an
                             object that is left unposed is named in the output
           [--overlay]       draw a 1 m grid and the slot contract on the 'front' tile
           [--game]          add a 16:9 tile from the game's play camera (15.8 m in front of the play
                             plane, 2.3 m high, 25 deg vertical field of view; the slot is 4.6 m behind it)
           [--game-x -1.0]   camera X relative to the slot centre for --game
           [--slot-ground 0]  how far the slot's ground is from the walkway the heroine stands on (the
                             camera is 2.3 m above her feet; 0 = level with the slot, as at every first slot;
                             0.6 = the second slot of chapter 1 seen from the lower walkway)
           [--engine auto|eevee|cycles] [--title "..."]

Blender coordinates: +X right, +Y away from the camera, +Z up; the FRONT of a building faces -Y (so
the 'front' view looks along +Y).  All views except --game are orthographic, so they can be measured.
"""
import argparse
import math
import os
import re
import sys

import bpy
from mathutils import Vector

# The slot contract (Blender metres); the same numbers as split_tripo_diorama.CONTRACT.
WALL_BOX = (-2.65, 2.65, 0.0, 5.40)   # the stand-in's wall block seen from the front
HEIGHT_RANGE = (5.35, 5.90)           # roof included
FRAME_TOP = 5.89                      # top of the play camera's frame at the facade (chapters 1-2)
OPEN_SLIDE = 2.28
OPEN_YAW_DEG = 15.0
ROOM_Y_SHIFT = 0.15
PLAY_PLANE_Y = -4.60                  # the play plane is 4.6 m in front of the slot origin
CAM_DISTANCE = 15.8
CAM_HEIGHT = 2.30
CAM_TARGET_HEIGHT = 1.82
CAM_VFOV_DEG = 25.0

VIEWS = {
    # name: (direction the camera looks along, label)
    "front": (Vector((0, 1, 0)), "FRONT (camera at -Y)"),
    "back": (Vector((0, -1, 0)), "BACK (camera at +Y)"),
    "right": (Vector((-1, 0, 0)), "RIGHT side (camera at +X)"),
    "left": (Vector((1, 0, 0)), "LEFT side (camera at -X)"),
    "q_left": (Vector((0.62, 1, -0.28)), "3/4 from front-left"),
    "q_right": (Vector((-0.62, 1, -0.28)), "3/4 from front-right"),
    "top": (Vector((0, 0.001, -1)), "TOP (front is down)"),
    "cut_l": (Vector((-1, 0.35, -0.1)), "cut face of L (seen from +X)"),
    "cut_r": (Vector((1, 0.35, -0.1)), "cut face of R (seen from -X)"),
}


def parse_args():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]
    p = argparse.ArgumentParser()
    p.add_argument("--glb", action="append", required=True)
    p.add_argument("--out", required=True)
    p.add_argument("--views", default="front,right,back,left,q_left,q_right")
    p.add_argument("--res", type=int, default=900)
    p.add_argument("--open", type=float, default=0.0)
    p.add_argument("--overlay", action="store_true")
    p.add_argument("--game", action="store_true")
    p.add_argument("--game-x", type=float, default=-1.0)
    p.add_argument("--slot-ground", type=float, default=0.0)
    p.add_argument("--engine", default="auto")
    p.add_argument("--title", default="")
    return p.parse_args(argv)


def reset_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    world = bpy.data.worlds.new("preview_world")
    scene.world = world
    nt = world.node_tree
    if nt is None:
        try:
            world.use_nodes = True
        except Exception:
            pass
        nt = world.node_tree
    bg = None
    if nt is not None:
        for n in nt.nodes:
            if n.type == "BACKGROUND":
                bg = n
        if bg is None:
            bg = nt.nodes.new("ShaderNodeBackground")
            out = nt.nodes.new("ShaderNodeOutputWorld")
            nt.links.new(bg.outputs[0], out.inputs[0])
        bg.inputs[0].default_value = (0.78, 0.82, 0.90, 1.0)
        bg.inputs[1].default_value = 1.1
    return scene


def import_glbs(paths):
    objs = []
    for path in paths:
        before = set(bpy.data.objects)
        bpy.ops.import_scene.gltf(filepath=path)
        objs.extend(o for o in bpy.data.objects if o not in before and o.type == "MESH")
    return objs


# Blender puts ".001", ".002", ... behind an object name that is already taken (the same GLB given twice, or two
# files with the same node name).  Such an object is posed like the name before the number.
NUMBER_SUFFIX = re.compile(r"\.\d{3,}$")


def pose_role(name):
    """'L', 'R' or 'in' from the ending of an object name (a number Blender added does not count), else None."""
    base = NUMBER_SUFFIX.sub("", name)
    for role in ("L", "R", "in"):
        if base.endswith("_" + role):
            return role
    return None


def apply_open_pose(objs, ease):
    """Pose every object by the ending of its name.  Returns {object name: 'L', 'R', 'in' or None (not posed)}."""
    roles = {}
    for o in objs:
        o.rotation_mode = "XYZ"
        role = roles[o.name] = pose_role(o.name)
        if role == "L":
            o.location.x = -OPEN_SLIDE * ease
            o.rotation_euler.z = math.radians(-OPEN_YAW_DEG * ease)
        elif role == "R":
            o.location.x = OPEN_SLIDE * ease
            o.rotation_euler.z = math.radians(OPEN_YAW_DEG * ease)
        elif role == "in":
            o.location.y = ROOM_Y_SHIFT
            o.hide_render = ease <= 0.03
    bpy.context.view_layer.update()
    return roles


def world_bounds(objs):
    lo = Vector((1e9, 1e9, 1e9))
    hi = Vector((-1e9, -1e9, -1e9))
    for o in objs:
        if o.hide_render:
            continue
        for corner in o.bound_box:
            w = o.matrix_world @ Vector(corner)
            lo = Vector((min(lo.x, w.x), min(lo.y, w.y), min(lo.z, w.z)))
            hi = Vector((max(hi.x, w.x), max(hi.y, w.y), max(hi.z, w.z)))
    return lo, hi


def pick_engine(want):
    ids = [e.identifier for e in bpy.types.RenderSettings.bl_rna.properties["engine"].enum_items]
    eevee = next((i for i in ("BLENDER_EEVEE_NEXT", "BLENDER_EEVEE") if i in ids), None)
    order = []
    if want in ("auto", "eevee") and eevee:
        order.append(eevee)
    if want in ("auto", "cycles") or not order:
        order.append("CYCLES")
    return order


def setup_lights(scene, ease):
    key = bpy.data.objects.new("key", bpy.data.lights.new("key", "SUN"))
    key.data.energy = 3.2
    key.data.angle = math.radians(6)
    key.rotation_euler = (math.radians(52), 0.0, math.radians(-28))
    scene.collection.objects.link(key)
    fill = bpy.data.objects.new("fill", bpy.data.lights.new("fill", "SUN"))
    fill.data.energy = 1.0
    fill.rotation_euler = (math.radians(65), 0.0, math.radians(150))
    scene.collection.objects.link(fill)
    if ease > 0.03:
        # stand-in for the game's warm room light (24 cd, colour 1.00/0.78/0.36, 2.35 m up)
        lamp = bpy.data.objects.new("room", bpy.data.lights.new("room", "POINT"))
        lamp.data.energy = 900.0 * ease
        lamp.data.color = (1.0, 0.78, 0.36)
        lamp.data.shadow_soft_size = 0.4
        lamp.location = (0.0, -0.35, 2.35)
        scene.collection.objects.link(lamp)


def make_camera(scene):
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    scene.collection.objects.link(cam)
    scene.camera = cam
    return cam


def aim(cam, centre, direction, distance):
    d = direction.normalized()
    cam.location = centre - d * distance
    cam.rotation_euler = d.to_track_quat("-Z", "Y").to_euler()


def render(scene, engines, path):
    last = None
    for eng in engines:
        try:
            scene.render.engine = eng
            if eng == "CYCLES":
                scene.cycles.samples = 24
                scene.cycles.use_denoising = True
                try:
                    scene.cycles.device = "CPU"
                except Exception:
                    pass
            scene.render.filepath = path
            bpy.ops.render.render(write_still=True)
            if os.path.exists(path) and os.path.getsize(path) > 2000:
                return eng
        except Exception as exc:  # fall through to the next engine
            last = exc
    raise RuntimeError(f"no render engine worked: {last}")


def label(img, text):
    from PIL import ImageDraw
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, img.width, 16], fill=(20, 20, 20))
    d.text((4, 2), text, fill=(255, 255, 255))


def main():
    a = parse_args()
    from PIL import Image, ImageDraw

    scene = reset_scene()
    objs = import_glbs(a.glb)
    if not objs:
        raise SystemExit("no mesh objects in the given GLB files")
    roles = apply_open_pose(objs, a.open)
    twice = [name for name in roles if NUMBER_SUFFIX.search(name)]
    if twice:
        print("[preview] a name was given twice and Blender added a number; posed by the name before it: " +
              ", ".join(f"{name} as {roles[name] or 'nothing'}" for name in twice))
    unposed = [name for name, role in roles.items() if role is None]
    if a.open > 0 and unposed:
        print(f"[preview] --open {a.open:g}: NOT posed (the name does not end in _L, _R or _in): {unposed}")

    lo, hi = world_bounds(objs)
    centre = (lo + hi) * 0.5
    size = hi - lo
    span = max(size.x, size.y, size.z) * 1.12
    setup_lights(scene, a.open)
    cam = make_camera(scene)
    scene.render.image_settings.file_format = "PNG"
    try:
        scene.view_settings.view_transform = "Standard"
    except Exception:
        pass
    engines = pick_engine(a.engine)

    out_dir = os.path.dirname(os.path.abspath(a.out))
    os.makedirs(out_dir, exist_ok=True)
    stem = os.path.splitext(os.path.basename(a.out))[0]
    tiles = []
    used = None
    names = [v.strip() for v in a.views.split(",") if v.strip()]
    scene.render.resolution_x = a.res
    scene.render.resolution_y = a.res
    for name in names:
        direction, text = VIEWS[name]
        cam.data.type = "ORTHO"
        cam.data.ortho_scale = span
        cam.data.clip_start = 0.01
        cam.data.clip_end = span * 20
        aim(cam, centre, direction, span * 4)
        tile = os.path.join(out_dir, f"_{stem}_{name}.png")
        used = render(scene, engines, tile)
        engines = [used]
        img = Image.open(tile).convert("RGB")
        d = ImageDraw.Draw(img)
        if a.overlay and name in ("front", "back"):
            # orthographic: 'span' metres across the image, centred on centre.x / centre.z
            ppm = a.res / span
            sign = 1.0 if name == "front" else -1.0

            def px(x, z):
                return (a.res / 2 + sign * (x - centre.x) * ppm, a.res / 2 - (z - centre.z) * ppm)

            x0 = math.floor(lo.x) - 1
            x1 = math.ceil(hi.x) + 1
            z0 = math.floor(lo.z) - 1
            z1 = math.ceil(hi.z) + 1
            for gx in range(x0, x1 + 1):
                d.line([px(gx, z0), px(gx, z1)], fill=(255, 255, 255) if gx else (255, 60, 60), width=1 if gx else 2)
            for gz in range(z0, z1 + 1):
                d.line([px(x0, gz), px(x1, gz)], fill=(255, 255, 255) if gz else (60, 255, 60), width=1 if gz else 2)
                d.text((px(x0, gz)[0] + 3, px(x0, gz)[1] - 11), f"{gz} m", fill=(0, 0, 0))
            bx0, bx1, bz0, bz1 = WALL_BOX
            xa, xb = (bx0, bx1) if sign > 0 else (bx1, bx0)
            d.rectangle([px(xa, bz1), px(xb, bz0)], outline=(0, 120, 255), width=2)
            for hz, colour in ((HEIGHT_RANGE[0], (255, 170, 0)), (HEIGHT_RANGE[1], (255, 170, 0)), (FRAME_TOP, (255, 0, 200))):
                d.line([px(x0, hz), px(x1, hz)], fill=colour, width=2)
            d.text((6, a.res - 14), "blue: stand-in wall block  orange: height range  magenta: frame top", fill=(0, 0, 0))
        label(img, text)
        tiles.append(img)
        os.remove(tile)

    wide = []
    if a.game:
        cam.data.type = "PERSP"
        cam.data.sensor_fit = "VERTICAL"
        cam.data.angle_y = math.radians(CAM_VFOV_DEG)
        cam.data.clip_start = 0.1
        cam.data.clip_end = 500.0
        z_off = -a.slot_ground        # the slot's ground is this far below scene zero
        cam.location = Vector((a.game_x, PLAY_PLANE_Y - CAM_DISTANCE, CAM_HEIGHT + z_off))
        target = Vector((a.game_x, PLAY_PLANE_Y, CAM_TARGET_HEIGHT + z_off))
        cam.rotation_euler = (target - cam.location).to_track_quat("-Z", "Y").to_euler()
        gw = 1600
        scene.render.resolution_x = gw
        scene.render.resolution_y = gw * 9 // 16
        tile = os.path.join(out_dir, f"_{stem}_game.png")
        used = render(scene, engines, tile)
        img = Image.open(tile).convert("RGB")
        label(img, f"game play camera (open {a.open:.2f}, camera x {a.game_x:+.1f} m from the slot centre, slot ground {a.slot_ground:+.2f})")
        wide.append(img)
        os.remove(tile)

    cols = 3 if len(tiles) > 4 else (2 if len(tiles) > 1 else 1)
    rows = math.ceil(len(tiles) / cols) if tiles else 0
    sheet_w = max(cols * a.res if tiles else 0, 1600 if wide else 0)
    wide = [im.resize((sheet_w, int(im.height * sheet_w / im.width))) for im in wide]
    head = 22 if a.title else 0
    sheet_h = head + rows * a.res + sum(im.height for im in wide)
    sheet = Image.new("RGB", (sheet_w, sheet_h), (30, 30, 30))
    for i, img in enumerate(tiles):
        sheet.paste(img, ((i % cols) * a.res, (i // cols) * a.res + head))
    y = head + rows * a.res
    for im in wide:
        sheet.paste(im, (0, y))
        y += im.height
    if a.title:
        ImageDraw.Draw(sheet).text((6, 5), a.title, fill=(255, 255, 255))
    sheet.save(a.out)
    polys = sum(len(o.data.polygons) for o in objs)
    print(f"[preview] {a.out} engine={used} objects={[o.name for o in objs]} "
          f"bounds_min=({lo.x:.3f},{lo.y:.3f},{lo.z:.3f}) bounds_max=({hi.x:.3f},{hi.y:.3f},{hi.z:.3f}) "
          f"size=({size.x:.3f},{size.y:.3f},{size.z:.3f}) polys={polys}")


if __name__ == "__main__":
    main()
