# SUNTURN · GÜNDÖNDÜ — Game Bible

> *"Dedem kasabanın saatini kurardı. O gidince saat durdu. Defterinde on iki yer işaretliydi;
> her birinde günün bir saati saklıydı."*
> — "Grandpa kept the town's time. When he left, the clock stopped. Twelve places were marked
> in his notebook; each of them kept one hour of the day."

This document is the creative source of truth. If something here conflicts with code or data,
the bible wins unless the creative director (the main session) says otherwise.

**Originality rule (hard):** Sunturn is an original game. Never copy characters, names, levels,
UI or specific scenes from any existing game or film. Real-world places and monuments are
inspiration; we stylise them and never use trademarks or real people.

---

## 1. Pitch

A cozy 2.5D side-scrolling walking adventure. A girl and an old tortoise travel the world to
gather **the twelve hours of light** and restart the great clock of their home town. Every
place they visit is somewhere people have kept time by sun, water, fire, bells or stars — and
in every place the girl can gently **turn the sky** with her grandfather's astrolabe, sliding
the hour back and forth to make shadows move, lamps wake, tides fall and roosters crow.

No enemies. No timers. No fail states. A game about time in which time is never against you.

### Pillars
1. **Light is the hero.** Every scene is built around a readable key light, glowing practical
   lights and deep atmosphere. Turning time is the most beautiful thing the player can do.
2. **Handmade miniature world.** Chunky, rounded, slightly wonky; dense with small lived-in
   props. It should feel like a diorama a patient grandfather built.
3. **Kind puzzles.** One clear idea per puzzle, readable in the scene, solvable by watching.
   Always a diegetic hint available (Lokum looks at / walks toward what matters).
4. **A real journey.** Each chapter is a different continent, hour, palette, instrument and
   mechanism. Arriving somewhere new must feel like opening a new page of a picture book.
5. **Quiet storytelling.** Almost no text. Pictograms, gestures, short lines in the journal.

---

## 2. Characters

### Lale (player)
- 12 years old. Curious, careful, hums when idle. Apprentice of her grandfather, the town
  timekeeper (*muvakkit*).
- **Silhouette:** wide-brim straw sun hat with a marigold ribbon; indigo poncho/cape with a
  cream geometric border; terracotta trousers; brown boots; a wooden frame pack with a bedroll
  and a small copper kettle; the brass astrolabe hangs at her hip; one thick dark braid with a
  red tie. Warm olive skin, dot eyes, blush cheeks. Height 1.25 m, head ≈ 1/3.3 of height.
- **Cold variant** (snow / arctic chapters): mustard knitted ear-flap cap instead of straw hat,
  cream scarf, mittens. Same poncho.
- She is a *puppet* made of rigid rounded parts (see TECH_SPEC §Puppets) — joints are visible
  ball joints by design; secondary motion on braid, poncho hem, hat brim, kettle.

### Lokum (companion)
- Grandpa's old tortoise ("Lokum" = Turkish delight). ~38 cm long. Honey/olive scutes, wrinkly
  neck, big gentle eyes. A tiny brass **candle lantern** is strapped on top of his shell with a
  leather belt and a little bell. The candle is a real warm light source.
- Slow but determined. Hides in his shell when startled, cranes his neck toward interesting
  things (this is the hint system). Rides in Lale's pack basket when she runs far ahead.
- **Abilities:** fits through low gaps; is heavy enough for pressure plates and plugging holes;
  carries the flame (many puzzles need fire — Lale lights a taper from his candle); attracts
  moths/fireflies at night.

### Dede (grandfather)
- Never seen alive; present through his notebook sketches, his handwriting, a photograph, and
  the things he left with friends around the world. Each chapter's local helper knew him.

### Local helpers (one per chapter)
Simple puppet NPCs with 2–3 looping behaviours. They speak in **picture bubbles** (icons), never
long text. Examples: the balloonist, the boatman, the lamplighter, the bell monk, the lighthouse
keeper. Animals carry a lot of the charm: cats everywhere, a rooster, pigeons, a donkey, ibises,
swans, snow monkeys, reindeer, puffins.

---

## 3. The astrolabe (signature mechanic)

- From Chapter I on, the player can raise the astrolabe and **turn the hour** smoothly within
  the chapter's *time arc* (e.g. 04:45–07:15). The sun and moon move, shadows sweep, sky colour,
  fog, stars, exposure and practical lights all respond continuously.
- Time is an **environment parameter**, not a rewind: Lale, Lokum, carried items and puzzle
  progress are unaffected. Things that are *of the place* follow the hour: flowers, animals,
  people's routines, wind, tides, lamps, shadows, sunbeams.
- Each chapter ends when a mechanism is set correctly **and** the sky is turned to the chapter's
  hour: a ray of that hour's light is caught in one of twelve glass lenses on the astrolabe rim.
