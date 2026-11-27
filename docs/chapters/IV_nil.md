# Chapter IV — Nil, "Öğle Güneşi Tapınağı" (Temple of the Noon Sun)

Director's brief. The chapter builder expands this to the level of `I_kapadokya.md`
(zones with x-ranges, hour-track table, state list, full asset list) before building.

- **Chapter id:** `iv_nil` · **asset set:** `nil` · **numeral:** IV · **lens:** Noon (white-gold)
- **Time arc:** 10:00 → 14:00 · **start hour:** 11:40 · **the hour:** 12:00
- **Length:** ~280 m incl. the river crossing · **Feeling:** blazing stillness outside,
  cool painted darkness inside; the chapter is about bringing the outside light *in*.

## Colour script
dominant sand gold `#E6C27A` · secondary Nile green-blue `#3E8E8C` · shadow umber-violet `#5B4266`
· accent lapis `#1F4FA8` + faience turquoise `#3FB5B0` · light white-gold `#FFF1C2`.
Interiors: deep brown-violet with faded lapis / terracotta / ochre paint that only blooms when lit.

## Sun and hour
- High sun. At 10:00 it stands screen-left at ~55°, at noon ~82° almost overhead, at 14:00
  screen-right at ~55°. Shadows are short and sweep left → right across the path. Noon is the
  only moment the obelisk's shadow shrinks onto the bronze noon mark.
- Hour tracks: **boatman** awake and mending nets until 11:15, then asleep under a palm ·
  **breeze** steady until 11:45, dead calm 11:45–13:15 (pennants hang, heat shimmer), then back ·
  **scarab** rolls its ball always directly away from the sun's azimuth (it turns round when the
  player crosses noon) · **villagers** retreat indoors toward noon · **beam in the hall**: a blade
  of sunlight from a high slit whose landing point crawls across the hall floor through the hours
  and lands on the first mirror only at noon ± a few minutes.

## Beats (left → right)
1. **West-bank village** — a dyke path under date palms; mudbrick houses with domed roofs and
   boldly painted doors and wall motifs; conical mud **pigeon towers**; water jars in the shade;
   an irrigation channel with a working **shaduf** (scenery here, mechanism later); a donkey with
   panniers; sugar cane; a cat asleep on a warm wall.
2. **The landing** — reeds, papyrus, lotus; a jetty with a brass bell; the **felucca** (hero) with
   furled lateen sail; an **ibis** fishing; nets drying. The boatman sleeps with his hat over his face.
3. **The crossing** *(ride)* — wide shot: white sail, green water with long reflections, the
   pylon growing on the far bank, fish jumping, kites circling.
4. **The avenue** — landing stage, six pairs of stylised guardian statues receding in depth, palms,
   a temple cat on a statue's paw, the scarab at work; the **pylon gate** (hero): two battered towers
   with flagpoles and big abstract painted reliefs (sun discs, lotus, birds — no real inscriptions).
5. **The forecourt** — the **obelisk** (hero, 14 m) at the centre of a ground sundial of inlaid
   bronze hour marks; the **temple door**: a stone slab hung against a big alabaster water vessel
   (the water clock, with hour rings inside); a second **shaduf** over a basin feeding a stone
   channel to the vessel — the channel has a **hole** that spurts into the sand.
6. **The hall** *(interior, cut-away)* — fat papyrus-bundle columns, dust in the air, the light
   blade from the slit; three **bronze mirrors** on pivots (one on a ledge reached by steps, one on
   the floor, one by the sanctuary door); a line of bronze studs in the floor marks the blade's
   path with a sun-disc inlay under the first mirror; a cat's eyes shine in the dark.
7. **The sanctuary** — a small chamber: the **golden disc** on the back wall and a ceiling
   painted deep blue with gold stars.

## Puzzles
1. **The ferry** *(people keep hours)* — At 11:40 the boatman sleeps and the air is still.
   The bell only makes him turn over (bubble: sun high). Turn time **back** to mid-morning:
   shadows stretch, the breeze returns, he is on his boat → he waves Lale aboard → crossing.
   Needs `boatman_awake && breeze`.
2. **The water clock** *(Lokum the plug)* — Work the shaduf (hold: dip, swing, pour). Water runs
   down the channel and spurts out of the hole; the vessel does not fill (bubble from Lale: drip).
   Paw mark at the hole → Lokum sits on it, smug; near noon a tiny rainbow stands in the last of
   the spray. Three pours → the vessel sinks, the slab grinds up (`door_open`).
3. **The light relay** *(the hour as a key, then mirrors)* — In the hall the blade of light is
   somewhere on the floor. Turning time makes it crawl along the studs; at noon it sits on
   mirror 1 and a reflected beam appears. Rotate mirror 1 (8 steps) to reach mirror 2, mirror 2
   to mirror 3, mirror 3 through the sanctuary slot to the disc. The beam updates live.
   The polite cat moves out of the beam's way.

## Set piece
The disc ignites: gold bounce light rolls back through the hall, the columns' colours wake from
the floor up, the star ceiling glitters, dust becomes a river of light → lens **Noon**.
The old **temple keeper** (broom, keys, knew grandpa) appears in the doorway and gives Lale a
blue **scarab bead** (souvenir 2). Postcard: the hall with the three-legged beam.

## Life
Donkey, ibis, cats, the scarab, jumping fish, circling kites, swaying papyrus, a child's
laughter behind a wall, washing on a roof.

## Sound
Theme `mus_nil_theme`. Ambience: river lapping, palm rustle with midday insects (thins in the
calm), cool stone interior air. Positional: shaduf creak and pour, channel trickle, sail and
rigging. Foley: sand and stone footsteps, jetty bell, mirror pivots, the slab, the beam hum.

## Hero assets
felucca, pylon gate, obelisk + sundial court, water-clock door, shaduf (dynamic), bronze mirror
(dynamic), hall columns, golden disc, mudbrick houses, pigeon tower, statues, date palms, papyrus.
