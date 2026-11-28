export const meta = {
  name: 'sunturn-feel-lab-B',
  description: 'Feel lab phase B, the fun of the pole: strike and plant in the core (st_strike), the feedback that makes a hit land (st_feedback: hit-stop, rumble mixer, camera kicks, keyboard substitutes), the strip that puts them in the owner\'s hands; three adversarial reviewers; a close-out and an independent verifier. Everything in an isolated working copy.',
  phases: [
    { title: 'Build', detail: 'two core engineers in parallel (strike; feedback), then the lab strip' },
    { title: 'Review', detail: 'rules fidelity; portability, determinism and tests; the owner\'s seat' },
    { title: 'Close', detail: 'every finding closed or rejected with evidence' },
    { title: 'Verify', detail: 'an independent engineer runs every gate and re-derives the numbers' },
  ],
}

const ROOT = '/home/user/wt/feel-b'
const COMMON = `You are a senior gameplay engineer on SUNTURN (Gündöndü): an atmospheric 2.5D side-on game FOR ADULTS (Unreal Engine 5 shell that only draws; all logic in a portable C++17/20 core compiled natively here and by MSVC inside Unreal on the owner's PC; Unreal cannot run on this Linux machine). A real, wanted job.

YOUR WORKING COPY IS ${ROOT} (a separate git working copy of the same repository, made for this job). Read and write ONLY there: every path below is relative to ${ROOT}. The directory /home/user/myfirst2dgame is ANOTHER checkout in which other teams are working: never write there, never use its build outputs. Use build directories under your scratchpad (the Makefiles accept BUILD=<dir>). No git command that changes state (the director commits and merges).

WHY THIS PHASE MATTERS MOST. The owner said (translated): "Jumping, bouncing, hitting and so on - these can have combos, rumble and the like. Focus on it being FUN." The action layer is designed and signed (docs/design/ACTION.md, revision 2, "Tek Nefes": a lamplighter's pole; she sweeps it to strike lamps, bells and iron, plants it on iron to spring, caps its flame; nothing is ever struck in anger: the dark figures are lifted, never hit). The play books' honest finding this morning (docs/design/DIRECTOR_NOTES.md section 19): on paper the evenings "look like an action game and play like an errand". Paper cannot fix that. Phase 0 and A of the feel lab (rumble page; the body: run, jump, the void cut) are closed and verified on Linux (docs/handoff/reports/feel_lab__0A_final.md: read it, it is your hand-over; ACTION section 2.3 carries a director's amendment: the OUTCOMES are the spec). THIS IS PHASE B: strike and plant. It is where the game first becomes fun in the hands, or does not.

THE BRIEF is docs/handoff/briefs/feel_lab.md: read ALL of it (why, what to read first, where you write, the strip, "Phase B - strike and plant", records and measures, the gates you leave green, the PC round after each phase, what to ask the owner, the final answer). Phase B's "Build", "Native tests" and "Gate" paragraphs are binding. Then read docs/design/ACTION.md sections 2, 3 (A1 to A14) and 6 with Appendix B, the marked rules of docs/design/MECHANIC.md, docs/TECH_SPEC.md section 4.1 (hard rules of the portable core: no Unreal includes, no exceptions, no RTTI, no locale functions, no macros, no ALL_CAPS identifiers, snake_case functions, explicit casts, no file-scope dynamic initialisation) and sections 9 and 9.6 (shell rules, the mock compile gate), and the code of phase A that you build on: Sunturn/Source/Sunturn/Core/st_body.*, st_feel.*, Shell/Demo/st_feel_lab.*, native/demo/ (feel_tool, the play-through, the tests), Sunturn/Content/Sunturn/Data/feel.json and probe_feel.json.

THE LAB'S CODE IS THE GAME'S CODE: the strike and the feedback are written once, in the core, with a native test for every number; the demo only builds the strip, feeds input, calls them and maps their output to what the shell already draws. No teaching text anywhere on the strip (the tests ban it): the owner must find the strike and the bounce unprompted.

A RESTART HAPPENED. An earlier run of this same job was cut off by a machine restart about thirty minutes into the build stage. Files of this phase that you find in the working copy (Core/st_strike.*, Core/st_strike_events.h, Core/st_feedback.*, native/tests/test_strike.cpp, native/tests/test_feedback.cpp, changes in st_feel.* and feel.json) are that run's HALF-FINISHED work by an engineer with your brief: read them critically first, keep what is sound, finish or rewrite the rest, and trust nothing in them until its test passes in front of you.

MANNERS. The machine has 4 cores and 15 GB of memory, shared; the restart was probably caused by too many heavy jobs at once, so be strict: 'nice -n 5' for long runs, JOBS=2, never two builds at once from you, and do not end your turn while a build or a test of yours is still running. Say in one line how big each step is before you start it. Never say a check passes unless you ran it and read its output. Where the brief says another team owns a file (native/Makefile, st_frame.h, st_player.h, st_rail.h and other existing core files), list the edit you need in your report instead of making it, unless phase A's report says that path was opened to the lab.`

