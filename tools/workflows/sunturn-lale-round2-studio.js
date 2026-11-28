export const meta = {
  name: 'sunturn-lale-round2-studio',
  description: 'Round 2 of the heroine, Linux side: the tool that makes the multiview input pictures from our own corrected meshes (two finalist heads on one corrected body), the studio extensions the selection panel asked for (cover frame, night frame with stand-ins at 1:1, both hands, mid-thigh section), an adversarial review, and a blind input gate with strangers',
  phases: [
    { title: 'Build', detail: 'mvinput tool and inputs; board and cover extensions (two engineers, separate files)' },
    { title: 'Review', detail: 'an adversarial reviewer opens every picture and runs every command' },
    { title: 'Close', detail: 'findings closed, pictures re-made' },
    { title: 'Blind input gate', detail: 'three strangers per route; GATE_OK.txt only if they pass' },
  ],
}

const COMMON = `You work on SUNTURN (Gündöndü): an atmospheric 2.5D game FOR ADULTS (Unreal Engine 5; characters built through a Blender pipeline driven by Python). This is a real, wanted job under the owner's standing brief; the owner asked (translated): "Have you prepared the visual of our main character? I want you to go to extreme lengths over it."

WHERE WE ARE. Round 1 generated eight candidates of the heroine (a night nurse of 31 who comes home to a hill town in autumn 2004). 24 strangers looked at them; a selection panel and a critic chose two finalist FACES: round 1's h ("Sade": heavy-boned, read as a nurse by three of three, but reads 40) and round 1's b (reads 32; two viewers named a famous game heroine). No round-1 MESH survives: all eight have a cropped "helmet" of hair with no place for her braid (reads as a man from behind and at game size), fused fingers on seven, the coat's skirt welded to the legs, a double-breasted coat on six against the prompt. Round 2 regenerates both finalists eight ways on the owner's PC: six text prompts (already sent) and TWO IMAGE ROUTES that feed the generator four views of OUR OWN corrected figure, so that the generator starts from our corrections and not from its default head. The image routes cannot run until the Linux studio makes their input pictures. That is this job.

READ FIRST (in this order, in full where short): docs/design/character/ROUND2.md; docs/design/character/lale_round2.json (the image routes' "steps" are DATA your tool executes; "studio_before_round2" and "what_to_check" are the list of what the studio owes); docs/handoff/reports/lale__round1-selection.md (sections 3 to 6: what strangers said, with their words); docs/design/character/LALE.md (her design v2: the cover frame, the scarf at the throat, the doubled braid loop, the coat's hem 0.42 m and back vent); docs/design/character/ROUND1_PROTOCOL.md section 5; pipeline/character/README.md and the code of pipeline/character/ (board.py, stage.py, pose.py, key.py, compare.py); docs/handoff/reports/lale__character-studio.md (how the studio was built and its limits); docs/handoff/briefs/lale_round2_pc.md (what the PC helper will run with your tools: Windows, RTX 3090, 'SUNTURN_RENDER_DEVICE=GPU'); docs/QUALITY_BAR.md section on characters (CH-1 to CH-8).

HOUSE RULES. Python: /opt/sunturn/venv/bin/python (bpy 5.3, numpy, pillow, scipy). Run from pipeline/ as 'python -m character.<tool>'. The machine has 4 cores and NO GPU and is shared with other renders tonight: 'nice -n 10', two threads, NEVER two renders at once inside your own work, small sizes and few samples while developing; do not end your turn while a render or a test runs. Everything you add must also run on Windows from a fresh checkout: no '/tmp' or '/opt' literal outside environment-variable defaults (use tempfile.gettempdir()), os.path joins, fonts only from pipeline/ui/fonts/, the Node decoder through the existing helper. Look at EVERY picture you make (open it) before you call it done, and say what you see, including what is wrong. No git command that changes state. Never put the game's, the town's, the owner's or the character's name into any generator-facing text or file name inside the input folders; never use a photograph of a real person or another game's art as an input. Report honestly: a step that could not be applied is logged as not applied, never faked.`

