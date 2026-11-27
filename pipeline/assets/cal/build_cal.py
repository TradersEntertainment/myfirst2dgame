"""SUNTURN calibration asset set: cal_board, cal_axes, cal_cube.

Run with the project Blender-python:
    /opt/sunturn/venv/bin/python pipeline/assets/cal/build_cal.py            # build + verify + render
    /opt/sunturn/venv/bin/python pipeline/assets/cal/build_cal.py build       # textures + glb + sidecars
    /opt/sunturn/venv/bin/python pipeline/assets/cal/build_cal.py verify      # re-import + checks
    /opt/sunturn/venv/bin/python pipeline/assets/cal/build_cal.py render      # previews + expected scene

Conventions (docs/TECH_SPEC.md §3, §6.1): Blender B = (S.x, S.z, S.y), front toward -Y,
origin on the ground at the footprint centre, 1 unit = 1 m. One mesh object per file named
<assetId>, no vertex colours, materials from the vocabulary (opaque / foliage / emit_<tag>).

Scratch files (textures before embedding, close-up renders) go to $SUNTURN_SCRATCH or
<tempdir>/sunturn-cal. The font is looked up on the system (fc-match) or downloaded into the
scratch dir; it is never written into the repo.
"""
from __future__ import annotations

import json
import math
import os
import struct
import subprocess
import sys
import tempfile
import urllib.request
from pathlib import Path

import bpy
import bmesh
from mathutils import Vector
from PIL import Image, ImageChops, ImageDraw, ImageFont

REPO = Path(__file__).resolve().parents[3]
SET = "cal"
OUT_DIR = REPO / "Sunturn" / "SourceAssets" / "meshes" / SET
PREV_DIR = REPO / "previews" / "assets" / SET
SCRATCH = Path(os.environ.get("SUNTURN_SCRATCH", Path(tempfile.gettempdir()) / "sunturn-cal"))
TEX_DIR = SCRATCH / "tex"

ASSETS = ["cal_board", "cal_axes", "cal_cube"]
TURKISH = "ğ ü ş ı ö ç İ Ğ Ü Ş Ö Ç"

# ----------------------------------------------------------------------------------------------
# font
# ----------------------------------------------------------------------------------------------
FONT_URL = ("https://raw.githubusercontent.com/dejavu-fonts/dejavu-fonts/version_2_37/"
            "ttf/DejaVuSans-Bold.ttf")


def _font_covers(path: str, text: str) -> bool:
    try:
        from fontTools.ttLib import TTFont
        cmap = TTFont(path).getBestCmap()
        return all(ord(c) in cmap for c in text if not c.isspace())
    except Exception:
        return False


def find_font() -> str:
    need = TURKISH + "ÖN·FRONTARKABACKSAĞYUKARIPÜRÜZLÜKİRİNÇ%→"
    cands = []
    if os.environ.get("SUNTURN_FONT"):
        cands.append(os.environ["SUNTURN_FONT"])
    for q in ("DejaVu Sans:bold", "Noto Sans:bold"):
        try:
            p = subprocess.run(["fc-match", "-f", "%{file}", q], capture_output=True,
                               text=True, timeout=10).stdout.strip()
            if p:
                cands.append(p)
        except Exception:
            pass
    cands.append(str(SCRATCH / "font" / "DejaVuSans-Bold.ttf"))
    for c in cands:
        if c and os.path.isfile(c) and _font_covers(c, need):
            return c
    dst = SCRATCH / "font" / "DejaVuSans-Bold.ttf"
    dst.parent.mkdir(parents=True, exist_ok=True)
    urllib.request.urlretrieve(FONT_URL, dst)
    if not _font_covers(str(dst), need):
        raise RuntimeError("no font with Turkish coverage found")
    return str(dst)


_FONT_PATH = None


def font(px: int) -> ImageFont.FreeTypeFont:
    global _FONT_PATH
    if _FONT_PATH is None:
        _FONT_PATH = find_font()
    return ImageFont.truetype(_FONT_PATH, px)


# ----------------------------------------------------------------------------------------------
# texture painting helpers (painted at SS x resolution, then downsampled -> crisp AA edges)
# ----------------------------------------------------------------------------------------------
SS = 2


def hexrgb(h: str):
    h = h.lstrip("#")
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


def text_at(d: ImageDraw.ImageDraw, xy, s, size, fill, anchor="la"):
    d.text((xy[0] * SS, xy[1] * SS), s, font=font(size * SS), fill=fill, anchor=anchor)


def text_w(s, size):
    b = font(size * SS).getbbox(s)
    return (b[2] - b[0]) / SS


def rect(d, x0, y0, x1, y1, fill, outline=None, w=1):
    d.rectangle((x0 * SS, y0 * SS, x1 * SS - 1, y1 * SS - 1), fill=fill,
                outline=outline, width=w * SS if outline else 0)


def arrow(d, x0, y0, x1, y1, width, head, fill):
    """Arrow from (x0,y0) to (x1,y1) in 1x pixel units; head drawn at (x1,y1)."""
    dx, dy = x1 - x0, y1 - y0
    L = math.hypot(dx, dy)
    ux, uy = dx / L, dy / L
    nx, ny = -uy, ux
    bx, by = x1 - ux * head * 1.4, y1 - uy * head * 1.4
    hw = width / 2
    shaft = [(x0 + nx * hw, y0 + ny * hw), (bx + nx * hw, by + ny * hw),
             (bx - nx * hw, by - ny * hw), (x0 - nx * hw, y0 - ny * hw)]
    tip = [(x1, y1), (bx + nx * head, by + ny * head), (bx - nx * head, by - ny * head)]
    d.polygon([(a * SS, b * SS) for a, b in shaft], fill=fill)
    d.polygon([(a * SS, b * SS) for a, b in tip], fill=fill)


def finish(img: Image.Image, size) -> Image.Image:
    return img.resize(size, Image.LANCZOS)


# ---- board layout (1x pixels in a 1024x1024 atlas) ----
BOARD_W, BOARD_H, BOARD_T = 2.0, 1.5, 0.10
FOOT_H = 0.30
PXM = 512.0                       # px per metre on the front region
FRONT = (0, 0, 1024, 768)         # x0,y0,x1,y1 in the atlas (top of image = y 0)
BACK = (0, 768, 341, 1024)        # 341x256 ~ 4:3
EDGE = (400, 800, 500, 900)       # plain edge/feet colour patch
EDGE_UV = (420, 820, 480, 880)    # where edge faces are UV'd (inside EDGE)
BG = hexrgb("#E8E3D8")
INK = hexrgb("#1E1E24")
EDGE_COL = hexrgb("#8C8272")
CHART = ["#FF0000", "#00FF00", "#0000FF", "#808080", "#E0A040", "#283C78"]
ROUGH_PATCH_COL = hexrgb("#2E2E33")
BRASS_COL = hexrgb("#E1B866")
BG_ROUGH, EDGE_ROUGH = 0.8, 0.85
ROUGH_VALUES = (0.1, 0.5, 0.9)
BRASS_ROUGH = 0.3
# emissive square: 20 cm, front-region pixels (512 px/m -> 102.4 px)
EMIT_PX = (560.0, 330.0)          # top-left
EMIT_SIZE_M = 0.20
LEAF_SIZE = 0.30
LEAF_X = 0.70                     # centre x of the leaf card on the top edge


