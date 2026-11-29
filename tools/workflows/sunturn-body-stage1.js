export const meta = {
  name: 'sunturn-body-stage1',
  description: 'The heroine\'s body, stage 1 (portable half): the lab\'s figure takes the generated figure\'s measures, the solve gets its C++ twin, the coat gets bones and springs, the drafts show her body in the game\'s frame; then an animator authors every pose for this body; three blind viewers score it against the capsule figure; two rounds at most; the director closes it himself (gate, merge)',
  phases: [
    { title: 'Foundations', detail: 'one engineer: frames, measures, the C++ solve, the coat\'s bones and springs, drafts with her body', model: 'opus' },
    { title: 'Motion', detail: 'one animator-engineer: every pose authored for this body, hands, gaze, the coat', model: 'opus' },
    { title: 'Jury', detail: 'three blind viewers on unlabelled strips', model: 'opus' },
  ],
}

const WT = '/home/user/wt/feel-j'
const BRIEF = WT + '/docs/handoff/briefs/body_stage1_measures_and_bones.md'

const FOUND_SCHEMA = {
  type: 'object',
  properties: {
    summary: { type: 'string', description: 'what was built, item by item (1 to 5 of the brief), in plain sentences' },
    measures: { type: 'string', description: 'the figure\'s measures before and after, and the solve\'s pelvis lowering and reach shortfalls before and after' },
    skirt: { type: 'string', description: 'how skirt was told from trouser, how many vertices were re-weighted, what the weights picture shows' },
    strips_dir: { type: 'string', description: 'the folder with the eight strips of her body as they come out before the animator' },
    seen_in_strips: { type: 'string', description: 'what you saw in them, fault by fault, with strip and cell' },
    how_to_draw: { type: 'string', description: 'the exact commands that draw one strip and all eight with her body, and how long they take' },
    digests_unchanged: { type: 'boolean' },
    tests_green: { type: 'boolean' },
    mock_green: { type: 'boolean' },
    not_built: { type: 'string', description: 'every item not built or only partly, with the reason; empty if none' },
  },
  required: ['summary', 'measures', 'skirt', 'strips_dir', 'seen_in_strips', 'how_to_draw', 'digests_unchanged', 'tests_green', 'mock_green', 'not_built'],
}

const ANIM_SCHEMA = {
  type: 'object',
  properties: {
    summary: { type: 'string', description: 'what was authored this round, move by move, in plain sentences' },
    jury_dir: { type: 'string', description: 'the folder with the sixteen PNGs for the jury' },
    digests_unchanged: { type: 'boolean' },
    tests_green: { type: 'boolean' },
    mock_green: { type: 'boolean' },
    pops_after: { type: 'string' },
    largest_planted_foot_slide_m: { type: 'number' },
    coat: { type: 'string', description: 'what the coat does at a walk, a run, in the air and at the kneel, and what stops it from being better' },
    cannot_with_this_mesh: { type: 'string', description: 'what the generated mesh itself prevents (fingers, skirt, hair), with the strip that shows it; empty if nothing' },
    weakest: { type: 'string' },
  },
  required: ['summary', 'jury_dir', 'digests_unchanged', 'tests_green', 'mock_green', 'coat', 'cannot_with_this_mesh', 'weakest'],
}

const VIEW_SCHEMA = {
  type: 'object',
  properties: {
    saw: { type: 'string', description: 'what you saw in the two versions, in your own words, and which letter you took as the better one' },
    new_exciting: { type: 'number' }, new_watch: { type: 'number' }, new_hit: { type: 'number' },
    new_figure: { type: 'number' }, new_landing: { type: 'number' },
    old_exciting: { type: 'number' }, old_watch: { type: 'number' }, old_hit: { type: 'number' },
    old_figure: { type: 'number' }, old_landing: { type: 'number' },
    she_is: { type: 'string', description: 'who is the woman in the version with the more detailed figure: age, what she wears, what kind of person, in one or two sentences' },
    body_reads_as: { type: 'string', enum: ['a person moving', 'a person, but stiff in places', 'a doll being posed', 'broken in places'] },
    coat_reads_as: { type: 'string', enum: ['cloth that moves with her', 'cloth, but stiff', 'a hard shell', 'I did not notice a coat'] },
    wrong_moments: { type: 'array', items: { type: 'string' }, description: 'every moment where her body, hands, legs, coat or the pole look wrong: strip, frames, what is wrong' },
    holds_back: { type: 'string', enum: ['nothing, it is there', 'specific moments that look wrong', 'the figure is too simple or stiff', 'it repeats', 'too much light and effects', 'I cannot follow what happens'] },
    holds_back_words: { type: 'string' },
    best: { type: 'string' },
    one_change: { type: 'string' },
  },
  required: ['saw', 'new_exciting', 'new_watch', 'new_hit', 'new_figure', 'new_landing', 'old_exciting', 'old_watch', 'old_hit', 'old_figure', 'old_landing', 'she_is', 'body_reads_as', 'coat_reads_as', 'wrong_moments', 'holds_back', 'holds_back_words', 'best', 'one_change'],
}

