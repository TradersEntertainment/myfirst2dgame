"""The pilot gate's picture (docs/handoff/briefs/rework_gen_roundA_pc.md; the plan's round A: "render them at the game
camera (19 m) beside the hero building pk_dio_ege, a kit post and the moth"): pieces side by side on the play plane,
seen by the game camera (the lab's: 19 m before the plane, 2.59 m above it, aimed 2.11 m up, vertical field of view
25 degrees: Content/Sunturn/Data/probe_feel.json lab.camera), so a generated piece's finish can be judged beside what
the game already shows. The same frames in an even daylight and in a low dusk light.

    python -m cozykit.lineup --out <picture.jpg> <a.glb> <b.glb> ... [--gap 0.8] [--samples 48]
    (from pipeline/, the venv's python with bpy; a meshopt-compressed file is decoded as the ingest does)

Each file stands at its own origin moved along x, left to right in the order given, `gap` metres between their
bounds, its front toward the camera as the game draws it (-Y in Blender); a piece hung from its origin (the pogo
bulb) is set down on the floor. The studio's grey figure (1.25 m; she is 1.30 m in the game) stands at the left. The
camera is the game's, at exactly 19 m: what does not fit in one view is shown in more frames, the camera panned
along the row as it pans along the street (<out>, <stem>_2.jpg, ...; dusk: <stem>_dusk.jpg, <stem>_dusk_2.jpg, ...),
and a piece taller than the view is cut at its top as the game cuts it. 1600 x 900 (the size of the integration
brief's stills). Labels: each file's name and size under it. Renders on the CPU with two threads;
SUNTURN_RENDER_DEVICE=GPU uses the PC's card (OptiX first), as the render farm's tools do.
"""
import math
import os
import sys

CAM_DIST = 19.0
CAM_H = 2.59
AIM_H = 2.11
FOV_V = 25.0
FIGURE_H = 1.30            # her height in the game: 1.66 m at the picture scale 0.78 (Data/body.json)
RES = (1600, 900)
DEVICE = os.environ.get('SUNTURN_RENDER_DEVICE', 'CPU').upper()


def _cycles(sc, samples):
    import bpy
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.render.threads_mode = 'FIXED'
    sc.render.threads = 2
    sc.cycles.samples = samples
    sc.cycles.use_denoising = True
    if DEVICE == 'GPU':
        try:
            prefs = bpy.context.preferences.addons['cycles'].preferences
            for kind in ('OPTIX', 'CUDA', 'HIP', 'METAL'):
                try:
                    prefs.compute_device_type = kind
                    prefs.refresh_devices()
                except (TypeError, AttributeError):
                    continue
                if any(d.type == kind for d in prefs.devices):
                    for d in prefs.devices:
                        d.use = d.type == kind
                    sc.cycles.device = 'GPU'
                    sc.render.threads_mode = 'AUTO'
                    break
        except KeyError:
            pass
    sc.render.resolution_x, sc.render.resolution_y = RES
    sc.render.resolution_percentage = 100
    sc.render.image_settings.file_format = 'PNG'
    sc.view_settings.view_transform = 'AgX'
    sc.view_settings.look = 'AgX - Medium High Contrast'


def _bounds(obs):
    import numpy as np
    pts = []
    for o in obs:
        mw = o.matrix_world
        pts.extend((mw @ v.co)[:] for v in o.data.vertices)
    a = np.array(pts, dtype=np.float64)
    return a.min(0), a.max(0)


