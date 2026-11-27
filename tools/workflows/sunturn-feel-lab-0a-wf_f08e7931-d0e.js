export const meta = {
  name: 'sunturn-feel-lab-0A',
  description: 'The feel lab, phases 0 and A: rumble candidates and a rumble test page for the owner\'s pad; the player\'s body (run, jump, landings, roll, mantle) as a core module with a native test for every number; the white strip beside the maquette; four adversarial reviews; a fix round',
  phases: [
    { title: 'Build', detail: 'the core body ∥ rumble and input in the shell; then the strip that joins them', model: 'opus' },
    { title: 'Review', detail: 'numbers against the design; portability; shell conservatism; completeness', model: 'opus' },
    { title: 'Fix', detail: 'apply confirmed findings, leave every gate green', model: 'opus' },
  ],
}

const REPO = '/home/user/myfirst2dgame'
const BRIEF = `${REPO}/docs/handoff/briefs/feel_lab.md`

const COMMON = `
You work on SUNTURN (Gündöndü), an atmospheric 2.5D game for adults (Unreal Engine 5 shell, portable C++ core) in
${REPO}. The owner's instruction that this job serves (translated from Turkish): "Jumping, bouncing, hitting and
so on - these can have combos, rumble and the like. Focus on it being FUN." The binding design of that layer is
${REPO}/docs/design/ACTION.md (revision 2, signed tonight; ${REPO}/docs/design/DIRECTOR_NOTES.md section 10). The
complete brief of the build is ${BRIEF} : read it in full first. Tonight's step is exactly its
**Phase 0 (rumble) and Phase A (the body)** - nothing of phases B to E is built.

Facts about tonight that the brief does not know:
- Unreal cannot run on this machine. Shell code is checked by "bash native/mock_compile.sh" (and "--selftest")
  against generated stubs driven by docs/ue_api_facts.json, then built by a helper on the owner's PC. Round 6 of
  that PC work found a real declaration: APlayerController::PlayDynamicForceFeedback at PlayerController.h:1315
  (Engine module, no asset needed); its parameter list was NOT recorded - treat every force-feedback signature as
  unverified until the PC round reads the header.
- The light maquette gained a REPLAY tonight (${REPO}/docs/handoff/reports/demo1__replay.md): a record of inputs,
  marks, events and digests written by native/demo's tool and played back bit for bit natively and (unverified yet)
  in the engine with -SunturnDemoReplay. The lab's "records" build on it: read Shell/Demo/st_demo_replay.* and
  native/demo/README.md before designing anything that records or replays.
- Another engineer (core M3: world simulation, Game facade) is working in Sunturn/Source/Sunturn/Core/ and
  native/tests/ RIGHT NOW on other files, and builds the same native/build directory. Never edit an existing core
  file. If a build fails with a truncated object, a missing file or an error in a file that is not yours, another
  build was running or their work is half done: wait a minute and run again; if it persists, build in a private
  directory (the Makefiles honour "BUILD=/tmp/sunturn-feel/<name>" on the command line) and say so in your report.
  The test target takes its parallelism from JOBS: "nice -n 5 make -C ${REPO}/native JOBS=2 test". Other agents are
  rendering in Blender: this machine has 4 cores, so never two builds at once from you, and leave no process running.
- Portable code (everything under Core/ and Shell/Demo/) follows TECH_SPEC 4.1 strictly AND must compile with MSVC
  14.44 on the owner's PC where nobody can debug it: include every std header you use directly, explicit casts for
  every narrowing, no signed/unsigned comparisons, no shadowing, no unused parameters, no designated initialisers,
  no GNU extensions, no file-scope objects with dynamic initialisation, no anonymous-namespace helper whose name
  could clash in a unity build (use a named detail namespace, as st_demo_replay.cpp does).
- No git command that changes state. Write only where your task says. Report honestly: never say a thing passes
  unless you ran it and read the output; never describe a picture you did not open with the Read tool.
`

