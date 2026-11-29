export const meta = {
  name: 'sunturn-east-end',
  description: 'Feel lab pass S stage 2a: the strip\'s bare east end becomes a place (stone under the lane to the new end, the house row ends as a row, the street opens to the valley behind the vault gap); three blind viewers judge the game camera\'s frames against a finished stretch of the same street; two rounds at most; the director closes it himself (tests, gate, PC brief)',
  phases: [
    { title: 'Build', detail: 'one technical artist: Blender through the pipeline, the cards, the lab data', model: 'opus' },
    { title: 'Jury', detail: 'three blind viewers on the game camera\'s frames', model: 'opus' },
  ],
}

const WT = '/home/user/wt/east'
const BRIEF = WT + '/docs/handoff/briefs/feel_lab_passS2_east_end.md'

const ART_SCHEMA = {
  type: 'object',
  properties: {
    summary: { type: 'string', description: 'what the east end holds now from left to right, and what was built, in plain sentences' },
    jury_dir: { type: 'string' },
    rebuild_command: { type: 'string', description: 'the one command that rebuilds the cards and tiles' },
    cards_and_tiles: { type: 'string', description: 'how many stone cards, tiles and layers, old and new' },
    old_stretch_unchanged: { type: 'boolean', description: 'the frames at x 54, 62 and 70 look as they did' },
    digests_unchanged: { type: 'boolean' },
    tests_green: { type: 'boolean' },
    gate_green: { type: 'boolean' },
    unverified_until_pc: { type: 'string' },
    weakest: { type: 'string' },
  },
  required: ['summary', 'jury_dir', 'old_stretch_unchanged', 'digests_unchanged', 'tests_green', 'weakest'],
}

const VIEW_SCHEMA = {
  type: 'object',
  properties: {
    saw: { type: 'string', description: 'what each frame shows, in your own words, frame by frame' },
    finished: { type: 'number', description: '0-10: frames 1 to 5 look like a finished place of one world' },
    art: { type: 'number', description: '0-10: frames 1 to 5 are pictures you would want to look at' },
    holds_level_of_frame_0: { type: 'string', enum: ['better than frame 0', 'the same level', 'a little below', 'clearly below'] },
    figure_reads_in_frame_5: { type: 'string', enum: ['clearly, against the sky', 'yes, but something bright or busy is behind it', 'hard to see'] },
    unfinished: { type: 'array', items: { type: 'string' }, description: 'every place that looks unfinished, flat, boxy, cut off or pasted on: frame number, where in the frame, what it looks like' },
    seam: { type: 'string', description: 'where, if anywhere, you can see that one picture ends and another begins' },
    best: { type: 'string' },
    one_change: { type: 'string' },
  },
  required: ['saw', 'finished', 'art', 'holds_level_of_frame_0', 'figure_reads_in_frame_5', 'unfinished', 'seam', 'best', 'one_change'],
}

function artistPrompt(round, juryWords) {
  const dir = `/tmp/east_r${round}`
  let p = `You are the technical artist of pass S stage 2a of a side-view action game's feel lab (an Unreal C++ project whose logic is portable C++ tested natively on Linux; Unreal cannot run here; backgrounds are built by code through Blender, python /opt/sunturn/venv/bin/python). Your working copy is ${WT}: work only there, never run a state-changing git command (no add, commit, checkout, stash, reset). This machine has 4 cores and another pass (an animator) builds and tests in a different working copy at the same time: at most 2 build jobs, one render at a time with at most 2 threads where the tool lets you choose, small test renders before a long one, anything that may take more than five minutes in the background (then wait for it). Do not touch /home/user/wt/feel-j or /home/user/myfirst2dgame.\n\n`
  p += `Your brief is ${BRIEF}. Read it whole before anything else; it is binding. "The working copy the director names" is ${WT}. The street's render cache is linked at pipeline/previz/street/_cache (3.4 GB: never copy it, never delete from it).\n\n`
  p += `Two things the director adds to the brief, from the engine's stills of this place (PC round M; open ${WT}/docs/handoff/pc_runs/2026-11-29/feel_lab_roundM/breath_19_s4_upper_landing.jpg and the two s4 stills beside it, they are what the game shows there today):\n`
  p += `1. The end wall at x 103 showed a pale face without stone: most likely its west side face, which the perspective camera sees and which a card that faces the camera cannot cover. Solve it in what you build (a pier or building flank whose card overhangs it, a dark stone tint on that static, or another way you can show works in the game camera's perspective) and say how.\n`
  p += `2. The stone and the street are emissive pictures in the engine (each card has its brightness in nits); lights do nothing on them. So every new picture carries its own light, graded as the stretch beside it.\n\n`
  if (round === 1) {
    p += `This is round 1. Start by drawing the game camera's frames of today's east end (native/demo/draw_street.py --dressed at x 86, 90, 94 and 97) and of the finished stretch at x 62, open them, and write what you see in the progress file before you plan.\n\n`
  } else {
    p += `This is round 2. Round 1's jury did not give 8. Their words, viewer by viewer:\n${juryWords}\n\nWork on what they named; do not start over.\n\n`
  }
  p += `Hand-over for the jury: the folder ${dir}/ with six PNGs and nothing else, each the game camera's whole frame as the lab's data draws it (draw_street.py --dressed), 1920 pixels wide: F0.png the finished stretch at camera x 62 (unchanged, for comparison), F1.png camera x 86, F2.png x 90, F3.png x 94, F4.png x 97, F5.png x 97 with a dark stand-in of her figure (1.65 m) in the air over the vault gap. No text or marks in a picture. Open all six before you hand over, and compare F1 to F5 with the picture the brief asks for.\n\n`
  p += `Keep ${WT}/docs/handoff/reports/feel_lab__S2a_PROGRESS.md current after every step, so that a successor could go on from it if you stopped. When the pictures stand: the brief's items 5 and 6 (data, tests, the gate with GATE_JOBS=2 and GATE_TMP set to an existing empty folder of your own under /tmp, the PC brief) and the final report it names. Your final message is the structured result; write it in plain complete sentences.`
  return p
}

