# Brief: THE STREET, ROUND 3 — the lane, the land, the small hours, and the signs of place

From the creative director, 2026-11-28. You are the environment artist of an atmospheric 2.5D side-on game for
adults: one street of an old hill town on the Aegean coast of western Turkey, autumn 2004; its mechanic is light
(every flame keeps the hour it was lit in). You continue the street built from generated pieces in
`pipeline/previz/street/` (two rounds done; finals `previews/street/sokak_gurup.jpg` and `sokak_varis.jpg`).
Six strangers gave round 2 seven of ten (dusk) and under six (arrival). This round takes it to "a person stops".

**The account's weekly usage is nearly spent: work lean.** Read only what is listed. Small test renders (960 wide,
32 to 64 samples), ONE render at a time on this machine (4 cores), at most eight test passes per lighting, then one
final per lighting at 1920 × 1080 and 128 samples. Look at every render you make (open the file) before the next
change. Keep `pipeline/previz/street/PROGRESS.md` current after every pass (a restart must lose nothing). Never run
a state-changing git command.

## Read first (and nothing else unless a step needs it)
- `pipeline/previz/street/PROGRESS.md`: its top section (round 2) and the piece notes.
- `docs/design/DIRECTOR_NOTES.md` **§25 (binding: 25.1 what is wrong at 1:1, 25.2 the ten rulings, 25.3 the order)**;
  §18 (morning and evening are never mirror images) and §17.4 (where the mountain stands) only if you need them.
- `docs/handoff/reports/street__first-frames.md` (one page: what strangers said).
- The code you continue: `pipeline/previz/street/{layout,build,render,post,skyworld,fronts,pieces}.py`.
- For the land: `pipeline/vista/` has a terrain model with the mountain to the north (read its README or module
  docstrings only as far as you need to take a ridge from it; a simple displaced ridge of your own that follows
  §17.4 is acceptable if taking it costs more than an hour).

## Where you write
`pipeline/previz/street/**`, `previews/street/**` (test passes as `previews/street/passes/r3_NN_<light>.jpg`), and
your report `docs/handoff/reports/street__round3.md`. Nothing else.

## What to do, in this order (each item names its ruling in §25.2)
1. **The lane is real stones (7).** Replace the tile and every painted reflection with geometry: rounded cobbles
   of uneven size instanced over the lane (fan arcs or loose rows, a few sunken, a shallow gutter line, a kerb, one
   worn doorstep at his door). Dusk: wet (freshly sprinkled; low roughness on crowns and in the joints, so the
   lantern and the lamp reach the eye as broken glints, by ray tracing). Arrival: dewed and darker, a thin low mist
   lying in the lane. A generated paving patch may arrive later (`pipeline/_explore/street_kit/round2/
   env2_paving_patch/`): if it is there when you start, use it; if not, do not wait.
2. **The land comes into the frame (8).** Behind the town the mountain, north of it: a real ridge with spurs and
   ravines. Dusk: its summit still holds the last rose light, everything below it is in blue shadow. Arrival: a
   dark mass against the stars. The far town in three true ranks from different pieces (the two hill blocks, turned
   and tinted facades), thinned by depth alone: no blur except the lens's own, no flat grey band, no dune, no giant
   plants. The tower: keep its top above the roofs, hide its foot behind roofs (never fog), remove its ivy and the
   pale curved shape at its foot (a new clock tower piece may arrive later: `env2_clock_tower`).
3. **The arrival is the small hours (1, 2).** Remove the glow on the right: at 05:17 on 7 October 2004 the sun is
   23° under the horizon. Moonlight gives values only: silver walls, grey-brown roofs (no red), deep shadows; colour
   returns only inside a flame's pool (do it in the light, or in `post.py` with a mask of the flames' own
   contribution; say which). Every house shut: shutters closed, the grocer's roller down, the chairs tipped against
   the table. **The baker is up:** the stair climbs to his door, the door stands open, his light spills down the
   steps, steam above his chimney is lit from below, a figure's shadow moves behind frosted glass (a simple shape
   is enough behind frosted glass), two trays of loaves cool on the terrace wall (built simply until
   `env2_bread_rack` arrives).
4. **His lamps and the town's lamp (4).** The old lamp at the stair's foot and one more up the stair are HIS oil
   lamps: both dark at the arrival, with the moon on their glass. The town's own light is electric: add ONE cold
   mercury fitting on a plain pole or wall arm with its wires, off to one side, burning pale at both hours, its pool
   never touching his lamps and never the brightest thing. Dusk: the lamp at the stair's foot burns with a real
   flame and a real pool on the steps; the one further up is dark. The yellow cap goes.
5. **His house is the only dark house in a lit row (5).** Dusk: neighbours' rooms come on (rooms, not cards: a
   wall, a curtain's edge, a lamp out of sight); his windows are shut and black; his lantern burns. On his
   doorstep, inside the lantern's pool: a pair of worn men's shoes, side by side, toes to the street (a mourning
   custom; build them simply and truly, about 28 cm long; they must read at 1920 and be unmistakable at 4K).
6. **Signs of place by our own hand (6).** A board at the grocer lettered **BAKKAL** and one at the baker lettered
   **FIRIN**: hand-painted block capitals, worn, dull red or dark green on cream; a font installed on this machine
   that has the Turkish letters (`fc-list`; no downloads); letters about 22 cm tall. No other writing anywhere.
   A far minaret arrives later with `env2_mosque_small`; do not build one.
7. **The right third.** It was "a black mass" to six of six. With the pieces you have: the shop's room lit by one
   bare tube (cold green-white), real things on real shelves (tins, jars, bottles, sacks of different shapes;
   labels are plain colour without writing; never rows of equal boxes), crates of produce by the door; at the
   arrival the roller is down and the wall takes the moon; the right edge ends in a pale plaster plane, not in black.
8. **Life at its true size (9).** One cat, 45 cm tall sitting, in profile, inside the lantern's pool (the better of
   the existing cat pieces; never the loaf). Traces of people: glasses left on the tea-house table, washing on one
   line, a bicycle. Nothing is ever placed smaller than life.
9. **Remove (10):** the loaf cat, the pastel boxes, the wavy black wet shape, the glowing bar puddle.

## Check yourself
- `python -m judge frame <final> --out previews/street/judge/<name> --regions previews/street/judge/regions_sokak.json
  --day` (dusk) or `--night` (arrival), from `pipeline/`: quote the numbers beside round 2's (in PROGRESS.md).
- Squint test on each final: four shapes (sky, land and far town, the front row, the lane). The lantern is the
  first thing seen in both. At the arrival nothing warm exists outside the lantern's pool and the baker's light.
- Open both finals at 1:1 in four quarters and name the weakest area of each quarter in your report.

## Final answer (plain text; it is saved as your report, at most 70 lines)
Per item 1 to 9: done / partly / not, and how (one or two lines each). The judge's numbers beside round 2's. For
each final: the three weakest areas left, frankly. Which round 2 kit pieces would now help most. Render times. What
you changed in the code that the PC needs to know (the 4K brief `docs/handoff/briefs/street_pc_finals.md` runs the
same package there): say it in three lines.