- While turning: a thin arc UI shows the sun/moon position along the chapter's arc, with small
  ticks for hours. No numbers are required to solve puzzles; everything is readable in-world.

---

## 4. Core loop and controls

Arrive (title card) → stroll and look → 2–3 small puzzles that teach the place's mechanism →
finale alignment (mechanism + hour) → the light is caught → Lale paints a postcard into the
journal → the journal map draws a dotted line to the next place.

| Action | Keyboard | Gamepad |
|---|---|---|
| Walk | A / D or ← / → | Left stick |
| Hurry | Shift | RT |
| Hop | Space | A |
| Interact / pick up / use | E | X |
| Lokum: come / go there | Q | Y |
| Up / down (stairs, doors, boats) | W / S or ↑ / ↓ | Left stick up/down |
| Raise astrolabe (hold) + turn | Tab (hold) + A/D or mouse wheel | LT (hold) + stick, or LB/RB |
| Journal | J | Back/View |
| Pause | Esc | Start |
| Debug overlay / quality / reload data | F1 / F2 / F5 | — |

Movement is on a **rail graph**: a main path with side branches (stairs, doors, piers, rides).
There is no falling, no death. Rides (balloon, boat, bucket lift) are short authored set pieces.

**Hints:** Lokum looks at the next relevant thing. After 45 s without progress he walks toward
it. The journal page of the chapter shows grandpa's sketch of the mechanism.

---

## 5. The dial — twelve hours around the world

The full game is twelve chapters, one per hour-mark on the astrolabe, plus prologue and finale.
**v1 ships the chapters marked ★**; the others appear on the dial as "yet to come".

| # | Hour | Place (inspiration) | Timekeeper / mechanism | Palette |
|---|---|---|---|---|
| P ★ | 05:17 (stuck) | **Saatli** — Aegean hill town (fictional) | the stopped town clock | pre-dawn blue, warm windows |
| I ★ | 06 dawn | **Kapadokya**, Türkiye — Valley of Balloons | rooster, dawn calm, first ray | peach rock, lavender shade, pastel balloons |
| II | 08 morning | Samarkand, Uzbekistan — the Astronomer's Garden | meridian arc, tile star patterns | turquoise, cobalt, apricot |
| III | 10 | Jaipur, India — the Shadow Garden | giant sundial, stepwell | pink sandstone, marigold, peacock |
| IV ★ | 12 noon | **Nil**, Egypt — Temple of the Noon Sun | obelisk, water clock, mirror relay | sand gold, lapis, palm green |
| V | 14 | Aegean island, Greece — Tower of the Winds | eight winds, windmills | white, sea blue, bougainvillea |
| VI | 16 | Kenya savanna — the Standing Stones | animal rhythms, pillar shadows | amber, acacia green, dusty violet |
| VII | 18 golden hour | Andes, Peru — the Hitching Post of the Sun | terraces, llamas, sun stone | gold, cloud white, deep green |
| VIII | 19 sunset | Yucatán, Mexico — the Serpent of Light | stepped pyramid light-serpent | coral, jungle green, marigold |
| IX ★ | 20 blue hour | **Prag**, Czechia — the Orloj | astronomical clock, gears, gas lamps | deep blue, amber windows, copper green |
| X ★ | 22 evening | **Japonya** — the Snow Temple | incense clock, great bell | indigo snow, vermilion, paper-lantern gold |
| XI | 23 night | Polynesia — the Star Compass | wayfinding by rising stars, canoe | teal lagoon, starfield, torch orange |
| XII ★ | 00 midnight | **Kuzey**, Arctic Norway — the North Light | tide, lighthouse lens, aurora | navy, aurora green/violet, cabin red |
| F ★ | 05:17 → sunrise | Saatli again | the clock runs | sunrise gold, festival bunting |

Story note for v1: grandpa's notebook says *"Beş ışık saati yürütmeye yeter; kalanı onu doğru
tutar."* — five lights are enough to start the clock, the rest keep it true. So v1 has a real
ending and the remaining seven chapters extend the journey later.

---

## 6. v1 chapter briefs

Lengths are along the main path. Walking speed 2.4 m/s, hurry 4.6 m/s.
Each brief lists **beats** (left → right), **puzzles**, **set piece**, and **life** (ambient charm).
Chapter designers expand these into full scene files; they may add detail but must keep the
puzzle ideas and the hour logic.

### P — Saatli, "Duran Saat" (The Stopped Clock) · 05:17, time cannot be turned · ~160 m
- **Look:** steep cobbled street of stone houses with wooden bay windows, vine pergolas, a
  public fountain, a covered simit cart, a huge plane tree in the square, the clock tower with
  hands frozen at 5:17. Pre-dawn blue with a few warm windows. Cats on every wall.
