export const meta = {
  name: 'sunturn-captured-motion-step0',
  description: 'Step 0 of the body\'s new base: a few freely licensed captured human clips drawn through our own strip renderer with the same plain shapes, shown to three blind viewers beside the lab\'s present body. Does captured motion drawn our way get 8.5?',
  phases: [
    { title: 'Build', detail: 'one engineer: find usable capture data, draw it with our renderer, hand over strips', model: 'opus' },
    { title: 'Jury', detail: 'three blind viewers: overall and move by move, for both figures', model: 'opus' },
  ],
}

const WT = '/home/user/wt/feel-j'

const BUILD_SCHEMA = {
  type: 'object',
  properties: {
    data_found: { type: 'boolean', description: 'true only if captured clips with a licence that allows use in a sold product were obtained and drawn' },
    source: { type: 'string', description: 'exactly where the clips came from (host, repository or package, file names), and the licence text or its location; or, if none: every source tried and the exact error each gave' },
    summary: { type: 'string', description: 'what was built, in at most 25 lines' },
    jury_dir: { type: 'string', description: 'absolute path of the neutral folder with the strips (empty if no data)' },
    captured_set: { type: 'string', enum: ['P', 'Q', ''], description: 'which letter is the captured figure' },
    moves_captured: {
      type: 'array',
      items: { type: 'object', properties: { name: { type: 'string' }, strip: { type: 'number' }, first_cell: { type: 'number' }, last_cell: { type: 'number' } }, required: ['name', 'strip', 'first_cell', 'last_cell'] },
    },
    moves_ours: {
      type: 'array',
      items: { type: 'object', properties: { name: { type: 'string' }, strip: { type: 'number' }, first_cell: { type: 'number' }, last_cell: { type: 'number' } }, required: ['name', 'strip', 'first_cell', 'last_cell'] },
    },
    weakest: { type: 'string', description: 'what is unfair or weak in this comparison, as you see it' },
  },
  required: ['data_found', 'source', 'summary', 'jury_dir', 'captured_set', 'moves_captured', 'moves_ours', 'weakest'],
}

const SCORE = {
  type: 'object',
  properties: {
    what_i_see: { type: 'string' },
    p_alive: { type: 'number' }, p_watch: { type: 'number' }, q_alive: { type: 'number' }, q_watch: { type: 'number' },
    moves_p: { type: 'array', items: { type: 'object', properties: { name: { type: 'string' }, score: { type: 'number' } }, required: ['name', 'score'] }, description: 'figure P: one entry per move in P\'s list, in that order, 1 to 10 on how alive it is in that move alone' },
    moves_q: { type: 'array', items: { type: 'object', properties: { name: { type: 'string' }, score: { type: 'number' } }, required: ['name', 'score'] }, description: 'figure Q: the same for Q\'s list' },
    more_human: { type: 'string', enum: ['P', 'Q', 'no difference'], description: 'which figure moves more like a real person' },
    holds_back_p: { type: 'string', description: 'what most holds P back from a higher overall score, in your own words' },
    holds_back_q: { type: 'string', description: 'the same for Q' },
    best_moment: { type: 'string' },
  },
  required: ['what_i_see', 'p_alive', 'p_watch', 'q_alive', 'q_watch', 'moves_p', 'moves_q', 'more_human', 'holds_back_p', 'holds_back_q'],
}

