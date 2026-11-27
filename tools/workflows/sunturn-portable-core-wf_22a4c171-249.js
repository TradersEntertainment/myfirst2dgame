export const meta = {
  name: 'sunturn-portable-core',
  description: 'Portable C++ game core for Sunturn: architecture, data formats, rules engine, sky, puppets, world simulation, UI draw list, native tests and headless simulator, then adversarial review',
  phases: [
    { title: 'Architect', detail: 'module map, headers, data formats, foundations, native build', model: 'opus' },
    { title: 'Modules', detail: 'data+rules, sky+anim, world+sim, ui+save', model: 'opus' },
    { title: 'Integrate', detail: 'everything builds, sandbox chapter is played to completion headlessly', model: 'opus' },
    { title: 'Review', detail: 'portability, logic and author-usability lenses', model: 'opus' },
    { title: 'Fix', detail: 'apply confirmed findings, full test matrix green', model: 'opus' },
  ],
}

const REPO = '/home/user/myfirst2dgame'
const CORE = `${REPO}/Sunturn/Source/Sunturn/Core`

const PREAMBLE = `
You are a senior C++ engineer on SUNTURN (Gündöndü), a cozy 2.5D side-scrolling world-journey adventure. The game
ships inside an Unreal Engine 5 project, but Unreal cannot run on this machine. Therefore ALL game logic lives in a
portable C++ core (no Unreal includes) that is compiled, unit-tested and play-simulated HERE with g++ and clang,
and later compiled unchanged by MSVC inside Unreal on the owner's Windows PC (Turkish locale). The Unreal side is
a thin shell that mirrors the core's per-frame FrameView. The same FrameView is also rendered offline by Blender
for visual verification. The core IS the game.

FIRST read in full: ${REPO}/docs/TECH_SPEC.md (binding — §3 coordinates, §4 core rules, §5 data, §6 assets and
puppets, §7 lighting, §8 camera, §10 verification, §11 working agreements), ${REPO}/docs/GAME_BIBLE.md (what the
game must do: read every puzzle in §6 and ask yourself whether the engine can express it as DATA), and
${REPO}/docs/ART_DIRECTION.md (skim).

Core location: ${CORE}/  (namespace st). Native harness: ${REPO}/native/ (never touch native/ue_stubs/ or
native/mock_compile.sh — another team owns them). Never run state-changing git commands.
The hard rules of TECH_SPEC §4.1 are not style preferences: code that breaks them will fail to build on the
owner's machine where nobody can debug it. Extra traps to respect:
- libstdc++ transitively includes headers that MSVC's STL does not. Every file must directly include the std
  header for every std symbol it uses (<string>, <vector>, <cstdint>, <cstddef>, <cstring>, <cmath>, <algorithm>,
  <utility>, <memory>, <functional>, <array>, <initializer_list>, <limits>, <string_view> ...).
- MSVC treats many implicit narrowing conversions as warnings that the Unreal build promotes to errors; write
  explicit casts. No signed/unsigned comparisons. No unused parameters or variables. No shadowing at all
  (parameters vs members included). No non-standard extensions (VLAs, designated-initialiser reordering, statement
  expressions, __attribute__, zero-length arrays, binary literals are fine in C++14+ but avoid, anonymous structs).
- Hours can cross midnight (an arc such as 22:30 -> 01:30). Chapter time is a continuous value t that may exceed
  24; hour = t mod 24. Every "between hours" test must be wrap-aware.
`

