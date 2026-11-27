# SUNTURN · GÜNDÖNDÜ — Game Bible

> *"Dedem kasabanın saatini kurardı."*
> — "My grandfather wound the town's clock."
> (The game's first line. Its last: *"Bu sabah ben kurdum."* — "This morning, I did.")

This document is the creative source of truth. If something here conflicts with code or data,
the bible wins unless the creative director (the main session) says otherwise. Story, tone and look
follow the director's brief `docs/design/DIRECTION_V2.md`; the mechanic is specified in
`docs/design/MECHANIC.md`, the v1 puzzles in `docs/design/CHAPTERS_V2.md`.

**Originality rule (hard):** Sunturn is an original game. Never copy characters, names, levels,
UI or specific scenes from any existing game, film or book. Real-world places and monuments are
inspiration; we stylise them and never use trademarks or real people.

---

## 1. Pitch

An atmospheric 2.5D journey about time, loss and letting go. A woman comes home to a small Aegean
town the night after her grandfather's funeral. The tower clock he wound every day has stopped at
05:17. Over his workshop door the lantern he lit at sunset on his last evening is still burning,
and in its light it is still his evening.

**Ateş, yakıldığı saati unutmaz.** Fire does not forget the hour it was lit. Lale turns the
sky of each place with his astrolabe, as he did; but every flame keeps the hour of its fire, and
whatever its light touches lives by that hour. A taper lit at his lantern carries his evening. An
old tortoise with a candle on his shell carries whatever hour she kindles for him. Lamps left
burning keep their hours, so one street can hold four times of day at once.

No enemies. No timers. No fail states. A game about time in which time is never against you.

### Pillars
1. **The light speaks.** A hushed world whose colour belongs to the light. Fire carries time:
   the most beautiful thing the player does is pass an hour from one flame to another.
2. **A real place at a real hour.** Worn stone, timber, brass and wool; people and animals who
   keep their routines. An hour is what a place *does* at that hour.
3. **Kind puzzles.** One clear idea per puzzle, readable in the scene, solvable by watching.
   Wrong hours are harmless and always show something true.
4. **A real journey.** Each chapter is a different place, hour, person and way of living with
   time. Arriving somewhere new must feel like opening a new page of an old notebook.
5. **Quiet storytelling.** No dialogue trees and no icons over heads. Staging, light, gesture and
   sound; a few lines of the notebook.

---

## 2. Characters

### Lale (player)
- Thirty-one. Raised by her grandfather; left at eighteen, angry at a man who knew what time it
  was everywhere and never had any for her; did not come back while he lived. She follows his
  notebook to pay twelve debts and, though she would not say so, to learn who he was to others.
- Travelling clothes, a wool coat or a light linen jacket by climate, a tulip-red scarf (her
  name is the tulip), a canvas bag, his brass astrolabe at her hip, his matchbox in her pocket.
  Naturalistic proportions; emotion is in posture.

### Lokum (companion)
- Grandfather's tortoise since he was a boy, older than Lale's mother. A real animal: slow,
  stubborn, unsentimental, there. About 38 cm long, worn honey-and-olive shell.
- A small brass **candle lantern** is strapped to his shell so he can be found in the garden after
  dark, as the gardens of the Tulip Era were lit by candles on the backs of tortoises. That candle
  is the game's hearth: Lale strikes it with a match or kindles it through a lens, and every taper
  and lamp in the journey takes its hour from him or from a fire that did.
- Walking, his flame burns low and its light is small; when he settles somewhere, the flame
  stands up and its light opens wide. The **glass** of his lantern shows the colour of his
  flame's hour.
- **Abilities:** fits through low gaps; heavy enough for pressure plates and plugging holes;
  carries a flame where Lale cannot (gaps, a lighthouse hoist). He looks at what matters and,
  if she is stuck, plods toward it: animal attention, never knowledge.

### Dede (grandfather)
- The town's *muvakkit*, the man who set the tower clock by the sun and every watch in town by the
  tower. Never seen alive; present through his notebook (*Saatler Kitabı*, the Book of Hours),
  his recorded voice reading its pages, his lantern, and the people in twelve places who knew him.

### People of the places
Each chapter is a short story about **one person, one hour, one way of living with time**: a
balloon pilot (I), a shaduf farmer and his grandson (IV), a lamplighter and a street of
neighbours (IX), a monk keeping vigil (X), a lighthouse keeper who still lights a lantern for a
boat (XII). They murmur, unsubtitled, as overheard speech; they gesture. Animals carry a lot of
the life: cats everywhere, a rooster, pigeons, swallows, ibises, snow monkeys, a hedgehog.

---

## 3. The signature mechanic: the hour in the light

- **The sky.** From chapter I on, Lale raises the astrolabe and **turns the place's sky** within
  the chapter's *time arc* (e.g. 04:45–07:15). Sun and moon move, shadows sweep; sky, fog, stars,
  people's routines and animals all follow. Time is an environment parameter, not a rewind: Lale,
  Lokum, carried things and progress are untouched.
- **A flame keeps the hour it was lit in.** Kindled three ways: a **match** gives it the sky's hour
  of that moment; a flame lit **from another flame** takes that flame's hour (when two burning
  flames meet, the younger gives); a flame kindled **through a lens** takes the lens's hour. The
  hour never changes while it burns. Holding an hour needs no special mode: turn the sky to it,
  kindle Lokum, turn the sky away.
