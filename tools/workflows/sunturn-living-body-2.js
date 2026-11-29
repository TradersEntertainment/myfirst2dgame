export const meta = {
  name: 'sunturn-living-body-2',
  description: 'Feel lab pass L2: the living body from 7 to 8 (the idle as acts, arms and pole at a run, the turn in three beats, the stop); three blind viewers score it overall and move by move; two rounds at most',
  phases: [
    { title: 'Build', detail: 'one animator-engineer per round, in the working copy, visual only' },
    { title: 'Jury', detail: 'three blind viewers per round: overall scores as before, plus each of thirteen moves and what holds it back' },
  ],
}

const WT = '/home/user/wt/feel-j'
const BRIEF = 'docs/handoff/briefs/feel_lab_passL2.md'
const MOVES = ['walk', 'run', 'sprint', 'stop', 'turn at a run', 'start from standing', 'about-face at rest', 'standing jump', 'running jump', 'landing from a height', 'idle', 'strike', 'pole plant and spring']

const BUILD_SCHEMA = {
  type: 'object',
  properties: {
    summary: { type: 'string', description: 'what was built or changed this round, in at most 25 lines' },
    jury_dir: { type: 'string', description: 'absolute path of the neutral folder holding exactly eight strips' },
    moves: {
      type: 'array',
      description: 'the thirteen moves, each with its strip (1 to 4) and its first and last cell index as printed in the strip; the same for both figures',
      items: {
        type: 'object',
        properties: { name: { type: 'string' }, strip: { type: 'number' }, first_cell: { type: 'number' }, last_cell: { type: 'number' } },
        required: ['name', 'strip', 'first_cell', 'last_cell'],
      },
    },
    digests_unchanged: { type: 'boolean' },
    tests_green: { type: 'boolean' },
    largest_planted_foot_slide_m: { type: 'number' },
    weakest: { type: 'string', description: 'what you yourself still see as weak' },
  },
  required: ['summary', 'jury_dir', 'moves', 'digests_unchanged', 'tests_green', 'weakest'],
}

const SCORE = {
  type: 'object',
  properties: {
    what_i_see: { type: 'string' },
    p_alive: { type: 'number', description: '1 to 10: how alive does figure P feel' },
    p_watch: { type: 'number', description: '1 to 10: how much do you want to go on watching figure P move' },
    q_alive: { type: 'number' },
    q_watch: { type: 'number' },
    stiffer: { type: 'string', description: 'P or Q: which one moves more stiffly, and what shows it' },
    moves: {
      type: 'array',
      description: 'one entry per move in the list you were given, in that order: how alive each figure is in that move alone, 1 to 10',
      items: {
        type: 'object',
        properties: { name: { type: 'string' }, p: { type: 'number' }, q: { type: 'number' } },
        required: ['name', 'p', 'q'],
      },
    },
    holds_back: {
      type: 'string',
      enum: ['specific moments that look wrong', 'nothing looks wrong, but the drawing is too simple to call it finished', 'the motion is fine, but nothing exciting happens', 'something else'],
      description: 'what most holds the better figure back from a higher overall score',
    },
    holds_back_words: { type: 'string', description: 'the same in your own words, with the strip and cells if it is a moment' },
    best_moment: { type: 'string' },
    weakest_p: { type: 'string', description: 'the weakest moment or body part of P, with the strip and frame' },
    weakest_q: { type: 'string', description: 'the weakest moment or body part of Q, with the strip and frame' },
    one_change: { type: 'string', description: 'the one change that would most raise the better figure' },
  },
  required: ['what_i_see', 'p_alive', 'p_watch', 'q_alive', 'q_watch', 'stiffer', 'moves', 'holds_back', 'holds_back_words', 'weakest_p', 'weakest_q', 'one_change'],
}

