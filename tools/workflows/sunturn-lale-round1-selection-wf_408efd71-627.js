export const meta = {
  name: 'sunturn-lale-round1-selection',
  description: 'Choosing the heroine: each of the eight candidates is shown to three blind viewers, a selection panel scores them by the signed protocol, an adversarial critic challenges the choice, and round 2 (prompts, image routes, PC brief) is written for the finalists',
  phases: [
    { title: 'Blind', detail: 'three fresh viewers per candidate, five pictures each, no context', model: 'opus' },
    { title: 'Select', detail: 'the panel scores gates and weights and proposes two finalists', model: 'opus' },
    { title: 'Challenge', detail: 'the owner\'s critic attacks the choice', model: 'opus' },
    { title: 'Round 2', detail: 'the revised prompts, the image routes, the PC brief, the sheet for the owner', model: 'opus' },
  ],
}

const REPO = '/home/user/myfirst2dgame'
const BASE = '/tmp/claude-0/-home-user-myfirst2dgame/15480a4c-07ce-5a01-8ddb-a63250d70878/scratchpad/pictures_c'
const CODES = args.codes   // { variant_id: folder_code }
const VIEWERS = 3

const ANSWERS = {
  type: 'object',
  properties: {
    p1_scene: { type: 'string', description: 'picture 1: what you see and what is happening, two sentences' },
    p1_person: { type: 'string', description: 'picture 1: who is this person, one sentence' },
    p1_man_or_woman: { type: 'string', description: 'picture 1: man / woman / cannot tell, and what tells you' },
    p1_age: { type: 'string' },
    p1_work: { type: 'string', description: 'what do they do for a living, your guess' },
    p1_from: { type: 'string', description: 'where are they from, your guess' },
    p1_day: { type: 'string', description: 'what has just happened to them, or what kind of day is it' },
    p1_story: { type: 'string', description: 'what kind of story is this (a genre; a film or book it reminds you of)' },
    p1_for_children: { type: 'string', description: 'is this from something made for children? yes / no / not sure, and why' },
    p23_small_figure: { type: 'string', description: 'pictures 2 and 3: the small figure in the street - man or woman, how can you tell, what are they wearing, what are they doing' },
    p4_person_again: { type: 'string', description: 'picture 4: who is this now that you see them in plain light - age, work, anything that changed in your reading' },
    p5_face: { type: 'string', description: 'picture 5: the face - age, what kind of person, what the face tells you' },
    remember_face: { type: 'string', description: 'would you know this face again in a week? yes / maybe / no - what about it' },
    reminds_of: { type: 'string', description: 'does this person remind you of a character from a game, film, series or comic? which - or "nobody"' },
    remember_in_a_week: { type: 'string', description: 'what would you remember about this person a week from now' },
    weakest: { type: 'string', description: 'the one thing that looks most wrong, cheap or unfinished in these five pictures' },
  },
  required: ['p1_scene', 'p1_person', 'p1_man_or_woman', 'p1_age', 'p1_work', 'p1_from', 'p1_day', 'p1_story', 'p1_for_children', 'p23_small_figure', 'p4_person_again', 'p5_face', 'remember_face', 'reminds_of', 'remember_in_a_week', 'weakest'],
}

const viewerPrompt = (code) => `You are taking part in a small picture test. There are no right or wrong answers; say what you honestly see. Polite answers are useless to us.

There are five pictures of one person in this folder: ${BASE}/${code}/ (files 1.jpg, 2.jpg, 3.jpg, 4.jpg, 5.jpg).
Rules: open ONLY these five image files, with the Read tool, in the order 1 to 5. Do not open, list or search any other file or folder, and do not look for any information about where the pictures come from. Look at each picture as a person would, for a few seconds; form your answers for it before opening the next; do not go back and change an earlier answer because of a later picture.

Picture 1 is a scene. Pictures 2 and 3 show a small figure in a street at night (3 is the same figure enlarged). Picture 4 shows the person from four sides in plain light. Picture 5 shows the face twice (plain light, and by a small flame).

Answer the questions of the form you are given, each from the picture it names. Keep every answer short and concrete.`