const E_BODY = COMMON + `
## Your task: engineer 1 - the BODY in the core (Phase A, core side)
You own and write ONLY these new files: ${REPO}/Sunturn/Source/Sunturn/Core/st_feel.h, st_feel.cpp (loads the
tunables into one plain struct; hot-reloadable; defaults compiled in equal to the file),
${REPO}/Sunturn/Source/Sunturn/Core/st_body.h, st_body.cpp, ${REPO}/native/tests/test_body.cpp (and test_feel.cpp if
you want one), and ${REPO}/Sunturn/Content/Sunturn/Data/feel.json (the single source of every tunable of ACTION
sections 2.3 and A1, with the three blind presets of the Phase A gate as named variants). Scratch: /tmp/sunturn-feel/body/.

Build exactly Phase A's "Build" list of the brief from ACTION section 2.3 and rule A1, citing rule numbers in comments
and test names: a kinematic body in the play plane with fixed 1/120 s steps and integer step timers; authored 2D
collision as plain data handed in by the caller (ground segments, one-way ledges, walls, voids, safe ground - shape
them so that a chapter's collision and the lab strip are the same kind of data; CORE_DELTA section 10 names the
shapes); run and walk; the jump with the release cut and the apex hang; air control; coyote and buffers; corner
correction; ceiling grace; the mantle; the landing classes and the roll; the void cut with safe-foothold recording;
held-down velocity; momentum storage; the absolute-apex table. Input is a small plain struct (move, down, jump
pressed / held, strike pressed / held - carried, unused yet); output is a plain state plus a per-step event list
(took off, landed with class and speed, rolled, mantled, void cut, footstep) that later modules (strike, breath,
feedback) and an animation layer can read. No allocation per step. Deterministic: the same input stream gives
byte-equal traces; provide a compact trace writer for that.

Design the header as an API that others will hold for a long time: a second engineer integrates it into the lab
strip in the next stage (he reads only your header and your report), and core M3 will plug it behind the player's
body interface. So: plain structs, value semantics, no hidden globals, no dependency on st_game / st_world /
st_rail / st_player; it may use st_math, st_json, st_str, st_log if they exist as you need them (read them).

Native tests: every number of the brief's Phase A "Native tests" paragraph, each as a named test that fails if the
number drifts beyond the stated tolerance, plus edge cases the brief does not list (a jump buffered during a roll;
coyote off a moving support; a ceiling directly above; landing exactly on a one-way ledge's lip; zero-length
segments and NaN in collision data must not crash - report and ignore). Run the whole core gate and leave it green:
"nice -n 5 make -C ${REPO}/native JOBS=2 test" (lint included: lint self-test, lint, headers compile on their own,
six configurations). If the lint or the header check rejects something in your files, fix your files.

Final answer (plain text, complete; it is saved and handed to the next engineer verbatim): the public API of
st_feel.h and st_body.h (signatures and the meaning of every field a caller must set or read); how collision data is
given; the event list; how to step it and how to reload the tunables; every rule implemented with its test name; the
exact gate lines you ran and their output summary; what is unverified (MSVC) and what you are least sure of.`