// ---------------------------------------------------------------- Architect
const ARCH_PROMPT = PREAMBLE + `
## Your task: you are the CORE ARCHITECT
Four engineers will implement modules in parallel right after you, an integrator after them. Your decisions bind
them. Favour a small number of clear concepts over generality. Design so that every puzzle and set piece in the
bible is expressible as chapter DATA without new C++ (a new puzzle evaluator type is acceptable when truly
needed, a new action type is cheap, but chapter-specific C++ is not allowed).

### Design steer from the creative director
- Simulation: fixed 1/120 s sub-steps inside update(dt); deterministic; all state in plain structs owned by Game.
- Rail graph: nodes and polyline segments in scene space (x right, y up, z depth). Segments carry flags
  (who may use them: player / companion / both; stairs; ride; gate expression that locks them). At junctions the
  input direction (left / right / up / down) selects the next segment. Doors are portal pairs with a fade.
  No falling, no physics. A hop is a cosmetic ballistic arc above the rail.
- Time: chapter-local continuous t within the chapter arc; the astrolabe changes t smoothly with inertia; the
  prologue has a fixed hour; the finale unlocks a full 24 h loop.
- "Of the place" things follow the hour through DECLARATIVE HOUR TRACKS: any numeric parameter of a prop, actor,
  light, emitter or sky field can be bound to a keyframed curve over the hour; and COMPUTED VARIABLES are
  expressions over the hour and other variables (e.g. calm = between(hour, 5.9, 6.6)).
- Rules: variables are numbers (bools are 0/1) plus item ids; a small expression language (numbers, variables,
  hour, t, comparison / logic / arithmetic, a fixed set of functions such as between, holding, at, on, state,
  dist, done) parsed once at load with full validation of identifiers; triggers (when an expression becomes
  true -> run an action list; optional re-arm); interactables (position on the rail or attached to a prop,
  radius, prompt icon, availability expression, needed item kept or consumed, who can use it: player or
  companion, press or hold, action list, once or repeatable).
  Action lists are sequences with waits and parallel blocks (they are the cutscene system too): set / add
  variable; give / take item; tween a prop to a named pose (position, rotation, scale, emissive, visibility) with
  easing; actor commands (go to, play clip, face, show picture bubble, appear / disappear); companion commands;
  one-shot sound, music / ambience state; camera shot; lock / unlock input; fade; teleport; start / end ride;
  title card / caption; particles burst; checkpoint; set hint target; grant lens; complete chapter.
- Puzzle evaluators exposing their state as variables: shadow (gnomon tip + receiving plane -> shadow tip
  position, on-target flag), beam (2D ray in the play cross-section from a source whose direction may be bound to
  the sun, discrete-angle mirrors, blockers, targets, up to 8 bounces; also emits beam segments for rendering),
  sequence (ordered tokens with reset), gears (pegs, gears as items, drive-to-output connectivity and ratio),
  plus zone occupancy functions for weight plates. Anything else should be doable with variables and tracks
  (water levels, embers, tides, wind).
- Items: Lale carries at most one; items can never be lost (dropping returns them to a reachable place);
  the validator must be able to prove required items are always obtainable.
- Companion (Lokum): follows on the rail with lag and his own slow gait; if left far behind he ends up riding
  in Lale's pack and hops off when she stops; can be sent (from a marked spot) along companion-only segments to
  operate companion-only interactables; can be asked to stay (weight on a plate, plug a hole); carries a flame
  that Lale can take with a taper item; his head look-at target is the hint system (looks at the current hint
  target; after 45 s without progress he walks toward it).
- Actors (NPCs, animals): puppets with a small behaviour set driven by data: idle clip playlists, schedules by
  hour (where they are and what clip they play), scripted commands from actions, simple reactions (cat turns its
  head toward Lale, pigeons scatter when she comes near and resettle).
- Sky: per-chapter arc, sun/moon path parameters chosen for side view, mood keyframes over the hour for every
  sky field (TECH_SPEC §7), named global mood presets that chapters reference and override, monotone-cubic
  interpolation, wind (base + gust noise + hour track), stars / aurora / cloud parameters.
- Camera director: follow with critically damped smoothing and look-ahead, zone overrides, authored shots,
  letterbox amount, focus distance and aperture output.
- Audio director: decides WHAT should sound (music state with gaps of silence between plays, ambience layer gains
  from hour and zones with smoothing, positional loop emitters, one-shots with position / gain / pitch) and
  emits high-level commands; the platform just obeys.
- UI: the core emits a draw list in a virtual 1920x1080 canvas (TECH_SPEC §4.2). Widgets needed: title card,
  interaction prompt with key glyph, picture bubbles, astrolabe arc, captions, journal (map, sketches,
  postcards, lenses), pause menu (continue, language, quality, sound volume, quit), fade / letterbox, debug
  lines. Text measuring is done through a metrics callback supplied by the platform with a deterministic
  built-in approximation as fallback (so layout is testable natively).
- Save: one JSON text blob (settings, completed chapters and lenses, current chapter checkpoint). The core
  produces and consumes the text; the platform stores it.
- Puppets: TECH_SPEC §6.2. The rig format must allow part swaps (Lale's hat variants), attachment sockets (hand
  item, back, head top, shell lantern), spring chains, and per-clip events. The player's locomotion state machine
  is code; clip names it expects are part of the contract you must list (idle, walk, hurry, turn, hop, carry
  variants, interact reach, astrolabe raise / turn, sit / ride, stairs up / down, cold variants ...).

### Deliver
1. ${REPO}/docs/CORE_ARCHITECTURE.md — module map with one paragraph each, the frame lifecycle, memory and
   ownership rules, the complete FrameView contract (every field, units, coordinate space, who consumes it),
   the platform integration guide (what the Unreal shell and the Blender previz must implement), and a FILE
   OWNERSHIP TABLE assigning every file to one of: ARCH (you), M1 (data + expressions + rules + puzzles),
   M2 (sky + puppet animation), M3 (rail, player, companion, actors, props, items, camera, audio director,
   particles, Game facade, st_sim), M4 (UI, localisation, save, UI rasteriser).
2. ${REPO}/docs/DATA_FORMATS.md — the exact file formats with small complete examples: assets.json, audio.json,
   loc files, chapter file (everything), rig, clips, save, the st_sim solution-script format, the FrameView
   JSON dump format and the UI draw-list dump format. Include a two-page RULES REFERENCE (expression grammar,
   every function, every action, every evaluator, with examples). This document must be sufficient for a
   content author who has never seen the C++.
3. All public headers in ${CORE}/ with complete declarations and doc comments, plus working implementations of
   the foundations you own: base (math: Vec2 / Vec3 / Quat / Xform / Color, scene-to-Unreal and scene-to-Blender
   conversions of TECH_SPEC §3 with tests against the matrix form; ASCII string helpers; locale-independent
   number parse and format; PCG rng; log sink; small containers if needed), JSON (DOM parser and writer, strict,
   good error messages with line and column, UTF-8 aware, no recursion depth problems), curves (easing set,
   keyframe tracks, monotone cubic, colour gradients, polyline with arc-length parametrisation, critically
   damped spring helpers). For modules you do not own, provide headers and minimal stub .cpp files that compile,
   link and return safe defaults, each marked with the owner tag, so the whole tree builds from minute one.
4. ${REPO}/native/Makefile — targets: all, test, sim, lint, clean. The test target builds and runs the unit
   tests in every combination of {g++, clang++} x {-std=c++17, -std=c++20} with the flags of TECH_SPEC §4.1,
   plus an ASan+UBSan build. If libc++ can be installed (apt-get install -y libc++-18-dev libc++abi-18-dev — try
   it), add a clang++ -stdlib=libc++ configuration: a second standard library catches missing includes.
   Out-of-tree objects in native/build/<config>/. Fast incremental builds. A tiny dependency-free test framework
   in native/tests/ (st_test.h) and tests for everything you implement.
5. ${REPO}/native/lint_core.py (run by make lint and make test): enforces TECH_SPEC §4.1 mechanically —
   banned identifiers and headers, no ALL_CAPS identifiers, no macros, no try / throw / typeid / dynamic_cast,
   no locale functions, #if on undefined macros, an include-what-you-use-lite check for std symbols (table of
   std symbol -> required header), no tabs / trailing spaces policy if you like. Must have zero false negatives
   on the banned list; keep false positives low with a clear inline suppression syntax that requires a reason.
6. Sample data under ${REPO}/Sunturn/Content/Sunturn/Data/: chapters/sandbox.json — a small (about 60 m) but
   complete chapter exercising every feature at least once (rail with a branch, stairs, a door portal, a ride;
   an item and a consumable; a companion-only segment and spot; a weight plate; hour tracks; a computed
   variable; a shadow puzzle; a beam puzzle with two mirrors; a sequence; gears; an actor with an hour
   schedule; lights; camera zones and a shot; audio; particles; title card; postcard; completion) using
   placeholder asset ids prefixed cal_ or tmp_ (the calibration set cal_board, cal_axes, cal_cube will exist;
   anything else is a placeholder the platforms draw as boxes); chapters/calibration.json placing cal_board at
   (0, 0, 3), cal_axes at (-2.5, 0, 0) and cal_cube at x = 2.5 with depths -3, 0, 4, 12, 40; minimal assets.json,
   audio.json, loc/tr.json, loc/en.json, a placeholder rig and clips for a stick puppet so M2 has something to
   chew on; and solution scripts for both chapters in the format you define.
7. ${REPO}/native/INTEGRATION_NOTES.md — an append-only log where every engineer records cross-module changes
   and open questions for the integrator. Start it with your own notes and the conventions.

### Process
- Design first: write the two documents and the headers, then implement foundations, then re-read the bible's
  six v1 chapters and WALK each puzzle through your data format on paper. Put those walk-throughs (short) in an
  appendix of DATA_FORMATS.md — they are the proof that the design is sufficient. Fix the design where it is not.
- Everything you leave must build and pass: make -C ${REPO}/native test (all configurations) and lint.
- You write: ${CORE}/, ${REPO}/native/ (except ue_stubs and mock_compile.sh), ${REPO}/docs/CORE_ARCHITECTURE.md,
  ${REPO}/docs/DATA_FORMATS.md, ${REPO}/Sunturn/Content/Sunturn/Data/ (not fonts/), ${REPO}/pipeline/schemas/.

Final answer: the module / ownership table, the list of clip names and data contracts other teams depend on,
the exact commands that pass, and the design risks you want the director to know about.
`

