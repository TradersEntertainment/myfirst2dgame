"""Lays out previews/character/lokum/<id>/board.jpg from the parts lokum_board.py rendered (LOKUM.md 8.4).
Rows: turnaround; head, foreleg, rear, lantern; game size by day and by night (1:1 pixels around the pair, and
the 8x optical crop); a notes column with the B8 checklist results given in --notes (a JSON list of
[line, verdict, note]). Run: python compose_board.py <id> [--notes notes.json] [--title "..."]"""
import json, argparse
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[3]
ap = argparse.ArgumentParser()
ap.add_argument('id')
ap.add_argument('--notes')
ap.add_argument('--title', default=None)
a = ap.parse_args()
D = ROOT / 'previews/character/lokum' / a.id
meta = json.loads((D / 'board.json').read_text())
P = D / 'parts'
F = lambda s, k='ui': ImageFont.truetype(str(ROOT / 'pipeline/ui/fonts' / (k + '.ttf')), s)
W = 2400
BG, INK, MUTE = (24, 23, 22), (232, 228, 220), (160, 154, 144)
rows = []


def tr_num(v):
    """Turkish decimal comma."""
    return str(v).replace('.', ',')


def tr_pct(n):
    """'%84'ü', '%62'si', '%40'ı': the possessive suffix follows the last spoken word of the number."""
    n = int(n)
    if n % 10:
        suf = {1: 'i', 2: 'si', 3: 'ü', 4: 'ü', 5: 'i', 6: 'sı', 7: 'si', 8: 'i', 9: 'u'}[n % 10]
    elif n % 100:
        suf = {10: 'u', 20: 'si', 30: 'u', 40: 'ı', 50: 'si', 60: 'ı', 70: 'i', 80: 'i', 90: 'ı'}[n % 100]
    else:
        suf = 'ü' if n else 'ı'
    return "%%%d'%s" % (n, suf)