function buildPrompt(round, newSet, notes) {
  const oldSet = newSet === 'P' ? 'Q' : 'P'
  const head = round === 1
    ? `ROUND 1 of pass L2: do what the brief directs.`
    : `ROUND ${round} of pass L2: round ${round - 1}'s work is in the working copy (the section "L2" of docs/handoff/reports/feel_lab__L_PROGRESS.md says where it stands). Blind viewers scored it and it did NOT reach 8. Their findings (JSON; "new_alive" and "new_watch" are their overall scores of your body, "moves" their score of each move alone, "holds_back" what kept them from scoring higher) follow. Raise the lowest moves first, then what more than one viewer named:\n${notes}`
  return `You are an animator who is also an engineer, on a 2.5D side-on action game whose logic is portable, natively tested C++ (a thin Unreal shell exists but CANNOT be run on this machine). Working copy: ${WT} (a git worktree). Work ONLY inside it. Never run a state-changing git command (someone else commits your files, including commits named "wip: ..." that appear while you work; they are not yours and not a problem); read-only git is fine. Your brief is the file ${BRIEF} in the working copy: read it first and in full; it names the few other files to read.

${head}

HAND-OVER FOR THE JURY. Make the folder /tmp/mv_l2r${round}/ fresh (delete it first if it exists) and put EXACTLY eight PNG files in it, nothing else: ${newSet}1.png to ${newSet}4.png are the four strips of the body as it is NOW, ${oldSet}1.png to ${oldSet}4.png the same four strips of the body as it was BEFORE pass L (the blocked-pose mannequin: --figure old). Same size, same scale, same inputs, same background; no text in a picture that says which is old or new, nothing in the folder that says it. Each strip at most 3200 pixels wide (wrap a long strip into rows); the small frame index in every cell stays, because the viewers are told which cells hold which move. Open all eight yourself first. Return the folder's path as jury_dir, and as "moves" the thirteen moves of the brief (${MOVES.join('; ')}), each with its strip and its first and last cell index as printed in the strip.`
}

function juryPrompt(dir, moves) {
  const list = moves.map(m => `${m.name}: strip ${m.strip}, cells ${m.first_cell} to ${m.last_cell}`).join('; ')
  return `Look at the eight pictures in the folder ${dir} (read every one with your file-reading tool; they are P1.png to P4.png and Q1.png to Q4.png). Do not look at anything outside that folder. You are a member of the public who plays action and adventure games, asked for an honest opinion; you know nothing about who made these.

Each picture is a strip of consecutive moments of a game figure in motion, read left to right and row by row, 1/30 of a second apart (the long stretch of standing still is sampled more thinly, 1/5 of a second apart; faint ghosts show the frames before). The figure is drawn with simple shapes and carries a long pole. There are two figures, P and Q, doing the same things: strip 1 walks, runs, sprints and stops; strip 2 turns at a run, starts from standing and turns about on the spot; strip 3 jumps from standing, jumps at a run and lands from a height; strip 4 stands idle for ten seconds, then strikes with the pole and plants it to spring upward.

Judge the MOTION and the POSES, not the level of drawing detail. Say first, in a few plain sentences, what you see in each figure. Then score each figure from 1 to 10 on two questions: how ALIVE does it feel (10 = a living person with weight, balance and intention; 1 = a rigid dummy sliding along), and how much would you want to GO ON WATCHING it move (10 = I would watch this run and jump for its own sake; 1 = I would look away). A figure that looks as if it had swallowed a rod, whose posture does not change, cannot score above 4 on alive. Be strict: 8 means you would call it good in a finished game. Say which of the two is stiffer and what shows it.

Then score each of these moves by itself, for each figure, 1 to 10 on how alive it is in that move alone, in this order (the cells are the small numbers printed in the strips): ${list}.

Then say what most holds the better figure back from a higher overall score (choose one of the offered answers, then say it in your own words), the best single moment you saw, the weakest moment or body part of each figure (name the strip and roughly which frame), and the one change that would most raise the better of the two.`
}

