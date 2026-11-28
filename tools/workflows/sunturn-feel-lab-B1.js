export const meta = {
  name: 'sunturn-feel-lab-B1',
  description: 'Feel lab phase B, pass B.1: the designer\'s rulings after verification (a bounce never ends in a punishment; a rolled chord never eats the pole\'s hour; the record keeps the stick angle) implemented with tests in the isolated working copy, then an independent verifier runs every gate',
  phases: [ { title: 'Implement', detail: 'three rulings, tests first' }, { title: 'Verify', detail: 'every gate, own harness' } ],
}
const ROOT = '/home/user/wt/feel-b'
const COMMON = `You are a senior gameplay engineer on SUNTURN (an atmospheric 2.5D game for adults; Unreal Engine 5 shell that only draws; all logic in a portable C++17/20 core tested natively here; Unreal cannot run on this machine). YOUR WORKING COPY IS ${ROOT} (a separate git working copy; local branch wt/feel-b, commit 158829a holds feel lab phase B as built and verified). Read and write ONLY there; /home/user/myfirst2dgame is another checkout used by other teams: never write there. Build directories under your scratchpad (the Makefiles accept BUILD=<dir>). No git command that changes state. The machine has 4 cores and 15 GB of memory and has restarted several times today: ONE build at a time, JOBS=2, 'nice -n 5'; keep a progress file ${ROOT}/docs/handoff/reports/feel_lab__B1_PROGRESS.md (done, next, numbers) and update it after every step; if it exists when you start, read it and continue from it. Do not end your turn while a build or a test of yours is running: wait for it and read its output. Never say a check passes unless you ran it and read the output. Hard rules of the portable core: docs/TECH_SPEC.md section 4.1.
READ: ${ROOT}/docs/handoff/reports/feel_lab__B_final.md (phase B as built: what exists, every finding, "for the designer"); ${ROOT}/docs/design/ACTION.md sections 2.2, 2.3 (with the director's amendment), 2.5, A2, A3, A8, 6.1; the code Core/st_strike.*, Core/st_feedback.*, Core/st_body.*, Core/st_feel.*, Shell/Demo/st_feel_lab.*, native/demo/ (feel_tool, the phase-B play-through and its record), native/tests/test_strike.cpp, test_feedback.cpp, test_body.cpp; Sunturn/Content/Sunturn/Data/feel.json.
THE DESIGNER'S RULINGS TO IMPLEMENT (binding; they are also in /home/user/myfirst2dgame/docs/design/DIRECTOR_NOTES.md section 22, which you may read but not edit):
 (R2) A BOUNCE NEVER ENDS IN A PUNISHMENT. Today every spring off iron lands hard and the floor's thump is stronger than the spring's own pulse. A landing that follows a spring (a plant that resolved in the same airborne stretch) is a LIGHT landing up to a fall of 1.6 m measured from that stretch's apex; beyond it the ordinary hard-landing rule applies. Its thump (both motors) is at most 60 % of an ordinary landing's at the same speed and always strictly under the spring's own pulse. Two tunable rows in feel.json (the fall limit 1.6 m; the factor 0.6), loaded through st_feel, with native tests named after the ruling: an ordinary spring off a 0.6 m bollard lands light; a perfect one too; a spring followed by a 2.0 m further drop lands hard; the landing's motor levels never reach the spring's; a jump with no spring is unchanged (phase A's tests and its play-through record must stay byte-equal).
 (R3) A ROLLED CHORD NEVER EATS THE POLE'S HOUR. With a LIT pole, a cap pressed AFTER the strike and before its contact step acts after the meeting (the flame gives, then the pole is capped); the cap wins (the existing 'cap at once' rule) only when it was pressed first or when no strike is in flight. With a capped pole nothing changes. Tests: lit pole 05:00, lamp lit 10:00 and older, cap 0, 1, 2, 3 steps after the strike: the pole gives and is then capped, its hour never replaced; cap pressed 1 step BEFORE the strike: capped at once, no meeting; the earlier test for a waiting cap still passes.
 (R5) THE RECORD KEEPS THE STICK. The session record and the scripted play-through's record store the stick's angle (and magnitude) at every strike and plant press (record format 3; a format-2 record still replays), and feel_tool prints, per session, the count of presses inside 10 degrees of the plant cone's edge (the 'confusion' measure). Regenerate the phase-B play-through's record and digests; update the PC brief docs/handoff/briefs/feel_lab_pc_roundB.md with the new digests, and align the question list of docs/handoff/briefs/feel_lab.md (phase B) with the PC brief's.
 Also: one sentence in docs/design/ACTION.md section 2.5 that the plant seeks from the press (32 steps in all), as built; mark the A8.4 presentation-clock reading as a lab reading in st_feedback.h.`

