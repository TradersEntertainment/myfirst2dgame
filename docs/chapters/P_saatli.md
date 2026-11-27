# Chapter P — Saatli, "Duran Saat" (The Stopped Clock)

Design brief for chapter builders. Positions are scene space (TECH_SPEC §3): x right along the
path, y up, z depth into the screen. Numbers are targets; keep the order, rhythm and intent.

- **Chapter id:** `p_saatli` · **asset set:** `sat` · **numeral:** — (prologue) · **hour:** 05:17, fixed
- **Length:** ~160 m of main path + interior and tower branch · **Play time:** 6–8 minutes
- **Feeling:** the held breath before dawn. A town that is waiting. Blue, hushed, tender;
  every warm light is precious. The player lights the first real warm light themselves.

## Colour script
| Role | Colour | Used for |
|---|---|---|
| dominant | pre-dawn blue `#2E3F6E` | sky, ambient, cobbles in shade |
| secondary | lavender stone `#7B7FA6` | walls, tower, roofs |
| shadow | deep indigo `#171C36` | foreground silhouettes, alleys |
| accent | window amber `#FFB65C` | lit windows, lamps, Lokum's candle, interactables' trim |
| light | horizon peach `#F3B48A` | the band of sky over the sea that never grows |

Painted wood accents in Aegean blue, sage green and ochre (doors, shutters). Geraniums red.
Interactables carry a touch of marigold/brass so the eye finds them.

## Light (fixed)
- No sun (8° below the horizon). A thin peach glow low in the far right sky over the sea.
  A sliver moon high on the left gives a faint cool rim (≈ 0.12 lux). Stars fading.
- Sky light cool and soft. Low sea mist in the lower town (height fog under y ≈ −2).
- Practicals: 3 street lamps (≈ 15 cd, warm), 5–6 lit windows (amber, 8–12 nits), the bakery
  (strongest warm area in the square), later Lokum's candle (12 cd) — which, in the dark
  workshop, must visibly flood the room.
- In the finale the same scene gets a real sunrise; build nothing that only works in the dark.

## Layout (left → right)

### Z0 · Lale's doorstep — x 0…14, path height 2.6 → 2.3
- Near (z 3–5): **Lale's house** (hero): two storeys of stone, a wooden bay window (cumba) on
  brackets glowing amber, Aegean-blue door, three steps with geraniums in olive-oil tins, a vine
  pergola reaching over the lane, a bench, a boot scraper.
- A tabby **cat** sleeping on the garden wall (head-follow when Lale passes; pettable).
- Fore (z −3): fig branches top-left, a wall corner with pots bottom-left.
- Start: door opens, Lale steps out, closes it softly, looks at the sky.

### Z1 · The lane — x 14…46, height 2.3 → 0.9 (gentle descent, a few broad steps)
- Near: four houses in a row (variants: whitewash + blue shutters, ochre plaster, bare stone
  with a green door, a narrow one with an outside stair). One window "snores" (shutters puff,
  a `zzz` bubble). A wall niche with a sleeping pigeon.
- A **street lamp** on an iron bracket with a **moth** circling it. A laundry line crossing
  to a foreground post (sheets, a striped shirt, socks).
- A **simit cart** under a tarp (red wheels showing) — awake in the finale.
- A black cat walking the wall top, pacing Lale for a few metres.
- Mid (z 10–40): roofs stepping down the hill, two cypress trees, a slim stone bell tower.
  Far (z 250+): the sea line, two fishing-boat lights, the peach band.
- The **clock tower** is visible ahead in the mid layer from the first screen and grows
  as we walk — the landmark that pulls the player right.

### Z2 · The fountain — x 46…62, height 0.9 → 0.4
- Near (z 3): a marble **public fountain** set into a wall: carved arch, brass spout with a
  thin trickle (positional water loop), a brass cup on a chain, moss at the basin.
- Beside it a tin **bucket of small fish** with a chalk note showing a cat pictogram
  (someone leaves fish for the street cats). → **item: fish**.
