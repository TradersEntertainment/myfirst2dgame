export const meta = {
  name: 'sunturn-breath',
  description: 'Feel lab pass M: the breath and the vault as rules, then the spectacle (ember ribbon, her body, camera, the place answering) shown to three blind viewers until a mean of 8 or three rounds, then a verifier with the gate and a silent-path PC brief',
  phases: [
    { title: 'Rules', detail: 'one engineer: st_breath, the vault, tests, records, the showpiece record' },
    { title: 'Spectacle', detail: 'one animator-engineer per round, visual only' },
    { title: 'Jury', detail: 'three blind viewers per round on unlabelled screen strips, layer off against layer on' },
    { title: 'Close', detail: 'verifier: tests, gate, report, PC brief for the silent path' },
  ],
}

const WT = '/home/user/wt/feel-j'
const BRIEF = 'docs/handoff/briefs/feel_lab_passM_breath.md'

const COMMON = `Working copy: ${WT} (a git worktree). Work ONLY inside it. Never run a state-changing git command (someone else commits your files, including commits named "wip: ..." that appear while you work; they are not yours and not a problem); read-only git is fine. The game's logic is portable, natively tested C++; a thin Unreal shell exists but CANNOT be run on this machine. Your brief is the file ${BRIEF} in the working copy: read it first and in full; it names the few other files to read. Keep docs/handoff/reports/feel_lab__M_PROGRESS.md current after every step (this machine can restart; whoever continues reads it first). At most 3 build jobs. Do not end while a build, a test or a render that you started is still running. Never weaken a test to make it pass. The account's usage is nearly spent: read only what a step needs.`

const RULES_SCHEMA = {
  type: 'object',
  properties: {
    summary: { type: 'string', description: 'what was built, in at most 30 lines' },
    tests_green: { type: 'boolean', description: 'make -C native test and make -C native/demo test both green in every configuration' },
    digests: { type: 'string', description: 'every record: old digest, new digest, the rule that moved it (or "unchanged")' },
    showpiece: { type: 'string', description: 'the showpiece record: its breaths with their link counts, the longest breath, whether sixteen was reached' },
    strip_changes: { type: 'string', description: 'everything added to or changed in the strip, with positions and reasons' },
    report_path: { type: 'string' },
    weakest: { type: 'string' },
  },
  required: ['summary', 'tests_green', 'digests', 'showpiece', 'strip_changes', 'report_path', 'weakest'],
}

const SPECTACLE_SCHEMA = {
  type: 'object',
  properties: {
    summary: { type: 'string', description: 'what was built or changed this round, in at most 25 lines' },
    jury_dir: { type: 'string', description: 'absolute path of the neutral folder holding exactly eight strips' },
    digests_unchanged: { type: 'boolean', description: 'all four records replay to the digests of stage M-1 under both styles' },
    tests_green: { type: 'boolean' },
    largest_planted_foot_slide_m: { type: 'number' },
    weakest: { type: 'string', description: 'what you yourself still see as weak' },
  },
  required: ['summary', 'jury_dir', 'digests_unchanged', 'tests_green', 'weakest'],
}

const SCORE = {
  type: 'object',
  properties: {
    what_i_see: { type: 'string' },
    p_exciting: { type: 'number', description: '1 to 10: how exciting is version P to watch' },
    p_watch: { type: 'number', description: '1 to 10: how much do you want to go on watching version P' },
    q_exciting: { type: 'number' },
    q_watch: { type: 'number' },
    trail_seen_in: { type: 'string', enum: ['P', 'Q', 'both', 'neither'], description: 'in which version is there a glowing trail behind the pole' },
    trail_grows_with: { type: 'string', enum: ['time passing', 'how fast she moves', 'each new thing she touches without stopping', 'how high she is', 'cannot tell'], description: 'what makes the glowing trail grow longer, as far as you can tell from the pictures' },
    trail_in_own_words: { type: 'string', description: 'in your own words: what is the glowing trail for' },
    best_moment: { type: 'string' },
    weakest_p: { type: 'string', description: 'the weakest moment of P, with the strip and roughly which frame' },
    weakest_q: { type: 'string', description: 'the weakest moment of Q, with the strip and roughly which frame' },
    one_change: { type: 'string', description: 'the one change that would most raise the better version' },
  },
  required: ['what_i_see', 'p_exciting', 'p_watch', 'q_exciting', 'q_watch', 'trail_seen_in', 'trail_grows_with', 'trail_in_own_words', 'weakest_p', 'weakest_q', 'one_change'],
}

const CLOSE_SCHEMA = {
  type: 'object',
  properties: {
    gate_table: { type: 'string' },
    gate_green: { type: 'boolean' },
    report_path: { type: 'string' },
    pc_brief_path: { type: 'string' },
    clips: { type: 'array', items: { type: 'string' } },
    unverified: { type: 'string' },
  },
  required: ['gate_table', 'gate_green', 'report_path', 'pc_brief_path', 'clips', 'unverified'],
}

