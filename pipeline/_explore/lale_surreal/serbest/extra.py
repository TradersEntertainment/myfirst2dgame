"""Serbest: the extra frames the idea needs, the first look, the baker frame and the blind copy.

    nice -n 10 /opt/sunturn/venv/bin/python -m serbest.extra F10 [draft|final]
    ... -m serbest.extra first_look | F9 | F11 | blind
"""
import math
import random
import shutil
import string
import sys
import tempfile
from pathlib import Path

import bpy
from mathutils import Vector

from serbest import build as B
from kit import frames

OUT = B.OUT
PARTS = OUT / 'parts'
Q = {'draft': {'scale': 0.5, 'spp': 12}, 'final': {'scale': 1.0, 'spp': 192}}


def _render(name, res_full, spp, q, exposure):
    s = Q[q]['scale']
    res = (int(res_full[0] * s), int(res_full[1] * s))
    p = str(PARTS / (name + '.png'))
    frames.render(p, res, spp, exposure=exposure)
    from PIL import Image
    im = Image.open(p).convert('RGB')
    if im.size != res_full:
        im = im.resize(res_full, Image.LANCZOS)
    return im


def frame_two_shadows(q='draft', pose='stand', name='F10_two_shadows', lantern=(1.45, -2.4), lens_k=1.9, cam_x=0.25,
                      candle_w=55.0, baker=False, lantern_z=0.42, moon_k=1.4):
    """Night, the game camera's direction, closer. The moon (now) throws HER shadow, pole and all; a
    household lantern on the cobbles (a kept hour) throws the girl's on the wall behind her."""
    F = frames.call_build(B.build, pose)
    if baker:
        from serbest import baker as BK
        BK.build_baker(at=(-0.95, 0.15))
    frames.street()
    frames.night_sky(0.55)
    # the moon of NOW, low in front and to the left: it lays HER shadow, pole and all, on the wall to her right
    frames.sun_light('moon', (-0.42, -0.80, 0.42), frames.hex_lin('#B7C3D9'), 0.55 * moon_k, angle_deg=0.6)
    # the household lantern stands on a low stone (a mounting block by a door), 0.42 m up
    frames.box('stone_block', (0.34, 0.30, lantern_z), (lantern[0], lantern[1], lantern_z / 2),
               frames._noise_mat('blockstone', '#8A857B', '#5E5B55', 8.0, rough=0.9, bump=0.2))
    L = frames.lantern_prop(lantern, lit=True, candle_w=candle_w, door_towards=(-1.0, 1.0))
    L['root'].location.z += lantern_z
    for o in L['objects']:
        if o.name.startswith(('lantern_post', 'lantern_top', 'lantern_base', 'Cone', 'Torus', 'candle')):
            o.visible_shadow = False         # the lantern's own frame would bar the wall (as the kit does for the lamp cap)
    bpy.context.view_layer.update()
    cam = frames.camera()
    frames.game_camera(cam, cam_x)
    cam.data.lens *= lens_k
    frames.solve_shift(cam, (cam_x - 0.1, 0.0, 1.25), (960, 560), (1920, 1080))
    return _render(name, (1920, 1080), Q[q]['spp'], q, exposure=0.7)


def frame_cover_shadow(q='draft', name='F11_kneel_shadow'):
    """The kneel at the lantern, seen from her right and a little behind the lantern: she kneels, and on
    the wall behind her the lantern throws a girl who stands, holdall in hand."""
    B.GIRL['kneel_offset'] = (-0.88 * 0.7, 0.47 * 0.7)      # 'behind her' = towards the wall once she is turned
    F = frames.call_build(B.build, 'kneel')
    J = F.joints
    # she kneels turned three-quarters to the street (towards the camera), so the lantern is between
    # her and us and the wall is behind her: the fire lays the standing girl on the wall
    ang = math.radians(-62.0)
    F.root.rotation_euler.z = ang
    bpy.context.view_layer.update()
    from mathutils import Matrix
    R = Matrix.Rotation(ang, 3, 'Z')
    lan3 = R @ Vector((J['lantern'][0], J['lantern'][1], 0.0))
    mf = R @ Vector(J['match_flame'])
    Lp = frames.lantern_prop((lan3.x, lan3.y), lit=True, candle_w=14.0, door_towards=(-lan3.x, -lan3.y))
    frames.match_prop(tuple(mf), towards=Lp['wick'], stick=True, watts=0.45)
    frames.street()
    frames.night_sky(0.35)
    frames.moon(0.45)
    cam = frames.camera()
    cd = cam.data
    cd.lens = 24.0
    cam.location = (0.9, -4.6, 0.85)
    frames.look_at(cam, (0.0, 0.8, 1.6))
    return _render(name, (1920, 1080), Q[q]['spp'], q, exposure=0.9)


