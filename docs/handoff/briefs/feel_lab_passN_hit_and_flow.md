# Feel lab, pass N — the hit and the flow

From the creative director, 2026-11-29. One animator who is also an engineer; visual only. Working copy: the one
the director names when this starts.

## Why
The owner (translated): **"whoever looks at the screen must want to go on looking; as she walks, runs, jumps, it
must excite people. Show it to a jury; do not pass it under 8."** Pass M gave her one breath (chained strikes), the
vault and an ember ribbon. Three blind viewers scored it 7.0 for exciting and 6.7 for wanting to go on watching
(the same play without the ribbon: 4.0). Their words, all three, both rounds:

- *"Make every hit feel like a hit, not just a ribbon. Give each strike on a lamp, bell or sign its own clear pop:
  the object lights up or rings."*
- *"After the single lamp strike she just stands there. Nothing to speak of; it looks the same as the version
  without the trail."* (the beginner's first jump has no hook)
- *"Make the chain build up in steps: something changes at certain lengths, so the middle of a long run rises
  toward a peak instead of one ribbon slowly getting longer."*

And what the director saw (DIRECTOR_NOTES §50): the ribbon has hard corners, because her pole hand jumps between
poses. `feel_tool figure-measures` counts single-step pops over 6 cm today: record A 18 (largest 0.22 m), B 34 and
3 of her cloth (0.44 m, left hand, step 258), goal 2 (0.10 m), the breath showpiece 99 and 13 of her cloth
(**1.15 m, right hand, step 1669**). In stills nobody sees them. In motion they flicker, and the ribbon draws
them. The vault's plant and pivot are faint. Five juries have said of her body: "specific moments look wrong."
These are those moments.

