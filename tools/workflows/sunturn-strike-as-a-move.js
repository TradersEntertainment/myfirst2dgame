export const meta = {
  name: 'sunturn-strike-as-a-move',
  description: 'Feel lab pass O: the strike authored as a move (snap, contact, recoil, carry), the struck thing answers on the contact step, the first strike shows the flame being taken, the landing that ends a breath, the vault plant with a bowed pole; three blind viewers score it against pass N on time-true strips; two rounds at most; the director closes it himself (tests, gate, PC brief)',
  phases: [
    { title: 'Animate', detail: 'one animator-engineer on the lab figure and the breath layer', model: 'opus' },
    { title: 'Jury', detail: 'three blind viewers on unlabelled strips', model: 'opus' },
  ],
}

const WT = '/home/user/wt/feel-j'
const BRIEF = WT + '/docs/handoff/briefs/feel_lab_passO_strike_as_a_move.md'

const ANIM_SCHEMA = {
  type: 'object',
  properties: {
    summary: { type: 'string', description: 'what was built this round, item by item of the brief, in plain sentences' },
    jury_dir: { type: 'string', description: 'the folder with the sixteen PNGs for the jury' },
    digests_unchanged: { type: 'boolean' },
    tests_green: { type: 'boolean' },
    pops_after: { type: 'string' },
    largest_planted_foot_slide_m: { type: 'number' },
    rule_numbers_in_the_way: { type: 'string', description: 'any number of the rule you think holds a picture back, with the steps that show it; empty if none' },
    lamp_hours_on_the_long_line: { type: 'string', description: 'the hours the showpiece passes and whether the ribbon shows more than one colour' },
    weakest: { type: 'string' },
  },
  required: ['summary', 'jury_dir', 'digests_unchanged', 'tests_green', 'weakest'],
}

const VIEW_SCHEMA = {
  type: 'object',
  properties: {
    saw: { type: 'string', description: 'what you saw in the two versions, in your own words' },
    new_exciting: { type: 'number' }, new_watch: { type: 'number' }, new_hit: { type: 'number' },
    new_first: { type: 'number' }, new_landing: { type: 'number' },
    old_exciting: { type: 'number' }, old_watch: { type: 'number' }, old_hit: { type: 'number' },
    old_first: { type: 'number' }, old_landing: { type: 'number' },
    took: { type: 'string', description: 'in the close strip of the first hit (strip 5) of the version you scored higher: what passes between the lamp and her pole, in your own words' },
    chain_reads_as: { type: 'string', enum: ['one hit prepares the next', 'separate hits in a row', 'I cannot tell the hits apart'] },
    holds_back: { type: 'string', enum: ['nothing, it is there', 'specific moments that look wrong', 'the drawing is too simple', 'it repeats', 'too much light and effects', 'I cannot follow what happens'] },
    holds_back_words: { type: 'string' },
    best: { type: 'string' },
    weakest_new: { type: 'string' },
    one_change: { type: 'string' },
  },
  required: ['saw', 'new_exciting', 'new_watch', 'new_hit', 'new_first', 'new_landing', 'old_exciting', 'old_watch', 'old_hit', 'old_first', 'old_landing', 'took', 'chain_reads_as', 'holds_back', 'holds_back_words', 'best', 'weakest_new', 'one_change'],
}

function animatorPrompt(round, newSet, oldSet, juryWords) {
  const dir = `/tmp/mv_o${round}`
  let p = `You are the animator-engineer of pass O of the feel lab of a side-view action game (an Unreal C++ project whose logic is portable C++ tested natively on Linux; Unreal cannot run here). Your working copy is ${WT}: work only there, never run a state-changing git command (no add, commit, checkout, stash, reset), at most 2 build jobs (JOBS=2): this machine has 4 cores and a second pass (a technical artist rendering backgrounds in /home/user/wt/east) works beside you; do not touch that folder. Run anything that may take more than five minutes in the background and wait for it; a slow test is not a failed test.\n\n`
  p += `Your brief is ${BRIEF}. Read it whole before anything else; it is binding, and its order of work is the order of work. It names what to read next. Open the picture it names (previews/feel_lab/hit/new_5.jpg) before you write a line.\n\n`
  if (round === 1) {
    p += `This is round 1. Before you change anything, build and copy native/demo/build/gcc20/feel_tool to /tmp/feel_tool_passN (the jury's "old" version).\n\n`
  } else {
    p += `This is round 2. Round 1's jury did not give 8. Their words, viewer by viewer:\n${juryWords}\n\nWork on what they named, in the brief's terms; do not start over. Then the brief's items that round 1 left. If /home/user/myfirst2dgame/docs/handoff/pc_runs/2026-11-29/feel_lab_roundN/REPORT.md exists now, read its section on the look and open its stills first (read-only), and make your drafts agree with the engine where they differ.\n\n`
  }
  p += `How you work: you cannot see motion, only pictures you draw. So for every key of every move, draw it large and look at it (native/demo/draw_breath.py; add what you need to it), then every 2nd step through the move, before you call it built. A pose you have not looked at is not built. Author poses as poses of her whole body (the brief says why offsets over the jump's tuck failed).\n\n`
  p += `Hand-over for the jury: the folder ${dir}/ with sixteen PNGs and nothing else: ${newSet}1.png to ${newSet}8.png are the version as it stands when you finish, ${oldSet}1.png to ${oldSet}8.png are the old version (drawn from /tmp/feel_tool_passN with your new drawing script: the same steps, crops and scale; style on in both). No text in a picture except the small cell index and the "×n" mark of a held cell. Open all sixteen before you hand over.\n\n`
  p += `Keep ${WT}/docs/handoff/reports/feel_lab__O_PROGRESS.md current after every step (what is built, what is checked, what is weak), so that a successor could go on from it if you stopped.\n\n`
  p += `Before you finish the round: make -C native/demo test JOBS=2 green in five configurations, bash native/mock_compile.sh green, the four records' digests unchanged under both styles. Your final message is the structured result; write it in plain complete sentences.`
  return p
}

