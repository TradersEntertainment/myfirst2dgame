"""KF1 A with the flame book's flames (a COPY of the KF1 scene: pipeline/previz/flame/kf1_copy/).

    python pipeline/previz/flame/kf1_flames.py --out previews/fx/flame/kf1_after_A.jpg [--res 1920 1080]
        [--samples 64] [--crop x0 y0 x1 y1] [--extras] [--old-bloom]

What changes against KF1 pass 10 (and nothing else: same assets, lights, motes, fog, grade):
- grandfather's lantern and Lokum's lantern: the lathe flames (emit_fire) are hidden; each gets a FlameRig
  (two cards, wick, a light at the flame's centroid that follows the lean, smoke when out);
- their glass: the flame book's glass; the flame's light does not light its own lantern (light linking);
  their glass: (peak 6 nits beside the flame, falling off, x intensity) instead of a
  flat 12 / 4 nits;
- the grade's bloom: flame-safe (threshold 3, kernels 0.12 / 0.4 / 1.2 % of 1080, intensity 0.10);
  `--old-bloom` keeps KF1's for an A/B of the bloom alone.
`--extras` adds the game-camera sheet's other flames in place: a lit taper in the tin by the door, the pole
leaning on the wall with its hood open, one of the oil bracket lamps on the right-hand wall.
Writes absolute paths only; scratch in $SUNTURN_FLAME_TMP. SUNTURN_RENDER_DEVICE=GPU for the PC.
"""
import argparse
import json
import math
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
COPY = os.path.join(HERE, 'kf1_copy')
sys.path.insert(0, COPY)
sys.path.insert(0, HERE)

import bpy  # noqa: E402
import build_kf1  # noqa: E402  (the copy)
import post  # noqa: E402       (the copy)
import flame_model as fm  # noqa: E402
import flame_rig as fr  # noqa: E402
import flame_grade as fg  # noqa: E402

FLAME_SAFE = {'threshold': 3.0, 'intensity': 0.10, 'kernels': [[0.0012, 0.55], [0.004, 0.30], [0.012, 0.15]]}