phase('Blind')
const jobs = []
for (const [vid, code] of Object.entries(CODES)) for (let k = 1; k <= VIEWERS; k++) jobs.push({ vid, code, k })
log(`${jobs.length} blind viewings: ${Object.keys(CODES).length} candidates, ${VIEWERS} fresh viewers each`)
const seen = (await parallel(jobs.map(j => () =>
  agent(viewerPrompt(j.code), { label: `viewer:${j.code}:${j.k}`, phase: 'Blind', agentType: 'Explore', schema: ANSWERS })
    .then(r => (r ? { vid: j.vid, viewer: j.k, ...r } : null))))).filter(Boolean)
const byVariant = {}
for (const s of seen) { (byVariant[s.vid] = byVariant[s.vid] || []).push(s) }
log(`${seen.length} of ${jobs.length} viewings returned`)

const GAME = `
You work on GÜNDÖNDÜ / SUNTURN in ${REPO}: an atmospheric 2.5D game for adults set in one Aegean hill town in the autumn
of 2004. The owner asked (translated): "Have you prepared the visual of our main character? I want you to go to
extreme lengths over it" - and later: "I should not have to say this kind of thing; fill the gaps yourself, for an AAA
game." THE HEROINE is Lale, thirty-one, a night nurse from Istanbul, back in her grandfather's town the morning after
his funeral; her signed design is ${REPO}/docs/design/character/LALE.md (v2) and the protocol by which her first
round of generated models is judged is ${REPO}/docs/design/character/ROUND1_PROTOCOL.md (sections 3, 4 and 5).
Eight candidates were generated (a to d: four costumes on one intended face; e to h: four faces in the baseline
costume - in fact neither the face nor the costume held across prompts: ${REPO}/pipeline/_explore/lale_round1/REPORT.md).
Each was put through the character studio: boards and covers in ${REPO}/previews/character/lale_r1_<a..h>/ (board.jpg,
key.jpg, parts/), the two comparison sheets ${REPO}/previews/character/lale_r1_faces.jpg and lale_r1_costume.jpg, the
studio's report with its own ranking ${REPO}/docs/handoff/reports/lale__character-studio.md. Her first motion test, on
an earlier draft, says what the generated body must change for cloth to move
(${REPO}/docs/handoff/reports/lale__motion-test-1.md, "What the next generated model must be asked for"). The first
frame of the game showed that at game size by night an earlier draft of her was read as "a man in a hat" by three
of three strangers (${REPO}/previews/kf1/BLIND_KF1.md). The quality bar is ${REPO}/docs/QUALITY_BAR.md.
Rules: look at pictures with the Read tool before judging them; write only the files your task names; no git command
that changes state; never put the owner's or the project's name or the game's titles into a web search or a
generator prompt (prompts stay generic: no names of the game, the town or the character); Sunturn is original.
`

const BLIND_TEXT = JSON.stringify(byVariant, null, 1)

const SCORES = {
  type: 'object',
  properties: {
    table: { type: 'array', items: { type: 'object', properties: {
      id: { type: 'string' }, gates_failed: { type: 'array', items: { type: 'string' } },
      cover: { type: 'number' }, blind_truth: { type: 'number' }, face: { type: 'number' }, leg_read: { type: 'number' },
      pipeline: { type: 'number' }, value: { type: 'number' }, originality: { type: 'number' }, total: { type: 'number' },
      read_as_woman_at_game_size: { type: 'string', description: 'n of 3 viewers' }, median_age_read: { type: 'string' },
      one_line: { type: 'string' } },
      required: ['id', 'gates_failed', 'total', 'read_as_woman_at_game_size', 'median_age_read', 'one_line'] } },
    finalist_1: { type: 'string', description: 'which model (or which fusion: costume of X, face and body of Y) and why, five lines' },
    finalist_2: { type: 'string' },
    what_no_candidate_has: { type: 'array', items: { type: 'string' }, description: 'things the design asks for that no model delivered: they go into round 2' },
    report: { type: 'string', description: 'the selection reasoning, complete' },
  },
  required: ['table', 'finalist_1', 'finalist_2', 'what_no_candidate_has', 'report'],
}

