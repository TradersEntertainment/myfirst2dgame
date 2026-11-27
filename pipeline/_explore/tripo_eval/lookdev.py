"""Studio look-dev strip per decoded Tripo file: what each map contributes.

Panels: as generated (colour + ORM + normal, 2048) | without the normal map | without ORM
(roughness/metallic as factors = ORM means, what a factor-only material keeps) | flat base colour
(emission only: shows painted / baked light) | base colour at 512 with factors (the old contract).

usage: python -I lookdev.py <out_dir> [name ...]     (names like tortoise__text)
"""
import glob
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import numpy as np
from PIL import Image, ImageDraw

import tcommon as T

MEAS = '/tmp/sunturn-tripo-eval2/meas'
PANELS = [('as generated', 'as_is'), ('no normal map', 'nonormal'), ('no ORM (factors)', 'factors'),
          ('flat base colour', 'flat'), ('512 colour + factors', 'small')]


def factors(ob, name, keep_normal=True, tex_px=None):
    m = ob.data.materials[0].copy(); ob.data.materials[0] = m
    nt = m.node_tree; bs = T.principled(m)
    orm = json.load(open(f'{MEAS}/{name}.json')).get('orm', {})
    for s in ('Roughness', 'Metallic'):
        for l in list(bs.inputs[s].links):
            nt.links.remove(l)
    bs.inputs['Roughness'].default_value = orm.get('rough_mean', 0.7)
    bs.inputs['Metallic'].default_value = 0.0 if orm.get('metal_share_over_0_5', 0) < 0.15 else orm.get('metal_mean', 0)
    if not keep_normal:
        for l in list(bs.inputs['Normal'].links):
            nt.links.remove(l)
    if tex_px:
        img = T.base_image(m).copy()
        img.scale(tex_px, tex_px)
        for n in nt.nodes:
            if n.type == 'TEX_IMAGE' and n.image == T.base_image(ob.data.materials[0]):
                n.image = img
    return m


def lights():
    T.studio_world(0.35, (0.55, 0.55, 0.57))
    for nm, rot, e, sz in (('key', (0.9, 0.0, -0.7), 4.0, 1.5), ('fill', (1.1, 0.0, 1.0), 1.2, 3.0), ('rim', (-0.6, 0.0, 3.0), 3.0, 1.0)):
        ld = bpy.data.lights.new(nm, 'SUN'); ld.energy = e; ld.angle = 0.15
        o = bpy.data.objects.new(nm, ld); o.rotation_euler = rot
        bpy.context.scene.collection.objects.link(o)


def main():
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:]
    out_dir = argv[0]
    names = argv[1:] or sorted(os.path.basename(p)[:-4] for p in glob.glob(T.DEC + '/*.glb'))
    tmp = '/tmp/sunturn-tripo-eval2/work/lookdev'; os.makedirs(tmp, exist_ok=True)
    C = 360
    for name in names:
        asset, variant = name.split('__')
        cells = []
        for lab, mode in PANELS:
            bpy.ops.wm.read_factory_settings(use_empty=True)
            ob = T.load_asset(asset, variant)
            if mode == 'factors':
                factors(ob, name)
            elif mode == 'small':
                factors(ob, name, keep_normal=False, tex_px=512)
            else:
                T.set_look(ob, mode)
            lo, hi = T.bounds(ob); size = hi - lo; h = float(max(size))
            # three-quarter view from the front-left, slightly above
            ctr = ((lo + hi) / 2).tolist()
            T.camera((ctr[0] - 0.95 * h, ctr[1] - 1.3 * h, ctr[2] + 0.55 * h), ctr, lens=50)
            if mode == 'flat':
                T.studio_world(1.0, (0.5, 0.5, 0.5))
            else:
                lights()
            T.cycles((C, C), 24, view='AgX')
            p = f'{tmp}/{name}_{mode}.png'
            T.render(p)
            cells.append((lab, Image.open(p).convert('RGB')))
        sheet = Image.new('RGB', (C * len(cells), C + 22), (30, 30, 30))
        d = ImageDraw.Draw(sheet)
        for i, (lab, im) in enumerate(cells):
            sheet.paste(im, (i * C, 22)); d.text((i * C + 6, 5), lab, fill=(255, 255, 255))
        d.text((C * len(cells) - 180, 5), name, fill=(255, 220, 0))
        sheet.save(os.path.join(out_dir, f'lookdev_{name}.jpg'), quality=88)
        print('wrote', name)


if __name__ == '__main__':
    main()