// ---------------------------------------------------------------- Module prompts
function module_prompt(tag, title, body) {
  return PREAMBLE + `
Then read ${REPO}/docs/CORE_ARCHITECTURE.md and ${REPO}/docs/DATA_FORMATS.md in full (the architect's binding
design), ${REPO}/native/INTEGRATION_NOTES.md, the Makefile, the lint script, and every header in ${CORE}/.

## Your task: you are engineer ${tag} — ${title}
You own exactly the files the ownership table assigns to ${tag}. Other engineers are working in parallel on the
other modules against the same headers. Rules of engagement:
- Implement your modules completely and to production quality, with unit tests in ${REPO}/native/tests/ covering
  normal paths, edge cases and malformed data (the core must never crash on bad data: it reports and degrades).
- You may refine headers YOU own. If you need a change in a header you do not own, make the smallest additive
  change, and record it in native/INTEGRATION_NOTES.md (append: who, what, why). Never break another module's
  build: run make -C ${REPO}/native test before you finish, and if someone else's half-finished work breaks the
  build, do not fix their files — record it in the notes and make sure YOUR tests can be run in isolation.
- If the design in DATA_FORMATS.md turns out to be wrong or incomplete for your module, fix the document
  (it must always describe what the code does) and note it.
- Performance and determinism per TECH_SPEC §4.1. No per-frame heap churn in steady state where practical.
- Keep lint clean (make -C ${REPO}/native lint).

${body}

Final answer: what you implemented (files), test counts and the exact passing command output summary, header
changes outside your ownership, known gaps, and anything the integrator must do.
`
}

