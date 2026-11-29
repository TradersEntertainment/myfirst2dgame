# Feel lab, pass O — the strike is a move

From the creative director, 2026-11-29. One animator who is also an engineer; visual only. Working copy: the one
the director names when this starts.

## Why
The owner (translated): **"whoever looks at the screen must want to go on looking; as she walks, runs, jumps, it
must excite people. Show it to a jury; do not pass it under 8."** Pass N made the things she strikes answer and
halved her pops. Its jury (three blind viewers, drafts made honest against the engine) gave it **6.0 for exciting
and 6.0 for wanting to go on watching** (pass M beside it: 5.0 and 5.3). All six viewers of both rounds said the
same thing in their own words:

- *"The flash is there, but her body doesn't feel the hit. It reads as a light switching on while she clings to
  the post, not as a blow landing."*
- *"There is no wind-up, no recoil, and no pause at the moment of the hit."*
- *"She floats frozen beside the lamp after the hit with almost no change in pose."*
- *"After the long run she simply stands upright while a straight trail slowly fizzles beside her. There is no
  landing, no crouch and no sense of arrival."* (the director put pass M's deep landing back at the merge; it is
  a heap, not a pose)

What the director saw in the close strip of the beginner's strike (`previews/feel_lab/hit/new_5.jpg`, open it):
her body in the hit **is the jump's tuck with one arm solved to the lamp**. From the key to the contact the rule
gives three steps (that is why the hit is immediate in the hand: keep it), so the pole simply appears on the
glass. Then the same sitting pose for a quarter of a second while the light pulses, and the lantern starts to
swing only after she has let go. Pass N answered with offsets laid over the solve (a recoil of the trunk, a kick
of the pole). At the game camera's size nobody saw them. **Layers over a pose that is not a strike do not make
a strike. This pass authors the move.**

