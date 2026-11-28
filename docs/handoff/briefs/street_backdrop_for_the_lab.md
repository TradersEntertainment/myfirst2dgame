# Brief: THE STREET BEHIND THE STRIP — a long dusk backdrop, as cards the playable build can carry

From the creative director, 2026-11-28. You are the environment artist who built the street from generated
pieces (`pipeline/previz/street/`, three rounds; read the top of its `PROGRESS.md`).

## Why
The owner's friend played the first packaged build today: a movement test on a white strip of boxes. The owner
then wrote (translated): **"and the background was not like the one you sent me: boxes, squares, bad; there was
no Tripo in it."** He is right: the street exists only as two rendered frames. This brief puts it behind the
playable strip, as fast as it can be done well: **the dusk street, long enough for the whole strip, rendered
straight-on and cut into cards** that the game shows as flat pictures behind the play lane (DIRECTION_V2 §4.6d:
"built as layers: far cards with baked pictures"). An engineer places the cards in the build; you make the
pictures.

## The strip you are dressing (metres; +X right, +Y up; she runs along the lane at z = 0)
- She can stand anywhere from x = 29.6 to x = 75.0 (zone 1: steps and gaps, 29.6 to 52.4; zone 2: lamp posts,
  bollards, bells, signs, 52.4 to 75.0). The camera follows her from 21 m, 24.7° tall, about 16.4 m of street in
  view; it rises with her jumps by up to two metres.
- **The backdrop must cover x = 16 … 92 and y = −3 … +12.** The house fronts stand where they stand in your
  frame: on a line about 2.5 m behind the lane, their feet at y = 0.
- The playable strip's own posts, bollards and bells stay in front as the game draws them. Do not put a lamp
  post, a bollard or anything that looks strikable INTO the picture within the lane (a painted lamp she cannot
  strike is a lie): the lantern by his door stays (it is on the wall), the lamp at the stair's foot goes from this
  picture, the mercury lamp on its pole stays only if it stands behind the house line.

## What to make
1. **A long street** from the pieces you have (repeats turned, mirrored and tinted so that no two neighbours are
   twins; the stair street once; gaps closed by walls, vines, trees): his house with the blue door and the lit
   lantern near x = 54 (where the playable strip's first lamp post stands), the baker's stair near x = 60, the
   grocer near x = 68; the tea-house and quieter houses to the left over zone 1; a wall with a garden gate and
   the plane tree toward the right end. The dusk of round 3 exactly (its light, its far town and mountains, its
   wet lane), with round 3's own faults left as they are: this is not round 4.
2. **Render it straight-on** (an orthographic camera looking north, so the picture can slide sideways without
   its perspective going wrong), at **100 pixels per metre or more**, in tiles no larger than 4096 pixels on a
   side, the same grade as the dusk final (your `post.py`; say what the grade does at tile seams and make the
   seams invisible: haze, grain and the painted sky must be continuous across tiles). Render budget on this
   machine: about ninety minutes in all (4 cores, one render at a time; 64 to 96 samples with denoising is
   enough for a picture that stands behind the lens's focus).
3. **Two layers if you can, one if you cannot:** (a) the house row with everything that stands on the street,
   with an alpha channel (transparent above the roofs and between houses where the far town shows); (b) the far
   town, the mountains and the sky. If clean alpha costs more than twenty minutes of work, deliver ONE opaque
   layer with everything in it and say so.
4. **Files:** `previews/street/backdrop/` — `layer_front_<n>.png` (RGBA) and `layer_far_<n>.jpg`, or
   `backdrop_<n>.jpg` if one layer; and `backdrop.json`: for every tile its file, the layer, the world
   rectangle it covers (x0, x1, y0, y1 in metres), the depth it belongs at (z in metres behind the lane), pixels
   per metre, and one line on how it was made. A small `backdrop_onizleme.jpg` (all tiles side by side, 3000
   pixels wide) to look at.
5. **Look at it as the game will show it:** composite a 16:9 window (16.4 m × 9.2 m, its lower edge 2.7 m under
   the lane) out of your tiles at x = 35, 54, 62 and 70, draw a grey box 0.45 m × 1.7 m standing on the lane at
   the window's centre for the figure, save the four as `previews/street/backdrop/pencere_<x>.jpg`, open them,
   and fix what is wrong (a house cut by a seam, a dead stretch with nothing to look at, the lantern lost).

## Rules
Write only inside `pipeline/previz/street/` and `previews/street/backdrop/`. Do not change `render.py`'s or
`post.py`'s behaviour for the two existing finals (add options; the finals must still come out the same). Never
run a state-changing git command. Keep `pipeline/previz/street/PROGRESS.md` current (a "BACKDROP" section at the
top). Another agent is compiling C++ on this machine: one render at a time, never more. The account's weekly
usage is nearly spent: no reading beyond the package's own files and this brief; at most six test renders (small
and fast) before the tiles.

## Final answer (plain text, at most 40 lines; it is saved as your report)
What the street holds from left to right (x ranges); the tiles (file, rectangle, pixels per metre, layer); how
the seams were handled; one layer or two and why; what you saw in the four windows and what you fixed; render
times; what is weak; the three lines the engineer needs (file names, rectangles, depths).