- **Beats:** Lale's doorstep → street → fountain → square → workshop door (tower base) →
  workshop interior (cut-away room) → tower stairs → clock room → town gate.
- **Puzzles (tutorial):**
  1. *Key under the pot.* Workshop door is locked. Three flowerpots by the door; a cat sits on
     the right one. Offer the cat a fish from the fountain basin (pick up → use) → it moves →
     key. *Teaches: interact, carry, use.*
  2. *Wake Lokum.* In the workshop Lokum sleeps in a basket. Find matches on the desk, light his
     shell candle → he wakes, stretches, follows. *Teaches: Lokum, flame.*
  3. *Under the stairs.* The tower stair gate is latched from inside a low cupboard gap. Send
     Lokum through (Q at the paw mark) → latch opens. *Teaches: sending Lokum.*
  4. *The clock room.* Place the astrolabe on the brass pedestal → twelve empty lenses glow,
     grandpa's notebook opens to the map. *Reward: the journey begins.*
- **Life:** cats that turn their heads, a moth circling a street lamp, laundry, a snoring
  window, distant sea line.

### I — Kapadokya, "Balonların Vadisi" (Valley of Balloons) · arc 04:45–07:15 · hour 06:05 · ~260 m
- **Look:** fairy chimneys, rock-cut houses with painted doors, pigeon lofts, vineyard rows,
  pottery kilns and stacked pots, kilims on lines, a launch field with wicker baskets, cold mist
  in the valley, a distant volcano silhouette. Dawn turns the rock from lavender to peach.
- **Puzzles:**
  1. *The rooster.* The balloonist snores inside a rock house and only wakes at cock-crow. The
     rooster is off his perch, pecking far away. Carry corn to the perch → rooster returns →
     **turn time to first light** → he crows → balloonist wakes and walks to the field.
     *Teaches: astrolabe; creatures follow the hour.*
  2. *The burner.* The launch pad gate is latched from inside; a low rock tunnel leads in →
     send Lokum. The burner needs flame → light a taper from Lokum's candle → burner roars,
     the envelope inflates in three stages.
  3. *The calm.* The wind sock is stiff before ~05:50 and after ~06:40; the pilot will not fly.
     Free two anchor ropes (one is pinned under a pottery cart — push it) and turn time into the
     calm window → climb in.
- **Set piece:** balloon ride over the valley among dozens of rising balloons; at the apex the
  sun crests the ridge and the first ray hits the astrolabe → lens **Dawn**.
- **Life:** pigeons that scatter and resettle, tea glasses steaming on a tray, a potter at the
  wheel, a horse, drying apricots, blue nazar beads.

### IV — Nil, "Öğle Güneşi Tapınağı" (Temple of the Noon Sun) · arc 10:00–14:00 · hour 12:00 · ~280 m
- **Look:** river village of mudbrick and palms, a shaduf (counterweighted water lifter),
  papyrus, ibises, white-sailed feluccas; across the river an avenue of statues, a pylon gate,
  a forecourt with a tall obelisk and a water clock, a dark columned hall, a small sanctuary.
- **Puzzles:**
  1. *The ferry.* The boatman naps under a palm from late morning; the breeze dies at noon.
     Turn time back to mid-morning → he is awake and the sail fills → ride across.
     *Teaches: people keep hours too.*
  2. *The water clock.* The temple door is counterweighted by a water vessel. Work the shaduf
     to fill the channel; the vessel leaks through a hole → Lokum sits on it. Door opens.
  3. *The light relay.* Inside, three bronze mirrors on pivots. A sunbeam enters through a high
     slit and its angle depends on the hour. Rotate the mirrors (discrete steps) and turn time
     to noon so the beam runs mirror → mirror → mirror → the golden disc in the sanctuary.
- **Set piece:** the beam ignites the gold, the hall fills with bounced warm light, dust motes
  shine, painted columns reveal their colours → lens **Noon**.
- **Life:** a donkey, a scarab rolling its ball, temple cats, lotus pond, heat shimmer.

### IX — Prag, "Orloj" (The Astronomical Clock) · arc 18:30–21:30 · hour 20:00 · ~260 m
- **Look:** cobbled lane of pastel gothic/baroque houses with red roofs, a stone bridge with
  statues and gas lamps over a river with swans, a little tram, a bakery, a marionette shop, the
  old square with the astronomical clock tower. Sky goes from gold to deep blue.
- **Puzzles:**
  1. *The lamplighter.* The old lamplighter's knees are bad. Take his pole; lamps only catch
     once it is dusk enough. Each lit lamp reveals a house sign (sun, moon, star, key …) — the
     order is the code for the clock tower door.
  2. *The marionette shop.* The clock's golden rooster figure is in the puppeteer's window.
     He trades it for help: hang three marionettes on the right hooks (match by size/shadow).
  3. *The gear train.* Inside the clock: place three loose gears on the right pegs to connect
     the drive to the hands; Lokum plods in a small treadwheel to wind the weight.
