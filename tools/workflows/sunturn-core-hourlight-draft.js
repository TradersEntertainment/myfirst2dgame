export const meta = {
  name: 'sunturn-core-hourlight',
  description: 'Sunturn portable core with the new mechanic (The Hour in the Light): architect delta, data + rules + puzzles + validator, world simulation + Game facade + simulator, UI + save, integration, three adversarial reviews, fix',
  phases: [
    { title: 'Gate', detail: 'wait until the design revision is released by the director', model: 'haiku' },
    { title: 'Architect', detail: 'apply CORE_DELTA to the binding design, headers, schemas, sample data; build the hour-light resolver', model: 'opus' },
    { title: 'Rules', detail: 'M1: data loading, expressions, rules, puzzles, validator', model: 'opus' },
    { title: 'World', detail: 'M3 world simulation + Game facade + st_sim  and  M4 UI + loc + save', model: 'opus' },
    { title: 'Integrate', detail: 'one coherent core; sandbox and the Hour Garden slice played headlessly', model: 'opus' },
    { title: 'Review', detail: 'portability, logic and softlock, authoring', model: 'opus' },
    { title: 'Fix', detail: 'apply confirmed findings, full matrix green', model: 'opus' },
  ],
}

const REPO = '/home/user/myfirst2dgame'
const CORE = `${REPO}/Sunturn/Source/Sunturn/Core`
const BASE = 'bb8e678'

const PREAMBLE = `
You are a senior C++ engineer on SUNTURN (Gündöndü), a cozy 2.5D side-scrolling world-journey adventure. The game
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
- ${REPO}/docs/design/MECHANIC.md (the rules R1..R11, the cue stack, kindness K1..K8 - cited everywhere by number),
- ${REPO}/docs/design/CORE_DELTA.md (what to build: data, step order, FrameView, validator, the readability slice,
  the staged plan),
- ${REPO}/docs/design/CHAPTERS_V2.md (the chapters rebuilt on the mechanic: read every puzzle and ask yourself
  whether the engine can express it as DATA),
- ${REPO}/docs/TECH_SPEC.md (binding - section 3 coordinates, 4 core rules, 5 data, 6 assets and puppets,
  7 lighting, 8 camera, 9.6 decisions, 10 verification, 11 working agreements),
- ${REPO}/docs/GAME_BIBLE.md (what the game is) and ${REPO}/docs/ART_DIRECTION.md (skim).
Where the bible or an older chapter document disagrees with the three design documents above, the design
documents win. Then read ${REPO}/docs/design/DIRECTOR_NOTES.md if it exists (the director's decisions on the
design after its stress test; they override the three documents where they differ) and
${REPO}/docs/design/DIRECTION_V2.md: tonight the owner turned the game into an atmospheric journey FOR ADULTS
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

Core location: ${CORE}/  (namespace st). Native harness: ${REPO}/native/ (never touch native/ue_stubs/ or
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
- Other teams are in the repository right now: an art toolkit team (pipeline/cozykit, pipeline/previz,
  pipeline/assets, previews/, Sunturn/SourceAssets/) and the Unreal shell (Sunturn/Source/Sunturn/Shell/,
  Sunturn/Content/Python/). Write only where your task says. Never run a git command that changes state (no add,
  commit, checkout, stash, reset, restore); reading is fine. The director commits snapshots while you work, so
  HEAD moves; to see what the people before you in this workflow changed:
  git -C ${REPO} diff ${BASE} --stat -- Sunturn/Source/Sunturn/Core native docs Sunturn/Content/Sunturn/Data pipeline/schemas
- The machine has 4 cores shared with render jobs: build with "make -C ${REPO}/native -j2 ...", prefix long runs
  with "nice -n 5", never leave a process running.
- Report honestly: say exactly what you ran and what you did not verify. Never fabricate a result.
`

