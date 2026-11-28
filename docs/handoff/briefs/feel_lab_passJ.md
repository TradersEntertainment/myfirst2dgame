# Feel lab, pass J — the first player's verdict: "the jumps are very bad", "there is nothing in the game"

From the creative director, 2026-11-28. Two parts, two agents, one after the other: **J-1 (this brief's first
half): the jump and the run, rebuilt on new numbers, after the gate's own tooling is repaired. J-2 (second half):
the body stops looking like a statue, and the strip gets something to do.** Each part ends with the whole Linux
gate green and a PC round brief.

## Why
The first packaged build went to a friend of the owner's today (the feel lab, phase B). The verdict came back
through the owner in one line (translated): **"there is nothing in the game, the jumps are very bad."** No session
record of that play exists on the owner's PC, so there are no numbers of what those hands did: only the verdict
and today's values. The owner's taste is binding (DIRECTION_V2: fun action in the hands: jump, strike, combos,
rumble); ACTION.md's signed numbers are not, where hands contradict them.

## Today's numbers, and the director's reading of the verdict
`Sunturn/Content/Sunturn/Data/feel.json`, body: run 3.6 m/s (0.11 s run-up, 14 stop steps, 22 turn-skid steps);
running jump apex 0.95 m reached at step 47 (0.39 s); standing jump apex 0.50 m; fall gravity 22.5; terminal 9.5;
air control 0.4; a fall of 1.15 m is already a HARD landing (12 recovery steps), a light one costs 4.
1. **It floats and it is weak at once:** 0.39 s to rise under a metre is a slow rise for a small height.
2. **A standing jump of half a metre is a hop.** A new player jumps from a standstill first.
3. **The air is stiff:** 0.4 of ground control; a misjudged jump cannot be saved.
4. **The ground is sluggish:** a slow run, a 0.18 s turn skid, recovery steps after ordinary landings.
5. **The body snaps between blocked poses** (part J-2).
The design's idea stays: the plain jump is modest and the POLE gives height (plant, spring, vault). What goes is
the float, the weak standing jump, the stiff air and the sluggish ground.

