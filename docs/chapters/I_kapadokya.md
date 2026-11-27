# Chapter I — Kapadokya, "Balonların Vadisi" (Valley of Balloons)

Design brief for chapter builders. Positions are scene space (TECH_SPEC §3): x right along the
path, y up, z depth into the screen. Numbers are targets; keep the order, rhythm and intent.

- **Chapter id:** `i_kapadokya` · **asset set:** `kap` · **numeral:** I · **lens:** Dawn (rose-gold)
- **Time arc:** 04:45 → 07:15 · **start hour:** 05:10 · **the hour:** 06:05 (first ray over the ridge)
- **Length:** ~260 m incl. the balloon ride · **Play time:** 10–14 minutes
- **Feeling:** waking up. Cold lavender stillness that the player personally turns into
  peach and gold. This is the chapter where the astrolabe is learned — turning time must feel
  like the best toy in the world: the village literally wakes under your hand.

## Colour script
| Role | Colour | Used for |
|---|---|---|
| dominant | peach-rose tuff `#E8B796` | lit rock, houses, ground |
| secondary | lavender shade `#8F86B8` | rock in shadow, pre-dawn everything |
| shadow | plum `#4A3A5E` | foreground, deep hollows, door interiors |
| accent | turquoise `#2FA7A0` + marigold `#E8A33D` | painted doors, nazar beads, our balloon, interactables |
| light | pale gold `#FFE2A8` | sun rays, lit mist, rim light |

Before sunrise the rock must read lavender-grey; after, the same rock reads peach. That flip
is the chapter's whole point — check it in previz at 05:10, 05:50, 06:05 and 06:45.

## Sun, sky and the things that follow the hour
- The sun rises **screen-right and behind** the far ridge, so first light rakes right-to-left
  along the path and the balloon flies into the sunrise. Long shadows fall toward screen-left
  and slightly toward the camera.
- Mood keys: **04:45** end of night (deep blue, stars, low moon on the left) · **05:20** blue
  hour (rose seam on the right horizon) · **05:50** pre-sunrise (pink-orange horizon, thick
  valley mist, cool ambient) · **06:05** sunrise (low gold sun, god rays between the chimneys,
  mist glowing) · **06:40** early morning (warm white sun, mist thinning) · **07:15** clear
  blue morning.
- Hour tracks (everything smooth, everything reversible):
  | Thing | Behaviour over the arc |
  |---|---|
  | house windows | dark → lit one by one 05:25–05:45 → off again by 06:50 |
  | chimney smoke | none → thin from 05:50 → steady by 06:20 |
  | tea tray | empty → steaming glasses from 06:15 |
  | potter | absent → at his wheel from 06:30 |
  | pigeons | roosting → restless at 05:50 → flying loops after 06:10 |
  | **wind** | strong 04:45–05:50 → **calm 05:50–06:40** → rising again; sock, kilims, grass, smoke follow |
  | background balloons (≈ 25 in mid/far) | flat ≤ 05:20 → inflating → upright ≈ 05:50 → lifting off from 06:00, staggered → high and drifting by 06:40 |
  | valley mist | thick ≤ 05:50 → glowing → thinning from 06:30 |
  | rooster (when on perch) | asleep → stirs 05:50 → **crows at first light (≥ 05:57)** |
- Computed variables: `first_light = hour ≥ 5.95`, `calm = between(hour, 5.83, 6.67)`,
  `the_hour = between(hour, 6.0, 6.2)`.

## Layout (left → right)

### Z0 · The rim — x 0…30, height 3.0 → 1.8
- Arrival on a dusty track at the valley's edge. Title card: **I · KAPADOKYA · Balonların
  Vadisi**.
- The vista: fairy chimneys marching away through four depth layers, mist pooled between
  them, a far volcano silhouette, the sky just beginning.
- Near: a dry-stone wall with apricots drying on a mat, a mulberry tree, a tethered **horse**
  (ear flick, tail swish), a hand-painted road sign with a balloon pictogram, a wayside
  niche holding grandpa's chalk sketch of a rooster and a sun (journal hint).
- Fore: thistles, a leaning fence post, grape leaves.

### Z1 · The village lane — x 30…95, height 1.8 → 0.6
- Near (z 3–7): three **rock-cut houses** carved into fairy chimneys (hero pieces): painted
  doors (turquoise, red, ochre) with carved surrounds, tiny deep windows, exterior stone
  stairs, a balcony of poles; two **pigeon lofts** high in the rock with white-painted
  geometric surrounds and roosting pigeons.
