export const meta = {
  name: 'sunturn-package-v2',
  description: 'One work package of the quality plan: a specialist carries out its ready brief, strangers with no project context answer the blind rounds the specialist prepared, an adversarial reviewer checks every deliverable against the brief and the binding quality bar, the specialist closes the findings (and a second blind pass runs if the fixes changed what strangers see)',
  phases: [
    { title: 'Work', detail: 'the specialist carries out the brief', model: 'opus' },
    { title: 'Blind', detail: 'strangers with no project context look at the neutral packets' },
    { title: 'Review', detail: 'an adversarial reviewer checks deliverables, gates and honesty', model: 'opus' },
    { title: 'Close', detail: 'findings fixed, blind answers filed, the package\'s report written', model: 'opus' },
  ],
}

const REPO = '/home/user/myfirst2dgame'
const a = args || {}
const id = a.id
const brief = `${REPO}/docs/handoff/briefs/quality/${a.brief || (id + '.md')}`
if (!id) { log('No package id given'); return { ok: false } }

const COMMON = `
You work on GÜNDÖNDÜ / SUNTURN in ${REPO}: an atmospheric 2.5D side-on game for adults (Unreal Engine 5 shell, portable
C++ core, Blender pipeline), set in one town, Saatli, in the autumn of 2004. The owner said (translated): "I should
not have to say this kind of thing. Do not wait for me to tell you everything step by step; fill the gaps yourself,
for the goal of an AAA game." A ten-discipline audit answered with a binding quality bar
(${REPO}/docs/QUALITY_BAR.md) and one ranked plan (${REPO}/docs/quality/GAP_PLAN.md). You hold ONE package of that
plan: **${id}** - ${a.title || ''}.
Its complete brief is the file ${brief} : read it in full first and follow it exactly (why, what to read, where you may
write, what to deliver, the conditions, what done means, the form of the final answer).

Facts newer than the brief (they win where they differ). The director's decisions of 2026-11-28 are in
${REPO}/docs/design/DIRECTOR_NOTES.md section 14: read that section.
- The town's design is signed: ${REPO}/docs/design/SAATLI.md (binding), ${REPO}/docs/design/saatli/HOUSEHOLDS.md,
  STORY_V3.md, SLICE_V3.md. THE CALENDAR IS FIXED by ${REPO}/docs/design/canon.json and CANON.md (signed): death Tue 5 Oct
  2004 at 18:47 (that day's sunset), burial 6 Oct = day 1, arrival Thu 7 Oct 05:17 = day 2, yedisi 12 Oct, Ramazan from
  15 Oct, clocks back in the night of 30/31 Oct (02:00 to 01:00), arife 13 Nov = day 39, kırkı Sun 14 Nov = day 40 =
  the first morning of the feast. Run '/opt/sunturn/venv/bin/python pipeline/story/canon_check.py' on what you write:
  your own files must add no contradiction. The story's ration is signed (saatli/STORY_REVIEW.md P-1 to P-18,
  FINALE.md, CONTENT_BUDGET.md): eight households healed and three dark is the target; the BUILD ORDER is the core
  six first (Rahmi, Cevdet, Hayri, Meliha, İsmail, Nebahat, and the finale), the slice builds Rahmi then Nebahat.
- The action layer is signed (${REPO}/docs/design/ACTION.md, revision 2); the heroine's design is signed
  (${REPO}/docs/design/character/LALE.md, v2) and her model is in its second generation round (two finalist faces;
  ${REPO}/docs/design/character/ROUND2.md); Lokum and the karaltı have first design documents
  (${REPO}/docs/design/character/LOKUM.md, KARALTI.md); the sound direction and the theme are signed
  (${REPO}/docs/AUDIO_DIRECTION.md, ${REPO}/docs/audio/THEME.md); the production plan is ${REPO}/docs/PLAN.md.
- THE JUDGE KIT EXISTS: ${REPO}/pipeline/judge (usage: ${REPO}/docs/quality/JUDGE_KIT.md; run from pipeline/ as
  'python -m judge <frame|strip|fx|motion|audio|ux|text|blind> ...'). Judge your frames, motion, sound and text
  through it and quote its numbers; do not build a private meter where it has one.
- The first frame of the new look was judged by strangers at 5 to 6 out of 10 (${REPO}/previews/kf1/BLIND_KF1.md) and
  by the judge kit (${REPO}/previews/judge/kf1/): the lower three tenths of the game frame are dead ground, 97 % of its
  colour is one blue, the sky is brighter than the moonlit wall. The backdrop rule is DIRECTION_V2 section 4.6d; the
  vista round's work is in ${REPO}/docs/design/vistas/, ${REPO}/pipeline/sky/ (the true sky of a date and place),
  ${REPO}/pipeline/vista/.
- The core is integrated and green (${REPO}/docs/CORE_STATUS.md); the feel lab's body is in the core (Core/st_body.*,
  st_feel.*). Do not edit core or shell files unless your brief gives them to you.
- The real engine runs only on the owner's PC (Windows 11, UE 5.8.4, RTX 3090) through a helper agent. You cannot
  reach it. That PC is also a render farm: Blender as a Python module with Cycles on the GPU, about 25 times this
  machine (${REPO}/docs/handoff/pc_runs/2026-11-27/render1/REPORT.md). Whatever your brief needs from that PC
  (an engine build, a capture, final renders at full size, a generation) you write as a self-contained brief file
  under ${REPO}/docs/handoff/briefs/ (the director sends it), and you say in your final answer exactly which file to
  send and what must come back. The queue and its rules: ${REPO}/docs/handoff/pc_queue.md.
- BLIND VIEWERS. You cannot start them yourself (your session has no tool for it); the workflow you run inside does it
  for you. Whenever your brief or the quality bar wants strangers' eyes or ears on something: (1) copy ONLY the
  pictures or text a stranger should see into a fresh folder directly under /tmp whose name says nothing (for example
  /tmp/q7_<six random letters>), with neutral file names (1.png, 2.png, page.txt) and nothing in the pictures that names
  the project, the test or the expected answer; (2) write the exact prompt a stranger gets: it must name that folder
  and the files in the order to open them, must tell them to open nothing else, must ask the open, unprompted
  questions first and the pointed ones last, and must NEVER contain the game's, the town's, the characters' or the
  owner's names, the purpose of the test or the hoped-for answer; (3) END YOUR FINAL ANSWER with one block per round,
  exactly in this form (at most four rounds, at most five viewers each; a stranger opens AT MOST EIGHT files in a
  round: put a strip or a contact sheet in the folder instead of many single pictures, because long sessions are
  not blind any more):
  BLIND_ROUND <short_name_without_spaces> viewers=<n>
  <<<
  <the exact prompt>
  >>>
  The strangers' answers come back verbatim at the closing pass, where you file and score them by your own written
  rule. Decide the pass rule BEFORE you see answers and write it in your report.
${a.note ? '- ' + a.note + '\n' : ''}
Machine and manners: /opt/sunturn/venv/bin/python (bpy 5.3 with Cycles on CPU only, numpy, scipy, pillow, soundfile);
Node 22; no GPU; 4 cores shared with other agents who are rendering and building - "nice -n 10", two threads, never
two renders or builds at once from you, develop at small sizes, leave no process running; if your brief needs renders
and the machine is saturated, do the desk work first. Write only where your brief says. No git command that changes
state. NEVER put the owner's or the project's name or the game's titles into a web search or any outside service.
Sunturn is original: learn principles, never copy. Owner-facing text is Turkish first. Look at every picture you make
(Read tool) and never describe one you did not open; never say a check passes unless you ran it and read the output.
Do not end your turn while a build, a render or a monitor of yours is still running.
`

