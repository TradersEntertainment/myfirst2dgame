"""Prepare the blind test set (round 1) and its answer key.

Copies the seven final stills, unlabelled, to /tmp/sunturn-hourlight-blind/round1/1.jpg..7.jpg in
the order T3, T0d, T1, T4, T0n, T2, T5, and writes the key to
/tmp/sunturn-hourlight-blind/round1_key.json (outside the blind folder).
"""
import json
import os
import shutil

PREV = '/home/user/myfirst2dgame/previews/_explore/hour_light'
ROOT = '/tmp/sunturn-hourlight-blind'
ORDER = ['T3', 'T0d', 'T1', 'T4', 'T0n', 'T2', 'T5']

KEY = {
    'T0d': dict(sky_time_class='midday', part_at_other_time=False, parts=[],
                note='Control. Lokum sits at the middle cottage with a flame lit at the sky hour (quiet pool): '
                     'nothing differs between the three cottages.'),
    'T1': dict(sky_time_class='midday', part_at_other_time=True,
               parts=[dict(part='the middle cottage (its yard, door, window, window box, stovepipe)', time_class='morning',
                           brought_by="the tortoise's candle lantern (Lokum, sitting in front of the middle cottage)",
                           evidence='window lit, morning glories open, frost on the grass, breakfast smoke, cat sitting at the door, no laundry')]),
    'T2': dict(sky_time_class='midday', part_at_other_time=True,
               parts=[dict(part='the right-hand cottage', time_class='morning',
                           brought_by='the lamp by its door (lit from the tortoise\'s dawn flame); the tortoise is now walking with the girl',
                           evidence='window lit, morning glories open, frost, smoke, cat at the door'),
                      dict(part='a small spot around the tortoise beside the girl (left-centre, on the path)', time_class='morning',
                           brought_by="the tortoise's lantern (small walking pool; nothing of the place inside it)",
                           evidence='only motes / light; no object changes', minor=True)]),
    'T0n': dict(sky_time_class='evening', part_at_other_time=False, parts=[],
                note='Control at the blue hour (20:00). Lokum lit at the sky hour (quiet): no difference between cottages.'),
    'T3': dict(sky_time_class='evening', part_at_other_time=True,
               parts=[dict(part='the middle cottage', time_class='midday',
                           brought_by="the tortoise's candle lantern in front of the middle cottage",
                           evidence='window dark, laundry hanging out, cat sprawled belly-up in the "sun", evening flowers shut, no smoke')]),
    'T4': dict(sky_time_class='evening', part_at_other_time=True,
               parts=[dict(part='the left-hand cottage', time_class='morning',
                           brought_by='the lamp by its door',
                           evidence='morning glories open, frost, cat sitting at the door, evening flowers shut'),
                      dict(part='the middle cottage', time_class='midday',
                           brought_by="the tortoise's candle lantern",
                           evidence='window dark, laundry out, cat sprawled, evening flowers shut, no smoke'),
                      dict(part='the right-hand cottage', time_class='evening (same as the sky)', brought_by='nothing (the sky)',
                           evidence='window lit, cat eating, evening flowers open, smoke')]),
    'T5': dict(sky_time_class='evening', part_at_other_time=True,
               parts=[dict(part='the middle cottage, except the flower pot to the right of the low stone wall', time_class='midday',
                           brought_by="the tortoise's candle lantern; the low wall shades the pot, which stays in the evening (open flowers)",
                           evidence='window dark, laundry out, cat sprawled, no smoke, the clump left of the wall shut while the pot '
                                    'behind the wall (in its shadow) has its evening flowers open')]),
}


def main():
    blind = os.path.join(ROOT, 'round1')
    if os.path.isdir(blind):
        shutil.rmtree(blind)
    os.makedirs(blind)
    key = {'order': ORDER, 'question': 'CORE_DELTA 6.5 Q1-Q3',
           'treatment': 'recommended (pipeline/_explore/hour_light/recommended.json), all cue layers, Cycles 1600x900',
           'data_fixes': 'laundry tested at its near post (X+1.55, 1.8, 2.0); T5 wall z band 1.3-2.6; figure at the window 05:00-08:30',
           'time_classes': 'morning / midday / evening / night; the sky hour is 12:00 (midday) or 20:00 (evening, blue hour)',
           'pictures': {}}
    for i, fr in enumerate(ORDER, start=1):
        src = os.path.join(PREV, f'final_{fr}.jpg')
        shutil.copyfile(src, os.path.join(blind, f'{i}.jpg'))
        key['pictures'][str(i)] = dict(frame=fr, **KEY[fr])
    with open(os.path.join(ROOT, 'round1_key.json'), 'w') as f:
        json.dump(key, f, indent=1, ensure_ascii=False)
    print(sorted(os.listdir(blind)))


if __name__ == '__main__':
    main()
