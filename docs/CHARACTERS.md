# GÜNDÖNDÜ · SUNTURN — People and creatures

Rewritten 2026-11-27 from `docs/design/DIRECTION_V2.md` (binding) and `docs/GAME_BIBLE.md`. Supersedes the
old puppet sheets entirely. Technical contract: characters are **skinned meshes posed by the core through
joint transforms** (`DIRECTOR_NOTES.md` §3); rigid parts remain only for mechanisms (Lokum's lantern, a
shaduf, a pole). Proportions are naturalistic (about seven and a half heads for adults); faces are real and
small in frame; emotion is in posture and hands. Colours are the low-chroma world palette; saturation
belongs to light and fire.

Rules for every person:
- **Clothes are worn by a life.** Every garment has a place where it is worn thin, mended or stained by the
  work the person does, and the chapter's art pass draws it there.
- **Hands are the face.** At game distance the hands are what a player reads; every person's hand
  business is designed.
- **They acknowledge Lale without a word:** each sheet says how.
- **One gesture to remember** per person, designed as a clip of its own.
- **Murmurs** are recorded by native speakers in the person's language, ordinary speech at overheard
  volume, never subtitled.
- **No costume clichés:** no fezzes, belly-dance silks, pharaoh headdresses, kimono-as-costume, horned
  helmets, yellow sou'westers, red-cheeked peasants. People of the late twentieth century in the clothes
  their region and trade actually wore.

---

## Lale — the player

**Age 31 · 1.68 m · slim, a little stooped at the shoulders from bending over beds.**
- **Face:** Aegean; strong dark brows; tired eyes; no make-up; a small scar through the left brow (a fall
  from the tower stairs at nine — nobody in the game mentions it). Small in frame; read by posture.
- **Hair:** dark brown, straight, to the jaw, usually tucked behind one ear; pinned back with one plain
  hair clip when she works with her hands.
- **Clothes:** a long charcoal wool coat, bought second-hand in Istanbul, good once, the lining torn at the
  left pocket; under it a grey roll-neck sweater and dark wool trousers; flat brown leather ankle boots,
  re-heeled; in the warm chapters (IV) the coat is over her arm or in the bag and she is in a white cotton
  shirt with the sleeves rolled, the collar soft from washing. The **tulip-red scarf** — wool, narrow,
  hand-hemmed, the one strong colour she wears — round her neck in P and I, in her coat pocket by X, and in
  F wherever the player leaves it.
- **The fob watch:** a nurse's watch on a pin, steel, pinned to the coat's left lapel and hanging upside
  down so she can read it by looking down. She checks it often (idle clip `check_watch`); after XII the clip
  is removed from her idle set; in F she never looks at it.
- **Bag:** a canvas shoulder bag, brown, the strap knotted where it broke. Lokum rides in it, head out,
  between places and on stairs.
- **Carries:** his brass astrolabe on a short chain at her right hip; his matchbox in her coat pocket (a
  plain tin box with a strike strip, the paint worn off where his thumb pushed it open); the book inside her
  coat.
- **How she moves:** a city walk — quick, purposeful, heel first; she stops abruptly instead of slowing.
  Kneels like someone used to kneeling by beds: one knee down, back straight, fast. Lifts things correctly,
  from the legs. Carries a taper cupped against draughts without thinking. When she runs ahead she does
  not look back for Lokum; she waits, arms folded, until he catches up — and in F she looks back.
- **What her hands do:** precise, economical, clean. When idle she presses her thumbnail into her
  forefinger. She holds a lit taper the way she holds a syringe, upright and away from her body.
- **What she looks at:** the time; then the thing; then the way out.
- **Acknowledging people:** a short nod, eyes down; she is better with strangers than with the people of
  Saatli. With old people she is a nurse: in XII, when the young fisherman comes ashore soaked, she takes his
  wrist and counts his pulse against her watch before she knows she is doing it.