const E_RUMBLE = COMMON + `
## Your task: engineer 2 - RUMBLE and INPUT in the shell (Phase 0, plus the input plumbing Phase A needs)
You own and write ONLY: the shell's input and force-feedback plumbing in
${REPO}/Sunturn/Source/Sunturn/Shell/SunturnPlayerController.h/.cpp (and the smallest additive edits to
SunturnDirector*.h/.cpp or SunturnProbe.h needed to pass data through - another engineer edits SunturnProbeDemo.cpp
and the lab's files in the NEXT stage, so leave those alone); a new portable module
${REPO}/Sunturn/Source/Sunturn/Shell/Demo/st_rumble_page.h/.cpp (namespace stdemo: the rumble test page of the
brief's Phase 0 point 2 as pure logic - given time and key presses it outputs two motor levels per frame, the
page's text lines in Turkish first and English second, and the name of the pattern playing; every pattern of ACTION
section 6.1 with its name) with native tests in ${REPO}/native/demo/test_rumble_page.cpp wired into
${REPO}/native/demo/Makefile additively; the engine facts and stubs for the new API
(${REPO}/docs/ue_api_facts.json, ${REPO}/docs/UE_API_FACTS.md, ${REPO}/native/ue_stubs/** - read
${REPO}/native/ue_stubs/README.md and ${REPO}/docs/handoff/reports/gate7__catch-up-round7.md first: honesty of
confidence levels is the whole point of that table); and the PC brief
${REPO}/docs/handoff/briefs/feel_lab_pc_round0.md. Scratch: /tmp/sunturn-feel/rumble/.

Build:
1. Force feedback behind a C++20 "requires" check (TECH_SPEC 9.6) with the two candidates of the brief's Phase 0
   point 1 and a silent fallback, exposed to the rest of the shell as ONE small function "set the two motor levels
   for this frame (low 0..1, high 0..1)" plus "stop" (called on pause, focus loss and quit). Both candidates are
   UNVERIFIED: add them to the facts as candidates at the honest confidence, make the stub generator able to
   compile BOTH branches (a selftest case each: with only candidate (a) declared, with only (b), with neither - the
   fallback must compile and do nothing), and never claim a signature the PC has not read.
2. Input: the controller polls, additively, everything ACTION section 2.2's table needs for phases 0 and A and
   carries it in its pending-input struct without changing what the garden reads today: jump (pad A, Space), strike
   pressed and held (pad X, J, left mouse), down (stick within 35 degrees of straight down: y <= -0.5 and
   |x| <= 0.7*|y|; S), cap pressed and held (pad LB when the astrolabe is not raised; K, right mouse, F), hands
   (pad B, E), the number keys 1-3 (preset switch), F1 (overlay), F5 (reload), and a key for the rumble page. Where
   a key name is new to the facts table, add it honestly. The replay-keys hook of tonight's replay work must keep
   working (read how PollInput substitutes recorded levels).
3. The rumble page logic (portable, tested): each motor alone at 0.1 ... 0.9; pulses of 33 / 45 / 67 / 90 ms on each
   motor; the patterns of ACTION 6.1 one by one with their names; nothing below the floor is ever sent; the page is
   usable with pad or keyboard; deterministic at 1/120 s steps.
4. feel_lab_pc_round0.md for the helper on the owner's PC: build; how to open the rumble page (the next engineer
   wires it to the lab's start - coordinate through the file name and the function names you define, state them at
   the top of your report); READ THE REAL 5.8.4 HEADERS for both candidates and record exact signatures, file and
   line into the facts and stubs (status VERIFIED), say which branch compiled; with a pad connected run the page and
   report what the log says per pattern; the owner's two Phase 0 questions in Turkish, word for word as in the brief;
   what to do if no pad is connected (report, do not fake).
Gates you leave green: "bash ${REPO}/native/mock_compile.sh" (all passed; quote the lint counts and say which
warnings are new), "bash ${REPO}/native/mock_compile.sh --selftest" (N / N, with your new cases),
"nice -n 10 make -C ${REPO}/native/demo test JOBS=2", "/opt/sunturn/venv/bin/python ${REPO}/pipeline/tests/test_setup.py".

Final answer (plain text, complete; it is saved and handed to the next engineer verbatim): the function and field
names the next engineer must call or read (motor levels, stop, the new pending-input fields, the rumble page API);
the facts added with their confidence; the stub and selftest changes; the exact gate lines and their output; the PC
brief's path; what is unverified and what you are least sure will compile or behave in the real engine.`