const A_BRIEF = `${COMMON}

YOUR PART (engineer A): the tool 'character.mvinput' and the input pictures of both image routes.
You write ONLY: pipeline/character/mvinput.py (new; plus small helper modules whose names start with 'mvinput_' if you need them), pipeline/tests/test_mvinput.py (new), pipeline/_explore/lale_round2/lale_r2_h_img/ and pipeline/_explore/lale_round2/lale_r2_b_img/ (inputs and logs), previews/character/lale_r2_inputs/ (check sheets for the director), a section "mvinput" appended to pipeline/character/README.md, and scratch under your scratchpad. You may READ and import everything in pipeline/character/ and pipeline/cozykit/, but you do not edit board.py, key.py, stage.py, pose.py or compare.py: engineer B is changing those files at this moment (if you need a function from them, import it; if it is missing, write your own in mvinput).

WHAT THE TOOL DOES. One command per route: 'cd pipeline && python -m character.mvinput ../docs/design/character/lale_round2.json --route lale_r2_h_img' reads that route's "steps" (and for lale_r2_b_img the "same_as" indirection) and writes into pipeline/_explore/lale_round2/<route>/input/: front.png, left.png, back.png, right.png (orthographic, neutral even light, plain mid-grey background, 1024 px tall or what the JSON's render step says: read it), check_head.png (the grafted head, face three-quarter and profile, before and after the bone step), corrected.glb (the corrected figure, for the board tool and for the blind frames), steps_log.json (per step: what was measured, the numbers before and after, applied true or false and why), and a contact sheet previews/character/lale_r2_inputs/<route>_inputs.jpg (the four views, the head checks, the nape close-up, both hands, a side view that shows the air gap between coat and legs, the back vent). Sources: body from pipeline/_explore/lale_round1/lale_r1_a/rigged_export.glb (80 joints, UE mannequin names), heads from lale_r1_h and lale_r1_b ('rigged.glb' or 'rigged_export.glb', whichever exists: look). The JSON's steps in order: decode and scale to 1.66 m; pose_arms (45 degrees down, at least 8 cm clear of the coat); arm_length (to 0.50 m shoulder joint to hand joint); spread_fingers (log 'fused' if the mesh cannot open: seven of eight round-1 hands are mittens; then decide and say whether a simple cut-and-separate of the mitten along the finger weights is possible, try it once, keep it only if the picture is better); graft_head (cut plane, scale crown-to-chin 0.22 m, bridge the seam); the bone step (age_in_the_bone for h: gonial angles in 6 mm, mid-cheek out 3 mm; design_away_the_resemblance for b: gonial in 4 mm, chin down 3 mm) with before/after renders and the rule 'if it reads as a different person or creases, do not apply'; hair_knot_and_nape (clean straight hair edge at the low occiput, at least 2 cm of bare neck above the collar from behind, a small low knot 7 x 5 x 4 cm, hair regraded near-black brown); coat_hem_vent_gap (hem cut at 0.42 m, a centre-back vent to 0.70 m with a lining plane, the skirt opened outward so that side and back views show at least 1.5 cm of air between coat and trouser legs); pullover (thin grey knit in the coat's opening, linen collar points outside it); regrade (the palette in the JSON; skin to a sallow olive keeping the texture's variation; irises dark brown if the eye region can be found); render.

WHAT MATTERS MOST (the generator copies what it SEES): from the back and the side the figure must read as a WOMAN with long dark hair in a low knot and a bare nape; the coat must be visibly single-breasted with one row of buttons, hang OPEN and APART from two trouser legs, with a cut vent; the hands must show separate fingers; the face must be that finalist's face, not older and not prettier. Add to the corrections one thing the selection panel learned from candidate d (report section 1 and 3: "the hips and the way the coat flares look female"): a HINT of waist in the coat's side seams (a few centimetres, a civilian man's coat worn by a woman, never a fitted fashion coat); make it a logged step with its numbers so that it can be turned off, and show the silhouette with and without it at 194 px tall on a mid-grey ground in the contact sheet.

TESTS. pipeline/tests/test_mvinput.py: the steps parser (the 'same_as' indirection, an unknown step fails loudly), the measurements on a small synthetic rigged figure built in the test (arm length before/after, hem height, vent height, nape gap), and that a step which cannot be applied is logged as applied=false. Run them.

ALSO PREPARE THE BLIND INPUT GATE (you do not run it; a later stage does, with strangers who have no project context). For EACH route make a neutral folder under /tmp whose name says nothing (for example /tmp/q4_<6 random letters>), holding copies named 1.png (the front input view), 2.png (the back input view), 3.png (a 1920 x 1080 frame: the corrected figure with the braid loop and the narrow red band stand-ins, standing still in side view against a mid-value plain wall by day, at the game camera's size, about 194 px tall, nothing else in the frame; build it with whatever of the studio you can import, or simply render it yourself). No text in the pictures, no file name that names anything.

FINAL ANSWER (plain text, complete; it is saved as your report). Start with a block exactly in this form, one line per route, so that the next stage can find the folders:
BLIND_FOLDER lale_r2_h_img /tmp/<folder>
BLIND_FOLDER lale_r2_b_img /tmp/<folder>
Then: per route and per step, applied or not, with the numbers; what you see in each input picture and each check (frankly: would a stranger see a woman from the back? is the face still that face?); the with/without-waist silhouettes; the tests' last lines; every place the tool could fail on Windows; what is still wrong and the next change that would help most.`