function rulesPrompt() {
  return `You are an engineer on a 2.5D side-on action game. ${COMMON}

DO STAGE M-1 ONLY ("the rules"): the breath as Core/st_breath, the vault, their tests, the records made again where a rule moved them, the new showpiece record, the plain stand-ins for what stage M-2 will draw, the report docs/handoff/reports/feel_lab__M1_rules.md. Do not start stage M-2 (another person does it after you). The action design (docs/design/ACTION.md, the sections the brief names) is the law for every number: where the code as it stands and the design disagree, the design wins unless a later ruling in the code's own comments says otherwise; say every such case in your report. Finish with make -C native test and make -C native/demo test JOBS=3 green in every configuration and bash native/mock_compile.sh green.`
}

function spectaclePrompt(round, newSet, notes) {
  const oldSet = newSet === 'P' ? 'Q' : 'P'
  const head = round === 1
    ? `ROUND 1: build stage M-2 as the brief directs.`
    : `ROUND ${round}: stage M-2 exists in the working copy (docs/handoff/reports/feel_lab__M_PROGRESS.md says where it stands). Blind viewers scored its sheets and it did NOT reach 8. Their findings (JSON; "new_exciting" and "new_watch" are their scores of the layer On; the texts name strips and frames) follow. Fix what they saw, starting with what more than one of them named, then anything you see yourself:\n${notes}`
  return `You are an animator who is also an engineer, on a 2.5D side-on action game. ${COMMON}

Stage M-1 (the rules) is done by someone else: read docs/handoff/reports/feel_lab__M1_rules.md after the brief. DO STAGE M-2 ONLY ("the spectacle"). It is VISUAL ONLY: no digest of stage M-1 may move; prove it by replaying all four records under both styles.

${head}

HAND-OVER FOR THE JURY. Make the folder /tmp/mv_m${round}/ fresh (delete it first if it exists) and put EXACTLY eight PNG files in it, nothing else: ${newSet}1.png to ${newSet}4.png are the four screen strips S1 to S4 of the brief with the layer ON (and the body's heat on), ${oldSet}1.png to ${oldSet}4.png the same four with the layer OFF (and the heat off), from the same record, the same steps, the same crop, the same scale, the same backdrop. Consecutive cells 1/15 of a second apart, read left to right and row by row; a small frame index in each cell and no other text; nothing in a picture or in a file name that says which version is which. Each picture at most 3200 pixels wide (wrap a long strip into rows). Open all eight yourself before you hand over. Return the folder's path as jury_dir.`
}

function juryPrompt(dir) {
  return `Look at the eight pictures in the folder ${dir} (read every one with your file-reading tool; they are P1.png to P4.png and Q1.png to Q4.png). Do not look at anything outside that folder. You are a member of the public who plays action and adventure games, asked for an honest opinion; you know nothing about who made these.

Each picture is a strip of consecutive moments of a game as the player sees it, read left to right and row by row, 1/15 of a second apart: a figure drawn with simple shapes, carrying a long pole, moving along a street at dusk past lamp posts, bollards, bells and signs. There are two versions of the same game, P and Q, showing the same four passages: strip 1 is one jump with a strike at a lamp; strip 2 is a vault on the pole onto a lamp post and upward from there; strip 3 is a long run of strikes and bounces without stopping; strip 4 is the moment she comes to rest after it.

Judge what happens on the screen and how it moves, not the level of drawing detail. Say first, in a few plain sentences, what you see in each version and how they differ. Then score each version from 1 to 10 on two questions: how EXCITING is it to watch (10 = I lean forward, it builds, I want to try it myself; 1 = nothing happens that I care about), and how much would you want to GO ON WATCHING (10 = I would watch this for its own sake; 1 = I would look away). Be strict: 8 means you would call it good in a finished game. Then: in which version do you see a glowing trail behind the pole; what makes that trail grow longer, as far as the pictures tell you (choose one of the offered answers; choose "cannot tell" if you are guessing); and in your own words what the trail is for. Then the best single moment you saw, the weakest moment of each version (name the strip and roughly which frame), and the one change that would most raise the better of the two.`
}

function closePrompt(rules, history) {
  return `You are the verifier and recorder of a pass ("pass M: the breath, the vault, the ember ribbon") on a game's movement test rig. ${COMMON}

Stage M-1's result (JSON): ${JSON.stringify(rules).slice(0, 5000)}

The jury history of stage M-2 (JSON; each round: the means of three blind viewers for the layer On ("new") and Off ("old"), how many understood the trail, and their notes):
${JSON.stringify(history).slice(0, 12000)}

DO STAGE M-3 of the brief, in this order: (1) make -C native test, make -C native/demo test JOBS=3 and bash native/mock_compile.sh; (2) check that the four records replay to their digests under both styles and say how you checked; (3) the whole gate once: GATE_JOBS=3 GATE_TMP=/tmp/feel-m-gate bash tools/ci/gate.sh (working-tree mode; create the folder first), and paste its table; if a step is red, find out why, fix it only if the fix is small and clearly right (never by weakening a test), run that step again and say what you did; (4) make sure previews/feel_lab/breath/ holds the clips for the owner and one sheet that puts strip S3 with the layer Off above the same strip with it On: open the sheet and two clips' first frames to be sure they are what they claim; list the files; (5) write docs/handoff/reports/feel_lab__M_final.md as the brief asks (say plainly whether the jury's gate of 8 was reached; if it was not, what the viewers still named); (6) add the lines to docs/quality/GAP_PLAN.md that the brief's "Not in this pass" asks for; (7) write docs/handoff/briefs/feel_lab_pc_roundM.md for the helper on the owner's Windows PC, for the silent path: read docs/handoff/briefs/pc_silent_path.md and the newest feel_lab_pc_round*.md first and follow their form. Return the gate's table, whether it is green, the paths, the clip files and what is unverified.`
}