phase('Select')
const selection = await agent(GAME + `
## Your task: you are the SELECTION PANEL (art director and character lead in one)
Three fresh viewers with no context saw five pictures of each candidate (the cover scene; the night frame at the game
camera, full and enlarged; four sides in plain light; the face in plain light and by a flame) and answered the
protocol's questions; their verbatim answers are below, keyed by candidate. Do this:
1. LOOK yourself: both comparison sheets, every candidate's key.jpg and board.jpg (open them), and for the faces
   parts/face_040.jpg and parts/portrait.jpg.
2. Score every candidate by ROUND1_PROTOCOL.md section 4: the gates first (a failed gate is fatal whatever the
   score), then the weighted criteria (0 to 5 each, multiplied by their weights). Add one gate the protocol did not
   have, decided after the first frame's blind viewing: AT GAME SIZE BY NIGHT (pictures 2 and 3) SHE MUST BE READ AS
   A WOMAN by at least two of three viewers; say for each candidate what the viewers said. Use the viewers' words
   as evidence; where your own eye disagrees with them, say so and why.
3. Propose TWO FINALISTS as the protocol's section 4 says (they may be fusions: the best costume and body with
   the best face).
4. List what the design asks for that NO candidate delivered (hair that leaves a place for the braid; separate
   fingers; a skirt that is not welded to the legs; the single-breasted coat; the age and the tiredness; anything
   else you see) - these are round 2's job.
Write your full reasoning to ${REPO}/docs/handoff/reports/lale__round1-selection.md (Turkish summary of six lines
first; the score table; per candidate three lines with the viewers' most telling words quoted; the finalists; what
nobody delivered). You write only that file.

THE BLIND VIEWERS' ANSWERS: ${BLIND_TEXT}`, { label: 'select:panel', phase: 'Select', model: 'opus', schema: SCORES })
if (!selection) { log('The panel returned nothing'); return { ok: false, seen: seen.length, byVariant } }

const CHALLENGE = {
  type: 'object',
  properties: {
    agree: { type: 'string', description: 'yes | partly | no' },
    verdict: { type: 'string' },
    objections: { type: 'array', items: { type: 'object', properties: { point: { type: 'string' }, evidence: { type: 'string' }, instead: { type: 'string' } }, required: ['point', 'evidence', 'instead'] } },
    the_real_problem: { type: 'string', description: 'the one thing that will still be wrong with her after round 2 as planned, if nobody acts' },
  },
  required: ['agree', 'verdict', 'objections', 'the_real_problem'],
}

phase('Challenge')
const challenge = await agent(GAME + `
## Your task: you are THE OWNER'S CRITIC - attack the selection. You do not edit files.
You are the person who looked at an earlier version of this game and said "this is for small children", who asked
for extreme effort on the heroine, and who is tired of having to point at the next missing thing. The selection
panel's result is below, with the blind viewers' answers. Open the two comparison sheets and the two finalists'
covers and faces. Then: Is either finalist a PERSON you would remember a week later - from what? Did the panel
choose the least bad of eight similar mannequins? Is the heroine read as thirty-one, as a nurse, as a woman, as
someone from this place - by strangers, not by the panel? Does she resemble a known heroine? Is the cover a
picture you would put on the box? What would you have had to say next if nobody had asked you - and what should
round 2 do about it that the panel did not ask for? Be specific and hard; quote the viewers.

=== THE PANEL'S RESULT ===
${JSON.stringify(selection, null, 1)}

=== THE BLIND VIEWERS' ANSWERS ===
${BLIND_TEXT}`, { label: 'challenge:owners-critic', phase: 'Challenge', model: 'opus', schema: CHALLENGE })

