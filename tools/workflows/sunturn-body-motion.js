export const meta = {
  name: 'sunturn-body-motion',
  description: 'The heroine\'s body, stage 1, second half: every pose of the game\'s motion authored for the generated figure the owner chose (her measures in the lab, hands, gaze, coat and hair), drafts in the game\'s frame; three blind viewers score her against the capsule figure; two rounds at most; the director closes it himself (gate, merge)',
  phases: [
    { title: 'Motion', detail: 'one animator-engineer: every pose authored for this body, hands, gaze, the coat and the hair', model: 'opus' },
    { title: 'Jury', detail: 'three blind viewers on unlabelled strips', model: 'opus' },
  ],
}

// args: { wt: '/home/user/wt/feel-j', tag: 'r3_b', rest: 'pipeline/body/rest_r3_b.json', who: 'one sentence on the figure the owner chose' }
const WT = (args && args.wt) || '/home/user/wt/feel-j'
const TAG = (args && args.tag) || 'h1'
const REST = (args && args.rest) || `pipeline/body/rest_${TAG}.json`
const WHO = (args && args.who) || 'the generated figure the owner chose'
const BRIEF = WT + '/docs/handoff/briefs/body_stage1_measures_and_bones.md'
const EXTRA = (args && args.extra) || ''

const ANIM_SCHEMA = {
  type: 'object',
  properties: {
    summary: { type: 'string', description: 'what was authored this round, move by move, in plain sentences' },
    jury_dir: { type: 'string', description: 'the folder with the sixteen PNGs for the jury' },
    digests_unchanged: { type: 'boolean' },
    tests_green: { type: 'boolean' },
    mock_green: { type: 'boolean' },
    pops_after: { type: 'string', description: 'the pops counts with her measures against the ceilings, record by record' },
    largest_planted_foot_slide_m: { type: 'number' },
    coat_and_hair: { type: 'string', description: 'what her clothes and her hair do at a walk, a run, in the air and at the kneel, and what stops them from being better' },
    cannot_with_this_mesh: { type: 'string', description: 'what the generated mesh itself prevents (fingers, skirt, hair), with the strip that shows it; empty if nothing' },
    weakest: { type: 'string' },
  },
  required: ['summary', 'jury_dir', 'digests_unchanged', 'tests_green', 'mock_green', 'pops_after', 'coat_and_hair', 'cannot_with_this_mesh', 'weakest'],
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
    clothes_read_as: { type: 'string', enum: ['cloth and hair that move with her', 'they move, but stiffly', 'a hard shell', 'I did not notice them'] },
    reads_at_game_size: { type: 'string', enum: ['clearly, in every strip', 'mostly, lost in dark places', 'hard to see'] },
    wrong_moments: { type: 'array', items: { type: 'string' }, description: 'every moment where her body, hands, legs, clothes, hair or the pole look wrong: strip, frames, what is wrong' },
    holds_back: { type: 'string', enum: ['nothing, it is there', 'specific moments that look wrong', 'the figure is too simple or stiff', 'it repeats', 'too much light and effects', 'I cannot follow what happens'] },
    holds_back_words: { type: 'string' },
    best: { type: 'string' },
    one_change: { type: 'string' },
  },
  required: ['saw', 'new_exciting', 'new_watch', 'new_hit', 'new_figure', 'new_landing', 'old_exciting', 'old_watch', 'old_hit', 'old_figure', 'old_landing', 'she_is', 'body_reads_as', 'clothes_read_as', 'reads_at_game_size', 'wrong_moments', 'holds_back', 'holds_back_words', 'best', 'one_change'],
}

const COMMON = `The project is a side-view action game: an Unreal C++ project whose logic lives in portable C++ tested natively on Linux; Unreal cannot run here. The working copy is ${WT}: work only there, never run a state-changing git command (no add, commit, checkout, stash, reset). This machine has 4 cores: at most 2 build jobs (JOBS=2), builds, tests and every Blender command under \`nice -n 10\`, Blender with at most 2 threads and one render at a time, anything that may take more than five minutes in the background (then wait for it); a slow test is not a failed test. The python is /opt/sunturn/venv/bin/python (bpy, numpy, pillow, scipy). Do not touch /home/user/myfirst2dgame or any other folder under /home/user/wt.`

