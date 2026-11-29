# Feel lab, pass L2 — the living body, the last point: the idle's acts, the arms at a run, the turn, the stop

From the creative director, 2026-11-29. One animator who is also an engineer. Working copy `/home/user/wt/feel-j`
only (it starts on the merged pass L). **Visual only: no rule, no record and no digest may move.**

## Why
The owner's gate is a blind jury's mean of 8 of 10. Pass L's body got **7.0, 6.7 and 7.0** in three rounds (the
mannequin it replaced: 3). Eight of nine viewers gave exactly 7. It is merged as the lab's body, and it is **not
signed**. What the last jury still named, most often first:
1. **The idle** (named in all three rounds): "about four seconds of almost nothing", "nearly a still picture".
2. **The arms and the pole at a run and a sprint:** "the hand holding the pole stays locked to a horizontal pole
   while the free arm barely pumps", "glides level like it is on a rail".
3. **The turn at a run:** "the limbs and pole cross into a tangled knot, for a couple of frames you cannot read
   which way she faces or which foot is planted".
4. **The stop:** "suddenly pitches backward and twists, reads as a glitch or a stumble more than a controlled
   braking skid" (another viewer called the same stop the best moment: its end is good, its first cells are not).
And the verifier's own finding: **a planted foot turns on the spot with her hips** (up to 180 degrees in one
stance). No strip has shown a **standing about-face** yet.

The owner's words stay the measure: "nobody may walk as if they had swallowed a rod; her posture must change
dynamically; she must feel alive; whoever looks at the screen must want to go on looking."

## Read first (and little else)
`docs/handoff/reports/feel_lab__L_final.md` (what the body is; its last section is the director's),
`docs/handoff/reports/feel_lab__L_PROGRESS.md` (round 3's "what changed" and "known weak"; you add a section
"L2" at its end and keep it current), `Sunturn/Source/Sunturn/Shell/Demo/st_lab_figure.{h,cpp}`,
`native/demo/draw_motion.py`, the Makefile's `motion_sheets` target.

## What to do
1. **The idle is a person waiting, drawn for the side view.** Breath and sway cannot be seen at 200 pixels, and
   a shift of weight that happens in depth cannot be seen at all. So the idle is a run of **acts**, each a
   posture of the whole body that reads as a black silhouette, each held between one and three seconds, joined
   by eased moves of a third to half a second, with the braid, the scarf and the coat arriving late:
   - leaning on the staff with both hands, one knee soft, the other foot crossed behind at the ankle;
   - looking back along the street: the head first, then the chest, the braid swinging over her shoulder;
   - the staff across her shoulders behind her neck, both arms hung over it, her back arching (a stretch);
   - the staff rolled across her palm or turned once in a small, practised wheel (she has carried it for years);
   - a hand to the scarf; a gust that lifts the scarf's end and the braid by itself;
   - a crouch, a forearm on her knee, a look at the stone, and up again;
   - the staff changed to the other side with a step.
   The first act begins within 1.2 s of coming to rest; small acts come first and the larger ones the longer she
   waits; the order is deterministic and never the same twice in a row; **any input ends an act on that step**
   (the drawing never costs input time). Never one posture for more than three seconds.
2. **The run and the sprint.** The pole is carried in ONE hand near its balance point and it lives with the
   stride: its tip rises and falls, it tilts with her shoulders; the free arm pumps fully from the shoulder,
   elbow bent; hips and shoulders turn against each other; at a sprint the pole trails lower and swings more.
   Nothing may glide level.
3. **The turn at a run in three clear beats**, each held for at least two cells of the strip: the brake (the
   lead foot out, the body back), the pivot (low, legs wide apart, the pole planted to one side as her post; one
   clean view, her front or her back, never an edge-on knot; arms and pole outside the trunk's silhouette), the
   drive (the low push into the new way that the viewers already liked). Hair and scarf whip round after her.
   **And the about-face at rest:** a step round, not a spin.
4. **The stop.** Its first cells: a brace she chooses (the lead foot planted, hips sinking, the trunk a little
   back, the pole swinging forward and through), not a sudden pitch. Keep the end the viewers liked.
5. **A planted foot keeps its direction** until it lifts.
6. **Before any sheet, key-pose cards for your own eyes:** for each of these moves render three to five of its
   key postures large (500 pixels tall or more), plain and as a black silhouette side by side, and look at them.
   A posture whose silhouette does not say what she is doing is redrawn before it is animated.

## The sheets for the jury
The four strips as before (same inputs, same scale), with two changes: strip 2 gains a standing about-face after
the start, and strip 4's idle is **ten seconds sampled every 1/5 s**. Old body and new body as before
(`dump-sheets --figure old|new`). Clips for the owner as before. Hand over, besides the folder, the list of
**moves**: for each of these thirteen its strip and its first and last cell, the same for both figures: walk,
run, sprint, stop, turn at a run, start from standing, about-face at rest, standing jump, running jump, landing
from a height, idle, strike, pole plant and spring.

## The gate (unchanged, and one thing added so that the score can show where it is short)
Three fresh blind viewers; mean of 8 on "alive" and on "want to go on watching", nobody under 7, clearly above
the old body. Added: each viewer also scores each of the thirteen moves by itself and says what holds the better
figure back from a higher score. Two rounds at most. If it is not reached, it is said plainly.

## Done when
`make -C native/demo test JOBS=3` green in every configuration (the three records replay to 687493cdf1204f21,
e8476e68a6db4556, 34c1bfed92fb8254 under the living body); `bash native/mock_compile.sh` green; the planted
foot's slide still 0; single-step pops not above round 3's count; you have opened every sheet and every card.

## Rules
Portable code rules in `Shell/Demo/` (C++17/20, no Unreal includes, no exceptions or RTTI, no locale-dependent
functions, snake_case functions, no ALL_CAPS identifiers, no macros). The part count stays 40 and every id keeps
its shape (the engine depends on it). Never run a state-changing git command. At most 3 build jobs. Do not end
while a build, a test or a render you started is running. The account's usage is nearly spent: read only what
a step needs.