- **What the light touches lives by that hour.** In a flame's pool of light, things that belong to
  the place (flowers, cats, people at their windows, clocks, laundry, snow, fog) behave as at the
  flame's hour. Hour-light only ever adds light and changes routines; it never makes darkness. It
  stops at walls. Things that count time (an incense ember) stand still in a kept light.
- **The look:** a pool of light with dust turning in it, in the colour of the hour, "glints, not a
  globe". No dome, no edge. The first cue is always that the same things behave differently inside
  and outside the light.
- **The lenses are hours you can kindle.** Each chapter ends when its mechanism is set and the
  sky turned to the place's hour; the first light of that hour is caught in one of twelve glass
  lenses on the astrolabe rim. From then on that lens is a burning-glass of its hour: the only way
  to bring an hour that a later place's sky cannot reach.
- **The rim.** While the astrolabe is raised, a thin brass arc shows the sun or moon on the
  chapter's arc, inside a faint ring of the whole day with the twelve lens sockets. A small flame
  mark shows the hour of Lokum's candle: when the sky turns, the sun moves and the flame mark
  stays. No numbers are needed to solve anything.

---

## 4. Core loop and controls

Arrive (title card) → walk and look → 2–3 puzzles that teach the place → the mechanism set and the
sky at the place's hour → the light is caught → a line in the notebook → the map draws the next
leg.

| Action | Keyboard | Gamepad |
|---|---|---|
| Walk | A / D or ← / → | Left stick |
| Hurry | Shift | RT |
| Hop | Space | A |
| Interact / pick up / use | E | X |
| Kindle Lokum's candle (at him, within 2 m): a match, or with the astrolabe raised the chosen light | E (tap) | X (tap) |
| Pass a flame (holding a taper or a pole, at Lokum or a lamp) | E | X |
| Put a flame out (blow, snuff, pinch) | E (hold) | X (hold) |
| Lokum: come / go to a paw mark | Q | Y |
| Up / down (stairs, doors, boats) | W / S or ↑ / ↓ | Left stick up/down |
| Raise astrolabe (hold) + turn the sky | Tab (hold) + A/D or mouse wheel | LT (hold) + stick, or LB/RB |
| Astrolabe raised: choose the sky or a lens to kindle with | W / S | stick or D-pad up/down |
| Notebook | J | Back/View |
| Pause | Esc | Start |
| Debug overlay / quality / reload data | F1 / F2 / F5 | — |

