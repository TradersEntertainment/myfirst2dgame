export const meta = {
  name: 'sunturn-gate-catch-up-rounds-9-11',
  description: 'Bring the Linux mock-compile gate back to green after PC rounds 9, 10 and 11 (bug B-019): engine facts and stubs for the calls the real engine already compiled, the one non-ASCII shell line, self-tests; then an independent verifier runs the gate and tries to break it',
  phases: [
    { title: 'Catch up', detail: 'facts, stubs, self-tests, the non-ASCII line' },
    { title: 'Verify', detail: 'independent run of the gate, planted faults' },
  ],
}

const BRIEF = `You are the build engineer who owns the Linux verification gate of SUNTURN (an Unreal Engine 5 C++ project whose engine cannot run on this Linux machine). A real, wanted job; no git command that changes state.

WHY. Unreal cannot run here, so the thin Unreal shell (Sunturn/Source/Sunturn/Shell/) is checked on Linux by a mock compile against hand-written engine stubs (native/ue_stubs/, driven by native/mock_compile.sh, with a table of verified engine facts in docs/ue_api_facts.json / docs/UE_API_FACTS.md and negative self-tests run by 'bash native/mock_compile.sh --selftest'). Every time the helper on the owner's Windows PC compiles new shell code with the REAL engine (MSVC, UE 5.8.4), the stubs fall behind and the Linux gate goes red until someone catches it up. That is the state now: bug B-019 in docs/BUGS.md (read the entry in full), gate log folder named there if it still exists. PC round 9 (commit e4f322c, the first frame in the engine: Shell/SunturnProbeKf1.*), round 10 (commit 020854a, the whole core under MSVC) and round 11 (commit 19dccc9, the heroine's core motion on her skinned mesh: Shell/SunturnSkelTest.* and a hook in the director) all built with 0 errors and 0 warnings on the PC, so the shell is right and the stubs are stale. Every PC round that builds is held until this gate is green, including the first packaging dry run.

READ FIRST. docs/BUGS.md B-019; the two earlier catch-ups and how they were done and checked: docs/handoff/reports/gate7__catch-up-round7.md and gate3__catch-up-round3.md; docs/handoff/reports/verify__mock-compile.md if you need the gate's design; the PC evidence that these calls compile in the real engine: docs/handoff/pc_runs/2026-11-27/REPORT.md (rounds 9 to 11), docs/handoff/pc_runs/2026-11-27/kf1/, core9/ and motion1/REPORT.md; then run 'bash native/mock_compile.sh' and read every error.

DO.
1. For every engine call, type, constructor or header the mock compile does not know and the PC's real build accepted: add the FACT first (docs/ue_api_facts.json and its readable table, in the form the earlier catch-ups used: the exact signature, 'VERIFIED: compiled by MSVC against UE 5.8.4 in PC round N, commit <hash>, file:line', never a signature from memory presented as verified - if you are not sure of a signature's exact form, write the narrowest form the shell actually uses and mark what is unverified), then the stub, as narrow as the fact (a stub must not accept forms the real engine would reject: that is what the negative self-tests are for), then at least one negative self-test per new stub family that proves a wrong use still fails. B-019 lists: FMath::Max3; FString::FindChar, Mid, EndsWith, Join; TArray<FString>::AddUnique; the default FLinearColor() constructor; FLinearColor::Equals. Round 11's SunturnSkelTest changes may add more: find them by compiling, not by guessing.
2. The one non-ASCII shell line (Shell/SunturnProbeKf1.cpp:515, characters such as a middle dot, an em dash and Turkish letters inside a TEXT() literal; the lint rule [ascii] exists because a source file's encoding is not guaranteed under MSVC on a Turkish-locale Windows). Fix it the way the rest of the shell already handles such text (look for the existing convention first: universal character names in the literal, or the text moved to data); change nothing else in that file; say exactly what you changed, because the PC must rebuild it.
3. Do not weaken the gate: no rule removed, no file excluded, no warning silenced, no self-test deleted. If something in the shell is genuinely wrong (not merely unknown to the stubs), do not paper over it: report it.
4. Run and read in full, one at a time, under 'nice -n 5' (the machine is shared; never two compiles at once; do not end your turn while one runs): 'bash native/mock_compile.sh' until it is green, then 'bash native/mock_compile.sh --selftest', then '/opt/sunturn/venv/bin/python pipeline/tests/test_setup.py'. If tools/ci/gate.sh exists, run its cheap steps too: 'bash tools/ci/gate.sh --head --only tree,tree-wt,assets,toolchain' is NOT enough for you because you changed the working tree: run 'bash tools/ci/gate.sh --only mock,mock-selftest,setup' if the script supports the working tree (read its usage; say what you ran).
5. Update docs/BUGS.md B-019 (status, evidence: the commands and their last lines) without closing it yourself: the director closes it after the verifier.

YOU WRITE ONLY: native/ue_stubs/**, native/mock_compile.sh and its self-test fixtures, docs/ue_api_facts.json, docs/UE_API_FACTS.md, the one line in Sunturn/Source/Sunturn/Shell/SunturnProbeKf1.cpp, docs/BUGS.md (the B-019 row), and scratch under your scratchpad. Other agents are editing Sunturn/Source/Sunturn/Core/ and Shell/Demo/ right now (a feel-lab close-out): do not touch those; if the mock compile fails in THEIR files for a reason that is not a missing stub, report it and go on.

FINAL ANSWER (plain text, complete; it is saved as your report): each new fact with its evidence line; each stub and its negative self-test; the exact change to the shell line; the last lines of every command you ran, with counts (files compiled, errors, warnings, self-tests passed); anything in the shell you believe is really wrong; anything you could not verify.`