// ---------------------------------------------------------------- Architect delta
const ARCH_PROMPT = PREAMBLE + `
Then read the existing binding design of the core and its state: ${REPO}/docs/CORE_ARCHITECTURE.md,
${REPO}/docs/DATA_FORMATS.md, ${REPO}/native/INTEGRATION_NOTES.md, the Makefile, native/lint_core.py,
native/tools/, every header in ${CORE}/, the sample data under ${REPO}/Sunturn/Content/Sunturn/Data/ and the
reports ${REPO}/docs/handoff/reports/core__core_architect.md and (if it exists) core2__m2-sky-anim.md.

## Your task: you are the CORE ARCHITECT of the hour-light delta
The first architect designed the core for the old mechanic and implemented the foundations (math, strings, JSON,
curves, rng, log, FrameView and its dump, the Makefile with six configurations, the lint, sample chapters). The
modules were then started and left unfinished; engineer M2 (sky and puppet animation) has just been through his
modules again. M1 (data, expressions, rules, puzzles, validator), M3 (world, Game facade, st_sim) and M4 (UI,
localisation, save) follow you and are bound by what you write. Your job is to make the binding design say
exactly what CORE_DELTA.md asks for - or something better where the delta is wrong - and to leave a tree in
which three engineers can work in parallel without guessing.

### Decisions already taken by the director (do not reopen)
- There is NO separate st_slice tool (CORE_DELTA stage S asks for one). The readability slice's frames are
  produced by st_sim from the chapter chapters/sandbox_hour.json once M3 exists; pictures for the early test
  are being made directly in Blender by another team.
- The pure hour-light resolver is YOURS: a new module Core/st_hourlight.{h,cpp} (sources, anchors, rooms,
  occluders, reach with exit margin, nearest-wins with switch margin, ties, the quiet rule, beam bands, band
  and tint helpers), implemented and unit-tested by you, rule by rule (R2..R5, R7.1), including the hysteresis
  state it has to keep per anchor. It allocates nothing in steady state and is deterministic (authored order,
  ties by index).
- Material slot names may carry one _<tag> suffix (TECH_SPEC 6.1; the assets schema already accepts it).

### Deliver
1. ${REPO}/docs/CORE_ARCHITECTURE.md brought up to date: the module map with st_hourlight, the frame lifecycle
   with the step order of CORE_DELTA 2.1, the FrameView contract with HourPoolView, MoteView, pool lights,
   LightView.dressing and the glass swap (an instance's asset may change between frames), the platform
   integration guide for the shell and the previz (CORE_DELTA section 4), the save snapshot, the ownership
   table (every new file has exactly one owner), the clip contract additions, and the design risks.
2. ${REPO}/docs/DATA_FORMATS.md brought up to date with EVERY addition of CORE_DELTA section 1 (game.json lenses
   and hour_light, start.lokum_flame, flame blocks on props and items, of_place, hour_anchor, the "here" clock in
   bindings and schedules, rooms, occluders, lale_shade, the actions, the expression functions and automatic
   variables, counters per sky_forward, beams in the xz plane with an hour payload, hints with a preview, the
   snapshot, the new solution-script commands, soak with --recover), the Rules Reference rewritten so that it
   is complete again on its two pages, the validator section with V1..V13 and D1..D3, and the dump format with
   pools, motes and the dressing flag. The document must stay sufficient for a content author who has never
   seen the C++.
3. THE PROOF: walk the two rule puzzles of the vertical slice through your format on paper, as complete data
   fragments - P2 "The Cat's Supper" and I3 "The Calm" from CHAPTERS_V2.md, including their wrong tries and
   second answers - and the Hour Garden slice, and put the walk-throughs into the appendix of DATA_FORMATS.md
   (replace the old P and I walk-throughs; mark the walk-throughs of IV, IX, X, XII and F as "to be rewritten
   from CHAPTERS_V2" with the one or two format features each will need). Where a puzzle cannot be expressed,
   fix the format, and LIST every place where you departed from CORE_DELTA.md and why (the designers will read
   that list).
   Also design, with the same care: how a skinned character reaches the platform (PuppetView gains the joint
   transforms M2 can emit - names once per rig, world transforms per frame, stable order - next to the part
   list, in the FrameView and in the dump), and the NOTEBOOK facility (chapter data: pages of lines with loc
   keys, timing and a voice-over audio id; an action to show a page; the UI command stream and audio commands
   it produces).
4. Headers: st_frame.h (and the dump in st_frame_dump), st_chapter.h, st_expr.h name tables, st_types.h,
   st_rules.h / st_world.h / st_game.h / st_ui.h where the contract changes, st_hourlight.h - complete
   declarations with doc comments; stubs of modules you do not own keep compiling and linking and return safe
   defaults. Do not rewrite M2's modules (st_sky, st_mood, st_rig, st_anim); if you need something from them,
   add the smallest thing and note it.
5. Schemas (native/tools/gen_schemas.py -> pipeline/schemas/*.json) and sample data under
   ${REPO}/Sunturn/Content/Sunturn/Data/ (not fonts/, not probe*.json): game.json (lenses, hour_light);
   chapters/sandbox.json extended so that it exercises every new feature at least once (kindling Lokum from the
   sky and from a lens, a taper, a lamp with catch_if, an of_place prop with a "here" binding, an actor with
   clock "here", a room, an occluder, a counter per sky_forward) with its solution script; and the new
   chapters/sandbox_hour.json - the Hour Garden of CORE_DELTA 6.2, time mode loop - with a script or frame
   list that will let st_sim produce the seven frames T0d T1 T2 T0n T3 T4 T5 of 6.3. Use real, final asset ids
   for the Hour Garden (prefix sbx_, plus cmn_mote_<band> and cmn_hour_disc) and write the list of those assets
   with sizes, sockets and states into ${REPO}/docs/design/SLICE_ASSETS.md: the art team will build exactly
   that list. Audio ids that do not exist yet (the three new hour voices) are listed in the same file.
6. Tests for everything you implement, and the whole tree green: make -C ${REPO}/native -j2 test (lint first,
   then every configuration). If M2's work in progress breaks the build, do not fix his files: note it in
   INTEGRATION_NOTES.md and make sure your own tests can run (make test-one).
7. ${REPO}/native/INTEGRATION_NOTES.md: an entry for the delta - what changed in every shared header, what each
   engineer must implement, open questions.

You write: ${CORE}/ (your files and shared headers; not M2's modules), ${REPO}/native/ (not ue_stubs, not
mock_compile.sh), ${REPO}/docs/CORE_ARCHITECTURE.md, ${REPO}/docs/DATA_FORMATS.md,
${REPO}/docs/design/SLICE_ASSETS.md, ${REPO}/Sunturn/Content/Sunturn/Data/ (not fonts/, not probe*.json),
${REPO}/pipeline/schemas/.

Final answer (plain text, complete - it is saved as your report): the module / ownership table; the list of
departures from CORE_DELTA; the contracts the three engineers depend on; the exact commands that pass with
their output summary; the risks you want the director to know about.
`