- **Set piece:** at 20:00 the clock strikes — figures parade in the windows, the rooster crows,
  the astronomical dial glows → lens **Blue Hour**.
- **Life:** swans, a busker's music box, bakery steam, a cat in the marionette window.

### X — Japonya, "Kar Tapınağı" (The Snow Temple) · arc 20:00–23:30 · hour 22:00 · ~250 m
- **Look:** a snowy mountain village of steep thatched farmhouses with glowing windows,
  snow-laden cedars, stone lanterns, a vermilion arched bridge over a steaming stream, a hot
  spring with snow monkeys, bamboo bent under snow, a temple gate, a bell pavilion with a great
  bronze bell and a hanging log, the hall with an incense clock. Soft falling snow.
  (Not a tunnel of gates.)
- **Puzzles:**
  1. *The monkeys' trade.* The snow monkeys in the hot spring have taken the incense box. Shake
     the yuzu tree so fruit drops and floats into the pool → they hand the box over.
  2. *The stone lanterns.* Five stone lanterns along the temple steps. Light them with a taper
     from Lokum's candle; each lit lantern melts a patch of snow and reveals a carved mark —
     together they give the order of the three incense seals.
  3. *Incense and bell.* Lay the seals in order on the incense clock and light it. As time is
     turned forward the ember crawls along the track; small chimes drop at each mark. At the
     last mark, pull back the log and strike the great bell.
- **Set piece:** the bell's ring rolls down the valley, snow slides from roofs, the moon comes
  out and every window answers → lens **Evening**.
- **Life:** monkeys with towels on their heads, a tanuki statue, breath clouds, icicles.

### XII — Kuzey, "Kuzey Feneri" (The North Light) · arc 22:30–01:30 · hour 00:00 · ~270 m
- **Look:** an arctic fjord village — red fishermen's cabins on stilts, cod drying racks, a
  wooden pier, rowing boats, snowy peaks, a lighthouse on a skerry reached by a causeway.
  Reindeer, sleeping puffins, a whale's back in the fjord. Aurora overhead grows toward midnight.
- **Puzzles:**
  1. *The tide.* The causeway is under water except at low tide. Turn time to low tide and cross.
  2. *The lamp.* The lighthouse lamp is dark. Lokum cannot climb the tower — crank him up in the
     bucket lift. Light the lamp from his candle; wipe the lens; set the shutter rhythm from the
     keeper's chart (long–short–short).
  3. *The lost boat.* A fishing boat is lost in the fog bank. Aim the beam (rotate the lens) to
     lead it home, then turn time to midnight.
- **Set piece:** at midnight the aurora's curtain crosses the lighthouse beam and pours colour
  into the astrolabe → lens **Midnight**.
- **Life:** puffins, a cat in a cabin window, steam from a sauna hut, creaking boats.

### F — Saatli, "Gündöndü" (finale) · full day arc unlocked · ~120 m
- Return through the gate, climb the tower, set the astrolabe into the clock. The player may now
  turn a whole day freely: the clock runs, bells ring, the town wakes — shutters open, the simit
  seller pushes his cart, children run, bunting unfurls, cats stretch in the first sun.
- Credits roll over the postcards collected in the journal.

---

## 7. Presentation

### UI (minimal, never cluttered)
- **No persistent HUD.** The screen is the picture.
- **Title card** on arrival: roman numeral · place name · the hour, in an elegant serif with wide
  letter-spacing; fades after 5 s. Bilingual (TR/EN) — one language at a time.
- **Prompts:** small round key/button glyph + pictogram above the thing, only when in range.
- **Astrolabe arc:** appears while the astrolabe is raised: a thin brass arc with sun/moon.
- **Picture bubbles** for NPCs; **journal** (J): map with dotted route, grandpa's sketches,
  collected postcards, the twelve lenses.
- **Pause menu:** continue, language, quality, sound, quit. All drawn from one draw-list.
- Fonts: an elegant serif for titles, a friendly humanist sans for UI, a handwriting face for
  the journal. All must cover Turkish (ğ ş ı İ ö ü ç).

### Audio
- Each chapter: one instrumental theme with regional colour (never pastiche-heavy, always warm
  and slow), 2–4 ambience layers that follow the hour (dawn chorus → day bustle → crickets),
  positional loops (river, fire, fountain), and a small foley set.
- Signature sounds: the astrolabe's soft ratchet-and-chime while turning; Lokum's tiny bell;
  the "light caught" glass-harmonica swell; the hometown clock's tick, which is absent in the
  prologue and returns in the finale.
- Tuned bell/chime notes (synthesised, exact pitch) for all musical puzzles.

### Tone words
Warm, patient, curious, tender, a little funny. Never spooky, never frantic, never sarcastic.