const VERDICT = {
  type: 'object',
  properties: {
    green: { type: 'boolean', description: 'true only if YOU ran the mock compile and its self-test and both passed' },
    mock_last_lines: { type: 'string' },
    selftest_last_lines: { type: 'string' },
    setup_tests_last_lines: { type: 'string' },
    findings: { type: 'array', items: { type: 'object', properties: { severity: { type: 'string', enum: ['breaks', 'wrong', 'weak', 'polish'] }, what: { type: 'string' }, evidence: { type: 'string' }, fix: { type: 'string' } }, required: ['severity', 'what', 'evidence', 'fix'] } },
    verdict: { type: 'string' },
  },
  required: ['green', 'mock_last_lines', 'selftest_last_lines', 'findings', 'verdict'],
}

phase('Catch up')
let report = await agent(BRIEF, { label: 'gate catch-up', phase: 'Catch up' })

let verdict = null
for (let round = 1; round <= 2; round++) {
  phase('Verify')
  verdict = await agent(`You are an independent verifier on SUNTURN's Linux gate. Another engineer has just caught the mock-compile gate up after three rounds of real-engine builds on the owner's PC (bug B-019 in docs/BUGS.md). You did not write any of it; assume it is wrong until you have run it. No git command that changes state; you change NO file in the repository (scratch copies only, under your scratchpad).

The engineer's report:
---
${report}
---

Do, one command at a time under 'nice -n 5', never two compiles at once, and do not end your turn while one runs:
1. 'bash native/mock_compile.sh' and 'bash native/mock_compile.sh --selftest' and '/opt/sunturn/venv/bin/python pipeline/tests/test_setup.py': read the output in full; quote the last lines and the counts.
2. Try to break it. For each NEW stub the report names: is there a fact in docs/ue_api_facts.json with evidence that the real engine compiled that exact form (a PC round and commit), and is the stub no wider than the fact? Write, in a scratch copy, three or four wrong uses of the new stubs that the real engine would reject (a wrong argument type, a wrong return type use, a method on the wrong class) and check that the mock compile rejects them; a stub that accepts them is a finding. Check that no existing rule, self-test or file was removed or excluded to get to green: compare with 'git diff' and 'git diff --stat' on native/ and docs/ue_api_facts.json (read-only git is fine), and count the self-tests before (git show HEAD:... ) and after.
3. The shell line: is Shell/SunturnProbeKf1.cpp now ASCII-only, does the text it produces stay the same at run time, and was nothing else changed in that file ('git diff' of it)?
4. Does anything else in Sunturn/Source/Sunturn/Shell/ fail the lint or the compile that the report does not mention?

Return the structured verdict: green = true only if you ran the commands yourself and they passed AND you found no 'breaks' or 'wrong' finding.`, { label: `verify gate r${round}`, phase: 'Verify', schema: VERDICT })

  if (!verdict) break
  const serious = (verdict.findings || []).filter(f => f.severity === 'breaks' || f.severity === 'wrong')
  if (verdict.green && serious.length === 0) break
  if (round === 2) break
  phase('Catch up')
  report = await agent(`${BRIEF}

THIS IS A SECOND PASS. You (or a colleague) already did the work described above; an independent verifier ran it and found the following. Fix every 'breaks' and 'wrong' finding (and the 'weak' ones if cheap), re-run the commands, and return the complete updated report (not a diff of the report).

The first report:
---
${report}
---

The verifier's verdict: ${verdict.verdict}
Mock compile, last lines: ${verdict.mock_last_lines}
Self-test, last lines: ${verdict.selftest_last_lines}
Findings:
${JSON.stringify(verdict.findings, null, 1)}`, { label: 'gate catch-up, pass 2', phase: 'Catch up' })
}

return { report, verdict }
