# Chapters v2 — the v1 chapters rebuilt on Işığın Saati

Status: lead designer's redesign, 2026-11-27. Rules are cited as `R…` from `MECHANIC.md`; data
shapes are in `CORE_DELTA.md`. Places, chapter hours, arcs, characters and tone are those of
`docs/GAME_BIBLE.md` and `docs/chapters/*.md`; every change to an existing brief is listed under
"Stays / changes". Positions are scene space (x right, y up, z into the screen), metres.
P and I are at build detail (they are the vertical slice); IV, IX, X, XII and F are tight
briefs for their chapter builders.

Every puzzle below was walked as a player who tries the wrong things; the wrong tries are
written down with what the scene answers. Where a puzzle accepts more than one right answer,
both are given.

---

## P — Saatli, "Duran Saat" (The Stopped Clock) · 05:17 fixed · no astrolabe, no lens

**New idea:** *a flame carries the hour it was lit in and gives it to the flame it lights; its
light makes things live by that hour.* Taught by minute 3–5, without a word and without
turning the sky.

**The town breathes.** Saatli at 05:17 is asleep before dawn, not frozen: cats turn their heads
and pace walls, laundry stirs in the sea breeze, one window snores, a moth circles the lane's
street lamp, the baker kneads in his bright window, the fountain trickles. Only the clocks are
still, and the tower's silence where the tick should be. Nothing hangs in the air.

### What changes in the layout (everything else as `docs/chapters/P_saatli.md`)
- **Z0 doorstep (x 0–14):** Lokum sleeps in his wicker basket on Lale's doorstep step (x 4.0,
  z 0.9), lantern cold. The **matches** (item) lie on the bay-window sill (x 5.2, y 1.1), glinting.
- **Z2 fountain (x 46–62):** the tin fish bucket stays but is **empty**; its chalk note shows a
  cat's face and a half sun on the horizon, coloured orange: *the fish come at sunset.* The fish
  item is removed from the game.
- **Z3 square:** a tin **supper bowl** on the bakery's side step (x 99.5, y 0, z 2.0).
- **Z4 workshop door (x 100–112):** door at x 106.0. **Grandpa's lantern** (`Dedemin feneri`)
  on an iron bracket left of the door: flame point (104.6, 1.7, 0.9). Grandpa lit it at sunset
  on the evening he left, 18:47, and it has burned low ever since. It is a **fixed flame**
  (R1.6), reach 1.5 m, band 4 (honey-amber glass). Under it: a **tin of tapers** on the wall
  (x 104.2, y 1.0). The painted SAATÇİ sign becomes a real **shop clock** with brass hands
  (centre 105.2, 2.5, 1.0). Three pots: **small** at x 104.0 holding akşam sefası (four-o'clocks),
  inside the lantern's pool; **medium** at x 107.3 (the snail); **large** at x 108.4 with the
  ginger cat asleep on it (anchor 108.4, 0.75, 0.6) and the key under it. A brass **paw mark**
  on the step at x 110.2. The annex **window** at (111.5, 1.6, 1.2).
- **Z5 workshop interior:** Lokum's old basket by the stove, empty. A low shelf of **seven table
  clocks** along the path side (y 0.5–0.7, z 0.6), all at 5:17. Grandpa's hanging oil lamp is a
  (unlit) flame prop, reach 1.5 m, over his armchair (optional, see P3).
- **Z7 clock room:** the movement's small **setting dial** (`ayar kadranı`, 0.3 m) beside the
  pedestal, with its own hands; a paw mark 1.0 m from it.
- **Z8 gate road (x 130–160):** a row of nine akşam sefası clumps along the town wall at the path
  edge (z 0.9).

### Puzzles, beat by beat

**P1 · Lokum'u Uyandır / Wake Lokum** (doorstep, minute 0–1.5) — teaches interact, carry, use,
Lokum.
- Lale steps out, looks at the sky. Lokum snores softly in his basket.
- Sill: pick up **matches**. Use on Lokum's lantern → `kindle lokum from sky`: a plain flame at
  05:17 (band 1, lavender glass). He wakes, stretches, the bell tinkles (`lokum_awake`); from now
  on he follows.
- **Nothing else changes** — on purpose. His pool is quiet (R5.4): the sky is 05:17 too.
- Wrong tries: matches on anything else → no prompt. Matches stay in Lale's hand until she picks
  something else up; they go home to the sill when dropped (inexhaustible).

**P2 · Kedinin Akşam Yemeği / The Cat's Supper** (workshop door, minute 3–6) — the rule.
- *What the player sees on arrival.* The tower above reads 5:17. Under Grandpa's lantern, in a
  small honey-amber pool with drifting motes, the **shop clock reads 6:47**, the four-o'clocks in
  the small pot stand **open, magenta**, and its hour voice plays (swallows, far tea glasses)
  among the pre-dawn hush. It is the only other hour in town.
- Door: rattles; bubble: key. Medium pot: tilts, the snail retreats. Large pot: the cat flattens
  her ears; bubble: zzz. The pot cannot be lifted while she sits on it.
- *Try: plain Lokum.* Send Lokum (Q at the paw mark): he settles, his flame stands up, the pool
  blooms to 3 m — and stays quiet: 05:17 is 05:17. Nothing happens. (This is the director's
  contrast: a match gives a plain flame.)
- *Try: the taper.* Take a taper from the tin; use it on Grandpa's lantern → the taper catches
  **18:47** (honey glass collar, 8 motes around the wick). Walk it past the pots: within 0.8 m
  the small things answer (the cat's ear twitches; if Lale holds the taper by the cat, the cat
  **wakes, stretches and trots off to her supper bowl** at the bakery step, 9 m left).
  Lale tries to lift the pot: **hands full** (bubble: taper). She puts the taper back in its tin
  → it goes out → the cat's pot is no longer in evening light → after a beat the cat walks back
  and lies down again. *The evening went with my taper.*
- *Solution.* Light a taper at Grandpa's lantern, use it on Lokum (R9.2: what Lale holds gives
  its flame) → Lokum's candle takes 18:47; his glass turns honey-amber. Send him to the paw mark:
  he settles, the flame stands up and the **evening pool opens** over the step: the cat wakes,
  stretches and trots to her supper; the four-o'clocks in the large pot open; the **annex window
  glows** warm, as it did when Grandpa worked late. Lale lifts the large pot → **key**
  (`has_key`, latched by the pickup). Key on the door → `door_open`. Call Lokum; the cat strolls
  back to her pot behind him.