const M1_BODY = `
### M1 — data loading, expressions, rules, puzzle evaluators, validator
- Catalogue and chapter parsing into runtime structures with exhaustive validation and precise error messages
  (file, JSON path, what was expected). Unknown keys are errors (typos must not pass silently).
- The expression language: tokenizer, parser to a compact bytecode or AST, evaluator, identifier validation at
  load, wrap-aware hour functions, constant folding if cheap. Fuzz-test the parser with random input.
- Rules: computed variables with dependency ordering and cycle detection, hour tracks, triggers with edge
  detection and re-arm, interactable availability, action-list execution as resumable sequences (waits, parallel
  blocks, cancellation, deterministic ordering), the complete action set from the Rules Reference dispatching
  to interfaces owned by M3 / M4 (define narrow callback interfaces in a header you own so that your code and
  tests do not depend on their implementations — provide a recording fake for tests).
- Puzzle evaluators: shadow, beam (robust 2D ray / segment / circle intersection, mirrors with discrete angles,
  blockers, bounce limit, numerically stable, emits segments), sequence, gears. Each with thorough tests,
  including degenerate geometry.
- ${REPO}/pipeline/validate_data.py + ${REPO}/pipeline/schemas/*.schema.json: a Python validator CLI
  (/opt/sunturn/venv/bin/python, jsonschema available) for all data files: schema validation plus semantic checks
  (ids resolve, rail graph connected, every interactable reachable, required items obtainable, expressions
  parse — implement the SAME grammar in Python or call a small native tool built by the Makefile; one source of
  truth is better: prefer a native st_validate tool that Python wraps), arcs sane, no orphan variables, every loc
  key present in both languages, every asset / audio id present in the catalogues (placeholders prefixed tmp_
  allowed with a warning). Exit code non-zero on errors. Run it on the sample data.
`