const FORBIDDEN = /sunturn|g[uü]nd[oö]nd[uü]|saatli|\blale\b|lokum|karalt|myfirst2dgame|scratchpad/i
function parseBlind(text) {
  const out = []
  const re = /BLIND_ROUND\s+([A-Za-z0-9_\-]+)\s+viewers=(\d+)[^\n]*\n<<<\n([\s\S]*?)\n>>>/g
  let m
  while ((m = re.exec(text || '')) !== null) {
    out.push({ name: m[1], viewers: Math.min(5, Math.max(1, parseInt(m[2], 10) || 3)), prompt: m[3].trim() })
  }
  return out.slice(0, 4)
}
async function runBlind(rounds, tag) {
  const res = []
  for (const r of rounds) {
    if (FORBIDDEN.test(r.prompt)) {
      log(`${id}: blind round "${r.name}" NOT run: its prompt names the project or uses a path that does`)
      res.push({ round: r.name, not_run: 'the prompt contains a project word or a path that names the project; rewrite it with a neutral /tmp folder and neutral words', prompt: r.prompt, answers: [] })
      continue
    }
    const answers = await parallel(Array.from({ length: r.viewers }, (_, i) => () =>
      agent(r.prompt, { agentType: 'Explore', label: `${id}:blind${tag}:${r.name}:V${i + 1}`, phase: 'Blind' })))
    res.push({ round: r.name, prompt: r.prompt, answers: answers.map((x, i) => ({ viewer: i + 1, answer: x })) })
  }
  return res
}