function viewerPrompt(round, newSet, oldSet) {
  const dir = `/tmp/mv_o${round}`
  return `You are an ordinary person who likes action games and is hard to impress. Nobody will be offended by a low score; a kind score helps no one.\n\n` +
    `In the folder ${dir}/ there are sixteen pictures: P1.png to P8.png and Q1.png to Q8.png. P and Q are two versions of the same short play of a side-view game: a woman with a long pole that carries a flame runs, jumps and strikes street lamps, posts, bells and signs. You are not told which version is newer. Read ONLY these sixteen pictures; open every one of them (use the Read tool on each file); do not look at anything else on this machine.\n\n` +
    `How to read a picture: it is a strip of small frames in time order, left to right and row by row, with a small number in each frame. Strips 1 to 4 show the play at the game's own size, one frame every fifteenth of a second. Strips 5 to 8 are close-ups at twice the size with frames much closer in time (5: her first single strike on a lamp; 6: a pole vault; 7: several strikes in a row in the air; 8: her landing after a long run of strikes). A small mark "×n" on a frame means the picture stood still for n frames there: in the moving game that is a short freeze on the hit, a fraction of a second. Strip k of P and strip k of Q show the same moments.\n\n` +
    `Compare the two versions strip by strip. Then score EACH version from 0 to 10 (10 = as good as the best action game you know; 5 = dull but readable):\n` +
    `- exciting: how exciting is the play to look at;\n- watch: how much do you want to go on watching;\n- hit: does a strike look like a blow that lands (her body, the pole, the thing struck);\n- first: the first single strike alone (strips 1 and 5);\n- landing: the end of the long run (strips 4 and 8).\n` +
    `In your result, "new_*" means the version you find better overall and "old_*" the other one: say in "saw" which letter you took as the better one and why.\n\n` +
    `Also answer: what passes between the lamp and her pole in strip 5 (took); whether in strip 7 one hit prepares the next or they are separate hits in a row (chain_reads_as); what holds the better version back from a 9 (holds_back and your own words); its best moment and its weakest moment (name strip and frames); and the one change you would ask for first.`
}

const history = []
const scores = []
let reached = false
let juryWords = ''

for (let round = 1; round <= 2 && !reached; round++) {
  const newSet = round === 1 ? 'Q' : 'P'
  const oldSet = round === 1 ? 'P' : 'Q'
  phase('Animate')
  const anim = await agent(animatorPrompt(round, newSet, oldSet, juryWords), {
    label: `animator round ${round}`, phase: 'Animate', model: 'opus', schema: ANIM_SCHEMA,
  })
  if (!anim) { log(`round ${round}: the animator returned nothing`); break }
  log(`round ${round}: animator done (tests ${anim.tests_green}, digests ${anim.digests_unchanged})`)

  phase('Jury')
  const votes = (await parallel([1, 2, 3].map(i => () => agent(viewerPrompt(round, newSet, oldSet), {
    label: `viewer ${i} round ${round}`, phase: 'Jury', model: 'opus', agentType: 'Explore', schema: VIEW_SCHEMA,
  })))).filter(Boolean)
  const mean = k => votes.length ? Math.round(10 * votes.reduce((s, v) => s + (v[k] || 0), 0) / votes.length) / 10 : 0
  const minNew = votes.length ? Math.min(...votes.map(v => Math.min(v.new_exciting, v.new_watch))) : 0
  const s = {
    round, viewers: votes.length, new_set: newSet,
    new_exciting: mean('new_exciting'), new_watch: mean('new_watch'), new_hit: mean('new_hit'),
    new_first: mean('new_first'), new_landing: mean('new_landing'),
    old_exciting: mean('old_exciting'), old_watch: mean('old_watch'), old_hit: mean('old_hit'),
    old_first: mean('old_first'), old_landing: mean('old_landing'),
    min_new: minNew,
    chain_prepares: votes.filter(v => v.chain_reads_as === 'one hit prepares the next').length,
    holds_back: votes.map(v => v.holds_back),
  }
  scores.push(s)
  history.push({ ...s, animator: anim, notes: votes })
  reached = votes.length === 3 && s.new_exciting >= 8 && s.new_watch >= 8 && minNew >= 7
  log(`round ${round}: exciting ${s.new_exciting}, watch ${s.new_watch}, hit ${s.new_hit}, first ${s.new_first}, landing ${s.new_landing} (old ${s.old_exciting} / ${s.old_watch}); lowest ${minNew}; reached 8: ${reached}`)
  juryWords = votes.map((v, i) => `Viewer ${i + 1} (exciting ${v.new_exciting}, watch ${v.new_watch}, hit ${v.new_hit}, first ${v.new_first}, landing ${v.new_landing}; took the better version to be the one they describe): saw: ${v.saw}\n  what passes between lamp and pole: ${v.took}\n  the chain reads as: ${v.chain_reads_as}\n  holds back: ${v.holds_back}: ${v.holds_back_words}\n  best: ${v.best}\n  weakest: ${v.weakest_new}\n  one change: ${v.one_change}`).join('\n')
}

return { reached_8: reached, rounds: scores.length, scores, history }