## Where you work
**Only inside the working copy `/home/user/wt/feel-j`** (a git worktree of the repository; every path below is
relative to it). Never touch `/home/user/myfirst2dgame`. Never run a state-changing git command: someone else
commits your files. You may write: `Sunturn/Source/Sunturn/Core/st_body.*`, `st_feel.*`, `st_strike.*`,
`st_feedback.*` (only where a number's meaning requires it), `Sunturn/Source/Sunturn/Shell/Demo/**`,
`Sunturn/Source/Sunturn/Shell/SunturnProbeDemo.cpp` and `SunturnPlayerController.cpp` (thin, conservative: nothing
Unreal-side can be tested here), `Sunturn/Content/Sunturn/Data/feel.json`, `probe_feel.json`,
`feel_playthrough_*_replay.txt`, `native/**`, `docs/design/ACTION.md` (the numbers of its body tables and a dated
note; no other section), `previews/feel_lab/**`, and your own reports and PC brief under `docs/handoff/`.

## Read first (and little else)
`docs/handoff/briefs/feel_lab.md` (what the lab is; "The PC round after each phase"), `docs/design/ACTION.md` A1
(the body's tables and their derivations) and 2.6 (the lamp post as the unit of level design), the body's and the
lab's headers (`Core/st_body.h`, `Shell/Demo/st_feel_lab.h`), `native/demo/Makefile` (its header lists every
target), `docs/BUGS.md` rows B-022 and B-025.

# J-1 — the tooling, then the jump and the run

## J0. First: close B-025 (so that every later red is yours)
`bash tools/ci/gate.sh --only mock,mock-selftest` is red at 48 of 50: since the force-feedback API was verified
from the engine's headers, the stubs declare it always, and two self-test cases that need an engine WITHOUT it
(`rumble-candidate-b-selected`, `rumble-neither-falls-back`) can no longer be built. Repair it as `docs/BUGS.md`
B-025 says: the force-feedback entry points the shell reaches behind `requires` are hidden by the stubs' `fallback`
mode (`REQUIRES_GUARDED` in `native/ue_stubs/gen_stubs.py`), so that the silent fallback is compiled again
(TECH_SPEC 9.6); `rumble-neither-falls-back` proves that in the fallback run; "b alone" is re-modelled if the
modes allow it without a new mechanism, else retired with its reason written beside it in `selftest.sh`; the
comment above `namespace SunturnRumble` in `SunturnPlayerController.cpp` no longer calls verified API unverified
(a comment-only edit). No test is weakened to turn green: say exactly what each of the two cases proves now.
Done when `mock` and `mock-selftest` are green.

## J1. The jump and the run: rulings (binding targets; ±10 % where the arithmetic needs room, and say where)
| | today | new default |
|---|---|---|
| run speed | 3.6 m/s | **4.8 m/s** (walk 1.5) |
| run-up to full speed | 0.11 s | **0.09 s** |
| stop | 14 steps | **9 steps** |
| turn skid | 22 steps above 1.5 m/s | **10 steps**, only above 2.5 m/s |
| running jump apex | 0.95 m at step 47 | **1.10 m at step 33** (the hang included) |
| standing jump apex | 0.50 m | **0.90 m** |
| shortest jump (a tap) | 0.35 m | **0.40 m** |
| fall gravity | 22.5 (1.8 × the rise) | **about 1.6 × the new rise gravity** (near 46) |
| terminal speed | 9.5 m/s | **15 m/s** |
| air control | 0.4 | **0.85** |
| light landing recovery | 4 steps | **2 steps** |
| hard landing | from a fall of 1.15 m | **only from a fall of about 1.6 m or more**; the jump's own fall is always light |
| running jump length | about 2.5 m | **stays about 2.5 m** (higher speed, shorter air) |
Coyote time, the jump and strike buffers, the hang's shape, the roll, the mantle, the plant, the spring's absolute
apex (iron top + 1.00 m, perfect + 1.35 m) and the vault are NOT retuned in this pass; re-derive only what
depends on the changed numbers (the apex table of A3.4, landing classes, the standstill assist, anything computed
from run speed). **What the plain jump could not reach must stay out of its reach** (the ladder bar at 1.4 m, a
port at 2.2 m, a crown at 2.6 m): check the strip and ACTION's reach sentences (2.6, A2) against a 1.10 m apex and
say if any block, gap or sentence must move; a gap that the old jump cleared must still be cleared, a gap that
needed the pole must still need it.

## J2. The five blind keys, re-centred on the new default
Keys 1 and 2 stay "the run-up" (1 = the default 0.09 s; 2 = 0.12 s). Keys 3, 4, 5 stay "the same jump, quicker
or slower": 3 = apex at step 29 (snappier, heavier), 4 = the default, 5 = apex at step 38 (floatier), each with
its fall gravity, terminal speed and hard-landing threshold scaled by the rule the present presets use (their
`about` lines say how), each landing the same 1.10 m apex and about the same length. The start stays "1+4".

## J3 (of J-1). Everything that pinned the old numbers
- `feel.json` (the base body and the presets, with honest `about` lines), `probe_feel.json` regenerated.
- The scripted play-throughs A and B (`native/demo/feel_script*.cpp`): re-author the inputs where the new arcs
  change timing, **keeping what every mark proves** (mark names stay; a mark may move in time). Regenerate
  `feel_playthrough_A.txt`, `_B.txt` and both replay records with the Makefile's targets. Report every digest old
  → new.
- The tests that pin numbers (`native/tests/test_body*.cpp`, `native/demo/test_feel*.cpp` and others you find):
  a test of a RULE stays as it is; a test of a NUMBER gets its expected value re-derived from the rulings above,
  with the derivation in its comment. Never loosen a tolerance to pass.
- `docs/design/ACTION.md`: the body tables of A1 (and any sentence that states one of the changed numbers) carry
  the new values and one dated line: "2026-11-28: the first player's hands rejected the earlier jump (0.95 m at
  0.39 s, standing 0.50 m, air control 0.4); DIRECTOR_NOTES section 32."
- `previews/feel_lab/jump_old_vs_new.png`: one picture, drawn by the lab's own preview tool or a few lines of
  Python from the body's real arcs: the old and the new running jump, standing jump and tap, as height against
  distance and against time, with the lamp post's bar, port and crown and a bollard drawn at their true heights.
  Look at it.

