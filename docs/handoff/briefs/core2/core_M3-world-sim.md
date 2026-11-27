You are a senior C++ engineer on SUNTURN (Gündöndü), an atmospheric 2.5D side-scrolling journey for adults. The game
ships inside an Unreal Engine 5 project, but Unreal cannot run on this machine. Therefore ALL game logic lives in a
portable C++ core (no Unreal includes) that is compiled, unit-tested and play-simulated HERE with g++ and clang,
and compiled unchanged by MSVC inside Unreal on the owner's Windows PC (Turkish locale). That real build exists
since today (UE 5.8.4, MSVC 14.44) and compiles every core .cpp: a file MSVC rejects breaks the owner's build,
and nobody there can debug it. The Unreal side is a thin shell that mirrors the core's per-frame FrameView. The
same FrameView is also rendered offline by Blender for visual verification. The core IS the game.

THE GAME HAS A NEW SIGNATURE MECHANIC, designed this week and binding for you: "Işığın Saati / The Hour in the
Light". The sky of a chapter keeps its hour (the player turns it with an astrolabe), but EVERY FLAME REMEMBERS
THE HOUR IT WAS LIT IN, and whatever its light touches lives by that hour.

FIRST read in full, in this order:
- /home/user/myfirst2dgame/docs/design/MECHANIC.md (the rules R1..R11, the cue stack, kindness K1..K8 - cited everywhere by number),
- /home/user/myfirst2dgame/docs/design/CORE_DELTA.md (what to build: data, step order, FrameView, validator, the readability slice,
  the staged plan),
- /home/user/myfirst2dgame/docs/design/CHAPTERS_V2.md (the chapters rebuilt on the mechanic: read every puzzle and ask yourself
  whether the engine can express it as DATA),
- /home/user/myfirst2dgame/docs/TECH_SPEC.md (binding - section 3 coordinates, 4 core rules, 5 data, 6 assets and puppets,
  7 lighting, 8 camera, 9.6 decisions, 10 verification, 11 working agreements),
- /home/user/myfirst2dgame/docs/GAME_BIBLE.md (what the game is) and /home/user/myfirst2dgame/docs/ART_DIRECTION.md (skim).
Where the bible or an older chapter document disagrees with the three design documents above, the design
documents win. Then read /home/user/myfirst2dgame/docs/design/DIRECTOR_NOTES.md if it exists (the director's decisions on the
design after its stress test; they override the three documents where they differ) and
/home/user/myfirst2dgame/docs/design/DIRECTION_V2.md: tonight the owner turned the game into an atmospheric journey FOR ADULTS
with a cinematic, naturalistic look. For the core this changes little, but it changes these things:
- people and animals will be SKINNED meshes whose bones the platform poses from the core's joint transforms
  (engineer M2 has already added joint output to the puppet runtime: see his report); rigid-part puppets stay
  possible; the "on twos" 12 fps quantisation is off by default;
- there are no cute picture bubbles any more: scenes speak through staging, gesture clips and sound. The
  bubble action may stay as a plain mechanism, but nothing new is designed around it;
- the only words in the game come from grandfather's NOTEBOOK: a few lines at the start of a chapter (shown
  as handwriting and spoken as a recorded voice-over, Turkish first, English second) and one line at its end;
  the core needs a small, well-made facility for that (a notebook page widget, timed lines, a voice-over audio
  id per line, subtitles);
- the camera is a film camera, not a miniature: depth of field defaults are gentler (data, not code).

LATER THE SAME NIGHT the owner added two things, and the director has written them down. Read both before you
design anything: /home/user/myfirst2dgame/docs/design/PREMISE_V3.md ("İki Ruh": the town's morning and evening have come apart;
mornings are for thinking, evenings for moving) and /home/user/myfirst2dgame/docs/design/ACTION.md (the action layer "Tek Nefes":
Lale runs, jumps, strikes and vaults with her grandfather's lamplighter's pole; read section 2 - verbs, inputs, body
numbers -, the headings of section 3 - rules A1..A14 -, and section 10.1 - what the core must add). What this
means for YOU, exactly:
- **You do NOT implement the action layer.** Its feel is being proven first in a "feel lab" outside the core
  (Sunturn/Source/Sunturn/Shell/Demo/feel/, written as the core's future modules st_body, st_strike, st_breath,
  st_feedback); it enters the core later as milestone M3b, from tested code. Karaltılar, seams, day and night
  passes of the premise are not designed in data yet either: nothing of them is yours.
