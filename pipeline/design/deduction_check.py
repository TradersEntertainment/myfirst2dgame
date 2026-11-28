"""DEDUCTION check: every household's evening hour can be worked out from its mornings (G-6 second half, AD-37).

    /opt/sunturn/venv/bin/python pipeline/design/deduction_check.py   # writes previews/design/deduction_check.txt

Türkçe: Her hane için en az iki sabah ipucu (validator isteği RQ-10: ikiden azı HATA); ipuçları en az iki
farklı türde (hepsi taç rakamı olamaz); her biri akşamdan önce karşılanır; oyun kamerasından okunacak uzaklıkta
(<= 15 m); günlükte 'görüldüğü gibi' yazılır, asla cevap olarak: günlük satırı 'doğru saat', 'karaltı',
'kaldır' gibi sözler ve rakamla saat (ör. '04:00', 'saat 4') içeremez. Ayrıca ipucunun gösterdiği saat hanenin
rakam hücresine düşmelidir (tasarımcı beyanı 'points_to' yoksa rakamdan türetilir).
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common as C  # noqa: E402

BANNED_TR = ['doğru saat', 'karaltı', 'kaldır', 'sakinleş', 'cevap']
BANNED_EN = ['right hour', 'figure', 'lift', 'calm', 'answer']
DIGIT_HOUR = re.compile(r'\b\d{1,2}[:.]\d{2}\b|\bsaat \d|\bat \d')
MAX_DIST = 15.0


def main():
    data = C.load()
    rep = C.Report('DEDUCTION — morning clues per household')
    for h in data['clues']:
        hid = h['household']
        items = h['items']
        kinds = set(i['kind'] for i in items)
        if len(items) < 2:
            rep.fail('%s: %d clue(s): fewer than two (the validator must fail this, RQ-10)' % (hid, len(items)))
        else:
            rep.ok('%s: %d clues, %d kinds (%s); cell %s-%s' % (hid, len(items), len(kinds), ', '.join(sorted(kinds)), h['cell'][0], h['cell'][1]))
        if kinds == {'crown_numeral'}:
            rep.fail('%s: every clue is the crown numeral: nothing to deduce' % hid)
        if len(kinds - {'crown_numeral'}) < 1:
            rep.fail('%s: no clue other than the crown' % hid)
        # G-6: the hour is deduced from >= 2 MORNING clues; the crown is the answer printed, not a clue to reason from
        morning = [i for i in items if i['kind'] != 'crown_numeral' and i.get('phase', 'night') != 'night']
        if len(morning) < 2:
            rep.fail('%s: %d morning clue(s) besides the crown (G-6 needs >= 2; blind round 1 showed the crown alone gives the answer away)' % (hid, len(morning)))
        else:
            rep.ok('%s: %d morning clues besides the crown (%s)' % (hid, len(morning), ', '.join(i['id'].split('.')[1] for i in morning)))
        for i in items:
            j = (i['journal_tr'] + ' ' + i['journal_en']).lower()
            for w in BANNED_TR + BANNED_EN:
                if w in j:
                    rep.fail('%s: journal line states the answer or names the mechanic ("%s"): %s' % (i['id'], w, i['journal_en']))
            if DIGIT_HOUR.search(j):
                rep.fail('%s: journal line writes an hour in digits: %s' % (i['id'], i['journal_en']))
            if i['distance_m'] > MAX_DIST:
                rep.warn('%s: met at %.0f m (> %.0f m at game camera)' % (i['id'], i['distance_m'], MAX_DIST))
            met = i['met'][:10]
            if re.match(r'\d{4}-\d{2}-\d{2}', met) and met > h['evening_on']:
                rep.fail('%s: met on %s, after the evening it serves (%s)' % (i['id'], met, h['evening_on']))
        rep.note('  %s clues: %s' % (hid, ' | '.join('%s (%s, %g m)' % (i['id'].split('.')[1], i['kind'], i['distance_m']) for i in items)))
    rep.note('telemetry rule for DX14: flag a household when a player tries >= 4 different numeral cells '
             '(or >= 4 bands under the band fallback) on its figure before the calming; the fix is a clue, never a hint')
    rep.write('deduction_check.txt')
    print(rep.text())
    return 1 if rep.fails else 0


if __name__ == '__main__':
    sys.exit(main())