def main():
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', required=True)
    ap.add_argument('--camera', default='A')
    ap.add_argument('--res', type=int, nargs=2, default=[1920, 1080])
    ap.add_argument('--samples', type=int, default=64)
    ap.add_argument('--crop', type=float, nargs=4, default=None)
    ap.add_argument('--extras', action='store_true')
    ap.add_argument('--old-bloom', action='store_true')
    ap.add_argument('--t', type=float, default=2.0, help='time of the flames (s)')
    a = ap.parse_args(argv)
    out = os.path.abspath(a.out)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(os.path.join(COPY, 'scene.json')) as f:
        scene = json.load(f)
    g = scene['grade']
    if not a.old_bloom:
        g['bloom'] = dict(FLAME_SAFE)
    g['bloom']['ref_h'] = a.res[1]
    q = float(os.environ.get('SUNTURN_RENDER_QUALITY', '1') or 1)
    ns = argparse.Namespace(only=None, camera=a.camera, res=a.res, crop=a.crop, volume_halo=False, no_motes=False,
                            blend=None, samples=max(8, int(a.samples * q)),
                            exr=os.path.join(fg.tmpdir('exr'), os.path.splitext(os.path.basename(out))[0] + '.exr'))
    t0 = time.time()
    missing, used = build_kf1.build(scene, ns)
    print('kf1 copy: %d assets, block-outs: %s' % (len(used), missing))
    if os.environ.get('SUNTURN_RENDER_DEVICE', 'CPU').upper() == 'GPU':
        import lookdev
        lookdev.setup_render(tuple(a.res), ns.samples)       # picks OptiX/CUDA; keep KF1's other settings
        sc = bpy.context.scene
        sc.cycles.max_bounces, sc.cycles.diffuse_bounces = 6, 3
    # remove KF1's two flame lights; the rigs bring their own
    # (the lights are built after the placements, so KF1's 'lantern' light is named 'lantern.001' beside the
    # mesh 'lantern': matching the exact name left KF1's hard 2 cm light in every earlier render of this copy,
    # under the flame book's own light — found in the close-out 2026-11-28)
    gone = []
    for ob in list(bpy.data.objects):
        if ob.type == 'LIGHT' and ob.name.split('.')[0] in ('lantern', 'lokum_candle'):
            gone.append(ob.name)
            bpy.data.objects.remove(ob, do_unlink=True)
    print('kf1 copy: removed KF1 flame lights', gone)
    rigs = []

    def swap(obname, ftype, base, band, cd, radius, source=None, nits=None):
        ob = bpy.data.objects[obname]
        rig = fr.FlameRig(ftype, base, band=band, seed=len(rigs) + 5, tex_res=(64, 72), props=False,
                          light_radius=radius)
        rig.c = dict(rig.c, cd=cd)
        if source:
            # behind old, smoked glass the flame's light leaves through the whole pane: the source the wall
            # sees is the glass (its half width), not the flame; a flame-sized source drew the hard cones
            # under and over the lantern that strangers called a decal (close-out 2026-11-28)
            rig.light.data.shadow_soft_size = source
        gm = fr._band_glass(rig, obname + '_fbglass', floor=0.2, nits=nits)
        for slot in ob.material_slots:
            nm = slot.material.name.split('.')[0] if slot.material else ''
            if nm.startswith('glass'):
                slot.material = gm
            elif nm.startswith('emit_fire'):
                slot.material = fr.invisible()
        rig.exclude_own(ob)
        rigs.append(rig)
        return rig

    # grandfather's lantern: wick top 0.117 above the lantern's origin (y 1.56); Lokum's: 0.049 above 0.265
    swap('lantern', 'lantern', (104.6, 1.56 + 0.117, 0.9), 'sunset', 14.0, 2.25, source=0.06)
    # Lokum's panes: 0.6 nits (1.1 still displayed as a pale cube at the game exposure)
    swap('lokum_lantern', 'lokum', (102.78, 0.265 + 0.049, -0.4), 'predawn', 6.0, 1.8, source=0.03, nits=0.6)
    if a.extras:
        # FLAME_BOOK §6 wall rule: a flame stands at least sqrt(rho*cd/(pi*nits)) off a lit wall, or the wall
        # displays brighter than the flame and throws a round disc (review 2026-11-28: the taper in the wall
        # tin at 8 cm and the pole's head at 12 cm did). A lit taper stands in a bottle on the cobbles,
        # 35 cm off the facade (the tin by the door holds unlit tapers)
        bottle = fr.principled('bottle', '#24392A', rough=0.2)
        fr.cyl('taper_bottle', 0.035, 0.24, bottle, (103.70, 0.0, 0.75), segs=14, r2=0.012)
        rigs.append(fr.FlameRig('taper', (103.70, 0.24 + 0.24 - 0.01, 0.75), band='dawn', seed=21,
                                tex_res=(64, 72), light_radius=1.6))
        # the pole leaning on the stacked chairs left of the door, hood open, its head 45 cm off the facade:
        # at 25 cm (the §6 d_min, 22 cm, computed in nits) the wall beside it displayed 245 / 255 against the
        # flame's 255 at the game exposure, a round disc (close-out 2026-11-28): the tone curve needs ~2 x d_min
        head = (103.85, 1.72, 1.05)
        rp = fr.FlameRig('pole', head, band='evening', seed=22, tex_res=(64, 72), light_radius=1.8)
        ash = fr.principled('ash_full', '#6B5646', rough=0.55)
        butt = (103.55, 0.0, 1.05)
        L = math.dist((head[0], head[1] - 0.40), (butt[0], butt[1]))
        sh = fr.cyl('pole_full', 0.014, L, ash, butt, segs=10)
        sh.rotation_euler = (0, math.atan2(head[0] - butt[0], head[1] - 0.40 - butt[1]), 0)
        rigs.append(rp)
        # one of his oil bracket lamps on the right-hand wall (x 109.6), at the street's bracket height
        rigs.append(fr.FlameRig('oil_lamp', (109.6, 2.30, 0.75), band='blue', seed=23, tex_res=(64, 72),
                                prop_pos=(109.6, 0, 1.10), light_radius=2.0))
    for r in rigs:
        v = fm.run_script(r.ftype, [], a.t, fps=120, seed=r.seed)[-1]
        r.update(v, time_s=a.t)
    bpy.ops.render.render(write_still=True)
    print('kf1 copy: rendered in %.0f s' % (time.time() - t0))
    post.grade_file(ns.exr, out, scene, a.camera, crop=bool(a.crop))
    print('wrote', out)


if __name__ == '__main__':
    main()