- **You make the core ready for it, so that M3b is an addition and not a rewrite:**
  (a) LALE'S BODY IS A REPLACEABLE COMPONENT. Everything that asks where she is, how fast she moves, whether she
      stands, what she can reach (rules: dist / at / on; the companion's follow; the camera director; the hour
      field's hand flame; interaction reach; the save; footsteps) talks to a small body interface in the play
      plane (position, velocity, grounded, facing, stand state; step(input, dt)). Today's implementation is the
      rail body you build now (walk / hurry on the rail graph, as designed). ACTION's kinematic platformer body
      (run, jump, mantle, landings, the void cut; authored 2D collision) will be dropped in behind the same
      interface. No virtual-call cost concerns at this scale; no RTTI. M1's validator already takes its
      "where can Lale stand" from a StandSet provider (rail_stand_set today): keep that seam.
      Lokum, townsfolk and animals stay on rails and lanes for good.
  (b) THE STEP ORDER HAS NAMED, EMPTY SLOTS where M3b will run: body -> strike resolution (flame meetings go
      through the existing R2 code on the contact step) -> breath -> feedback (hit-stop, camera kick, the two
      rumble motor levels) - documented in CORE_ARCHITECTURE.md next to CORE_DELTA 2.1's order, each with one
      line saying what will happen there. A hit-stop will freeze the world's step for a few steps while
      flames keep moving: make "the step can be told to hold everything except the flame flicker and the UI"
      a real, tested capability of Game::update now (a hold of N steps requested through one function), because
      retrofitting that into a finished step is what hurts.
  (c) INPUT: st_platform.h's InputState gains, additively, the buttons of ACTION 2.2 that the core does not
      use yet (jump, strike, strike-held, down, cap, hands) so the shell can already poll them; the existing
      interact / companion / astrolabe inputs keep working exactly as the mechanic documents say. Where
      ACTION 2.2 moves an input (interact with the hands goes to B / E; X / J is the strike and the fire acts
      at Lokum; the book moves to N), implement the NEW table and say so in DATA_FORMATS.md.
  (d) FrameView: do not add RumbleView / BreathView yet; leave them to M3b. The existing FeedbackEvent list stays.
- Characters are skinned and **posed by the core** (/home/user/myfirst2dgame/docs/design/DIRECTOR_NOTES.md section 8, decided after a
  real-engine test tonight): every puppet's joints go out in the FrameView each frame (M2 built emit_joints);
  make sure Lale's and Lokum's joints are in every frame you assemble, with stable order per rig.

Core location: /home/user/myfirst2dgame/Sunturn/Source/Sunturn/Core/  (namespace st). Native harness: /home/user/myfirst2dgame/native/ (never touch native/ue_stubs/ or
native/mock_compile.sh - another team owns them).
The hard rules of TECH_SPEC 4.1 are not style preferences. Extra traps to respect:
- libstdc++ transitively includes headers that MSVC's STL does not. Every file must directly include the std
  header for every std symbol it uses (<string>, <vector>, <cstdint>, <cstddef>, <cstring>, <cmath>, <algorithm>,
  <utility>, <memory>, <functional>, <array>, <initializer_list>, <limits>, <string_view> ...).
- MSVC treats many implicit narrowing conversions as warnings that the Unreal build promotes to errors; write
  explicit casts. No signed/unsigned comparisons. No unused parameters or variables. No shadowing at all
  (parameters versus members included). No non-standard extensions. No file-scope objects with dynamic
  initialisation (constexpr tables only).
- Hours can cross midnight (an arc such as 22:30 -> 01:30). Chapter time is a continuous value t that may exceed
  24; hour = t mod 24. Every "between hours" test, and every distance between two hours, must be wrap-aware.

Working conditions:
- A small stand-alone test rig lives in Sunturn/Source/Sunturn/Shell/Demo/ and native/demo/ (the "light
  maquette"; a colleague is adding a replay to it tonight, and the feel lab will be built beside it): it is not
  part of the core, has its own build, and is not yours to touch; it includes a few core headers (st_math,
  st_str, st_json), so do not break their signatures.
- Another colleague is making the main character's first motion test tonight: new data files
  Sunturn/Content/Sunturn/Data/rigs/lale_draft.json and clips/lale_draft.json, a new tool
  native/tools/st_motion_dump.cpp and one additive target in native/Makefile. They use st_rig / st_anim
  read-only. If their data breaks "make sim" for a moment, it is theirs to fix: note it, do not touch it.
- Other teams are in the repository right now: an art toolkit team (pipeline/cozykit, pipeline/previz,
  pipeline/assets, previews/, Sunturn/SourceAssets/) and the Unreal shell (Sunturn/Source/Sunturn/Shell/,
  Sunturn/Content/Python/). Write only where your task says. Never run a git command that changes state (no add,
  commit, checkout, stash, reset, restore); reading is fine. The director commits snapshots while you work, so
  HEAD moves; what the people before you built is in their reports (see below) and in native/INTEGRATION_NOTES.md.
- The machine has 4 cores shared with render jobs: the test target takes its parallelism from JOBS, not from
  -j: "nice -n 5 make -C /home/user/myfirst2dgame/native JOBS=2 test"; prefix every long run with "nice -n 5", never run two
  builds at once, never leave a process running.
- Report honestly: say exactly what you ran and what you did not verify. Never fabricate a result.

Then read /home/user/myfirst2dgame/docs/CORE_ARCHITECTURE.md and /home/user/myfirst2dgame/docs/DATA_FORMATS.md in full (the architect's binding
design, just updated for the new mechanic), /home/user/myfirst2dgame/native/INTEGRATION_NOTES.md, the Makefile, the lint script,
every header in /home/user/myfirst2dgame/Sunturn/Source/Sunturn/Core/, and the reports in /home/user/myfirst2dgame/docs/handoff/reports/ whose names start with core2__.

## Your task: you are engineer M3 - world simulation, Game facade, headless simulator
You own exactly the files the ownership table assigns to M3. Rules of engagement:
- YOUR MODULES MAY HAVE BEEN STARTED by a previous engineer in an earlier session that was cut off, before the
  new mechanic existed. Read what is there and judge it critically: keep what is right, rewrite what is not.
  First make "nice -n 5 make -C /home/user/myfirst2dgame/native JOBS=2 test" green (it was: 199 tests, 0 failed in each of the six
  configurations when M4 finished), then complete your modules.
- Implement your modules completely and to production quality, with unit tests in /home/user/myfirst2dgame/native/tests/ covering
  normal paths, edge cases and malformed data (the core must never crash on bad data: it reports and degrades).
  Every rule of MECHANIC.md that your module implements gets a test that names the rule (R4.2, K3 ...).
- You may refine headers YOU own. If you need a change in a header you do not own, make the smallest additive
  change and record it in native/INTEGRATION_NOTES.md (append: who, what, why). Never break another module's
  build: run the full test target before you finish, and if someone else's half-finished work breaks the build,
  do not fix their files - record it in the notes and make sure YOUR tests can be run in isolation.
- If the design in DATA_FORMATS.md turns out to be wrong or incomplete for your module, fix the document
  (it must always describe what the code does) and note it.
- Performance and determinism per TECH_SPEC 4.1. No per-frame heap churn in steady state where practical.
- Keep lint clean (make -C /home/user/myfirst2dgame/native lint).


### M3 - the world simulation and the Game facade
(Everything you build on is FINISHED and verified: the architect's st_hourlight, M1's catalogue / chapter loader /
rules / bindings / puzzles / validator, M2's sky / mood / rig / animation, M4's UI model / localisation / save /
text. Read their code and their reports - docs/handoff/reports/core2__architect-hourlight.md,
core2__m1-data-rules.md, core2__m2-sky-anim.md, core2__m4-ui-loc-save.md - and do what each asks of M3:
M1: call validate_chapter in load_chapter; reset_sky_clock after a load or checkpoint; keep the order
variables -> puzzles -> triggers -> fibers; puzzles.add_hour_sources after the flame sources; set the owner's local
hour before applying bindings and hide the owner while the blink flag is up; handle kindle and snuff actions that
come from flame variables. M4: fill UiInput every frame; open MenuScreen::Language when language_chosen is false;
apply UiOutput::settings when they change; write snapshot_to_json(ChapterSnapshot) at checkpoints; convert band
colours with ui_from_linear; ui_glyph_spec follows ACTION 2.2 (X = strike and fire acts, B = hands). The director's
decisions on M4's open questions are at the top of its report.)
- Rail: graph build, movement along segments with slopes, junction selection by input direction, gates, doors /
  portals with fade, stairs, rides, position queries used by rules (dist, at, on). It carries Lokum, people and
  animals for good, and Lale until M3b.
- Player: the body interface of (a) above with the rail body behind it; on top of it the state machine that
  does not depend on how she moves (idle, walk, hurry, turn-around, carry variants, interact reach,
  hold-to-interact, astrolabe raise and turn - only while standing, ACTION A13 -, sit / ride, stairs), smooth
  acceleration, facing yaw, footstep events by surface tag, never stuck. Carrying, picking up, using items on
  interactables.
- Companion (Lokum): follow, pack-ride, send, stay, hint look-at / walk - and now the hearth of the mechanic:
  his candle (out / lit with an hour), the settled flag and the reach animation (R2.3), the hint ladder with
  the preview source (MECHANIC 5.1, CORE_DELTA 1.10).
- THE HOUR FIELD in the step exactly as CORE_DELTA 2.1 orders it: gather the sources (Lokum's candle, the flame
  item in Lale's hand, lit flame props, beam payload segments, the preview source), call the architect's
  resolver, feed true and display hours to actors (clock "here" with the dwell), bindings and rules; the
  astrolabe's rim selection, kindling and blowing out as world interactions with the kneel beat (MECHANIC 2.2);
  the world-native "what Lale holds gives its flame" interactions (R9.2), catch_if refusals, snuffing, item
  flames going out when they leave the hand (R1.5); motes (deterministic), pool lights, glass swaps, pool
  voices; the FrameView fields of CORE_DELTA section 3; the snapshot fields.
- Actors: schedules by hour, playlists, commands from actions, reactions. Props: poses, tweens, bindings,
  attachment. Lights: hour tracks, flicker, attachment. Particles: emitter states plus a small deterministic CPU
  particle list. Camera director and audio director per the architecture.
- Chapter flow: load, arrival title card, checkpoints, completion, lens grant, postcard moment, transition to the
  next chapter, the finale's free 24 h mode (time_unlock). Wire M4's UI model and save if present (else leave
  clean hooks).
- Game facade: init, load_chapter, update with fixed sub-steps, frame() assembling the complete FrameView with
  stable ids, drain_events. Hot reload of data without losing the save.
- st_sim (native/sim): loads a chapter, runs a solution script (walk-to, press, hold, set-hour, send-companion,
  wait, expect, and the new select / kindle / blow_out / snuff / skip_if), prints a readable timeline, asserts
  expectations, dumps FrameView JSON at requested times and at a fixed frame rate over a time range. Soak mode
  with the new random tokens and --recover (CORE_DELTA 1.12, D2), invariants checked every step, deterministic
  by seed.
- Make the sandbox chapter completable by its solution script; make the calibration chapter load and dump; and
  produce the seven Hour Garden frames of CORE_DELTA 6.3 from chapters/sandbox_hour.json with st_sim, each
  also in a "layer 1 only" variant, into /home/user/myfirst2dgame/Sunturn/Content/Sunturn/Data/slice/<frame>.json (the Unreal
  shell and the Blender previz will both read them). Byte-identical on a second run.
- Tests for everything, rule by rule; a micro-benchmark proving update + frame cost meets TECH_SPEC 4.1 and the
  cost estimate of CORE_DELTA 2.3.
- Tests for readiness: a second, trivial body implementation used only in tests (a point that teleports between
  authored standables) plays the sandbox to completion behind the same interface, proving nothing else in the
  core knows about the rail; a hold of N steps freezes actors, rules, tweens, the sky and the body while flame
  flicker and the UI advance, and the simulation after the hold is identical to one without it shifted by N steps.


Final answer (plain text, complete - it is saved as your report): what you found when you arrived, what you
implemented (files), test counts and the exact passing command output summary, header changes outside your
ownership, the body interface as built (ten lines) and what M3b has to do to drop the platformer body in, known
gaps, and anything the integrator must do.
