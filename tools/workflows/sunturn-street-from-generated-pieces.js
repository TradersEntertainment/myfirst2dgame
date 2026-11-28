export const meta = {
  name: 'sunturn-street-from-generated-pieces',
  description: 'The owner said the backgrounds are not aesthetic and asked for the generator: 24 generated pieces of an Aegean hill-town street are assembled into one street frame and lit twice (dusk, then the arrival night) by an environment artist, attacked by an art director with the owner\'s eye, improved, and shown to strangers',
  phases: [
    { title: 'Assemble', detail: 'the street package, the dusk frame in passes, then the night' },
    { title: 'Art direction', detail: 'an adversarial art director opens every picture' },
    { title: 'Second pass', detail: 'the notes applied; finals; the PC brief for 4K' },
    { title: 'Strangers', detail: 'three viewers with no project context per frame' },
    { title: 'Report', detail: 'answers filed; what is still weak' },
  ],
}
const R = '/home/user/myfirst2dgame'
const COMMON = `You work on SUNTURN (Gündöndü) in ${R}: an atmospheric 2.5D side-on game FOR ADULTS (Unreal Engine 5; pictures and assets go through a Blender pipeline driven by Python). One street of an old hill town on the Aegean coast of western Turkey, in the autumn of 2004; a story about time, loss and letting go; its mechanic is light (every flame keeps the hour it was lit in), so light is the subject of every frame. A real, wanted job.

WHAT HAPPENED TODAY. The owner looked at every background we had shown him (houses built by code: boxes) and said, translated: "The backgrounds in the pictures you sent me are not aesthetic at all. Try using Tripo." and then "While you are making it with Tripo anyway, the background could also hold interactive things." So 24 pieces were generated with that tool this morning and they are good: open ${R}/previews/street/kit_round1_onizleme.jpg FIRST (two-storey Aegean houses with a timber bay, an iron balcony, an outside stair; a bakery, a grocer's, a tea-house; a stone clock tower; a garden gate with bougainvillea; a stair street; two blocks of far town; a lamp post, a wall lantern on a scroll arm, a shop sign, a bell, shutters, an awning, a bollard; an olive, a cypress, a vine arbor; a table with chairs; a rooftop solar water heater with an aerial; a moped). The files: ${R}/pipeline/_explore/street_kit/round1/<id>/model_2k.glb (and model_retry_2k.glb where a retry exists; ${R}/pipeline/_explore/street_kit/round1/manifest.json says which was chosen and gives every prompt), the kit's design ${R}/docs/design/env/street_kit_round1.json (real sizes in metres, which pieces are interactive and how they answer), twelve earlier pieces in ${R}/pipeline/_explore/tripo_test2/ and tripo_test3/ (a plane tree, a wall fountain, a door with a clock sign, flower pots, a street cat, a door lantern, a shop clock). THE JOB NOW: one street frame assembled from these pieces, lit by us, that a person would stop to look at. It is the first picture of the new backgrounds the owner will see.

READ: ${R}/docs/handoff/briefs/street_tripo_pc.md section 2 (THE LAYOUT TABLE AND THE TWO LIGHTINGS: binding as intent; it was written for a helper on the owner's PC who could not start; you take its place for the assembly) and its section "Why"; ${R}/docs/design/DIRECTOR_NOTES.md sections 18 (morning and evening are never mirror images; the sun has a side: the camera looks NORTH, evening sun on the LEFT over the sea, morning on the RIGHT) and 21; ${R}/pipeline/_explore/tripo_eval/EVALUATION.md and the code beside it (ingest.py, lookdev.py, facing_check.py: how such files are decoded, turned, scaled and lit; their occlusion channel is empty; glass comes back painted; every file faces its own way in a unit box; decode meshopt with ${R}/pipeline/cozykit/tools/gltf_decode.mjs); ${R}/pipeline/previz/kf1/ (the game camera and axes: reuse them; its cobble and plaster materials where good); ${R}/pipeline/sky/ (the true sun, moon and sky colour of a date and hour: 'python -m sky --help' from pipeline/); what strangers and our meter said of the old first frame (${R}/previews/judge/blind_kf1/answers/, ${R}/previews/judge/kf1/): dead lower third, one blue, a blown-out window competing with the lantern, nobody read 05:17 as before dawn.

HOUSE RULES. Python: /opt/sunturn/venv/bin/python (bpy 5.3, Cycles on the CPU here; numpy, pillow, scipy). This machine has 4 cores, 15 GB of memory and NO GPU, and it restarted this morning from overload: ONE render at a time, 'nice -n 10', never more than two threads... no: use three threads for renders (bpy.context.scene.render.threads = 3) because you hold the render slot; small sizes and few samples while developing; do not end your turn while a render runs; leave no process running. Keep a progress file ${R}/pipeline/previz/street/PROGRESS.md (what is done, what is next, what you learned about each piece: its front, its scale, its faults) and update it after every step: if the machine restarts, whoever continues reads it first; if it already exists when you start, YOU are the one continuing: read it and go on from there. The same code must later run on the owner's PC (Windows, an RTX 3090) for 4K finals: no '/tmp' or '/opt' literal outside environment defaults and tempfile, os.path joins, device and quality from SUNTURN_RENDER_DEVICE and SUNTURN_RENDER_QUALITY as ${R}/pipeline/character/ does, one command per picture ('python -m previz.street.render --light gurup --size 1920 --out ...' from pipeline/). Open EVERY picture you make (Read tool) and say frankly what you see; never describe a picture you did not open. No git command that changes state. Nothing in any picture may name the game.`

