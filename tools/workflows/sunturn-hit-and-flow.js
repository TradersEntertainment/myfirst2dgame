export const meta = {
  name: 'sunturn-hit-and-flow',
  description: 'Feel lab pass N: every hit reads on the thing struck, the first strike has a hook, the ribbon rises in steps, no single-step pops, the vault as three pictures; three blind viewers score it against pass M; two rounds at most; the director closes it himself (tests, gate, PC brief)',
  phases: [
    { title: 'Build', detail: 'one animator-engineer per round, in the working copy, visual only', model: 'opus' },
    { title: 'Jury', detail: 'three blind viewers per round, six strips per version', model: 'opus' },
  ],
}

const WT = '/home/user/wt/feel-j'
const BRIEF = 'docs/handoff/briefs/feel_lab_passN_hit_and_flow.md'

const BUILD_SCHEMA = {
  type: 'object',
  properties: {
    summary: { type: 'string', description: 'what was built or changed this round, in at most 25 lines' },
    jury_dir: { type: 'string', description: 'absolute path of the neutral folder holding exactly twelve strips' },
    digests_unchanged: { type: 'boolean', description: 'all four records replay to their digests with the style on and off' },
    tests_green: { type: 'boolean' },
    pops_after: { type: 'string', description: 'figure-measures\' single-step pops over 6 cm per record after this round (body and cloth), style on and off' },
    largest_planted_foot_slide_m: { type: 'number' },
    weakest: { type: 'string', description: 'what you yourself still see as weak' },
  },
  required: ['summary', 'jury_dir', 'digests_unchanged', 'tests_green', 'pops_after', 'weakest'],
}

const SCORE = {
  type: 'object',
  properties: {
    what_i_see: { type: 'string' },
    p_exciting: { type: 'number', description: '1 to 10: how exciting is version P to watch' },
    p_watch: { type: 'number', description: '1 to 10: how much do you want to go on watching version P' },
    q_exciting: { type: 'number' },
    q_watch: { type: 'number' },
    p_hit: { type: 'number', description: '1 to 10: in version P, does a strike look like a real hit on the thing she strikes' },
    q_hit: { type: 'number' },
    p_first: { type: 'number', description: '1 to 10: version P\'s first passage alone (strips 1 and 5, one jump and one strike): does it leave you wanting to do it yourself' },
    q_first: { type: 'number' },
    builds_in_steps: { type: 'string', enum: ['P', 'Q', 'both', 'neither'], description: 'in which version does the long run (strip 3) rise in steps you can see, rather than one slow stretch' },
    trail_grows_with: { type: 'string', enum: ['time passing', 'how fast she moves', 'each new thing she touches without stopping', 'how high she is', 'cannot tell'], description: 'what makes the glowing trail grow, as far as the pictures tell you' },
    holds_back: {
      type: 'string',
      enum: ['specific moments that look wrong', 'nothing looks wrong, but the drawing is too simple to call it finished', 'the motion is fine, but nothing exciting happens', 'something else'],
      description: 'what most holds the better version back from a higher score',
    },
    holds_back_words: { type: 'string', description: 'the same in your own words, with the strip and frames if it is a moment' },
    best_moment: { type: 'string' },
    weakest_p: { type: 'string', description: 'the weakest moment of P, with the strip and roughly which frame' },
    weakest_q: { type: 'string', description: 'the weakest moment of Q, with the strip and roughly which frame' },
    one_change: { type: 'string', description: 'the one change that would most raise the better version' },
  },
  required: ['what_i_see', 'p_exciting', 'p_watch', 'q_exciting', 'q_watch', 'p_hit', 'q_hit', 'p_first', 'q_first', 'builds_in_steps', 'trail_grows_with', 'holds_back', 'holds_back_words', 'weakest_p', 'weakest_q', 'one_change'],
}