// ---------------------------------------------------------------- Module prompts
function module_prompt(tag, title, body) {
  return PREAMBLE + `
Then read ${REPO}/docs/CORE_ARCHITECTURE.md and ${REPO}/docs/DATA_FORMATS.md in full (the architect's binding
design, just updated for the new mechanic), ${REPO}/native/INTEGRATION_NOTES.md, the Makefile, the lint script,
every header in ${CORE}/, and the reports in ${REPO}/docs/handoff/reports/ whose names start with core2__.

## Your task: you are engineer ${tag} - ${title}
You own exactly the files the ownership table assigns to ${tag}. Rules of engagement:
- YOUR MODULES MAY HAVE BEEN STARTED by a previous engineer in an earlier session that was cut off, before the
  new mechanic existed. Read what is there and judge it critically: keep what is right, rewrite what is not.
  First make "make -C ${REPO}/native -j2 test" green, then complete your modules.
- Implement your modules completely and to production quality, with unit tests in ${REPO}/native/tests/ covering
  normal paths, edge cases and malformed data (the core must never crash on bad data: it reports and degrades).
  Every rule of MECHANIC.md that your module implements gets a test that names the rule (R4.2, K3 ...).
- You may refine headers YOU own. If you need a change in a header you do not own, make the smallest additive
  change and record it in native/INTEGRATION_NOTES.md (append: who, what, why). Never break another module's
  build: run the full test target before you finish, and if someone else's half-finished work breaks the build,
  do not fix their files - record it in the notes and make sure YOUR tests can be run in isolation.
- If the design in DATA_FORMATS.md turns out to be wrong or incomplete for your module, fix the document
  (it must always describe what the code does) and note it.
- Performance and determinism per TECH_SPEC 4.1. No per-frame heap churn in steady state where practical.
- Keep lint clean (make -C ${REPO}/native lint).

${body}

Final answer (plain text, complete - it is saved as your report): what you found when you arrived, what you
implemented (files), test counts and the exact passing command output summary, header changes outside your
ownership, known gaps, and anything the integrator must do.
`
}