const COMMON = `The project is a side-view action game: an Unreal C++ project whose logic lives in portable C++ tested natively on Linux; Unreal cannot run here. The working copy is ${WT}: work only there, never run a state-changing git command (no add, commit, checkout, stash, reset). This machine has 4 cores and another pass works beside you in /home/user/wt/east (do not touch it, nor /home/user/myfirst2dgame): at most 2 build jobs (JOBS=2), builds, tests and every Blender command under \`nice -n 10\`, Blender with at most 2 threads and one render at a time, anything that may take more than five minutes in the background (then wait for it); a slow test is not a failed test. The python is /opt/sunturn/venv/bin/python (bpy, numpy, pillow, scipy).`

function foundationsPrompt() {
  return `You are the engineer who lays the foundations of the heroine's body. ${COMMON}\n\n` +
    `Your brief is ${BRIEF}. Read it whole before anything else; it is binding. Then read the study it names (docs/handoff/reports/body__wear_study.md) whole and open the three pictures it names. Your part is "Foundations", items 1 to 5, in that order. The animator who comes after you depends on item 5 above all: when you finish, one command must draw any of the eight strips with her posed body in the game's frame, driven by the C++ dump.\n\n` +
    `Before you change anything: build the lab's tool and copy native/demo/build/gcc20/feel_tool to /tmp/feel_tool_passO (the jury's "old" version, the capsule figure).\n\n` +
    `Keep ${WT}/docs/handoff/reports/body__stage1_PROGRESS.md current after every step, so that a successor could go on from it if you stopped: above all the exact commands for the dump, the sprites and the strips. If an item cannot be built as written, say so with the evidence and build the nearest honest thing; never claim something you did not run; open every picture you produce.\n\n` +
    `Before you finish: make -C native/demo test JOBS=2 green in five configurations, bash native/mock_compile.sh green, the four records' digests unchanged under both styles of the breath's layer. Draw the eight strips with her body as they come out now into previews/character/body/stage1_raw/ and look at each. Your final message is the structured result, in plain complete sentences.`
}

function animatorPrompt(round, newSet, oldSet, found, juryWords) {
  const dir = `/tmp/body_j${round}`
  let p = `You are the animator-engineer who puts the game's motion on the heroine's generated body. ${COMMON}\n\n` +
    `Your brief is ${BRIEF}. Read it whole before anything else; it is binding. Your part is "The motion on her body", items 6 to 8. Read ${WT}/docs/handoff/reports/body__stage1_PROGRESS.md (the log of everyone before you: it holds the commands that draw a strip with her body) and the study the brief names.\n\n`
  if (round === 1) {
    p += `This is round 1. The engineer before you built the foundations. In his words: how to draw: ${found.how_to_draw}\nWhat he saw in the raw strips: ${found.seen_in_strips}\nNot built: ${found.not_built || 'nothing'}\n\n`
  } else {
    p += `This is round 2. Round 1's jury did not give 8. Their words, viewer by viewer:\n${juryWords}\n\nWork on what they named, in the brief's terms; do not start over.\n\n`
  }
  p += `How you work: you cannot see motion, only pictures you draw. For every key of every move draw her body large and look at it, then every 2nd step through the move, before you call it built. A pose you have not looked at on HER body is not built. Author poses as poses of her whole body.\n\n` +
    `Hand-over for the jury: the folder ${dir}/ with sixteen PNGs and nothing else: ${newSet}1.png to ${newSet}8.png are her body as it stands when you finish (the eight strips of the brief), ${oldSet}1.png to ${oldSet}8.png are the capsule figure of today (drawn from /tmp/feel_tool_passO with the same drawing script: the same steps, crops and scale; the breath's style on in both). No text in a picture except the small cell index and the "×n" mark of a held cell. Open all sixteen before you hand over. Copy her eight also to previews/character/body/stage1/ as JPG.\n\n` +
    `Keep the PROGRESS file current after every step. Before you finish the round: make -C native/demo test JOBS=2 green in five configurations, bash native/mock_compile.sh green, the four records' digests unchanged under both styles; write or update docs/handoff/reports/body__stage1_final.md as the brief says. Your final message is the structured result, in plain complete sentences.`
  return p
}