- Dressing: kilims on a line (they stream in the wind, hang still in the calm), a cold clay
  oven, a low table with the tea tray, pumpkins, stacked pots, strings of dried peppers,
  blue **nazar** beads by every door, a sleeping **cat** on a kilim (pettable).
- x ≈ 62: the **chicken coop** with a ladder **perch** and a little feed tray; a **corn sack**
  with a scoop leaning on the coop.
- x ≈ 72: the **balloonist's house** — a balloon painted on the door, shutters puffing with
  each snore, `zzz` bubbles.
- x ≈ 84: the **rooster**, pecking among pot shards. If Lale comes within 2 m he hop-runs
  a few metres further (never catchable, never leaves x 78…94).

### Z2 · Vineyard and pottery yard — x 95…140, height 0.6 → 0
- Vineyard rows running into depth (strong parallax), a scarecrow in a flat cap.
- Two brick **kilns**, drying racks of red clay pots, giant jars; the **potter's wheel** under
  an awning (potter from 06:30).
- A small stone bridge over a dry stream with three slender **poplars**.
- Fore: big jar silhouettes, vine leaves.

### Z3 · The launch field — x 140…215, flat
- A broad field ringed by rock and a low fence. In the mid and far layers the other
  crews' balloons at every stage (hour tracks above).
- x 148: the pad's **gate**, latched on the inside. Beside it a **low rock tunnel** (35 cm)
  with a brass **paw mark** in front.
- x 160…175 near layer (z 4): **our balloon** (hero): wicker basket with leather trim and sand
  bags, burner frame, envelope in marigold / indigo / cream stripes. Three envelope stages:
  flat on the grass → half-inflated lying on its side, breathing → upright and straining.
- A bundle of **tapers** hanging on the basket.
- Two **anchor ropes** to stakes: rope A at x 157; rope B at x 178, **pinned under the wheel of
  a pottery cart** somebody parked on it.
- x 186: the **wind sock** on a striped pole.
- The balloonist stands by the basket once awake.

### Z4 · The flight — ride, x 190 → 250, y 0 → 45
- Lale, Lokum (head over the basket rim) and the pilot. Camera pulls back to ≈ 40 m and
  widens; the path ahead is air. Balloons at every depth, the valley and its mist below,
  the ridge and volcano ahead.
- At the apex the balloon hovers. The astrolabe prompt appears. When the hour is in
  `the_hour`, the sun's limb clears the ridge and a ray reaches the basket.

### Z5 · The meadow — x 250…262
- Soft landing among poppies and chamomile; one last chimney with a carved niche; the pilot's
  ground crew van is NOT here (no vehicles) — instead his donkey waits with a cart.

## Puzzles and flow

State: `rooster_home`, `pilot_awake`, `gate_open`, `burner_lit`, `stage` (0…3), `rope_a`,
`rope_b`, `cart_moved`, `aboard`, `lens`.

1. **The rooster** *(teaches the astrolabe)*
   - Balloonist's door: knock → louder snore; bubble: rooster.
   - Rooster: always dodges; bubble (once): corn.
   - Corn sack: take **corn**. Use on the perch's feed tray → the rooster sprints back,
     hops up the ladder, settles (`rooster_home`). Before first light he tucks his head and sleeps.
   - Astrolabe is taught here (prompt on Lale when `rooster_home` and near the coop).
     Turn forward until `first_light` → the rooster stretches up and **crows**; pigeons burst
     from the lofts; the shutters bang open; the balloonist appears yawning, pats the rooster,
     walks to the field (`pilot_awake`). Turning time back later does not un-wake him.
   - If the player finds first light *before* feeding the rooster, nothing is lost: the
     rooster crows only from his perch, at any moment both conditions hold.
2. **The burner** *(Lokum and the flame)*
   - Gate: latched; bubble: paw. Paw mark + *Lokum* → he squeezes through the tunnel,
     head-butts the latch bar, the gate swings (`gate_open`).
   - Pilot points at the burner; bubble: flame. Take a **taper** from the bundle. Use on
     Lokum → **lit taper**. Use on burner → it roars alight (`burner_lit`): a big warm light
     throws everybody's shadow across the field; the envelope fills through stages 1 → 2 → 3
     over ≈ 10 s. (An unlit taper used on the burner: gentle wooden "not yet" tock.)