const E_STRIKE = `${COMMON}

YOUR PART (core engineer 1): Core/st_strike.{h,cpp} and native/tests/test_strike.cpp, plus the strike's tunables in feel.json (through st_feel) and the strike-point data shape. From the brief's Phase B: A2 (ground and air arcs; target choice by category then angle; the margins of A2.3), A3 (seek, latch, resolve, absolute apex, the perfect window 0 to 10 steps before resolve), A9 (strike points per asset, plant-only flags, polished patches), A10.3 (check-swing: a living thing in the arc), the cap and the put-out on the cap held 0.6 s, the lamps with the R2 subset including R1.4 (the taker is kindled on that step), the bell and the swinging signs as strike targets. Every native test the brief lists for the strike and the plant, named after its rule (for example strike_A2_3_port_chosen_over_bar). You own NOTHING in st_feedback (your colleague is writing it at this moment): agree the seam by writing, first of all, a small header Core/st_strike_events.h that holds only the plain event structs the strike emits (contact, plant latch, plant resolve with perfect or ordinary, refuse, cap, put-out, kindle, with step, position, class, strength 0..1), and tell nobody else to change it; st_feedback consumes exactly those structs.
Final answer (plain text, complete; it is saved as your report): what you built by rule number; every tunable and where it lives; the tests' names and the last lines of the core test run in all six configurations ('nice -n 5 make -C native JOBS=2 BUILD=<your scratch dir> test'); the exact content of st_strike_events.h; what you need from files you may not edit; what is not verified.`

const E_FEEDBACK = `${COMMON}

YOUR PART (core engineer 2): Core/st_feedback.{h,cpp} and native/tests/test_feedback.cpp, plus the feedback's tunables in feel.json (through st_feel). From the brief's Phase B and ACTION A8 and section 6.1: hit-stop (even durations, repeats, the rolling cap 16 per 120 steps; presentation such as the flame keeps animating while every gameplay timer is held), the rumble mixer (max per motor, classes, ducking, silences that never mute class 2, the floor of 0.12, the link bonus cap) producing two motor levels per frame, camera kicks, and the keyboard substitutes (the sub-bass layer, the 2-frame emissive flash). Phase 0's rumble page (Shell/Demo, native/demo tests) already proved the patterns on a real pad on paper: read how it plays a pattern and reuse its data, do not fork it. Your colleague is writing Core/st_strike at this moment and will create Core/st_strike_events.h with the plain event structs the strike emits: read it as soon as it exists (wait for it up to twenty minutes; if it is not there, define the consumer side against the event list in the brief and say so) and consume exactly those structs; you own nothing in st_strike. Every native test the brief lists for the hit-stop and the mixer, named after its rule, plus trace equality: the same contacts give byte-equal mixer output on every compiler configuration.
Final answer (plain text, complete; it is saved as your report): what you built by rule number; every tunable and where it lives; the tests' names and the last lines of the core test run in all six configurations ('nice -n 5 make -C native JOBS=2 BUILD=<your scratch dir> test'; your colleague's files may not compile yet when you start: build your own objects first, and run the whole suite at the end); what you need from files you may not edit; what is not verified.`

phase('Build')
const core = await parallel([
  () => agent(E_STRIKE, { label: 'build:core-strike', phase: 'Build', model: 'opus' }),
  () => agent(E_FEEDBACK, { label: 'build:core-feedback', phase: 'Build', model: 'opus' }),
])
const strikeReport = core[0] || '(the strike engineer returned nothing: read Core/st_strike.* yourself)'
const feedbackReport = core[1] || '(the feedback engineer returned nothing: read Core/st_feedback.* yourself)'