phase('Implement')
let report = await agent(`${COMMON}

YOUR PART: implement the three rulings, tests first (write each failing test, see it fail, then the change). Then run and read EVERY gate, one at a time: 'nice -n 5 make -C native JOBS=2 BUILD=<scratch> test' (six configurations), 'nice -n 10 make -C native/demo JOBS=2 BUILD=<scratch> test' (five), 'bash native/mock_compile.sh' and '--selftest', '/opt/sunturn/venv/bin/python pipeline/tests/test_setup.py', and the phase-A record replayed once against HEAD's committed record (it must give the same end digest e06ff4bfe487ebf8). Update docs/handoff/reports/feel_lab__B_final.md with a section "B.1" (what changed, the tests' names, the gates' last lines, the new digests).
FINAL ANSWER (plain text, complete): per ruling what you changed and the tests; every gate's last lines; the new phase-B digests; anything you could not do.`, { label: 'B.1 engineer', phase: 'Implement', model: 'opus' })

const VERDICT = { type: 'object', properties: {
  ready_to_merge: { type: 'boolean', description: 'true only if YOU ran every gate green and each ruling holds in your own harness' },
  gates: { type: 'array', items: { type: 'string' } }, numbers: { type: 'string' },
  findings: { type: 'array', items: { type: 'object', properties: { severity: { type: 'string' }, title: { type: 'string' }, evidence: { type: 'string' }, fix: { type: 'string' } }, required: ['severity', 'title', 'evidence', 'fix'] } },
  summary: { type: 'string' } }, required: ['ready_to_merge', 'gates', 'numbers', 'findings', 'summary'] }
let verdict = null
for (let round = 1; round <= 2; round++) {
  phase('Verify')
  verdict = await agent(`${COMMON}

YOUR PART: you are the INDEPENDENT VERIFIER of pass B.1. You wrote none of it and you change NO file in ${ROOT} (scratch and your own BUILD dirs only). Run every gate yourself, one at a time, and quote the last lines (core six configurations; demo five; mock compile and its self-test; setup tests; the phase-A record against HEAD's: end digest e06ff4bfe487ebf8). With your own small harness against the core: an ordinary and a perfect spring off a 0.6 m bollard: is the landing light, and are its motor levels under the spring's and at most 60 % of an ordinary landing's at that speed; the same with a 2.0 m further drop: hard; a plain jump: unchanged from phase A; lit pole + older lit lamp with the cap 0, 1, 2, 3 steps after the strike and 1 step before: what the pole's hour is at the end in each case; a format-2 record still replays; the stick angle is in the format-3 record. Then read the diff ('git diff 158829a -- Sunturn native' in ${ROOT}; read-only git is fine): did anything unrelated change; was any test or gate weakened?
The engineer's report:
---
${report}
---`, { label: `B.1 verifier r${round}`, phase: 'Verify', model: 'opus', schema: VERDICT })
  if (!verdict) break
  const serious = (verdict.findings || []).filter(f => ['breaks', 'wrong'].includes(f.severity))
  if (verdict.ready_to_merge && serious.length === 0) break
  if (round === 2) break
  phase('Implement')
  report = await agent(`${COMMON}

YOUR PART: second pass of B.1. An independent verifier found the following; fix every 'breaks' and 'wrong' finding (tests first), re-run every gate, update the report section "B.1", and return the complete updated report.
The verifier: ${verdict.summary}
Gates as it saw them: ${JSON.stringify(verdict.gates)}
Findings: ${JSON.stringify(verdict.findings, null, 1)}
Your first report:
---
${report}
---`, { label: 'B.1 engineer, pass 2', phase: 'Implement', model: 'opus' })
}
return { report, verdict }