def board_front_px_to_m(px, py):
    """front-region pixel -> (board x from centre, z from board bottom) in metres."""
    return px / PXM - BOARD_W / 2, BOARD_H - py / PXM


def paint_board():
    W = 1024
    base = Image.new("RGB", (W * SS, W * SS), BG)
    mr = Image.new("RGB", (W, W), (0, int(BG_ROUGH * 255 + .5), 0))   # G=rough, B=metal
    mrd = ImageDraw.Draw(mr)
    d = ImageDraw.Draw(base)

    # region frames
    rect(d, EDGE[0], EDGE[1], EDGE[2], EDGE[3], EDGE_COL)
    mrd.rectangle(EDGE, fill=(0, int(EDGE_ROUGH * 255 + .5), 0))
    # border around front
    rect(d, 4, 4, 1020, 764, None, outline=INK, w=3)

    # title + Turkish glyph line
    text_at(d, (512, 14), "ÖN · FRONT", 92, INK, "mt")
    text_at(d, (512, 124), TURKISH, 40, INK, "mt")

    # colour chart
    text_at(d, (24, 186), "RENK / COLOUR  (sRGB)", 18, INK)
    for i, hx in enumerate(CHART):
        cx = 24 + (i % 3) * 160
        cy = 212 + (i // 3) * 118
        rect(d, cx, cy, cx + 140, cy + 76, hexrgb(hx))
        text_at(d, (cx + 70, cy + 82), hx, 20, INK, "mt")
    # grey ramp
    text_at(d, (24, 448), "GRİ / GREY  0 → 100 %", 18, INK)
    for i in range(10):
        v = round(255 * i / 9)
        x = 24 + i * 48
        rect(d, x, 474, x + 46, 532, (v, v, v))
        text_at(d, (x + 23, 537), f"{round(100 * i / 9)}", 15, INK, "mt")
    text_at(d, (24, 600), "SUNTURN · KALİBRASYON / CALIBRATION", 18, INK)
    text_at(d, (24, 624), "cal_board  2.0 × 1.5 m", 16, INK)

    # roughness + brass
    text_at(d, (540, 186), "PÜRÜZ / ROUGHNESS", 18, INK)
    for i, r in enumerate(ROUGH_VALUES):
        x = 540 + i * 100
        rect(d, x, 212, x + 80, 282, ROUGH_PATCH_COL)
        mrd.rectangle((x, 212, x + 79, 281), fill=(0, int(r * 255 + .5), 0))
        text_at(d, (x + 40, 288), f"{r:.1f}", 18, INK, "mt")
    x = 880
    rect(d, x, 212, x + 80, 282, BRASS_COL)
    mrd.rectangle((x, 212, x + 79, 281), fill=(0, int(BRASS_ROUGH * 255 + .5), 255))
    text_at(d, (x + 40, 288), "PİRİNÇ", 15, INK, "mt")
    text_at(d, (x + 40, 306), "BRASS M1", 13, INK, "mt")

    # emissive backing + label (quad sits 4 mm in front of this area)
    es = EMIT_SIZE_M * PXM
    ex, ey = EMIT_PX
    rect(d, ex - 4, ey - 4, ex + es + 4, ey + es + 4, INK)
    text_at(d, (ex + es + 16, ey + es / 2), "EMIT 10", 34, INK, "lm")
    text_at(d, (ex + es + 16, ey + es / 2 + 30), "← 20 cm", 15, INK, "lm")

    # axis arrows (front is seen from -Y: image right = +X, image up = +Z(B) = +Y(scene))
    ox, oy = 760, 650
    arrow(d, ox, oy, 1005, oy, 10, 14, hexrgb("#C81E1E"))
    t = "+X  SAĞ / RIGHT"
    text_at(d, (ox + 24, oy - 32), t, 20, hexrgb("#C81E1E"))
    arrow(d, ox, oy, ox, 450, 10, 14, hexrgb("#1E8C32"))
    text_at(d, (ox + 18, 452), "+Y  YUKARI / UP", 20, hexrgb("#1E8C32"))
    rect(d, ox - 7, oy - 7, ox + 7, oy + 7, INK)

    # ruler along bottom edge: 0 at board centre, ticks every 10 cm, labels every 50 cm
    for k in range(-10, 11):
        x = 512 + k * 0.1 * PXM
        x = min(max(x, 1.5), 1022.5)
        L = 34 if k % 5 == 0 else 16
        w = 3 if k % 5 == 0 else 2
        d.line(((x * SS, 768 * SS), (x * SS, (768 - L) * SS)), fill=INK, width=w * SS)
        if k % 5 == 0:
            lab = {-10: "-1.0 m", -5: "-0.5", 0: "0", 5: "+0.5", 10: "+1.0 m"}[k]
            anc = "lb" if k == -10 else ("rb" if k == 10 else "mb")
            xx = 8 if k == -10 else (1016 if k == 10 else x)
            text_at(d, (xx, 768 - 38), lab, 18, INK, anc)
    d.line(((0, 766 * SS), (1024 * SS, 766 * SS)), fill=INK, width=2 * SS)
    text_at(d, (512 + 0.25 * PXM, 768 - 22), "10 cm", 12, INK, "mb")

    # back region (seen from +Y: image right = -X)
    bx0, by0, bx1, by1 = BACK
    rect(d, bx0, by0, bx1, by1, hexrgb("#D8D2C4"))
    rect(d, bx0 + 3, by0 + 3, bx1 - 3, by1 - 3, None, outline=INK, w=2)
    s = "ARKA · BACK"
    size = 60
    while text_w(s, size) > (bx1 - bx0) - 24:
        size -= 1
    text_at(d, ((bx0 + bx1) / 2, by0 + 100), s, size, INK, "mm")
    text_at(d, ((bx0 + bx1) / 2, by0 + 160), "arkadan bakış / seen from behind", 13, INK, "mm")
    arrow(d, bx1 - 40, by0 + 215, bx0 + 40, by0 + 215, 6, 9, hexrgb("#C81E1E"))
    text_at(d, ((bx0 + bx1) / 2, by0 + 196), "+X", 14, hexrgb("#C81E1E"), "mb")

    base = finish(base, (W, W))
    return base, mr


def paint_leaf(N=256):
    img = Image.new("RGBA", (N * SS, N * SS), (70, 120, 40, 0))   # green matte in clear areas
    d = ImageDraw.Draw(img)
    cx = N * SS / 2
    pts_l, pts_r = [], []
    top, bot = 14 * SS, (N - 46) * SS
    for i in range(41):
        t = i / 40
        y = bot + (top - bot) * t
        w = math.sin(math.pi * t) ** 0.8 * (N * 0.36) * SS * (1 - 0.25 * t)
        pts_l.append((cx - w, y))
        pts_r.append((cx + w, y))
    poly = pts_l + pts_r[::-1]
    mask = Image.new("L", img.size, 0)
    ImageDraw.Draw(mask).polygon(poly, fill=255)
    d.polygon(poly, fill=(78, 146, 52, 255))
    # lighter half + veins + stem
    d.polygon(pts_l + [(cx, top), (cx, bot)], fill=(98, 168, 62, 255))
    d.line(((cx, bot + 40 * SS), (cx, top + 10 * SS)), fill=(46, 92, 30, 255), width=5 * SS)
    for i in range(1, 7):
        t = i / 7.5
        y = bot + (top - bot) * t
        dx = math.sin(math.pi * t) ** 0.8 * (N * 0.30) * SS * (1 - 0.25 * t)
        for sgn in (-1, 1):
            d.line(((cx, y), (cx + sgn * dx, y - 26 * SS)), fill=(52, 102, 34, 255), width=2 * SS)
    # stem may stick out below the blade; everything else is clipped to the blade outline
    stem = Image.new("L", img.size, 0)
    ImageDraw.Draw(stem).line(((cx, bot - 4 * SS), (cx, bot + 40 * SS)), fill=255, width=5 * SS)
    alpha = ImageChops.lighter(mask, stem)
    img.putalpha(alpha)
    return finish(img, (N, N))


def paint_axes(N=64):
    img = Image.new("RGB", (N, N))
    d = ImageDraw.Draw(img)
    h = N // 2
    d.rectangle((0, 0, h - 1, h - 1), fill=(220, 40, 40))      # TL red   (X)
    d.rectangle((h, 0, N - 1, h - 1), fill=(40, 190, 60))      # TR green (scene Y / up)
    d.rectangle((0, h, h - 1, N - 1), fill=(40, 90, 230))      # BL blue  (scene Z / depth)
    d.rectangle((h, h, N - 1, N - 1), fill=(140, 140, 140))    # BR grey  (cube)
    return img


AXES_QUAD = {"x": (4, 4, 28, 28), "y": (36, 4, 60, 28), "z": (4, 36, 28, 60), "c": (36, 36, 60, 60)}


def paint_cube(N=512):
    img = Image.new("RGB", (N * SS, N * SS), (0, 0, 0))
    d = ImageDraw.Draw(img)
    cell = N / 5.0                               # 0.5 m face -> 10 cm cells
    a, b = hexrgb("#D9D2C3"), hexrgb("#9A9284")
    for i in range(5):
        for j in range(5):
            rect(d, i * cell, j * cell, (i + 1) * cell, (j + 1) * cell, a if (i + j) % 2 == 0 else b)
    # central label panel
    rect(d, 70, 150, 442, 330, hexrgb("#F2EEE4"), outline=INK, w=3)
    text_at(d, (256, 200), "cal_cube", 54, INK, "mm")
    text_at(d, (256, 268), "0.5 m · 10 cm □", 34, INK, "mm")
    text_at(d, (256, 308), "↑ YUKARI / UP", 22, INK, "mm")
    # scale bar: the whole face width = 50 cm, alternating 10 cm black/white segments
    for k in range(5):
        rect(d, k * cell, 440, (k + 1) * cell, 470, INK if k % 2 == 0 else hexrgb("#F2EEE4"))
    rect(d, 0, 440, N, 470, None, outline=INK, w=2)
    text_at(d, (256, 484), "← 50 cm = ½ · 1 m →", 26, INK, "mt")
    return finish(img, (N, N))


def write_textures():
    TEX_DIR.mkdir(parents=True, exist_ok=True)
    base, mr = paint_board()
    base.save(TEX_DIR / "cal_board_basecolor.jpg", quality=95, subsampling=0)
    mr.save(TEX_DIR / "cal_board_mr.png", optimize=True)
    paint_leaf().save(TEX_DIR / "cal_board_leaf.png", optimize=True)
    paint_axes().save(TEX_DIR / "cal_axes_basecolor.jpg", quality=95, subsampling=0)
    paint_cube().save(TEX_DIR / "cal_cube_basecolor.jpg", quality=95, subsampling=0)


# ----------------------------------------------------------------------------------------------
# geometry
# ----------------------------------------------------------------------------------------------
def reset_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def px_rect_to_uv(r, W=1024, H=1024):
    """atlas pixel rect (x0,y0,x1,y1; y down) -> uv rect (u0,v0,u1,v1; v up)."""
    x0, y0, x1, y1 = r
    return (x0 / W, 1 - y1 / H, x1 / W, 1 - y0 / H)


def face_basis(n: Vector):
    """(right, up) as seen by a viewer outside the face looking along -n."""
    Z = Vector((0, 0, 1))
    if abs(n.z) > 0.9:
        r = Vector((1, 0, 0))
    else:
        r = Z.cross(n).normalized()
    return r, n.cross(r).normalized()


def add_box(bm, uvl, lo, hi, mat, uv_for_face):
    """Axis-aligned box. uv_for_face(normal) -> uv rect (u0,v0,u1,v1); the face's (right,up)
    extent is mapped onto it, so text is never mirrored from outside."""
    lo, hi = Vector(lo), Vector(hi)
    c = [Vector((x, y, z)) for x in (lo.x, hi.x) for y in (lo.y, hi.y) for z in (lo.z, hi.z)]
    vs = [bm.verts.new(p) for p in c]
    idx = lambda x, y, z: x * 4 + y * 2 + z
    quads = {
        (0, -1, 0): [idx(0, 0, 0), idx(1, 0, 0), idx(1, 0, 1), idx(0, 0, 1)],
        (0, 1, 0): [idx(1, 1, 0), idx(0, 1, 0), idx(0, 1, 1), idx(1, 1, 1)],
        (-1, 0, 0): [idx(0, 1, 0), idx(0, 0, 0), idx(0, 0, 1), idx(0, 1, 1)],
        (1, 0, 0): [idx(1, 0, 0), idx(1, 1, 0), idx(1, 1, 1), idx(1, 0, 1)],
        (0, 0, 1): [idx(0, 0, 1), idx(1, 0, 1), idx(1, 1, 1), idx(0, 1, 1)],
        (0, 0, -1): [idx(0, 1, 0), idx(1, 1, 0), idx(1, 0, 0), idx(0, 0, 0)],
    }
    faces = []
    for n, q in quads.items():
        f = bm.faces.new([vs[i] for i in q])
        f.material_index = mat
        project_uv(f, uvl, Vector(n), uv_for_face(Vector(n)))
        faces.append(f)
    return faces


def project_uv(f, uvl, n, uvr):
    r, u = face_basis(n)
    pr = [l.vert.co.dot(r) for l in f.loops]
    pu = [l.vert.co.dot(u) for l in f.loops]
    r0, r1, u0, u1 = min(pr), max(pr), min(pu), max(pu)
    for l, a, b in zip(f.loops, pr, pu):
        s = (a - r0) / (r1 - r0) if r1 > r0 else 0.5
        t = (b - u0) / (u1 - u0) if u1 > u0 else 0.5
        l[uvl].uv = (uvr[0] + s * (uvr[2] - uvr[0]), uvr[1] + t * (uvr[3] - uvr[1]))


def add_quad(bm, uvl, corners, mat, uvr, n):
    f = bm.faces.new([bm.verts.new(c) for c in corners])
    f.material_index = mat
    f.normal_update()
    project_uv(f, uvl, Vector(n), uvr)
    return f


def make_object(name, bm, mats):
    me = bpy.data.meshes.new(name)
    bm.normal_update()
    bm.to_mesh(me)
    bm.free()
    for m in mats:
        me.materials.append(m)
    # flat-shaded hard surface
    for p in me.polygons:
        p.use_smooth = False
    ob = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(ob)
    assert len(me.color_attributes) == 0
    return ob


# ---- materials ----
def _img(path, non_color=False):
    im = bpy.data.images.load(str(path), check_existing=True)
    if non_color:
        im.colorspace_settings.name = "Non-Color"
    return im


def mat_opaque(base_path, mr_path=None, rough=0.8, metal=0.0):
    m = bpy.data.materials.new("opaque")
    nt = m.node_tree
    p = nt.nodes["Principled BSDF"]
    t = nt.nodes.new("ShaderNodeTexImage")
    t.image = _img(base_path)
    t.interpolation = "Linear"
    nt.links.new(t.outputs["Color"], p.inputs["Base Color"])
    if mr_path:
        t2 = nt.nodes.new("ShaderNodeTexImage")
        t2.image = _img(mr_path, non_color=True)
        sep = nt.nodes.new("ShaderNodeSeparateColor")
        nt.links.new(t2.outputs["Color"], sep.inputs["Color"])
        nt.links.new(sep.outputs["Green"], p.inputs["Roughness"])
        nt.links.new(sep.outputs["Blue"], p.inputs["Metallic"])
    else:
        p.inputs["Roughness"].default_value = rough
        p.inputs["Metallic"].default_value = metal
    m.use_backface_culling = True
    return m


def mat_emit(tag="emit_test", col=(1.0, 0.86, 0.68), strength=10.0):
    m = bpy.data.materials.new(tag)
    p = m.node_tree.nodes["Principled BSDF"]
    p.inputs["Base Color"].default_value = (*col, 1)
    p.inputs["Roughness"].default_value = 0.6
    p.inputs["Emission Color"].default_value = (*col, 1)
    p.inputs["Emission Strength"].default_value = strength
    m.use_backface_culling = True
    return m


def mat_foliage(path, cutoff=0.5):
    m = bpy.data.materials.new("foliage")
    nt = m.node_tree
    p = nt.nodes["Principled BSDF"]
    t = nt.nodes.new("ShaderNodeTexImage")
    t.image = _img(path)
    nt.links.new(t.outputs["Color"], p.inputs["Base Color"])
    # alpha clip in the form the glTF exporter recognises: 1 - (alpha < cutoff)  -> MASK
    lt = nt.nodes.new("ShaderNodeMath")
    lt.operation = "LESS_THAN"
    lt.inputs[1].default_value = cutoff
    sub = nt.nodes.new("ShaderNodeMath")
    sub.operation = "SUBTRACT"
    sub.inputs[0].default_value = 1.0
    nt.links.new(t.outputs["Alpha"], lt.inputs[0])
    nt.links.new(lt.outputs[0], sub.inputs[1])
    nt.links.new(sub.outputs[0], p.inputs["Alpha"])
    p.inputs["Roughness"].default_value = 0.7
    m.use_backface_culling = False            # -> doubleSided
    return m


# ---- assets ----
def build_board():
    mats = [mat_opaque(TEX_DIR / "cal_board_basecolor.jpg", TEX_DIR / "cal_board_mr.png"),
            mat_emit(), mat_foliage(TEX_DIR / "cal_board_leaf.png")]
    bm = bmesh.new()
    uvl = bm.loops.layers.uv.new("UVMap")
    front_uv, back_uv, edge_uv = (px_rect_to_uv(FRONT), px_rect_to_uv(BACK), px_rect_to_uv(EDGE_UV))

    def board_uv(n):
        if n.y < -0.5:
            return front_uv
        if n.y > 0.5:
            return back_uv
        return edge_uv

    z0, z1 = FOOT_H, FOOT_H + BOARD_H
    add_box(bm, uvl, (-1, -BOARD_T / 2, z0), (1, BOARD_T / 2, z1), 0, board_uv)
    for fx in (-0.7, 0.7):
        add_box(bm, uvl, (fx - 0.06, -0.20, 0.0), (fx + 0.06, 0.20, z0), 0, lambda n: edge_uv)
    # emissive square 4 mm proud of the front face, over the painted backing
    ex, ez_top = board_front_px_to_m(*EMIT_PX)
    s = EMIT_SIZE_M
    y = -BOARD_T / 2 - 0.004
    zt = z0 + ez_top
    add_quad(bm, uvl, [(ex, y, zt - s), (ex + s, y, zt - s), (ex + s, y, zt), (ex, y, zt)],
             1, (0, 0, 1, 1), (0, -1, 0))
    # leaf card standing on the top edge (slightly sunk into the board so there is no gap)
    h = LEAF_SIZE
    lx0, lx1 = LEAF_X - h / 2, LEAF_X + h / 2
    lz0 = z1 - 0.01
    add_quad(bm, uvl, [(lx0, 0, lz0), (lx1, 0, lz0), (lx1, 0, lz0 + h), (lx0, 0, lz0 + h)],
             2, (0, 0, 1, 1), (0, -1, 0))
    return make_object("cal_board", bm, mats)


def build_axes():
    mats = [mat_opaque(TEX_DIR / "cal_axes_basecolor.jpg", rough=0.6)]
    bm = bmesh.new()
    uvl = bm.loops.layers.uv.new("UVMap")
    q = {k: px_rect_to_uv(v, 64, 64) for k, v in AXES_QUAD.items()}
    add_box(bm, uvl, (-0.05, -0.05, 0.0), (0.05, 0.05, 0.10), 0, lambda n: q["c"])
    from mathutils import Matrix
    centre = Vector((0, 0, 0.05))
    L, tip, r_shaft, r_tip = 1.0, 0.12, 0.015, 0.04
    # direction in B, key
    for d, key in ((Vector((1, 0, 0)), "x"), (Vector((0, 0, 1)), "y"), (Vector((0, 1, 0)), "z")):
        rot = Vector((0, 0, 1)).rotation_difference(d).to_matrix().to_4x4()
        before = set(bm.faces)
        mid = centre + d * (0.05 + (L - 0.05 - tip) / 2)
        bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=16,
                              radius1=r_shaft, radius2=r_shaft, depth=L - 0.05 - tip,
                              matrix=Matrix.Translation(mid) @ rot)
        tmid = centre + d * (L - tip / 2)
        bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=16,
                              radius1=r_tip, radius2=0.0, depth=tip,
                              matrix=Matrix.Translation(tmid) @ rot)
        u0, v0, u1, v1 = q[key]
        for f in set(bm.faces) - before:
            f.material_index = 0
            for l in f.loops:
                l[uvl].uv = ((u0 + u1) / 2, (v0 + v1) / 2)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-6)
    return make_object("cal_axes", bm, mats)


