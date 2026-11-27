"""assets.png: 3x2 sheet of the best individual assets on a neutral backdrop (1600x1200).
usage: /opt/sunturn/venv/bin/python asset_sheet.py [--samples 48]"""
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import bpy  # noqa: E402
import bmesh  # noqa: E402
import numpy as np  # noqa: E402
from mathutils import Vector  # noqa: E402
from PIL import Image, ImageDraw, ImageFont  # noqa: E402

from clay import buildings as B, characters as CH, core as C, nature as N, props as PR, scene as S  # noqa: E402

OUT = "/home/user/myfirst2dgame/previews/_explore/style_a_clay"
CELL = (533, 600)


def studio():
    w = bpy.data.worlds.new("studio")
    bpy.context.scene.world = w
    bg = w.node_tree.nodes["Background"]
    bg.inputs[0].default_value = tuple(C.hexc("#c9c2cf")) + (1,)
    bg.inputs[1].default_value = 0.7
    sun = bpy.data.lights.new("key", "SUN"); sun.energy = 5.0; sun.angle = math.radians(4); sun.color = (1, 0.9, 0.78)
    so = bpy.data.objects.new("key", sun); C.link(so)
    so.rotation_euler = Vector((0.65, 0.55, -0.55)).to_track_quat("-Z", "Y").to_euler()
    bm = bmesh.new(); bmesh.ops.create_grid(bm, x_segments=1, y_segments=1, size=200)
    me = bpy.data.meshes.new("floor"); bm.to_mesh(me); bm.free()
    f = C.new_mesh_object("floor", me); C.flat(f, "#d8cfc4", 0.0); C.finish(f)


def frame(target, height, dist_scale=1.0):
    cam = bpy.data.objects.get("cam") or bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    if cam.name not in bpy.context.scene.objects:
        C.link(cam)
    cam.data.sensor_fit = "VERTICAL"
    cam.data.angle_y = math.radians(24.7)
    d = height / (2 * math.tan(math.radians(12.35))) * 1.18 * dist_scale
    t = Vector(target)
    cam.location = t + Vector((0.35, -1.0, 0.22)).normalized() * d
    cam.rotation_euler = (t - cam.location).to_track_quat("-Z", "Y").to_euler()
    cam.data.dof.use_dof = False
    bpy.context.scene.camera = cam


def main():
    samples = int(sys.argv[sys.argv.index("--samples") + 1]) if "--samples" in sys.argv else 48
    C.reset_scene()
    studio()
    xs = {}
    N.hero_tree("tree_hero", loc=(0, 0, 0)); xs["Hero tree (6 m)"] = ((0.1, 0, 3.0), 6.6)
    B.cottage("cottage", loc=(40, 0, 0)); B.cottage_dressing(loc=(40, 0, 0)); xs["Stone cottage"] = ((40, -0.6, 2.1), 4.9)
    PR.lantern_post(loc=(80, 0, 0)); PR.crate(loc=(80.9, -0.25, 0), rot=0.2); PR.cat_sleeping(loc=(80.88, -0.27, 0.535), rot=0.4)
    PR.clay_pot("p1", h=0.62, r=0.25, kind=1, loc=(81.6, -0.1, 0), seed=1, colour=("#8e4a2e", "#d98a58"), band="#efd7a8")
    PR.clay_pot("p2", h=0.4, r=0.21, kind=0, loc=(81.95, -0.5, 0), seed=2, colour=("#6b4a52", "#c08a7a"), band="#f2dcae")
    PR.clay_pot("p3", h=0.22, r=0.17, kind=2, loc=(81.35, -0.75, 0), seed=3, colour=("#3e5e6e", "#6fa3ab"), band="#f3e3c0")
    xs["Lantern post, crate, cat, pots"] = ((80.9, -0.3, 1.3), 2.9)
    N.fairy_chimney("fc", loc=(120, 3, 0), height=6.2, seed=61); N.boulder("boulder", loc=(118.2, -1.2, 0), size=1.35)
    xs["Fairy chimney + mossy boulder"] = ((119.5, 1.0, 3.1), 7.0)
    L = CH.build_lale(); CH.pose_lale_walk(L); L.place((160, 0, 0), 30); xs["Lale (1.25 m)"] = ((160, 0, 0.68), 1.45)
    K = CH.build_lokum(); CH.pose_lokum_walk(K); K.parts["shell"].location = (200, 0, 0.1)
    K.parts["shell"].rotation_euler.z = math.radians(-30); xs["Lokum (0.38 m)"] = ((200.03, 0, 0.16), 0.42)
    bpy.context.view_layer.update()
    S.light("candle", "POINT", tuple(K.parts["flame"].matrix_world.translation), 0.4, (1, 0.6, 0.3), radius=0.01)
    sc = bpy.context.scene
    S.setup_render(CELL, samples)
    st = sc.render.image_settings
    st.media_type = "IMAGE"; st.file_format = "PNG"; st.color_depth = "8"
    sc.view_settings.view_transform = "AgX"; sc.view_settings.look = "AgX - Medium High Contrast"
    sheet = Image.new("RGB", (1600, 1200), (205, 198, 210))
    dr = ImageDraw.Draw(sheet)
    try:
        font = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 18)
    except Exception:
        font = ImageFont.load_default()
    for i, (label, (tgt, h)) in enumerate(xs.items()):
        frame(tgt, h)
        p = os.path.join(S.SCRATCH, "cell%d.png" % i)
        sc.render.filepath = p
        bpy.ops.render.render(write_still=True)
        x, y = (i % 3) * 533 + (1 if i % 3 == 2 else 0), (i // 3) * 600
        sheet.paste(Image.open(p).convert("RGB"), (x, y))
        dr.text((x + 14, y + 12), label, fill=(40, 34, 48), font=font)
    sheet.save(os.path.join(OUT, "assets.png"))
    print("[sheet] wrote assets.png")


if __name__ == "__main__":
    main()
