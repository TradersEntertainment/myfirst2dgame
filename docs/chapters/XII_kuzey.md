# Chapter XII — Kuzey, "Kuzey Feneri" (The North Light)

Two-page brief, rewritten 2026-11-27. Puzzle logic: `CHAPTERS_V2.md` (binding, unchanged). Story:
`GAME_BIBLE.md` §5 XII. The finale has moved to `F_saatli.md`. The chapter builder expands this to the level
of `I_kapadokya.md` before building.

**The shiver:** *a boat comes home, not the one awaited.* The great lamp, lit from the fire Signe keeps for
her drowned husband and turning in the rhythm grandfather let stop, sweeps eight o'clock in the evening
across the fog; a blue lane opens; a small boat's lantern turns in it. On the pier the old keeper takes one
step toward the end of the boards — the same kind of boat, a lantern at the bow — and it comes out of the fog
and it is a young man, soaked, rowing. She makes his rope fast. Then she sits him in the second chair.

- **Id** `xii_kuzey` · **set** `kzy` · **lens** Midnight (aurora green `#8AFFC8`) · **arc** 22:30 → 01:30 ·
  **start** 22:40 · **hour** 00:00 · **Lokum** lit at 22:40 · **~270 m + a tall lighthouse** · **motif:** tarred
  wood, brass and aurora
- **What it tells:** the turn. Grandfather, the winter's winder of this light, was in Signe's house when the
  clockwork was due; the light stood still; a light that does not turn is another lighthouse; Halvor's boat
  went onto the skerry. Signe has lit a lantern in her window at eight every evening since, and set two
  places. Lale winds the clockwork he did not, brings a stranger home, sees her grandfather's door lantern
  hanging in Signe's window, and loses the simple shape of her anger.

## Three frames
- **Opening:** the fjord village at 22:40, wide: red cabins on stilts, cod racks like ribs against the snow, the
  dark lighthouse on its skerry, a faint aurora arc, fog lying on the water beyond the point; on the pier, a
  big old woman ringing a fog bell with long pulls and then standing still to listen.
- **Closing:** from the lighthouse gallery after midnight: the beam turning green-violet through the aurora's
  curtain; far below, the pier, the young man's boat tied up, and Signe's window — a blue lantern and, behind
  it, two people at a table.
- **Poster:** the lighthouse beam carrying a blue lane through grey fog toward the pier, the boat in the lane,
  the old woman at the end of the pier with her hand on a cleat, the aurora above all of it.

## Colour and light
Tarred black timber, red-oxide cabins faded to brick, snow blue, brass dull; saturated only in the aurora, the
lamps and the hour-light. Polar winter night: low moon, hard stars, aurora building through 23:30, **surging
23:45–00:15**, fading by 01:00, reflected in the fjord. **Hour tracks:** tide high at 22:30, **low 23:00–23:40**,
high by 00:30 · fog lies on the sea all night (its banks answer only to the beam's hour; the sea never parts) ·
cabin windows (electric) lit until about 23:30 · sauna smoke until midnight (stove behind its door) · the lost
boat drifts in the fog until a blue-band beam reaches it.

## Beats (left → right)
1. **The village:** the quay, stilt cabins with white frames, cod racks, nets, crab pots, a sauna hut with a
   bucket by the door, a kick-sled, a cat in a window, a reindeer breathing clouds.
2. **The pier:** long plank pier, boats at their moorings, a fog bell on a post. **Signe's cabin** at the root of
   the pier: **her window lantern** on an iron bracket stamped with **a sun over a key** (fixed flame **20:00**,
   blue glass); inside, a table set for two, one photograph on the wall (a big young man on a gunwale).
   Puffins asleep on a rock; a seal's head.
3. **The causeway:** awash at high tide, weed and starfish at low.
4. **The skerry:** rock, a boathouse, the lighthouse (white tower, red band, iron gallery), the base door, the
   **bucket hoist** with crank and paw mark.
5. **Inside the tower (four flights):** the keeper's old bunk, a stove (behind its door), sea charts, and on the
   wall the light's **character chart**: long–short–short. Secret: on the bunk's frame, scratched small, a
   tally of four-hour marks for one winter, ending in the middle of a row.
6. **The lantern room:** the great lens (concentric glass rings in brass), frosted; the lamp; a clockwork with
   a three-tab **shutter drum** and a **winding crank**; the hand-wheel that aims the beam (8 steps, one exactly
   on the boat); a **taper bundle**.

## Puzzles and staging
**Opening:** title card; his page read over the village (`NOTEBOOK.md`). The refrain does not come.

**At the pier:** Signe rings the bell, listens, rings. When Lale comes near, Signe sees the astrolabe; looks at
Lale's face a long time; goes into her cabin; comes back with **the lighthouse key and the clear glass in one
hand** and holds them out. Lale sets the glass in the rim. (Signe's lantern in the window is visible behind
her the whole time: **this chapter's object insert** is its bracket — the stamped sun over a key — at the moment
Lale first takes a taper to it, matched in framing to the insert of P.)

**XII1 · The tide (sky; a lock).** Turn to low tide; the sea draws back; the causeway shows; tested on entry.

**XII2 · The lamp.** Lokum onto the hoist's paw mark; he climbs into the bucket; Lale cranks (hold) and his small
lantern rises up the white tower against the aurora. Upstairs: wipe the lens three times; **Lokum lights the
great lamp** when settled at the wick (he repeats whenever he is there with a different hour; the lamp also
takes a taper); set the drum's tabs to long–short–short from the chart; **wind the clockwork** (hold: the
ratchet, the weight rising) → the beam sweeps out in its rhythm (`lamp_lit`).
*Meaning:* her hands do what his did not. The game says nothing about it.