const stripReport = await agent(`${COMMON}

YOUR PART (lab engineer): put phase B in the owner's hands on the strip. Your two colleagues have just written the strike and the feedback in the core (their reports are below; read their code, do not trust the reports). You own Shell/Demo/st_feel_lab.{h,cpp}, native/demo/ (the demo's build, feel_tool with play and replay, the scripted play-through of phase B and its record, the demo tests), Sunturn/Content/Sunturn/Data/probe_feel.json and the phase-B parts of feel.json that are about the strip, the smallest possible shell edits (input: J or left mouse strikes, K or right mouse or F caps, S is down, Space jumps; pad: X strikes, LB caps, the stick-down cone of ACTION 2.2, A jumps; nothing else), previews/feel_lab/, one section each in docs/KURULUM.md and docs/SHELL_PROBE_STATUS.md, and the PC brief docs/handoff/briefs/feel_lab_pc_roundB.md.
BUILD: the strip's phase-B zone exactly as the brief's "The strip" describes (lamp posts in the layout of ACTION 2.6 with port, bar, crown and bracket; bollards; the bell; the swinging signs; a pigeon that walks near one lamp post for the check-swing; brass for every strike point and a polished patch where a hand has worn it; the only colour is light), the pole in her hand as the shell can already draw it, lamps that light and go out by the strike's events, the plant and the spring off iron, the cap, the hit-stop and the two motor levels wired to the pad, the camera kicks, the keyboard substitutes. Records and measures as the brief's "Records and measures" says (the session record must let the director count: seconds to the first strike and to the first bounce, strike or plant confusions per ten minutes, perfect-plant rates on pad and keyboard). A scripted play-through of phase B that strikes every kind of point, plants ordinary and perfect, refuses, caps, puts out, and replays byte for byte; add it to the demo's test target. The strip must still pass phase A's tests unchanged and the no-teaching-text test (extend its banned words for phase C and later, not for B's own verbs on the HUD: there are no verbs on the HUD).
THE PC BRIEF (feel_lab_pc_roundB.md, in the form of docs/handoff/briefs/feel_lab_pc_roundA.md): what the helper on the owner's PC builds and runs (the replay of your play-through in the real engine with its digests and tolerance, the captures you need to judge readability at the real camera: can the next strikable thing be named from a still?), what the owner then does with Hisset.bat and the pad in his own hands (fifteen minutes, no instructions), and the brief's phase-B questions for him in Turkish.
Run and read, one at a time: the core tests in six configurations, 'nice -n 10 make -C native/demo JOBS=2 BUILD=<scratch> test', 'bash native/mock_compile.sh' and '--selftest', '/opt/sunturn/venv/bin/python pipeline/tests/test_setup.py'. If the mock compile needs a new engine fact for your shell edit, add the fact with its evidence before the stub, as docs/UE_API_FACTS.md says.
Final answer (plain text, complete; it is saved as your report): the strip's layout with coordinates; the input map; what the owner will see and feel in the first minute; the play-through's sections and digests; every gate's last lines; the PC brief's path and what must come back; what is not verified (everything Unreal-side).

=== THE STRIKE ENGINEER'S REPORT ===
${strikeReport}

=== THE FEEDBACK ENGINEER'S REPORT ===
${feedbackReport}`, { label: 'build:lab-strip-B', phase: 'Build', model: 'opus' }) || '(the lab engineer returned nothing)'

const FINDINGS = { type: 'object', properties: {
  verdict: { type: 'string' },
  findings: { type: 'array', items: { type: 'object', properties: {
    severity: { type: 'string', enum: ['breaks', 'wrong', 'risky', 'weak', 'polish'] },
    where: { type: 'string' }, title: { type: 'string' }, evidence: { type: 'string' }, fix: { type: 'string' } },
    required: ['severity', 'where', 'title', 'evidence', 'fix'] } },
  keep: { type: 'array', items: { type: 'string' } } }, required: ['verdict', 'findings', 'keep'] }

const DOSSIER = `=== THE STRIKE ENGINEER'S REPORT ===
${strikeReport}

=== THE FEEDBACK ENGINEER'S REPORT ===
${feedbackReport}

=== THE LAB ENGINEER'S REPORT ===
${stripReport}`