Movement is on a **rail graph**: a main path with side branches (stairs, doors, piers, rides).
There is no falling and no death. Rides (balloon, boat, bucket lift) are short authored set pieces.

**Hints:** Lokum looks at the next relevant thing; after a while he cranes toward it, and if Lale
is still stuck he plods over to it and back. The notebook's page for the place shows grandfather's
sketch, with a small lantern painted in the colour of the hour it needs.

---

## 5. The dial — twelve hours around the world

The full game is twelve chapters, one per hour on the astrolabe, plus prologue and finale.
**v1 ships the chapters marked ★**; the others appear on the dial as "yet to come". Each caught
lens is a **portable hour**.

| # | Hour | Place (inspiration) | Timekeeper / mechanism | Palette | Its lens kindles |
|---|---|---|---|---|---|
| P ★ | 05:17 (stopped) | **Saatli** — Aegean hill town (fictional) | the stopped town clock; grandfather's lantern (18:47) | pre-dawn blue, one honey lantern | — |
| I ★ | 06:05 dawn | **Kapadokya**, Türkiye — Valley of Balloons | rooster, dawn calm, first ray | lavender to peach rock | **Şafak / Dawn**: early work, morning glories, frost, breakfast smoke |
| II | 08 morning | Samarkand — the Astronomer's Garden | meridian arc, tile stars | turquoise, cobalt, apricot | — |
| III | 10 | Jaipur — the Shadow Garden | giant sundial, stepwell | pink sandstone, marigold | — |
| IV ★ | 12 noon | **Nil**, Egypt — Temple of the Noon Sun | obelisk, water clock, mirror relay | sand gold, lapis, palm green | **Öğle / Noon**: laundry out, windows open, snow slumps, fog clears |
| V | 14 | Aegean island — Tower of the Winds | eight winds, windmills | white, sea blue | — |
| VI | 16 | Kenya — the Standing Stones | animal rhythms, pillar shadows | amber, acacia, dusty violet | — |
| VII | 18 golden hour | Andes — the Hitching Post of the Sun | terraces, sun stone | gold, cloud white | — |
| VIII | 19 sunset | Yucatán — the Serpent of Light | stepped pyramid light | coral, jungle green | — |
| IX ★ | 20 blue hour | **Prag**, Czechia — the Orloj | astronomical clock, gears, gas lamps | deep blue, amber windows, copper | **Mavi Saat / Blue Hour**: homecoming, gas valves open, boats turn for the pier |
| X ★ | 22 evening | **Japonya** — the Snow Temple | incense clock, great bell | indigo snow, vermilion | **Akşam / Evening**: windows go dark, halls close |
| XI | 23 night | Polynesia — the Star Compass | rising stars, canoe | teal lagoon, starfield | — |
| XII ★ | 00 midnight | **Kuzey**, Arctic Norway — the North Light | tide, lighthouse lens, aurora | navy, aurora green | **Gece Yarısı / Midnight**: deep sleep, hedgehogs out, night flowers open |
| F ★ | 05:17 → sunrise | Saatli again | the clock is wound again | first sunrise | — |

Story note for v1: grandfather's notebook says *"Beş ışık saati yürütmeye yeter; kalanı onu doğru
tutar."* — five lights are enough to start the clock, the rest keep it true. So v1 has a real
ending and the remaining seven chapters extend the journey later.

---

## 6. v1 chapter briefs

Lengths are along the main path. Walking speed 2.4 m/s, hurry 4.6 m/s. Full puzzle detail:
`docs/design/CHAPTERS_V2.md`; chapter designers expand these into scene files and keep the puzzle
logic and the hour rules.

### P — Saatli, "Duran Saat" (The Stopped Clock) · 05:17, the sky cannot be turned · ~160 m
- **Look:** steep cobbled street of lime-washed houses with timber bay windows, vine pergolas, a
  fountain, a covered simit cart, a great plane tree, the clock tower stopped at 5:17. Before
  dawn: blue, asleep, alive (cats, a snore, a moth at an electric street lamp, the baker kneading).
  Grandfather's lantern over the workshop door is the only open flame, the only honey light.