- A stone bench, a plane-tree sapling in a ring of whitewashed stones.

### Z3 · The square — x 62…100, height 0.4 → 0 (flat flagstones)
- The space opens: camera eases back (distance 19 m).
- Centre-right near layer (z 5): the great **plane tree** (hero, 11 m) with a ring bench.
- Ground: flagstones with a faded **compass-rose mosaic** of twelve points (foreshadows the dial).
- Left near: the **tea house** (closed; stacked stools, tables upturned, a hanging sign).
- Right-back (z 7–9): the **clock tower** (hero, 18 m): square stone shaft, arched belfry, clock
  face with hands frozen at **5:17**, dark. A swallow's nest under the cornice.
- The **bakery** on the far side (z 8): the one bright window, a baker's silhouette kneading,
  warm light spilling over the stones, a curl of chimney smoke. He waves if Lale waits.
- A notice board, a hand cart, crates of lemons, a white-and-ginger cat on the ring bench.

### Z4 · The workshop door — x 100…112 (at the tower's foot)
- A small stone annex with a painted sign of a clock face and the word SAATÇİ.
  A heavy wooden **door, locked**. Under the eaves, a row of cold lanterns.
- On the step: **three flowerpots** (small, medium, large; the large one has a marigold rim).
  A ginger **cat** sits on the large pot.

### Z5 · Workshop interior — entered through the door (portal); cut-away room at z ≈ 4…8
- The front wall is absent (diorama cut-away); camera moves in (distance 11 m, FOV unchanged).
- Dark at first, lit only by blue window light and a sliver of amber from the street.
- Furnishing: workbench with loupe, tiny tools and an open movement; **dozens of clocks** on
  the walls, all stopped; a tall pendulum clock; shelves of gears and springs in jars; a brass
  telescope by a round window; grandpa's armchair with a knitted blanket; a cold iron stove;
  a framed photograph (grandpa, small Lale, Lokum); a hanging oil lamp, unlit.
- On the desk: a **box of matches** (item) and the **notebook** (glints once the room is lit).
- By the stove: **Lokum asleep** in a wicker basket, his lantern dark.
- At the back: an iron **stair gate**, latched from the other side; next to it a low cupboard
  gap (30 cm) with a brass **paw mark** on the floor in front of it.

### Z6 · Tower stairs — stairs branch, x 104…118, y 0 → 12 in three flights (cut-away)
- Narrow wooden stairs zig-zagging in the cut-away shaft; arrow-slit windows show the town
  dropping away and the unchanging peach band. Ropes of the clock weights hang still.
- Lokum rides in the pack here.

### Z7 · The clock room — y 12, x 104…118
- Big brass and iron wheels, the motionless pendulum, the back of the clock face (frosted
  glass, reversed numerals, faint blue light through it), two bells above.
- A brass **pedestal** with a round socket in the middle of the room.

### Z8 · The town gate — x 130…160, height 0 → −1.5 (after a fade from the tower)
- A stone **gate arch** (hero) in the old town wall, a road falling away to the plain, a
  milestone, wind-bent pines, the first birds — still silent.
- Walking through the arch completes the chapter.

## Puzzles and flow

State variables (names are suggestions): `cat_fed`, `has_key`, `door_open`, `lokum_awake`,
`room_lit`, `gate_open`, `astrolabe_set`.

1. **Key under the pot** *(teaches interact, carry, use)*
   - Door: interact → rattles; bubble: key.
   - Small / medium pot: tilts, nothing (a snail under the medium one retreats into its shell).
   - Large pot with cat: cat flattens its ears; bubble: fish.
   - Fountain bucket: pick up **fish**. Use on cat → it hops down, eats, purrs (`cat_fed`).
   - Large pot: lift → **key** (item). Use on door → `door_open`, door swings, portal active.