phase('Assemble')
const first = await agent(`${COMMON}

YOUR PART: you are the ENVIRONMENT ARTIST and technical artist. You write ONLY in ${R}/pipeline/previz/street/ (the package), ${R}/previews/street/ (pictures; passes in previews/street/passes/), a cache of decoded pieces under a git-ignored folder inside the package (add its name to ${R}/pipeline/previz/street/.gitignore), and scratch under your scratchpad.

DO, in this order (say in one line how big each step is before you start it):
1. THE PIECES. Decode every chosen piece once into the cache; for each, find its real front and up (render a tiny thumbnail from four sides or analyse the geometry), scale it to the real size the kit gives, set its origin where it meets the ground or the wall, bake or fake occlusion where it will meet the ground, split or replace painted "glass" where a window or a lantern must be lit from inside. Write what you learn per piece into a small table (pieces.json: id, file, yaw, scale, origin, faults) so that nobody has to find it again. A contact sheet of all pieces at true relative scale, from the front, under one light: previews/street/pieces_true_scale.jpg (open it: is anything wrong, mirrored, tiny, huge, floating?).
2. THE FIRST LOOK, WITHIN YOUR FIRST HOUR: previews/street/passes/pass01_gurup.jpg at 1280 x 720: the game camera (side-on, looking north, 21 m from the play lane, vertical field of view 24.7 degrees; the ground line in the LOWER FIFTH of the frame), the row of facades behind the lane as the layout table says, the tower over the roofs, the far town in layers, the dusk light. Rough is fine; it must exist early.
3. THE DUSK FRAME (lighting A of the brief: Friday 8 October 2004, about 18:35, the sun just under the western horizon on the LEFT), in at least three more passes, each opened and judged by you like an artist, each kept in passes/ with one line on what changed. What makes it a picture: a value plan of a few big shapes (sky; walls that still hold the last pink high up; the street in cool shadow; a dark framing tree); depth in at least five layers with real aerial perspective; windows coming on as a composed constellation of warm rooms (a room behind the glass: a wall, a curtain's edge, a shelf, never a flat glowing card; one window the blue of a television, the grocer's a cold fluorescent); the lamp post and the lantern by the blue door lit, their honey pools reaching the cobbles and falling off; thin smoke from the bakery chimney; the lower fifth alive (kerb, gutter, fallen plane leaves, a wet line, the chairs, the cat, the moped); nothing that reads as a box or a cut (where a generated facade ends, a neighbour, a vine, a tree or a shadow covers it); no facade readable as a copy of another. The interactive pieces stand where a player would use them: the lamp post in front of the facades, the sign at the grocer's, the bell at the tea-house, shutters on windows (some open), the awning half out, the bollard at the stair street's foot.
4. THE ARRIVAL (lighting B: Thursday 7 October 2004, 05:17): the same street asleep; silver moonlight from the upper RIGHT, the first paleness low on the right, the walls lighter than the sky behind them; no lit window except the bakery's steamed pane; his lantern by the blue door; the tower's dial with OUR hands at 5:17. It must read as "before dawn", never as "after sunset", and never as a blue monochrome.
5. FINALS here at 1920 x 1080 (as many samples as the machine allows in about fifteen minutes a frame, denoised): previews/street/sokak_gurup.jpg and previews/street/sokak_varis.jpg; run '${'python -m judge frame'} <picture> --out <prefix> [--night]' from pipeline/ on both and quote its numbers (dead bands, hue shares, sky against wall).
FINAL ANSWER (plain text, complete): the one-line commands that make each picture; the pieces table in short (which pieces work, which are weak or unusable and why); per pass what changed; what you SEE in each final, frankly, including what is still ugly, artificial or empty; the judge's numbers; what you would do with another day.`, { label: 'environment artist', phase: 'Assemble', model: 'opus' })
if (!first) { log('the artist returned nothing'); return { ok: false } }

