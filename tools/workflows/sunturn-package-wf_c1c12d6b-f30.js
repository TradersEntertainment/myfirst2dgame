export const meta = {
  name: 'sunturn-package',
  description: 'One work package of the quality plan: a specialist carries out its ready brief, an adversarial reviewer checks every deliverable against the brief and the binding quality bar, the specialist closes the findings',
  phases: [
    { title: 'Work', detail: 'the specialist carries out the brief', model: 'opus' },
    { title: 'Review', detail: 'an adversarial reviewer checks deliverables, gates and honesty', model: 'opus' },
    { title: 'Close', detail: 'findings fixed, the package\'s report written', model: 'opus' },
  ],
}

const REPO = '/home/user/myfirst2dgame'
const a = args || {}
const id = a.id
const brief = `${REPO}/docs/handoff/briefs/quality/${a.brief || (id + '.md')}`
if (!id) { log('No package id given'); return { ok: false } }

const COMMON = `
You work on GÜNDÖNDÜ / SUNTURN in ${REPO}: an atmospheric 2.5D side-on game for adults (Unreal Engine 5 shell, portable
C++ core, Blender pipeline), set in one town, Saatli, in the autumn of 2004. Tonight the owner said (translated):
"I should not have to say this kind of thing. Do not wait for me to tell you everything step by step; fill the gaps
yourself, for the goal of an AAA game." A ten-discipline audit answered with a binding quality bar
(${REPO}/docs/QUALITY_BAR.md) and one ranked plan (${REPO}/docs/quality/GAP_PLAN.md). You hold ONE package of that
plan: **${id}** - ${a.title || ''}.
Its complete brief is the file ${brief} : read it in full first and follow it exactly (why, what to read, where you may
write, what to deliver, the conditions, what done means, the form of the final answer).

Facts newer than the brief (they win where they differ):
- The town's design was signed tonight: ${REPO}/docs/design/SAATLI.md (binding), ${REPO}/docs/design/saatli/HOUSEHOLDS.md,
  STORY_V3.md, SLICE_V3.md, and the owner's summary OZET_SAATLI_TR.md. The calendar is real: the death in the first
  days of October 2004, the fortieth day on the morning of the feast, 14 November 2004; the clocks go back on 31
  October. Where your brief says "entry A until the synthesis lands" or "when SAATLI.md lands": it has landed - use it.
- The action layer is signed (${REPO}/docs/design/ACTION.md, revision 2); the heroine's design is signed
  (${REPO}/docs/design/character/LALE.md, v2); the backdrop rule is ${REPO}/docs/design/DIRECTION_V2.md section 4.6d and a
  vista round is running (${REPO}/docs/design/vistas/, ${REPO}/pipeline/sky/, ${REPO}/pipeline/vista/ may be half-built).
- The first frame of the new look was judged by three strangers at 5 to 6 out of 10
  (${REPO}/previews/kf1/BLIND_KF1.md): adult and legible, the backdrop and the two people weak, both clocks misread,
  the heroine taken for "a man in a hat". Her first motion test exists (${REPO}/docs/handoff/briefs/lale_motion_rnd.md,
  pictures in ${REPO}/previews/character/motion/, tools in ${REPO}/pipeline/charmotion/).
- The core is integrated and green (293 tests in six compiler configurations; ${REPO}/docs/CORE_STATUS.md). The feel
  lab's body exists in the core (Core/st_body.*, st_feel.*); its close-out is running tonight: do not edit its files.
- The real engine runs only on the owner's PC through a helper agent. You cannot reach it. Whatever your brief needs
  from that PC you write as a self-contained brief file under ${REPO}/docs/handoff/briefs/ (the director sends it), and
  you say in your final answer exactly which file to send and what must come back.
- Blind viewers: fresh agents with NO project context are started with the Agent tool, agent type "Explore" (it does
  not receive the project's instruction file). Show them only neutral copies of pictures or text in a scratch folder
  whose path does not name the test; never tell them what the thing is supposed to be.
${a.note ? '- ' + a.note + '\n' : ''}
Machine and manners: /opt/sunturn/venv/bin/python (bpy 5.3 with Cycles on CPU only, numpy, scipy, pillow, soundfile);
Node 22; no GPU; 4 cores shared with other agents who are rendering and building tonight - "nice -n 10", two
threads, never two renders or builds at once from you, develop at small sizes, leave no process running; if your
brief needs renders and the machine is saturated, do the desk work first. Write only where your brief says. No git
command that changes state. NEVER put the owner's or the project's name or the game's titles into a web search or
any outside service. Sunturn is original: learn principles, never copy. Owner-facing text is Turkish first. Look at
every picture you make (Read tool) and never describe one you did not open; never say a check passes unless you ran
it and read the output. Do not end your turn while a build, a render or a monitor of yours is still running.
`

phase('Work')
const work = await agent(COMMON + `
## Your task: carry out the package ${id}
${a.scope ? 'Scope for tonight: ' + a.scope + '\n' : ''}Say in one line how big each step is before you start it (the owner's rule), then do it.
Final answer: exactly what your brief's "Final answer" asks, complete - it is saved as the package's report and handed
to a reviewer who assumes you are optimistic.`, { label: `${id}:work`, phase: 'Work', model: 'opus' })
if (!work) { log(`${id}: the specialist returned nothing`); return { ok: false, id } }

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
   meter, a test, or a blind viewer's words? Where the brief asks for blind viewers and none were run, run two
   yourself (agent type "Explore", neutral folder) and report their words.
3. Truth and tone: is anything false to the place and the year (an Aegean hill town, autumn 2004), childish, cozy,
   exotic, or copied from an existing work? Is the Turkish correct, with the right letters?
4. Honesty: does the report claim anything the files do not show? What did it not verify?
5. ${a.lens || 'What would the owner still have had to ask for after this package? Name it.'}
Report only what you can point at, each with the smallest concrete fix; severity "breaks" (a deliverable is missing
or a gate fails), "wrong" (differs from the binding documents), "weak" (below the bar), "polish".

=== THE SPECIALIST'S REPORT ===
${work}`, { label: `${id}:review`, phase: 'Review', model: 'opus', schema: FINDINGS })

const findings = (review && review.findings) || []
const hard = findings.filter(f => f.severity !== 'polish')
log(`${id}: ${findings.length} findings (${hard.length} above polish)`)
if (!findings.length) return { ok: true, id, work, review }

phase('Close')
const close = await agent(COMMON + `
## Your task: CLOSE the package ${id}
You are the specialist again. An adversarial reviewer examined your work; the findings are below. For each one:
reproduce or verify it; fix it properly within the files your brief lets you write (regenerate what depends on it;
look at changed pictures again; re-run changed tools and tests); or reject it with your evidence in one line. Do not
weaken a check to pass it. Then write the package's report as ${REPO}/docs/handoff/reports/quality__${id}.md (Turkish
summary of five lines first; then what exists and where; what done-means items hold and how each was checked; per
finding one line; what is unverified; what the next phase of this package is, if the brief has phases; the exact
PC-round brief files to send, if any).
Final answer (plain text, complete): that report's content.

FINDINGS: ${JSON.stringify(findings, null, 1)}

THE REVIEWER'S VERDICT: ${review ? review.verdict : '(none)'}
MUST NOT BE LOST: ${JSON.stringify((review && review.best) || [], null, 1)}

=== YOUR EARLIER REPORT ===
${work}`, { label: `${id}:close`, phase: 'Close', model: 'opus' })

return { ok: true, id, work, review: review ? { verdict: review.verdict, count: findings.length } : null, close }