const M2_BODY = `
### M2 — sky / time model and puppet animation
- Sky: sun and moon direction from the hour and the chapter's path parameters (tilted arc that reads in side
  view; document the geometry with a diagram in comments), mood keyframes with monotone-cubic interpolation of
  every field in FrameView.sky, named global presets (dawn, morning, noon, golden, dusk, blue_hour, night,
  aurora_night, overcast_snow ...) with tasteful default values that follow TECH_SPEC §7 and ART_DIRECTION
  (coloured shadows, warm-in-cool), wrap-aware arcs, wind (base + deterministic gust noise + hour track),
  star / aurora / cloud parameters, the astrolabe's time control (input -> smooth t with inertia, clamped to the
  arc with a soft stop, or wrapping when the chapter allows a full day).
  Provide analytic helpers used by puzzles: shadow tip of a point on a plane, sunbeam direction in the play
  cross-section, sun elevation / azimuth. Tests include hand-computed cases and continuity checks (no pops:
  scan t in small steps and bound the per-step change of every sky field).
- Puppets: rig and clip loading and validation; pose sampling with quaternion nlerp/slerp; looping and one-shot
  clips; cross-fades; layered playback (base locomotion + upper-body overlay + additive breathing); procedural
  look-at with joint limits; lean; spring chains (stable at any frame rate: fixed sub-steps); optional time
  quantisation to 12 fps for the pose (springs stay smooth); attachment sockets; part swaps; clip events;
  output of one scene-space transform per part given the puppet root transform and facing yaw. Document the
  clip-name contract for Lale and Lokum (from CORE_ARCHITECTURE) in a header comment.
  Improve the placeholder stick-puppet rig and clips enough to test every feature. Tests: bone-length
  preservation, continuity across loop seams and cross-fades, spring stability at dt from 1/240 to 1/15,
  determinism.
- A small native tool (built by the Makefile) that dumps a puppet's part transforms over time as JSON for the
  Blender previz to render (format in DATA_FORMATS.md).
`