const history = []
let notes = ''
let round = 0
let passedRound = 0
while (round < 2) {
  round++
  const newSet = (round % 2 === 1) ? 'P' : 'Q'
  phase('Build')
  const built = await agent(buildPrompt(round, newSet, notes), { label: `animator L2 r${round}`, phase: 'Build', schema: BUILD_SCHEMA })
  if (!built) { log(`round ${round}: the animator returned nothing; stopping the loop`); break }
  const moves = (built.moves && built.moves.length) ? built.moves : MOVES.map(n => ({ name: n, strip: 0, first_cell: 0, last_cell: 0 }))
  phase('Jury')
  const votes = (await parallel([1, 2, 3].map(n => () =>
    agent(juryPrompt(built.jury_dir, moves), { label: `viewer L2 r${round}.${n}`, phase: 'Jury', agentType: 'Explore', schema: SCORE })
  ))).filter(Boolean)
  const pick = (v, what) => (newSet === 'P' ? v['p_' + what] : v['q_' + what])
  const pickOld = (v, what) => (newSet === 'P' ? v['q_' + what] : v['p_' + what])
  const mean = arr => arr.length ? arr.reduce((a, b) => a + b, 0) / arr.length : 0
  const moveMeans = moves.map((m, i) => {
    const vals = votes.map(v => (v.moves && v.moves[i]) ? (newSet === 'P' ? v.moves[i].p : v.moves[i].q) : null).filter(x => typeof x === 'number')
    const olds = votes.map(v => (v.moves && v.moves[i]) ? (newSet === 'P' ? v.moves[i].q : v.moves[i].p) : null).filter(x => typeof x === 'number')
    return { name: m.name, new_mean: Math.round(mean(vals) * 10) / 10, old_mean: Math.round(mean(olds) * 10) / 10, scores: vals }
  })
  const res = {
    round, viewers: votes.length, new_set: newSet,
    new_alive: mean(votes.map(v => pick(v, 'alive'))), new_watch: mean(votes.map(v => pick(v, 'watch'))),
    old_alive: mean(votes.map(v => pickOld(v, 'alive'))), old_watch: mean(votes.map(v => pickOld(v, 'watch'))),
    min_new: votes.length ? Math.min(...votes.map(v => Math.min(pick(v, 'alive'), pick(v, 'watch')))) : 0,
    moves: moveMeans,
    moves_mean: Math.round(mean(moveMeans.map(m => m.new_mean)) * 10) / 10,
    holds_back: votes.map(v => v.holds_back),
    animator: { summary: built.summary, weakest: built.weakest, digests_unchanged: built.digests_unchanged, tests_green: built.tests_green, foot_slide: built.largest_planted_foot_slide_m },
    notes: votes.map(v => ({
      new_alive: pick(v, 'alive'), new_watch: pick(v, 'watch'), old_alive: pickOld(v, 'alive'), old_watch: pickOld(v, 'watch'),
      holds_back: v.holds_back, holds_back_words: v.holds_back_words,
      moves: (v.moves || []).map(m => ({ name: m.name, score: newSet === 'P' ? m.p : m.q })),
      stiffer: v.stiffer, best: v.best_moment, weakest_new: newSet === 'P' ? v.weakest_p : v.weakest_q, one_change: v.one_change, saw: v.what_i_see,
    })),
  }
  history.push(res)
  const low = moveMeans.slice().sort((a, b) => a.new_mean - b.new_mean).slice(0, 3).map(m => `${m.name} ${m.new_mean}`).join(', ')
  log(`round ${round}: alive ${res.new_alive.toFixed(1)}, watch ${res.new_watch.toFixed(1)} (old ${res.old_alive.toFixed(1)} / ${res.old_watch.toFixed(1)}), lowest single score ${res.min_new}; moves mean ${res.moves_mean}, lowest: ${low}; holds back: ${res.holds_back.join(' | ')}`)
  const passed = votes.length >= 2 && res.new_alive >= 8 && res.new_watch >= 8 && res.min_new >= 7 && res.new_alive >= res.old_alive + 1.5
  if (passed) { passedRound = round; log(`round ${round}: the jury's gate of 8 is reached`); break }
  if (round === 2) { log('two rounds used: the gate of 8 was NOT reached') }
  notes = JSON.stringify(res.notes).slice(0, 10000)
}
return {
  reached_8: passedRound > 0,
  rounds: history.length,
  scores: history.map(h => ({ round: h.round, new_alive: h.new_alive, new_watch: h.new_watch, old_alive: h.old_alive, old_watch: h.old_watch, min_new: h.min_new, moves_mean: h.moves_mean, moves: h.moves, holds_back: h.holds_back, viewers: h.viewers })),
  history,
}