def save(im, fname):
    p = OUT / fname
    im.save(str(p), quality=92)
    print('[serbest] saved', p)
    return p


def first_look():
    """stand, run, kneel silhouettes at 194 px (from the kit's F7 parts) + a rough night frame."""
    from PIL import Image, ImageDraw
    W, H = 1920, 1080
    out = Image.new('RGB', (W, H), (128, 128, 128))
    x = 60
    for pose in ('stand', 'run', 'kneel'):
        c = Image.open(str(PARTS / ('F7_%s.png' % pose))).convert('RGBA')
        bb = c.split()[3].getbbox()
        c = c.crop((max(0, bb[0] - 6), 0, min(c.width, bb[2] + 6), c.height))
        out.paste(Image.new('RGB', c.size, (0, 0, 0)), (x, 40), c.split()[3])
        x += c.width + 30
    night = Image.open(str(OUT / 'F10_two_shadows.jpg')).convert('RGB').resize((W - 120, int((W - 120) * 1080 / 1920 * 0.68)))
    night = Image.open(str(OUT / 'F10_two_shadows.jpg')).convert('RGB')
    s = min((W - 60 - 1000) / night.width, (H - 80) / night.height)
    night = night.resize((int(night.width * s), int(night.height * s)), Image.LANCZOS)
    out.paste(night, (W - night.width - 30, 40))
    f1 = Image.open(str(OUT / 'F1_night_stand.jpg')).convert('RGB')
    s2 = 960 / f1.width
    f1 = f1.resize((960, int(f1.height * s2)), Image.LANCZOS)
    out.paste(f1, (40, H - f1.height - 30))
    out.save(str(OUT / 'first_look.png'))
    print('[serbest] first look', OUT / 'first_look.png')


def blind():
    name = 's_' + ''.join(random.choice(string.ascii_lowercase) for _ in range(6))
    d = Path(tempfile.gettempdir()) / name
    d.mkdir()
    from PIL import Image
    for i, f in enumerate(('F1_night_stand.jpg', 'F3_day_stand.jpg', 'F4_cover.jpg', 'F5_turnaround.jpg', 'F6_head.jpg'), 1):
        im = Image.open(str(OUT / f)).convert('RGB')
        im.save(str(d / ('%d.jpg' % i)), quality=92)          # re-encoded: no EXIF, no text
    print('BLIND', d)


if __name__ == '__main__':
    what = sys.argv[1]
    q = sys.argv[2] if len(sys.argv) > 2 else 'draft'
    PARTS.mkdir(parents=True, exist_ok=True)
    if what == 'F10':
        save(frame_two_shadows(q), 'F10_two_shadows.jpg')
    elif what == 'F10run':
        save(frame_two_shadows(q, pose='run', name='F10b_run_shadows', lantern=(1.75, -2.5), cam_x=0.4), 'F10b_run_shadows.jpg')
    elif what == 'F11':
        save(frame_cover_shadow(q), 'F11_kneel_shadow.jpg')
    elif what == 'F9':
        save(frame_two_shadows(q, name='F9_with_baker', lens_k=1.6, cam_x=-0.2, baker=True), 'F9_with_baker.jpg')
    elif what == 'first_look':
        first_look()
    elif what == 'blind':
        blind()
