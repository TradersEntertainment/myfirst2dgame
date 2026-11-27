"""PROVISIONAL storybook content (pipeline proof): a grass tuft (<= 120 triangles), a fan of
front-facing bent cards.

Each tuft owns a small 256 px masked atlas. Back cards take the cooler shadow row, front cards
the lit row, so a tuft has depth without any baked sky light.
"""
from cozykit import paint
from cozykit.foliage import tuft_cards
from cozykit.registry import asset

GRASS = {
    'a': dict(shade=('#365a34', '#5a7e3a', '#86984a'), lit=('#4f7a34', '#8aa646', '#c4c069'), n=30, cards=10,
              h=(0.2, 0.32), w=(0.16, 0.26)),
}


def grass_atlas(k, v, px=256):
    at = k.atlas('blades', px=px, masked=True)
    g = GRASS[v]
    for col in range(4):
        for row, cols in ((0, g['shade']), (1, g['lit'])):
            at.add('c%d%d' % (row, col), (col / 4, 0.5 - row * 0.5, (col + 1) / 4, 1.0 - row * 0.5), paint.grass_card,
                   seed=100 + col * 7 + row + ord(v), cols=cols, n=g['n'] + col * 3, height=(0.5, 0.97))
    return at


def fan(k, at, g, n_cards, rows=(0, 1), seed=0):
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
    return tuft_cards(k.id, cards)


def _grass(k, v):
    at = grass_atlas(k, v)
    k.material('foliage', at, rough=0.78)
    return k.merge([fan(k, at, GRASS[v], GRASS[v]['cards'], seed=1)], sink=0.03)


@asset('cmn_grass_tuft_a', category='tuft', layer='play', sway='tuft', tags=['grass', 'meadow', 'provisional'])
def grass_tuft_a(k):
    return _grass(k, 'a')
