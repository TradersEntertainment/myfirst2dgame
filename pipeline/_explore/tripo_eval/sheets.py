"""Contact sheets from the scene_eval renders: previews/_explore/tripo_eval/<asset>_sheet.jpg
usage: python -I sheets.py"""
import os
from PIL import Image, ImageDraw

R = '/tmp/sunturn-tripo-eval2/render'
OUT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'previews', '_explore', 'tripo_eval'))

SHEETS = {
    'tortoise': ([('tortoise_game', 'game camera (16 m), dawn'), ('tortoise_close', 'closer, left to right')],
                 'ours (Lokum) | HD text as-is | HD text matte | Smart Mesh as-is | Smart Mesh matte | image-to-3D as-is | image-to-3D matte'),
    'rooster': ([('rooster_game', 'game camera (16 m), dawn'), ('rooster_close', 'closer')],
                'Lale for scale | HD text as-is | HD text matte | Smart Mesh as-is | Smart Mesh matte (no rooster of ours)'),
    'cat_loaf': ([('cat_loaf_game', 'game camera (16 m), dawn'), ('cat_loaf_close', 'closer')],
                 'ours on the crate | on the path: HD text as-is | HD text matte | Smart Mesh as-is | Smart Mesh matte'),
    'donkey': ([('donkey_game', 'game camera (16 m), dawn'), ('donkey_close_l', 'closer, left pair: matte'), ('donkey_close_r', 'closer, right pair: as-is')],
               'left to right: HD matte | Smart Mesh matte | (Lale) | HD as-is | Smart Mesh as-is. Scaled to 1.1 m at the shoulder.'),
    'chimney_house': ([('chimney_as_game', 'game camera, as generated (left HD behind the cottage, right Smart Mesh)'),
                       ('chimney_mat_game', 'game camera, matte pass'), ('chimney_as_close_r', 'closer: Smart Mesh as-is next to our chimney')],
                      'both 9 m tall in the near layer (y = 7.5 m); ours (mushroom-topped, 6.2 m) stands between them'),
}

W = 960
for asset, (shots, caption) in SHEETS.items():
    ims = [(Image.open(f'{R}/{n}.png').convert('RGB'), lab) for n, lab in shots]
    H = sum(im.height + 24 for im, _ in ims) + 30
    sheet = Image.new('RGB', (W, H), (28, 28, 30))
    d = ImageDraw.Draw(sheet)
    y = 0
    for im, lab in ims:
        d.text((8, y + 6), lab, fill=(255, 230, 150))
        sheet.paste(im.resize((W, int(im.height * W / im.width))), (0, y + 24))
        y += im.height + 24
    d.text((8, y + 8), caption, fill=(230, 230, 230))
    p = os.path.join(OUT, f'{asset}_sheet.jpg')
    sheet.save(p, quality=86)
    print(p, sheet.size)