**XII3 · The lost boat (★).**
| Try | What the player sees and hears | What it tells |
|---|---|---|
| The beam at 22:40 (start flame) | The beam crosses the fog; the banks stay; somewhere in them a small lantern drifts; the boat's horn, far. | It needs another hour. |
| Book (J) | His sketch: the pier, a lantern in a window, painted **blue**. | Her hour. |
| **Dawn** beam | The fog thickens pink along the beam (sea-smoke); the horn sounds again, lost in it. | Morning makes it worse. |
| **Noon** beam | A clean lane; the boat drifts in it; the young man eats bread on deck and **waves** at the light. | A clear sea isn't a reason to come home. |
| Evening / Midnight beam | Fog stays. | |
| **Deducible answer** | Taper from **Signe's lantern** → Lokum (the younger flame gives; his glass turns blue) → he lights the lamp at **20:00**. Aim the wheel to the boat's step. **The shiver** (above): the lane, the boat turning, Signe's step, the young man, the rope, the chair (`boat_home := sweep.boat && hour_at(boat, 19.5, 21.0) && rhythm.done`). | Homecoming is an hour. |
| *Second answer* | The Blue Hour lens. | |

**When the boat is in:** if Lale comes down, she kneels by the soaked young man on the pier, takes his wrist and
counts against her watch (the only time she uses it for what it is for). Signe brings a blanket and leads him in
to the second chair.

**Set piece:** turn the sky to midnight; the aurora surges and its curtain sinks through the beam; the beam goes
green and violet; the glass in the rim takes the colour → lens **Midnight**. **Lale's line:** *"Akşamları fener
yakar, sabahları saat kurardı. Bir gece için."*

## Murmurs (Norwegian, native actors)
Signe: almost nothing; to the young man, ordinary scolding and soup. The young man: chattering teeth, one word
of thanks. The village: a radio's weather forecast behind a cabin wall, then off.

## Unsure without icons
1. **Taking fire from Signe's lantern.** It is a fixed flame that never takes, and the taper bundle is upstairs.
   The sketch (blue lantern in a window) and Lokum's crane at it carry the deduction; the Blue Hour lens is the
   safety net. Test whether players think of the keeper's own lamp.
2. **"Not the one she waits for"** relies on Signe's single step and the boat's likeness to Halvor's in the
   photograph. Players who did not look at the photograph get only the rope and the chair. Accepted.
3. **The two lanterns' sameness** depends on the inserts being framed alike in P and XII and on the stamped
   mark reading at insert scale. Art must prove it.

## Asset delta (set `kzy`)
Signe (bell, listen, long look, give key and glass, step, make fast a rope, lead in, pull out chair); the young
man (row, wave with bread, shiver, sit); Signe's cabin interior with table for two and photograph; her window
lantern on the stamped bracket; seven fog-bank meshes (two states); boat paths (home, drift) and horn; beam tint
by band. Removed: the red-tassel souvenir, all bubbles, Lokum's knitted shell-cosy.