phase('Art direction')
const NOTES = { type: 'object', properties: {
  verdict: { type: 'string', description: 'would the owner, who called our backgrounds "not aesthetic at all", stop to look at these? five honest lines' },
  score_gurup: { type: 'number' }, score_varis: { type: 'number' },
  top_fixes: { type: 'array', items: { type: 'object', properties: { frame: { type: 'string' }, where: { type: 'string' }, what_is_wrong: { type: 'string' }, do_this: { type: 'string' } }, required: ['frame', 'where', 'what_is_wrong', 'do_this'] } },
  keep: { type: 'array', items: { type: 'string' } },
  code: { type: 'array', items: { type: 'string' }, description: 'anything that will break on the PC or in a fresh checkout' } },
  required: ['verdict', 'score_gurup', 'score_varis', 'top_fixes', 'keep', 'code'] }
const notes = await agent(`${COMMON}

YOUR PART: you are an ART DIRECTOR OF ENVIRONMENTS who has shipped atmospheric side-on games, and you look with the OWNER'S eye: a man with taste and no patience for the generic, who called every background we showed him "not aesthetic at all". An environment artist has just assembled the street from the generated pieces. You wrote none of it and you change NO file in the repository (scratch only). Assume the artist's report is optimistic.
OPEN the two finals (${R}/previews/street/sokak_gurup.jpg, sokak_varis.jpg), every pass in ${R}/previews/street/passes/, the true-scale sheet, and crop into them (make 1:1 crops of the weakest and strongest areas in your scratchpad and open those too). Judge as a picture first: the value plan (squint: three or four big shapes, or mush?), the eye's path, depth, the light (is it the subject; does each lit window and lamp belong; is anything blown out or dead), colour (hushed with light as the only colour, or a postcard, or one blue), truth (an Aegean hill town of western Turkey in 2004: would a person from there recognise it; is anything fantasy, Tuscan, Greek-island-white, or a toy diorama; any lettering, cross, crescent or star that should not be there), craft (scale errors, floating or sunk pieces, visible repeats, cuts where a generated piece ends, plastic or noisy surfaces, the ground), and the two hours (is the dusk an evening by the rules of DIRECTOR_NOTES section 18, with the light from the LEFT; is the arrival unmistakably before dawn). Then give AT MOST TEN fixes, ordered by how much each would raise the picture, each concrete enough to do without asking you (where in the frame; what is wrong; what exactly to do). Say what must be kept. Run the package's commands once at a tiny size to see that they work from a clean cache, and list anything that would break on Windows.
The artist's report:
---
${first}
---`, { label: 'art director', phase: 'Art direction', model: 'opus', schema: NOTES })