def build_cube():
    mats = [mat_opaque(TEX_DIR / "cal_cube_basecolor.jpg", rough=0.75)]
    bm = bmesh.new()
    uvl = bm.loops.layers.uv.new("UVMap")
    add_box(bm, uvl, (-0.25, -0.25, 0.0), (0.25, 0.25, 0.5), 0, lambda n: (0, 0, 1, 1))
    return make_object("cal_cube", bm, mats)


BUILDERS = {"cal_board": build_board, "cal_axes": build_axes, "cal_cube": build_cube}

# exact exporter arguments that are known to work with Blender 5.3 (see report)
EXPORT_KW = dict(
    export_format="GLB",
    use_selection=True,
    export_yup=True,
    export_apply=True,
    export_texcoords=True,
    export_normals=True,
    export_tangents=False,
    export_materials="EXPORT",
    export_image_format="AUTO",          # keeps JPEG as JPEG, PNG (alpha) as PNG
    export_vertex_color="NONE",
    export_all_vertex_colors=False,
    export_active_vertex_color_when_no_material=False,
    export_attributes=False,
    export_draco_mesh_compression_enable=False,
    export_cameras=False,
    export_lights=False,
    export_animations=False,
    export_skins=False,
    export_morph=False,
    export_extras=False,
    export_unused_images=False,
    export_unused_textures=False,
)


