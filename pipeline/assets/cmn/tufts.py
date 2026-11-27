"""PROVISIONAL storybook content (pipeline proof; the storybook look was retired on 2026-11-27).
Grass and flower tufts (<= 120 triangles each): fans of front-facing bent cards.

Each tuft owns a small 256 px masked atlas. Back cards take the cooler shadow row, front cards
the lit row, so a tuft has depth without any baked sky light. Flower heads are big and round on
purpose (STYLE_DECISION graft 2: A's meadow dressing reads at play distance).
"""
from cozykit import paint
from cozykit.foliage import tuft_cards
from cozykit.registry import asset

GRASS = {
    'a': dict(shade=('#365a34', '#5a7e3a', '#86984a'), lit=('#4f7a34', '#8aa646', '#c4c069'), n=30, cards=10,
              h=(0.2, 0.32), w=(0.16, 0.26)),
    'b': dict(shade=('#3c5c38', '#6a8440', '#9aa456'), lit=('#5a8038', '#a2b452', '#d8d27a'), n=22, cards=9,
              h=(0.3, 0.46), w=(0.14, 0.22)),
    'c': dict(shade=('#2e5038', '#4a6e3c', '#6a8a44'), lit=('#3f6c34', '#6e9440', '#a2b450'), n=38, cards=12,
              h=(0.18, 0.28), w=(0.2, 0.3)),
}


def grass_atlas(k, v, px=256):
    at = k.atlas('blades', px=px, masked=True)
    g = GRASS[v]
    for col in range(4):
        for row, cols in ((0, g['shade']), (1, g['lit'])):
            at.add('c%d%d' % (row, col), (col / 4, 0.5 - row * 0.5, (col + 1) / 4, 1.0 - row * 0.5), paint.grass_card,
                   seed=100 + col * 7 + row + ord(v), cols=cols, n=g['n'] + col * 3, height=(0.5, 0.97))
    return at


def fan(k, at, g, n_cards, rows=(0, 1), seed=0, flower_regions=(), n_flowers=0, fh=(0.3, 0.42)):
    rng = k.rng(seed)
    cards = []
    for i in range(n_cards):
        t = (i + 0.5) / n_cards
        back = i % 3 == 0
        row = rows[0] if back else rows[-1]
        col = rng.randrange(4)
        cards.append(dict(pos=(rng.gauss(0, 0.06), (0.05 if back else -0.02) + rng.uniform(-0.03, 0.03), 0.0),
                          w=rng.uniform(*g['w']), h=rng.uniform(*g['h']) * (1.12 if back else 1.0),
                          yaw=(t - 0.5) * 1.9 + rng.uniform(-0.15, 0.15), lean=rng.uniform(-0.05, 0.12),
                          bend=rng.uniform(0.05, 0.3), region=at.uv('c%d%d' % (row, col), inset=0.01), segs=2))
    for j in range(n_flowers):
        cards.append(dict(pos=(rng.gauss(0, 0.07), -0.05 - 0.02 * j, 0.0), w=rng.uniform(0.2, 0.26),
                          h=rng.uniform(*fh), yaw=rng.uniform(-0.7, 0.7), lean=rng.uniform(0.0, 0.1), bend=0.05,
                          region=flower_regions[j % len(flower_regions)], segs=2))
    return tuft_cards(k.id, cards)


def _grass(k, v):
    at = grass_atlas(k, v)
    k.material('foliage', at, rough=0.78)
    return k.merge([fan(k, at, GRASS[v], GRASS[v]['cards'], seed=1)], sink=0.03)


@asset('cmn_grass_tuft_a', category='tuft', layer='play', sway='tuft', tags=['grass', 'meadow', 'provisional'])
def grass_tuft_a(k):
    return _grass(k, 'a')


@asset('cmn_grass_tuft_b', category='tuft', layer='play', sway='tuft', tags=['grass', 'meadow', 'tall', 'provisional'])
def grass_tuft_b(k):
    return _grass(k, 'b')


@asset('cmn_grass_tuft_c', category='tuft', layer='play', sway='tuft', tags=['grass', 'meadow', 'lush', 'provisional'])
def grass_tuft_c(k):
    return _grass(k, 'c')


FLOWERS = {
    'a': dict(petals=('#f6eedb', '#efe4cc'), centre='#e8a630', grass='a'),       # daisies
    'b': dict(petals=('#f0a23a', '#e8823a'), centre='#9a4a2a', grass='b'),       # marigolds
    'c': dict(petals=('#b8a0dc', '#e8a0b4'), centre='#f2d46a', grass='c'),       # lavender + pink
}


def _flowers(k, v):
    f = FLOWERS[v]
    g = GRASS[f['grass']]
    at = k.atlas('plants', px=256, masked=True)
    for col in range(2):
        at.add('g%d' % col, (col * 0.25, 0.5, col * 0.25 + 0.25, 1.0), paint.grass_card, seed=200 + col + ord(v),
               cols=g['shade'], n=24, height=(0.45, 0.9))
        at.add('h%d' % col, (col * 0.25, 0.0, col * 0.25 + 0.25, 0.5), paint.grass_card, seed=210 + col + ord(v),
               cols=g['lit'], n=24, height=(0.45, 0.9))
    for j in range(2):
        at.add('f%d' % j, (0.5 + j * 0.25, 0.0, 0.75 + j * 0.25, 1.0), paint.flower_card, seed=300 + j + ord(v),
               petals=f['petals'][j:] + f['petals'][:j], centre=f['centre'], heads=3, head_r=0.075,
               stem_h=(0.5, 0.8))
    k.material('foliage', at, rough=0.75)
    rng = k.rng(3)
    cards = []
    for i in range(7):
        back = i % 2 == 0
        reg = at.uv(('g%d' if back else 'h%d') % (i % 2), inset=0.01)
        cards.append(dict(pos=(rng.gauss(0, 0.07), 0.05 if back else 0.0, 0.0), w=rng.uniform(0.15, 0.22),
                          h=rng.uniform(0.16, 0.26), yaw=(i / 6 - 0.5) * 1.8, lean=0.05, bend=0.2, region=reg))
    for j in range(3):
        reg = at.uv('f%d' % (j % 2), inset=0.0)
        cards.append(dict(pos=(-0.09 + j * 0.09 + rng.uniform(-0.02, 0.02), -0.04 + rng.uniform(-0.02, 0.02), 0.0),
                          w=rng.uniform(0.18, 0.22), h=rng.uniform(0.3, 0.36), yaw=(j / 2 - 0.5) * 1.2,
                          lean=rng.uniform(0.02, 0.12), bend=0.04, region=reg))
    return k.merge([tuft_cards(k.id, cards)], sink=0.03)


@asset('cmn_flower_tuft_a', category='tuft', layer='play', sway='tuft', tags=['flower', 'meadow', 'white', 'provisional'])
def flower_tuft_a(k):
    return _flowers(k, 'a')


@asset('cmn_flower_tuft_b', category='tuft', layer='play', sway='tuft', tags=['flower', 'meadow', 'orange', 'provisional'])
def flower_tuft_b(k):
    return _flowers(k, 'b')


@asset('cmn_flower_tuft_c', category='tuft', layer='play', sway='tuft', tags=['flower', 'meadow', 'lavender', 'provisional'])
def flower_tuft_c(k):
    return _flowers(k, 'c')