- **Second right answer:** Lokum following with the 18:47 flame and standing within 1.2 m of the
  cat's pot (Lale approaching the pot from the right leaves him at about x 109.4) also wakes her.
- Hint content: target `paw_pots`, needed hour 18:47. L1: Lokum cranes at Grandpa's lantern, glass
  flickers honey. L2: hint walk to the paw mark, 5 s evening preview: flowers open, the cat lifts
  her head and stretches, does not leave. Journal sketch: Grandpa's lantern, a cat eating at a
  bowl, the bowl painted honey-amber.

**P3 · Saatlerin Odası / The Room of Clocks + Merdiven Altı / Under the Stairs** (workshop,
minute 6–7.5)
- Walking in with an evening Lokum, the **seven table clocks** jump from 5:17 to 6:47 as his
  1.2 m pool passes them and fall back behind him: the walking pool, read by clock hands.
- Optional: light a taper from Lokum and light **Grandpa's hanging lamp** over the armchair →
  the corner of the room lives at 18:47 (the wall clocks there read 6:47, his tea glass on the
  side table steams). It stays lit when Lokum leaves: a first glimpse of IX's idea, free.
- Stair gate: latched; bubble: paw. Send Lokum through the 30 cm cupboard gap (as the old brief):
  he head-butts the latch, `gate_open`. (No hour needed; this repeats sending.)
- Lokum rides in the pack up the stairs (walking pool: the still clock weights do not move —
  counters hold still in kept light, R6.7, and the sky is fixed anyway).

**P4 · Saat Odası / The Clock Room** (minute 7.5–8.5)
- Pedestal: interact → the astrolabe cutscene (unchanged: the astrolabe opens like a flower,
  twelve empty sockets wake, the map on the frosted face, the title).
- New beat inside it: Lokum is set on the paw mark by the movement (`lokum_stay`); his evening
  pool reaches the small **setting dial**, which swings to 6:47, while the great face above stays
  at 5:17, far out of his light. *His light is too small for the town.* (Foreshadows F.)
- Fade to the gate road: Lokum walks out of Saatli and the four-o'clocks along the wall open in
  front of him and close behind him: Grandpa's evening walking out of the gate. Chapter complete.