function buildPrompt(round, newSet, notes) {
  const oldSet = newSet === 'P' ? 'Q' : 'P'
  const head = round === 1
    ? `ROUND 1 of pass N: do what the brief directs. FIRST, before you change any file: build the tools as they are (make -C native/demo JOBS=3) and copy native/demo/build/gcc20/feel_tool to /tmp/feel_tool_passM (the "old" version's frames are dumped from that copy).`
    : `ROUND ${round} of pass N: round ${round - 1}'s work is in the working copy (docs/handoff/reports/feel_lab__N_PROGRESS.md says where it stands; /tmp/feel_tool_passM is the old version's tool, if it is gone rebuild it from the commit before your work with read-only git and a scratch folder). Blind viewers scored round ${round - 1} and it did NOT reach 8. Their findings (JSON; "new_*" are their scores of your version: exciting, watch, hit (does a strike look like a real hit), first (the beginner's passage alone); "holds_back" what kept them from scoring higher) follow. Raise the lowest of the four first, then what more than one viewer named:\n${notes}`
  return `You are an animator who is also an engineer, on a 2.5D side-on action game whose logic is portable, natively tested C++ (a thin Unreal shell exists but CANNOT be run on this machine). Working copy: ${WT} (a git worktree). Work ONLY inside it and in /tmp. Never run a state-changing git command (someone else commits your files, including commits named "wip: ..." that appear while you work; they are not yours and not a problem); read-only git is fine. Python with numpy and pillow: /opt/sunturn/venv/bin/python. Your brief is the file ${BRIEF} in the working copy: read it first and in full; it names the few other files to read.

${head}

HAND-OVER FOR THE JURY. Make the folder /tmp/mv_n${round}/ fresh (delete it first if it exists) and put EXACTLY twelve PNG files in it, nothing else: ${newSet}1.png to ${newSet}6.png are the six strips of the game as it is NOW with the breath's style on; ${oldSet}1.png to ${oldSet}6.png the same six strips of pass M as it stood before this pass (style on, frames from /tmp/feel_tool_passM, drawn by the same script). Same steps, same crops, same scale, same background in both; no text in a picture or a file name that says which is old or new. Strips 1 to 4 and the two close strips 5 and 6 are defined in the brief. Each strip at most 3200 pixels wide (wrap into rows); a small frame index in every cell. Open all twelve yourself first: a strip in which the two versions cannot be told apart at a glance is a finding, say so in "weakest".`
}

function juryPrompt(dir) {
  return `Look at the twelve pictures in the folder ${dir} (read every one with your file-reading tool; they are P1.png to P6.png and Q1.png to Q6.png). Do not look at anything outside that folder. You are a member of the public who plays action and adventure games, asked for an honest opinion; you know nothing about who made these.

Each picture is a strip of consecutive moments of a game as the player sees it, read left to right and row by row: a figure drawn with simple shapes, carrying a long pole with a flame at its tip, moving along a street at dusk past lamp posts, bollards, bells and signs, striking them with the pole. There are two versions of the same game, P and Q, showing the same six passages. Strips 1 to 4 are 1/15 of a second apart: strip 1 is one jump with one strike at a lamp; strip 2 is a vault on the pole and a climb from there; strip 3 is a long run of strikes and bounces without stopping; strip 4 is the moment she comes to rest after it. Strips 5 and 6 are close views: strip 5 is the single strike of strip 1 again, 1/60 of a second apart; strip 6 is the vault again, 1/30 of a second apart.

Judge what happens on the screen and how it moves, not the level of drawing detail. Say first, in a few plain sentences, what you see in each version and how they differ. Then score each version from 1 to 10 on four questions. How EXCITING is it to watch (10 = I lean forward, it builds, I want to try it myself; 1 = nothing happens that I care about). How much would you want to GO ON WATCHING (10 = I would watch this for its own sake; 1 = I would look away). Does a strike look like a real HIT on the thing she strikes (10 = I can almost hear it and the thing answers; 1 = the pole passes by and nothing happens). And the FIRST passage alone, strips 1 and 5, one jump and one strike: does it leave you wanting to do it yourself (10 = yes, at once; 1 = nothing to see). Be strict: 8 means you would call it good in a finished game.

Then: in which version does the long run of strip 3 rise in steps you can see, rather than as one slow stretch; what makes the glowing trail grow, as far as the pictures tell you (choose one of the offered answers; "cannot tell" if you are guessing); what most holds the better version back from a higher score (choose one of the offered answers, then say it in your own words); the best single moment you saw; the weakest moment of each version (name the strip and roughly which frame); and the one change that would most raise the better of the two.`
}