const stripPrompt = (bodyReport, rumbleReport) => COMMON + `
## Your task: engineer 3 - the LAB STRIP that puts the body in the owner's hands (Phase A, demo side) and hosts the rumble page
Two engineers finished before you. Their reports are below: the core body (st_feel, st_body) and the shell's rumble
and input plumbing (the rumble page logic, motor levels, new pending-input fields). Read their code as well as
their reports. Do not rewrite their modules: if something in them blocks you, make the smallest fix, and list it.

You own and write: ${REPO}/Sunturn/Source/Sunturn/Shell/Demo/st_feel_lab.h/.cpp (namespace stdemo: the strip's
world for Phase A - zone 1 of the brief in full, zones 2 and 3 as white set dressing only, clearly unfinished - the
lab's update loop around st::body, the mannequin's Tier 0 blocked poses for the body verbs with ONE spring-chain coat
tail, the camera framing with the 14-16 m switch, the F1 overlay content (live tunables, the body box, the last
landing's speed and class, active timers), the preset switch on keys 1-3 (unlabelled on screen), F5 reload, the
rumble page as a mode), the shell edits that draw it and feed it (${REPO}/Sunturn/Source/Sunturn/Shell/SunturnProbeDemo.cpp,
SunturnDirectorDemo.cpp, SunturnProbe.h, SunturnHUD.* - the smallest possible, reusing what the garden already
draws), ${REPO}/native/demo/** (add the lab and the core body files to the demo's own build; a "feel_tool" with
"play" and "replay"; ${REPO}/native/demo/feel_playthrough_A.txt - a scripted play-through of zone 1 that exercises
every Phase A verb and prints the measures of the brief's "Records and measures" that exist in phase A; tests),
${REPO}/Sunturn/Content/Sunturn/Data/probe_feel.json, ${REPO}/Sunturn/Hisset.bat (ASCII, CRLF, the same engine
discovery as Oyna.bat, the two Turkish lines of the brief), ${REPO}/previews/feel_lab/ (side-view diagrams drawn
from the real data and the real traces: the strip with its collision, the jump arcs of the three presets, the
landing classes, the play-through's route - LOOK at each with the Read tool and fix what is wrong),
one section each in ${REPO}/docs/KURULUM.md (Turkish first: how the owner starts the lab, the keys, that it is a
test rig and not the game's picture) and ${REPO}/docs/SHELL_PROBE_STATUS.md, and the PC brief
${REPO}/docs/handoff/briefs/feel_lab_pc_roundA.md (as the brief's "The PC round after each phase" says, including
unattended captures of the strip at the real camera, a replay of feel_playthrough_A in the engine with the digest
check, the replay files to bring back from the owner's session, live tuning with F5, and the Phase A questions in
Turkish word for word). Scratch: /tmp/sunturn-feel/strip/.

Requirements beyond the brief:
- The lab's session RECORDS reuse tonight's replay format and code (st_demo_replay.*) or extend it additively; a
  record made by the owner's session on the PC must replay natively byte for byte, and the scripted play-through
  must replay in the engine with a digest check at marks, exactly as the garden's does.
- Nothing the garden does may change: its tests, its play-through text and its replay record must stay identical
  ("make -C native/demo test" proves it).
- The mannequin's poses and the coat tail are there so that weight can be judged; its look is not judged. Take-off
  within one step of the press must be visible: no pose may delay the body.
Gates you leave green: "nice -n 10 make -C ${REPO}/native/demo test JOBS=2", "nice -n 5 make -C ${REPO}/native JOBS=2 test",
"bash ${REPO}/native/mock_compile.sh" and "--selftest", "/opt/sunturn/venv/bin/python ${REPO}/pipeline/tests/test_setup.py".

Final answer (plain text, complete; it is saved as the phase report): what you built, file by file; the strip in
ten lines; the play-through in ten lines with its measures; what you saw in each diagram; the exact gate lines and
their output; every change you made to the two earlier engineers' files; what is unverified in the real engine and
what you are least sure of; the PC brief paths.

=== REPORT OF ENGINEER 1 (the core body) ===
${bodyReport}

=== REPORT OF ENGINEER 2 (rumble and input) ===
${rumbleReport}
`

const FINDINGS = {
  type: 'object',
  properties: {
    verdict: { type: 'string' },
    gates_run: { type: 'array', items: { type: 'string' }, description: 'each command you ran and its last line' },
    findings: {
      type: 'array',
      items: {
        type: 'object',
        properties: {
          file: { type: 'string' }, where: { type: 'string' },
          severity: { type: 'string', description: 'breaks | wrong | risky | polish' },
          title: { type: 'string' }, evidence: { type: 'string', description: 'what you ran or read that shows it' },
          fix: { type: 'string' },
        },
        required: ['file', 'severity', 'title', 'evidence', 'fix'],
      },
    },
  },
  required: ['verdict', 'gates_run', 'findings'],
}