phase('Rules')
const rules = await agent(rulesPrompt(), { label: 'engineer: the rules', phase: 'Rules', schema: RULES_SCHEMA })
if (!rules || !rules.tests_green) {
  log('stage M-1 did not end green: stopping before the spectacle')
  return { stopped_at: 'rules', rules }
}
log(`stage M-1 done: ${String(rules.showpiece).slice(0, 200)}`)

const history = []
let notes = ''
let round = 0
let passedRound = 0
while (round < 3) {
  round++
  const newSet = (round % 2 === 1) ? 'Q' : 'P'
  phase('Spectacle')
  const built = await agent(spectaclePrompt(round, newSet, notes), { label: `animator r${round}`, phase: 'Spectacle', schema: SPECTACLE_SCHEMA })
  if (!built) { log(`round ${round}: the animator returned nothing; stopping the loop`); break }
  phase('Jury')
  const votes = (await parallel([1, 2, 3].map(n => () =>
    agent(juryPrompt(built.jury_dir), { label: `viewer r${round}.${n}`, phase: 'Jury', agentType: 'Explore', schema: SCORE })
  ))).filter(Boolean)
  const pick = (v, what) => (newSet === 'P' ? v['p_' + what] : v['q_' + what])
  const pickOld = (v, what) => (newSet === 'P' ? v['q_' + what] : v['p_' + what])
  const mean = arr => arr.length ? arr.reduce((a, b) => a + b, 0) / arr.length : 0
  const understood = votes.filter(v => v.trail_grows_with === 'each new thing she touches without stopping' && (v.trail_seen_in === newSet || v.trail_seen_in === 'both')).length
  const res = {
    round, viewers: votes.length, new_set: newSet,
    new_exciting: mean(votes.map(v => pick(v, 'exciting'))), new_watch: mean(votes.map(v => pick(v, 'watch'))),
    old_exciting: mean(votes.map(v => pickOld(v, 'exciting'))), old_watch: mean(votes.map(v => pickOld(v, 'watch'))),
    min_new: votes.length ? Math.min(...votes.map(v => Math.min(pick(v, 'exciting'), pick(v, 'watch')))) : 0,
    trail_understood: understood,
    animator: { summary: built.summary, weakest: built.weakest, digests_unchanged: built.digests_unchanged, tests_green: built.tests_green, foot_slide: built.largest_planted_foot_slide_m },
    notes: votes.map(v => ({
      new_exciting: pick(v, 'exciting'), new_watch: pick(v, 'watch'), old_exciting: pickOld(v, 'exciting'), old_watch: pickOld(v, 'watch'),
      trail_seen_in_new: v.trail_seen_in === newSet || v.trail_seen_in === 'both', trail_grows_with: v.trail_grows_with, trail_words: v.trail_in_own_words,
      best: v.best_moment, weakest_new: newSet === 'P' ? v.weakest_p : v.weakest_q, one_change: v.one_change, saw: v.what_i_see,
    })),
  }
  history.push(res)
  log(`round ${round}: layer on: exciting ${res.new_exciting.toFixed(1)}, watch ${res.new_watch.toFixed(1)} (off ${res.old_exciting.toFixed(1)} / ${res.old_watch.toFixed(1)}), lowest single score ${res.min_new}, trail understood by ${understood} of ${votes.length}`)
  const passed = votes.length >= 2 && res.new_exciting >= 8 && res.new_watch >= 8 && res.min_new >= 7 && res.new_exciting >= res.old_exciting + 1.5 && understood >= 2
  if (passed) { passedRound = round; log(`round ${round}: the jury's gate of 8 is reached`); break }
  if (round === 3) { log('three rounds used: the gate of 8 was NOT reached; the report says so plainly') }
  notes = JSON.stringify(res.notes).slice(0, 9000)
}
phase('Close')
const close = await agent(closePrompt(rules, history), { label: 'verifier', phase: 'Close', schema: CLOSE_SCHEMA })
return {
  reached_8: passedRound > 0,
  rounds: history.length,
  scores: history.map(h => ({ round: h.round, new_exciting: h.new_exciting, new_watch: h.new_watch, old_exciting: h.old_exciting, old_watch: h.old_watch, min_new: h.min_new, trail_understood: h.trail_understood, viewers: h.viewers })),
  rules,
  history,
  close,
}