# ----------------------------------------------------------------------------------------------
# glb reading (no Blender) for sidecars and verification
# ----------------------------------------------------------------------------------------------
def read_glb(path):
    data = Path(path).read_bytes()
    magic, ver, length = struct.unpack_from("<III", data, 0)
    assert magic == 0x46546C67 and ver == 2
    off, js, binc = 12, None, b""
    while off < length:
        clen, ctype = struct.unpack_from("<II", data, off)
        chunk = data[off + 8: off + 8 + clen]
        if ctype == 0x4E4F534A:
            js = json.loads(chunk.decode("utf-8"))
        elif ctype == 0x004E4942:
            binc = chunk
        off += 8 + clen
    return js, binc


def glb_image(js, binc, idx):
    import io
    im = js["images"][idx]
    bv = js["bufferViews"][im["bufferView"]]
    raw = binc[bv.get("byteOffset", 0): bv.get("byteOffset", 0) + bv["byteLength"]]
    return Image.open(io.BytesIO(raw)), im.get("mimeType")


def glb_triangles(js):
    n = 0
    for mesh in js["meshes"]:
        for p in mesh["primitives"]:
            assert p.get("mode", 4) == 4
            if "indices" in p:
                n += js["accessors"][p["indices"]]["count"] // 3
            else:
                n += js["accessors"][p["attributes"]["POSITION"]]["count"] // 3
    return n