function viewerPrompt(round) {
  const dir = `/tmp/body_j${round}`
  return `You are an ordinary person who likes action games and films and is hard to impress. Nobody will be offended by a low score; a kind score helps no one.\n\n` +
    `In the folder ${dir}/ there are sixteen pictures: P1.png to P8.png and Q1.png to Q8.png. P and Q are two versions of the same short play of a side-view game: a woman with a long pole that carries a flame runs, jumps and strikes street lamps, posts, bells and signs. In one version her figure is drawn more simply than in the other. Read ONLY these sixteen pictures; open every one of them (use the Read tool on each file); do not look at anything else on this machine.\n\n` +
    `How to read a picture: it is a strip of small frames in time order, left to right and row by row, with a small number in each frame. Strips 1 to 4 show the play at the game's own size, one frame every fifteenth of a second. Strips 5 to 8 are close-ups at twice the size with frames much closer in time (5: her first single strike on a lamp; 6: a pole vault; 7: several strikes in a row in the air; 8: her landing after a long run of strikes). A small mark "×n" on a frame means the picture stood still for n frames there: in the moving game that is a short freeze on the hit. Strip k of P and strip k of Q show the same moments. The thin pale posts, pale boards and pale blocks are stand-ins that will be replaced: do not judge them. Judge her and what she does.\n\n` +
    `Compare the two versions strip by strip. Then score EACH version from 0 to 10 (10 = as good as the best action game you know; 5 = dull but readable):\n` +
    `- exciting: how exciting is the play to look at;\n- watch: how much do you want to go on watching;\n- hit: does a strike look like a blow that lands;\n- figure: how good is she to look at: her body, her clothes, how she holds herself and the pole;\n- landing: the end of the long run (strips 4 and 8).\n` +
    `In your result, "new_*" means the version you find better overall and "old_*" the other one: say in "saw" which letter you took as the better one and why.\n\n` +
    `Also answer, for the version with the more detailed figure: who she is (she_is); whether her body reads as a person moving (body_reads_as); how her coat reads (coat_reads_as); every moment where her body, hands, legs, coat or the pole look wrong, with strip and frames (wrong_moments); what holds the better version back from a 9 (holds_back and your own words); its best moment; and the one change you would ask for first.`
}

phase('Foundations')
const found = await agent(foundationsPrompt(), { label: 'engineer: foundations', phase: 'Foundations', model: 'opus', schema: FOUND_SCHEMA })
if (!found) { log('the engineer returned nothing'); return { built: false } }
log(`foundations done: tests ${found.tests_green}, mock ${found.mock_green}, digests ${found.digests_unchanged}; not built: ${found.not_built || 'nothing'}`)

const history = []
const scores = []
let reached = false
let juryWords = ''

for (let round = 1; round <= 2 && !reached; round++) {
  const newSet = round === 1 ? 'Q' : 'P'
  const oldSet = round === 1 ? 'P' : 'Q'
  phase('Motion')
  const anim = await agent(animatorPrompt(round, newSet, oldSet, found, juryWords), {
    label: `animator round ${round}`, phase: 'Motion', model: 'opus', schema: ANIM_SCHEMA,
  })
  if (!anim) { log(`round ${round}: the animator returned nothing`); break }
  log(`round ${round}: animator done (tests ${anim.tests_green}, digests ${anim.digests_unchanged})`)

  phase('Jury')
  const votes = (await parallel([1, 2, 3].map(i => () => agent(viewerPrompt(round), {
    label: `viewer ${i} round ${round}`, phase: 'Jury', model: 'opus', agentType: 'Explore', schema: VIEW_SCHEMA,
  })))).filter(Boolean)
  const mean = k => votes.length ? Math.round(10 * votes.reduce((s, v) => s + (v[k] || 0), 0) / votes.length) / 10 : 0
  const minNew = votes.length ? Math.min(...votes.map(v => Math.min(v.new_exciting, v.new_watch))) : 0
  const s = {
    round, viewers: votes.length, body_set: newSet,
    new_exciting: mean('new_exciting'), new_watch: mean('new_watch'), new_hit: mean('new_hit'),
    new_figure: mean('new_figure'), new_landing: mean('new_landing'),
    old_exciting: mean('old_exciting'), old_watch: mean('old_watch'), old_hit: mean('old_hit'),
    old_figure: mean('old_figure'), old_landing: mean('old_landing'),
    min_new: minNew,
    body_reads_as: votes.map(v => v.body_reads_as), coat_reads_as: votes.map(v => v.coat_reads_as),
    holds_back: votes.map(v => v.holds_back),
  }
  scores.push(s)
  history.push({ ...s, animator: anim, notes: votes })
  reached = votes.length === 3 && s.new_exciting >= 8 && s.new_watch >= 8 && minNew >= 7
  log(`round ${round}: exciting ${s.new_exciting}, watch ${s.new_watch}, hit ${s.new_hit}, figure ${s.new_figure}, landing ${s.new_landing} (the other version ${s.old_exciting} / ${s.old_watch}); lowest ${minNew}; reached 8: ${reached}`)
  juryWords = votes.map((v, i) => `Viewer ${i + 1} (exciting ${v.new_exciting}, watch ${v.new_watch}, hit ${v.new_hit}, figure ${v.new_figure}, landing ${v.new_landing}): saw: ${v.saw}\n  she is: ${v.she_is}\n  her body reads as: ${v.body_reads_as}; her coat: ${v.coat_reads_as}\n  wrong moments: ${(v.wrong_moments || []).join(' | ')}\n  holds back: ${v.holds_back}: ${v.holds_back_words}\n  best: ${v.best}\n  one change: ${v.one_change}`).join('\n')
}

return { built: true, reached_8: reached, rounds: scores.length, scores, foundations: found, history }