def _place(paths_, gap):
    """Import every file, move it into the row; returns [(name, objects, (x0, x1), height)]."""
    import bpy
    from .ingest import decode_if_needed
    row = []
    x = 0.0
    for p in paths_:
        plain, _, _ = decode_if_needed(p)
        before = set(bpy.data.objects)
        bpy.ops.import_scene.gltf(filepath=plain)
        new = [o for o in bpy.data.objects if o not in before]
        meshes = [o for o in new if o.type == 'MESH']
        if not meshes:
            raise RuntimeError('%s holds no mesh' % p)
        bpy.context.view_layer.update()
        lo, hi = _bounds(meshes)
        dx = x - lo[0]
        dz = -lo[2] if lo[2] < -0.01 else 0.0          # a piece hung from its origin stands on the floor
        roots = [o for o in new if o.parent is None]
        for o in roots:
            o.location.x += dx
            o.location.z += dz
        bpy.context.view_layer.update()
        lo, hi = _bounds(meshes)
        name = os.path.splitext(os.path.basename(p))[0].lstrip('.')
        row.append((name, meshes, (float(lo[0]), float(hi[0])), float(hi[2] - lo[2]), float(hi[1] - lo[1])))
        x = float(hi[0]) + gap
    return row


def _scene(row, dusk):
    from . import geo, studio
    floor = geo.box('floor', (400, 400, 0.2), loc=(0, 0, -0.1), bevel=0)
    floor.data.materials.append(studio._flat_mat('floor', (0.30, 0.29, 0.28) if not dusk else (0.10, 0.10, 0.12), 0.95,
                                                 checker=None))
    x0 = min(r[2][0] for r in row)
    fig_x = x0 - 0.9
    studio._mannequin(fig_x, 0.0, studio._flat_mat('figure', (0.32, 0.31, 0.36), 0.8))   # 1.25 m: near her 1.30
    if dusk:
        studio._world((0.30, 0.33, 0.45), (0.10, 0.10, 0.14), (0.20, 0.24, 0.36), 0.30)
        studio._sun((-0.85, -0.35, 0.12), (1.0, 0.62, 0.36), 1.4, angle=2.0)
    else:
        studio._world((0.74, 0.71, 0.70), (0.60, 0.57, 0.58), (0.58, 0.60, 0.70), 0.42)
        studio._sun((-0.5, -0.65, 0.58), (1.0, 0.92, 0.82), studio.STUDIO_SUN)
    return fig_x


def _frames(row, fig_x):
    """The x of each frame's middle: the game camera at exactly 19 m, panned along the row as it pans along the street
    (one frame when the row fits in nine tenths of its view, else as many as cover it with a little overlap)."""
    x0 = min(fig_x - 0.5, min(r[2][0] for r in row))
    x1 = max(r[2][1] for r in row)
    vfov = math.radians(FOV_V)
    hfov = 2 * math.atan(math.tan(vfov / 2) * RES[0] / RES[1])
    width = 2 * CAM_DIST * math.tan(hfov / 2)
    if x1 - x0 <= 0.9 * width:
        return [0.5 * (x0 + x1)]
    n = int(math.ceil((x1 - x0) / (0.85 * width)))
    a, b = x0 + 0.45 * width, x1 - 0.45 * width
    return [a + (b - a) * k / (n - 1) for k in range(n)]


def _camera(x):
    import bpy
    sc = bpy.context.scene
    pitch = math.atan2(CAM_H - AIM_H, CAM_DIST)
    cd = bpy.data.cameras.new('game')
    cd.sensor_fit = 'VERTICAL'
    cd.lens_unit = 'FOV'
    cd.angle_y = math.radians(FOV_V)
    cd.clip_start = 0.5
    cd.clip_end = 800.0
    cam = bpy.data.objects.new('game', cd)
    sc.collection.objects.link(cam)
    cam.location = (x, -CAM_DIST, CAM_H)
    cam.rotation_euler = (math.radians(90.0) - pitch, 0.0, 0.0)
    sc.camera = cam
    return cam


