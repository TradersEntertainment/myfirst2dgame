# Feel lab, pass S stage 2a — the east end: the street opens to the valley

From the creative director, 2026-11-29. One technical artist (Blender through the pipeline, and the lab's
generator). Working copy: the one the director names when this starts. Stage 2b (the iron: posts, bollards, bells,
signs) follows in its own brief.

## Why
Pass M lengthened the strip by 10 m at its east end for the vault: a terrace (x 93.5 to 97.5, 0.6 m above the
lane), a 3.0 m gap, two landings to x 103, the end wall at x 103 to 103.6. Nobody dressed it.
`previews/feel_lab/strip_dressed_96.jpg` (its left half) is what the game camera shows there today: bare boxes;
the house row's picture stops like a knife at x 92; behind it the far card's hazy lower flank fills the frame
with one flat pink. The owner's hardest words so far were for exactly this (translated: **"boxes, squares,
bad"**), and he has asked that the landscapes behind be given care and be artful. The newest move, the vault, is
shown at the worst-looking place of the lab.

## The picture I want
The street does not stop at a slab. **It opens.** The row of houses ends with its last house and a garden wall;
behind the terrace there is only a low parapet, and past it the valley at dusk: the far slope of the town with
its clock tower and a few lit windows, the mountains, the afterglow. She vaults the gap **as a dark figure
against the sky.** It is the one place on the strip where the frame breathes out: quiet, wide, a little cold.
DIRECTION_V2 holds: adult, naturalistic, the round-3 dusk exactly; no postcard sunset, no flare.

The frame at the camera's rest over the gap (camera x 97; at the play plane the game camera sees about 16.4 m by
9.2 m: x 88.8 to 105.2, y -3.2 to 6.0; `probe_feel.json` `lab.camera`):
- **left quarter:** the last house (or its gable end) and the garden wall with one tree over it, in the row's own
  masonry: the row ends as a place, not as a cut;
- **middle and right:** the parapet's dark line at about hip height behind the lane, and above it open sky; the
  far town small and low, its lit windows the only warm points. **Nothing bright behind where she flies** (y 0.5
  to 4 over x 96 to 102): she must read as a silhouette at every step of the vault;
- **the end wall at x 103** stays (the lab needs its end) but as a thing: a gate pier or the flank of a building
  in stone, not a slab that runs out of the frame's top.

## What to build
1. **The stone under the lane, to the new end.** `pipeline/previz/street/strip.py` has the wall picture's extent,
   its piers, drains and the east pillar typed by hand for the old strip (x 24 to 96). Make them follow the strip
   the generator dumps (`feel_tool dump-strip`); render the missing stretch in the same dusk and grade. Keep the
   old stretch pixel for pixel if you can (its cards are verified in the engine at 1.8 nits). Let
   `pipeline/cozykit/strip.py` cut cards for the new faces: the street block, the terrace, both landings, the
   faces inside the vault gap (the same stone, darker, as the first gap has), the end wall.
   `pipeline/backdrop/serit/lab_cards.json` was edited by hand at the merge (card 17's x): your run replaces it.
2. **The house row's end** (front layer, z 2.5; the tiles of `previews/street/backdrop/backdrop.json` end at
   x 92): one more tile from the street's own generator and pieces, in the same light and grade, that ends the
   row as described. Its seam at x 92 against `layer_front_3.png` must not be findable.
3. **The open view.** What stands behind the parapet from x ~97 to ~108 as the game camera sees it. Today the far
   card (`layer_far_1.jpg`, z 200) shows its hazy lower flank there. Compose it: a new far or middle tile for
   this stretch, or the far layer rendered again, so that sky, mountains and the far town fall into the frame
   given above. The parapet as a front-layer strip, or part of the tile of item 2.
4. **Nothing flat fills a frame.** Draw the game camera's view (`native/demo/draw_street.py --dressed <x>`) at
   x 86, 90, 94 and 97, and once with her figure at the gap's lip (a dark stand-in of her height is enough). Open
   them. No raw edge of a picture; no band of one colour wider than 2 m; the stone meets the houses' feet as it
   does at x 54; the old stretch (x 54, 62, 70) looks as it did.
5. **Data and tests:** `probe_feel.json` regenerated (`make -C native/demo probe_feel`); the lab's backdrop tests
   pass with the new counts; the four records replay to their digests (cards are drawn, not read);
   `make -C native/demo test JOBS=3` and the whole gate (`bash tools/ci/gate.sh`) green.
6. **The PC brief** `docs/handoff/briefs/feel_lab_pc_roundS2a.md`, for the silent path
   (`docs/handoff/briefs/pc_silent_path.md`; model: `feel_lab_pc_roundS.md`): pull; the import of the new cards as
   round S ran it and what its log must say; one silent start with a still at x 86, 90, 94 and 97, each beside
   your composite; the new cards' brightness against the composites (stone cards are 1.8 nits, the house row
   1.1: a new tile takes the value of its kind; one start per trial value); the proof that the old stretch did
   not change (the still at x 54 against round S2's `S2_start.jpg`); the owner's zip. Three Turkish lines for
   the owner first.

## Not in this pass
The posts, bollards, bells and signs stay the pale shapes they are (stage 2b). Tops as cards. The pale cloudy
wall in the street's middle (street round 4). The lamps' pools on the wall.

## Rules
Assets only through `pipeline/cozykit`; look at every render you produce; one render at a time; at most 3 build
jobs; small test renders before a long one. Do not change what `render.py`, `post.py` and `backdrop.py` produce
for the existing finals and tiles (add options). The street's render cache is `pipeline/previz/street/_cache`
(a link to 3.4 GB: do not copy it, do not delete from it). Never run a state-changing git command. Keep
`docs/handoff/reports/feel_lab__S2a_PROGRESS.md` current after every step. The final report
`docs/handoff/reports/feel_lab__S2a_final.md` says what the east end holds from left to right, how many cards and
tiles, the one command that rebuilds them, what is unverified until the PC round, and what is still weak.