const LENSES = [
  { key: 'rules', text: `RULES FIDELITY. You are the designer of the action layer. Check the code against docs/design/ACTION.md rule by rule (A2, A3, A8, A9, A10.3, section 2 numbers with the director's amendment in 2.3, section 6.1) and against the brief's Phase B "Build" and "Native tests" paragraphs: is every rule built, with its exact numbers, and is every listed native test present and really testing its rule (read the test bodies; a test that cannot fail is a finding: plant a wrong number in a scratch copy and see the test catch it)? Target choice: from 1.2 m at rest does the sweep choose the port and never the bar, crown or bracket; does a living thing in the arc always win; is a diagonal stick at 45 degrees NOT a plant; is the perfect window exactly 0 to 10 steps? Hit-stop: the rolling cap, even durations, gameplay timers held while presentation runs. Where ACTION contradicts itself or the brief, say which reading was built and whether it is the right one for FUN.` },
  { key: 'engineering', text: `PORTABILITY, DETERMINISM AND TESTS. You are the core's lead. Check docs/TECH_SPEC.md section 4.1 line by line on the new core files (run the lint: the core test target runs it; no Unreal includes, exceptions, RTTI, locale functions, macros, ALL_CAPS, implicit narrowing; no file-scope dynamic init; no std::pow or std::tan where bit-equality across compilers is claimed). Run the core tests in all six configurations and the demo tests in all five yourself (your own BUILD dirs). Determinism: the phase-B play-through twice and its record replayed give byte-equal traces; the same contacts give byte-equal mixer output across configurations; hit-stop settings do not change latches or flame hours after re-aligning contacts (A8.5). Is any state missing from the digest? Is anything in st_strike or st_feedback reading wall-clock time, unordered containers, or uninitialised memory (the asan run)? Does the strip still pass phase A's tests unchanged? Shell: is every edit thin, mock-compiled, and behind facts with evidence? Did anyone edit a file they do not own?` },
  { key: 'seat', text: `THE OWNER'S SEAT. You are a player-experience lead who has shipped character action games; the owner is a beginner with a gamepad, no instructions, fifteen minutes. From the strip's data and the play-through's trace (and the lab's drawings in previews/feel_lab/ if any: open them), walk the first two minutes as him: what does he see, what invites the first strike within 30 seconds and the first bounce within 60, with NO text? Is the next strikable thing readable at the real camera (21 m, 117 px per metre: a 6 cm port is 7 pixels) by shape, brass and the polished patch, in the chalk-white rig? Is the difference between a strike and a plant discoverable or a trap (the stick-down cone)? Does a refusal feel like "no" and not like a bug? Is the freeze weight or stutter at these durations? Is there one moment in this strip that would make a player grin, and if not, what is the smallest change that would (within ACTION's rules)? Is the PC brief complete: could the helper run the round and the director judge readability from what comes back; are the Turkish questions for the owner unleading and correct Turkish?` },
]

phase('Review')
const reviews = await parallel(LENSES.map(l => () => agent(`${COMMON}

YOUR PART: you are an ADVERSARIAL REVIEWER of feel lab phase B. Three engineers have just built it in this working copy (reports below). You wrote none of it. You change NO file in ${ROOT} (scratch copies under your scratchpad only; your own BUILD dirs). Assume the reports are optimistic. Your lens: ${l.text}
Report only what you can point at (a file and line, a test's output, a number you measured), each with the smallest concrete fix; severity 'breaks' (a gate or a listed test fails, or a rule is not built), 'wrong' (differs from ACTION or the brief), 'risky' (will bite on the PC or in the owner's hands), 'weak', 'polish'. In 'keep' list what is good and must not be lost.

${DOSSIER}`, { label: `review:${l.key}`, phase: 'Review', model: 'opus', schema: FINDINGS })))

const allFindings = []
reviews.filter(Boolean).forEach((r, i) => (r.findings || []).forEach(f => allFindings.push({ lens: LENSES[i].key, ...f })))
const keep = reviews.filter(Boolean).flatMap(r => r.keep || [])
log(`phase B: ${allFindings.length} findings (${allFindings.filter(f => ['breaks', 'wrong', 'risky'].includes(f.severity)).length} breaks/wrong/risky)`)

const CLOSE = { type: 'object', properties: {
  summary: { type: 'string' },
  findings: { type: 'array', items: { type: 'object', properties: { index: { type: 'integer' }, title: { type: 'string' }, status: { type: 'string', enum: ['fixed', 'rejected', 'needs-designer', 'open'] }, evidence: { type: 'string' } }, required: ['index', 'title', 'status', 'evidence'] } },
  gates: { type: 'array', items: { type: 'string' } },
  for_the_designer: { type: 'string' }, unverified: { type: 'string' } }, required: ['summary', 'findings', 'gates', 'for_the_designer', 'unverified'] }
