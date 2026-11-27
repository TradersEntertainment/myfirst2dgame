"""Composite the evaluation pictures into previews/_explore/tripo_eval/.
usage: python -I make_previews.py"""
import os
from PIL import Image, ImageDraw

R = '/tmp/sunturn-tripo-eval2/render'
W_ = '/tmp/sunturn-tripo-eval2/work'
OUT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'previews', '_explore', 'tripo_eval'))


def stack(items, width, caption=None, cols=1):
    """items: [(path, label)] laid out in `cols` columns, each scaled to width/cols."""
    cw = width // cols
    cells = []
    for p, lab in items:
        im = Image.open(p).convert('RGB')
        im = im.resize((cw, int(im.height * cw / im.width)), Image.LANCZOS)
        cells.append((im, lab))
    rows = [cells[i:i + cols] for i in range(0, len(cells), cols)]
    H = sum(max(c[0].height for c in r) + 24 for r in rows) + (34 if caption else 0)
    sheet = Image.new('RGB', (width, H), (28, 28, 30)); d = ImageDraw.Draw(sheet)
    y = 0
    for r in rows:
        for i, (im, lab) in enumerate(r):
            d.text((i * cw + 8, y + 6), lab, fill=(255, 230, 150))
            sheet.paste(im, (i * cw, y + 24))
        y += max(c[0].height for c in r) + 24
    if caption:
        d.text((8, y + 10), caption, fill=(230, 230, 230))
    return sheet


def save(sheet, name):
    p = os.path.join(OUT, name); sheet.save(p, quality=86); print(p, sheet.size)


Image.open(f'{R}/all_game.png').convert('RGB').save(os.path.join(OUT, 'overview_game_camera.jpg'), quality=88)
print('overview_game_camera.jpg')
if os.path.exists(f'{R}/all_night_game.png'):
    items = [(f'{R}/all_night_game.png', 'night, game camera: lantern, window and Lokum\'s candle lit (style-B moods)')]
    if os.path.exists(f'{R}/all_night_close_l.png'):
        items.append((f'{R}/all_night_close_l.png', 'night, closer: donkeys and tortoises under the lantern post'))
    save(stack(items, 1280), 'night_practicals.jpg')
save(stack([(f'{R}/all_game.png', 'game camera (16 m), dawn: each raw Tripo model stands next to its ingested contract file (raw on the left of each pair)'),
            (f'{R}/all_close_l.png', 'donkey: raw HD 48k (left) | ingested 3.9k, 512 px, factors + baked AO (right); tortoises at the right edge'),
            (f'{R}/all_close_m.png', 'roosters: raw Smart Mesh | ingested from Smart Mesh | ingested from HD (both 3.9k); cats at the right'),
            (f'{R}/all_close_r.png', 'fountain: raw HD 47k, full maps (left) | ingested 10.8k, 1024 px, opaque + opaque_metal, baked AO (right)')],
           1280, 'ingested files: pipeline/_explore/tripo_eval/ingested/*.glb (storybook profile, all pass cozykit.validate)'),
     'ingested_overview.jpg')
save(stack([(f'{R}/stage_game_dawn.png', 'HD models, full maps (2048 base / ORM with baked AO / normal), neutral stage, quiet dawn, game camera 16 m'),
            (f'{R}/stage_close_small.png', 'closer: HD tortoise (text) | HD tortoise (image) | HD rooster | HD cat'),
            (f'{R}/stage_close_large.png', 'closer: HD donkey, the small animals, HD fountain'),
            (f'{R}/stage_close_chimney.png', 'closer: HD fairy-chimney house (9 m)'),
            (f'{R}/stage_game_night.png', 'night: moon 0.12 + two warm practicals (by the tortoises, by the fountain)'),
            (f'{R}/stage_texres.png', 'texture size at 2.2 m: tortoise and donkey 2048 px (left) vs 1024 px (right)')],
           1280, 'no toy assets, no matte pass: the models as Tripo made them, re-imported from the contract files'),
     'hd_neutral_stage.jpg')
for part in ('a', 'b'):
    p = f'{W_}/lookdev_all_{part}.jpg'
    if os.path.exists(p):
        Image.open(p).save(os.path.join(OUT, f'maps_lookdev_{part}.jpg'), quality=86)
Image.open(f'{W_}/orient.jpg').save(os.path.join(OUT, 'facing_as_delivered.jpg'), quality=86)
print('done')

# set 2 (new direction), raw models as generated, neutral pre-dawn stage
if os.path.exists(f'{R}/set2_game.png'):
    save(stack([(f'{R}/set2_game.png', 'set 2 (pipeline/_explore/tripo_test2), as generated, true size, quiet pre-dawn, game camera 16 m'),
                (f'{R}/set2_close_people.png', 'closer: woman 1.68 m (Tripo HD 77k), street cat, tortoise with lantern, astrolabe; flower pots behind'),
                (f'{R}/set2_close_wall.png', 'closer: workshop door with clock sign, wall lantern, wall fountain (on our lime-washed stand-in wall)'),
                (f'{R}/set2_night.png', 'night: moon 0.12 + one warm light in the wall lantern')],
               1280, 'no clean-up, no ingest: Tripo HD v3.1, standard 2K textures, full maps'),
         'set2_neutral_stage.jpg')
    Image.open(f'{W_}/orient2.jpg').save(os.path.join(OUT, 'set2_facing_as_delivered.jpg'), quality=86)