Read first: `docs/handoff/reports/feel_lab__N_PROGRESS.md` (where the presentation stands, what is weak);
`docs/design/ACTION.md` §6 and A8 (hit-stop: `feel.json` `hitstop_*`, 4 to 8 steps by kind), A7 (the breath);
`docs/design/MECHANIC.md` (every flame keeps the hour it was lit in). Code: `Sunturn/Source/Sunturn/Shell/Demo/`
`st_lab_figure.*`, `st_breath_show.*`, `st_feel_lab.*`; tools `native/demo/feel_tool.cpp` (`dump-breath` now
writes the strike's phase), `native/demo/draw_breath.py`.

## The facts the pictures must be built on (measured by the director; check them)
The beginner's strike in the showpiece (`feel_playthrough_breath_replay.txt`): a tap jump in place, feet 0.41 m
up at the contact (step 126); hit-stop on steps 128 to 132; then the link lifts her 0.11 m more and she falls;
she lands at step 162. **Her feet stay within 6 cm of one height from step 122 to step 152: a quarter of a
second.** That hang is the rule (it is what lets a player aim the next strike) and it stays. So during that
quarter second her body must go through pictures, not hold one.

## What to build

**1. The strike in keys, for every kind of point** (a lamp's port, a bar, a bracket, a crown, a bollard, a bell,
a sign; in the air and on the ground). Full-body poses of her own, not offsets on the jump's tuck:
- **The snap** (the steps from the key to the contact, 2 to 4): the pole whips to the point along an arc and its
  ember draws that arc (a thin trail that is gone in a tenth of a second: a weapon's trail, apart from the
  breath's ribbon and present on the first strike too). Her body stretches after it; no pose is held here.
- **The contact** (the hit-stop's steps): THE picture of the move. In the air, her body is one bow from the
  trailing foot to the pole's tip: the rear leg long behind and below her, the front knee up, the hips driven at
  the target, the striking arm straight, the free arm thrown back, the head on the target. On the ground: a lunge
  with the same line. For a bollard: the pole's butt driven down on the cap, her body stacked over it, knees
  bent to spring. It is held, **but not dead**: she and the pole shake (about 2 cm, fast, dying out by the last
  frozen step), her scarf and skirt keep moving, sparks keep flying.
- **The recoil** (the 8 to 12 steps after the freeze): the pole rebounds off the iron, her trunk is thrown back
  from the point, her legs swing through under her. Her drawn body may leave the rule's body by up to 0.25 m
  here, if it rejoins without a pop. While the rule still aims the pole at the point, the tip stays on it and
  her arms take the push (the aim's test stays).
- **The carry:** if she falls, her legs reach for the ground and the pole comes to the carry. If she strikes
  again, **the recoil of the last hit is the wind-up of the next**: the recoil's last picture is her body coiled
  away from the next point with the pole drawn back. A chain must read wind-up, strike, wind-up, strike, although
  the rule has no wind-up at all. This is the heart of the pass: look at it in the long line.

**2. The thing struck answers on the contact step,** not after she lets go: the lantern is kicked to its far
swing within four steps of the contact and rings back and forth from there; the sign, the bell, the bollard's
cap the same. Today the lantern stands still through the freeze (`new_5.jpg` cells 6 to 15).

**3. The first strike says what the game is.** What her pole takes from a lamp is that lamp's hour. Make the
taking a thing one sees: on the contact a tongue of the lamp's flame, in that lamp's hour colour, runs out along
the last half metre of the pole and stays at its tip as the pole's ember; the lamp dips for a moment and comes
back (it gave a copy, it lost nothing). From then on the tip burns in that colour and lights her hand. A viewer
who has seen only the close strip of the first strike must be able to say: *she took fire from the lamp*. Then
report: which hours do the lamps of the showpiece's long line carry, and does the ribbon behind her show more
than one colour there? (A mote keeps the hour of the flame that shed it. If every lamp on the line has one hour,
say so: the director will decide about the strip's lamps. Change no lamp's hour yourself.)

**4. The landing that ends a breath, in three pictures.** *The catch:* one knee to the stone, the other foot
planted, her back upright over it, the pole's butt struck down beside her so that she lands on it like a staff;
a clear kneeling figure with an upright pole, not a heap. *The light:* from her feet a wave runs out along the
lane's edge both ways (two streaks about four metres long, gone in a third of a second; sparks jump off the
stone as it passes; the lamps beside her swell and settle). *The rise:* she stands up along the pole over half
a second and the breath goes out of her: the shoulders drop, the head lifts, the scarf settles. The ribbon over
her head does not hang there as a bright knot: it falls round her as embers. Its size follows the breath's
length (after one or two links: only a small version of the catch and a few sparks).

**5. The vault's plant and pivot** (pass N changed only the flight after the release). The plant: a lunge, both
hands high, **the pole bowed under her**: draw the pole as a chain of short parts along the bow (within
`lab_max_parts`; if her figure uses all 40, raise it by what the bow needs and say so). The pivot: she rides the
pole up, hips above hands, legs leading. Each recognisable as a silhouette at the game camera's size.

**6. Left from pass N: the ribbon's length.** It still ends at 2.5 m (forty motes, reached at link 8:
`show_max_motes`), so from link 8 to link 16 only its strands change. It must keep growing visibly to link 16,
within `lab_max_glows` 256 at the busiest moment (count the glows there and say the number): for example motes
that grow larger and farther apart toward the tail, where the eye does not resolve them.

Order: 1, 2 and 4 in the first round (the jury named them); 3 and 5 as far as the round allows, and in the
second.

## What the engine can and cannot show (learned on the PC; build nothing that needs otherwise)
- The stone and the street behind are **pictures that give their own light** (emissive cards). **A point light
  changes nothing on them**; it lights only her body and the pale props. Light on stone can only be painted with
  glow quads. A glow quad is square and faces the camera: a big one at her feet is cut by the lane and reads as
  a dome (PC round M). Long low light is a row of small quads that overlap by more than half their size.
- Glows burn to white quickly. Pass N lowered the levels and put one gain on the breath's layer
  (`show_glow_gain`); the PC round that will show it runs while you work. If
  `/home/user/myfirst2dgame/docs/handoff/pc_runs/2026-11-29/feel_lab_roundN/REPORT.md` exists when you start a
  round, read its section on the look and open its stills first, and hold your drafts against them.
- A plain member that the shell's probe holds must not grow without need (`docs/BUGS.md` B-030).

## The strips: true to time
A strip of cells at an even step turns a freeze of six steps into a row of equal pictures, and a viewer reads
"she hangs". In motion the same freeze is the punch. So in `draw_breath.py`:
- a cell in which no part of her and no part of the thing struck moved since the cell before is not drawn
  again: the cell before carries a small mark "×n" for the cells it stands for;
- every cell shows only what the game draws (no ghost of an earlier pose that the game does not draw);
- a point light is drawn as what it does in the engine: nothing on the cards.

Eight strips per version, the same steps and crops in both. 1 to 6 as pass N drew them. Two new close strips at
twice the size: **7, the chain:** three or four links of the long line where the recoil of one hit becomes the
wind-up of the next (choose the steps; every 2nd step); **8, the landing after the long line:** every 4th step
from four cells before she touches the stone to the end of the rise. "Old" is pass N as merged: **before you
change anything, copy `native/demo/build/gcc20/feel_tool` to `/tmp/feel_tool_passN`** and draw the old version's
strips from it with your new script.

## What must not move
The rules. All four records replay byte for byte to their digests (A `687493cdf1204f21`, B `e8476e68a6db4556`,
goal `34c1bfed92fb8254`, the showpiece `8425b391d40eb753`), with the style on and off. A planted foot does not
slide. One thing you may add to the data: **marks in the showpiece's script at the steps of your close strips' key
pictures** (the contact, the recoil's far point, the catch of the landing, the plant's deepest bow). In the engine a
mark is a still, so the next PC round will show the same moments your strips show. The play, its events and its
end digest stay byte for byte; report the new count of marks and their names and steps. `Shell/SunturnProbeDemo.cpp` is not touched. The pops' ceilings (`native/demo/pops_ceiling.awk`) only go
down; the snap of item 1 is a fast move on purpose, so exempt exactly its steps from the count for her hands and
the pole, and nothing else. Portable code rules of `docs/TECH_SPEC.md` in `Shell/Demo/`.

## Done when
`make -C native/demo test JOBS=2` green in five configurations and `bash native/mock_compile.sh` green; the four
digests unchanged under both styles; you have opened every strip you hand over and compared each new close strip
with the picture this brief asks for; `docs/handoff/reports/feel_lab__O_PROGRESS.md` kept current after every
step, ending with what you still see as weak.

## Not in this pass
Sound. The look of posts, bollards, bells and signs (pass S stage 2 replaces the pale shapes with iron: build
nothing that depends on their present shapes beyond their places and their swing). The walk, the idle and the
about-face. The camera. The rule's timing: if you come to think a number of the rule is what holds a picture
back (the hang after a link, a hit-stop's length), do not change it: write it down with the steps that show it,
for the director and the owner's hand.

## Rules
Never run a state-changing git command. At most 2 build jobs (the machine has 4 cores and a second pass runs
beside you). Look at every picture you produce. Read only what a step needs.

## Added by the director after PC round N (while round 1 was running): what the ENGINE shows of pass N
The engine drew pass N: `/home/user/myfirst2dgame/docs/handoff/pc_runs/2026-11-29/feel_lab_roundN/` (read-only).
Open `compare_M_vs_N_1.jpg` and `compare_M_vs_N_2.jpg` first (left pass M, right pass N, both the game itself),
then `REPORT.md`'s section "How a hit looks now". **Your drafts must agree with these stills before a jury sees
them** (round 2 starts here; round 1, if you read this in time):

1. **What a glow quad is in the engine:** a nearly solid disc about two thirds of its size across with a thin
   soft rim, white as soon as its level is much above 1. It is not a soft cloud. Draw it so in `draw_breath.py`.
   (The lab's own lamps are at levels 6 and 12, the pole's flame at 6: that is why they are white. The helper is
   trying one gain on every glow of the lab; when `REPORT.md` has that verdict, use it for your levels. Do not
   change the lamps' own levels yourself.)
2. **The hit's ring is a circle of sixteen separate dots**, like a mark of the interface (`s2_bar`, `s2_crown`).
   A ring must be a line (motes that overlap by more than half their size) or it is not drawn. Prefer what the
   engine does well: sparks with tails thrown out from the contact (they read as streaks, `s3_answer_12`).
3. **The contact's flash is a white ball the size of her head** that hides the thing struck. At most a quarter
   of a metre, at most four steps at its peak, in the flame's colour.
4. **The bollard's dust is three white balls on the lane** (`s3_answer_8`). A glow adds light; it cannot be
   dust. Take it out, or make it a few low warm sparks.
5. **The exhale's light on the lane is a row of five separate blobs** (`s3_exhale`). The wave of item 4 of this
   brief must be a line of light. For that, and only for that kind of thing, you may give a glow a height of its
   own: one field in `LabGlow` (`height`, 0 = square as today) and the one line of
   `Shell/SunturnProbeDemo.cpp` that copies a lab glow's size (`Glow.SizeY = G.size;` becomes the height when it
   is set). Nothing else in the shell. The engine's glow already has a width and a height. Her body lit warm by
   the point light works in the engine: keep it.
6. **The ribbon is a smooth band now** (good), but as thick as her arm and white in its core with a gold rim.
   A third thinner at its root; its level down until the core is gold.
7. **No mark stands on the first strike's contact:** `s1_struck` is four steps before it, so the engine has
   never shown the game's first hit. Use the marks this brief allows, at least: the first strike's contact + 2
   steps, + 8 and + 16; a bollard hit's contact + 2; the long line's landing + 2, + 10 and + 30; the vault's
   plant at its deepest bow.
8. The pigeons with two wings read as birds now; the struck bells and signs hang turned in the stills. Keep.
9. **The verdict on levels is in** (`REPORT.md` section A; open `K_compare_s3_answer_12.jpg`: the game with every
   glow of the lab at 1, 0.5, 0.25, 0.12 and 0.06 of its level). At 0.12 the ribbon's core is a warm cream that
   still reads at a glance; at 0.06 it is amber, but the exhale's glows fade out. So: **one gain on every glow
   the lab hands the shell, `lab_glow_gain = 0.12`, applied in `st_feel_lab.cpp`'s `add_glow`** (a named constant
   in `st_feel_lab.h`, and a test that no glow of the showpiece's busiest frame is above 1.5 after it);
   `show_glow_gain` stays 1. Calibrate the drafts to the `K_0.12_*` stills (the ribbon's core there is about
   (248, 231, 199)). Where a glow then vanishes, raise that glow's own level, not the gain. The lit lamp's white
   glass did not change with the gain at all: it is not a glow but the pale lantern box lit by its own point
   light. It becomes iron and glass at stage 2b: leave it.