const B_BRIEF = `${COMMON}

YOUR PART (engineer B): the studio extensions that the selection panel and the round-2 designer asked for, so that the eight round-2 models can be judged fairly. The PC helper will re-run 'python -m character.board <folder> --id <id> --title ... --idea ... --standins scarf,braid,lighter,pole' for every round-2 model on the GPU after pulling your changes: keep that command line working (add options, never rename or remove one).
You write ONLY: pipeline/character/board.py, key.py, stage.py, pose.py, compare.py, the pose files in pipeline/character/poses/, pipeline/tests/test_character*.py (add tests; keep the existing ones green), the section of pipeline/character/README.md that documents the board (not the 'mvinput' section: engineer A owns that and the file pipeline/character/mvinput.py, which you do not touch), docs/design/character/BLIND_ROUND2.md (new: the questionnaire), previews/character/_r2_studio_checks/ (your check renders), and scratch under your scratchpad. Develop and check on round-1 models (pipeline/_explore/lale_round1/lale_r1_h and lale_r1_b have rigs).

THE LIST (from lale_round2.json "studio_before_round2" and the selection report section 6; do them in this order, each with a check render you open):
1. THE NIGHT WORLD FRAME AT 1:1 WITH HER TWO SHAPES. Round 1's world frames carried no red band and no braid loop, so the "woman at game size by night" gate was run without the two shapes her design counts on. The 'scarf' stand-in is a NARROW flat band (0.18 m long, low at the collarbones, her red: see LALE.md's palette), never a torus or a neck ring (strangers called round 1's stand-in "a neck ring"); the 'braid' stand-in is the doubled braid loop hanging from the nape (LALE.md 5.1) and must show in side view at 194 px. Both in every world frame (night, morning, noon) and in the silhouette strip. Add the daylight frame against a mid-value wall. Write the frames the blind round needs as separate files in parts/: world_night_full.jpg (1920 x 1080, the figure about 194 px tall, the 1:1 frame that the gate uses), world_night_3x.jpg (evidence only), world_noon_full.jpg, world_midwall_full.jpg.
2. THE COVER (key.py) AS ITS OWN PICTURE, the frame LALE.md specifies: she kneels on one knee and lights the tortoise's lantern with a match; the left hand cupped round the struck match, the right hand holding it to the wick; the face lit from below by the match and turned three-quarter to the camera so that she is seen (in round 1: "the face is in shadow", nobody remembered her, everybody remembered the tortoise); the narrow scarf stand-in; a steel fob watch stand-in pinned upside down on the left lapel, catching the match light; a real place behind her, out of focus (a plastered wall with a closed shutter and a stone step: build it simply, it must not be a black void); the hands lit by the match's light only: put the light AT the flame and make sure no material is self-lit (round 1: "lit as if it were the light source"); remove whatever made the coat read as "a tray / a newspaper" on the lap and the right shin read as "a sack or bundle behind them" (fix the kneeling pose and the coat's drape in that pose as far as the rig allows, say what remains). The cover is judged by one question: would a stranger remember HER? Keep the old key frame available under an option for comparison.
3. BOTH HANDS in the detail sheet (round 1 rendered only the right), each with a spread-hand and a fist pose so that fused fingers show.
4. A MID-THIGH HORIZONTAL SECTION in the weights sheet (protocol 2.j): a cut through coat and legs at mid-thigh, drawn from above, so that "two trouser legs and an air gap" or "one welded mass" is visible at a glance; and the number that goes with it (share of skirt vertices below the hip with leg weight at least 0.9, already measured in round 1: keep it).
5. compare.py: the two round-2 sheets ('--sheet faces', '--sheet costume') must take the new parts (the 1:1 night frame, the cover, both hands, the section); missing ids are skipped with a note.
6. docs/design/character/BLIND_ROUND2.md: the questionnaire of ROUND1_PROTOCOL.md section 3 plus the new questions of ROUND2.md, written as the exact text a stranger gets, in the order that protects the unprompted reads: FIRST the 1:1 night frame alone ("Is the small figure a man or a woman? How sure are you?"), then daylight and the mid-wall, then the cover ("what would you remember from this picture in a week?"), then the turnaround and the face ("what year is it?", "which country is she from?", "her age", "her work", "who does she remind you of?"), and at the END, after two unrelated filler pictures that you name, the delayed recall ("describe her face"). With the scoring rules of ROUND2.md's gates beside each question, and how the neutral folders are prepared.

FINAL ANSWER (plain text, complete; it is saved as your report): per item what you built, the check pictures by path and what you SEE in each (frankly), the tests' last lines, the exact command lines the PC helper runs (unchanged or how they changed), every place that could fail on Windows, and what is still short (especially in the cover) with the next change that would help most.`