def glb_bounds_B(js):
    """Positions in glTF are Y-up (gltf = (B.x, B.z, -B.y)). Return bounds in B."""
    lo = [1e9] * 3
    hi = [-1e9] * 3
    for mesh in js["meshes"]:
        for p in mesh["primitives"]:
            a = js["accessors"][p["attributes"]["POSITION"]]
            gmin, gmax = a["min"], a["max"]
            bmin = (gmin[0], -gmax[2], gmin[1])
            bmax = (gmax[0], -gmin[2], gmax[1])
            for i in range(3):
                lo[i] = min(lo[i], bmin[i])
                hi[i] = max(hi[i], bmax[i])
    return lo, hi


def B_to_S(v):
    return [v[0], v[2], v[1]]


SIDECAR_EXTRA = {
    "cal_board": dict(tags=["calibration", "sign", "text", "colour_chart", "emissive", "alpha_mask"],
                      default_layer="play",
                      notes="Front faces -Y(B) / -Z(S). Front texture: ÖN·FRONT, Turkish glyphs, "
                            "+X/+Y arrows, ruler (0 at board centre, ticks 10 cm), colour chart, "
                            "grey ramp, roughness 0.1/0.5/0.9 + brass. Back: ARKA·BACK. "
                            "emit_test square 20 cm, strength 10. foliage leaf 30 cm on top edge "
                            "at x=+0.70 m.",
                      sockets={"emit": {"pos": [0.0, 0.0, 0.0]}}),
    "cal_axes": dict(tags=["calibration", "gizmo"], default_layer="play",
                     notes="Grey 10 cm cube at origin (sits on the ground). Arrows 1 m from the "
                           "cube centre (S y=0.05): red +X(S), green +Y(S, up), blue +Z(S, depth, "
                           "away from camera) = +Y(B)."),
    "cal_cube": dict(tags=["calibration", "depth"], default_layer="play",
                     notes="0.5 m cube, checker of 10 cm cells, 50 cm scale bar; same texture on "
                           "every face, upright and un-mirrored from outside. Scene instances it "
                           "at depths z = -3, 0, 4, 12, 40."),
}