- **Puzzles:** *Wake Lokum* — the matchbox on the sill; a match gives his candle a plain 05:17
  flame, and nothing changes. ★ *The cat's supper* — under grandfather's lantern the shop clock's
  sun sinks into the sea at 6:47, the four-o'clocks are open, a neighbour waters her geraniums at
  her window. A taper lit there carries his evening; passed to Lokum and set down by the pots, it
  sends the cat to her supper and frees the key. *Under the stairs* — send Lokum through the
  cupboard gap. *The clock room* — the astrolabe on the pedestal; the journey begins.

### I — Kapadokya, "Balonların Vadisi" (Valley of Balloons) · arc 04:45–07:15 · hour 06:05 · ~260 m
- **Look:** fairy chimneys, rock-cut houses, pigeon lofts, vineyards, kilns, kilims on lines, a
  launch field, cold mist; the rock turns from lavender to peach.
- **Puzzles:** *The rooster* — corn to the perch, turn to first light; he crows and the pilot
  wakes. *The burner* — Lale strikes Lokum's candle under the sky she wants; a taper carries it to
  the burner; when she turns the sky on, his flame keeps its hour. ★ *The calm* — the windsock is
  still only before dawn, the pilot will fly only in daylight, and the sky gives one or the other:
  a lavender flame left by the sock, or a dawn flame left by the pilot's bench, gives both.
- **Set piece:** the balloon rises among dozens; the first ray hits the astrolabe → lens **Dawn**.

### IV — Nil, "Öğle Güneşi Tapınağı" (Temple of the Noon Sun) · arc 10:00–14:00 · hour 12:00 · ~280 m
- **Look:** a river village of mudbrick and palms, shadufs, papyrus, feluccas; across the river a
  pylon gate, an obelisk and water clock, a dark columned hall.
- **Puzzles:** *The ferry* — turn back to mid-morning: the boatman is awake, the sail fills.
  ★ *The dawn shaduf* — the old farmer waters his field only at dawn, and no noon sky reaches dawn;
  the Dawn lens does. Lokum, kindled with it and set on the channel's leak, plugs the hole and
  brings morning to the farmer, who gets up from lunch and works the shaduf. *The light relay* —
  mirrors, the noon sun, the golden disc.
- **Set piece:** the beam ignites the gold, the hall fills with light → lens **Noon**.

### IX — Prag, "Orloj" (The Astronomical Clock) · arc 18:30–21:30 · hour 20:00 · ~260 m
- **Look:** a cobbled lane of old houses, a stone bridge with gas lamps, swans, a tram, the square
  with the astronomical clock. Gold sky to deep blue.
- **Puzzles:** *The lamplighter* — the bridge lamps' clock valves catch only a dusk flame, and the
  flame remembers: a pole lit before dusk is refused even after the sky is turned. Lamps left
  burning keep their hour and show the door code. ★ *The Street of Four Hours* — four identical
  houses, three lamps: dawn for the baker, noon for the seamstress, late evening for the
  clockmaker, the real evening for the puppeteer. Neighbours who share a street and never an hour
  are at their windows together once, and the basket passes the golden rooster down to Lale.
  *The gear train* — gears on pegs, Lokum in the treadwheel.
- **Set piece:** at 20:00 the clock strikes and the figures parade → lens **Blue Hour**.

### X — Japonya, "Kar Tapınağı" (The Snow Temple) · arc 20:00–23:30 · hour 22:00 · ~250 m
- **Look:** a snowy village of thatched farmhouses, cedars, stone lanterns, a steaming stream and
  hot spring with snow monkeys, a bell pavilion, the hall with an incense clock. Falling snow.