const REVIEWS = [
  { key: 'numbers', brief: `THE NUMBERS. For every number of ACTION section 2.3 and rule A1 that Phase A covers (and every tolerance in the brief's Phase A "Native tests" paragraph), find the test that asserts it and check that the assertion is at least as strict as the brief; then MEASURE independently: write your own small harness in /tmp/sunturn-feel/review-numbers/ that links the built body (or compiles Core/st_body.cpp and Core/st_feel.cpp with their dependencies), feeds it input streams you design yourself, and measures run-up, stop distance, jump apex and step, jump length, minimum jump, coyote, buffer, mantle, each landing class, the roll, the void cut, the apex table, and trace determinism over two runs. Report every number that differs from the design beyond tolerance, every rule with no test or a weaker test, every edge case that misbehaves (a jump pressed on the very step of landing; holding jump through a landing; releasing on step 5, 6, 7; walking off a ledge and jumping on coyote step 14 and 15; a ceiling 0.1 m above the head; corner correction against a wall; collision data with a zero-length segment). Also check feel.json against the compiled defaults field by field, and that the three presets differ only in what the gate says they should.` },
  { key: 'portability', brief: `PORTABILITY AND THE CORE'S RULES. Review every new or changed file under Core/, Shell/Demo/ and native/ for TECH_SPEC 4.1 and for what MSVC 14.44 (/W4 promoted to errors by the Unreal build, C++20, unity builds, Turkish locale) rejects or miscompiles and gcc / clang accept: missing direct std includes, implicit narrowing, signed / unsigned comparison, shadowing, unused parameters, designated initialisers, anonymous-namespace name clashes across files in one unity blob, static initialisation order, char signedness, locale-dependent functions (anything that parses or prints a float or changes case), std::string_view lifetime, integer overflow in step counters, uninitialised members, floating-point code whose result could differ between compilers enough to break a byte-equal replay (fused multiply-add, float versus double intermediates, std::pow / sin / cos results used in decisions). Run the lint and the header check; compile the new files yourself with -Wall -Wextra -Wconversion -Wshadow -Wsign-compare -Wold-style-cast -pedantic in C++17 and C++20 with both compilers and report every warning in the new files. Check that no existing core file was edited (git diff --stat against HEAD for Core/ - other engineers' files may show their own work in progress: say whose is whose from the file names in your brief).` },
  { key: 'shell', brief: `THE SHELL AND THE ENGINE. Unreal cannot run here, so the shell must be conservative and the facts honest. Review every shell change (SunturnPlayerController, SunturnDirector*, SunturnProbe*, SunturnHUD*) and the facts / stubs / selftest changes: is any engine API used that is not in docs/ue_api_facts.json, or used with a confidence the table does not support? Are both force-feedback candidates really behind requires-checks with a fallback that compiles when neither exists (prove it with the selftest, and by temporarily removing each candidate from a COPY of the stubs in /tmp, never in the repository)? Is rumble stopped on pause, focus loss and quit? Can the lab be started, captured unattended and quit without a pad and without a key press? Does anything the garden does change (run "make -C native/demo test" and compare the garden's play-through and replay record)? Is the replay of the lab deterministic against real time (nothing reads the wall clock; one recorded update per frame)? Is Hisset.bat ASCII with CRLF and the same engine discovery as Oyna.bat (diff them)? Are the two PC briefs complete enough that a helper who knows nothing can build, run, capture, verify and report - and do they ask the owner's questions word for word in Turkish as the feel-lab brief gives them? Run every gate and quote its last line.` },
  { key: 'completeness', brief: `COMPLETENESS AND THE OWNER'S HANDS. Compare what exists with what the feel-lab brief asks for Phase 0 and Phase A, item by item (build lists, native tests, records and measures, gates left green, PC rounds, questions for the owner, the final-answer contents), and list what is missing, weaker, or different without a stated reason. Then judge the lab as the thing the owner will hold: read feel_playthrough_A.txt and open every diagram in previews/feel_lab/ - does zone 1 let someone discover run, jump, the variable height, the mantle, the three landings and the roll, the gap and the void without a word of instruction; is each of them reachable within the first minute; is the blind preset comparison really blind (nothing on screen or in the overlay names the preset unless F1 is open); does the overlay tell the truth; does the mannequin leave the ground within one step of the press in the trace; is "this is a test rig, not the game" said where the owner will read it, in Turkish. Check the Turkish text everywhere it appears (KURULUM section, Hisset.bat, HUD lines, the rumble page) for correctness and tone, with the right letters. Report also anything in the design (ACTION section 2.3, A1) that the build shows to be contradictory or untestable as written: those go back to the designer.` },
]

phase('Build')
log('Engineer 1 (the core body) and engineer 2 (rumble and input in the shell) work side by side')
const [bodyReport, rumbleReport] = await parallel([
  () => agent(E_BODY, { label: 'build:core-body', phase: 'Build', model: 'opus' }),
  () => agent(E_RUMBLE, { label: 'build:rumble-input', phase: 'Build', model: 'opus' }),
])
if (!bodyReport || !rumbleReport) {
  log(`A builder returned nothing (body: ${!!bodyReport}, rumble: ${!!rumbleReport}) - stopping before the strip`)
  return { ok: false, bodyReport, rumbleReport }
}
log('Engineer 3 builds the strip that joins them')
const stripReport = await agent(stripPrompt(bodyReport, rumbleReport), { label: 'build:lab-strip', phase: 'Build', model: 'opus' })
if (!stripReport) { log('The strip engineer returned nothing - stopping'); return { ok: false, bodyReport, rumbleReport } }

