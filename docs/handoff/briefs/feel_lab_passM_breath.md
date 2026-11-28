# Feel lab, pass M — "Tek Nefes": the breath, the vault, the ember ribbon

From the creative director, 2026-11-28. Starts only after pass L (the living body) is merged. Working copy
`/home/user/wt/feel-j` only. Three stages, one after the other: **M-1 the rules** (an engineer), **M-2 the
spectacle** (an animator, shown to a blind jury), **M-3 the verifier**.

## Why
The owner (translated, binding): **"work on mechanics and showy ways of moving forward that make the character
fun; whoever looks at the screen must want to go on looking; walking, running and jumping must excite people;
then show it to a jury and do not pass it until the jury gives 8."** Pass L gives her a living body. This pass
gives that body something to do that grows while you watch: the action design's signature, signed on 2026-11-27
and never built. `docs/design/ACTION.md` is the law here (rules A4, A7; §2.5; §6.1; §6.3); this brief only says
what of it is built now, in what order, and what the director added.

**What a player must get out of it, in one sentence:** every thing she touches without stopping makes the next
second faster, brighter and wider, the street itself answers her, and when she finally stands still the lamps
she lit answer in the order she lit them.

## What exists that you build on (read these, and little else)
- `docs/design/ACTION.md`: §2.5 (the vault's row), A2.6, A3, **A4**, **A7**, A8, §6.1, §6.3. `docs/handoff/briefs/feel_lab.md`,
  "Phase C" (its test list is yours, minus what "Not in this pass" removes).
- The lab: `Sunturn/Source/Sunturn/Shell/Demo/st_feel_lab.{h,cpp}`, the living body `st_lab_figure.{h,cpp}` and
  its report `docs/handoff/reports/feel_lab__L_final.md`; the core it calls: `Core/st_body.*`, `Core/st_strike.*`
  (the comment at `strike_end_breath`: "until st_breath owns the breath"), `Core/st_feedback.*`.
- The tools: `native/demo/feel_tool.cpp` (`play-b`, `play-goal`, `dump-sheets`, `figure-measures`),
  `native/demo/feel_script_b.*` (the scripted player), `native/demo/draw_motion.py`, `native/demo/draw_street.py`
  (the screen over the dusk backdrop), `native/demo/Makefile`.
- The shell, as little as you can: `Shell/SunturnProbeDemo.cpp` (`DrawFeelLab`, `BuildFeelLabUi`, how a lit
  lamp's flame is drawn, how `FeelSounds` plays a sound by its name).
- Sounds: `pipeline/audio/synth/` (bells and struck instruments are already synthesised there),
  `pipeline/audio/build_catalogue.py`, `Sunturn/SourceAssets/audio/audio_manifest.json`.
- The PC rules: `docs/handoff/briefs/pc_silent_path.md` (binding for the PC brief of stage M-3).

## Stage M-1 — the rules (engineer)
1. **`Core/st_breath.{h,cpp}`** (portable, tests in `native/tests/`, each test named by its rule):
   A7.1 to A7.6, A7.10, A7.12 exactly as written.
   - It owns the breath from now on: the hitch memory of A2.6 ends with the breath, not with every grounded step.
   - The visited set, the step (24 steps, only if the stretch before the landing added a link), the roll keeping
     it alive, the ends of A7.5 that the lab has (lands and does not step; her hands).
   - The run cap's growth (A7.6) on top of the body's present cap; the return over 0.6 s after the exhale.
   - What decides later steps is in the lab's digest; what only draws is not.
2. **The vault** (A4, §2.5's row): plant 8, pivot 24, off the ground on step 32; the jump pressed during the
   plant or the pivot is held and judged at the vertical, never cancels; ordinary and perfect apex and speed;
   the headroom; A4.3 (no link; it may bridge a landing); A4.4 (slower than 2.6 m/s: an ordinary sweep; the
   socket is not built); A4.5 coded and tested against a stand-in.
   - **Its gap:** the original plan's "3.0 m vault gap with a lower path and an upper landing at 3.6 m". If the
     strip does not have it, build it **where it is on the way to no lamp**, with the lower path, so that
     nobody is ever stopped by it. The six posts and the goal do not move. Say where you put it and why.
   - Measure the two clears lip to lip and write them into the `[D, to be measured]` cell of ACTION §2.5 (that
     cell and nothing else in that file).
   - The key legend gains the vault's keys like the other verbs (Turkish first).
3. **Tests** (the Phase C list for A4 and A7): links count only different things; a repeated target adds none;
   the landing survives a re-jump at 24 steps and dies at 25; without a link before it, it dies at once; a roll
   keeps the breath; the cap's growth per link and its ceiling; the vault's held jump; the perfect window;
   the 3.0 m gap by an ordinary vault, the 3.6 m landing only by a perfect one; nothing in the breath writes a
   trigger; trace equality per hit-stop setting.
4. **Records.** The three records are made by scripts, so they are made again where a rule moved their trace:
   say the old digest, the new one and the rule that moved it. The goal record should not move (ground sweeps
   only): if it does, find out why before you accept it.
5. **A new record, the showpiece** (`feel_tool play-breath`, `feel_playthrough_breath_replay.txt`, with marks
   for stills like the goal record's), from the friends' start, in this order:
   - a beginner's breath: one jump, one port struck in the air, a landing (one link, and it ends);
   - a vault over a bollard onto a post's bar, the bar to the bracket or the crown: the upper route;
   - **the long line: at least 8 links in one breath** through zone 2, with the answer of the fourth and the
     eighth link, then the exhale;
   - if the strip allows it, sixteen different things in one breath. If it does not, say what is missing; you
     may ADD iron (bollards, a bell, a sign) between or beyond the posts, each with its reason.
6. Until stage M-2 draws it, the ribbon is a plain line of the right length from the pole's tip, the answers are
   log lines. `make -C native test` and `make -C native/demo test JOBS=3` green. Report
   `docs/handoff/reports/feel_lab__M1_rules.md`: the table of measured numbers (links, top speed, the two
   clears, the showpiece's breaths), every record's digest, what the strip gained.

## Stage M-2 — the spectacle (animator; visual only: no digest of stage M-1 may move)
Everything here is drawn from the breath's state and never read by a rule. One switch like the figure's
(`set_breath_style(Off | On)`, default On) so that the same record can be drawn both ways.
1. **The ember ribbon** (A7.6): glowing motes shed from the pole's tip, 0.35 m longer per link, 2.5 m at most;
   it hangs 0.6 s after the exhale, then drifts down as sparks and dies on the stone.
   - **Director's addition: every mote keeps the hour of the flame that shed it.** Evening amber, morning pale
     gold; if she takes another lamp's hour in the middle of a breath, the ribbon from there on is that hour,
     and the older part keeps its own. The ribbon is the chain's history, in the game's own rule.
   - A capped pole sheds no fire: a faint grey trail of the same length, no glow.
   - In the engine it goes the way a lit lamp's flame already goes (the cheapest path the PC has verified).
2. **Her body takes the breath** (the living body's skeleton; planted feet still do not slide):
   - a "heat" from the links: her lean, her stride, how far the coat, the braid and the scarf stream, and how
     the pole is carried (in front at rest, trailing behind her with the ribbon from link 3);
   - the vault in four silhouettes that read at the real camera: the plant (tip down ahead, both hands high),
     the pivot (the body swings up over a pole that bends), the release (the pole whips straight, legs forward,
     the coat flying), the flight into the pose the jump already has;
   - **a perfect plant or vault is shown by the body and the pole** (more bend, a harder whip, a burst of sparks
     at the tip), **never by a word**;
   - the exhale, three sizes by A7.9 (0 to 2 links: nothing but her ordinary settling; 3 to 5: the shoulders
     drop, the pole comes down; 6 and more: the pole comes round, its foot touches the stone, her head lifts
     toward what she lit).
3. **The camera** (§6.3, the signed numbers): the breath's easing back from link 3; in a breath of three links
   or more the frame rises to hold her apex; the vault's release kick. Switchable off, as written.
4. **The place answers** (A7.7) at links 4, 8, 12 and 16, behind or above her, each once, from the lab's own set
   (the picture behind does not move): a wave of the signs swinging one after another; pigeons lifting off the
   wall's top and wheeling out of the frame; the bells stirring by themselves; at 16 all of it.
5. **The notes** (A7.8): one short phrase of struck iron in a five-note set, synthesised through
   `pipeline/audio/synth` (one-shots, listed in the manifest and the catalogue as the pipeline demands); each
   link plays the next note; the phrase walks and never climbs like a scale. Listen to the phrase as a file
   before it goes in (render it, look at its spectrum and its envelope; say what you checked). If the pipeline
   refuses a new one-shot in less than an hour's work, stop, keep the stand-in click and say so.
6. **The exhale's answer (director's addition, from A7.9 "the hour voices of everything she lit come in
   together"):** when a breath of three links or more ends, the lamps she lit in it swell once, one after the
   other, in the order she lit them. The lit chain is the record (A7.10).
7. **Nothing is counted on the screen** (A7.10): no number, no meter, no word, no grade. The lab's own debug
   overlay may show the links for whoever tunes it.
8. **Sheets for the jury**, drawn as the screen over the dusk backdrop (`draw_street.py`'s way), cells wide
   enough to read the ribbon (320 pixels or more), from the showpiece record: S1 the beginner's breath, S2 the
   vault and the upper route, S3 the long line with its two answers, S4 the exhale. Each twice: the layer Off
   (and the body's heat off) and On, from the same record. Clips of the same for the owner
   (`previews/feel_lab/breath/`). A measures file: per breath its links, the ribbon's length at each link, top
   speed, the camera's distance, planted-foot slide (still 0), single-step pops of any body part.
   **Open every sheet yourself and fix what you see before the jury sees it.**

## The gate (the owner's own; `DIRECTOR_NOTES` 39)
Three blind viewers, fresh every round, see the Off and On sheets unlabelled and in random order. It passes only
at a **mean of 8 of 10 on "how exciting is this to watch" and on "how much do you want to go on watching", no
viewer under 7, On clearly above Off**, and at least two of three able to say in their own words what the glowing
trail is for. At most three rounds; the viewers' worst frame of each round is the next round's first job. If it
does not reach 8 in three rounds, the verifier says so plainly and nothing is called passed.

## Stage M-3 — the verifier
`bash tools/ci/gate.sh` (working-tree mode) green in every step (paste the table); both test targets green; the
four records replay to their digests under both styles; `docs/handoff/reports/feel_lab__M_final.md` (every
Unreal-side line added, each "unverified until the PC round"; the jury's scores round by round; what a player now
sees in the first minute; what is weak); and `docs/handoff/briefs/feel_lab_pc_roundM.md` **for the silent path**
(cite `pc_silent_path.md`; `Derle.bat`; the four replays against their digests; the showpiece's stills at its
marks; no key, no visible window, no sound while the owner is at the PC; what still needs the screen is listed,
not done). Three Turkish lines for the owner first.

## Not in this pass (each has a line in `docs/quality/GAP_PLAN.md` when you finish)
Sockets (A12), the awning arms, hush volumes (A7.11: they come with the first real anchor), the "his round" line
and its door, her held breath and the exhale as recorded sound, the hook (A5: the director's candidate for the
pass after this one, since the owner asks for showy ways forward).

## Rules
Portable code rules as always in `Core/` and `Shell/Demo/` (C++17/20, no Unreal includes, no exceptions or RTTI,
snake_case functions, no macros). Every new engine call must be one that `docs/ue_api_facts.json` lists as
VERIFIED or KNOWN. Never run a state-changing git command. Keep `docs/handoff/reports/feel_lab__M_PROGRESS.md`
current after every step (whoever continues reads it first). At most 3 build jobs. The account's weekly usage
is nearly spent: read only what a step needs; one full gate run, at the end.
