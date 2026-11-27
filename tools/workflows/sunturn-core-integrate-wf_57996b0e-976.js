export const meta = {
  name: 'sunturn-core-integrate',
  description: 'The core becomes one coherent game core: an integrator closes every gap between the finished milestones, three adversarial reviewers (MSVC portability; logic, rules and soft-locks; authoring and platform integration) try to break it, a fix engineer leaves it release-ready',
  phases: [
    { title: 'Integrate', detail: 'close the gaps, play the chapters, soak, measure, write CORE_STATUS', model: 'opus' },
    { title: 'Review', detail: 'portability, logic, authoring', model: 'opus' },
    { title: 'Fix', detail: 'every confirmed finding with a regression test; lint extended', model: 'opus' },
  ],
}

const REPO = '/home/user/myfirst2dgame'
const B = `${REPO}/docs/handoff/briefs/core2`

const TONIGHT = `
You work on SUNTURN (Gündöndü) in ${REPO}: an atmospheric 2.5D game for adults whose whole logic lives in a portable
C++ core (Sunturn/Source/Sunturn/Core/, namespace st) that is compiled, tested and play-simulated on this Linux
machine and compiled unchanged by MSVC inside Unreal Engine 5.8 on the owner's Windows PC.

YOUR BRIEF IS A FILE - read it in full first and carry it out exactly: __BRIEF__
The brief was written earlier today. THE FACTS BELOW ARE NEWER AND WIN WHERE THEY DIFFER:

1. STATE. All milestones are finished and verified by the director tonight: the architect's hour-light resolver,
   M1 (catalogue, chapter loader, rules, bindings, puzzles, validator), M2 (sky, mood, rig, animation), M4 (UI
   model, localisation, save, text) and M3 (world simulation, Game facade, st_sim). Their reports are
   ${REPO}/docs/handoff/reports/core2__architect-hourlight.md, core2__m1-data-rules.md, core2__m2-sky-anim.md,
   core2__m4-ui-loc-save.md (its head carries the director's decisions on M4's open questions) and
   core2__m3-world-sim.md ("For the integrator", "Known gaps", "Departures worth the architect's eye" are yours
   to act on). The gate as the director ran it: 277 tests, 0 failed, in each of gcc17, gcc20, clang17, clang20,
   asan, libcxx; lint 76 files, 0 findings; st_sim --solve-all passes calibration, sandbox and sandbox_hour; the
   fourteen slice frames are byte-identical across runs. Where the brief says "git diff bb8e678", read the
   reports and ${REPO}/native/INTEGRATION_NOTES.md instead.
2. THE BUILD COMMAND. The test target takes its parallelism from JOBS, not from -j:
   "nice -n 5 make -C ${REPO}/native JOBS=2 test". The headless simulator: ${REPO}/native/build/st_sim (--help).
3. THE DESIGN MOVED TONIGHT. Read ${REPO}/docs/design/DIRECTOR_NOTES.md (sections 5 to 12), ${REPO}/docs/design/PREMISE_V3.md
   and ${REPO}/docs/design/ACTION.md (revision 2, signed: the action layer - the heroine runs, jumps, strikes and
   vaults with a lamplighter's pole; MECHANIC.md now carries 27 dated marks "[action, 2026-11-27]" and CORE_DELTA.md
   a new section 10). The action modules are NOT yours: another team is writing them right now as NEW core files
   (Core/st_feel.*, Core/st_body.* tonight; st_strike, st_breath, st_feedback, st_karalti later) with tests
   native/tests/test_feel.cpp, test_body.cpp. Never edit those files. M3 left the seam for them (the PlayerBody
   interface, the named step slots 4a to 4d, Game::request_hold, set_body_factory): keep that seam intact and
   documented. Plugging the platformer body in ("M3b") is a later milestone, not tonight's. Where an
   "[action, 2026-11-27]" mark changes a rule that the core ALREADY implements (for example R1.4 "the taker is
   kindled on that step", R3.1 "hand flames count only while she is grounded", R6.2 "no hour changes collision",
   R10's inputs), the mark is binding: check the code against the marked rule.
4. MSVC. The owner's PC built the whole project tonight at commit abdfe0f with 0 errors and 0 warnings (that
   included M1, M4 and most of M3), after one real MSVC error in a half-finished state
   (${REPO}/docs/handoff/pc_runs/2026-11-27/replay1/REPORT.md section 1: a call with the wrong number of arguments
   that gcc had not been asked to build yet). The final M3 has not been compiled by MSVC. A test rig outside the
   core replayed bit for bit between gcc on Linux and MSVC on Windows tonight (same digests at ten marks), which
   says the compilers agree on simple float code - not that the core is deterministic across them.
5. DECISIONS TO APPLY where your brief lets you edit: the 22:00 lens is "Yatsı" in Turkish (loc string); the pad's
   X is the strike and the fire acts, B is the hands, the book is N on the keyboard (ACTION 2.2) - the UI glyph
   table follows; the proposed fonts (EB Garamond, Cedarville Cursive, Caveat) are adopted, but copying them into
   Data/fonts and the shell's font table belong to the shell step - record it in CORE_STATUS.md as a pending
   shell item, do not copy.
6. NEIGHBOURS RIGHT NOW. Other agents are working in this repository: the feel-lab team (the new core files
   above, Sunturn/Source/Sunturn/Shell/**, native/demo/**), an animator (Data/rigs/lale_draft.json,
   Data/clips/lale_draft.json, native/tools/st_motion_dump.cpp and one Makefile target), artists (pipeline/**,
   previews/**) and designers (docs/design/**, docs/quality/**). They build in the same native/build directory:
   if a build fails with a truncated object, a missing file, or an error in a file that is not yours, wait a
   minute and run again; if it persists, build in a private directory (the Makefile honours
   "BUILD=/tmp/sunturn-core/<name>" on the command line) and say so. Never two builds at once from you; leave no
   process running; "nice -n 5" for long runs. No git command that changes state.
7. HONESTY. Never say a thing passes unless you ran it and read the output. Say what you did not verify.
`