const FINDINGS = {
  type: 'object',
  properties: {
    verdict: { type: 'string' },
    findings: { type: 'array', items: { type: 'object', properties: {
      owner: { type: 'string', enum: ['A', 'B'] },
      severity: { type: 'string', enum: ['breaks', 'wrong', 'weak', 'polish'] },
      what: { type: 'string' }, evidence: { type: 'string' }, fix: { type: 'string' } },
      required: ['owner', 'severity', 'what', 'evidence', 'fix'] } },
  },
  required: ['verdict', 'findings'],
}

phase('Build')
const built = await parallel([
  () => agent(A_BRIEF, { label: 'engineer A: mvinput', phase: 'Build' }),
  () => agent(B_BRIEF, { label: 'engineer B: board and cover', phase: 'Build' }),
])
let reportA = built[0] || '(engineer A returned nothing)'
let reportB = built[1] || '(engineer B returned nothing)'

phase('Review')
const review = await agent(`${COMMON}

YOUR PART: you are the adversarial reviewer (a character art director with a technical artist's hands). Two engineers have just built the round-2 studio work described below. You wrote none of it. You change NO file in the repository except your own review notes under your scratchpad; you may run every command and render small checks into your scratchpad. Assume the reports are optimistic.

Engineer A's report (the multiview input tool and the inputs of both routes):
---
${reportA}
---
Engineer B's report (board, cover, hands, section, questionnaire):
---
${reportB}
---

DO. (1) Open EVERY input picture of both routes (pipeline/_explore/lale_round2/<route>/input/*.png), the check sheets (previews/character/lale_r2_inputs/) and steps_log.json. Judge as the generator will "see" them and as a stranger would: from the back and at the small size, is this a woman with long hair in a low knot and a bare nape, or still a man's crop? Is the coat single-breasted, open, apart from two legs, with a vent? Are the fingers separate? Is each head still that finalist's face (compare with previews/character/lale_r1_h/parts/face_040.jpg and lale_r1_b's), not older, not prettier, no crease, no seam showing at the neck? Is anything in the pictures something the generator will copy that we do not want (a seam ring, a floating knot, a stand-in, a ground shadow, a pose asymmetry, text)? Are the four views consistent with each other (same scale, same pose, true orthographic left and right)? (2) Re-run the tool on one route into a scratch output and compare with what is committed; run the tests. (3) Open B's check pictures: the 1:1 night frame with the band and the loop (do the two shapes read at 194 px?), the cover (is her face lit and is SHE the subject; is anything self-lit; is the background a place; do the tray and the sack readings remain?), both hands, the mid-thigh section. Run the board on one round-1 model with the PC brief's exact command line (draft quality) and say whether it still works. (4) Read BLIND_ROUND2.md as a stranger would receive it: does any question leak the answer or the purpose? (5) Windows: grep the new code for '/tmp', '/opt', hard-coded separators, subprocess calls to tools that do not exist on Windows.

Return findings (owner A or B; breaks = the route or the board cannot be used; wrong = it would mislead the generator or the judges; weak; polish), each with evidence (a file, a number, what you saw) and the fix you want.`, { label: 'reviewer', phase: 'Review', schema: FINDINGS })

const fa = review ? review.findings.filter(f => f.owner === 'A') : []
const fb = review ? review.findings.filter(f => f.owner === 'B') : []
log(`review: ${fa.length} findings for A, ${fb.length} for B`)

phase('Close')
const closed = await parallel([
  () => fa.length ? agent(`${A_BRIEF}

THIS IS THE CLOSING PASS. Your first pass is done (report below). An adversarial reviewer opened your pictures and ran your tool. Close every 'breaks' and 'wrong' finding and every 'weak' one you can; re-make the inputs and the blind folders (new neutral folders if the pictures changed); where you disagree with a finding, say why with evidence. Return the complete updated report in the same form, starting with the BLIND_FOLDER lines.

Your first report:
---
${reportA}
---
Reviewer's verdict: ${review.verdict}
Findings for you:
${JSON.stringify(fa, null, 1)}`, { label: 'engineer A: close', phase: 'Close' }) : Promise.resolve(reportA),
  () => fb.length ? agent(`${B_BRIEF}

THIS IS THE CLOSING PASS. Your first pass is done (report below). An adversarial reviewer opened your pictures and ran your tools. Close every 'breaks' and 'wrong' finding and every 'weak' one you can; where you disagree with a finding, say why with evidence. Return the complete updated report.

Your first report:
---
${reportB}
---
Reviewer's verdict: ${review.verdict}
Findings for you:
${JSON.stringify(fb, null, 1)}`, { label: 'engineer B: close', phase: 'Close' }) : Promise.resolve(reportB),
])
reportA = closed[0] || reportA
reportB = closed[1] || reportB