const history = []
let notes = ''
let round = 0
let passedRound = 0
while (round < 2) {
  round++
  const newSet = (round % 2 === 1) ? 'Q' : 'P'
  phase('Build')
  const built = await agent(buildPrompt(round, newSet, notes), { label: `animator N r${round}`, phase: 'Build', schema: BUILD_SCHEMA, model: 'opus' })
  if (!built) { log(`round ${round}: the animator returned nothing; stopping the loop`); break }
  phase('Jury')
  const votes = (await parallel([1, 2, 3].map(n => () =>
    agent(juryPrompt(built.jury_dir), { label: `viewer N r${round}.${n}`, phase: 'Jury', agentType: 'Explore', schema: SCORE, model: 'opus' })
  ))).filter(Boolean)
  const nw = newSet === 'P' ? 'p' : 'q'
  const od = newSet === 'P' ? 'q' : 'p'
  const mean = arr => arr.length ? Math.round(arr.reduce((a, b) => a + b, 0) / arr.length * 10) / 10 : 0
  const res = {
    round, viewers: votes.length, new_set: newSet,
    new_exciting: mean(votes.map(v => v[nw + '_exciting'])), new_watch: mean(votes.map(v => v[nw + '_watch'])),
    new_hit: mean(votes.map(v => v[nw + '_hit'])), new_first: mean(votes.map(v => v[nw + '_first'])),
    old_exciting: mean(votes.map(v => v[od + '_exciting'])), old_watch: mean(votes.map(v => v[od + '_watch'])),
    old_hit: mean(votes.map(v => v[od + '_hit'])), old_first: mean(votes.map(v => v[od + '_first'])),
    min_new: votes.length ? Math.min(...votes.map(v => Math.min(v[nw + '_exciting'], v[nw + '_watch']))) : 0,
    steps_seen_in_new: votes.filter(v => v.builds_in_steps === newSet || v.builds_in_steps === 'both').length,
    trail_understood: votes.filter(v => v.trail_grows_with === 'each new thing she touches without stopping').length,
    holds_back: votes.map(v => v.holds_back),
    animator: { summary: built.summary, weakest: built.weakest, digests_unchanged: built.digests_unchanged, tests_green: built.tests_green, pops_after: built.pops_after, foot_slide: built.largest_planted_foot_slide_m },
    notes: votes.map(v => ({
      new_exciting: v[nw + '_exciting'], new_watch: v[nw + '_watch'], new_hit: v[nw + '_hit'], new_first: v[nw + '_first'],
      old_exciting: v[od + '_exciting'], old_watch: v[od + '_watch'], old_hit: v[od + '_hit'], old_first: v[od + '_first'],
      builds_in_steps: v.builds_in_steps === newSet ? 'new' : (v.builds_in_steps === 'both' || v.builds_in_steps === 'neither' ? v.builds_in_steps : 'old'),
      holds_back: v.holds_back, holds_back_words: v.holds_back_words,
      best: v.best_moment, weakest_new: v['weakest_' + nw], one_change: v.one_change, saw: v.what_i_see,
    })),
  }
  history.push(res)
  log(`round ${round}: exciting ${res.new_exciting}, watch ${res.new_watch}, hit ${res.new_hit}, first ${res.new_first} (pass M: ${res.old_exciting} / ${res.old_watch} / ${res.old_hit} / ${res.old_first}); lowest single score ${res.min_new}; steps seen by ${res.steps_seen_in_new} of ${res.viewers}; holds back: ${res.holds_back.join(' | ')}`)
  const passed = votes.length >= 2 && res.new_exciting >= 8 && res.new_watch >= 8 && res.min_new >= 7
  if (passed) { passedRound = round; log(`round ${round}: the jury's gate of 8 is reached`); break }
  if (round === 2) { log('two rounds used: the gate of 8 was NOT reached') }
  notes = JSON.stringify(res.notes).slice(0, 10000)
}
return {
  reached_8: passedRound > 0,
  rounds: history.length,
  scores: history.map(h => ({ round: h.round, new_exciting: h.new_exciting, new_watch: h.new_watch, new_hit: h.new_hit, new_first: h.new_first, old_exciting: h.old_exciting, old_watch: h.old_watch, old_hit: h.old_hit, old_first: h.old_first, min_new: h.min_new, steps_seen_in_new: h.steps_seen_in_new, trail_understood: h.trail_understood, holds_back: h.holds_back, viewers: h.viewers })),
  history,
}