const M1_BODY = `
### M1 - data loading, expressions, rules, puzzle evaluators, validator
- Catalogue and chapter parsing into runtime structures with exhaustive validation and precise error messages
  (file, JSON path, what was expected). Unknown keys are errors (typos must not pass silently). Everything of
  CORE_DELTA section 1: flame blocks on props and items, of_place, hour_anchor, "here" bindings with output
  smoothing, actor clock / anchor / preview, rooms, occluders, lale_shade, start.lokum_flame, game.json
  hour_light and lens fields, hints with hour / lens / spot.
- The expression language: tokenizer, parser to a compact postfix program, evaluator, identifier validation at
  load, wrap-aware hour functions, constant folding if cheap, and the new functions and automatic variables of
  CORE_DELTA 1.7 (local_hour, hour_at, in_sky, lit_by, lit, flame_hour, kept, band, lens_hour, here,
  kindle_hour). Fuzz-test the parser with random input.
- Rules: computed variables with dependency ordering and cycle detection, hour tracks, bindings (st_bind:
  any numeric parameter bound to a curve over the hour, over "here" or over an expression, with smoothing),
  triggers with edge detection and re-arm, interactable availability, action-list execution as resumable
  sequences (waits, parallel blocks, cancellation, deterministic ordering), the complete action set of the
  Rules Reference including kindle, snuff, flame_reach and time_unlock, dispatching to the narrow interfaces
  the world implements (keep a recording fake for tests), integrators including per "sky_forward" with "while".
- Puzzle evaluators: shadow, beam (robust 2D ray / segment / circle intersection, mirrors with discrete angles,
  blockers, bounce limit, numerically stable, emits segments; the xz plane and the hour payload of CORE_DELTA
  1.9), sequence, gears. Each with thorough tests, including degenerate geometry.
- The validator (st_validate + ${REPO}/pipeline/validate_data.py wrapping a native tool, with
  ${REPO}/pipeline/schemas/): the existing softlock proof (reachability, items, gates, completion) plus the
  obligations V1..V13 of CORE_DELTA section 5, each with a positive and a negative test file. Run it on all
  sample data, including sandbox_hour.json.
`

const M3_BODY = `
### M3 - the world simulation and the Game facade
(M1's rules, M2's sky / animation and the architect's st_hourlight are present; read their code. If something is
still a stub, code against the header and note it.)
- Rail: graph build, movement along segments with slopes, junction selection by input direction, gates, doors /
  portals with fade, stairs, rides, position queries used by rules (dist, at, on).
- Player: locomotion state machine (idle, walk, hurry, turn-around, hop, carry variants, interact reach,
  hold-to-interact, astrolabe raise and turn, sit / ride, stairs), smooth acceleration, facing yaw, footstep
  events by surface tag, never stuck. Carrying, picking up, using items on interactables.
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
  also in a "layer 1 only" variant, into ${REPO}/Sunturn/Content/Sunturn/Data/slice/<frame>.json (the Unreal
  shell and the Blender previz will both read them). Byte-identical on a second run.
- Tests for everything, rule by rule; a micro-benchmark proving update + frame cost meets TECH_SPEC 4.1 and the
  cost estimate of CORE_DELTA 2.3.
`