const withBrief = (file) => TONIGHT.replace('__BRIEF__', file)

phase('Integrate')
const integ = await agent(withBrief(`${B}/core_integrator.md`) + `
## Tonight's additions to the integrator's task
- Start from M3's report: its "For the integrator" list, its known gaps (no sample actor rigs so actors fall back to
  the placeholder; particle emitter bindings not smoothed; the benchmark's p99 near the budget on a loaded machine;
  no .traps files; --recover restarts instead of replaying) and its two departures from CORE_ARCHITECTURE 6
  (a virtual PlayerBody held in a unique_ptr; Chapter and World held by unique_ptr in GameImpl; mode words interned
  into Game's copy of the chapter). Decide each with the architecture document in hand: fix the code, or change
  the document with the reason. The seam for the action layer must survive whatever you decide.
- docs/CORE_STATUS.md must tell the SHELL team exactly how to drive st::Game (call sequence, every FrameView field,
  the joints of skinned people in stable order, the input buttons of ACTION 2.2 that exist but are unused, the
  hold, the body factory) and list the pending shell items (fonts, pointer fields, hand_lale font index, pad B /
  X / keyboard N mapping) - a shell engineer will wire the engine to the core from that document alone, next.
- Also write, at the end of CORE_STATUS.md, "What M3b needs" (the plug of the platformer body, chapter collision
  data, the validator's stand set for it, solution scripts with route bots) as a list of work, without doing it.

Final answer as your brief says, plus: every decision on M3's departures; the exact gate lines you ran.`,
  { label: 'core:integrator', phase: 'Integrate', model: 'opus' })
if (!integ) { log('The integrator returned nothing - stopping'); return { ok: false } }

const FINDINGS = {
  type: 'object',
  properties: {
    verdict: { type: 'string' },
    what_you_ran: { type: 'array', items: { type: 'string' } },
    findings: { type: 'array', items: { type: 'object', properties: {
      file: { type: 'string' }, where: { type: 'string' },
      severity: { type: 'string', description: 'breaks | wrong | risky | polish' },
      confidence: { type: 'string', description: 'certain | likely | suspect' },
      title: { type: 'string' }, evidence: { type: 'string' }, fix: { type: 'string' } },
      required: ['file', 'severity', 'confidence', 'title', 'evidence', 'fix'] } },
  },
  required: ['verdict', 'what_you_ran', 'findings'],
}