phase('Second pass')
const second = await agent(`${COMMON}

YOUR PART: you are the ENVIRONMENT ARTIST again (same write list as before: ${R}/pipeline/previz/street/, ${R}/previews/street/, and now also the brief file ${R}/docs/handoff/briefs/street_pc_finals.md). An art director with the owner's eye has looked at your two frames. Read ${R}/pipeline/previz/street/PROGRESS.md first. Then apply the notes below in their order (each fix: do it, render, open, judge; if a note is wrong say why with the picture), keep what must be kept, and render the second finals at 1920 x 1080: previews/street/sokak_gurup.jpg and sokak_varis.jpg (keep the first finals as passes/final1_*.jpg). Make one before/after sheet for the owner with one Turkish line per pair: previews/street/once_sonra.jpg (before = the old code-built first frame ${R}/previews/kf1/KF1_A.jpg; after = your dusk and your night).
Then write ${R}/docs/handoff/briefs/street_pc_finals.md for the helper on the owner's PC (Windows 11, an RTX 3090, Blender as a Python module in C:\\Sunturn\\.render-venv; how such briefs look: ${R}/docs/handoff/briefs/lale_round2_pc.md): the exact commands for both finals at 3840 x 2160 with at least 512 samples on the GPU, what to check in them, and section 3 and 4 of ${R}/docs/handoff/briefs/street_tripo_pc.md restated for your package (the six-second clip of the street answering: which objects and pivots your scene exposes for it; the interactive data).
Prepare the strangers' packet: copy sokak_gurup.jpg to a fresh folder directly under /tmp whose name says nothing (for example /tmp/k2_<six random letters>/1.jpg) and sokak_varis.jpg to a SECOND such folder as 1.jpg.
FINAL ANSWER (plain text, complete): the first two lines exactly 'BLIND_FOLDER gurup /tmp/<folder>' and 'BLIND_FOLDER varis /tmp/<folder>'; then per note what you did; what you see in the second finals, frankly; the judge's numbers; what is still short of "a picture someone stops for" and the change that would raise it most; which pieces should be regenerated or added in a second kit round (with the reason).

THE ART DIRECTOR'S VERDICT: ${notes ? notes.verdict : '(none)'}
SCORES: dusk ${notes ? notes.score_gurup : '?'}, arrival ${notes ? notes.score_varis : '?'}
FIXES IN ORDER: ${JSON.stringify(notes ? notes.top_fixes : [], null, 1)}
KEEP: ${JSON.stringify(notes ? notes.keep : [], null, 1)}
CODE: ${JSON.stringify(notes ? notes.code : [], null, 1)}

YOUR FIRST REPORT:
---
${first}
---`, { label: 'environment artist, second pass', phase: 'Second pass', model: 'opus' }) || first

phase('Strangers')
function folder(text, key) { const m = new RegExp('BLIND_FOLDER\\s+' + key + '\\s+(\\/tmp\\/[A-Za-z0-9_\\-]+)').exec(text || ''); return m ? m[1] : null }
const Q = f => `Please look at the picture in this folder: ${f} (open 1.jpg and nothing else on this machine). We are not telling you what it is; there are no right answers; answer frankly in your own words.

Part 1
1. What do you see, and what is happening?
2. Where does your eye go first, and then where?
3. What could this picture be from, and who is it made for?
4. Does it look finished? Is any part unfinished, empty, artificial or copied?

Part 2 (read only after finishing Part 1)
5. What time of day and of year is it, and how can you tell?
6. Where in the world is this place, and in which decade?
7. Is it for small children, teenagers or adults?
8. From 1 (someone's first 3D scene) to 10 (the best-looking atmospheric games you know), what score do you give it, and which one change would raise it most?

Answer by question number in plain text.`
const blind = []
for (const key of ['gurup', 'varis']) {
  const f = folder(second, key)
  if (!f) { log(`no blind folder for ${key}`); continue }
  const answers = await parallel([1, 2, 3].map(v => () => agent(Q(f), { agentType: 'Explore', label: `blind:${key}:V${v}`, phase: 'Strangers' })))
  blind.push({ frame: key, folder: f, answers: answers.map((a, i) => ({ viewer: i + 1, answer: a })) })
}

phase('Report')
const report = await agent(`You are the recorder of a blind round on SUNTURN (repository ${R}). Strangers with no project context have just looked at two frames of a street assembled from generated pieces (a dusk and a night before dawn). Clerical and exact; no git command that changes state; write only the two files named.
1. Write ${R}/previews/street/BLIND_STREET.md: per frame every answer VERBATIM per viewer, then the tallies with the quoted clause behind each: time of day (the dusk must be read as evening or sunset; the night as before dawn or very early morning, not as after sunset), place (does anyone say Turkey, the Aegean, Greece, the Mediterranean, the Balkans; which decade), audience, finished or artificial (every word such as low-poly, model, diorama, toy, asset, copy-paste, AI, plastic), the scores, the one change each asked for.
2. Write ${R}/docs/handoff/reports/street__first-frames.md: a Turkish summary of six lines for the owner first (what he is looking at; what strangers said in their own words; what is still weak; what happens next), then the artist's two reports and the art director's notes in short, then the tallies, then the PC brief to send (${R}/docs/handoff/briefs/street_pc_finals.md) and the pieces proposed for a second kit round.
Final answer: the Turkish summary, then five lines in English for the director (scores; did each frame's hour read; the single most useful next change; which pieces to regenerate; anything that went wrong).

THE STRANGERS' ANSWERS: ${JSON.stringify(blind, null, 1)}

THE ART DIRECTOR'S NOTES: ${JSON.stringify(notes, null, 1)}

THE ARTIST'S SECOND REPORT:
---
${second}
---`, { label: 'recorder', phase: 'Report', model: 'opus' })
return { ok: true, notes, blind, report, second }