3. **The calm** *(time as a key)*
   - Rope A: hold-interact to untie (`rope_a`). Rope B: blocked; bubble: cart.
   - Cart: push it 2 m to the right (pots rattle; one wobbles and stays) (`cart_moved`).
     Rope B: untie (`rope_b`).
   - Pilot looks at the wind sock. Not `calm` → shakes his head; bubble: wind.
     `calm` → thumbs up; the basket shows the *up* prompt. Board (`aboard`) → ride.
4. **The first ray** *(the hour)*
   - At the apex, turn the astrolabe into `the_hour`. Cutscene (≈ 12 s): the sun's limb crests
     the ridge, one clean ray crosses the valley mist to the basket, enters the astrolabe;
     the first lens fills rose-gold (`lens`); the "light is caught" swell; every balloon in
     the sky is suddenly rimmed in gold.
   - Descent, landing, the pilot presses a tiny **wicker balloon charm** into Lale's hand
     (souvenir 1 appears on her pack). Postcard. Chapter complete.

**No dead ends:** corn sack and taper bundle are inexhaustible; the cart only moves right
to its stop; ropes stay untied; the ride cannot start unless everything is ready; during the
ride nothing can be dropped.

## Camera
- Rim: start on the vista (wide, 26 m), settle to default as Lale walks.
- Lane: default; ease up and back slightly at the pigeon lofts so they are in frame for the scatter.
- Field: 19 m, a touch higher, so the balloon envelope fits when upright.
- Shots: rooster crow (quick cut-in to the perch, then the lofts, then the shutters), burner
  ignition (stay wide; the light does the work), boarding, the ride (authored arc), first ray.

## Sound
- Music `mus_kap_theme` enters at the rim after the title card; rests during the rooster beat.
- Ambience layers: valley wind (follows the wind track), dawn chorus (in from 05:40), village
  waking (in from 06:15), distant burners (from 05:20, more from 05:50).
- Positional: burner roar, tea kettle, kiln crackle (from 06:20), pigeons cooing.
- Foley: earth and grass footsteps, door knock, snore, corn pour, rooster run / crow, pigeon
  flurry, shutters, latch bar, taper catch, burner ignite, fabric filling, rope slip, cart
  roll and pot rattle, wicker creak, the swell.

## Postcard
From the landing meadow looking back: the valley full of balloons in low gold light, mist
between the chimneys, our striped balloon half-deflated beside Lale and Lokum.

## Asset list (set `kap`) — hero ★
Rock: ★chimney_house_a/b/c (rock-cut houses with doors, windows, stairs), chimney_plain_a/b/c,
chimney_cluster_mid_a/b, ridge_far_a/b/c, volcano_far, rock_low_a/b, tunnel_rock, niche_rock.
Village: pigeon_loft_a/b, stone_stair, drystone_wall_a/b, fence_wood, fence_gate (dynamic),
kilim_line_a/b/c (sway: cloth), clay_oven, low_table, tea_tray (two states), pumpkins,
pepper_strings, nazar, road_sign, wayside_niche, apricot_mat, tether_post, coop, perch_ladder,
feed_tray, corn_sack, shutters (dynamic), balloon_door.
Pottery: pot_a…e, pot_stack, jar_big_a/b, kiln, drying_rack, potter_wheel, awning,
★pottery_cart (dynamic), pot_shards.
Plants: mulberry_tree, poplar_a/b, apricot_tree, vine_row, vine_post, scarecrow, dry_grass_a/b/c,
thistle, poppy_patch, chamomile_patch, grape_leaf_fore.
Balloon: ★basket, burner (with `emit_fire`), ★envelope_stage1/2/3, sandbags, taper_bundle,
rope_stake_a/b (dynamic), wind_sock_pole + sock segments (dynamic), bg_balloon_a…d (far, light),
bg_balloon_flat, bridge_stone, meadow_rock, donkey_cart.
Items: corn, taper, taper_lit, balloon_charm.
Atmosphere: mist_card_a/b (glow), smoke_puff (glow), god_ray_card.
Terrain: rim track (0–30), lane (30–95), yard (95–140), field (140–215), meadow (250–262),
valley floor far plane, plus far ground under the ride.
Creatures: rooster, pigeons, horse, cat (tabby on kilim), balloonist, potter, donkey.