- **The gesture to remember:** her palm laid flat on the door of the house she grew up in, and taken away
  without opening it (P, at the start). Its echo: her two hands cupped around his lantern's glass in F.

**Clips** (names final in the core's clip contract): idle, `check_watch`, walk, hurry, stop-short, turn,
hop, carry (one hand forward), reach / use, hold-interact (crank, untie, wind), push, kneel and strike a
match for Lokum (free hand; a held item stays in the other), kneel and kindle through a lens, cup hands and
blow out (kneeling and standing — `blow_lantern` at his lantern's height), pinch a taper, reach up to a lamp
with taper or pole, astrolabe raise / hold / turn / lower, palm on a door, stairs, ride (standing in a
basket or boat, one hand on the rim), sit (bench, step), lift and carry Lokum (two hands under the shell,
held away from her), count a pulse, write in the book (standing, book on the forearm), wind the tower clock
(two hands on the crank, whole body).
**Removed from the old set:** hum, happy bounce, look up in wonder, wave, paint in a sketchbook,
shiver idle.

---

## Grandfather — Sabri Usta (seen only in traces)

He is never shown: no ghost, no flashback, no face. Everything below is for the people who build the
things he touched, so that his hand is in them.

- **His body, by what it left:** a tall man who stooped; long thin hands, steady at eighty; the left
  thumbnail ridged from a hammer blow at thirty. Size 43 shoes, the heels worn on the outside edge.
- **What he wore:** a dark grey waistcoat over a collarless white shirt, a steel watch chain across it; a
  brown wool jacket gone shiny at the elbows; a grey flat cap; **black cotton sleeve-covers** (*kolluk*) for
  the bench, hung on a nail by the workshop door; a leather apron with a burn on the bib; reading glasses
  mended at the hinge with brass wire; a loupe on an elastic band.
- **His chair:** a low wicker-seated chair with a straight back by the workshop door, the rush seat
  dipped and darker where he sat, one leg mended with a tin sleeve. Beside it, the child's stool: low,
  painted green once, the paint worn to wood on the seat and on the front rung where heels kicked it.
- **His tools:** the tower's winding crank on its nail in the clock room, brass, rubbed bright where one
  hand held it and dull everywhere else; an oil can with a long spout; a set of screwdrivers in a canvas
  roll, each handle wrapped in a different-coloured thread so he could find it without looking; a glass
  cutter; a brass lighting pole with a hooked tip (for the festival lamps in the plane tree).
- **His mark:** a small sun over a key, stamped into every iron bracket and brass collar he made: his door
  lantern, the five festival lamps, the astrolabe's rim, and — the player who looks will see it — Signe's
  window lantern in the north.
- **His hand in writing:** a careful upright hand in pencil, numbers better formed than letters; dates in
  the top right corner; a ruled line under every entry.
- **Photographs:** on the workshop wall, one frame turned to face the wall (Feride at nineteen on the step,
  two tea glasses on the tray; it can be turned only in F). Elsewhere: no photographs of him are hung; one
  ship's crew photograph in a drawer where his face is a boy's face among thirty, never singled out.
- **His habits, visible in the town:** the second glass at sundown; the lantern lit at sunset and never put
  out by him (it burned all night and he trimmed it at dawn); Lokum's saucer always on the left of the step;
  the neighbours' clocks with paper tags in his workshop, each tagged with a first name and a date — he
  repaired the town's clocks for nothing and kept the tags.

---

## Lokum — the tortoise

A spur-thighed tortoise (*Testudo graeca*, the Anatolian kind), about seventy years old, 38 cm long, 9 kg.
- **Shell:** high-domed, the scutes worn smooth and dull, honey and olive with dark seams; growth rings
  nearly gone; the rear marginal scute on the left chipped by a cart wheel long ago, healed rough; moss in
  the seams after the wet chapters.
- **Skin and head:** grey-olive, heavily scaled forelegs with the thick spurred scales of the species;
  slow dark eyes under heavy lids; a horny beak with a little dandelion green at its corner after he eats.
- **The lantern:** a small brass candle lantern on a leather strap round the shell's widest point, buckled
  under the bridge. Four posts, a cap with a ring, four glass panes whose tint shows the band of his
  flame's hour (`MECHANIC.md` R7.2), a candle stub. One pane is newer than the others (he replaced it on his
  second-to-last evening; the log says so). The brass is dark with handling except the ring, which is bright.
  A pea-sized brass bell on the strap, which he wore so he could be found in long grass.
- **Glass bands (binding, from `MECHANIC.md`):** lavender `#B4A8F0` before dawn, rose `#FFA8B8` dawn,
  white-gold `#FFF2B0` day, honey `#FFB347` sunset, blue `#7EA2FF` blue hour, vermilion `#FF5E3A` evening,
  aurora green `#8AFFC8` night. Dark when out. The flame itself stays candle-warm.
- **Two flames:** walking, a low flame and a small 1.2 m light; settled, the flame stands up and the light
  opens to 3 m. The change must be visible at game distance.
- **How he moves:** a real tortoise's walk — legs lifting the shell clear, the shell rocking side to side,
  head forward and level; stops dead to look at things; turns his whole body to look, not his head. In the
  cold (X, XII) slower, and he tries to dig in at the edges of paths; Lale carries him more. When lifted he
  rows his legs in the air and then gives up. When startled he pulls in with a short hiss of air.
- **What he looks at:** food; warmth; whatever has changed; the next thing that matters (the hint system:
  look → crane at 20 s → plod over and back at 45 s, flame dipped to a bead; `MECHANIC.md` R11.3).
- **Acknowledging Lale:** he doesn't, beyond following. In F, after the lantern is out and the sun is up,
  he walks to the left of the workshop step where his saucer always was and waits there.
- **The gesture to remember:** settling — the slow lowering of the shell onto the ground, legs folding in,
  and the flame standing up a moment later as if it had been waiting for him to sit.

**Clips:** asleep in basket, wake and stretch the neck, walk, turn, look-at, crane, settle (flame stands
up), rise (flame lowers), hint plod (bead flame), eat, pull in (hiss), peek out, squeeze through a low gap,
head-butt a latch, ride in the bag (head out), ride a bucket hoist, walk a treadwheel, try to dig in (cold).
**Removed:** happy wiggle, comic hurry, smile line, knitted shell-cosy.

---

## Saatli (P and F)

### Nebahat Hanım — the neighbour above the workshop
**74 · small, round-shouldered, strong forearms.** Widow of the post office clerk; has lived above the
workshop for forty years; found him in his chair at night with the tea cold.
- **Clothes:** a faded print cotton dress, a long brown hand-knitted cardigan with the cuffs darned in a
  different brown, thick stockings, house slippers; a white cotton headscarf (*yazma*) edged with **needle
  lace (*oya*)** in small yellow flowers, tied loosely at the nape. In the evening hour she has the scarf
  off her shoulders.
- **At 05:17:** asleep behind closed shutters. **In his evening (the lantern's pool):** at her open window
  with a tea glass on the sill, watering three geraniums in olive-oil tins with a tin can.
- **Her hands:** red-knuckled; water the plants with the can tipped sideways so it trickles; hold the tea
  glass by its rim, never by the body.
- **Her oil can:** on her outside sill at all hours, a small square one with a long spout: she has been
  filling his lantern every few days since he died. In F, after the sunrise, she lifts it and takes it in.
- **Acknowledging Lale:** in F only, in her real morning: she opens her shutters, looks down, and lets her
  look rest on Lale long enough to be a greeting; then the oil can.
- **Gesture to remember:** the oil can, lifted and set inside.
- **Murmurs (Turkish, for the actor):** at her window in his evening, to the geraniums: *"Hadi bakalım…
  susamışsınız."* — under her breath, now and then: *"Sabri Efendi, çayın soğuyor."* (Heard only by a player
  standing under the window. It is the only time his name is spoken aloud in the game.)

### Rahmi Usta — the baker
**58 · heavy, bald under a white cloth cap, forearms floured to the elbow.** White vest, apron made from a
flour sack with the mill's print still on it, cotton trousers rolled at the ankle, plastic slippers.
Kneads in a wooden trough in his lit window; the oven burns behind an iron door. Talks to the dough.
- **Gesture to remember:** tossing the ginger cat a crust from the side step without looking, as he has
  every evening for years — and at 05:17 he does it anyway, puzzled, when she turns up early.
- **Acknowledging Lale:** at 05:17 he lifts a floured hand from the trough and holds it still a moment
  (he knows who she is; he was at the funeral).
- **Murmurs:** to the dough: *"Dur bakalım, acele yok."* To the cat: *"Geldin mi sen? Bu saatte?"*

### The ginger cat
A real street cat: lean, one torn ear, white chin. Sleeps on the large pot by the workshop door. Goes to the
bakery side step at sundown for her supper (sunset band). Flattens her ears and growls softly when anyone
touches the pot she sleeps on.

### The town
Townsfolk share one rig with outfits from the period: men in flat caps, waistcoats, collarless shirts,
worry beads; women in headscarves with *oya*, cardigans, aprons; a simit seller in a white jacket with a
tray-cart; children in hand-me-down jumpers and plastic sandals; the old couple who walk to the fountain
garden at blue hour (he in a pressed suit too big for him now, she with a handbag). A black cat that paces
the lane wall. Pigeons in the tower. In F, a hedgehog in the dry plane leaves by the gate road.
The **tea house** men play backgammon (*tavla*) and drink tea from tulip-shaped glasses; the slap of the
pieces is the tea house's sound. Their murmurs are the talk of men who have known each other sixty years.

---

## Kapadokya (I)

### Cemal — the pilot
**48 · lean, weather-dark, grey stubble, deep lines at the eyes from squinting at sunrise.** Hıdır's son.
- **Clothes:** a grey wool flat cap he pulls down over his eyes to sleep; an old olive army-surplus parka,
  the left cuff scorched brown by the burner; a hand-knitted maroon pullover under it; heavy leather
  welding gloves tucked in the parka pocket; canvas trousers; laced work boots with the toes scuffed white
  by basket wicker.
- **How he moves:** economical, unhurried, a man who has done the same thing every dawn for twenty-five
  years; sleeps instantly, sitting, cap over eyes; wakes all at once.
- **His hands:** tests wind with a licked forefinger held up; checks every rope by pulling it once, hard.
- **At dark (before 05:45, where he sits):** dozes on his bench, cap over eyes; if the field is dark he
  lifts the cap, looks at the sky, makes a small flat gesture of the hand at it — *nothing to see* — and
  pulls the cap back down. **In daylight:** stands, looks at the windsock; if it is stiff he shakes his
  head once and holds the wet finger up.
- **Acknowledging Lale:** when he first sees the astrolabe at her hip he stops, looks at it, then at her
  face, for a long beat; then he goes on with his work. Later he lifts the sandbag out of the passenger
  corner for her without being asked.
- **Gesture to remember:** the thumbs-up, given late and short, looking at the sock and not at her; and
  then lifting the sandbag out.
- **Murmurs (Turkish):** to the rooster, waking: *"Tamam, tamam, duyduk."* To the burner: *"Hadi
  oğlum."*

### Hıdır (dead two winters)
Seen only in his work: the patched old envelope (nineteen patches of sheet cotton, kept folded in the
workshop yard under a tarpaulin), the basket's passenger corner, and the small wicker cage on the burner
frame with the clear glass in it.

### Village
A potter at a kick wheel (Avanos clay, red), the rooster (a big red Anatolian rooster, not a cartoon), a
tethered horse, a tabby on a kilim. Women of the village in *şalvar* and printed headscarves, cardigans over
everything at dawn.

---

## Nil (IV)

### Mansur — the farmer
**71 · tall and dry, long-armed, a little lame in the left hip.** He carried grandfather's water at ten.
- **Clothes:** a faded grey-blue cotton *galabiya*, sweat-darkened at the back and hitched into his belt for
  work; a white cotton cloth wound loosely round his head over a knitted skullcap; rubber sandals cut from
  a tyre; a staff of palm wood worn pale at the grip.
- **Round his neck on a cord:** a steel pocket watch, stopped, its lid engraved with the clock tower of
  Saatli, and the clear glass threaded beside it.
- **At noon:** lunches on a reed mat in the palm shade with his grandson — flat bread, onions, white
  cheese, a porous clay water jug sweating on its stand; now and then lifts the watch, looks at it, then at
  the sun, and lets it drop. **At dawn (his hour):** at the shaduf, working the pole with long even pulls,
  his hands over the boy's.
- **Acknowledging Lale:** he breaks bread and holds half out to her before he has looked at her properly;
  when he does look and sees the astrolabe, he holds the look and nods once, slowly.
- **Gesture to remember:** lifting the cord over his head, sliding off the glass for her, and keeping the
  watch — turning the lid to show her the tower, then tucking it back into his *galabiya*.
- **Murmurs (Egyptian Arabic, native actor):** to the boy, ordinary instructions; at the shaduf, a working
  chant of one repeated line, newly written for us (not a recorded folk song).

### Sayyid — the grandson
**10 · barefoot, in a galabiya too long for him, the hem held up in one fist when he runs.** Eats fast,
watches Lale's tortoise more than Lale. At the shaduf he is the age Mansur was.

### The ferryman (IV1)
Middle-aged, asleep under a palm at noon with a cloth over his face, awake mid-morning mending a net on his
felucca. Nothing more.

---

## Prag (IX)

All four are in their late seventies. One townsperson rig, four outfits, each with three states: **at the
window / away / asleep** (shutters closed).

### Jiří — the baker (house at x 70; dawn)
Big, slow, white-haired, flour in his eyebrows. Bakers' whites with a grey wool cardigan over them; felt
slippers. Kneads rye dough at his window at dawn. **Gesture:** slaps the dough, then wipes his hands on his
apron and puts one on the basket as it passes.

### Věra — the seamstress (x 76; day)
Thin, upright, grey hair in a bun with a pencil through it, reading glasses on a chain, a pincushion
strapped to her left wrist, a patterned house apron (*zástěra*) over a blouse. Sews at an old treadle
machine at her open window by daylight. **Gesture:** bites off a thread; when the basket passes, she and
Ladislav touch it at the same moment and both take their hands back.

### Ladislav — the clockmaker (x 82; late evening)
Small, neat, bald, a jeweller's loupe pushed up on his forehead even at bedtime; a knitted waistcoat over
pyjamas; tea in a glass in a metal holder. Maintains the Orloj by day. Grandfather's oldest friend in the
book. **Gesture:** at the window he raises his tea glass very slightly toward the house next door — to Věra
— and then drinks.

### Marta — the puppet-maker (x 88; the real blue evening)
Stout, quick, short grey hair, a man's corduroy jacket with sawdust in the pockets, half-glasses. Her shop
window is hung with carved lime-wood marionettes (Czech carved string puppets, period-correct, our own
designs). She holds the golden rooster from the Orloj, which she has repaired. **Acknowledging Lale:** she
looks at the astrolabe, laughs once through her nose, shakes her head, and taps the basket line. **Gesture:**
tapping the line, then pointing along it at the closed windows.

### Bohumil — the last lamplighter (IX1)
About 70, in a grey work coat and cap, a bad right knee; sits on a bench on the bridge with the long brass
pole across his lap. Prague's last gas lamps are being converted; his are the last on his round. He did not
know grandfather. **Gesture:** handing over the pole with both hands, like a rifle on parade, and then
rubbing the knee.

---

## Japonya (X)

### Shōkei — the nun
**80 · small, quick for her age, shaved head under a knitted grey wool cap.**
- **Clothes:** dark indigo *samue* work clothes for chores, padded, patched at the knees; a wool scarf;
  **black rubber boots** in the snow (not wooden clogs); for the evening service a black robe and a small
  brown *rakusu* over it; prayer beads round her left wrist.
- **How she moves:** short steps, never hurried; sweeps snow from the veranda with a bamboo broom in long
  strokes; slides the hall doors shut at 21:00 with both hands, one panel then the other, and bows once to
  the empty hall.
- **Her hands:** chapped red, steady; lays incense in the tray's groove with a small brass spatula, pressing
  the pattern with a seal, without looking.
- **Acknowledging Lale:** she sets out a second cushion on the veranda beside her own when Lale arrives, and
  goes on sweeping.
- **After a wrong bell:** she does not hurry; she points with her chin at the round window, then lays fresh
  incense.
- **Gesture to remember:** the laugh — once, short, surprised — when the bell rings with the moon in the
  window for the first time in sixty years; then she takes the glass out of the window paper and gives it.
- **Murmurs (Japanese, native actor):** the evening sutra under her breath while she sweeps; to the snow
  cat, ordinary scolding.

### Animals
Snow monkeys at the hot spring (real Japanese macaques: red faces, grey coats, wet heads; no towels on
heads); a grey snow cat that sleeps on the warm rock by the fourth lantern.

---

## Kuzey (XII)

### Signe — the keeper
**80 · tall, big-boned, slow on her knees, a long face with pale eyes.** Once the keeper's wife, then the
keeper herself; she lit the great lamp for fifty years until her knees stopped taking her up the tower.
- **Clothes:** Halvor's old fisherman's sweater, undyed grey wool, far too big for her, the elbows darned
  twice in two different hands (hers, and his mother's long ago); a dark wool skirt over wool trousers;
  rubber boots; a headscarf in the wind; on the pier, an old dark-green oilskin coat.
- **Her lantern:** a window lantern on an iron bracket stamped with a sun over a key. She lights it every
  evening at eight (fixed flame 20:00, blue glass). Her table inside is set for two.
- **How she moves:** a hand on something always — the rail, the door frame, the table; rings the fog bell on
  the pier with long pulls and then stands still to listen.
- **Acknowledging Lale:** sees the astrolabe; looks at Lale's face for a long time (she is looking for his);
  goes in; comes back with the lighthouse key and the clear glass together in one hand.
- **Gesture to remember:** making the young fisherman's rope fast on the pier cleat, and then pulling out
  the second chair for him.
- **Murmurs (Norwegian, native actor):** almost none; to the young man, ordinary scolding and soup.

### Eirik — the young fisherman
**24 · in dark-orange worn PVC oilskins and a wool cap, soaked, shaking.** Rows home down the blue lane;
sits at Halvor's place with the soup and does not know what the chair is. Lale takes his pulse.

### Halvor (dead sixty years)
One photograph on Signe's wall: a big young man on a boat's gunwale. Never looked at closely by the camera.

### Animals
Puffins asleep on a rock, a seal's head in the fjord, a cat in a cabin window, a reindeer breathing clouds.

---

## Design rules for all figures
- Read the silhouette first: posture and hands, then clothes in two or three big value shapes.
- Wear and repair are drawn where the work happens (knees, cuffs, elbows, hems).
- Eyes have life (a blink, a look-at) but are never large; no dot eyes, no blush.
- Every person passes the side-view silhouette test in each key pose.
- Nobody performs for the camera. People do their work; Lale passes through it.