function animatorPrompt(round, newSet, oldSet, juryWords) {
  const dir = `/tmp/body_m${round}`
  let p = `You are the animator-engineer who puts the game's motion on the heroine's generated body. ${COMMON}\n\n` +
    `The heroine is ${WHO} (tag \`${TAG}\`, rest file ${REST}). Your brief is ${BRIEF}: read it whole; your part is "The motion on her body", items 6 to 8; where it says "her coat" read "her clothes and her hair, whatever this figure wears" (a figure with a short jacket has no skirt to bell; her long hair is then the line that moves). Read ${WT}/docs/handoff/reports/body__stage1_PROGRESS.md whole (the log of the engineers before you: it holds the exact commands that pose her and draw a strip with her body in the game's frame, and the recipe by which this figure was brought in) and docs/handoff/reports/body__wear_study.md (what breaks when the motion meets a real body).\n\n`
  if (round === 1) {
    if (EXTRA) p += `What the director saw when this figure was first put on the motion, and what he asks beyond the brief:\n${EXTRA}\n\n`
    p += `This is round 1. Before you change anything: check that /tmp/feel_tool_passO exists (the capsule figure's tool, the jury's "old" version); if it does not, build the lab's tool from the untouched working copy and copy it there. Then draw strip 5 and strip 2 with her body as they come out now, open them, and write what you see in the progress file before you plan. Known from the test body: the free hand is a flat open paddle at contacts and at her mouth in the recoil; in the catch she reaches forward with both arms and her knee reaches the stone late; in the air a skirt stands out as a flat tray; at the game's size a dark figure is lost on the dusk backdrop (the body's light needs a cool rim so that she reads); with a generated figure's measures the pops counts exceed their ceilings.\n\n`
  } else {
    p += `This is round 2. Round 1's jury did not give 8. Their words, viewer by viewer:\n${juryWords}\n\nWork on what they named, in the brief's terms; do not start over.\n\n`
  }
  p += `How you work: you cannot see motion, only pictures you draw. For every key of every move draw her body large and look at it, then every 2nd step through the move, before you call it built. A pose you have not looked at on HER body is not built. Author poses as poses of her whole body. She must read at the game's size in every strip: if she is lost against the backdrop, that is yours to repair in the light of the body's sprite (a rim, a fill), never by changing her clothes' colours.\n\n` +
    `What does not move: the rule, the records and their four digests; the planted foot's slide stays zero; with her measures in the lab the pops counts must come down to the ceilings (repair the motion, never the ceiling); with the default measures (the capsule figure the game still shows) everything must stay as it is today. Not yours: the Unreal shell, st_feel_lab's strip and kit data, pipeline/playkit, pipeline/cozykit, Sunturn/Content/Python.\n\n` +
    `Hand-over for the jury: the folder ${dir}/ with sixteen PNGs and nothing else: ${newSet}1.png to ${newSet}8.png are her body as it stands when you finish (the eight strips: the same steps, crops and scale as the capsule strips), ${oldSet}1.png to ${oldSet}8.png are the capsule figure of today (drawn from /tmp/feel_tool_passO with the same drawing script; the breath's style on in both). No text in a picture except the small cell index and the "×n" mark of a held cell. Open all sixteen before you hand over. Copy her eight also to previews/character/body/${TAG}/ as JPG.\n\n` +
    `Keep the PROGRESS file current after every step. Before you finish the round: make -C native/demo test JOBS=2 green in five configurations, bash native/mock_compile.sh green, the four records' digests unchanged under both styles; write or update docs/handoff/reports/body__stage1_final.md as the brief says. Your final message is the structured result, in plain complete sentences.`
  return p
}