## J-1 is done when
`bash tools/ci/gate.sh` (working-tree mode, run from the working copy) is green in every step: paste its table.
`make -C native/demo test` passes in every configuration. Your report
`docs/handoff/reports/feel_lab__J1_final.md` states: the final numbers beside the rulings (and why any differs);
what in the strip or in ACTION had to move; every digest old → new; what B-025's two cases prove now; what is NOT
verified (everything in the engine; how it feels). And `docs/handoff/briefs/feel_lab_pc_roundJ.md`: pull,
`Derle.bat` (0 errors, 0 warnings), the replays of records A and B with and without keys against the new digests,
the garden's keys regression, a `Hisset.bat` check (one jump from a standstill, one running jump over the first
gap, one strike), two stills; then the friends' zip again exactly as round M0-F2 did it
(`docs/handoff/pc_runs/2026-11-28/m0f2/REPORT.md`: music and `Gen/Meshes` moved out for the cook and back, the
proof table from the container listings), the new zip's full path and size, the older zips renamed `GONDERME_…`.
Three Turkish lines for the owner first.

# J-2 — the body moves, and there is something to do (a second agent, after J-1 is merged)

## J3b. First of all in J-2: the first gap is a welcome, not an exam (added after J-1's report)
J-1 kept the strip as it was: the running jump is now 2.40 m long and the strip's gap is 2.4 m wide, so its
take-off window shrank from about 20 steps to about 11. A new player's first gap decides whether "the jumps are
bad". **Rule for the game's metrics from now on** (write it into ACTION 2.6 beside the reach sentence): a gap that
a plain running jump is MEANT to clear is at most 80 % of that jump's length (1.9 m today); from 80 % to 95 % it
is a reach that the mantle or coyote time may save; wider than that needs the pole. In the strip: the first gap a
player meets becomes 1.9 m; keep one gap of 2.3 m later in zone 1 as the reach, so that the measure "falls into
the gap" still exists and is reported for each gap by name. Re-author the scripts' gap sections, regenerate the
play-throughs and records, report every digest old → new and the take-off window of each gap in steps. This is
the only change in J-2 that moves a digest; do it first, then prove J4 and J5 against the digests it leaves.

## J4. No statue
Visual only: nothing here may change the body's simulation, the events or any digest (prove it: the play-through
digests before and after are equal). Portable code in `Shell/Demo/`, deterministic, driven by the body's own
state.
- Poses BLEND: rise, apex and fall as one blend driven by vertical speed (ACTION 867), every other pose change
  eased over four to six steps; no pop anywhere (measure the largest per-step jump of any part in the
  play-throughs and report it before and after).
- Take-off and landing have weight without costing input time: a squash on the take-off step itself (never a
  delay before the jump), a stretch on the rise, a squash on landing scaled by the impact speed, the pelvis drop
  that already exists.
- She leans into acceleration and into turns; the head leads a turn by a few steps.
- Dust: a small puff at take-off, at landing (scaled by impact) and at a turn skid, from the lab's glow quads.
- The camera's landing nudge as ACTION's camera table states it.

## J5. Something to do: light them all
Zone 2 gets a goal made only of what the strip already has. A line in the lab's HUD, Turkish first:
"Lambalar 2 / 6 · Lamps 2 / 6" (the count of the strip's lamps that burn, of those that CAN be lit with what the
strip offers: you define that set and prove with a scripted run that a first-time player can light them all);
a clock that starts at the first strike. When the last one lights: the sky's hour slides to dusk over three
seconds, the two bells ring once by themselves, the line becomes "Hepsi yandı · 1:42" with the session's best
time under it, and E starts again. No fail state, no text boxes, no tutorial; if sixty seconds pass at a lamp
that needs the cap or the copy, one short line appears beside it and goes when she moves on. Each round's
result is an event in the session record (so a friend's record tells us their times). Deterministic; a test
for the count, the end, the restart and the record's event.

## J-2 is done when
The gate is green again (table pasted), the play-through digests of positions equal those J3b left, the new goal has its
test and its scripted run, `docs/handoff/reports/feel_lab__J2_final.md` says what a player now sees and does in
their first two minutes, and the PC brief `feel_lab_pc_roundJ2.md` exists (as J's, with stills of the HUD line
and of the end).

## For both parts
Keep `docs/handoff/reports/feel_lab__J_PROGRESS.md` current after every step (a restart of this machine is
possible at any time; whoever continues reads it). The machine has 4 cores: builds with at most 3 jobs. The
account's weekly usage is nearly spent: no reading beyond what a step needs, no second run of a long test
unless it failed, one final gate run per part.
