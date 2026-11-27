# Chapter F — Saatli, "Gündöndü" (Sunturn) — the finale

Two-page brief, new 2026-11-27 (the finale used to be the tail of `XII_kuzey.md`). Puzzle logic:
`CHAPTERS_V2.md` F (binding, unchanged). Story and the ending beat by beat: `GAME_BIBLE.md` §7. Layout reuses
`P_saatli.md` (set `sat`) plus the `fin` dressing; the chapter builder expands this before building.

**Two shivers** (the only chapter allowed two):
1. **The town at five hours.** The fifth lamp lit, every hour of Saatli's day is in the square at once — bread
   smoke and the simit cart, children under the plane tree, backgammon and tea glasses at the tea house,
   pigeons settling over an old couple on the fountain bench, a hedgehog in the leaves by the gate — and his
   evening under the lantern among them, and he is in none of them.
2. **The first sunrise she allows.** Her hands round his lantern; real darkness on the doorstep; then, for the
   first time in the game, Saatli's sky turns, and the sun comes out of the sea.

- **Id** `f_saatli` · **sets** `sat` + `fin` · **hour:** 05:17 fixed until his lantern is put out, then the whole
  day · **Lokum** candle out · **~120 m** (x 54 → 136) + the tower · **Grandfather's lantern** still 18:47
- **What it tells:** letting go. She hangs five lamps he made for a wedding that did not happen, gives the town
  every hour of its day at once, puts out his evening, lets morning come, and winds the clock herself.

## Three frames
- **Opening:** the town gate from the road below at 05:17, the same frame that closed P, but Lale walks *into* it
  from the right, the first time the game walks right to left. His voice reads the back of the book
  (`NOTEBOOK.md`, *Akşamlar*).
- **Closing:** the square in full morning sun from the lane's end — the P postcard framing, now in daylight:
  the plane tree, the tower with its hands moving, the simit cart open, shutters up, the tea house's stools
  down; at the workshop door a dark lantern; Lale on the ring bench under the tree with Lokum at her feet.
  Credits.
- **Poster:** the town at five hours, from the belfry: five pools of five colours in the blue 05:17 town, and the
  small honey one under the tower among them.

## Layout and dressing (over P)
- **The workshop step:** his lantern burning; **Nebahat's oil can** on her sill; **the crate** on the step with
  its lid off — five clear-glass festival lamps with shutters, each with his stamped mark, and the paper label
  *Feride — düğün — 5 fener*. **His lighting pole** (brass hook) on hooks under the eaves. The tea tray, the
  chair, the stool as in P. The workshop door open (she has the key).
- **The five corners** (each lamp: clear glass, reach 4 m, a shutter; each corner latches its own state):

| Corner | x | What it shows at 05:17 (what it waits for) | Its hour (band) | Tool |
|---|---|---|---|---|
| Bakery | 96 | shutters down, painted with a rooster; the simit cart under its oilcloth | dawn: shutters up, the simit cart rolls out, Rahmi at the door with a peel | Dawn → Lokum → taper |
| Plane tree | 80 | the lamp's hook high in the tree; a rope swing tied up out of reach | day: awnings open, children on the swing and round the mosaic | Noon → Lokum → **his pole** |
| Tea house | 66 | stools stacked on tables | sunset, blue or evening: stools down, backgammon, tea glasses | taper lit at **his lantern** |
| Fountain garden | 54 | a walled garden (a room), a gap in the wall at tortoise height, an empty bench | blue hour: pigeons home to roost, an old couple on the bench | Blue Hour → Lokum sent **through the gap**; he lights it himself |
| Gate road | 136 | dry plane leaves in the road, akşam sefası shut along the wall | night: hedgehogs out, akşam sefası open, cats curled on the wall | Midnight → Lokum → taper |

- **New for F:** the hedgehog (in the leaves); the old couple; children; the simit seller; tea house men; the
  swing; bunting **not** used (the old "one colour per lens" bunting is cut: no colour-coding as decoration).

## Beats and staging

**F1 · The five lamps (★).** Order free. Every lamp is a chapter's tool brought home.
| Try | What the player sees and hears | What it tells |
|---|---|---|
| Lift a lamp from the crate | She takes one out by its ring; the clear glass shows nothing yet. Lokum looks at the bakery shutter. | Five lamps, five places. |
| Book (J) | His sketch of the square: five small lanterns at five places, each painted in its band (the hint for every corner at once). | Which hour where. |
| **Wrong hour at a corner** | The corner wakes at the hour it was given: a midnight lamp at the bakery brings out a hedgehog under the rooster shutter; a noon lamp at the gate puts children in the road at five in the morning; a dawn lamp at the tea house brings the owner out with a broom, stools half down, nobody sitting. Relit freely. | True, harmless, a little funny. |
| Tea house: taper at **his lantern** | His lantern blooms (it gives); the taper carries 18:47 to the tea house lamp; stools come down, the tavla boards open, men's murmurs, the slap of pieces. | His evening goes to his friends. |
| Fountain garden | The gate in its wall is locked; the gap at the bottom is tortoise-sized; Q at the paw mark by the gap: Lokum goes in alone, settles under the hook, and **lights it himself** (companion interactable). Pigeons settle; an old couple on the bench. | He goes where she can't. |
| Plane tree | The hook is high; she takes **his pole** from under the eaves; Noon → Lokum → pole → lamp. Awnings open; children on the swing. | His tool. |
| **All five** (`lamps_ok`) | **Shiver 1.** The camera holds. The square goes quiet except for its five hour voices side by side, then — the one sound — **a child laughing under the plane tree**, at five in the morning. Saatli holds six hours: five lamps and his lantern. Lale stands in the middle of it; she looks at the town, then at the lantern, then up at the stopped tower. | |