2. **Wake Lokum** *(teaches the companion and the flame)*
   - In the dark room the desk glints: pick up **matches**. Use on Lokum's lantern →
     the candle catches (`room_lit`): warm light blooms across the room, every clock face
     glints, long shadows wheel. Lokum's eyes open, he stretches, the bell tinkles
     (`lokum_awake`); from now on he follows.
   - The notebook now glints: interact → the journal opens on grandpa's note (the game's
     only paragraph of text) and closes; the journal key is taught.
3. **Under the stairs** *(teaches sending Lokum)*
   - Stair gate: interact → latched; bubble: paw.
   - Stand on the paw mark, press *Lokum* → he squeezes through the gap, a clunk, the gate
     swings open (`gate_open`), he comes back out looking pleased.
4. **The clock room** *(reward)*
   - Pedestal: interact → Lale sets the astrolabe in the socket (`astrolabe_set`).
     Cutscene (≈ 14 s): the astrolabe opens like a flower; twelve empty lens sockets wake one
     by one with a rising scale of glass chimes; a soft beam projects grandpa's map on the
     frosted clock face; the **game title** fades up over it — GÜNDÖNDÜ · SUNTURN — and the
     first dot of the route glows. Lale takes the astrolabe back. Fade.
   - Fade in at the town gate (Z8). Walk out. Chapter complete → journal map → Chapter I.

**No dead ends:** every item returns to its origin if dropped out of reach; the fish bucket
never empties; the cat can be fed at any time; nothing can be done out of order in a way
that blocks progress.

## Camera
- Default follow per TECH_SPEC §8. Square: distance 19 m, a little higher. Interior: 11 m.
  Stairs: follow vertically, slight upward look. Clock room: 13 m, centred on the pedestal.
- Shots: opening (start wide on the sea and the tower, settle on the doorstep), lantern
  lighting (slow push-in on Lokum, then ease back), astrolabe cutscene, gate (wide, low).

## Sound
- Music `mus_pro_theme`: enters only when Lokum's candle is lit; before that, ambience alone.
- Ambience: pre-dawn hush, far sea, a loose shutter; **no clock tick anywhere** — and where the
  tower should tick there is a noticeable hole of silence.
- Positional: fountain trickle, bakery murmur, moth at the lamp (tiny), stove tick (after lit).
- Foley: cobble footsteps, wooden stairs, door, key, pot scrape, match, candle catch, cat
  meow/purr, bell tinkle, gate latch, astrolabe set, chime scale, title swell.

## Postcard
The square from the lane's end: plane tree, tower with dead clock, the bakery's glow, Lale
and Lokum small in the middle, the peach band behind. (In the finale the same framing at sunrise.)

## Asset list (set `sat`) — hero ★
Buildings: ★lale_house, house_a…d, ★clock_tower, workshop_annex, tea_house, bakery,
★town_gate, town_wall_seg, belltower_far, roofs_cluster_a/b (mid), lower_town_far.
Street: street_lamp, laundry_line, simit_cart, ★fountain, fish_bucket, bench, notice_board,
hand_cart, lemon_crates, geranium_tins ×3, flowerpot_s/m/l (dynamic), boot_scraper, pergola_vine,
stools_stack, tea_table, milestone, compass_mosaic (ground decal mesh).
Trees and plants: ★plane_tree, plane_sapling, fig_branch_fore, cypress_a/b, pine_bent, ivy_patch,
weeds ×3.
Interior: workshop_room (cut-away shell), workbench, wall_clock ×6 variants, pendulum_clock,
gear_shelf, telescope, armchair, stove, photo_frame, oil_lamp, wicker_basket, stair_gate
(dynamic), cupboard_gap, paw_mark, stair_flight, tower_shaft (cut-away), clock_gears ×4,
pendulum_big, clock_face_glass, bells, ★astrolabe_pedestal.
Items: fish, key, matches, notebook.
Terrain: cobble lane segments with steps (x 0–62), square flagstones (62–112), gate road
(130–160), plus sea plane and horizon band for the far layer.
Creatures: cat ×3 variants, pigeon, moth (particle), snail, baker.