phase('Work')
const work = await agent(COMMON + `
## Your task: carry out the package ${id}
${a.scope ? 'Scope for this run: ' + a.scope + '\n' : ''}Say in one line how big each step is before you start it (the owner's rule), then do it.
Final answer: exactly what your brief's "Final answer" asks, complete - it is saved as the package's report and handed
to a reviewer who assumes you are optimistic - followed by your BLIND_ROUND blocks, if your work has anything a
stranger should judge.`, { label: `${id}:work`, phase: 'Work', model: 'opus' })
if (!work) { log(`${id}: the specialist returned nothing`); return { ok: false, id } }

let blind1 = []
const rounds1 = parseBlind(work)
if (rounds1.length) {
  phase('Blind')
  log(`${id}: ${rounds1.length} blind round(s) prepared by the specialist`)
  blind1 = await runBlind(rounds1, '')
}

const FINDINGS = {
  type: 'object',
  properties: {
    verdict: { type: 'string', description: 'is the package done as its brief defines done? five honest lines' },
    checked: { type: 'array', items: { type: 'string' }, description: 'what you opened, ran or measured' },
    findings: { type: 'array', items: { type: 'object', properties: {
      where: { type: 'string' }, severity: { type: 'string', description: 'breaks | wrong | weak | polish' },
      title: { type: 'string' }, evidence: { type: 'string' }, fix: { type: 'string' } },
      required: ['where', 'severity', 'title', 'evidence', 'fix'] } },
    best: { type: 'array', items: { type: 'string' }, description: 'what must not be lost' },
  },
  required: ['verdict', 'checked', 'findings', 'best'],
}

phase('Review')
const review = await agent(COMMON + `
## Your task: you are the ADVERSARIAL REVIEWER of the package ${id}. You do not edit repository files (scratch under
/tmp/sunturn-review-${id}/ is yours).
A specialist has just carried out the brief; the report is below. Assume it is optimistic. Check, with evidence:
1. Every deliverable the brief lists: does it exist, is it complete, does it do what the brief says (run the tools,
   open the pictures, read the documents; plant a fault where the brief asks for a planted-fault test)?
2. "Done means" and every QUALITY_BAR statement the brief cites: does each actually hold - on a picture, a strip, a
   meter of the judge kit, a test, or a stranger's words? The strangers' answers to the specialist's blind rounds are
   below, verbatim: read them yourself; were the questions fair (nothing leaked, open questions first), was the right
   thing shown, and what do the answers really say? If the brief needs a blind judgement that the specialist did not
   prepare, that is a finding: name the packet and the prompt you want.
3. Truth and tone: is anything false to the place and the year (an Aegean hill town, autumn 2004; the signed calendar),
   childish, cozy, exotic, or copied from an existing work? Is the Turkish correct, with the right letters?
4. Honesty: does the report claim anything the files do not show? What did it not verify?
5. ${a.lens || 'What would the owner still have had to ask for after this package? Name it.'}
Report only what you can point at, each with the smallest concrete fix; severity "breaks" (a deliverable is missing
or a gate fails), "wrong" (differs from the binding documents), "weak" (below the bar), "polish".

=== THE SPECIALIST'S REPORT ===
${work}

=== THE STRANGERS' ANSWERS (verbatim) ===
${blind1.length ? JSON.stringify(blind1, null, 1) : '(the specialist prepared no blind round)'}`, { label: `${id}:review`, phase: 'Review', model: 'opus', schema: FINDINGS })