phase('Round 2')
const round2 = await agent(GAME + `
## Your task: you are the CHARACTER DESIGNER - write ROUND 2 for the finalists
The selection panel chose two finalists; the owner's critic attacked the choice; both are below with the blind
viewers' answers. Read LALE.md (v2) again, ROUND1_PROTOCOL.md section 5 ("what round 2 does to a finalist"), the
studio's report (what the prompts should change: the hair came back as a cropped helmet on all eight and reads
male from behind; fingers fused; the skirt bound to the legs; coats double-breasted against the prompt), the
motion test's list (a skirt that is a separate shell from the hip down with a real back vent; full trouser legs
under it; the hem at 0.42 m; a bare neck; hair ending clean at the nape; no split seams), the generator's habits
(${REPO}/pipeline/_explore/tripo_eval/EVALUATION.md and the PC report of round 1), and the render farm's report
(${REPO}/docs/handoff/pc_runs/2026-11-27/render1/REPORT.md: the owner's PC renders a whole board in 20 seconds).
Decide, where the panel and the critic disagree, and say why. Then write:
1. ${REPO}/docs/design/character/lale_round2.json - in the form of lale_round1.json: for EACH finalist, (a) revised
   text prompts - three seeds' worth of variation around the finalist (the same person, said better: the face
   described by its bones and its tiredness, the age said as facts, hair "long, pulled back into a small low knot
   at the nape, the knot visible", "each finger separate, fingers spread", "single-breasted", the coat as "a
   separate garment hanging open over the trousers, a deep back vent", the hem length) with the negative prompt
   corrected by what round 1 taught; (b) an IMAGE ROUTE: which of our own renders of the finalist to feed to
   multi-view-to-3D, and what must be corrected in Blender first (arm angle, cut the coat, flatten the nape,
   regrade) - described so that the character studio's engineer can produce the three input pictures with one
   command; (c) the settings; (d) what to check. Generic words only in every prompt.
2. ${REPO}/docs/handoff/briefs/lale_round2_pc.md - for the helper on the owner's PC, in the form of
   ${REPO}/docs/handoff/briefs/lale_round1_pc.md (credits rule included): generate, rig (biped, spec unreal), export,
   and - because the PC is now also the render farm - render each result's board and cover there with
   "python -m character.board" on the GPU (SUNTURN_RENDER_DEVICE=GPU, the environment variables of the render
   report), and commit boards and models as they are made.
3. ${REPO}/docs/design/character/ROUND2.md - one page: who the two finalists are and why (with the viewers'
   words), what the critic said and what you did about it, what round 2 will produce, and the gates a round-2
   model must pass to become HER (the protocol's, plus: read as a woman at game size by night by three of three;
   age read within 28 to 40; nobody names a famous heroine; fingers separate; a nape that takes the braid; a
   skirt the legs can leave).
4. ${REPO}/docs/design/character/LALE_SECIM_TR.md - half a page of plain Turkish for the owner: what strangers
   said about the eight, which two were chosen and why, what is still wrong with all of them honestly, what
   comes next and what they will see.
5. A sheet for the owner: run "cd ${REPO}/pipeline && nice -n 10 /opt/sunturn/venv/bin/python -m character.compare
   <finalist ids> --out ../previews/character/lale_finalistler.jpg" (read pipeline/character/README.md for the
   options; it composes existing pictures and needs no new render), open the result and say what it shows.
You write only those files.

=== THE PANEL'S RESULT ===
${JSON.stringify(selection, null, 1)}

=== THE CRITIC'S CHALLENGE ===
${JSON.stringify(challenge, null, 1)}

=== THE BLIND VIEWERS' ANSWERS ===
${BLIND_TEXT}

Final answer (plain text, complete - it is saved as your report): the two finalists in five lines each; your
decision on each of the critic's objections; round 2 in ten lines (how many calls, which image routes); the gates;
what you are least sure of.`, { label: 'round2:designer', phase: 'Round 2', model: 'opus' })

return { ok: true, viewings: seen.length, byVariant, selection, challenge, round2 }