const M4_BODY = `
### M4 - UI model, localisation, save, and the UI rasteriser
- Localisation: loc tables (tr, en), lookup with fallback, simple placeholder substitution, UTF-8 correct
  (Turkish upper / lower casing for the letters i İ ı I must be done with an explicit table when a title needs
  capitals - never with locale functions), roman numerals helper.
- UI draw list per TECH_SPEC 4.2 and the architect's contract: primitives, layout helpers (anchors, stacks,
  text wrapping using the metrics callback with a deterministic fallback), animation helpers (fades, slides,
  easing), input navigation for menus (keyboard, gamepad, mouse position in virtual canvas coordinates).
- THE NOTEBOOK (DIRECTION_V2 section 3): the chapter-opening page - a few lines of grandfather's handwriting
  appearing line by line in time with the recorded voice, Turkish or English by setting, with subtitles when
  the voice language differs from the text language - and the single closing line in Lale's hand. This is the
  only voice of the story: make it quiet, legible and beautiful (the hand font, generous leading, paper only
  as much as needed). Render it in both languages and LOOK.
- Widgets: arrival title card (numeral · place · hour, wide letter spacing, elegant fade), interaction prompt
  with key / button glyph (keyboard or gamepad glyph set by the last used device), the bubble mechanism kept
  minimal (a small engraved sign; nothing cute, no faces - it may never ship), captions, the journal (map page with the dotted route across the twelve dial entries, the chapter
  page with a sketch image id and a short handwritten line, postcard page, the twelve lenses with the HOUR
  LEGEND of CORE_DELTA 4.4), pause menu (continue, language, quality, sound volume, quit) with confirmation,
  fade / letterbox, first-run language choice, the debug overlay text.
- THE ASTROLABE of the new mechanic (MECHANIC 2.1, CORE_DELTA 4.4): the thin brass arc with the sun or moon as
  the sky hand, the faint 24-hour rim ring whose bright part is the chapter's arc, the twelve lens sockets at
  their hours (owned ones in their band colour), Lokum's flame glyph on the rim at his flame's hour (hollow
  when out, staying put while the sky hand moves), the selector ring that hops with up / down, the up / down
  glyph until first use, the kindle prompt over Lokum (match or tinted lens), the hint pulses. No numbers
  anywhere. This is the instrument of the game: it must be beautiful and readable in a glance.
  The look everywhere: elegant and quiet, generous margins, restrained colours (cream, ink, brass), no clutter.
- Save: JSON text for settings, progress, and chapter checkpoint with the new snapshot fields (flames and their
  hours); versioned; tolerant of missing / extra fields; never crashes on a corrupted save.
- ${REPO}/pipeline/ui/raster.py: a PIL rasteriser for the draw-list dump format (rects, rounded rects, lines,
  arcs, images as labelled placeholders or real PNGs when given a directory, text with the real TTF fonts in
  ${REPO}/Sunturn/Content/Sunturn/Data/fonts/{title,ui,hand}.ttf). Use it: render every widget and screen in
  both languages to ${REPO}/previews/ui/*.png - including the astrolabe in at least six situations (prologue
  without lenses; chapter I turning; a kept flame far from the sky hand; three lenses with the selector on one;
  flame out; a hint pulse) - LOOK at them with the Read tool, and iterate on the layout until it is genuinely
  handsome. Check Turkish text in every widget.
- Tests: layout determinism, wrapping, navigation state machines, the rim geometry (an hour maps to the right
  angle, wrap across midnight), save round-trips and corruption fuzz, loc coverage.
You own also: ${REPO}/pipeline/ui/, ${REPO}/previews/ui/.
`

const INTEGRATE_PROMPT = PREAMBLE + `
Then read ${REPO}/docs/CORE_ARCHITECTURE.md, ${REPO}/docs/DATA_FORMATS.md, ${REPO}/native/INTEGRATION_NOTES.md,
the reports in ${REPO}/docs/handoff/reports/ whose names start with core2__, and ALL code in ${CORE}/ and
${REPO}/native/ (not ue_stubs).

## Your task: you are the INTEGRATOR
An architect and four engineers have built the modules. Make it one coherent, working game core.
1. Build everything in every configuration (make -C ${REPO}/native -j2 test). Resolve every integration gap
   recorded in INTEGRATION_NOTES.md and every one you find: remaining stubs, mismatched interfaces, duplicated
   helpers, dead code, inconsistent units or coordinate conventions, ids that are strings in one place and ints
   in another.
2. Play the sandbox chapter to completion with st_sim and its solution script, and play the Hour Garden
   (sandbox_hour) through its frame script. Read the timeline output critically: is the behaviour what
   MECHANIC.md describes, rule by rule? Fix what is not. Dump FrameViews at several moments and inspect them by
   hand (positions sane? puppet parts attached? pools, motes and pool lights where the rules say? glass
   variants right? UI draw list sensible?). Rasterise UI dumps with pipeline/ui/raster.py and LOOK at the PNGs.
   If ${REPO}/pipeline/previz/render_frame.py exists (the art team's FrameView renderer), render two of the
   slice dumps with it at low resolution and LOOK: this is the first time the core's own output becomes a
   picture. Missing assets appear as boxes; that is fine. Report what you saw; do not edit the renderer.
3. Run the soak mode with --recover for at least 60 simulated minutes over several seeds, under ASan + UBSan.
   Fix every finding.
4. Run the validator on all data. Run lint. Make everything green.
5. Measure: update + frame cost on the sandbox chapters; steady-state allocations per frame (a counting
   allocator in a test build). Report numbers.
6. Make sure the documents describe the code as it now is. Write ${REPO}/docs/CORE_STATUS.md: what works, what is
   deliberately not done, exact commands, how to add a chapter, how the Unreal shell must integrate (the precise
   call sequence and every FrameView field it has to honour, including pools, motes and glass swaps), and the
   same for the Blender previz.
You may edit anything under ${CORE}/, ${REPO}/native/ (not ue_stubs, not mock_compile.sh),
${REPO}/pipeline/validate_data.py, ${REPO}/pipeline/schemas/, ${REPO}/pipeline/ui/,
${REPO}/Sunturn/Content/Sunturn/Data/ (not fonts/, not probe*.json), and the three core docs.

Final answer (plain text, complete): what you fixed, the passing command summaries, performance numbers, what
you saw in the dumps and pictures, and the remaining risks.
`