def _labels(png, jpg, row, cam, light, frame, frames):
    import bpy
    from bpy_extras.object_utils import world_to_camera_view
    from mathutils import Vector
    from PIL import Image, ImageDraw, ImageFont
    im = Image.open(png).convert('RGB')
    d = ImageDraw.Draw(im)
    try:
        font = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', 15)
    except OSError:
        font = ImageFont.load_default()
    sc = bpy.context.scene
    placed = []                     # label boxes already drawn: a label that would overlap one goes a row lower
    for name, _obs, (a, b), h, _dep in row:
        p = world_to_camera_view(sc, cam, Vector((0.5 * (a + b), 0.0, -0.25)))
        if not (0.0 <= p.x <= 1.0):
            continue
        x = int(p.x * RES[0])
        y = int((1.0 - p.y) * RES[1])
        text = '%s  %.2f x %.2f m' % (name, b - a, h)
        w = d.textlength(text, font=font) if hasattr(d, 'textlength') else 8 * len(text)
        x_left = max(2, min(RES[0] - w - 10, x - w / 2))
        while any(not (x_left + w + 8 < l or x_left > r) and abs(y - yy) < 20 for l, r, yy in placed):
            y += 21
        d.rectangle([x_left - 4, y - 2, x_left + w + 4, y + 18], fill=(24, 22, 28))
        d.text((x_left, y), text, fill=(236, 226, 208), font=font)
        placed.append((x_left - 4, x_left + w + 4, y))
    head = ('the game camera: %.1f m from the play plane, %.2f m up, aimed %.2f m up, vertical field %d deg; %s; '
            'frame %d of %d' % (CAM_DIST, CAM_H, AIM_H, FOV_V, light, frame, frames))
    d.rectangle([0, RES[1] - 24, RES[0], RES[1]], fill=(24, 22, 28))
    d.text((8, RES[1] - 20), head, fill=(236, 226, 208), font=font)
    os.makedirs(os.path.dirname(os.path.abspath(jpg)), exist_ok=True)
    im.save(jpg, 'JPEG', quality=90)


def render(paths_, out, gap=0.8, samples=48):
    """The row at the game camera: <out> and, when the row needs more than one frame, <stem>_2.jpg, ...; the same in a
    dusk light as <stem>_dusk.jpg, <stem>_dusk_2.jpg, ... Returns the pictures' paths."""
    import bpy
    from . import paths
    outs = []
    stem, ext = os.path.splitext(out)
    ext = ext or '.jpg'
    for dusk in (False, True):
        bpy.ops.wm.read_factory_settings(use_empty=True)
        sc = bpy.context.scene
        _cycles(sc, samples)
        row = _place(paths_, gap)
        fig_x = _scene(row, dusk)
        xs = _frames(row, fig_x)
        for k, x in enumerate(xs):
            cam = _camera(x)
            png = os.path.join(paths.cache_dir('render'), 'lineup_%d_%d_%d.png' % (os.getpid(), int(dusk), k))
            sc.render.filepath = png
            bpy.ops.render.render(write_still=True)
            jpg = stem + ('_dusk' if dusk else '') + ('_%d' % (k + 1) if k else '') + ext
            _labels(png, jpg, row, cam, 'dusk' if dusk else 'daylight', k + 1, len(xs))
            os.remove(png)
            outs.append(jpg)
            bpy.data.objects.remove(cam, do_unlink=True)
    return outs


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)

    def opt(name, default=None):
        if name in argv:
            i = argv.index(name)
            v = argv[i + 1]
            del argv[i:i + 2]
            return v
        return default
    out = opt('--out')
    gap = float(opt('--gap', 0.8))
    samples = int(opt('--samples', 48))
    files = [a for a in argv if not a.startswith('--')]
    if not out or not files:
        print(__doc__)
        return 2
    missing = [f for f in files if not os.path.isfile(f)]
    if missing:
        print('lineup: no such file: %s' % ', '.join(missing))
        return 2
    outs = render([os.path.abspath(f) for f in files], os.path.abspath(out), gap, samples)
    print('lineup: %d pieces at the game camera (%.0f m): %s' % (len(files), CAM_DIST, ', '.join(outs)))
    return 0


if __name__ == '__main__':
    sys.exit(main())