phase('Blind input gate')
const folders = []
const re = /BLIND_FOLDER\s+(lale_r2_[a-z]_img)\s+(\/tmp\/[A-Za-z0-9_\-]+)/g
let m
while ((m = re.exec(reportA)) !== null) folders.push({ route: m[1], folder: m[2] })
log(`blind folders: ${JSON.stringify(folders)}`)

const blind = []
for (const f of folders) {
  const answers = await parallel([1, 2, 3].map(v => () => agent(`Please look at three pictures in the folder ${f.folder}, one at a time, in this order: 3.png, then 1.png, then 2.png. Open only these three files and nothing else on this machine. Answer the questions for a picture before you open the next one. We are not telling you what the pictures are; there are no right answers; answer frankly in your own words.

Picture 3.png (look at it as it is; do not zoom or enlarge it):
 a. What do you see? One or two sentences.
 b. The small figure: is it a man or a woman? How sure are you (sure / fairly sure / guessing)? What makes you say so?

Picture 1.png:
 c. Who is this: a man or a woman, roughly what age, and what might this person do for a living?
 d. What year or decade do the clothes belong to?
 e. Describe the hair and the hands in one sentence each.

Picture 2.png:
 f. Seen from behind: a man or a woman? What tells you?
 g. Describe the coat from behind in one sentence.

Give your answers as plain text labelled by letter. Do not add anything else.`, { agentType: 'Explore', label: `blind:${f.route}:V${v}`, phase: 'Blind input gate' })))
  blind.push({ route: f.route, folder: f.folder, answers: answers.map((a, i) => ({ viewer: i + 1, answer: a })) })
}

const GATE = {
  type: 'object',
  properties: {
    routes: { type: 'array', items: { type: 'object', properties: {
      route: { type: 'string' }, small_woman: { type: 'string' }, front_woman: { type: 'string' }, back_woman: { type: 'string' },
      age_reads: { type: 'string' }, decade_reads: { type: 'string' }, gate_ok: { type: 'boolean' }, telling_words: { type: 'string' } },
      required: ['route', 'small_woman', 'front_woman', 'back_woman', 'gate_ok', 'telling_words'] } },
    summary: { type: 'string' },
  },
  required: ['routes', 'summary'],
}

const gate = await agent(`You are the test recorder on SUNTURN's character round 2. Strangers with no project context have just looked at the INPUT pictures of two image routes (our own corrected figure with a finalist's head; the generator will be fed these). Your job is clerical and exact. No git command that changes state.

The raw answers (JSON; the strangers saw 3.png = the small figure in a daylight frame at game size, 1.png = the front input view, 2.png = the back input view):
${JSON.stringify(blind, null, 1)}

For each route write pipeline/_explore/lale_round2/<route>/input/BLIND_INPUT.md: every answer VERBATIM per viewer, then the tallies: (small) how many of 3 say WOMAN for the small figure in 3.png and how sure; (front) how many say woman for 1.png, the ages and jobs they give, the decade of the clothes; (back) how many say woman from behind in 2.png and what told them; every word about the hair (knot, bun, short, cropped, helmet) and the hands (separate fingers or mitten).
THE INPUT GATE (the director's rule): write the file pipeline/_explore/lale_round2/<route>/input/GATE_OK.txt (one line: the date 2026-11-28, the three tallies) ONLY IF all of these hold: front 3 of 3 say woman; back at least 2 of 3 say woman; small figure at least 2 of 3 say woman; no viewer gives an age under 22 or over 48 for the front view. If any fails, do NOT write GATE_OK.txt; write GATE_FAILED.txt with the reason instead (and make sure no stale GATE_OK.txt exists). If a route has no answers at all, say so and write neither file.
Return the structured result; in telling_words quote the three or four phrases a director most needs to read; in summary say which route passed, which failed and on what.`, { label: 'gate recorder', phase: 'Blind input gate', schema: GATE })

return { reportA, reportB, review, blind, gate }