const findings = (review && review.findings) || []
const hard = findings.filter(f => f.severity !== 'polish')
log(`${id}: ${findings.length} findings (${hard.length} above polish)`)

phase('Close')
let close = await agent(COMMON + `
## Your task: CLOSE the package ${id}
You are the specialist again. Strangers answered your blind rounds and an adversarial reviewer examined your work;
both are below. First file the strangers' answers VERBATIM where your brief or your protocol says (never corrected,
never summarised inside the file) and score them by the pass rule you wrote before seeing them. Then, for each
finding: reproduce or verify it; fix it properly within the files your brief lets you write (regenerate what depends
on it; look at changed pictures again; re-run changed tools and tests); or reject it with your evidence in one line.
Do not weaken a check to pass it. If your fixes changed something a stranger judged (or a blind judgement is still
missing), prepare a NEW neutral folder and end your answer with new BLIND_ROUND blocks: they are run once more and you
get one short final pass to file them.
Then write the package's report as ${REPO}/docs/handoff/reports/quality__${id}.md (Turkish summary of five lines
first; then what exists and where; what done-means items hold and how each was checked, with the strangers' most
telling words; per finding one line; what is unverified; what the next phase of this package is, if the brief has
phases; the exact PC-round brief files to send, if any; the decisions you need from the director, each with your
recommendation).
Final answer (plain text, complete): that report's content, then any new BLIND_ROUND blocks.

FINDINGS: ${JSON.stringify(findings, null, 1)}

THE REVIEWER'S VERDICT: ${review ? review.verdict : '(none)'}
MUST NOT BE LOST: ${JSON.stringify((review && review.best) || [], null, 1)}

=== THE STRANGERS' ANSWERS TO YOUR FIRST BLIND ROUNDS (verbatim) ===
${blind1.length ? JSON.stringify(blind1, null, 1) : '(you prepared no blind round)'}

=== YOUR EARLIER REPORT ===
${work}`, { label: `${id}:close`, phase: 'Close', model: 'opus' })

let blind2 = []
const rounds2 = parseBlind(close)
if (close && rounds2.length) {
  phase('Blind')
  log(`${id}: ${rounds2.length} blind round(s) after the fixes`)
  blind2 = await runBlind(rounds2, '2')
  phase('Close')
  const final = await agent(COMMON + `
## Your task: the last short pass of the package ${id}
You closed the package and prepared a second set of blind rounds; strangers have answered them (below, verbatim).
File these answers verbatim beside the first ones, score them by your written rule, and update the package's report
${REPO}/docs/handoff/reports/quality__${id}.md (the done-means lines the answers touch, the Turkish summary if it
changes, the decisions for the director). Change nothing else. No new blind rounds.
Final answer (plain text, complete): the updated report's content.

=== THE STRANGERS' ANSWERS TO YOUR SECOND BLIND ROUNDS (verbatim) ===
${JSON.stringify(blind2, null, 1)}

=== YOUR CLOSING REPORT ===
${close}`, { label: `${id}:final`, phase: 'Close', model: 'opus' })
  if (final) close = final
}

return { ok: true, id, work, review: review ? { verdict: review.verdict, count: findings.length } : null, close, blind: { first: blind1, second: blind2 } }