def tile(path, w, h):
    im = Image.open(path).convert('RGB')
    im.thumbnail((w, h), Image.LANCZOS)
    t = Image.new('RGB', (w, h), BG)
    t.paste(im, ((w - im.width) // 2, (h - im.height) // 2))
    return t


board = Image.new('RGB', (W, 3000), BG)
dr = ImageDraw.Draw(board)
y = 30
dr.text((40, y), a.title or f'{a.id} — kaplumbağa panosu / tortoise board', fill=INK, font=F(52, 'title'))
y += 70
dr.text((40, y), f"kabuk 0,38 m'ye ölçeklendi (dosyanın {tr_pct(round(100 * meta.get('carapace_front_fraction', 1)))} kabuk); "
                 f"toplam boy {tr_num(meta.get('total_length_m'))} m, ayakta yükseklik {tr_num(meta.get('standing_height_m'))} m; "
                 f"{meta.get('quality') or ('taslak kalite' if meta.get('draft') else 'tam kalite')}", fill=MUTE, font=F(28))
y += 50
# row 1: turnaround
order = ['yan', 'on34', 'on', 'arka34', 'arka', 'ust']
labels = {'yan': 'yan / side', 'on34': '¾ ön / ¾ front', 'on': 'ön / front', 'arka34': '¾ arka / ¾ back', 'arka': 'arka / back', 'ust': 'üst / top'}
tw, th = 390, 280
for i, k in enumerate(order):
    f = P / f'turn_{k}.jpg'
    if f.exists():
        board.paste(tile(f, tw, th), (40 + i * (tw + 2), y))
        dr.text((48 + i * (tw + 2), y + th - 34), labels[k], fill=INK, font=F(26))
y += th + 20
# row 2: close-ups and the lantern
closes = [('close_bas.jpg', 'baş ¾ / head ¾'), ('close_bas_yan.jpg', 'baş yan / head side'), ('close_onbacak.jpg', 'ön bacak / foreleg'),
          ('close_arka.jpg', 'arka, kuyruk üstü / rear, supracaudal'), ('lantern_34.jpg', 'fener (ham) / lantern as generated')]
cw = 470
for i, (fn, lab) in enumerate(closes):
    f = P / fn
    if f.exists():
        board.paste(tile(f, cw, cw), (40 + i * (cw + 2), y))
        dr.text((48 + i * (cw + 2), y + cw - 36), lab, fill=INK, font=F(26))
y += cw + 30
# row 3: game size, 1:1 pixels around the pair, and the 8x crops
dr.text((40, y), 'oyun boyutu (1080p, 117 px/m): 1:1 piksel — gündüz / gece; ve 8× optik yakın / game size at 1:1 pixels, day and night; 8× optical crop', fill=INK, font=F(30))
y += 46
x = 40
for hour, lab in (('noon', 'öğle / noon'), ('night', 'gece / night')):
    f = P / f'world_{hour}_full.jpg'
    if f.exists():
        im = Image.open(f).convert('RGB').crop((660, 550, 1060, 800))     # 400 x 250 native pixels around the pair
        board.paste(im, (x, y))
        dr.text((x + 8, y + 8), lab + ' 1:1', fill=INK, font=F(24))
        x += 402
for hour in ('noon', 'night'):
    f = P / f'world_{hour}_8x.jpg'
    if f.exists():
        board.paste(tile(f, 375, 250), (x, y))
        x += 377
y += 270
# row 4: the cover, blocked (kneeling stand-in pose, him side-on before her knee, night, lantern not yet lit)
fc, f3 = P / 'cover_night_full.jpg', P / 'cover_night_3x.jpg'
if fc.exists():
    dr.text((40, y), 'kapak blokajı (gece, fener henüz yanmadı; taslak Lale yalnız poz için) — 1080p 1:1 ve 3× / '
                     'the cover blocked (night, lantern not yet lit; the draft Lale for the pose only) — 1080p 1:1 and 3x',
            fill=INK, font=F(30))
    y += 46
    cv = meta.get('cover', {})
    lc = cv.get('lantern_centre_world')
    im = Image.open(fc).convert('RGB')
    box = (560, 470, 1200, 790)                         # 640 x 320 native pixels around the pair
    board.paste(im.crop(box), (40, y))
    if f3.exists():
        board.paste(tile(f3, 640, 480), (40 + 642, y))
    nx = 40 + 642 * 2 + 20
    for i, t in enumerate([f"kibrit, fener tepesinin {tr_num(cv.get('match_above_lantern_top_m'))} m üstünde",
                           f"match {cv.get('match_above_lantern_top_m')} m above the lantern top",
                           f"kaplumbağa dizine çarpmasın diye {tr_num(cv.get('tortoise_shift_from_match_x_m'))} m sağa itildi",
                           f"tortoise pushed {cv.get('tortoise_shift_from_match_x_m')} m right to clear her knee",
                           'poz taslak modelde tutmuyor (ayak IK 18-19 cm sapıyor)',
                           'the pose does not hold on the draft model (foot IK off 18-19 cm)']):
        dr.text((nx, y + 10 + i * 40), t, fill=MUTE if i % 2 else INK, font=F(26))
    y += 500
# notes
if a.notes:
    notes = json.loads(Path(a.notes).read_text())
    dr.text((40, y), 'B8 denetimi (bu model için) / the B8 checklist on this model', fill=INK, font=F(32))
    y += 50
    for line, verdict, note in notes:
        col = {'PASS': (150, 200, 140), 'FAIL': (230, 120, 100), 'N/A': MUTE, 'OPEN': (220, 190, 120), '?': (220, 190, 120)}.get(verdict, INK)
        dr.text((40, y), line, fill=INK, font=F(26))
        dr.text((520, y), verdict, fill=col, font=F(26))
        dr.text((640, y), note, fill=MUTE, font=F(26))
        y += 36
board = board.crop((0, 0, W, y + 30))
out = D / 'board.jpg'
board.save(out, quality=90)
print('wrote', out, board.size)
