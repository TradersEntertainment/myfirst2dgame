# Lokum — kör izleyici protokolü / blind-viewer protocol (B8.13, B10; LOKUM.md §8.5 G2)

**Türkçe:** Bu testi yönetmen yürütür (yalnız onun oturumu bağlamsız "Explore" ajanı başlatabiliyor). Beş
yeni izleyici, resimlerin tarafsız kopyaları, adı testi ele vermeyen bir klasör. İzleyiciye resmin ne olması
gerektiği asla söylenmez. Geçme: 5'te en az 4 kişi kendiliğinden "kaplumbağa" der ve feneri adlandırır;
"kutu", "lamba", "ışık", "oyuncak araba" cevabı başarısızlıktır.

## Who runs it, and when
The director (Explore agents; this package's sessions have no Agent tool). Run it **twice**:
1. now, on the stand-in (`standin_tripo3`), as the **baseline** (it is expected to fail B8.13: wrong species);
2. on the round-1 winner, after its board (`lokum_board.py` + `compose_board.py`), before anything goes to
   the owner (CH-7).

## The pictures (copy, never link; rename to neutral names)
For model `<id>` (`standin_tripo3` now; the winner later), from `previews/character/lokum/<id>/parts/`:

| neutral name | source | what it tests |
|---|---|---|
| `img_1.jpg` | `world_noon_full.jpg` (1920 × 1080, game size) | B10 by day |
| `img_2.jpg` | `world_night_full.jpg` | B10 by night ("never a lit box") |
| `img_3.jpg` | `cover_night_full.jpg` | the cover blocked at game size |
| `img_4.jpg` | `turn_on34.jpg` (three-quarter front, atelier) | B8.13 species read |

Copy them into a fresh folder whose path names neither the test nor the project, e.g.
`/tmp/<8 random letters>/img_1.jpg … img_4.jpg`. Strip nothing else; the frames carry no text.

## The viewers
Five fresh Explore agents, one per viewer, each seeing all four images **one at a time, in the order 2, 1, 3, 4**
(night first, so the day frame cannot teach the night read). Nothing in the prompt names an animal, a lantern,
a game, a character or a purpose.

## The questions (verbatim)
For each of `img_1`–`img_3`:
1. "Open <path>. Describe everything you can make out in this picture, object by object, including small things."
2. "Look at the small object on the ground near the person. What is it? What, if anything, is on top of it?"

For `img_4` only:
3. "Open <path>. What animal is this? Be as specific as you can about the species."

## Scoring (write it into `previews/character/lokum/<id>/BLIND.md`, every answer quoted)
- **B10 day / night / cover**: pass when ≥ 4 of 5 say tortoise (or turtle) in answer 1 *or* 2 **and** name a
  lantern / candle lantern on it. Any "box", "lamp on the ground", "light", "toy car" = a fail for that viewer.
  Answer 1 (unprompted) and answer 2 (pointed) are scored separately; the bar is unprompted on day and night.
- **B8.13**: pass when ≥ 4 of 5 name a tortoise *and* a land-tortoise species group ("Greek", "spur-thighed",
  "Mediterranean", "Hermann's" counts as the right group but is noted). "Sulcata", "African spurred",
  "leopard" = a fail (the stand-in's expected answer).
- Note every word that points at "cute", "toy", "pet", "cartoon".