const M3_BODY = `
### M3 — the world simulation and the Game facade
(M1's rules and M2's sky / animation should be present by now; read their code. If something is still a stub,
code against the header and note it.)
- Rail: graph build, movement along segments with slopes, junction selection by input direction, gates, doors /
  portals with fade, stairs, rides (vehicle prop on an authored path with the passenger seated, camera shot),
  position queries used by rules (dist, at, on).
- Player: locomotion state machine (idle, walk, hurry, turn-around through facing the camera, hop, carry
  variants, interact reach, hold-to-interact, astrolabe raise and turn, sit / ride, stairs), smooth acceleration,
  facing yaw, footstep events by surface tag, never stuck. Carrying, picking up, using items on interactables.
- Companion (Lokum) exactly as in the design steer: follow, pack-ride, send, stay, flame, hint look-at / walk.
- Actors: schedules by hour, playlists, commands from actions, reactions. Props: poses, tweens, hour-track
  bindings, attachment to actors. Lights: hour tracks, flicker, attachment. Particles: emitter states plus a small
  deterministic CPU particle list for the fallback renderer (leaves, petals, snow, dust, embers, fireflies, moths).
- Camera director and audio director per the design steer.
- Chapter flow: load, arrival title card, checkpoints, completion, lens grant, postcard moment, transition to the
  next chapter, the finale's free 24 h mode. Wire M4's UI model and save if present (else leave clean hooks).
- Game facade: init, load_chapter, update with fixed sub-steps, frame() assembling the complete FrameView with
  stable ids, drain_events. Hot reload of data without losing the save.
- st_sim (native/tools): CLI that loads a chapter, runs a solution script (commands such as walk-to, press, hold,
  set-hour, send-companion, wait, expect variable / chapter-complete), prints a readable timeline, asserts
  expectations, and can dump FrameView JSON at requested times and at a fixed frame rate over a time range.
  Also a soak mode: random inputs for N simulated minutes with invariants checked every step (no NaN, positions
  on the rail, no stuck states, goal still reachable according to a simple reachability check), deterministic by
  seed.
- Make the sandbox chapter completable by its solution script, and make the calibration chapter load and dump.
- Tests for everything; a micro-benchmark proving update + frame cost meets TECH_SPEC §4.1.
`

const M4_BODY = `
### M4 — UI model, localisation, save, and the UI rasteriser
- Localisation: loc tables (tr, en), lookup with fallback, simple placeholder substitution, UTF-8 correct
  (Turkish upper / lower casing for the letters i İ ı I must be done with an explicit table when a title needs
  capitals — never with locale functions), roman numerals helper.
- UI draw list per TECH_SPEC §4.2 and the architect's contract: primitives, layout helpers (anchors, stacks,
  text wrapping using the metrics callback with a deterministic fallback), animation helpers (fades, slides,
  easing), input navigation for menus (keyboard, gamepad, mouse position in virtual canvas coordinates).
- Widgets: arrival title card (numeral · place · hour, wide letter spacing, elegant fade), interaction prompt
  with key / button glyph (drawn from primitives, switching between keyboard and gamepad glyph sets by last used
  device), picture bubbles for NPCs (icon ids), the astrolabe arc (thin brass arc, hour ticks, sun / moon dot,
  target window hint only after the player has found it), captions, the journal (map page with dotted route
  across the twelve dial entries, the chapter page with a sketch image id and a short handwritten line,
  postcard page, the twelve lenses), pause menu (continue, language, quality, sound volume, quit) with
  confirmation, fade / letterbox, first-run language choice, and the debug overlay text.
  The look must be elegant and quiet: generous margins, restrained colours (cream, ink, brass), no clutter.
- Save: JSON text for settings, progress, and chapter checkpoint; versioned; tolerant of missing / extra fields;
  never crashes on a corrupted save (falls back to defaults and reports).
- ${REPO}/pipeline/ui/raster.py: a PIL rasteriser for the draw-list dump format (rects, rounded rects, lines,
  arcs, images as labelled placeholders or real PNGs when given a directory, text with real TTF fonts from
  ${REPO}/Sunturn/Content/Sunturn/Data/fonts/{title,ui,hand}.ttf — these are being provided by another team; if
  they are not there yet, fall back to any system TTF and say so). Use it: render every widget and screen in
  both languages to ${REPO}/previews/ui/*.png, LOOK at them with the Read tool, and iterate on the layout until
  it is genuinely handsome. Check Turkish text in every widget.
- Tests: layout determinism, wrapping, navigation state machines, save round-trips and corruption fuzz, loc
  coverage.
You own also: ${REPO}/pipeline/ui/, ${REPO}/previews/ui/.
`

