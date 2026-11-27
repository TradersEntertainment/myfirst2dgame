export const meta = {
  name: 'sunturn-feel-lab-0A-closeout',
  description: 'Close the feel lab phases 0 and A properly: the fix round ended without a report, so every one of the 40 review findings is checked against the tree, the open ones are fixed, the director\'s decisions are applied, and an independent verifier confirms before the PC rounds',
  phases: [
    { title: 'Close', detail: 'check every finding, fix what is open, apply the decisions', model: 'opus' },
    { title: 'Verify', detail: 'an independent engineer re-checks each wrong or risky finding and every gate', model: 'opus' },
  ],
}

const REPO = '/home/user/myfirst2dgame'
const COMMON = `
You work on SUNTURN (Gündöndü) in ${REPO}: an atmospheric 2.5D game for adults (Unreal Engine 5 shell, portable C++
core, natively tested on this Linux machine; Unreal cannot run here). Tonight a team built the FEEL LAB's phases 0
(rumble) and A (the player's body): brief ${REPO}/docs/handoff/briefs/feel_lab.md, design ${REPO}/docs/design/ACTION.md
(revision 2). The three builders' reports are ${REPO}/docs/handoff/reports/feel_lab__0A_core-body.md,
feel_lab__0A_rumble-input.md and feel_lab__0A_lab-strip.md. Four adversarial reviewers then returned 40 findings:
${REPO}/docs/handoff/reports/feel_lab__0A_review_findings.json (lens, file, where, severity, title, evidence, fix). A
fix engineer started on them and STOPPED WITHOUT A REPORT while waiting for a build; nobody knows which findings it
closed. The gates are green on the tree as it stands (the director ran them: core 293 tests in six configurations,
"make -C native/demo test" in five, mock compile all passed, selftest 27/27, setup tests 70), which says nothing
about whether the findings are fixed.

THE DIRECTOR'S DECISIONS on the findings that are design questions (binding):
1. ACTION section 2.3's table is over-determined (the reviewers showed its gravities and speeds contradict its
   outcomes once the apex hang exists). THE OUTCOMES ARE BINDING, the derived constants are not: running jump apex
   0.95 m at step 47 +/- 1 and about 2.5 m long; standing jump 0.50 m; A MINIMUM JUMP OF 0.35 +/- 0.02 m when the
   button is released at step 6 (a running tap that rises 0.63 m is wrong); 0 to run in 13 +/- 1 steps; stop in
   14 +/- 1 with a 0.10 m skid; the landing classes; coyote, buffers, mantle, roll and void cut as the brief's
   native tests state them. Record the contradiction and the reading you implemented in a short section
   "For the designer" of your report.
2. THE BLIND CHOICE is two independent choices, not three mixed presets: keys 1 and 2 switch the run-up between
   0.11 s and 0.14 s and change nothing else; keys 3, 4 and 5 switch the running jump's length between 2.25, 2.5
   and 2.8 m and change nothing else (same apex, same fall weight rule, landing classes scaled so that the same
   falls stay light). Nothing on screen names the active choice unless F1 is open; the session record stores
   both choices and every switch with its step.
3. NO TEACHING TEXT before a gate. The owner-facing text of the lab (Hisset.bat's lines, the HUD, the KURULUM
   section) says only that this is a test rig and not the game's picture, how to quit, and which keys exist
   (move, jump) - never what the body can do (no mention of the mantle, the roll, holding jump longer, the gap).
   The rumble page shows patterns as numbers ("1", "2", ...) with motor levels and durations; the names of later
   phases' verbs go to the log only.
4. THE PAD STICK goes through ACTION 2.2's circular 0.30 deadzone, length clamp and 3-step blowback filter before
   it reaches the body (in the portable code, tested), while the garden keeps reading what it read before.
5. THE VOID CUT returns her to the last SAFE foothold held for at least 6 steps, set back from the brink (she must
   not walk straight back in): implement what the reviewer's fix describes and test it.
6. THE SESSION RECORD is flushed when the lab quits (Esc, window close, unattended quit) and periodically; a
   ten-second session leaves a complete record.
7. "--trace feel": the determinism check of the brief exists as a real command of the feel tool (the same input
   stream twice gives byte-equal traces) and is part of "make -C native/demo test".
8. The diagram the brief calls "capsules" belongs to phase B; for phase A the set is: the strip with its collision,
   the jump arcs for each jump-length choice, the landing classes, the route of the play-through. Say so in the
   lab's README; nothing is missing for A.
9. From the core review of the same night (portability, risky): the body's derived constants must not come from
   std::pow or std::tan (their last bits differ between C libraries, so a session recorded on the owner's PC after
   an F5 retune could fail to replay here): an integer power loop, the floor slope's tangent as data, and a native
   test that pins derive_body_tuning's outputs as bit patterns for the default tuning and for each blind choice.
ALSO, three small things on the maquette that were waiting for this team's files to be free (the helper on the
owner's PC measured them in the real engine, ${REPO}/docs/handoff/pc_runs/2026-11-27/replay1/REPORT.md):
A. the garden's night defaults become "glow.exposure_ev_night" 0.8 and "garden.lamps.cd" 4 - in the compiled defaults
   (Shell/Demo/st_demo.h), in the generator (native/demo/make_probe_demo.py) and in the regenerated
   Content/Sunturn/Data/probe_demo.json together, with the play-through text and the replay record regenerated if
   they change (the replay's digests leave light values out on purpose: they must NOT change; if one does, stop
   and say so);
B. with three prompts at once the prompt row overflows its panel at 1920 x 1080 (see replay1/a_09_three_hours.jpg):
   the panel sizes itself to its content or the row wraps; checked by a test on the layout numbers;
C. nothing else of the garden changes: its tests, play-through and replay record prove it.

Rules: portable code (Core/, Shell/Demo/) follows TECH_SPEC 4.1 and must compile with MSVC (direct std includes,
explicit casts, no shadowing, no designated initialisers, named detail namespaces). Shell code is conservative and
uses only engine API in docs/ue_api_facts.json. You may edit the files the three builders own (listed in their
reports) and the maquette's files named above; never an existing core file of another team (Core/st_world*,
st_game*, st_player*, st_rail*, st_validate*, ...). Other agents are rendering and building tonight: "nice -n 5",
JOBS=2, never two builds at once from you; if the shared native/build misbehaves, build in a private directory
("BUILD=/tmp/sunturn-feel/<name>" on the make command line). No git command that changes state. Do not end your
turn while a build or a monitor is running: wait for it, read its output, and only then write your final answer.
Never say a thing passes unless you ran it and read the output.
`