const buildPrompt = `You are an engineer who knows character animation data (BVH, ASF/AMC), on a 2.5D side-on action game. Working copy: ${WT} (a git worktree). Work ONLY inside it. Never run a state-changing git command (someone else commits your files, including commits named "wip: ..." that appear while you work); read-only git is fine. Python with numpy, scipy and pillow: /opt/sunturn/venv/bin/python.

WHY. The game's test rig draws its heroine with a procedural skeleton that agents built by hand in code (Sunturn/Source/Sunturn/Shell/Demo/st_lab_figure.*; report docs/handoff/reports/feel_lab__L_final.md, read its first and its last section only). Four rounds of blind viewers gave it 7 of 10 for "alive"; the owner's gate is 8. Viewers say "specific moments look wrong". The director's ruling (docs/design/DIRECTOR_NOTES.md, section 47, read it): the body's next base is CAPTURED HUMAN MOTION under the procedural layer. Before anything is built on that, ONE QUESTION must be answered cheaply: if captured human motion is drawn through OUR OWN strip renderer with the same plain shapes, do blind viewers give it 8.5 or more? You build that comparison. You do not change the game.

STEP 1: DATA. Obtain a handful of captured clips whose licence allows use inside a sold product. The cleanest known source is the Carnegie Mellon University Graphics Lab Motion Capture Database (its own terms: free for use, may be included in commercially sold products, may not be resold as data); BVH or ASF/AMC conversions of it exist in public repositories and in some Python packages. Try what this machine can reach (pip download of a package that ships such clips; a git clone or an HTTPS fetch of a public repository; the database's own site). This machine's network is restricted: when a source is refused, note the exact host and error and try the next; do not work around the restriction, never disable TLS checks. Need, as far as the source has them: a walk, a run or jog, a run to a sudden stop, a walk or run that turns around, a start from standing, a standing jump, a forward or running jump, a jump down or a landing, and a minute of somebody standing and waiting or looking around. If nothing with a usable licence can be reached, STOP: return data_found false with every source tried and its error. Otherwise keep only the few clips you use (at most 12 MB in all) under pipeline/charmotion/captured_step0/data/ with a file LICENCE_AND_SOURCE.md beside them (where each file came from, the licence text verbatim, the date). Never keep data whose licence forbids commercial use (many well-known sets do: check the text, do not assume).

STEP 2: DRAW IT OUR WAY. The lab's strips are drawn by native/demo/draw_motion.py from a JSON written by "feel_tool dump-sheets" (make -C native/demo motion_sheets builds both and writes previews/feel_lab/motion/new_1..4.png for the present body; read draw_motion.py and one of build/sheets_new.json's frames to learn the format: strips, segments, frames, parts with shapes, sizes, places, turns and tints). Write pipeline/charmotion/captured_step0/draw_captured.py that reads the clips, turns each so the person travels along +X, scales the person to 1.70 m, and writes the SAME JSON format with the SAME kind of parts our figure has (the trunk's masses, head with the dark hair cap and nose, two-bone arms and legs as the same stretched shapes and tints, boots; a braid, a scarf end and a coat tail as simple spring chains you simulate in Python so that she is not barer than ours; a pole carried in her right hand along her forearm), so that draw_motion.py draws it with no change to its drawing code. The feet of captured data slide a little on the floor: clean contacts only if it is quick; say what you did. Four strips with the same structure as ours as far as the clips allow: (1) walk, run, stop; (2) a turn, a start from standing; (3) the jumps and a landing; (4) ten seconds of standing or waiting sampled every 1/5 s. Cells 1/30 s apart otherwise, the same scale and cell size as ours, the small frame index in each cell.

STEP 3: LOOK. Open every strip you made. A figure that is broken by your own conversion (a limb flipped, a foot through the floor, the wrong side facing the camera) would spoil the measurement: fix it before you hand over, or drop that clip and say so.

HAND-OVER. Make /tmp/mv_cap/ fresh with EXACTLY eight PNG files: P1.png to P4.png are the CAPTURED figure's four strips, Q1.png to Q4.png the lab's present body's four strips (previews/feel_lab/motion/new_1.png to new_4.png as make motion_sheets writes them now; copy, do not redraw). Same scale; no text in a picture or a file name that says which is which. Return captured_set "P". Return for EACH figure its list of moves with strip and first and last cell (the two lists differ, because the clips differ): use these names where the move exists: walk, run, stop, turn, start from standing, standing jump, running jump, landing, idle. Also copy the eight strips and a short README.md (what each strip holds, which clip, which frames) into previews/feel_lab/captured_step0/. Keep docs/handoff/reports/captured_step0_PROGRESS.md current after every step. Read no more than a step needs: the account's usage is nearly spent.`