const INTEGRATE_PROMPT = PREAMBLE + `
Then read ${REPO}/docs/CORE_ARCHITECTURE.md, ${REPO}/docs/DATA_FORMATS.md, ${REPO}/native/INTEGRATION_NOTES.md
and ALL code in ${CORE}/ and ${REPO}/native/ (not ue_stubs).

## Your task: you are the INTEGRATOR
Four engineers have implemented the modules in parallel. Make it one coherent, working game core.
1. Build everything in every configuration (make -C ${REPO}/native test). Resolve every integration gap recorded
   in INTEGRATION_NOTES.md and every one you find: remaining stubs, mismatched interfaces, duplicated helpers,
   dead code, inconsistent units or coordinate conventions, ids that are strings in one place and ints in another.
2. Play the sandbox chapter to completion with st_sim and its solution script. Read the timeline output
   critically: is the behaviour what the bible describes? Fix what is not. Dump FrameViews at several moments and
   inspect them by hand (positions sane? puppet parts attached? lights where expected? UI draw list sensible?).
   Rasterise UI dumps with pipeline/ui/raster.py and LOOK at the PNGs.
3. Run the soak mode for at least 60 simulated minutes over several seeds, under ASan + UBSan. Fix every finding.
4. Run the validator on all data. Run lint. Make everything green.
5. Measure: update + frame cost on the sandbox chapter; steady-state allocations per frame (instrument with a
   counting allocator in a test build if easy). Report numbers.
6. Make sure the documents describe the code as it now is. Write ${REPO}/docs/CORE_STATUS.md: what works, what is
   deliberately not done, exact commands, how to add a chapter, how the Unreal shell must integrate
   (the precise call sequence and every FrameView field it has to honour), and the same for the Blender previz.
You may edit anything under ${CORE}/, ${REPO}/native/ (not ue_stubs, not mock_compile.sh), ${REPO}/pipeline/
(validate_data.py, schemas, ui), ${REPO}/Sunturn/Content/Sunturn/Data/ (not fonts/), and the three core docs.

Final answer: what you fixed, the passing command summaries, performance numbers, and remaining risks.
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
Hunt for: missing direct std includes (go file by file, symbol by symbol — libstdc++ hides these); identifiers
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
order of evaluation of arguments affecting determinism); C++17 vs C++20 differences (char8_t, comparison
rewriting, aggregate rules, volatile, two's complement). Also check the lint script really enforces what it
claims by feeding it violating snippets.`,
  },
  {
    key: 'logic',
    prompt: REVIEW_COMMON + `
## Your lens: IS THE GAME LOGIC CORRECT AND UNBREAKABLE?
Try to soft-lock, crash, desynchronise or confuse it. Use st_sim with your own hostile solution scripts and the
soak mode with many seeds and long durations under sanitizers. Think about: time crossing midnight and arcs at
their limits; turning the astrolabe during cutscenes, rides, fades, portals; interacting on the same frame as a
trigger fires; items held when a ride starts, when the chapter completes, when data is hot-reloaded; the
companion sent somewhere while the player leaves, while a gate closes, while he is in the pack; re-arming
triggers; parallel action blocks cancelled midway; saves taken at every possible moment and reloaded; huge dt,
zero dt, negative dt, 10 fps and 500 fps; degenerate rails (zero-length segments, vertical segments, loops);
malformed data (every parser must reject cleanly); numeric robustness of the beam and shadow evaluators at
grazing angles; determinism across compilers (run the same script on the g++ and clang builds and diff the
dumps bit for bit; if they differ, find out why). Also judge behaviour against the bible: does Lokum really
behave as described? Is the hint system kind? Is anything frustrating?`,
  },
  {
    key: 'authoring',
    prompt: REVIEW_COMMON + `
## Your lens: CAN A CONTENT AUTHOR AND A PLATFORM INTEGRATOR SUCCEED USING ONLY THE DOCUMENTS?
Part 1 — author: using ONLY docs/DATA_FORMATS.md (do not peek at the parser while writing), author a new small
chapter in /tmp/sunturn-review-authoring/ that implements the first puzzle of the bible's Chapter I (the rooster:
carry corn to the perch, turn time to first light, rooster crows, balloonist wakes and walks to the field) plus
the third (wind sock calm window, two anchor ropes, one pinned under a pushable cart). Validate it, write a
solution script, run it in st_sim. Every place where the document was wrong, ambiguous, silent, or the tools'
error messages were unhelpful is a finding. Every feature you needed that does not exist is a finding (the
bible's puzzles must be expressible as data).
Part 2 — integrator: using ONLY docs/CORE_ARCHITECTURE.md and docs/CORE_STATUS.md, write (in /tmp) a minimal
fake platform in C++ that drives st::Game for the sandbox chapter and consumes every FrameView field as the
Unreal shell would have to (print a digest per field). Every ambiguity about units, spaces, lifetimes, id
stability, ordering guarantees or required call order is a finding.
Part 3 — check the six v1 chapter walk-throughs in the DATA_FORMATS appendix against the bible: is anything in
the bible NOT expressible?`,
  },
]