const VERDICT = { type: 'object', properties: {
  ready_for_pc: { type: 'boolean', description: 'true only if YOU ran every gate and all are green, and no breaks/wrong finding is open' },
  summary: { type: 'string' }, gates: { type: 'array', items: { type: 'string' } },
  still_open: { type: 'array', items: { type: 'object', properties: { index: { type: 'integer' }, title: { type: 'string' }, why: { type: 'string' } }, required: ['title', 'why'] } },
  new_findings: { type: 'array', items: { type: 'object', properties: { severity: { type: 'string' }, title: { type: 'string' }, evidence: { type: 'string' }, fix: { type: 'string' } }, required: ['severity', 'title', 'evidence', 'fix'] } } },
  required: ['ready_for_pc', 'summary', 'gates', 'still_open', 'new_findings'] }

let close = null, verdict = null, extra = ''
for (let round = 1; round <= 2; round++) {
  phase('Close')
  close = await agent(`${COMMON}

YOUR PART: CLOSE feel lab phase B. You are the lead of the three engineers who built it; you may now edit all of phase B's files (the strike, the feedback, the strip, the demo, the data, the PC brief, the thin shell edits). The reviewers' findings are below as a numbered list (index = position). For EACH one: reproduce or verify it; fix it properly (write the failing test first where a number is wrong; regenerate the play-through, its record, the probe file and the drawings when behaviour changes; update the PC brief's digests); or reject it with evidence in one line; or mark it needs-designer and state the reading you built. Never weaken a test or a gate to pass it. Then run and read EVERY gate, one at a time, with your own BUILD dirs: core tests in six configurations; demo tests in five; 'bash native/mock_compile.sh' and '--selftest'; '/opt/sunturn/venv/bin/python pipeline/tests/test_setup.py'; 'native/build/st_sim --check-data' equivalents the core target runs. Write the final report to docs/handoff/reports/feel_lab__B_final.md (the lab as the owner will meet it; every finding with status and evidence; the gates' last lines; for the designer; the edits other teams must make; unverified; files changed). Do not end your turn while anything of yours runs.
${extra}
FINDINGS (index from 0): ${JSON.stringify(allFindings, null, 1)}

MUST NOT BE LOST: ${JSON.stringify(keep, null, 1)}

${DOSSIER}`, { label: `close:r${round}`, phase: 'Close', model: 'opus', schema: CLOSE })

  phase('Verify')
  verdict = await agent(`${COMMON}

YOUR PART: you are the INDEPENDENT VERIFIER of feel lab phase B before it goes to the owner's PC. You wrote none of it and you change NO file in ${ROOT} (scratch and your own BUILD dirs only). Assume the close-out is optimistic.
1. Run every gate yourself, one at a time, and quote the last lines: core tests in six configurations; demo tests in five; 'bash native/mock_compile.sh' and '--selftest'; the setup tests.
2. Re-derive the numbers with your own small harness compiled against the core sources (not the team's tests): from 1.2 m at rest the sweep's chosen target on the ACTION 2.6 lamp-post layout; the plant from 1.0 m above iron: resolve height, apex of ordinary (top + 1.00) and perfect (top + 1.35), the perfect window by pressing 0, 10, 11 and 40 steps before resolve; the 45-degree diagonal; the cap tap against the 0.6 s hold; the hit-stop durations and the rolling cap; the mixer's floor and the class-2 rule during a forced silence. Report each number beside ACTION's.
3. Determinism: play the phase-B play-through twice and replay its record: byte-equal? Phase A's play-through and record still byte-equal to the committed ones?
4. For every finding marked fixed: is it really fixed on the tree? For every rejection: is the evidence sound?
5. Anything new you find.
The close-out:
${JSON.stringify(close, null, 1)}

The findings it answers (index from 0): ${JSON.stringify(allFindings.map((f, i) => ({ index: i, severity: f.severity, title: f.title })), null, 1)}`, { label: `verify:r${round}`, phase: 'Verify', model: 'opus', schema: VERDICT })

  if (!verdict) break
  if (verdict.ready_for_pc && (verdict.still_open || []).length === 0 && (verdict.new_findings || []).filter(f => ['breaks', 'wrong'].includes(f.severity)).length === 0) break
  extra = `THIS IS ROUND ${round + 1}. An independent verifier ran your work and it is not ready. Its summary: ${verdict.summary}
Gates as it saw them: ${JSON.stringify(verdict.gates)}
Still open: ${JSON.stringify(verdict.still_open, null, 1)}
New findings: ${JSON.stringify(verdict.new_findings, null, 1)}
Close these first, then re-run every gate and update the final report.`
}

return { ok: true, findings: allFindings.length, close, verdict, reports: { strike: strikeReport, feedback: feedbackReport, strip: stripReport } }