def write_sidecar(asset_id, glb_path):
    js, binc = read_glb(glb_path)
    lo, hi = glb_bounds_B(js)
    slo, shi = B_to_S(lo), B_to_S(hi)
    mats = [m["name"] for m in js.get("materials", [])]
    tex = []
    for i, im in enumerate(js.get("images", [])):
        pim, mime = glb_image(js, binc, i)
        tex.append({"name": im.get("name"), "mime": mime, "size": list(pim.size)})
    extra = dict(SIDECAR_EXTRA[asset_id])
    if asset_id == "cal_board":
        ex, ez_top = board_front_px_to_m(*EMIT_PX)
        s = EMIT_SIZE_M
        # emit socket at the centre of the emissive square, in S
        extra["sockets"] = {"emit": {"pos": [round(ex + s / 2, 4), round(FOOT_H + ez_top - s / 2, 4),
                                             round(-BOARD_T / 2 - 0.004, 4)],
                                     "material": "emit_test"}}
    side = {
        "assetId": asset_id,
        "set": SET,
        "category": "calibration",
        "file": f"{asset_id}.glb",
        "bounds": {"min": [round(v, 4) for v in slo], "max": [round(v, 4) for v in shi],
                   "space": "S", "units": "m"},
        "size": [round(shi[i] - slo[i], 4) for i in range(3)],
        "triangles": glb_triangles(js),
        "materials": mats,
        "textures": tex,
        "sway": "none",
        "preview": f"previews/assets/{SET}/{asset_id}.jpg",
        "generator": "pipeline/assets/cal/build_cal.py",
        "fileBytes": Path(glb_path).stat().st_size,
    }
    side.update(extra)
    Path(glb_path).with_suffix("").with_suffix(".asset.json").write_text(
        json.dumps(side, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    return side


def build():
    write_textures()
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    for aid in ASSETS:
        reset_scene()
        ob = BUILDERS[aid]()
        bpy.ops.object.select_all(action="DESELECT")
        ob.select_set(True)
        bpy.context.view_layer.objects.active = ob
        out = OUT_DIR / f"{aid}.glb"
        res = bpy.ops.export_scene.gltf(filepath=str(out), **EXPORT_KW)
        assert res == {"FINISHED"}, res
        side = write_sidecar(aid, out)
        print(f"[build] {aid}: {side['triangles']} tris, {out.stat().st_size} B, mats={side['materials']}")


# ----------------------------------------------------------------------------------------------
# verification
# ----------------------------------------------------------------------------------------------
class Checker:
    def __init__(self):
        self.lines, self.fail = [], 0

    def ok(self, cond, msg):
        self.lines.append(("PASS " if cond else "FAIL ") + msg)
        if not cond:
            self.fail += 1


EXPECT = {
    "cal_board": dict(mats={"opaque", "emit_test", "foliage"},
                      tex={"opaque": (1024, 1024), "foliage": (256, 256)},
                      bmin=(-1.0, -0.2, 0.0), bmax=(1.0, 0.2, FOOT_H + BOARD_H - 0.01 + LEAF_SIZE)),
    "cal_axes": dict(mats={"opaque"}, tex={"opaque": (64, 64)},
                     bmin=(-0.05, -0.05, 0.0), bmax=(1.0, 1.0, 1.05)),
    "cal_cube": dict(mats={"opaque"}, tex={"opaque": (512, 512)},
                     bmin=(-0.25, -0.25, 0.0), bmax=(0.25, 0.25, 0.5)),
}


def _close(a, b, tol=2e-3):
    return all(abs(x - y) <= tol for x, y in zip(a, b))


def uv_jacobian(me, uvl, p):
    """d(u)/d(x) and d(v)/d(z) over a polygon lying in an XZ plane (first three corners)."""
    li = list(p.loop_indices)[:3]
    P = [me.vertices[me.loops[i].vertex_index].co for i in li]
    U = [uvl[i].uv for i in li]
    a = (P[1].x - P[0].x, P[1].z - P[0].z)
    b = (P[2].x - P[0].x, P[2].z - P[0].z)
    det = a[0] * b[1] - a[1] * b[0]
    du = (U[1].x - U[0].x, U[2].x - U[0].x)
    dv = (U[1].y - U[0].y, U[2].y - U[0].y)
    # solve [a b]^T g = d  for gradient g = (d/dx, d/dz)
    dudx = (du[0] * b[1] - du[1] * a[1]) / det
    dvdz = (a[0] * dv[1] - b[0] * dv[0]) / det
    return dudx, dvdz


def verify_one(aid, C: Checker):
    path = OUT_DIR / f"{aid}.glb"
    E = EXPECT[aid]
    js, binc = read_glb(path)
    # --- file level (raw glTF JSON) ---
    C.ok(len(js.get("meshes", [])) == 1, f"{aid}: glTF has exactly 1 mesh")
    C.ok(len(js.get("nodes", [])) == 1 and "children" not in js["nodes"][0],
         f"{aid}: glTF has exactly 1 node, no hierarchy")
    n0 = js["nodes"][0]
    C.ok(not any(k in n0 for k in ("translation", "rotation", "scale", "matrix")),
         f"{aid}: node has identity transform (transforms applied)")
    C.ok(js["meshes"][0].get("name") == aid and n0.get("name") == aid, f"{aid}: mesh+node named '{aid}'")
    for k in ("cameras", "animations", "skins"):
        C.ok(k not in js, f"{aid}: no {k}")
    C.ok("KHR_lights_punctual" not in js.get("extensionsUsed", []), f"{aid}: no lights")
    C.ok("KHR_draco_mesh_compression" not in js.get("extensionsUsed", []), f"{aid}: no Draco")
    attrs = set()
    for p in js["meshes"][0]["primitives"]:
        attrs |= set(p["attributes"].keys())
    C.ok(not any(a.startswith("COLOR_") for a in attrs), f"{aid}: no COLOR_n attribute ({sorted(attrs)})")
    C.ok("NORMAL" in attrs and "TEXCOORD_0" in attrs, f"{aid}: NORMAL and TEXCOORD_0 present")
    mats = {m["name"]: m for m in js["materials"]}
    C.ok(set(mats) == E["mats"], f"{aid}: material names {sorted(mats)}")
    tex_ok = True
    for mname, size in E["tex"].items():
        ti = mats[mname]["pbrMetallicRoughness"]["baseColorTexture"]["index"]
        im, mime = glb_image(js, binc, js["textures"][ti]["source"])
        tex_ok &= tuple(im.size) == size
        C.ok(tuple(im.size) == size, f"{aid}: {mname} baseColor {im.size} {mime}")
    if aid == "cal_board":
        o = mats["opaque"]
        mrt = o["pbrMetallicRoughness"].get("metallicRoughnessTexture")
        C.ok(mrt is not None, f"{aid}: opaque has metallicRoughnessTexture")
        if mrt:
            im, mime = glb_image(js, binc, js["textures"][mrt["index"]]["source"])
            C.ok(im.size == (1024, 1024), f"{aid}: MR texture {im.size} {mime}")
            px = im.convert("RGB")
            # sample roughness/brass patches (G=rough, B=metal)
            g = [px.getpixel((540 + i * 100 + 40, 247))[1] / 255 for i in range(3)]
            b = px.getpixel((920, 247))
            C.ok(_close(g, ROUGH_VALUES, 0.02) and abs(b[2] / 255 - 1) < .02 and abs(b[1] / 255 - BRASS_ROUGH) < .02,
                 f"{aid}: MR samples rough={['%.2f' % v for v in g]} brass(G,B)=({b[1]/255:.2f},{b[2]/255:.2f})")
        e = mats["emit_test"]
        es = e.get("extensions", {}).get("KHR_materials_emissive_strength", {}).get("emissiveStrength")
        C.ok(es is not None and abs(es - 10) < 1e-4, f"{aid}: emit_test emissiveStrength={es} factor={e.get('emissiveFactor')}")
        f = mats["foliage"]
        C.ok(f.get("alphaMode") == "MASK" and abs(f.get("alphaCutoff", 0.5) - 0.5) < 1e-6 and f.get("doubleSided") is True,
             f"{aid}: foliage alphaMode={f.get('alphaMode')} cutoff={f.get('alphaCutoff', '(default 0.5)')} doubleSided={f.get('doubleSided')}")
        C.ok(not o.get("doubleSided") and o.get("alphaMode", "OPAQUE") == "OPAQUE",
             f"{aid}: opaque is single-sided OPAQUE")
        # colour chart fidelity in the embedded JPEG
        ti = o["pbrMetallicRoughness"]["baseColorTexture"]["index"]
        im, _ = glb_image(js, binc, js["textures"][ti]["source"])
        im = im.convert("RGB")
        worst = 0
        for i, hx in enumerate(CHART):
            cx = 24 + (i % 3) * 160 + 70
            cy = 212 + (i // 3) * 118 + 38
            got = im.getpixel((cx, cy))
            worst = max(worst, max(abs(a - b) for a, b in zip(got, hexrgb(hx))))
        C.ok(worst <= 3, f"{aid}: colour chart patch centres within {worst}/255 of the hex codes")

    # --- Blender re-import ---
    reset_scene()
    bpy.ops.import_scene.gltf(filepath=str(path))
    obs = list(bpy.context.scene.objects)
    meshes = [o for o in obs if o.type == "MESH"]
    C.ok(len(obs) == 1 and len(meshes) == 1, f"{aid}: import -> {len(obs)} object(s), {len(meshes)} mesh")
    ob = meshes[0]
    me = ob.data
    C.ok(ob.name == aid and me.name == aid, f"{aid}: imported object '{ob.name}', mesh '{me.name}'")
    C.ok(len(me.color_attributes) == 0, f"{aid}: imported mesh has no colour attributes "
                                        f"({[a.name for a in me.color_attributes]})")
    C.ok({m.name for m in me.materials} == E["mats"], f"{aid}: imported materials {sorted(m.name for m in me.materials)}")
    for m in me.materials:
        for n in m.node_tree.nodes:
            if n.type == "TEX_IMAGE" and n.image:
                C.ok(tuple(n.image.size) != (0, 0), f"{aid}: {m.name} image '{n.image.name}' {tuple(n.image.size)}")
    ws = [ob.matrix_world @ v.co for v in me.vertices]
    lo = [min(v[i] for v in ws) for i in range(3)]
    hi = [max(v[i] for v in ws) for i in range(3)]
    C.ok(_close(lo, E["bmin"]) and _close(hi, E["bmax"]),
         f"{aid}: bounds B min={[round(v, 3) for v in lo]} max={[round(v, 3) for v in hi]}")
    side = json.loads((OUT_DIR / f"{aid}.asset.json").read_text(encoding="utf-8"))
    C.ok(_close(side["bounds"]["min"], B_to_S(lo)) and _close(side["bounds"]["max"], B_to_S(hi)),
         f"{aid}: sidecar S-bounds match ({side['bounds']['min']} .. {side['bounds']['max']})")
    C.ok(side["triangles"] == sum(len(p.vertices) - 2 for p in me.polygons),
         f"{aid}: sidecar triangles {side['triangles']} == imported {sum(len(p.vertices) - 2 for p in me.polygons)}")
    C.ok(side["category"] == "calibration", f"{aid}: sidecar category calibration")
    uvl = me.uv_layers.active.data

    def face_uv(p):
        us = [uvl[li].uv for li in p.loop_indices]
        return us

    if aid == "cal_board":
        fu0, fv0, fu1, fv1 = px_rect_to_uv(FRONT)
        bu0, bv0, bu1, bv1 = px_rect_to_uv(BACK)
        area = {"front": 0.0, "back": 0.0}
        for p in me.polygons:
            if me.materials[p.material_index].name != "opaque":
                continue
            us = face_uv(p)
            cu = sum(u.x for u in us) / len(us)
            cv = sum(u.y for u in us) / len(us)
            n = p.normal
            if fu0 <= cu <= fu1 and fv0 <= cv <= fv1:
                area["front"] += p.area
                dudx, dvdz = uv_jacobian(me, uvl, p)
                C.ok(n.y < -0.99 and dudx > 0 and dvdz > 0,
                     f"{aid}: FRONT tri normal={tuple(round(c, 3) for c in n)} du/dx={dudx:+.3f} dv/dz={dvdz:+.3f} (un-mirrored from -Y)")
            elif bu0 <= cu <= bu1 and bv0 <= cv <= bv1:
                area["back"] += p.area
                dudx, dvdz = uv_jacobian(me, uvl, p)
                C.ok(n.y > 0.99 and dudx < 0 and dvdz > 0,
                     f"{aid}: BACK tri normal={tuple(round(c, 3) for c in n)} du/dx={dudx:+.3f} dv/dz={dvdz:+.3f} (un-mirrored from +Y)")
        C.ok(abs(area["front"] - BOARD_W * BOARD_H) < 1e-3 and abs(area["back"] - BOARD_W * BOARD_H) < 1e-3,
             f"{aid}: front-texture area {area['front']:.3f} m², back-texture area {area['back']:.3f} m²")
        for mn in ("emit_test", "foliage"):
            ps = [p for p in me.polygons if me.materials[p.material_index].name == mn]
            vs = [ob.matrix_world @ me.vertices[v].co for p in ps for v in p.vertices]
            lo = [min(v[i] for v in vs) for i in range(3)]
            hi = [max(v[i] for v in vs) for i in range(3)]
            C.ok(all(p.normal.y < -0.99 for p in ps),
                 f"{aid}: {mn} faces -Y; B bounds {[round(v, 3) for v in lo]}..{[round(v, 3) for v in hi]}")
        ps = [p for p in me.polygons if me.materials[p.material_index].name == "emit_test"]
        C.ok(sum(p.area for p in ps) > 0.0399 and all((ob.matrix_world @ p.center).y < -BOARD_T / 2 for p in ps),
             f"{aid}: emit square area {sum(p.area for p in ps):.4f} m², in front of the board face")
    if aid == "cal_axes":
        img = None
        for n in me.materials[0].node_tree.nodes:
            if n.type == "TEX_IMAGE":
                img = n.image
        W, H = img.size
        pix = list(img.pixels)

        def col_at(u, v):
            x = min(W - 1, int(u * W))
            y = min(H - 1, int(v * H))
            i = (y * W + x) * 4
            return pix[i:i + 3]

        ext = {"red": [], "green": [], "blue": []}
        for li, l in enumerate(me.loops):
            c = col_at(*uvl[li].uv)
            co = ob.matrix_world @ me.vertices[l.vertex_index].co
            if c[0] > .5 and c[1] < .2:
                ext["red"].append(co)
            elif c[1] > .5 and c[0] < .3 and c[2] < .3:
                ext["green"].append(co)
            elif c[2] > .5 and c[0] < .2:
                ext["blue"].append(co)
        tip = {k: max(v, key=lambda p: p.length) for k, v in ext.items()}
        C.ok(tip["red"].x > 0.99 and abs(tip["red"].y) < .05, f"{aid}: red tip at B{tuple(round(c, 3) for c in tip['red'])} (+X)")
        C.ok(tip["green"].z > 1.0 and abs(tip["green"].x) < .05, f"{aid}: green tip at B{tuple(round(c, 3) for c in tip['green'])} (B+Z = S+Y up)")
        C.ok(tip["blue"].y > 0.99 and abs(tip["blue"].x) < .05, f"{aid}: blue tip at B{tuple(round(c, 3) for c in tip['blue'])} (B+Y = S+Z depth)")
    if aid == "cal_cube":
        fr = [p for p in me.polygons if p.normal.y < -0.99]
        C.ok(abs(sum(p.area for p in fr) - 0.25) < 1e-4, f"{aid}: front (-Y) area {sum(p.area for p in fr):.3f} m²")
        for p in fr:
            dudx, dvdz = uv_jacobian(me, uvl, p)
            C.ok(dudx > 0 and dvdz > 0, f"{aid}: front tri du/dx={dudx:+.3f} dv/dz={dvdz:+.3f} (un-mirrored, upright)")


def verify():
    C = Checker()
    for aid in ASSETS:
        verify_one(aid, C)
    print("\n".join(C.lines))
    print(f"[verify] {len(C.lines) - C.fail} passed, {C.fail} failed")
    return C.fail == 0


# ----------------------------------------------------------------------------------------------
# rendering
# ----------------------------------------------------------------------------------------------
def setup_render(w, h, samples=64, view="Standard", exposure=0.0):
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.device = "CPU"
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    try:
        sc.cycles.denoiser = "OPENIMAGEDENOISE"
    except Exception:
        pass
    sc.render.threads_mode = "FIXED"
    sc.render.threads = 2
    sc.render.resolution_x, sc.render.resolution_y = w, h
    sc.render.resolution_percentage = 100
    sc.render.image_settings.file_format = "JPEG"
    sc.render.image_settings.quality = 92
    sc.view_settings.view_transform = view
    sc.view_settings.look = "None"
    sc.view_settings.exposure = exposure
    sc.render.film_transparent = False


def world(col=(0.55, 0.58, 0.62), strength=0.6):
    w = bpy.data.worlds.new("w")
    bpy.context.scene.world = w
    bg = w.node_tree.nodes["Background"]
    bg.inputs["Color"].default_value = (*col, 1)
    bg.inputs["Strength"].default_value = strength


def area_light(name, loc, target, power, size, col=(1, 1, 1)):
    ld = bpy.data.lights.new(name, "AREA")
    ld.energy = power
    ld.size = size
    ld.color = col
    lo = bpy.data.objects.new(name, ld)
    lo.location = loc
    lo.rotation_euler = (Vector(target) - Vector(loc)).to_track_quat("-Z", "Y").to_euler()
    bpy.context.scene.collection.objects.link(lo)
    return lo


def studio(target, dist):
    """neutral three-point rig scaled to the subject distance."""
    t = Vector(target)
    s = dist / 4.0
    area_light("key", t + Vector((-2.2, -3.0, 2.6)) * s, t, 260 * s * s, 2.5 * s, (1.0, 0.97, 0.92))
    area_light("fill", t + Vector((3.0, -2.5, 1.0)) * s, t, 90 * s * s, 3.0 * s, (0.92, 0.95, 1.0))
    area_light("rim", t + Vector((1.5, 3.5, 2.8)) * s, t, 150 * s * s, 2.0 * s)


def floor(size=60, col=(0.35, 0.35, 0.36)):
    me = bpy.data.meshes.new("floor")
    bm = bmesh.new()
    s = size / 2
    bm.faces.new([bm.verts.new(v) for v in ((-s, -s, 0), (s, -s, 0), (s, s, 0), (-s, s, 0))])
    bm.to_mesh(me)
    bm.free()
    m = bpy.data.materials.new("floor")
    p = m.node_tree.nodes["Principled BSDF"]
    p.inputs["Base Color"].default_value = (*col, 1)
    p.inputs["Roughness"].default_value = 0.9
    me.materials.append(m)
    ob = bpy.data.objects.new("floor", me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def camera(loc, target, vfov_deg=None, lens=None, w=1, h=1):
    cd = bpy.data.cameras.new("cam")
    co = bpy.data.objects.new("cam", cd)
    bpy.context.scene.collection.objects.link(co)
    co.location = loc
    co.rotation_euler = (Vector(target) - Vector(loc)).to_track_quat("-Z", "Y").to_euler()
    if vfov_deg is not None:
        cd.sensor_fit = "VERTICAL"
        cd.angle_y = math.radians(vfov_deg)
    if lens is not None:
        cd.lens = lens
    cd.clip_start, cd.clip_end = 0.05, 1000
    bpy.context.scene.camera = co
    return co


def import_asset(aid, loc=(0, 0, 0), name=None):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=str(OUT_DIR / f"{aid}.glb"))
    new = [o for o in bpy.data.objects if o not in before]
    for o in new:
        o.location = Vector(loc)
        if name:
            o.name = name
    return new


def glare(kind="Bloom", threshold=1.0, strength=1.0):
    """Compositor bloom so the preview shows the emissive glowing (Blender 5.x node-group
    compositor). Fails soft: without it the emissive is still rendered clipped-white."""
    try:
        sc = bpy.context.scene
        # Blender 5.3 defaults the compositor to GPU; headless (no EGL) that silently kills the
        # process at render time. Force CPU.
        sc.render.compositor_device = "CPU"
        if hasattr(sc.render, "compositor_denoise_device"):
            sc.render.compositor_denoise_device = "CPU"
        ng = bpy.data.node_groups.new("comp", "CompositorNodeTree")
        ng.interface.new_socket("Image", in_out="OUTPUT", socket_type="NodeSocketColor")
        sc.compositing_node_group = ng
        rl = ng.nodes.new("CompositorNodeRLayers")
        g = ng.nodes.new("CompositorNodeGlare")
        g.inputs["Type"].default_value = kind
        g.inputs["Threshold"].default_value = threshold
        g.inputs["Strength"].default_value = strength
        out = ng.nodes.new("NodeGroupOutput")
        ng.links.new(rl.outputs["Image"], g.inputs["Image"])
        ng.links.new(g.outputs["Image"], out.inputs[0])
        return True
    except Exception as e:                      # pragma: no cover
        print("[render] glare unavailable:", e)
        return False


def render_to(path):
    bpy.context.scene.render.filepath = str(path)
    bpy.ops.render.render(write_still=True)


def render_asset_view(aid, cam_loc, target, w, h, out, vfov=None, lens=None, floor_on=True, dist=4.0):
    reset_scene()
    setup_render(w, h, exposure=-1.3)
    world((0.55, 0.58, 0.62), 0.35)
    glare()
    import_asset(aid)
    if floor_on:
        floor()
    studio(target, dist)
    camera(cam_loc, target, vfov_deg=vfov, lens=lens)
    render_to(out)


def render():
    PREV_DIR.mkdir(parents=True, exist_ok=True)
    tmp = SCRATCH / "renders"
    tmp.mkdir(parents=True, exist_ok=True)
    # --- cal_board: front 3/4 + back, composed side by side (1280x720) ---
    render_asset_view("cal_board", (-1.4, -4.6, 1.5), (0.05, 0, 1.15), 640, 720, tmp / "board_front.jpg", lens=38)
    render_asset_view("cal_board", (1.4, 4.6, 1.5), (-0.05, 0, 1.15), 640, 720, tmp / "board_back.jpg", lens=38)
    a = Image.open(tmp / "board_front.jpg")
    b = Image.open(tmp / "board_back.jpg")
    comp = Image.new("RGB", (1280, 720))
    comp.paste(a, (0, 0))
    comp.paste(b, (640, 0))
    dd = ImageDraw.Draw(comp)
    dd.text((10, 8), "-Y (front)", font=font(18), fill=(255, 255, 255))
    dd.text((650, 8), "+Y (back)", font=font(18), fill=(255, 255, 255))
    comp.save(PREV_DIR / "cal_board.jpg", quality=90)
    # straight-on close-up for text crispness (scratch only)
    render_asset_view("cal_board", (0, -5.0, 1.05), (0, 0, 1.05), 1280, 720, tmp / "board_closeup.jpg", lens=50)
    # --- cal_axes ---
    render_asset_view("cal_axes", (-1.2, -2.0, 1.25), (0.4, 0.35, 0.4), 512, 512, PREV_DIR / "cal_axes.jpg", lens=35, dist=3.0)
    # --- cal_cube ---
    render_asset_view("cal_cube", (-0.9, -1.9, 1.0), (0, 0, 0.25), 512, 512, PREV_DIR / "cal_cube.jpg", lens=50, dist=2.0)
    render_scene_expected()


# scene -> Blender
def S2B(x, y, z):
    return (x, z, y)


PROBE = {
    "cal_board": [(0.0, 0.0, 3.0)],
    "cal_axes": [(-2.5, 0.0, 0.0)],
    "cal_cube": [(2.5, 0.0, z) for z in (-3.0, 0.0, 4.0, 12.0, 40.0)],
}
GAME_CAM = dict(pos=(0.0, 2.6, -16.0), look=(0.0, 1.6, 0.0), vfov=24.7)   # TECH_SPEC §8


def render_scene_expected():
    reset_scene()
    setup_render(1280, 720, view="AgX")
    world((0.62, 0.70, 0.82), 0.8)
    glare()
    for aid, places in PROBE.items():
        for i, p in enumerate(places):
            import_asset(aid, S2B(*p), name=f"{aid}_{i}")
    floor(400, (0.30, 0.30, 0.30))
    # sun: from upper left, behind the camera
    sd = bpy.data.lights.new("sun", "SUN")
    sd.energy = 3.0
    sd.angle = math.radians(3)
    so = bpy.data.objects.new("sun", sd)
    so.rotation_euler = (Vector((0, 0, 0)) - Vector(S2B(-6, 10, -8))).to_track_quat("-Z", "Y").to_euler()
    bpy.context.scene.collection.objects.link(so)
    camera(S2B(*GAME_CAM["pos"]), S2B(*GAME_CAM["look"]), vfov_deg=GAME_CAM["vfov"])
    render_to(PREV_DIR / "cal_scene_expected.jpg")


# ----------------------------------------------------------------------------------------------
if __name__ == "__main__":
    steps = sys.argv[1:] or ["build", "verify", "render"]
    ok = True
    for s in steps:
        if s == "build":
            build()
        elif s == "verify":
            ok = verify() and ok
        elif s == "render":
            render()
        elif s == "textures":
            write_textures()
        else:
            raise SystemExit(f"unknown step {s}")
    sys.exit(0 if ok else 1)