Read: `docs/handoff/reports/feel_lab__M_PROGRESS.md` (where pass M's presentation stands) and the section on
feedback rows in `docs/handoff/reports/feel_lab__M1_rules.md`; `docs/design/ACTION.md` §6 (feedback: what a hit
already gives in sound, rumble, hit-stop, flash), A4 (the vault), A7 (the breath), A9.2 and A9.3 (what keeps a
strike point readable); the strips of pass M in `previews/feel_lab/breath/` (open them). The code is
`Sunturn/Source/Sunturn/Shell/Demo/st_breath_show.*`, `st_lab_figure.*`, `st_feel_lab.*`; the drawing tools are
`native/demo/feel_tool.cpp` (`dump-breath`, `figure-measures`) and `native/demo/draw_breath.py`.

## What to build

**1. A hit reads with the sound off.** For every strike that connects, on every kind of point (a post's port,
bar, bracket and crown, a bollard, a bell, a sign):
- **On the thing struck, by its kind.** A sign kicks round its bracket and rattles back; a bell swings and its
  mouth shows; a bollard's brass cap flashes and a ring of dust opens at its foot; a lamp's glass flares before it
  settles to its hour's glow. Find what each kind does today and make its answer visible at the game camera's
  21 m frame for at least a tenth of a second. A thing that was struck must not look like its neighbour that was
  not.
- **At the point of contact:** the sound made visible. One ring that opens from the contact and is gone within a
  fifth of a second, in the hour colour of the flame she carries at that moment, with the sparks of the link
  thrown along the pole's travel (they exist: aim them).
- **In her.** The contact frame is the clearest silhouette of the move: the pole at full reach, one line from the
  back foot through hip and shoulder to the tip, the free hand out. It holds through the hit-stop's steps and
  then follows through by kind (the wheel of the pole after a port, the compression and spring off a bollard).
  The juries gave her strike 6.7.

**2. The first strike is a promise.** One jump and one strike, the first thing a beginner does, must already leave
something worth looking at: a ribbon that can be seen for what it is, the struck lamp's flame leaping, a small
exhale of sparks when she lands. Then she does not stand like a post: the breath going out of her shows in her
body. (Pass M's strip 1 looked the same with the layer on and off.)

**3. The build-up rises in steps.** At the links where the place answers (4, 8, 12, 16) the ribbon itself changes
at that moment, in a beat anyone can see: a pulse that runs it from tip to tail, and from then on a new state
(wider at the root, more embers shed and lingering, a second fine strand, then a third). **Never by hue:** a
mote's colour is the hour of the flame that shed it (docs/design/MECHANIC.md); that is the game's meaning and is
not spent on a meter. **Nothing is counted on screen.**

**4. No pops, in any record.** Drive `figure-measures`' single-step pops over 6 cm to zero for her body and her
cloth in all four records (A, B, goal, the showpiece), with the breath's style on and off. Each pop is a place
where a pose, a hand's hold on the pole or the pole's mode changes in one step: blend it over the steps it needs.
Before and after each of the ten largest, dump **every step** (1/120 s, not every eighth) for forty steps around
it, draw them as a strip and look. Add the count as a test of the lab's suite (five configurations).

**5. The vault as three pictures.** The plant (a lunge, both hands high, the pole bowed under her), the pivot (she
rides the pole up, hips above hands, legs leading) and the release (the push off the top, her back to the stone,
the pole coming away in her hand, never left behind). Her drawn body may lead the rule's body during the pivot,
if it joins the flight without a pop. Each of the three must be recognisable as a silhouette at the game
camera's size.

## What must not move
The rules. All four records replay byte for byte to their digests (A `687493cdf1204f21`, B `e8476e68a6db4556`,
goal `34c1bfed92fb8254`, the showpiece `8425b391d40eb753`), with the style on and off. A planted foot does not
slide (0.0000 m today). `Shell/SunturnProbeDemo.cpp` is not touched: the lab hands it parts, glow quads and
lights, within `lab_max_parts`, `lab_max_world_parts` and `lab_max_glows`. Portable code rules of
`docs/TECH_SPEC.md` in `Shell/Demo/`.

## The strips for the jury
Six per version, the same steps and crops in both. Strips 1 to 4 exactly as pass M's round 2 drew them
(`draw_breath.py`: S1 steps 116-260, S2 268-556, S3 1196-1580, S4 1716-1900, every 8th step). Two new close
strips, her figure at twice the size: **S5, one hit:** the beginner's strike, every 2nd step for 48 steps, a
window 5 m wide round her and the lamp; **S6, the vault:** every 4th step for 96 steps, a window 6 m wide.
"Old" is pass M as it stands when you start: **before you change anything, copy `native/demo/build/gcc20/feel_tool`
aside** and draw the old version's six strips from it with your new drawing script.

## Done when
`make -C native/demo test JOBS=3` green in five configurations and `bash native/mock_compile.sh` green; the pops'
test in the suite; the four digests unchanged under both styles; you have opened every strip you hand over;
`docs/handoff/reports/feel_lab__N_PROGRESS.md` kept current after every step, ending with what you still see as
weak.

## Not in this pass
Sound (the iron-phrase notes of A7.8 are still owed: a line for `docs/quality/GAP_PLAN.md`); the look of posts,
bollards, bells and signs (pass S stage 2 replaces the white shapes with iron: build nothing that depends on
their present shapes beyond their places); the about-face at rest and the idle (after the owner has seen the
build); the camera.

## Rules
Never run a state-changing git command. At most 3 build jobs. Look at every picture you produce. Read only what a
step needs.

## Added by the director after PC round M (while round 1 was running): what the ENGINE shows
The engine drew pass M for the first time (`docs/handoff/pc_runs/2026-11-29/feel_lab_roundM/` in the main checkout
`/home/user/myfirst2dgame`, read-only: open `breath_13_s3_answer_12.jpg`, `breath_15_s3_exhale.jpg`,
`breath_zoom_vault_and_line.jpg`, `ribbon_x1_x1.5_x2_crop.jpg`, and `REPORT.md`'s section "How the breath
looks"). The strips the juries see are drawn on Linux; **they must show what the engine shows, or the jury's
score is about a picture nobody will play.** Round 2 (or round 1, if you read this in time) starts here:

0. **Make the drafts honest first.** Draw the same marks with `draw_breath.py` and hold them beside the engine's
   stills. Where the draft flatters (a soft wide ribbon where the engine has beads; a soft pool where the engine
   has a hard disc; warm glows where the engine burns to white), change the DRAFT's drawing of a glow quad until
   the two agree. Then judge your own work on honest drafts.
1. **The ribbon's motes are too small for the engine:** at the present size the band is beaded; the helper's
   trial at 1.5 times the size (`st_breath_show.cpp`, the mote's `m.size` line) merges them into one smooth band;
   at 2 times the core burns out. Take 1.5.
2. **Everything that glows burns to white** (the ribbon's core, the lamps, the sparks), so the hour's colour, which
   is the game's meaning, is lost. Bring the levels down until a core keeps its hue, and give the breath's glows
   ONE named gain (a constant in `st_breath_show.h`, default 1) that the next PC round can trial without
   touching anything else.
3. **The ribbon does not grow in the engine from link 4 to link 16** (about 2 to 3 m in every still: its length
   is capped early). Item 3 of this brief asks for steps; the length itself must also keep growing visibly to
   link 16. Stay within `lab_max_glows` 256 (B-030: the probe's state must not grow).
4. **The exhale's flash reads as a solid dome** round her (a camera-facing disc cut by the lane). It must be
   light on the stone: a short warm point light at her feet (the lab hands the shell lights; eight at most, six
   lamps use six) and low glows that hug the lane, not one big disc.
5. **Sparks read as still white dots** scattered over the frame, like dust. A spark has a direction: give each a
   short tail of two or three fading glows along its velocity, a warm colour, a short life; fewer of them.
6. **The pigeons read as grey leaves** (flat ovals). A bird in flight is a body and two wings that beat: three
   small parts each is enough at this size.
7. **The pole is straight in both vault stills** (`s2_vault_plant`, `s2_vault_release`): the bow does not show
   at the marks. The plant must bend the pole visibly.
8. A plain member of the lab that the shell's probe holds must not grow without need: the engine's property
   table has a 64 KB limit behind it (`docs/BUGS.md` B-030).