const STATUS = {
  type: 'object',
  properties: {
    summary: { type: 'string' },
    findings: { type: 'array', items: { type: 'object', properties: {
      index: { type: 'number', description: 'position of the finding in the JSON file, starting at 0' },
      title: { type: 'string' },
      status: { type: 'string', description: 'fixed | already fixed | not a defect | for the designer | open' },
      evidence: { type: 'string', description: 'the test name, the command and its output line, or the file and line that shows it' } },
      required: ['index', 'title', 'status', 'evidence'] } },
    decisions: { type: 'array', items: { type: 'object', properties: { item: { type: 'string' }, status: { type: 'string' }, evidence: { type: 'string' } }, required: ['item', 'status', 'evidence'] } },
    gates: { type: 'array', items: { type: 'string' }, description: 'each gate command and its last line as printed' },
    for_the_designer: { type: 'string' },
    unverified: { type: 'string' },
  },
  required: ['summary', 'findings', 'decisions', 'gates'],
}

phase('Close')
let close = await agent(COMMON + `
## Your task: the CLOSE-OUT ENGINEER of the feel lab's phases 0 and A
1. Read the 40 findings. For EACH one, look at the tree as it is now and decide with evidence: already fixed by the
   engineer who stopped (show the test or the line), not a defect (say exactly why), for the designer (a
   contradiction in the design: implement the director's decision above and record it), or open.
2. Fix every open finding properly - a test first wherever a number or a rule is concerned - and apply the
   director's decisions 1 to 9 and the maquette items A to C, each with a test or a checked output.
3. Regenerate what depends on your changes (feel.json and its presets, probe_feel.json, the scripted play-through
   and its replay record, the garden's files only as item A allows, the diagrams in previews/feel_lab/ - LOOK at
   each diagram with the Read tool), update the lab's README, the KURULUM and SHELL_PROBE_STATUS sections and both
   PC briefs (docs/handoff/briefs/feel_lab_pc_round0.md, feel_lab_pc_roundA.md) so that they describe the lab as
   it now is (the two blind choices and their keys; what the helper must bring back).
4. Leave every gate green and quote each one's last lines: "nice -n 5 make -C ${REPO}/native JOBS=2 test",
   "nice -n 10 make -C ${REPO}/native/demo test JOBS=2", "bash ${REPO}/native/mock_compile.sh" and "--selftest",
   "/opt/sunturn/venv/bin/python ${REPO}/pipeline/tests/test_setup.py".
5. Write the phase's final report as ${REPO}/docs/handoff/reports/feel_lab__0A_final.md: the lab as the owner will meet
   it (how to start it, the keys, what the two PC rounds must prove first), every finding with its status in one
   line, the decisions as implemented, the gate lines, "For the designer", what is unverified in the real engine.
Return the structured status.`, { label: 'close:engineer', phase: 'Close', model: 'opus', schema: STATUS })