const REVIEWS = [
  { key: 'portability', file: `${B}/review_portability.md`, extra: `Tonight's addition: the files of the feel-lab team (Core/st_feel.*, st_body.*) are in the same module and will be compiled by MSVC in the same unity blobs: review them too for what MSVC rejects, and report findings on them separately (their own fix round is running; your findings go to them through the director). Also read the one real MSVC error of tonight (replay1/REPORT.md section 1) and ask what class of mistake let it through the Linux gate (a file that existed in one tree and not in git; a signature changed in a header whose callers were not rebuilt) - propose the cheapest check that would have caught it.` },
  { key: 'logic', file: `${B}/review_logic.md`, extra: `Tonight's addition: MECHANIC.md now has rules up to R15 and kindness up to K11, with 27 marks "[action, 2026-11-27]". Rules that belong to the action layer (strikes, plants, sockets, karaltılar, seams) are NOT implemented yet and are not findings. Rules the core already implements are judged AS MARKED (the mark is the rule). Add to Part 2: the hold of N steps (Game::request_hold) - can a hold strand a tween, a fiber, a fade, a kneel beat, a checkpoint write or the notebook? - and the PlayerBody seam: write a hostile body (one that reports absurd positions, never grounds, or teleports every step) and see whether rules, the companion, the camera or the save misbehave or crash.` },
  { key: 'authoring', file: `${B}/review_authoring.md`, extra: `Tonight's addition: the game is being re-plotted for ONE TOWN (docs/design/PREMISE_V3.md; the town's design is being written tonight under docs/design/saatli/ - read what exists there). For Part 1, author the prologue's rule puzzle P2 "The Cat's Supper" exactly as the brief says (it survives in every version of the story), and INSTEAD of Kapadokya's I3 author this from PREMISE_V3 section 3 as a stress test of the format: one street played in two states that affect each other - by morning a neighbour's routine (a person with a schedule on the local hour) leaves a ladder out when a certain window is in morning light; by evening the same street has a door lamp that must be found burning the hour it was given in the morning. No agents, no action verbs: only what the format has today. Everything the format cannot say about "the same place by day and by night, with what persists" is a finding of the first importance, because the whole game will be made of it. For Part 2 use docs/CORE_STATUS.md as written tonight by the integrator.` },
]

phase('Review')
log('Three adversarial reviewers: portability, logic, authoring')
const reviews = (await parallel(REVIEWS.map(r => () =>
  agent(withBrief(r.file) + `
## Tonight's additions to your review
${r.extra}
The integrator's report is below (assume it is optimistic). Report as structured findings: file, where, severity
(breaks = will not build, crashes or soft-locks; wrong = differs from the binding documents; risky = likely to
fail on the PC or for an author; polish), confidence, evidence (what you ran or read), the smallest fix.

=== THE INTEGRATOR'S REPORT ===
${integ}`, { label: `review:${r.key}`, phase: 'Review', model: 'opus', schema: FINDINGS })
    .then(v => (v ? { lens: r.key, ...v } : null))))).filter(Boolean)
const all = []
for (const rv of reviews) for (const f of rv.findings || []) all.push({ lens: rv.lens, ...f })
log(`${all.length} findings from ${reviews.length} reviews (${all.filter(f => f.severity === 'breaks').length} that break, ${all.filter(f => f.severity === 'wrong').length} wrong)`)

phase('Fix')
const fix = await agent(withBrief(`${B}/core_fix-findings.md`) + `
## Tonight's additions to the fix engineer's task
- Findings on the feel-lab team's files (Core/st_feel.*, Core/st_body.*, native/tests/test_feel.cpp, test_body.cpp)
  are NOT yours to fix: collect them verbatim in a section "For the feel-lab team" of your final answer.
- Findings from the authoring reviewer about what the chapter format cannot say for "one street by day and by
  night with what persists" are design input, not bugs: implement only what is a plain defect or a missing
  primitive that the existing design documents already promise; list the rest in a section "For the designers of
  the town" with the smallest format addition that would answer each.
- After your last green gate, write ${REPO}/docs/handoff/briefs/core_pc_round9.md for the helper on the owner's PC:
  pull; build (Derle.bat); what MSVC must say about the whole core (0 errors, 0 warnings - every warning quoted if
  any); re-run the maquette replay (run (a) of docs/handoff/briefs/demo1_pc_round8.md) to prove nothing broke; report
  with the commit id built. The helper may not edit core files: on an MSVC error it reports the exact text.

THE REVIEWERS' FINDINGS: ${JSON.stringify(all, null, 1)}

THE REVIEWERS' VERDICTS: ${JSON.stringify(reviews.map(r => ({ lens: r.lens, verdict: r.verdict, what_you_ran: r.what_you_ran })), null, 1)}

=== THE INTEGRATOR'S REPORT ===
${integ}`, { label: 'core:fix', phase: 'Fix', model: 'opus' })

return { ok: true, integ, reviews: reviews.map(r => ({ lens: r.lens, verdict: r.verdict, count: (r.findings || []).length })), findings: all, fix }
