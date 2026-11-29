# The play line from generated pieces, stage 1 — the pieces we have stand on the rule's points (study and fit)

From the creative director, 2026-11-29. One technical artist who is also an engineer (Blender by code). You work in
the main checkout `/home/user/myfirst2dgame`, in new folders of your own only (see Rules).

## The owner's order (binding)
He watched the game on his PC and wrote: **"ekrandaki her şey tripo ile yapılacak … şu an lambalar çizgi gibi,
direkler falan, her şey, bastığımız zemin dahil"**: everything on the screen is made from pieces of the generator
(Tripo); today the lamps are lines and the posts too; the ground she steps on is included. Shapes built by code are
stand-ins from now on. This replaces item 1 of `docs/handoff/briefs/feel_lab_passS2b_iron.md` (iron modelled by
code); read that brief all the same: its picture of the iron, its rule that **no strike point moves** and its rule
that **a strike point is findable in the dark by metal worn bright** all stand.

## What exists
- Generated pieces, paid for and on disk: `pipeline/_explore/street_kit/round1/<id>/model_2k.glb` with
  `model_preview.webp` and `manifest.json`: `env_lamp_post` (lantern fixed on top, a ladder bar),
  `env_wall_lantern_arm` (forged wall arm with a hanging lantern; its panes came back white), `env_shop_sign`
  (arm and blank board, one mesh), `env_bell_bracket` (bell, bracket and pull chain, one mesh),
  `env_bollard_chain` (a rubble-stone bollard with an iron ring), and stone: `env_step_street`, `env_garden_gate`.
  How the street behind the lane ingests, scales and lights such pieces: `pipeline/previz/street/` (read it and
  reuse its ways; do not edit it).
- The play line: the lab's strip in `Sunturn/Source/Sunturn/Shell/Demo/st_feel_lab.{h,cpp}` (read only) and
  `native/demo/build/gcc20/feel_tool dump-strip` (already built for you; do not rebuild, another agent uses it).
  The game today: `docs/handoff/pc_runs/2026-11-29/feel_lab_roundN/hit_*.jpg` (open four of them first: the pale
  rods, boards and blocks are what the owner means).
- Coming later from the generator, when the owner approves it on his PC: `docs/design/env/play_line_kit_round3.json`
  (a lamp post with an arm and no lantern, an arm post, a rung post, an open lantern, a bell alone, a tin sign, a
  marble bollard, her pole, two wall lengths, a wall corner, a pier) and round 2's paving patch and kerb. Build
  your fit so that a new piece drops in by one line of a table.

## What to build (code in a new package `pipeline/playkit/`)
1. **The table of the play line.** Every thing on the play plane that is iron or stone, by kind: where its foot
   stands, its size, its rule points relative to its foot (port, bar, bracket, crown, cap, the bell's mouth, the
   board), which of its parts move and about which pivot. From the code and `dump-strip`, in numbers.
2. **Ingest and fit, by code.** Load a piece, clean it, cut what must move by itself from what holds it (the lantern
   from its arm, the board from its arm, the bell from its bracket: the hanging links are the cut), set the origin
   at the foot or the pivot, and fit it so that **the rule's points lie on the piece's own features** (the bar on
   a bar, the port at the lantern, the cap on the bollard's top). Fit by scaling a shaft's length or by joining
   two pieces (a post's column, the wall arm, its lantern), never by moving a point. Where no honest fit exists,
   say so and name the round 3 piece it waits for. The lantern's white panes go (our flame and glow must show
   through the frame). Two or three variants per kind where the pieces allow it (mirrored arm, another height),
   chosen along the strip by a seeded choice, so that a row of posts is not a row of copies.
3. **Look at them as the game sees them.** Render every fitted piece from the game camera's side (distance 21 m,
   vertical field of view 24.7 degrees, transparent ground) in the dusk's light as the street's cards are lit:
   cool from the sky, warm where a flame is near. Then draw the game camera's frames at x 54, 62, 70 and 80 with
   your pieces standing where the lab's data has its things (your own compositor in `pipeline/playkit/`; it may
   call `native/demo/draw_street.py --dressed` for the frame behind but does not edit it), moving parts at rest.
   Open every picture. Put each frame beside the engine's still of the same place. Ask: is it iron of this street,
   or props pasted on? Are the strike points findable at the game's size? Does anything read as a toy?
4. **Hand-over for the engine.** Each fitted piece as a mesh file Unreal's importer takes (with its textures, each
   file under 8 MB), decimated to what its size on the screen needs (a post about 15,000 triangles at most, a
   lantern, bell or board about 5,000), under `pipeline/playkit/out/`, with one manifest: asset name, kind, pivot,
   size, the rule points it was fitted to, triangles, the source piece and its licence row.
5. **The report** `docs/handoff/reports/playkit__fit_study.md`: the table; for each kind: fits, joined from two
   pieces, or waits for round 3; the pictures; what stage 2 must add to the lab's data (asset name and pivot per
   part, the primitive kept as fallback) and to the shell (a part that names an asset is drawn with that mesh);
   what is still wrong to your eye; the one command that rebuilds everything. Three Turkish lines for the owner
   first. Keep `docs/handoff/reports/playkit__fit_PROGRESS.md` current after every step.

## Not in this stage
The lab's code and data, the shell, the drafts' scripts (two other passes are changing them in other working
copies right now). Her figure. New generation: you have no access to the generator and need none.

## Rules
New files only, under `pipeline/playkit/`, `previews/feel_lab/kit/` and the two report files. Edit nothing that
exists. Never run a state-changing git command. This machine has 4 cores and three other agents work on it:
**every Blender and build command under `nice -n 19` with one thread**, one render at a time, small test renders
before a long one, anything over five minutes in the background (then wait for it). Look at every render you
produce. The python is `/opt/sunturn/venv/bin/python` (bpy, numpy, pillow, scipy).