phase('Review')
log('Four adversarial reviews: numbers, portability, shell, completeness')
const reviews = (await parallel(REVIEWS.map(r => () =>
  agent(COMMON + `
## Your task: you are an ADVERSARIAL REVIEWER of tonight's feel-lab build (phases 0 and A). You do not edit any file in the repository (scratch under /tmp/sunturn-feel/review-${r.key}/ is yours). Three engineers built: the core body (Core/st_feel.*, Core/st_body.*, native/tests/test_body.cpp, Data/feel.json), rumble and input in the shell (Shell/SunturnPlayerController.*, Shell/Demo/st_rumble_page.*, facts and stubs, feel_lab_pc_round0.md), and the lab strip (Shell/Demo/st_feel_lab.*, native/demo/**, Data/probe_feel.json, Hisset.bat, previews/feel_lab/, feel_lab_pc_roundA.md). Their reports are at the end. Assume they are optimistic. Your lens:
${r.brief}
Report only what you can show (a command you ran and its output, a line you read, a measurement), each with the smallest concrete fix. Severity: "breaks" (the build, a gate, the owner's first minute), "wrong" (differs from the binding design), "risky" (likely to fail on the PC), "polish".

=== REPORT: core body ===
${bodyReport}

=== REPORT: rumble and input ===
${rumbleReport}

=== REPORT: lab strip ===
${stripReport}`, { label: `review:${r.key}`, phase: 'Review', model: 'opus', schema: FINDINGS })
    .then(v => (v ? { lens: r.key, ...v } : null))))).filter(Boolean)

const all = []
for (const rv of reviews) for (const f of rv.findings || []) all.push({ lens: rv.lens, ...f })
const hard = all.filter(f => f.severity === 'breaks' || f.severity === 'wrong' || f.severity === 'risky')
log(`${all.length} findings from ${reviews.length} reviews (${hard.length} that break, are wrong or risky)`)

phase('Fix')
const fixReport = await agent(COMMON + `
## Your task: the FIX ENGINEER of tonight's feel-lab build (phases 0 and A)
Three engineers built the core body, the shell's rumble and input, and the lab strip; four adversarial reviewers
then examined it. Their findings are below. You may edit every file those three engineers own (listed in their
reports) and nothing else. For each finding: reproduce it first (run what the reviewer ran, or read the line); if it
is real, fix it properly (a test first where a number or a rule is concerned) ; if it is not real, say exactly why
with your evidence; if it is a contradiction in the design itself, do not paper over it: implement the reading that
ACTION.md's Appendix B supports and list it for the designer. Do not weaken a test or a check to make it pass. Then
leave EVERY gate green and quote each one's last lines: "nice -n 5 make -C ${REPO}/native JOBS=2 test",
"nice -n 10 make -C ${REPO}/native/demo test JOBS=2", "bash ${REPO}/native/mock_compile.sh" and "--selftest",
"/opt/sunturn/venv/bin/python ${REPO}/pipeline/tests/test_setup.py"; regenerate the play-through text, the replay
records and the diagrams if anything they depend on changed, and look at the diagrams again.

Final answer (plain text, complete; it is saved as the final report of the step): per finding one line (fixed how /
not real because / for the designer); the final gate lines; the state of the lab in ten lines as the owner will
meet it (how to start it, what they can do, what the two PC rounds must prove first); what remains unverified.

FINDINGS: ${JSON.stringify(all, null, 1)}

REVIEWERS' VERDICTS: ${JSON.stringify(reviews.map(r => ({ lens: r.lens, verdict: r.verdict, gates_run: r.gates_run })), null, 1)}

=== REPORT: core body ===
${bodyReport}

=== REPORT: rumble and input ===
${rumbleReport}

=== REPORT: lab strip ===
${stripReport}`, { label: 'fix:findings', phase: 'Fix', model: 'opus' })

return { ok: true, bodyReport, rumbleReport, stripReport, reviews: reviews.map(r => ({ lens: r.lens, verdict: r.verdict, count: (r.findings || []).length })), findings: all, fixReport }