### Hour table (P)
| Object (`of_place`) | Anchor | At 05:17 (sky) | At 18:47 (Grandpa's) | Track (by `here`) |
|---|---|---|---|---|
| Shop clock / 7 table clocks / setting dial | dial centres | 5:17 | 6:47 | hands = hour (cyclic keys) |
| Akşam sefası (4 pots + 9 wall clumps) | flower heads | closed | open, magenta | open 16:30–02:00 (stylised; real four-o'clocks stay open until morning) |
| Ginger cat | large pot (108.4, 0.75, 0.6) | asleep on pot | walks to the bowl, eats, sits | `supper` 18:00–20:30 at (99.5, 0, 2.0), else `on_pot` |
| Annex window | (111.5, 1.6, 1.2) | dark | warm glow | lit 17:30–22:30 |
| Grandpa's armchair tea glass | side table | cold | steam | steam 18:00–21:00 |
| Everything else in town | — | sky | sky | not opted in |

**Sources:** Grandpa's lantern (fixed 18:47, 1.5 m), Lokum's candle, tapers (inexhaustible tin),
Grandpa's hanging lamp (optional). **Occluders:** none needed. **Rooms:** the workshop interior,
the stair shaft and the clock room are rooms (the street never leaks in). **Latches:**
`lokum_awake`, `has_key` (pickup), `door_open`, `gate_open`, `astrolabe_set`.

**Set piece:** unchanged astrolabe cutscene, plus the dial beat and the gate-road walk.

**Stays:** route, look, light, cats, the stair gate, the clock room cutscene, sound plan.
**Changes:** Lokum moves to the doorstep; matches on the sill; the fish/bribe is gone (the
bucket stays, empty, as a hint); Grandpa's lantern at the workshop door is new (replacing the
director's idea of the lamp inside the workshop — see the deviation note at the end); the cat
puzzle is the rule puzzle; send is taught at P2; clocks get separate hands.

**New or changed assets (honest cost, about 1.5 days):** `sat_door_lantern` with flame socket and
honey glass; `sat_shop_clock` + 2 hands; `cmn_taper` + `sat_taper_tin`; akşam sefası pot in two
states and a wall clump in two states; `sat_supper_bowl`; separate hour/minute hand meshes for
the 6 wall-clock variants (reused by the 7 table clocks and the setting dial); `sat_setting_dial`;
annex window emissive (exists). Puppets: the cat's walk / eat / sit / stretch clips exist in the
cat set. Lokum's basket moves outdoors (exists). Removed: `fish`.

---

## I — Kapadokya, "Balonların Vadisi" · arc 04:45–07:15 · start 05:10 · hour 06:05

**New idea:** *you choose a flame's hour by kindling it under the sky you want; it keeps that hour
when the sky moves on.* (The astrolabe itself is also learned here.)

**Lokum's candle starts out.** They arrive after a night on the road; the lantern is cold. This
keeps the rooster lesson a pure sky lesson. (Optional 3 s beat at the rim: a gust, the cold wick
smokes, Lokum blinks.)

### What changes in the layout (everything else as `docs/chapters/I_kapadokya.md`)
- **Wind track (sky, global):** strong 04:45–05:20 → **calm 05:20–05:50** (the still air before
  sunrise, when real balloons launch) → rising 05:50–05:57 → steady dawn breeze from 05:57.
- **The windsock** (x 186) is opted in, with its hour anchor at the **foot of its pole**
  (186.0, 0.4, 0.8), so a tortoise at the pole's foot can reach it. A small striped pennant on the
  same pole and a lantern-less tea glass on a stool beside it (steam straight up in calm, torn
  sideways in wind) are opted in too: three "calm tells" in one place. Big foliage (grass,
  poplars) stays global; there is none within 3 m of the pole.
- **The pilot** waits at the basket after the rooster wakes him (anchor: the basket's stand,
  165.0, 0.0, 0.6). He is ready to fly only *while it is light where he stands*: in the dark he
  sits on the basket rim dozing, cap over his eyes.
- **Paw marks:** `paw_sock` at x 185.2 (pole foot) and `paw_basket` on the basket's side step at
  x 166.4. The tunnel paw mark stays.

### Puzzles, beat by beat

**I1 · Horoz / The Rooster** (lane, minute 1–5) — unchanged. Corn to the perch; the astrolabe
prompt; turn forward to first light (≥ 05:57); he crows; pigeons burst; the balloonist wakes and
walks to the field (`pilot_awake`, latched). Lokum's candle is out, so nothing local interferes.

**I2 · Ateşleyici / The Burner** (field gate and basket, minute 5–8) — teaches kindling.
- Gate: send Lokum through the tunnel (unchanged) → `gate_open`.
- Pilot points at the burner; bubble: flame. Take a taper from the bundle; use it on Lokum →
  his candle is cold: Lale pats her pocket; bubble over her: the astrolabe pictogram + a flame.
- Raise the astrolabe near Lokum: the prompt over his lantern shows the Lokum button + a match.
  Press → **Lale kneels and strikes a match** (MECHANIC §2.2): a fresh flame at the sky's hour.
  Taper from Lokum → burner (any hour lights a burner; its reach is 0) → it roars, envelope stages
  1 → 2 → 3 (unchanged).
- *What the player now sees when turning:* the sky hand moves along the arc, Lokum's flame glyph
  stays where it was struck. Around him, a 1.2 m ring of motes appears in the band of his hour as
  soon as the sky leaves it: the first time the player sees a kept hour.

**I3 · Durgun Hava / The Calm** (field, minute 8–13) — the rule puzzle.
- Ropes: rope A unties; rope B is under the pottery cart → push the cart (unchanged chore).
- Pilot: with the sky at first light or later he stands ready and looks at the sock: it is stiff
  (breeze) → he shakes his head; bubble: wind. Turn the sky back into the calm (05:20–05:50): the
  sock hangs limp — but the field is dark and the pilot is dozing on the basket rim; bubble: a
  sun. **The sky cannot give both at once** (calm ends 05:50, light begins 05:57).
- *Right answer A (light at the basket).* Kindle Lokum after first light (e.g. the 06:00 flame
  from I2 already does it), send him to `paw_basket`: he settles, the flame stands up, a 3 m
  **rose-pink pool of dawn** opens around the basket. Turn the sky back to calm: the whole valley
  sinks into lavender and still, except the basket, where the pilot stands up in morning light,
  looks at the limp sock, gives a **thumbs-up** (`pilot_go`, latched).
- *Right answer B (calm at the sock).* Turn to calm (say 05:35), kindle Lokum there (a lavender
  flame), send him to `paw_sock`; turn the sky to first light: the pilot is up in gold light, and
  21 m away the sock hangs limp in a small **lavender island of before-dawn**, its pennant still,
  its tea steam straight; thumbs-up.
- *Right answer C (a taper).* A taper lit from a dawn-kindled Lokum, held by Lale beside the pilot
  while the sky is in the calm, also wakes him. (Boarding with the taper in hand is allowed.)
- *Wrong tries and what the scene answers:* Lokum with a calm flame at the basket under a dawn sky →
  a lavender pool with a dozing pilot in a gold valley (double wrong, and plainly so). Lokum with a
  dawn flame at the sock under a calm sky → the sock flaps stiff inside a small gold pool of
  breeze while every other cloth hangs still (funny, and it says "his light carries the dawn
  wind"). Either is fixed by moving him or rekindling.
- Board (`rope_a && rope_b && burner_lit && stage >= 3 && pilot_go`) → ride.

**I4 · İlk Işın / The First Ray** — unchanged: at the apex turn into 06:00–06:10; the ray, the
Dawn lens. The catch reads the sky only (R6.2), so whatever Lokum's flame is, the ray is caught.
In the basket Lokum is settled (riding): if his flame differs, his pool rides up with the balloon,
a small island of his hour among the rising balloons (pure delight).

**Landing (meadow):** poppies and chamomile are opted in (open 06:00–19:00). If Lokum carries a
calm 05:35 flame, they fold shut around him and open as he walks out of the pool: a last free look
at the rule. The pilot gives the balloon charm (unchanged).

### Hour table (I)
| Object | Clock | Behaviour |
|---|---|---|
| Rooster on perch | sky | asleep → stirs 05:50 → crows at ≥ 05:57 (latched `crowed`) |
| Pilot at basket (after `pilot_awake`) | here, anchor basket stand | 04:45–05:57 dozing on the rim; ≥ 05:57 ready |
| Windsock + pennant + tea steam | here, anchor pole foot | strong ≤ 05:20, **calm 05:20–05:50**, rising to 05:57, breeze ≥ 05:57 |
| Global wind (kilims, grass, smoke, poplars) | sky | same track |
| Poppies, chamomile (meadow) | here | open 06:00–19:00 |
| Windows, smoke, tea tray, potter, pigeons, balloons, mist | sky | unchanged |

Expressions: `light_at_pilot = hour_at(pilot, 5.95, 19.0)`; `calm_at_sock = hour_at(windsock, 5.33,
5.83)`; trigger `pilot_go` when `pilot_awake && state(pilot, at_basket) && light_at_pilot &&
calm_at_sock`.

**Sources:** Lokum (out at start), tapers, burner (reach 0). **Occluders:** none. **Rooms:** none.
**Latches:** `rooster_home`, `crowed`, `pilot_awake`, `gate_open`, `burner_lit`, `stage`, `rope_a`,
`rope_b`, `cart_moved`, `pilot_go`, `aboard`, `lens`.

**Stays:** look, route, rooster, tunnel, burner, cart, ride, lens catch, landing and charm.
**Changes:** the calm window moves before sunrise (05:20–05:50, was 05:50–06:40); the pilot's
readiness reads the light where he stands; the board condition reads `pilot_go`; kindling is
taught at the burner; Lokum starts unlit.
**New or changed assets (about 0.5 day):** pilot `doze_on_rim` clip and `stand_ready` pose; pennant
and stool tea glass on the sock pole (two states); two paw marks; Lale `kneel_kindle_match` clip
(shared, see CORE_DELTA §8).

---

## IV — Nil, "Öğle Güneşi Tapınağı" · arc 10:00–14:00 · start 11:40 · hour 12:00 (brief)

**New idea:** *a lens kindles an hour the sky here cannot reach.* Lokum's candle starts out (a
noon chapter needs no candle), so the ferry stays a pure sky lesson.

**IV1 · Kayıkçı / The Ferry** — unchanged (turn back to mid-morning: boatman awake, breeze).

**IV2 · Şafak Şadufu / The Dawn Shaduf** — the rule puzzle (from entry A).
- Forecourt: the water vessel needs three pours. The forecourt shaduf has a heavy stone
  counterweight: Lale hangs from its pole, feet off the ground (comedy); no pour.
- The **old shaduf farmer** (new NPC) dozes on a reed mat under the palm at x 152 (anchor
  152.0, 0.3, 0.8). He works the shaduf only at dawn, 05:30–08:00; from mid-morning he naps until
  15:00. No turn of the arc reaches dawn. Bubble on interact: snore + a rising-sun pictogram.
- The channel leaks through a hole at x 154.5 with a paw mark; the shaduf stands at x 156.5.
- First lens use: raising the astrolabe now shows the rim ring with one glowing socket (Dawn) and
  the ↑/↓ glyph. Choose Dawn, kindle Lokum: the lens slides out, the flame blooms **rose-pink**.
- Send Lokum to the hole: his weight plugs the leak, his 3 m **dawn pool** covers the mat (2.5 m)
  and the shaduf (2.0 m). In the white noon blaze the farmer wakes in a rose-pink pool with long
  cool morning motes, stretches, walks to the shaduf and works it: three pours, the vessel sinks,
  the slab grinds up (`door_open`, latched). Around them the square naps at noon.
- *Wrong tries:* Lokum unlit on the hole → the leak is plugged, the farmer naps. Lokum kindled
  from the sky on the hole → still a noon nap (quiet pool). Dawn Lokum following past the mat →
  the farmer stirs and stands while he is within 1.2 m, then lies down again.
- **Second right answer:** a taper lit from the dawn-kindled Lokum, held by Lale at the mat,
  while Lokum (any flame) sits on the hole.
- Hint: needed lens Dawn; L1 glass flicker rose; journal sketch: the farmer at his shaduf with a
  rose lantern.

**IV3 · Işık Aktarması / The Light Relay** — unchanged (sun, noon, mirrors). No object inside is
opted in.

**Hour table:** farmer (here, anchor mat): works 05:30–08:00, naps 10:00–15:00, home after 18:00;
boatman and breeze (sky, unchanged). **Sources:** Lokum, tapers. **Latches:** `ferry_side`,
`door_open`, `beam_done`.
**Set piece:** unchanged (the disc ignites, lens Noon).
**Stays:** everything but IV2's mechanism. **Changes:** IV2: the farmer works the shaduf instead of
Lale, and Lokum's paw mark does two jobs.
**Assets (about 1.5 days):** farmer puppet (townsperson rig + outfit) with doze, wake-stretch and
shaduf-work clips; reed mat; the shaduf's motion driven by the farmer's clip events (the dynamic
shaduf exists).

---

## IX — Prag, "Orloj" · arc 18:30–21:30 · start 18:40 · hour 20:00 (brief)

**New idea:** *flames left behind keep their hours; many hours live side by side.* Lokum's candle
starts out.

**IX1 · Fenerci / The Lamplighter** (bridge) — dusk as a key, now through the flame.
- The lamplighter lends his **pole** (item, flame wick, reach 1.0 m). Light it from Lokum.
- The five bridge gas lamps have a brass **clock valve** (`saat vanası`): `catch_if:
  between(kindle_hour, 19.25, 5.0)`. A pole lit from an 18:40 flame is refused (the wick spits,
  tock, bubble: moon) **even if the sky has since been turned to 20:00**, because the flame
  remembers 18:40. Readable: the pole's collar shows the honey sunset band; the valve's tiny dial
  shows a moon. Fix: rekindle Lokum after dusk (I's lesson), relight the pole.
- A lit lamp keeps its dusk hour (R1.2): turn the sky back to 18:40 and the five lamps burn on in
  their own blue-hour pools, each lighting its carved house sign (the door code, unchanged).

**IX2 · Dört Saatli Sokak / The Street of Four Hours** (old street, x 70–88) — the centrepiece,
from entry C.
- The puppeteer at her top window (x 88, y 4.2; shop open 18:30–20:30, sky) will send the golden
  rooster down the street's pulley basket, the neighbours' old custom: it passes window to window
  at 4 m height and is lowered to Lale at x 70 — but she lowers it only when every window on the
  line is open.
- Three neighbours, each with an oil lamp on a bracket at 3.0 m, 0.8 m in front of their window
  (reach 2.5 m; lamps 6 m apart, so pools never touch):
  - x 70 **the baker**, at his window kneading 05:00–07:30 (asleep in a nightcap otherwise);
  - x 76 **the seamstress**, window open at her machine 11:00–14:00 (shuttered otherwise);
  - x 82 **the clockmaker** (Grandpa's old friend), bedtime tea at his window 21:00–22:00.
- These are house lamps without valves: any flame lights them.
- *Solution (any order):* Dawn lens → Lokum → pole → lamp 70; Noon lens → Lokum → pole → lamp 76;
  turn the sky to 21:15, kindle Lokum from the sky → pole → lamp 82; turn the sky back to 19:00 so
  the puppeteer is open. Four hours at once: a rose-pink baker, a white-gold seamstress, a blue
  clockmaker with his tea, the real evening at the top. Trigger `street_ready` (all four
  `state(…, at_window)`) latches and the basket travels 88 → 82 → 76 → 70 with a gesture at each
  window (scripted), then down to Lale: the **rooster figure**.
- *Wrong tries:* any lamp lit with the wrong hour shows that resident at that hour (the baker
  snoring at noon, the seamstress's shutters shut at night, the clockmaker away from his window
  at dawn). Bubbles show zzz + the pictogram of the hour each one wants (low sun, high sun,
  moon with a teacup). Relighting is free.
- **Second right answers:** the clockmaker accepts any kept hour from 21:00 to 22:00; the
  puppeteer accepts the sky or a kept hour from 18:30 to 20:30 (Lokum settled on the paw mark
  under her window).
- This puzzle replaces the old marionette-shadow puzzle (three puzzles stay).

**IX3 · Dişli Takımı / The Gear Train** — unchanged (treadwheel Lokum, gears, rooster on its perch).

**Hour table:** bridge lamps (valve, kept hour); residents (here, anchor at their window): above;
puppeteer (sky or kept); windows, bakery, tram, bats, mist (sky, unchanged).
**Sources:** Lokum, pole, 5 gas lamps, 3 house lamps. **Rooms:** the clock interior.
**Latches:** `lamp_1..5`, `code.done`, `street_ready`, `has_rooster`, gear and set-piece latches.
**Set piece:** unchanged (20:00, the strike, the parade, lens Blue Hour). Optional night dressing
(MECHANIC §4, layer 6b): the seamstress's Noon pool may add a narrow "little sun" spot for long shadows.
**Stays:** the lamplighter, the code, the gears, the strike. **Changes:** valves read the
flame's hour; the Street replaces the marionettes (the puppeteer keeps her role as the rooster's
keeper).
**Assets (about 2.5 days):** one resident rig with three outfits (baker, seamstress, clockmaker)
and clips at-window work loop / asleep / away; four window interiors with lit and dark states;
pulley rope and basket (dynamic, follows a path); three bracket oil lamps (`cmn_bracket_lamp`);
valve dial detail on the gas lamp.

---

## X — Japonya, "Kar Tapınağı" · arc 20:00–23:30 · start 20:10 · hour 22:00 (brief)

**New idea:** *in a kept light, time stands still for things that count.* Lokum's candle starts
lit at 20:10 (a snowy night needs his glow).

**X1 · Maymunların Takası / The Monkeys' Trade** — unchanged (yuzu fruit in the pool → box).
**Second right answer:** a Dawn pool by the pool's edge: the big monkey stands, shakes off steam
and climbs to his morning rock 3 m up the slope (here, anchor in the pool; out 06:30–15:00), and
the box is free while Lokum stays.

**X2 · Taş Fenerler / The Stone Lanterns** (steps, x 150–190)
- Five stone lanterns (x 152, 160, 168, 176, 184; reach 1.5 m) with a drift at each foot
  (anchor 0.9 m away) hiding a carved mark: three seal signs with one, two or three dots, two
  waves.
- Lit with an evening flame, a lantern glows and its drift stays. With a **Noon** flame (Noon lens
  → Lokum → taper → lantern) its drift slumps and drips (`scale_y` by `here`: full 16:00–09:30,
  slumped 11:00–14:30, smoothing 2 s) and the mark shows, and stays shown while the lantern burns.
- **Second right answer:** a Noon taper held at a drift (0.8 m) shows its mark while Lale stands
  there; lit lanterns only make it last.
- Optional shade toy: lantern 4 sits 1.3 m from the warm rock where a mother snow monkey and her
  baby sleep (`lale_shade: true`, not progress). A Noon flame wakes them and they amble down to
  the pool (comedy). The stone wash basin at x 177 is an occluder: lit from its left side, the
  lantern leaves them asleep. Lale standing between also does.

**X3 · Tütsü ve Çan / Incense and Bell** — the rule puzzle (from entry D).
- The hall is a room. The monk slides its doors shut at 20:45 (doors opted in, anchor at the
  doors; open 05:00–20:45). Entering the hall is tested on entry; from inside Lale can always
  leave, and Lokum always comes out through the cat-gap in the doors.
- Seals in order, light the incense with a taper (the taper is used up; the bundle is endless),
  and the ember counts **one hour of forward sky turning** (`per: "sky_forward"`, `while:
  in_sky(tray)`), dropping a chime-weight each quarter. The bell must sound while the moon sits in
  the round window: 21:55–22:10, clouds broken. Lit before 20:45, the ember is done by 21:45 at
  the latest. **The sky alone cannot do it.**
- *Right answer A (hold the ember).* Light it at about 20:40, turn on until it is part-burned,
  send Lokum to the cushion paw mark beside the tray (inside the hall; any flame): the ember
  **holds still**, its smoke thread hangs straight, its weight does not drop. Turn the sky on by
  as much as is missing, call Lokum away; the ember resumes and finishes as the moon enters the
  window.
- *Right answer B (hold the doors).* Kindle Lokum at 20:30 from the sky and settle him on the paw
  mark at the threshold (outside the hall): in his pool the doors stay open and the monk keeps
  sweeping. Turn the sky to 21:00, go in, light the incense; the tray is out of his reach (another
  room; the doors' anchor is on the veranda, outdoors with him), so the ember counts with the sky
  to 22:00.
- *Wrong tries:* the bell under cloud rings beautifully; the monk points at the round window and
  lays fresh incense (retry script resets the working values, never a latch).
- Lale's own taper is used up on lighting, and following Lokum cannot enter the hall, so nothing
  pauses the ember by accident.

**Hour table:** drifts (here); monkeys (here); hall doors and monk (here, anchor doors); ember
(counter, sky only); snowfall, moon, clouds, windows (sky, unchanged).
**Sources:** Lokum, tapers, five stone lanterns. **Occluders:** the basin (optional).
**Rooms:** the hall. **Latches:** `has_box`, `marks_seen` (per lantern), `seals_ok`,
`bell_rung`, `lens`.
**Set piece:** unchanged (the bell at the hour, lens Evening).
**Stays:** monkeys and yuzu, seals, the bell. **Changes:** lantern marks need Noon; the ember is a
sky counter; the doors close at 20:45.
**Assets (about 1 day):** five drift meshes in two poses (slump via `scale_y`), the sliding doors
as a dynamic prop with the monk's slide clip, the cushion paw mark, monkey stand/shake/climb clips
(optional second answer).

---

## XII — Kuzey, "Kuzey Feneri" · arc 22:30–01:30 · start 22:40 · hour 00:00 (brief)

**New idea:** *a beam throws its flame's hour far away.* Lokum's candle starts lit at 22:40.
The sea never parts: the tide is the sky's.

**XII1 · Gelgit / The Tide** — unchanged (low tide 23:00–23:40; the gate is tested on entry).

**XII2 · Fener / The Lamp** — unchanged in steps (hoist Lokum, wipe the lens, set long–short–short),
with one change: **Lokum lights the great lamp himself** (companion interactable at the wick,
`if: lokum.flame`), so the lamp takes his flame's hour. Lale can rekindle him at the top before
he does it (he is within 2 m when the bucket arrives).

**XII3 · Kayıp Tekne / The Lost Boat** — the rule puzzle (entries A + C).
- The beam (plane x/z at y 18, 8 steps of the hand-wheel, up to 140 m) carries the lamp's hour
  in a band 0.5 m + 3.5 % of distance wide (R4).
- Seven fog banks (cards at 50–120 m) are opted in: fog 23:30–02:00; pink sea-smoke, thicker,
  05:00–07:30; clear otherwise. The lost boat (anchor on its circle) heads home at 19:30–20:30
  (supper) and 05:30–07:30 (after night fishing), heads out to the fishing grounds 21:00–22:30,
  and otherwise drifts, lost.
- The beam's light at each hour — the fog answers where the beam lies:
  - lit with a **sky-kindled** flame: a kept hour before 23:30 (e.g. the 22:40 start flame) gives
    a clear lane but the boat drifts on, lost (not a homing hour); a kept hour after 23:30 clears
    nothing;
  - **Dawn** → the fog **thickens** into pink sea-smoke along the beam; the boat turns for home,
    toots lost in it (funny, harmless);
  - **Noon** → a clean white-gold lane; the skipper waves and naps;
  - **Evening** → a clear lane; the boat turns *out to sea*, then drifts back when the beam moves;
  - **Blue Hour** → a clear blue lane and the boat turns for home: with the shutter rhythm set,
    `boat_home` latches and it rows home down the lane to the pier where the keeper swings her
    lantern.
- Then turn the sky to midnight: the aurora surges, its curtain sinks through the **blue**
  beam, colours mix in the lens room → lens **Midnight**.
- One right lens (Blue Hour); four funny wrong ones.

**Hour table:** fog banks, boat (here, via the beam); tide, aurora, windows, sauna smoke (sky).
**Sources:** Lokum, tapers, the lighthouse lamp (+ its beam). **Rooms:** the tower interior and
the lantern room. **Latches:** `tide_crossed`, `lamp_lit`, `lens_wiped`, `rhythm.done`,
`boat_home`, `lens`.
**Stays:** tide, hoist, wiping, rhythm, the midnight set piece. **Changes:** Lokum lights the lamp;
the beam carries an hour; the boat and fog answer to it.
**Assets (about 1.5 days):** pink sea-smoke card set (7), boat paths (home / out to sea / drift
circle) and horn variants, beam tint from the band.

---

## F — Saatli, "Gündöndü" (finale) · starts at 05:17 fixed, then the full day (brief)

**New idea:** *all the hours together give the sky its own hour back.* Lokum's candle starts out.

**F1 · Dedemin Akşamı / Grandpa's Evening.** At the gate at 05:17, walking right to left. At the
workshop door Grandpa's lantern still burns 18:47. Taper → Lokum: he carries the evening again
(this time the player knows what it means).

**F2 · Beş Fener / The Five Lamps.** Grandpa had made five glasses for five lamps of the town,
hung for a festival that never came, each glass tinted like one lens. They hang at the gate road
(x 136, Midnight green), the bakery corner (x 96, Dawn rose), the plane tree (x 80, Noon
white-gold), the tea house (x 66, Evening vermilion) and the fountain (x 54, Blue Hour blue);
reach 4 m each. Lale kindles Lokum with each lens and lights each lamp with a taper. Each corner
wakes at its hour inside its pool: the baker throws his shutters open and the simit cart rolls
out (dawn); the market's awnings open and children play under the plane tree (noon); strollers
and swallows at the fountain (blue hour); the tea house fills, stools down, a backgammon board
clacks (evening); an owl wakes in the gate pines and the four-o'clocks glow open (midnight).
Saatli holds five hours at once. A lamp lit with a glass of another colour wakes its corner at
the wrong hour (an owl on the market awning at noon): harmless, funny, relit for free. Trigger:
each lamp's hour in its glass's band → `lamps_ok` (latched).

**F3 · Gündöndü / Sunturn.** Up the tower. Send Lokum to the **face lamp** behind the frosted
glass (companion interactable): it takes Grandpa's 18:47; the great face, now in its pool, swings
to 6:47 and stands still (a kept light holds counters, R6.7). Set the astrolabe in the pedestal:
the five lenses chime, and for the first time **the sky turns**. The player turns from 05:17 into
the first sunrise of the game; as the sky passes dawn and noon, those two pools go quiet and their
corners simply *are* the town's hour. At 18:47 the sky reaches Grandpa's evening: the face lamp's
pool goes quiet, the clock strikes, the face lamp's shutters close and the five lamps' shutters
close with it (grandpa's mechanism), and from then on the whole town and the clock run on the
sky's hour, ticking. The last line appears in the notebook: *"Zaman, paylaştığın kadar senindir."*
Free play over the full day; the ring bench starts the credits.

**Second right answer:** none needed (F2's lamps accept only their lens; the order is free).
**Possible flourish, not v1:** where the five 4 m pools would overlap in an encore, their hours
could blend (the director's mixing and eclipse idea), once it is a taught rule.
**Stays:** the return, the turn, the town waking, the notebook line, credits. **Changes:** F2 is
new; the clock first holds Grandpa's evening and starts when the sky catches up with it.
**Assets (about 1 day):** five `fin_festival_lamp` with band glasses; face lamp and shutters;
the corner states reuse the finale's townsfolk schedules (already planned for the full-day turn,
now `clock: here`).

---

## Summary: puzzles per chapter

| Ch. | Puzzle | Needs the rule? | Second right answer |
|---|---|---|---|
| P | P1 Lokum'u Uyandır / Wake Lokum | no (teaches the flame) | — |
| P | **P2 Kedinin Akşam Yemeği / The Cat's Supper** | **yes** (Grandpa's 18:47) | walking Lokum within 1.2 m of the pot |
| P | P3 Saatlerin Odası + Merdiven Altı / Room of Clocks, Under the Stairs | no (delight + send) | — |
| P | P4 Saat Odası / The Clock Room | no (reward, foreshadow) | — |
| I | I1 Horoz / The Rooster | no (sky) | — |
| I | I2 Ateşleyici / The Burner | teaches kindling | — |
| I | **I3 Durgun Hava / The Calm** | **yes** (kept hour) | light at the basket, or calm at the sock, or a taper |
| IV | IV1 Kayıkçı / The Ferry | no (sky) | — |
| IV | **IV2 Şafak Şadufu / The Dawn Shaduf** | **yes** (Dawn lens) | dawn taper at the mat |
| IV | IV3 Işık Aktarması / The Light Relay | no (sky) | — |
| IX | IX1 Fenerci / The Lamplighter | yes (the valve reads the flame's hour) | — |
| IX | **IX2 Dört Saatli Sokak / The Street of Four Hours** | **yes** (four hours at once) | clockmaker 21:00–22:00; puppeteer kept |
| IX | IX3 Dişli Takımı / The Gear Train | no | — |
| X | X1 Maymunların Takası / The Monkeys' Trade | no | Dawn pool at the pool |
| X | **X2 Taş Fenerler / The Stone Lanterns** | **yes** (Noon lens) | Noon taper at a drift |
| X | **X3 Tütsü ve Çan / Incense and Bell** | **yes** (kept light holds the ember) | hold the ember, or hold the doors |
| XII | XII1 Gelgit / The Tide | no (sky) | — |
| XII | XII2 Fener / The Lamp | Lokum lights it | — |
| XII | **XII3 Kayıp Tekne / The Lost Boat** | **yes** (beam hour, Blue Hour) | — (four funny wrong lenses) |
| F | F1 Dedemin Akşamı / Grandpa's Evening | flame from flame | — |
| F | **F2 Beş Fener / The Five Lamps** | **yes** (five lenses) | — |
| F | F3 Gündöndü / Sunturn | the sky turns | — |

## Notes on deviations (details in the final report)
- P's rule lamp is the **lantern over the workshop door**, not a lamp inside: the workshop is
  locked behind the cat, so a lamp inside cannot serve the first rule puzzle; the door lantern
  keeps the memory (Grandpa's workshop, the evening he left) and puts the rule at minute 3–6.
  Fallback if the director prefers the interior lamp: keep the fish puzzle outside and put the
  cat in the cupboard gap inside (she goes to her supper bowl under the lamp), at the cost of the
  rule arriving at minute ~6 and no rule puzzle outdoors.
- Grandpa's hour is **18:47** (sunset that evening), not entry A's 19:40: it falls in the
  honey-amber band, distinct from the blue-hour band at 19:30–21:00.
- I's calm window moves to 05:20–05:50 so that calm and light can never meet in the sky.