function viewerPrompt(round) {
  const dir = `/tmp/east_r${round}`
  return `You are a person with a good eye for pictures (film, painting, games) who is hard to impress. Nobody will be offended by a low score; a kind score helps no one.\n\n` +
    `In the folder ${dir}/ there are six pictures, F0.png to F5.png. Read ONLY these six (use the Read tool on each file); do not look at anything else on this machine.\n\n` +
    `They are frames of a side-view game at dusk in a small hillside town: the camera looks across a stone lane at a street behind it. F0 is an earlier stretch of the street. F1 to F4 follow the street to its east end, where the lane has a gap to be vaulted. F5 is F4 with a dark stand-in of the player's figure in the air over the gap. In every frame the thin pale posts, lamps, small pale blocks standing on the lane and the figure are stand-ins that will be replaced: do not judge them. Judge the place: the ground and its stone, the walls, the houses, what stands behind them, the sky and the distance, the light.\n\n` +
    `Score frames F1 to F5 together, from 0 to 10: "finished" (10 = every part of the place looks made and belongs to one world; 5 = parts are plainly unfinished: bare boxes, flat bands of one colour, a picture that is cut off or pasted on) and "art" (10 = pictures you would want to go on looking at; 5 = acceptable, forgettable). Say whether F1 to F5 hold the level of F0. List every place that looks unfinished, flat, boxy, cut off or pasted on (frame, where, what it looks like), and where you can see that one picture ends and another begins. Say whether the dark figure in F5 reads clearly. Name the best thing in the frames and the one change you would ask for first.`
}

const history = []
const scores = []
let reached = false
let juryWords = ''

for (let round = 1; round <= 2 && !reached; round++) {
  phase('Build')
  const art = await agent(artistPrompt(round, juryWords), {
    label: `artist round ${round}`, phase: 'Build', model: 'opus', schema: ART_SCHEMA,
  })
  if (!art) { log(`round ${round}: the artist returned nothing`); break }
  log(`round ${round}: artist done (tests ${art.tests_green}, digests ${art.digests_unchanged}, old stretch unchanged ${art.old_stretch_unchanged})`)

  phase('Jury')
  const votes = (await parallel([1, 2, 3].map(i => () => agent(viewerPrompt(round), {
    label: `viewer ${i} round ${round}`, phase: 'Jury', model: 'opus', agentType: 'Explore', schema: VIEW_SCHEMA,
  })))).filter(Boolean)
  const mean = k => votes.length ? Math.round(10 * votes.reduce((s, v) => s + (v[k] || 0), 0) / votes.length) / 10 : 0
  const lowest = votes.length ? Math.min(...votes.map(v => Math.min(v.finished, v.art))) : 0
  const s = {
    round, viewers: votes.length, finished: mean('finished'), art: mean('art'), lowest,
    level: votes.map(v => v.holds_level_of_frame_0), figure: votes.map(v => v.figure_reads_in_frame_5),
  }
  scores.push(s)
  history.push({ ...s, artist: art, notes: votes })
  reached = votes.length === 3 && s.finished >= 8 && s.art >= 8 && lowest >= 7
  log(`round ${round}: finished ${s.finished}, art ${s.art}, lowest ${lowest}; reached 8: ${reached}`)
  juryWords = votes.map((v, i) => `Viewer ${i + 1} (finished ${v.finished}, art ${v.art}; against frame 0: ${v.holds_level_of_frame_0}; the figure: ${v.figure_reads_in_frame_5}):\n  saw: ${v.saw}\n  unfinished: ${(v.unfinished || []).join(' | ')}\n  seam: ${v.seam}\n  best: ${v.best}\n  one change: ${v.one_change}`).join('\n')
}

return { reached_8: reached, rounds: scores.length, scores, history }