**What she understands** is not stated. The game now allows his lantern to be put out (`snuff_if: lamps_ok`)
and **never prompts it**: no glyph appears at his lantern until the player is within 1 m and holds E.

**F2 · Gündöndü — the rule's last act.**
1. **The hand on the lantern.** Hold E under it: she lifts both hands and cups them round the glass (0.5 s); a
   beat in which the player can still let go of the button (release before 0.6 s → she lowers her hands).
2. **The dark.** She blows. His honey pool closes: the shop clock drops back to 5:17, Nebahat's window goes
   dark and shuttered, the four-o'clocks fold, the tea glasses on the tray turn back upside down if Lokum's
   light was on them. The doorstep is the darkest place in town between five lit corners. Silence; the far sea.
   The tea house lamp still burns with his fire.
3. **The first sunrise.** Raise the astrolabe: for the first time it turns Saatli's sky (`time_unlock`). Toward
   morning: the peach seam that never grew grows; the sun comes out of the sea (**shiver 2**). As the sky reaches
   each lamp's hour, that lamp's shutter closes by itself (latched, `flame_reach` 0): the bakery's first, at
   dawn. Then Nebahat's shutters open for real; she looks down at Lale, lifts the oil can from the sill and takes
   it in.
4. **The key in the clock.** Up the tower (Lokum in the bag). His crank on its nail, rubbed bright. E: she fits
   it; hold E: **forty-two turns**, a ratchet click each, the weight rising in the shaft; on the last she eases
   off (the page: *don't force the last one*). She looks out of the belfry at the sun on the sea and moves the
   hands to it — she does not look at her watch (`clock_running`). The pendulum swings; **the tick returns**,
   the first time it has been heard in the game. The clock strikes.
5. **The last line.** At the clock room window she writes in the book, standing, the book on her forearm:
   *"Bu sabah ben kurdum."* — spoken in her voice; no music under it; the tick goes on.
6. **The day.** Free play; the other shutters close as the sky reaches them; the tea house's at 18:47, when the
   real evening comes to his fire. The workshop is open; the frame on the wall can now be turned: Feride at
   nineteen on the step, two tea glasses on the tray beside her. Lokum goes to the left of the step where his
   saucer was and waits. Sitting on the ring bench starts the credits; afterwards free roaming and chapter
   select.

**Object insert:** the crank's bright place under her hand, at the first turn.

## Life and murmurs (Turkish, native actors)
Tea house: two old men disputing a backgammon move, a third telling them to shut up; the simit seller's call,
once, at a distance; children counting; the old couple: he asks if she is cold, she says no. Nebahat, in the
morning: nothing — she lifts the can.

## Camera
The square at 19 m; the doorstep at default. **During both shivers the camera holds.** At the blowing-out it
stays at Lale's full height in the frame, lantern at frame centre; it does not move in. The sunrise is played
from the belfry wide (2.39:1), then the clock room for the winding.

## Sound
No music until the tick returns; then the prologue's theme, once, slowly, on one instrument, and the credits.
The tick continues under everything for the rest of the game.

## Unsure without icons
1. **Putting the lantern out without a prompt.** The whole ending depends on the player choosing it. Supports:
   the only thing left is the stopped tower; the astrolabe raised in Saatli moves nothing (the sun mark on the
   rim pulls and stops, with a dull ratchet); Lokum, after 45 s, plods to stand under the lantern. If testers
   stall more than five minutes, the fallback is Nebahat: her real shutters open a crack at 05:17 and she looks
   down at the lantern, then at Lale. Never a glyph.
2. **The wrong-hour corners being "a little funny"** must not tip into slapstick; the art pass keeps them
   ordinary (a hedgehog at noon is just a hedgehog in the wrong place).
3. **The fountain garden's gap** is the fourth time Lokum goes through a gap alone; players know it. Fine.

## Asset delta (`fin`)
`fin_festival_lamp` (clear glass, shutter, stamped mark, two states), the crate with its label, his pole
(reuse `prg_pole` with a brass hook), hedgehog, the old couple, children, simit seller, tea house men at the
tables, the swing, shutters open, the turning hands and the swinging pendulum, Lale `blow_lantern` at standing
height and `wind_tower_clock`, the turned frame. Removed: bunting, the old closing line, festival lanterns in the
plane tree as decoration.
