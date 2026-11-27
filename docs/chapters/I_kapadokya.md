# Chapter I — Kapadokya, "Balonların Vadisi" (Valley of Balloons)

Scene design at build detail, rewritten 2026-11-27 from `DIRECTION_V2.md`, `MECHANIC.md`, `CHAPTERS_V2.md`
(puzzle logic binding, unchanged) and `GAME_BIBLE.md` §5; edited the same night after three reviews. Scene
space, metres. Book text and sketches: `design/NOTEBOOK.md`.

**The shiver:** *two hours in one valley.* With one hour kept by the tortoise and the other given by the sky,
the field holds calm and light at once — the windsock, the pennant and a tea glass's steam still and
silent before dawn while the valley goes gold and loud with birds (or, the other way round, a small morning
with birdsong in it on the pilot's bench in a valley sunk back into stillness) — and the pilot gives his
thumbs-up. Then the burner's roar.

- **Chapter id:** `i_kapadokya` · **asset set:** `kap` · **numeral:** I · **lens:** Dawn (rose `#FFA8B8`)
- **Time arc:** 04:45 → 07:15 · **start:** 05:10 · **the hour:** 06:05 (first ray over the ridge)
- **Lokum at start:** candle out · **Length:** ~260 m incl. the flight · **Play time:** 12–15 minutes
- **When:** late October (internal; never said). The dial's hours are kinds of light (`GAME_BIBLE.md` §10).
- **Signature motif:** carved tuff and woven colour (the kilim against the rock)
- **What it tells:** in 1946, at the mouth of this side valley, Hıdır and a young sailor waited three
  mornings for a calm one to send up a fire balloon sewn from Hıdır's mother's sheets; on the fourth the
  sailor's ship sailed. He left the gloves Hıdır had made him, with the glass inside. Hıdır's son Cemal flies
  tourists every dawn of the season and does not wait for anything. *You make the moment.* Lale finds she is
  good at her grandfather's instrument, and is handed the gloves.
- **Lale beat:** at the top of the climb she can try the stiff gloves on and keep them, or hand them back.

## Three frames
- **Opening image:** the valley rim at 05:10, wide, still dark: fairy chimneys marching away through four
  depth layers with mist pooled between them; far off on the sheltered plateau fields the companies'
  envelopes lying flat like dropped cloth; one lit window in the rock. Lale and Lokum small at the left edge.
  Title card. His page is read.
- **Closing image:** from the landing meadow, looking back up the valley in low gold light: the companies'
  balloons high and scattered over the main valley, mist between the chimneys; Cemal's old balloon
  half-collapsed on the grass; Lale standing apart, the rose lens glowing in the astrolabe's rim at her hip.
- **Poster:** the calm, Answer B: the launch field at 06:00 in gold, every kilim streaming and the pennant
  still, the envelope upright and roaring, Cemal on his bench in the sun — and eight metres to the right a
  limp windsock over a settled tortoise, the pennant hanging, the steam of a tea glass rising like a thread,
  in the hush before dawn.

## Colour and light
- World palette: tuff in bone and pale ochre, lavender-grey in shade before sunrise and peach after; olive
  vine leaves; ash-white dust. **Saturated colour only in:** the sky at sunrise, the burner's fire, the kilims
  (madder red, indigo, saffron — the chapter's woven accent), the painted doors (one turquoise, one red,
  weathered), and the hour-light.
- Sun rises screen-right behind the far ridge; first light rakes right-to-left along the path; long shadows
  toward screen-left and a little toward the camera.
- Mood keys: **04:45** end of night (deep blue, stars, low moon left) · **05:20** blue (rose seam on the right
  horizon) · **05:45 first light** (sky pale, rock still lavender-grey, the breeze gets up the side valley) ·
  **06:05** sunrise (low gold sun, rays between the chimneys, mist glowing) · **06:40** early morning (warm
  white, mist thinning) · **07:15** clear blue morning.
- **The pools by their things, never by a tint.** A lavender or rose pool by day does not colour the rock or
  the grass: it is read by what is in it (the limp sock, the still pennant, the straight steam, the hush or
  the birdsong) and by its motes, 8–10 cm, drifting the band's way (`ART_DIRECTION.md` §9.3).

## The wind (why this field and not the others)
Cemal's field is his father's, at the mouth of a side valley. In the night the air drains down the valley
and dies before dawn; with the first sun a breeze comes up the valley and blows across the field. The
companies launch from sheltered fields on the plateau of the main valley, where the morning stays calm:
their balloons lift in the far layers while Cemal's sock stands stiff. The page says it as local knowledge:
*"Bu vadide rüzgâr gün doğmadan durur, gün doğunca kalkar."*

## Hour tracks (sky; smooth, reversible)
| Thing | Behaviour over the arc |
|---|---|
| **wind (global, in the side valley)** | **still before 05:45; a steady up-valley breeze from 05:45** — kilims, grass, smoke, the windsock and pennant follow |
| first light | **05:45** for every sky condition in the chapter (rooster included) |
| house windows | dark → lit one by one 05:15–05:40 → off by 06:50 |
| chimney smoke | none → thin from 05:45 (leaning in the breeze) → steady by 06:20 |
| tea tray in the lane | empty → steaming glasses from 06:15 |
| potter | absent → at his wheel from 06:30 |
| pigeons | roosting → restless at 05:45 → flying loops after 06:10 |
| the companies' balloons (≈ 12, far, on the plateau) | flat ≤ 05:20 → inflating → upright ≈ 05:45 → lifting from 06:00, staggered → high by 06:40 |
| valley mist | thick ≤ 05:45 → glowing → thinning from 06:30 |
| rooster (on perch) | asleep → stirs 05:40 → **crows at first light (≥ 05:45)** |

Computed: `first_light = hour ≥ 5.75`, `the_hour = between(hour, 6.0, 6.2)`. Puzzle expressions in I3.

## Layout (left → right)

### Z0 · The rim — x 0…30, height 3.0 → 1.8
- The vista (above). Near: a dry-stone wall with apricots drying on a reed mat; a mulberry tree; a tethered
  horse (ear flick, tail swish); a wayside niche in the rock with an oil-lamp shelf, **empty** (no flame).
- Fore: thistles, a leaning fence post, grape leaves.
- Secret: on the niche's back wall, very faint, a chalk drawing of a balloon's mouth over a fire, two
  figures at it, old and half-rubbed.

### Z1 · The village lane — x 30…95, height 1.8 → 0.6
- Three rock-cut houses carved into fairy chimneys: carved door surrounds, small deep windows, outside stone
  stairs, a balcony of poplar poles; two pigeon lofts high in the rock with their white-painted geometric
  surrounds, pigeons roosting.
- Dressing (hand scale): kilims on a line, a cold clay oven, a low table with the tea tray, pumpkins on a
  roof, strings of dried peppers, a blue glass bead by each door, a tabby asleep on a folded kilim.
- **x ≈ 62 — the coop:** a ladder perch with a feed tray; the **corn sack** leaning on the coop with a tin
  scoop in it; a thin trail of spilled corn from the sack to the foot of the ladder (half-eaten).
- **x ≈ 72 — Cemal's house:** a rock house with a blue-painted door; his boots on the sill of the small
  window, soles out. A brass plate on the door frame stamped with a little balloon, Hıdır's work.
- **x ≈ 84 — the rooster,** pecking among pot shards, staying within x 78…94.
- Secret: on the lintel of Cemal's door, carved small and old, two names side by side; the second is a
  single letter and a dot.

### Z2 · Vineyard and pottery yard — x 95…140, height 0.6 → 0
- Vine rows into depth; a scarecrow in a flat cap and an old army coat.
- Two brick kilns (fire behind their iron doors only, V16), racks of red pots drying, big jars; the potter's
  kick wheel under a reed awning (the potter from 06:30).
- Under a weighted tarpaulin by the kiln: **Hıdır's fire balloon**, folded, its cotton patches showing at a
  torn corner — nineteen of them, if anyone counts — and a blackened wire hoop.
- A small stone bridge over a dry stream; three poplars.

### Z3 · The launch field — x 140…215, flat; camera zone pulls back to **≥ 24 m**
- A broad field at the mouth of the side valley, ringed by rock and a low fence; far off over the main
  valley the companies' balloons at every stage of the hour track.
- **x 148 — the gate,** latched on the inside (the bar visible through the slats); beside it a **low rock
  tunnel** (35 cm), a flat stone in front of it worn smooth.
- **One frame (x 157–175):**
  - **Rope A** to its stake at x 157.
  - **The pilot's bench** at **x 161** — a plank on two stones; his anchor (161.0, 1.0, 0.6), chest height.
    **`paw_bench`** at **x 161.6**: a sun-warmed flat stone at the bench's end.
  - **The basket and burner** at **x 165** — wicker with leather trim, the gas cylinders strapped in the
    corners, the burner frame; the envelope in three stages (flat → half-inflated, breathing → upright,
    straining). On the burner frame, tied by their cuffs, **a pair of old leather gloves**, stiff, never
    worn, the clear glass in the palm of one. A bundle of **tapers** hangs on the basket.
  - **The windsock** at **x 173** — a striped sock on a pole with a **pennant** above it; beside its foot a
    **stool with a tea glass** on it (Cemal's, left there). Anchor at the pole foot (173.0, 0.6, 0.6).
    **`paw_sock`** at **x 172.4**: a clump of mallow at the pole's foot. (Pools 6 m apart never touch.)
- **Rope B** to its stake at x 178, **pinned under the wheel of the potter's cart**, loaded with drying pots.

### Z4 · The flight — ride, x 190 → 250, y 0 → 45
Lale standing in the corner of the basket, one hand on the rim; Lokum in his own basket at her feet, the
lantern standing up out of it; Cemal at the burner. Camera ≈ 40 m, wide, 2.39:1. Balloons at every depth,
the valley and its mist below, the ridge ahead. At the apex the balloon hovers.

### Z5 · The meadow — x 250…262
A soft landing among dry grass; one last chimney with a niche; Cemal's chase driver with an old pickup and
trailer, and a boy who takes the rope.

## Puzzles and staging — what the player sees and hears

**Opening.** Title card (*I · KAPADOKYA · Balonların Vadisi*). His page is read over the vista
(`NOTEBOOK.md`). Lokum is in his basket on her arm, candle out; she sets him down at the rim (he blinks at
the cold).

### I1 · The rooster (sky) — the astrolabe learned
| Interaction / try | What the player sees and hears | What it tells |
|---|---|---|
| E at Cemal's door | Her knock; a grunt from inside; the boots on the sill shift; the snore resumes, louder. | He will not be knocked awake. |
| Approach the rooster | He steps away and keeps his distance, then goes back to the corn trail. | He won't be caught; he wants corn. |
| E at the corn sack | She fills the tin scoop; corn rattles. The rooster's head comes up; he follows her at three metres, as chickens follow a scoop. | Corn leads him. |
| E at the feed tray | She pours and walks on; he goes up the ladder, settles on the perch, and tucks his head under his wing in the dark (`rooster_home`). | He's home; he sleeps until light. |
| Astrolabe prompt | On Lale, once, when `rooster_home` and she is near the coop: the Tab glyph. She raises the astrolabe; the brass arc and the moon on it. | The instrument. |
| Turn the sky | The moon sinks, the right horizon reddens, windows light one by one, the breeze gets up at 05:45 and the kilims lift. At first light the rooster stands, stretches up and **crows**, seen and heard from where Lale stands; the pigeons go up from the lofts; Cemal's shutters open; he comes out with his cap in his hand, looks at the sky, puts the cap on, and walks to the field (`pilot_awake`). The camera does not cut. | The village wakes under her hand. |
| Turning back | Everything goes back except the awakened pilot, who stays awake (latched). | Time is a place's mood, not a rewind. |

If first light is found before the corn, nothing is lost: the rooster crows only from his perch, whenever
both hold.

### I2 · The burner — kindling learned
| Interaction / try | What the player sees and hears | What it tells |
|---|---|---|
| E at the gate | She shakes it; the bar on the inside knocks in its bracket. Lokum **looks at the tunnel**. | Through the gap. |
| Q at the tunnel stone | He shoves into the rock (shell scraping), a wooden knock as his shell lifts the bar, the gate swings (`gate_open`). | |
| Cemal at the field | He stands by the basket, looks at Lale's astrolabe for a long beat, then at her face; then **points at the burner** and goes to sit on his bench. | The burner needs fire. |
| Cold taper at Lokum | *Pending the mechanic owner's ruling (R10, taper in hand and both cold).* Expected: E at Lokum makes her kneel and strike a match for him at once, the cold taper staying in her other hand; then E again and the taper takes from him. If the ruling is otherwise, the staging follows it; nothing is ever pending. | Strike him first. |
| E at Lokum | She kneels and strikes; his candle takes the sky's hour (its glass in that band); on the rim, his small flame mark appears. | |
| Taper from Lokum → burner | The taper catches from him (*fwip*); at the burner (reach 0) the jet takes with a **roar**; the envelope fills in three stages over ≈ 10 s, light thrown across the field (`burner_lit`, `stage`). | |
| The taper after the roar | Cemal looks at her lit taper, then up at the envelope, wets two fingers and pinches the air beside it. Hold E (nothing in focus): she pinches the wick out; he nods once. If she does not, he lets it be. | A flame is put out by a hand. |
| The next time she turns the sky | The sun moves; **his flame mark on the rim stays put**, and around him a small drift of dust motes appears in his flame's colour as the sky leaves it behind. | The first kept hour — seen, not told. |

### I3 · The calm (★) — the rule
**Ropes (locks):** E-hold at rope A: she works the knot loose (`rope_a`). Rope B: she pulls; it is pinned under
the cart's wheel, visibly. E at the cart: she leans into it; it rolls two metres right with the pots rattling;
one wobbles and stays (`cart_moved`). Rope B unties (`rope_b`).

**The two halves, both in one frame:**
| State | What the player sees | What it tells |
|---|---|---|
| Daylight (≥ 05:45) at both | Cemal stands, looks at the windsock standing stiff and the pennant cracking, **shakes his head once**, licks a forefinger and holds it up into the breeze; sits back down. Far off, the companies' balloons go up from the plateau. | Too much wind, here. |
| Before dawn (< 05:45) at both | The sock hangs limp, the pennant still, the tea's steam straight; but the field is dark and Cemal dozes, cap over his eyes; he lifts the cap, looks at the dark sky, **makes a small flat gesture of the hand at it** — nothing to see — and pulls it back down. | Too dark. |
| Book (J) | His sketch: the field before dawn — a stool, a tea glass, the balloon's mouth held over a straw fire, a limp cloth on a pole — washed in **lavender**. | Before dawn, at the pole. |
| Lokum (hint) | He looks, then cranes, at the windsock; the hint walk ends at the mallow (`paw_sock`). | |

**Answer B — calm at the sock (hinted):** turn before 05:45, kindle Lokum there (lavender glass), Q to
`paw_sock`, he settles and his 3 m pool opens round the windsock; turn to daylight.
**Answer A — light at the bench:** a daylight-kindled Lokum (the I2 flame does) settled on `paw_bench`; turn back
before dawn.
**Answer C — a taper** of the right hour held at either anchor while the sky gives the other.

**The shiver.** In B: as the sky turns to gold, the dawn chorus swells through the valley and the kilims
stream — and round the sock **the sound drops to the pre-dawn hush** (the band's hour voice), the pennant
hangs, the tea's steam goes up in a thread, and lavender dust drifts slowly down there; no colour falls on
the rock. In A: as the sky turns back, the valley sinks into stillness and the birds stop — and on the bench
a small morning stays, with birdsong in it and rose dust rising, and Cemal stands up into it. In both: he
looks from the sock to the sky to Lale and gives a **thumbs-up**, short, looking at the sock (`pilot_go`).
He pulls on his own gloves. **The one new sound: the burner opened full, a long roar.** The camera does not
move while this happens.

**Wrong tries (what is true in them):**
- Lavender Lokum at the bench under a dark sky: a lavender pool, a dozing pilot; he does not "just need a lamp".
- Rose Lokum at the sock under a still sky: in a small rose pool the sock flaps stiff in its own breeze while
  every other cloth hangs still.
- Walking Lokum passing either anchor: his 1.2 m light can catch an anchor for a moment; the person's reaction
  waits 0.5 s and the result never latches unless both halves hold at once.

**Boarding:** with `rope_a && rope_b && burner_lit && stage >= 3 && pilot_go`, the basket shows the up prompt.
E: Cemal steps aside and holds the rim; Lale climbs in (`aboard`) and lifts Lokum in after her in his basket
(he rows his legs, then gives up). If Lokum is settled, he comes when called first.

### I4 · The first ray — the hour
- The ride: the camera pulls back and widens; the balloon climbs, apart from the others. At the apex Cemal
  unties **the gloves** from the burner frame and holds them out to her without looking at her. This
  chapter's **object insert**: the two stiff gloves in his weathered hand, the clear glass in the palm of
  one (1.5 s). She takes the glass out and sets it in the astrolabe's rim (the first socket at 06:05).
- She turns the sky into `the_hour`; the sun's rim clears the ridge; one clean ray crosses the mist to the
  basket and **the glass fills rose** (`lens`), with its glass note (C6). Every balloon in the sky is rimmed
  in gold at once.
- **Lale beat:** she is still holding the gloves. Hold E: she pulls one on; the fingers do not bend; she
  keeps them. E: she holds them out; Cemal takes them without looking and ties them back on the frame.
  Either is fine; nothing reads it.
- Descent, landing. Cemal ties off; the boy takes the rope. Cemal does not say goodbye; he lifts a hand from
  the basket rim, once. Lale walks to the edge of the meadow. Closing image. **Lale's line:** *"İkinci
  eldivenler hiç giyilmemiş. Parmakları bükülmüyor."* The book opens on his page; she may draw her line
  through *bir sabah*.

**No dead ends:** corn and tapers are endless; the cart only rolls right to its stop; ropes stay untied; the
ride cannot start until everything holds; during the ride nothing can be dropped.

## Expressions and latches (unchanged)
`light_at_pilot = hour_at(pilot, 5.75, 23.0)`, `calm_at_sock = hour_at(windsock, 23.0, 5.75)`; trigger
`pilot_go` when `pilot_awake && light_at_pilot && calm_at_sock` (latched). Latches: `rooster_home`, `crowed`,
`pilot_awake`, `gate_open`, `burner_lit`, `stage`, `rope_a`, `rope_b`, `cart_moved`, `pilot_go`, `aboard`,
`lens`. A settled Lokum's pool rides up with the basket (allowed in play, never in marketing; nothing of the
place rides in it).

## Life and murmurs
Turkish, native actors, unsubtitled. Cemal to the rooster: *"Tamam, tamam, duyduk."* To the burner: *"Hadi
oğlum."* A woman calling a child from a doorway at 06:15; the potter whistling two notes over and over. The
horse; the pigeons; the tabby on the kilim (she lifts her chin if stroked, nothing more). Far off, the
companies' burners.

## Camera
- Rim: start wide (34 m) on the vista; settle to default as she walks.
- Lane: default; ease up at the pigeon lofts when they go up.
- **Field: ≥ 24 m, a touch higher, so bench, basket and windsock share one frame with margin.** This is the
  chapter's main composition and the shiver's frame.
- **Object insert:** the gloves in Cemal's hand with the glass in the palm (I4).
- Authored shots: burner ignition (stay wide); boarding; the ride; the first ray. The crow is not cut to.

## Sound
- Theme: enters after the title card, quietly, and rests from the rooster beat to the end of I3; returns for
  the ride.
- Ambience follows the hour: valley stillness → the dawn chorus from 05:45 → the village waking from 06:15;
  distant burners from 05:20, more from 05:45. Each pool carries its band's hour voice (`MECHANIC.md` R7.1).
- Positional: burner roar, the tea kettle in the lane, kiln crackle behind iron (from 06:20), pigeons.
- Foley: earth and grass, the knock, the snore, corn in a scoop, rooster steps and crow, pigeons, shutters,
  the gate bar, taper *fwip* and pinch, burner ignite, fabric filling, rope slip, cart roll and pot rattle,
  wicker creak, stiff leather, the glass note.

## Unsure without icons
1. **"He needs daylight, not a lamp."** The dark-sky hand gesture and the cap carry it. If testers try to
   light him, the lavender-at-the-bench wrong try answers them truthfully; watch whether they read it.
2. **The kept hour's first sight (I2)**: the flame mark staying on the rim while the sun moves is drawn UI; the
   motes appearing round Lokum as the sky leaves his hour are the world's version. Both must be seen. Test
   whether players turn the sky after the burner without being asked (they should: the calm needs it).
3. **Why only Cemal's field is windy** rests on the far balloons going up while his sock stands stiff, and on
   the page. Watch whether testers think the game is contradicting itself.
4. **Cemal's recognition of the astrolabe** (the long look) carries the story only for players who watch him;
   nothing depends on it.
5. **The pinch after the roar** is an invitation, not a gate; watch how many players make it (F needs the
   hold-E gesture later, which P also teaches).

## Asset delta (set `kap`)
**New / changed:** `kap_pilot_bench`; windsock moved to x 173 with **pennant** and **stool + tea glass** (two
states: still / in breeze); `kap_flat_stone`, `kap_mallow_clump` (Lokum's places); `kap_corn_trail` decal;
`kap_gloves_frame` (two states: tied with glass / bare nail) and `kap_gloves_held`; `kap_fire_balloon_old`
under tarp with wire hoop; wayside niche with chalk drawing; door-lintel carving; chase pickup, trailer and
boy at the meadow.
**People:** Cemal (doze, wake, walk, point, look-at, shake head, wet-finger, dark-sky gesture, thumbs-up,
gloves on, pinch-the-air, untie and hold out the gloves, take them back, hand on rim); the potter; the boy;
rooster; pigeons; horse; tabby; Lale `kneel_kindle` (shared), try on gloves.
**Removed:** all bubbles; souvenir charm; the snoring-shutter `zzz`; the balloon pictogram road sign (a
painted wooden sign with the village name instead); the sandbag in the passenger corner and its insert; the
wicker cage; the cut to the perch.