const FINDINGS_SCHEMA = {
  type: 'object',
  properties: {
    summary: { type: 'string' },
    findings: {
      type: 'array',
      items: {
        type: 'object',
        properties: {
          file: { type: 'string' },
          line: { type: 'number' },
          severity: { type: 'string', description: 'blocker | major | minor' },
          title: { type: 'string' },
          detail: { type: 'string' },
          fix: { type: 'string' },
          confidence: { type: 'string', description: 'high | medium | low' },
        },
        required: ['file', 'severity', 'title', 'detail', 'fix', 'confidence'],
      },
    },
  },
  required: ['summary', 'findings'],
}

const REVIEW_COMMON = PREAMBLE + `
Then read ${REPO}/docs/CORE_ARCHITECTURE.md, ${REPO}/docs/DATA_FORMATS.md, ${REPO}/docs/CORE_STATUS.md and ALL
code in ${CORE}/ and ${REPO}/native/ (not ue_stubs), plus the sample data.

You are an ADVERSARIAL REVIEWER. Do not edit repository files (scratch experiments in /tmp/sunturn-review-*/ are
encouraged: write small programs, run the tools, try to break things). Report only real problems with evidence.
Mark confidence honestly. No style nits.
`

const LENSES = [
  {
    key: 'portability',
    prompt: REVIEW_COMMON + `
## Your lens: WILL THIS COMPILE UNCHANGED WITH MSVC INSIDE UNREAL ENGINE 5 (C++20, /permissive-, exceptions and
RTTI off, Unreal's warnings-as-errors: shadowing, undefined macros in #if, and strict conversions), and behave
identically on a Turkish-locale Windows machine?
Hunt for: missing direct std includes (go file by file, symbol by symbol - libstdc++ hides these); identifiers
that collide with Windows.h or Unreal macros (near, far, min, max, small, interface, check, verify, ensure, PI,
TEXT, IN, OUT, ERROR, DELETE, RELATIVE, ABSOLUTE, TRANSPARENT, OPAQUE, IGNORE, STRICT, CALLBACK, CONST, VOID,
GetObject, GetMessage, SendMessage, CreateFile, DeleteFile, CopyFile, MoveFile, LoadString, DrawText, PlaySound,
GetCurrentTime, GetClassName, AddJob, Yield, UpdateResource, GetProp, SetProp ... including as member or enum
names, since macros ignore scope); non-standard or GCC/Clang-only constructs; two-phase lookup and missing
typename/template keywords; implicit narrowing (double->float, int->float, size_t->int, int64->int32) that MSVC
flags at /W4; signed/unsigned comparison; unreferenced parameters and locals; unreachable code; constexpr
differences; uninitialised members; static-initialisation-order hazards; size or alignment assumptions; char
signedness; use of long; printf-family or stream or locale use; anything depending on undefined or
implementation-defined behaviour (shifts, signed overflow, float-to-int of out-of-range values, strict aliasing,
order of evaluation of arguments affecting determinism); C++17 versus C++20 differences. Also check that the lint
script really enforces what it claims by feeding it violating snippets. The MSVC command line of the real build
is in native/INTEGRATION_NOTES.md (SHELL-VERIFY entry); the PC helper's build logs are in
${REPO}/docs/handoff/pc_runs/ - read what MSVC already accepted and what it complained about.`,
  },
  {
    key: 'logic',
    prompt: REVIEW_COMMON + `
## Your lens: IS THE GAME LOGIC CORRECT AND UNBREAKABLE - ABOVE ALL THE NEW MECHANIC?
Part 1 - the rules by number. For every rule R1..R11 of MECHANIC.md, write your own tiny chapter or script in
/tmp and check that the core does exactly what the rule says: reach and the exit margin, the two reaches of
Lokum and their animation, rooms, occluders with the z band, Lale's shade only for opted-in objects, nearest
wins with the switch margin and ties, the quiet rule, opt-in only, pure function of the local hour, only light
is added, the actor dwell at the schedule anchor, output smoothing without sweeping through hours, counters
that run only on the sky going forward, latches, gates tested on entry, the bands, rekindling, fixed flames,
"what Lale holds gives", catch_if with kindle_hour, the hint preview that no rule can see. A rule the code does
not implement as written is a finding; a rule that is ambiguous as written is a finding too.
Part 2 - kindness. Try to SOFT-LOCK it. Use st_sim with hostile solution scripts and the soak mode with
--recover over many seeds and long durations under sanitizers. Think about: flames left burning everywhere,
Lokum sent somewhere and blown out, a taper put back while a creature depends on it, kindling during cutscenes,
rides, fades and portals, turning the astrolabe during a kindling beat, items held when a ride starts, saves
taken at every possible moment and reloaded (flame hours must survive), hot reload, huge dt, zero dt, negative
dt, 10 fps and 500 fps, time crossing midnight, malformed data (every parser must reject cleanly), numeric
robustness of the beam and shadow evaluators, determinism across compilers (run the same script on the g++ and
clang builds and diff the dumps bit for bit).
Part 3 - judge behaviour against the design: does Lokum really behave as described? Is the hint ladder kind?
Is anything frustrating or unreadable in the timeline?`,
  },
  {
    key: 'authoring',
    prompt: REVIEW_COMMON + `
## Your lens: CAN A CONTENT AUTHOR AND A PLATFORM INTEGRATOR SUCCEED USING ONLY THE DOCUMENTS?
Part 1 - author: using ONLY docs/DATA_FORMATS.md (do not peek at the parser while writing), author two small
chapters in /tmp/sunturn-review-authoring/ from ${REPO}/docs/design/CHAPTERS_V2.md: the prologue's rule puzzle
P2 "The Cat's Supper" (Grandpa's fixed lantern, the taper tin, the cat with a clock of her own, the key under
the pot, the wrong tries and the second answer) and Kapadokya's I3 "The Calm" (the windsock and the pilot who
need two hours at once, with its three right answers). Validate them, write solution scripts and an _alt
script, run them in st_sim. Every place where the document was wrong, ambiguous, silent, or the tools' error
messages were unhelpful is a finding. Every feature you needed that does not exist is a finding (the design's
puzzles must be expressible as data).
Part 2 - integrator: using ONLY docs/CORE_ARCHITECTURE.md and docs/CORE_STATUS.md, write (in /tmp) a minimal
fake platform in C++ that drives st::Game for the sandbox chapter and consumes every FrameView field as the
Unreal shell would have to (print a digest per field), including pools, motes, pool lights and glass swaps.
Every ambiguity about units, spaces, lifetimes, id stability, ordering guarantees or required call order is a
finding.
Part 3 - check the walk-throughs in the DATA_FORMATS appendix against CHAPTERS_V2.md: is anything in the
chapters IV, IX, X, XII and F NOT expressible with the format as it is? Name the feature and the puzzle.`,
  },
]