function viewerPrompt(round) {
  const dir = `/tmp/body_m${round}`
  return `You are an ordinary person who likes action games and films and is hard to impress. Nobody will be offended by a low score; a kind score helps no one.\n\n` +
    `In the folder ${dir}/ there are sixteen pictures: P1.png to P8.png and Q1.png to Q8.png. P and Q are two versions of the same short play of a side-view game: a woman with a long pole that carries a flame runs, jumps and strikes street lamps, posts, bells and signs. In one version her figure is drawn more simply than in the other. Read ONLY these sixteen pictures; open every one of them (use the Read tool on each file); do not look at anything else on this machine.\n\n` +
    `How to read a picture: it is a strip of small frames in time order, left to right and row by row, with a small number in each frame. Strips 1 to 4 show the play at the game's own size, one frame every fifteenth of a second. Strips 5 to 8 are close-ups at twice the size with frames much closer in time (5: her first single strike on a lamp; 6: a pole vault; 7: several strikes in a row in the air; 8: her landing after a long run of strikes). A small mark "×n" on a frame means the picture stood still for n frames there: in the moving game that is a short freeze on the hit. Strip k of P and strip k of Q show the same moments. Judge her and what she does, not the street.\n\n` +
    `Compare the two versions strip by strip. Then score EACH version from 0 to 10 (10 = as good as the best action game you know; 5 = dull but readable):\n` +
    `- exciting: how exciting is the play to look at;\n- watch: how much do you want to go on watching;\n- hit: does a strike look like a blow that lands;\n- figure: how good is she to look at: her body, her clothes, how she holds herself and the pole;\n- landing: the end of the long run (strips 4 and 8).\n` +
    `In your result, "new_*" means the version you find better overall and "old_*" the other one: say in "saw" which letter you took as the better one and why.\n\n` +
    `Also answer, for the version with the more detailed figure: who she is (she_is); whether her body reads as a person moving (body_reads_as); how her clothes and hair read (clothes_read_as); whether you can see her clearly at the game's size (reads_at_game_size); every moment where her body, hands, legs, clothes, hair or the pole look wrong, with strip and frames (wrong_moments); what holds the better version back from a 9 (holds_back and your own words); its best moment; and the one change you would ask for first.`
}

const history = []
const scores = []
let reached = false
let juryWords = ''

for (let round = 1; round <= 2 && !reached; round++) {
  const newSet = round === 1 ? 'Q' : 'P'
  const oldSet = round === 1 ? 'P' : 'Q'
  phase('Motion')
  const anim = await agent(animatorPrompt(round, newSet, oldSet, juryWords), {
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
    body_reads_as: votes.map(v => v.body_reads_as), clothes_read_as: votes.map(v => v.clothes_read_as),
    reads_at_game_size: votes.map(v => v.reads_at_game_size), holds_back: votes.map(v => v.holds_back),
  }
  scores.push(s)
  history.push({ ...s, animator: anim, notes: votes })
  reached = votes.length === 3 && s.new_exciting >= 8 && s.new_watch >= 8 && minNew >= 7
  log(`round ${round}: exciting ${s.new_exciting}, watch ${s.new_watch}, hit ${s.new_hit}, figure ${s.new_figure}, landing ${s.new_landing} (the other version ${s.old_exciting} / ${s.old_watch}); lowest ${minNew}; reached 8: ${reached}`)
  juryWords = votes.map((v, i) => `Viewer ${i + 1} (exciting ${v.new_exciting}, watch ${v.new_watch}, hit ${v.new_hit}, figure ${v.new_figure}, landing ${v.new_landing}): saw: ${v.saw}\n  she is: ${v.she_is}\n  her body reads as: ${v.body_reads_as}; her clothes and hair: ${v.clothes_read_as}; at the game's size: ${v.reads_at_game_size}\n  wrong moments: ${(v.wrong_moments || []).join(' | ')}\n  holds back: ${v.holds_back}: ${v.holds_back_words}\n  best: ${v.best}\n  one change: ${v.one_change}`).join('\n')
}

return { reached_8: reached, rounds: scores.length, tag: TAG, scores, history }
