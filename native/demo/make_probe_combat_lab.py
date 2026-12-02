#!/usr/bin/env python3
"""make_probe_combat_lab.py - writes Sunturn/Content/Sunturn/Data/probe_combat_lab.json, the rework's combat test
chapter (docs/handoff/briefs/rework_integration.md item 7; the integration's engineer B, 2026-12-01), from the compact
description below: blocks (the floor, the steps, the pit) become collision segments and engine-shape statics, and the
fight's data (foes, ground lamps, the plate door, the pogo chain, Lokum, the forge lamp, 05:17 Golge Bekcisi's arena, a
memory dungeon with its guardian and its Memory Bell) is written beside them.

  /opt/sunturn/venv/bin/python native/demo/make_probe_combat_lab.py [--check]
  (--check: compare with the committed file, exit 1 when it differs; make -C native/demo probe_combat_lab writes it)

A white test rig like probe_lab.json, never a chapter of the game (its looks are the lab's). Standard library only.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(REPO, 'Sunturn', 'Content', 'Sunturn', 'Data', 'probe_combat_lab.json')
LAB = os.path.join(REPO, 'Sunturn', 'Content', 'Sunturn', 'Data', 'probe_lab.json')

STONE = '#4B4741'
TOP = '#57554E'
LEDGE = '#6A655C'
DEPTH = 2.0

# ---- the street (x 0 - 124) and its memory dungeon (x 200 - 264), floors at y 0 ----
# a solid block: (x0, x1, top y, bottom y)
BLOCKS = [
    (0.0, 66.0, 0.0, -6.0),        # the street up to the pit
    (78.0, 124.0, 0.0, -6.0),      # beyond the pit
    (66.0, 78.0, -2.6, -6.0),      # the pit's floor
    (76.4, 78.0, -1.2, -2.6),      # a step out of the pit
    (200.0, 264.0, 0.0, -6.0),     # the dungeon's floor
]
# one-way ledges: (x0, x1, y)
LEDGES = [
    (47.0, 49.0, 1.4),             # the step up to the balcony (one-way: the street passes under it)
    (49.0, 61.0, 3.0),             # the balcony (the second storey)
]
# walls: (x, y0, y1)
WALLS = [
    (0.0, 0.0, 14.0), (124.0, 0.0, 14.0),
    (200.0, 0.0, 14.0), (264.0, 0.0, 14.0),
]


def r(v):
    return round(v, 4)


def collision():
    segs = []
    for x0, x1, top, bottom in BLOCKS:
        segs.append({'a': [r(x0), r(top)], 'b': [r(x1), r(top)], 'safe': True})
        segs.append({'a': [r(x0), r(bottom)], 'b': [r(x0), r(top)], 'kind': 'wall'})
        segs.append({'a': [r(x1), r(top)], 'b': [r(x1), r(bottom)], 'kind': 'wall'})
    for x, y0, y1 in WALLS:
        segs.append({'a': [r(x), r(y0)], 'b': [r(x), r(y1)], 'kind': 'wall'})
    one_way = [{'a': [r(x0), r(y)], 'b': [r(x1), r(y)], 'safe': True} for x0, x1, y in LEDGES]
    return {'plane_z': 0, 'segments': segs, 'one_way': one_way}


def statics():
    out = []
    for x0, x1, top, bottom in BLOCKS:
        cx = (x0 + x1) / 2.0
        out.append({'asset': 'shape_cube', 'pos': [r(cx), r(bottom), 0.2], 'scale': [r(x1 - x0), r(top - bottom - 0.01), DEPTH], 'tint': STONE})
        out.append({'asset': 'shape_cube', 'pos': [r(cx), r(top - 0.01), 0.2], 'scale': [r(x1 - x0), 0.01, DEPTH], 'tint': TOP})
    for x0, x1, y in LEDGES:
        out.append({'asset': 'shape_cube', 'pos': [r((x0 + x1) / 2.0), r(y - 0.16), 0.2], 'scale': [r(x1 - x0), 0.16, DEPTH], 'tint': LEDGE})
    for x, y0, y1 in WALLS:
        out.append({'asset': 'shape_cube', 'pos': [r(x), r(y0), 0.2], 'scale': [0.3, r(y1 - y0), DEPTH], 'tint': STONE})
    return out


def probe():
    lab = json.load(open(LAB, encoding='utf-8'))
    p = {}
    p['version'] = 1
    p['about'] = ("The combat test chapter of the rework (docs/handoff/briefs/rework_integration.md item 7; written by "
                  "native/demo/make_probe_combat_lab.py, the integration's engineer B, 2026-12-01): a white test rig, never a "
                  "chapter of the game. The street, x 0 - 124, two storeys (the floor at y 0, the balcony at 3.0 over x 49 - 61): "
                  "Lokum and the first lamps (lamp_start lit 18:30 at x 4, lamp_1 at 8: the first checkpoint), a crate (11), the "
                  "forge lamp (13, lit) and the townsperson (17), the seam houses (21: the memory dungeon; 30: a small room), a "
                  "moth and a beetle (24 - 32), a weight plate (34.5 - 35.5) that holds the plate door at 38 open while Lokum's "
                  "shell sits on it, a beetle behind it (39.5 - 43.5), lamp_2 (45), the step and the balcony (47 - 61) with a "
                  "crow and an elder moth over it, a crate (63), the pit (66 - 78, 2.6 m deep) with its pogo chain of four bulbs, "
                  "lamp_3 (81, lit: a forge lamp before the keeper), 05:17 Golge Bekcisi's arena (gates 86 and 114), the tower "
                  "lamp (120). The dungeon, x 200 - 264: its entry lamp (206), a turning gear platform (212), the Saatli "
                  "guardian's arena (220 - 248) and the Memory Bell (256: Kor Atilmasi; it wakes the Time Bridge over the pit). "
                  "Records played on it through the real loop: native/demo/test_play.cpp (combat_lab_*), "
                  "Content/Sunturn/Data/combat_lab_*_replay.txt.")
    p['demo'] = 'feel_lab'
    p['chapter'] = 1
    # the repair after the integration's review (finding 11): a test rig writes nothing to the owner's progress file (its
    # chapter I progress and gear are the rig's: the shell honours it for the whole session, SunturnProbeDemo.cpp LoadFeelLab)
    p['test_rig'] = True
    p['start_hour'] = 18.3
    p['texts'] = {
        'title': 'Savaş laboratuvarı — deneme bölümü',
        'title_en': 'Combat lab — a test chapter',
        'not_game': 'Bir deneme düzeneği; oyunun görüntüsü değildir.',
        'not_game_en': 'A test rig, not the look of the game.',
        'help': ['A / D koş · Boşluk zıpla (havada bir kez daha) · sol tık vur (W ile yukarı, havada S ile aşağı) · Sol Shift atıl',
                 'Sağ tık kapak · F basılı odaklan · R güneş hilali · Q Lokum · E konuş, gir, çal · Tab kitap · U atölye · Esc duraklat'],
        'help_en': 'A/D run · Space jump (once more in the air) · left click strike (with W up, in the air with S down) · Left Shift dash · '
                   'right click cap · hold F focus · R sun-crescent wave · Q Lokum · E talk, enter, ring · Tab book · U forge · Esc pause',
    }
    p['looks'] = lab['looks']
    p['look'] = lab['look']
    p['statics'] = statics()
    p['collision'] = collision()
    p['strike'] = {
        'about': 'the Memory Bell of the dungeon (a bell strike point: her strike or E rings it after its guardian falls); the '
                 'ground lamps are the combat block\'s (a lamp and its port 0.45 m up)',
        'start': [2.0, 0.0],
        'points': [{'id': 'memory_bell', 'kind': 'bell', 'at': [256.0, 2.2]}],
        'lamps': [],
        'living': [],
    }
    p['lab'] = {
        'about': 'the street\'s start and camera clamp; the camera of the rework (19 m, her 0.78 figure about 15 % of the screen)',
        'strip': {'start': [2.0, 0.0], 'camera_x': [10.0, 114.0], 'gate': [121.0, 0.0]},
        'camera': lab['lab']['camera'],
        'combat': True,
    }
    p['regions'] = [
        {'id': 'street', 'x': [0, 124], 'camera_x': [10, 114], 'look': 'street', 'entry': [2, 0]},
        {'id': 'dungeon', 'x': [200, 264], 'camera_x': [210, 254], 'look': 'memory', 'entry': [203, 0], 'door': [201.5, 0],
         'seam': 'seam_dungeon',
         'bell': {'point': 'memory_bell', 'ability': 'ember_dash', 'cores': 1, 'bridge': 'time_bridge'}},
    ]
    p['seams'] = [
        {'id': 'seam_dungeon', 'at': [21.0, 0.0], 'asset': 'pk_dio_ege', 'title': ['Saatçinin Evi', 'The Clockmaker’s House'],
         'hour_tag': ['18:47 · Akşam', '18:47 · Evening'], 'memory_title': ['Kurulmamış Saat', 'The Unwound Clock'],
         'secret': ['“Kapı aralandı: içeride saatler hâlâ dönüyor.”', '“The door parts: inside, the clocks still turn.”'],
         'dungeon': 'dungeon', 'reach': 1.5},
        {'id': 'seam_room', 'at': [30.0, 0.0], 'asset': 'pk_dio_ege', 'title': ['Fırın', 'The Bakery'],
         'hour_tag': ['05:17 · Sabah', '05:17 · Morning'], 'memory_title': ['İlk Ekmek', 'The First Loaf'],
         'secret': ['“Fırının kapısı aralandı.”', '“The oven door parts.”'], 'reach': 1.5},
    ]
    p['townsperson'] = {
        'asset': 'pk_npc_ege', 'x': 17.0, 'z': 0.85, 'name': ['Deneme Ustası', 'The Test Master'],
        'before': [['Atölye burada; kıvılcımı getir, asanı bileyelim.', 'The forge is here; bring sparks and we will hone your staff.'],
                   ['Güveler ışığı sever. Fenerlerini koru.', 'The moths love light. Guard your lamps.'],
                   ['Böceğin zırhı önünde; arkasından vur.', 'The beetle wears its armour in front; strike it from behind.']],
        'after': [['Kule yine çalıyor.', 'The tower rings again.'],
                  ['Gölge Bekçisi yattı; yol açık.', 'The Shadow Keeper is down; the way is open.']],
        'talk_range': 2.2,
    }
    p['combat'] = {
        'about': 'the fight\'s data (Shell/Demo/st_play.h read_probe_play): foes, breakables, the pogo chain, ground lamps, '
                 'the weight plate and its door, the Time Bridge (woken by the dungeon\'s bell), the turning platform, the '
                 'keeper\'s and the guardian\'s arenas, Lokum and his hour, the tower lamp; where the chapter teaches the dash '
                 'and the parry (teach: the help strip shows their lines there; presentation, not hashed)',
        'seed': 11,
        'lokum': {'at': [0.8, 0.0], 'lokum_hour': '18:30'},
        'ground_lamps': [
            {'id': 'lamp_start', 'x': 4.0, 'y': 0.0, 'lit': True, 'hour': '18:30'},
            {'id': 'lamp_1', 'x': 8.0, 'y': 0.0},
            {'id': 'lamp_forge', 'x': 13.0, 'y': 0.0, 'lit': True, 'hour': '18:30'},
            {'id': 'lamp_2', 'x': 45.0, 'y': 0.0},
            {'id': 'lamp_3', 'x': 81.0, 'y': 0.0, 'lit': True, 'hour': '18:30'},
            {'id': 'lamp_tower', 'x': 120.0, 'y': 0.0},
            {'id': 'lamp_d', 'x': 206.0, 'y': 0.0},
        ],
        'foes': [
            {'id': 'moth_1', 'kind': 'moth', 'at': [27.0, 2.4], 'hour': '05:17'},
            {'id': 'beetle_1', 'kind': 'beetle', 'at': [30.0, 0.0], 'patrol': [28.0, 32.0]},
            {'id': 'beetle_2', 'kind': 'beetle', 'at': [41.5, 0.0], 'patrol': [39.5, 43.5]},
            {'id': 'crow_1', 'kind': 'crow', 'at': [55.0, 5.4]},
            {'id': 'moth_elder', 'kind': 'moth', 'at': [58.0, 5.0], 'elder': True, 'fragment': True, 'hour': '05:17'},
        ],
        'breakables': [
            {'id': 'crate_1', 'kind': 'crate', 'at': [11.0, 0.0], 'loot': 4},
            {'id': 'crate_2', 'kind': 'crate', 'at': [63.0, 0.0], 'loot': 4},
        ],
        'bulbs': [
            {'id': 'bulb_1', 'at': [68.6, 1.7]},
            {'id': 'bulb_2', 'at': [71.3, 1.9]},
            {'id': 'bulb_3', 'at': [74.0, 1.9]},
            {'id': 'bulb_4', 'at': [76.6, 1.7]},
        ],
        'plates': [{'id': 'plate_1', 'min': [34.5, 0.0], 'max': [35.5, 0.1]}],
        'geometry': [
            {'id': 'plate_door', 'kind': 'door', 'a': [38.0, 0.0], 'b': [38.0, 7.0], 'plate': 'plate_1'},
            {'id': 'time_bridge', 'kind': 'bridge', 'a': [66.0, 0.0], 'b': [78.0, 0.0], 'safe': True},
        ],
        'platforms': [
            {'id': 'gear_wheel', 'a': [211.4, 2.0], 'b': [212.6, 2.0], 'path': 'circle', 'centre': [212.0, 3.4], 'period_steps': 600},
        ],
        'arena': {'keeper': 'golge_bekcisi', 'x0': 86.0, 'x1': 114.0, 'floor_y': 0.0, 'enter_x': 88.0, 'home': [106.0, 0.0]},
        'guardian': {'keeper': 'muhafiz_saatli', 'x0': 220.0, 'x1': 248.0, 'floor_y': 0.0, 'enter_x': 222.0, 'home': [240.0, 0.0]},
        'tower_lamp': 'lamp_tower',
        # the director's ruling (2026-12-01): the help strip teaches the dash by the second beetle's patrol, the parry
        # under the crow and in 05:17 Golge Bekcisi's arena
        'teach': [
            {'verb': 'dash', 'x': [36.0, 44.0]},
            {'verb': 'parry', 'x': [50.0, 62.0]},
            {'verb': 'parry', 'x': [86.0, 114.0]},
        ],
    }
    return p


def text():
    return json.dumps(probe(), ensure_ascii=False, indent=1) + '\n'


def main(argv):
    t = text()
    if '--check' in argv:
        with open(OUT, encoding='utf-8') as f:
            if f.read() != t:
                print('probe_combat_lab.json differs from what make_probe_combat_lab.py writes (make -C native/demo probe_combat_lab)')
                return 1
        print('probe_combat_lab.json: identical to what make_probe_combat_lab.py writes')
        return 0
    with open(OUT, 'w', encoding='utf-8') as f:
        f.write(t)
    print('wrote ' + OUT)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