function fix_prompt(findings_json) {
  return PREAMBLE + `
Then read the three core docs (CORE_ARCHITECTURE, DATA_FORMATS, CORE_STATUS), native/INTEGRATION_NOTES.md and ALL
code in ${CORE}/ and ${REPO}/native/ (not ue_stubs).

## Your task: FIX the review findings and leave the core release-ready
Findings from three adversarial reviewers (portability to MSVC/Unreal; logic, rules and softlocks; authoring and
integration usability) are below. They may overlap; some may be wrong. For EACH: reproduce or verify, then fix
the root cause (with a regression test) or reject with a one-line reason. Missing features that the design's
puzzles need are to be implemented, documented and tested. Keep documents and code in sync.
Then: make -C ${REPO}/native -j2 test (all configurations, sanitizers), lint, validator on all data, the sandbox
and Hour Garden scripts in st_sim, 30+ simulated minutes of soak with --recover on 5 seeds. Everything must be
green. Extend native/lint_core.py so that every portability finding of a mechanical kind can never come back.
Regenerate the seven slice dumps if anything that affects them changed.
You may edit: ${CORE}/, ${REPO}/native/ (not ue_stubs, not mock_compile.sh), ${REPO}/pipeline/validate_data.py,
${REPO}/pipeline/schemas/, ${REPO}/pipeline/ui/, ${REPO}/Sunturn/Content/Sunturn/Data/ (not fonts/, not
probe*.json), the three core docs. Update docs/CORE_STATUS.md at the end.

FINDINGS (JSON):
${findings_json}

Final answer (plain text, complete): per finding fixed / rejected + one line; the final green command
summaries; anything still open.
`
}