function fix_prompt(findings_json) {
  return PREAMBLE + `
Then read the three core docs (CORE_ARCHITECTURE, DATA_FORMATS, CORE_STATUS), native/INTEGRATION_NOTES.md and ALL
code in ${CORE}/ and ${REPO}/native/ (not ue_stubs).

## Your task: FIX the review findings and leave the core release-ready
Findings from three adversarial reviewers (portability to MSVC/Unreal, logic and robustness, authoring and
integration usability) are below. They may overlap; some may be wrong. For EACH: reproduce or verify, then fix
the root cause (with a regression test) or reject with a one-line reason. Missing features that the bible's
puzzles need are to be implemented, documented and tested. Keep documents and code in sync.
Then: make -C ${REPO}/native test (all configurations, sanitizers), lint, validator on all data, sandbox solution
in st_sim, 30+ simulated minutes of soak on 5 seeds. Everything must be green. Extend native/lint_core.py so that
every portability finding of a mechanical kind can never come back.
You may edit: ${CORE}/, ${REPO}/native/ (not ue_stubs, not mock_compile.sh), ${REPO}/pipeline/ (validate_data.py,
schemas, ui), ${REPO}/Sunturn/Content/Sunturn/Data/ (not fonts/), the three core docs.
Update docs/CORE_STATUS.md at the end.

FINDINGS (JSON):
${findings_json}

Final answer: per finding fixed / rejected + one line; the final green command summaries; anything still open.
`
}

// ================================================================= run
phase('Architect')
log('Core architect: module map, data formats, headers, foundations, native build')
const arch = await agent(ARCH_PROMPT, { label: 'core:architect', phase: 'Architect', model: 'opus' })
if (!arch) { log('Architect failed — stopping'); return { ok: false, stage: 'architect' } }

phase('Modules')
log('M1 (data + rules + puzzles) and M2 (sky + puppets) in parallel')
const [m1, m2] = await parallel([
  () => agent(module_prompt('M1', 'data, expressions, rules, puzzle evaluators, validator', M1_BODY), { label: 'core:M1-data-rules', phase: 'Modules', model: 'opus' }),
  () => agent(module_prompt('M2', 'sky / time model and puppet animation', M2_BODY), { label: 'core:M2-sky-anim', phase: 'Modules', model: 'opus' }),
])
log('M3 (world simulation + facade + simulator) and M4 (UI + save) in parallel')
const [m3, m4] = await parallel([
  () => agent(module_prompt('M3', 'world simulation, Game facade, headless simulator', M3_BODY), { label: 'core:M3-world-sim', phase: 'Modules', model: 'opus' }),
  () => agent(module_prompt('M4', 'UI model, localisation, save, UI rasteriser', M4_BODY), { label: 'core:M4-ui-save', phase: 'Modules', model: 'opus' }),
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
  modules: { m1, m2, m3, m4 },
  integrator: integ,
  review_summaries: reviews.filter(Boolean).map(r => ({ lens: r.lens, summary: r.summary, count: (r.findings || []).length })),
  findings_total: all.length,
  fix,
}
