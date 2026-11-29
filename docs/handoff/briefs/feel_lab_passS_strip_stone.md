# Feel lab, pass S — the strip wears the street (stage 1: the stone; stage 2: the iron)

From the creative director, 2026-11-29. Stage 1: one technical artist (Blender through the pipeline, and the
lab's generator). Working copy: the one the director names when this starts. Stage 2 is only described here.

## Why
The owner, after his friend played the first build (translated): **"the background was not like the one you sent
me: boxes, squares, bad."** The street's picture now stands behind the strip and it is the best thing we have put
on a screen. Look at the engine's own stills of round L
(`docs/handoff/pc_runs/2026-11-29/feel_lab_roundL/body_04_l2_apex.jpg`, `goal_end_plate.jpg`) and you see what is
left of his complaint: **the lower third of the frame is one flat dark slab, zone 1's steps are bare dark boxes,
and the lamp posts are white rods.** The picture stops where the game begins. DIRECTION_V2 §4.6d: backgrounds are
paintings; and that includes the ground she stands on.

## Stage 1 — the stone (this brief)
The front faces of everything she can stand on become the street's own masonry, as picture cards, the way the
houses already are. **No new engine path:** the cards of pass K (`docs/handoff/briefs/feel_lab_passK_street_cards.md`,
`docs/handoff/reports/feel_lab__K_final.md`) are proved on the PC; these are more of the same.

Read: those two files; `pipeline/previz/street/PROGRESS.md` (its top: how the dusk street and the backdrop tiles
were rendered and graded); `previews/street/backdrop/backdrop.json`; in `native/demo/feel_tool.cpp` how the strip's
blocks become statics and how the backdrop list is written; `native/demo/draw_street.py`.

1. **One long picture of the wall the lane stands on**, rendered straight-on like the backdrop tiles (orthographic,
   100 pixels per metre or more, the dusk of round 3 exactly, the same grade, so that wall and houses are one
   picture): x 24 to 78, y −4 to +2.
   - What it is: the retaining wall of an old street. Rubble masonry and dressed stone of the same family as the
     houses' ground floors (from the street's own generated pieces and their materials, not a new invention),
     damp and darker toward the bottom, moss in the joints, here and there a drain mouth, an iron ring, a patch
     of old plaster, a root. Enough change along its length that no two metres are twins.
   - What it must not hold: anything that looks strikable or standable (no brass, no lantern, no ledge, no
     post), and no bright thing that pulls the eye off her: it is the quietest surface in the frame.
   - Its top is NOT in this picture: a second, small picture holds **the kerb** (one course of long dressed
     stones, 0.18 m tall, seen from the front, with its worn upper edge), long enough to be laid along any top.
2. **A tool that dresses the strip from those two pictures** (in the pipeline, through cozykit as the asset
   contract demands): it takes the strip's blocks from the generator itself (no hand-typed coordinate), and for
   every front face that the game camera can see it cuts the wall picture at that face's own place, lays the
   kerb along its top edge, and writes a card asset (`bkd_serit_<n>`), listed where the backdrop cards are
   listed. The lab's backdrop list gains these cards, each a hair in front of its block's front face; order far
   to near as the lab's test demands. The blocks themselves stay (they carry the shadows and the tops).
   - The gaps: where the lane is cut, the wall's picture is cut too, and the faces inside a gap that the camera
     sees get the same stone, darker.
   - The tops (the lane, the steps, the ledge) cannot take a card today (cards stand upright). Their tint stays
     the knob: choose it so that a top reads as the kerb's own stone seen from above at dusk.
3. **Look at it as the game will show it:** `draw_street.py` composites at x 35, 42, 54, 62 and 70
   (`previews/feel_lab/strip_dressed_<x>.jpg`), each beside the engine's still of round L nearest to it. Open
   them. The seam between the houses' feet and the kerb, a card that does not meet its neighbour, a wall that
   is brighter than the houses above it: fixed before you hand over.
4. **Nothing of the game moves:** the cards are drawn, not read. The four records replay to their digests; the
   lab's tests for the backdrop list pass with the new count.
5. **The PC brief** `docs/handoff/briefs/feel_lab_pc_roundS.md`, for the silent path
   (`docs/handoff/briefs/pc_silent_path.md`): pull, the asset import for the new cards (as round K ran it; what
   its log must say), one silent start with a still at each of the five x positions, each beside your composite;
   the new cards' brightness tuned as data against the composite (one start per value; the house row is the
   anchor and does not change); the frame rate line; the owner's zip (the cards' folder stays in, as in round K).
   Three Turkish lines for the owner first.

**Done when:** `make -C native/demo test JOBS=3` and the whole gate (`bash tools/ci/gate.sh`, working-tree mode)
are green; the five composites exist and you have opened them; your report
`docs/handoff/reports/feel_lab__S1_final.md` says what the wall holds from left to right, how many cards, the
one command that rebuilds them, what is unverified until the PC round, and what is still weak.

## Stage 2 — the iron (after stage 1 has been seen in the engine)
The lab's posts, bollards, bells and signs become street furniture built by code through cozykit, with the
functional heights of ACTION §2.6 unchanged (bar 1.4 m, port 2.2 m, crown 2.6 m, bracket 2.1 m, bollard 0.6 m):
dark painted cast iron, **brass for every strike point and a brighter bare patch for each polished spot**
(ACTION A9.2 is what keeps them readable against the dusk, not white paint), glass that glows by the lamp's own
state through the emissive slot the shell already drives. An engineer puts them into the lab's statics by asset
id. Its own brief when stage 1 is in the engine.

## Not in this pass (lines for `docs/quality/GAP_PLAN.md`)
Cards that lie flat (the tops as painted cobbles); the lamps' pools on the wall and the wet lane (the cards
carry their own light and do not take the lab's lamps); a foreground layer (railings, plants, a chain, out of
focus, at the frame's lower edge); the pale cloudy wall in the middle of the street's own picture (street
round 4).

## Rules
Assets only through `pipeline/cozykit`; look at every render you produce. Do not change what `render.py` and
`post.py` produce for the existing finals and tiles (add options). Portable code rules in `Shell/Demo/` if you
touch it at all (you should not need to). Never run a state-changing git command. One render at a time; at
most 3 build jobs. Keep `docs/handoff/reports/feel_lab__S_PROGRESS.md` current after every step. The account's
usage is nearly spent: read only what a step needs; small test renders before the long one.