// ================================================================= run
phase('Gate')
log('Waiting for the director to release the revised design documents')
const gate = await agent(`This is a waiting step, not an engineering task. Do exactly this and nothing else.
Run this exact Bash command with a timeout of 590000 milliseconds:
  for i in $(seq 1 57); do [ -e /tmp/sunturn-gates/a2_revised ] && echo READY && exit 0; sleep 10; done; echo WAIT
If it prints READY, answer with the single word READY and stop.
If it prints WAIT, run the same command again. Repeat up to 14 times in total.
If it still prints WAIT after the 14th run, answer with the single word TIMEOUT and stop.
Do not read files, do not do anything else.`, { label: 'gate:design-released', phase: 'Gate', model: 'haiku', effort: 'low' })
if (!gate || !String(gate).includes('READY')) { log('Gate was not released - stopping'); return { ok: false, stage: 'gate', gate } }

phase('Architect')
log('Architect: apply the hour-light delta to the binding design, headers, schemas, sample data; build the resolver')
const arch = await agent(ARCH_PROMPT, { label: 'core:architect-delta', phase: 'Architect', model: 'opus' })
if (!arch) { log('Architect failed - stopping'); return { ok: false, stage: 'architect' } }

phase('Rules')
log('M1: data, expressions, rules, puzzles, validator')
const m1 = await agent(module_prompt('M1', 'data, expressions, rules, puzzle evaluators, validator', M1_BODY), { label: 'core:M1-data-rules', phase: 'Rules', model: 'opus' })

phase('World')
log('M3 (world simulation + facade + simulator) and M4 (UI + save) in parallel')
const [m3, m4] = await parallel([
  () => agent(module_prompt('M3', 'world simulation, Game facade, headless simulator', M3_BODY), { label: 'core:M3-world-sim', phase: 'World', model: 'opus' }),
  () => agent(module_prompt('M4', 'UI model, localisation, save, UI rasteriser', M4_BODY), { label: 'core:M4-ui-save', phase: 'World', model: 'opus' }),
])

phase('Integrate')
const integ = await agent(INTEGRATE_PROMPT, { label: 'core:integrator', phase: 'Integrate', model: 'opus' })

phase('Review')
log('Three adversarial reviewers: portability, logic, authoring')
const reviews = await parallel(
  LENSES.map(l => () =>
    agent(l.prompt, { label: `review:${l.key}`, phase: 'Review', model: 'opus', schema: FINDINGS_SCHEMA })
      .then(r => (r ? { lens: l.key, ...r } : null))
  )
)
const all = []
for (const r of reviews.filter(Boolean)) for (const f of r.findings || []) all.push({ source: r.lens, ...f })
log(`${all.length} findings (${all.filter(f => f.severity === 'blocker').length} blockers)`)

phase('Fix')
const fix = await agent(fix_prompt(JSON.stringify(all, null, 1)), { label: 'core:fix-findings', phase: 'Fix', model: 'opus' })

return {
  ok: true,
  architect: arch,
  modules: { m1, m3, m4 },
  integrator: integ,
  review_summaries: reviews.filter(Boolean).map(r => ({ lens: r.lens, summary: r.summary, count: (r.findings || []).length })),
  findings: all,
  fix,
}