phase('Verify')
let round = 0
let verdict = null
while (round < 2) {
  round++
  verdict = await agent(COMMON + `
## Your task: the INDEPENDENT VERIFIER of the feel lab's close-out (round ${round}). You do not edit repository files
(scratch under /tmp/sunturn-feel/verify-${round}/ is yours).
A close-out engineer has just reported the status below. Trust nothing in it. For every finding whose severity in
the JSON file is "breaks", "wrong" or "risky", and for every one of the director's decisions 1 to 9 and the items
A to C: re-check it yourself against the tree - run the named test, write your own tiny harness against the built
library where a number is concerned (the minimum jump when the button is released at step 6; the two run-ups; the
three jump lengths; the void cut's return point; bit-pinned tuning constants), read the owner-facing text for
teaching, try the trace-determinism command, look at the prompt-row test, compare the garden's replay record with
the committed one. Then run every gate yourself and quote its last line.
Return the same structured form: for each item "fixed" only if YOU saw it hold, otherwise "open" with what you saw.

=== THE CLOSE-OUT ENGINEER'S STATUS ===
${JSON.stringify(close, null, 1)}`, { label: `verify:round-${round}`, phase: 'Verify', model: 'opus', schema: STATUS })
  if (!verdict) { log('The verifier returned nothing'); break }
  const open = (verdict.findings || []).filter(f => f.status === 'open').concat((verdict.decisions || []).filter(d => d.status === 'open').map(d => ({ index: -1, title: d.item, status: 'open', evidence: d.evidence })))
  log(`Verify round ${round}: ${open.length} items still open`)
  if (!open.length) break
  if (round >= 2) break
  close = await agent(COMMON + `
## Your task: the CLOSE-OUT ENGINEER again. An independent verifier found these items still open after your work.
Reproduce each, fix it properly (a test first), regenerate what depends on it, leave every gate green, update
${REPO}/docs/handoff/reports/feel_lab__0A_final.md, and return the full structured status again.

STILL OPEN: ${JSON.stringify(open, null, 1)}

YOUR EARLIER STATUS: ${JSON.stringify(close, null, 1)}`, { label: `close:engineer-${round + 1}`, phase: 'Close', model: 'opus', schema: STATUS })
}
return { ok: true, close, verdict }