function juryPrompt(dir, capSet, mc, mo) {
  const fmt = ms => ms.map(m => `${m.name}: strip ${m.strip}, cells ${m.first_cell} to ${m.last_cell}`).join('; ')
  const pList = capSet === 'P' ? fmt(mc) : fmt(mo)
  const qList = capSet === 'P' ? fmt(mo) : fmt(mc)
  return `Look at the eight pictures in the folder ${dir} (read every one with your file-reading tool; they are P1.png to P4.png and Q1.png to Q4.png). Do not look at anything outside that folder. You are a member of the public who plays action and adventure games, asked for an honest opinion; you know nothing about who made these.

Each picture is a strip of consecutive moments of a game figure in motion, read left to right and row by row, 1/30 of a second apart (a long stretch of standing still is sampled more thinly, 1/5 of a second apart; faint ghosts show the frames before). The figures are drawn with simple shapes and carry a long pole. There are two figures, P and Q. They do the same kinds of things but not in exactly the same order or for the same length: strip 1 is walking, running and stopping; strip 2 is turning and starting; strip 3 is jumping and landing; strip 4 is standing and waiting (one of them then also strikes with the pole and springs off it; ignore that part).

Judge the MOTION and the POSES, not the level of drawing detail. Say first, in a few plain sentences, what you see in each figure. Then score each figure from 1 to 10 on two questions: how ALIVE does it feel (10 = a living person with weight, balance and intention; 1 = a rigid dummy sliding along), and how much would you want to GO ON WATCHING it move (10 = I would watch this run and jump for its own sake; 1 = I would look away). A figure that looks as if it had swallowed a rod, whose posture does not change, cannot score above 4 on alive. Be strict: 8 means you would call it good in a finished game.

Then score each of these moves by itself, 1 to 10 on how alive the figure is in that move alone (the cells are the small numbers printed in the strips). Figure P: ${pList}. Figure Q: ${qList}.

Then say which figure moves more like a real person, what most holds each figure back from a higher overall score, and the best single moment you saw.`
}

phase('Build')
const built = await agent(buildPrompt, { label: 'engineer: captured clips drawn our way', phase: 'Build', schema: BUILD_SCHEMA, model: 'opus' })
if (!built || !built.data_found) {
  log('no usable captured data could be obtained on this machine: stopping before the jury')
  return { stopped_at: 'data', built }
}
phase('Jury')
const votes = (await parallel([1, 2, 3].map(n => () =>
  agent(juryPrompt(built.jury_dir, built.captured_set, built.moves_captured, built.moves_ours), { label: `viewer ${n}`, phase: 'Jury', agentType: 'Explore', schema: SCORE, model: 'opus' })
))).filter(Boolean)
const cap = built.captured_set === 'Q' ? 'q' : 'p'
const our = cap === 'p' ? 'q' : 'p'
const mean = arr => arr.length ? Math.round(arr.reduce((a, b) => a + b, 0) / arr.length * 10) / 10 : 0
const moveTable = (key, list) => list.map((m, i) => ({ name: m.name, mean: mean(votes.map(v => (v[key] && v[key][i]) ? v[key][i].score : null).filter(x => typeof x === 'number')) }))
const res = {
  viewers: votes.length,
  captured: { alive: mean(votes.map(v => v[cap + '_alive'])), watch: mean(votes.map(v => v[cap + '_watch'])), moves: moveTable('moves_' + cap, built.moves_captured) },
  ours: { alive: mean(votes.map(v => v[our + '_alive'])), watch: mean(votes.map(v => v[our + '_watch'])), moves: moveTable('moves_' + our, built.moves_ours) },
  more_human: votes.map(v => v.more_human === 'no difference' ? 'no difference' : (v.more_human.toLowerCase() === cap ? 'captured' : 'ours')),
  holds_back_captured: votes.map(v => v['holds_back_' + cap]),
  holds_back_ours: votes.map(v => v['holds_back_' + our]),
  saw: votes.map(v => v.what_i_see),
  best: votes.map(v => v.best_moment),
}
log(`captured: alive ${res.captured.alive}, watch ${res.captured.watch}; ours: alive ${res.ours.alive}, watch ${res.ours.watch}; more like a real person: ${res.more_human.join(', ')}`)
return { built, result: res }