- **Puzzles:** *The monkeys' trade* — yuzu into the pool, the incense box back. ★ *The stone
  lanterns* — lit with a noon flame, a lantern slumps the snow at its foot and shows a carved mark.
  ★ *Incense and bell* — the ember counts an hour of sky and the bell strikes itself when it ends;
  the monk lets her light it only while the hall is open, and by the sky's hour that is too early
  for the moon in the window. Hold the ember still in Lokum's light, or hold the doors open in a
  kept dusk.
- **Set piece:** the bell rolls down the valley, snow slides from roofs, the moon comes out →
  lens **Evening**.

### XII — Kuzey, "Kuzey Feneri" (The North Light) · arc 22:30–01:30 · hour 00:00 · ~270 m
- **Look:** a fjord village of red cabins on stilts, drying racks, a pier, a lighthouse on a
  skerry over a causeway; aurora growing toward midnight.
- **Puzzles:** *The tide* — turn to low tide and cross. *The lamp* — hoist Lokum up the tower; he
  lights the great lamp himself; wipe the lens, set the rhythm. ★ *The lost boat* — the beam throws
  its lamp's hour across the water and the fog answers to it. The keeper on the pier lights her
  lantern every evening at 20:00 for a boat that never came back; lit from her fire, the beam
  clears a blue lane and tonight's lost boat turns for home. Not the one she waits for.
- **Set piece:** the aurora's curtain sinks through the beam → lens **Midnight**.

### F — Saatli, "Gündöndü" (finale) · 05:17, then the whole day · ~120 m
- ★ *The five lamps* — grandfather's never-hung festival lamps, each corner waiting for its hour
  and each lamp asking a different tool (a lens, his pole, a fire from his own lantern, Lokum
  through a gap): the town holds six hours at once.
- *Gündöndü* — then, and only then, Lale puts his lantern out. The sky of Saatli turns for the
  first time; each lamp closes as the sky reaches its hour; at the first sunrise she winds the
  clock herself and it runs. *"Bu sabah ben kurdum."* Free play over the day, then the credits.

---

## 7. Presentation

### UI (an instrument, never cluttered)
- **No persistent HUD.** The screen is the picture. Thin brass, engraved lines, one serif.
- **Title card** on arrival: roman numeral · place name · the hour; fades after 5 s. Bilingual
  (TR/EN), one language at a time.
- **Prompts:** a small key/button glyph above the thing, only in range. Over Lokum's lantern the
  kindle prompt shows a match, or a tiny lens in its hour's colour.
- **The astrolabe:** the brass arc with sun or moon; the faint 24-hour rim with the lens sockets;
  Lokum's flame mark at his flame's hour; a small brass selector for the sky or a lens.
- **Kindling:** Lale kneels; a match flares or the lens slides out of the rim and catches; the
  flame bows to a bead and blooms in its new colour; the glass changes; the pool opens and the
  things in it answer one by one, nearest first.
- **Notebook** (J): the map, grandfather's pages and sketches, Lale's lines, the lenses with their
  hours. **Pause:** continue, language, quality, sound, quit. All drawn from one draw list.
- Fonts cover Turkish fully (ğ ş ı İ ö ü ç).

### Audio
- Each chapter: one instrumental theme with regional colour, ambience that follows the hour,
  positional loops (river, fire, fountain), a small foley set.
- **The sound of an hour-light:** each hour colour has its own voice (dawn chorus, cicadas,
  swallows and far gulls, the evening city, crickets and far tea glasses, night hush). Walking
  into a pool walks Lale into another hour's sound; kindling fades the old voice out and the new
  one in. Each lens has one glass note (Dawn C6, Noon D6, Blue Hour E6, Evening G6, Midnight A6).
- Signature sounds: the astrolabe's ratchet while turning; the match strike and the candle
  catching; the "light caught" glass swell; the hometown clock's tick, absent in the prologue,
  back at the end.

### Tone words
Quiet, luminous, humane. Melancholy without gloom; consolation without sweetness; dry,
observational humour. Never spooky, never frantic, never cute.
