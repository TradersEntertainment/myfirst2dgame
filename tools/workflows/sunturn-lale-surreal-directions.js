export const meta = {
  name: 'sunturn-lale-surreal-directions',
  description: 'The owner proposed a surreal, stylized heroine (as the game Journey is surreal) instead of a realistic generated woman: a research scout and a frames kit, four designers each building one direction as a real 3D figure in the same frames, strangers with no project context judging each, two adversarial critics, and one sheet for the owner to choose from',
  phases: [
    { title: 'Ground', detail: 'principles from art and games (what to learn, what to stay clear of); a shared frames kit and the realistic baseline' },
    { title: 'Directions', detail: 'four designers, one direction each: design page, 3D figure built by code, the same seven frames' },
    { title: 'Strangers', detail: 'three viewers with no project context per direction, and the baseline' },
    { title: 'Critics', detail: 'the owner\'s critic and the production critic attack every direction' },
    { title: 'Sheet', detail: 'one comparison sheet and a Turkish page for the owner; a generation brief for the PC' },
  ],
}

const R = '/home/user/myfirst2dgame'

const COMMON = `You work on SUNTURN (Gündöndü) in ${R}: an atmospheric 2.5D side-on game FOR ADULTS (Unreal Engine 5; characters and pictures built through a Blender pipeline driven by Python). One town, Saatli, on the Aegean, in the autumn of 2004; a story about time, loss and letting go. Its mechanic: every flame keeps the hour it was lit in (pools of morning, noon, dusk carried into the night). Its premise: in this town everyone's morning self and evening self have come apart; the evening halves walk the street at night as dark cloth figures (karaltılar) and the heroine brings each back to its person. The heroine, Lale, is a night nurse of 31 who came home the morning after her grandfather's funeral; he was the town's timekeeper; she wears his old overcoat and carries his lamplighter's pole. By evening she runs, jumps, vaults off lamp posts and strikes lamps and iron with the pole; by morning she solves puzzles of light. This is a real, wanted job.

WHAT HAPPENED. Until this morning her look was "cinematic, naturalistic": eight realistic models were generated and 24 strangers judged them (${R}/docs/handoff/reports/lale__round1-selection.md: read sections 3 to 6). Result: every face is a waxy stock 3D head nobody remembers, the hair is a plastic helmet, fingers are fused, the coat is welded to the legs, at game size by night almost nobody can say she is a woman, and everybody remembers the tortoise beside her and not her. THEN THE OWNER SAID (translated from Turkish, 2026-11-28): "We could make Lale a bit surreal, like in the game Journey - what do you say?" The director's answer was yes, in our own way: take the PRINCIPLE (the figure is its silhouette, its cloth and one accent; the face is reduced; the body is designed, not scanned), never the character. This round shows the owner what that could be, as pictures he can choose from. If she changes, the townspeople follow in the same language.

BINDING, WHATEVER THE DIRECTION:
- ADULT. Never cute: no big head, no big eyes, no toy or figurine proportions, no pastel sweetness, no mascot. An earlier critic called the first look of this game "a baby's game"; the owner then demanded an adult, deep game where "art stands in front". Abstraction must read as elegance and gravity (think of sculpture, painting, costume), never as simplification for children. Adult proportions (about 7.5 to 8.5 heads; elongation is allowed).
- SHE IS A PARTICULAR WOMAN, and must read as a woman at game size by night (the figure about 194 px tall in a 1920 x 1080 frame; and at 40 px) without relying on a realistic face.
- SHE HAS ARMS AND HANDS, and they act: this game is played with her hands (she strikes a match and lights a lantern, holds and swings a 1.80 m pole with a flame cup at its end, winds a clock's crank, lays a palm on a door). A figure without usable hands fails.
- WHAT STAYS FROM HER SIGNED DESIGN (${R}/docs/design/character/LALE.md, v2: read it): 1.66 m; her grandfather's man's overcoat, hem about 0.42 m above the ground, a deep back vent; long dark hair in a doubled braid loop at the nape tied with lamp wick; a narrow red band at the throat that NEVER flies (it is not a flying scarf); the pole; she mirrors with facing. Our added bones exist for motion (braid 4, strands 4, coat 16, bag 2, astrolabe 2, watch 1): say how your direction uses them, because the owner asked that "hair and such should move beautifully".
- LIGHT IS THE MECHANIC. She is lit by the game's real lights (the hour pools). If your idea makes any part of her carry or show light or colour by itself, say exactly how it stays honest to "the flame is the visible sun of its pool", how bright it may be, and why it helps the player.
- SHE MUST NEVER READ AS A KARALTI (${R}/docs/design/character/KARALTI.md section 1: dark clinging cloth, no feet, no shadow, fire does not land on it). She has feet on the ground, a shadow, a red point, a loop of hair, and a long vertical with a light at its end.
- ORIGINAL. Learn principles, never copy. Stay clear, by name, of: the traveller of Journey (pointed cowl, dark face with two lit eyes, armless robe, a long flying scarf with glyphs), the girl of Gris, the boy of Inside or Limbo, the masked rider of Sable, the hunter of The Pathless, the children of Sky, the figures of Monument Valley, Momo's tortoise. A direction that two strangers out of three name as one of these is dead.
- TRUE TO THE PLACE: an Aegean hill town of Turkey, 2004. Nothing orientalist, nothing "exotic", no folkloric costume, no headscarf-as-mystery; nothing a Turkish player would wince at.

HOUSE RULES. Python: /opt/sunturn/venv/bin/python (bpy 5.3 with Cycles on the CPU, numpy, pillow, scipy). The machine has 4 cores, NO GPU, and is shared with other renders: 'nice -n 10', two threads, never two renders at once from you, develop at small sizes and few samples, leave no process running, and do not end your turn while a render runs. Open EVERY picture you make (Read tool) and say frankly what you see, including what is ugly; never describe a picture you did not open. Write only in the folders your task names. No git command that changes state. NEVER put the owner's, the project's, the town's or the characters' names into a web search or any outside service; generator-facing text uses generic words only. Owner-facing text is Turkish first, with the right letters.`

// ---------------------------------------------------------------- Ground
phase('Ground')
const ground = await parallel([
  () => agent(`${COMMON}

YOUR TASK: the PRINCIPLES scout. Two pages that the four designers read before they draw, written to ${R}/docs/design/character/surreal/PRINCIPLES.md (create the folder). You may search the web with generic terms (never our names). Be concrete and visual; no essay.
1. WHY ABSTRACTION CAN BE ADULT. From figures that are reduced and yet grave: Aegean Cycladic idols (and what is known of their lost paint), Brancusi's heads, Modigliani's and El Greco's elongation, Ottoman and Persian miniature's flat colour planes, shadow theatre's pierced leather lit by a flame (the principle of a figure made visible by one light, not its comic figures), mourning dress and the bell silhouettes of coats and cloaks, the "weeping" crown imperial (ters lale, Fritillaria imperialis: a bell flower that hangs its head, in Anatolia a flower of grief; the heroine's name means tulip). For each: the one principle a character designer can use, in a sentence, and the trap (where it turns kitsch, exotic or childish).
2. HOW THE BEST ATMOSPHERIC GAMES REDUCE A FIGURE (side-on or small on screen): what carries identity when the face is 20 pixels (silhouette, one accent colour, cloth, gait, a carried object, light), how each of the named games listed in the rules above does it IN PRINCIPLE, and for each what is so distinctive that we must not go near it (a short "keep clear" list with the exact visual signature).
3. WHAT MAKES A REDUCED FIGURE READ AS A WOMAN, AS AN ADULT, AS A WORKER (a nurse) at 194 px and at 40 px without a face: proportion, centre of mass, hair mass and nape, shoulder and hip, hem, gait.
4. TEN CONCRETE DO / DON'T LINES for our four designers, and five questions a critic should ask of every direction.
Final answer: the document's content.`, { label: 'principles scout', phase: 'Ground', model: 'opus' }),

  () => agent(`${COMMON}

YOUR TASK: the FRAMES KIT, so that four designers' figures are judged in exactly the same pictures, and the realistic BASELINE in the same frames.
You write ONLY in ${R}/pipeline/_explore/lale_surreal/kit/ (code, README.md) and ${R}/previews/character/surreal/_baseline/ and ${R}/previews/character/surreal/_kit_check/.
Read first: ${R}/pipeline/character/README.md and the code of ${R}/pipeline/character/ (stage.py: the night street, the atelier, the tortoise with its lantern; key.py: the kneeling cover; board.py; pose.py). ANOTHER TEAM IS EDITING those files right now: do not edit them; import what is stable or copy what you need into your kit so that the kit does not break when they change.
BUILD: a small module 'frames.py' in your folder with one entry point a designer can call from their own build script:
    render_all(build, key, out_dir, quality='draft'|'final')
where build(pose) is the designer's function that creates the figure's Blender objects for a named pose in a fresh scene, standing on the ground plane z = 0, at the origin, facing +X (say in the README exactly which axis is which and how big 1 unit is), for poses 'stand', 'run' (a passing pose of a run to the right), 'jump' (apex, knees drawn, coat open), 'strike' (the pole swung in a horizontal sweep at a lamp), 'kneel' (on one knee, lighting a small lantern on the ground with a match), and 'turn' (the neutral stand used for the turnaround). The kit adds the world and the light and writes, identically for everyone:
  F1_night_stand.jpg  1920 x 1080: a plastered street wall at night with one warm lamp pool and cool moonlight, the figure about 194 px tall, standing, side-on (the game camera);
  F2_night_run.jpg    the same frame, the run pose;
  F3_day_stand.jpg    the same framing by day against a mid-value wall;
  F4_cover.jpg        the kneel pose from three-quarter front, a lit match at the lantern (the light AT the flame, nothing self-lit by the kit), a wall with a shutter and a stone step behind, out of focus; 1600 x 2000 or 1920 x 1080, you decide and keep it the same for all;
  F5_turnaround.jpg   front, side, back, three-quarter in the atelier (neutral grey, soft key);
  F6_head.jpg         the head and shoulders three-quarter, left half in plain light, right half by one low flame;
  F7_silhouettes.png  black on mid-grey: stand, run, jump, strike, kneel in a row at 194 px tall, and the same row at 40 px;
  F8_hours.jpg        the stand pose three times in three pools of light (cool pre-dawn, noon, the amber of sunset), for directions whose idea reacts to the hour;
and a contact sheet 'sheet.jpg' of all eight with small captions (fonts only from ${R}/pipeline/ui/fonts/).
'draft' must render all eight in under about ten minutes in total on this machine (small sizes, few samples, denoise); 'final' is for the owner's PC (an RTX 3090): read SUNTURN_RENDER_DEVICE / SUNTURN_RENDER_QUALITY as the character studio does, and use no '/tmp' or '/opt' literals outside tempfile and environment defaults, so that it runs on Windows.
The kit also offers the lantern-on-the-ground and the tortoise as optional props for the kneel (the designer chooses), a simple pole prop (1.80 m, a cup at one end, with an optional small flame light) that a designer may use or replace, and a helper that returns the joint positions of our skeleton for each pose (from ${R}/Sunturn/Content/Sunturn/Data/rigs/lale_draft.json and the studio's pose files if they are usable; otherwise a hand-measured table for the six poses at 1.66 m: say which) so that designers can hang their forms on the right joints.
PROVE IT with a plain mannequin (capsules and a cone coat) through render_all in draft: open every frame, fix what is wrong (is the figure 194 px? is the lamp pool readable? is the cover a place and not a void?), and leave that run in ${R}/previews/character/surreal/_kit_check/.
THE BASELINE: the realistic round-1 finalist "h" (${R}/pipeline/_explore/lale_round1/lale_r1_h/ rigged_export.glb or rigged.glb; pictures in ${R}/previews/character/lale_r1_h/). Put it through the SAME frames if you can pose it with the studio's tools within the time (stand, run, kneel at least); where you cannot, copy the nearest existing round-1 picture and label it. Write the frames to ${R}/previews/character/surreal/_baseline/ with the same file names. Also prepare a neutral folder for strangers: a fresh folder directly under /tmp whose name says nothing (for example /tmp/s_<six random letters>), holding copies named 1.jpg (F1), 2.jpg (F3), 3.jpg (F4), 4.jpg (F5), 5.jpg (F6), no text in them.
Final answer (plain text): the first line exactly 'BLIND_FOLDER baseline /tmp/<folder>'; then the README's content (the exact call, the axes, the poses, the joint helper, the props), what you saw in the mannequin's frames, draft timings, and what of the baseline is real and what is borrowed.`, { label: 'frames kit and baseline', phase: 'Ground', model: 'opus' }),
])
const principles = ground[0] || '(the principles scout returned nothing; work from the rules above)'
const kit = ground[1] || '(the frames kit returned nothing: build your own frames, the same eight as described: night stand and run at 194 px, day, cover, turnaround, head, silhouettes at 194 and 40 px, three hours)'

// ---------------------------------------------------------------- Directions
const DIRS = [
  { key: 'ters_lale', name: 'Ters Lale (the bell)', thesis: `CLOTH FIRST. The figure is its coat: her grandfather's overcoat as a hanging bell, the silhouette of the crown imperial that hangs its head (ters lale, in Anatolia a flower of grief; her name means tulip), with the dark hair mass and the braid loop above it like the flower's tuft. The face is small and mostly in the shadow of the turned-up collar and the hair; identity is the bell, the loop, the red point at the throat and the long pole. And the coat's LINING carries the hour she is carrying on her pole: when the bell opens in a run, a jump or a turn, the inside shows that hour's colour (cool pre-dawn, noon's pale gold, sunset's amber), the game's own answer to a scarf that tells the player something, and a reason for the cloth to move. Decide how the lining shows colour honestly (lit by her own carried flame through the open front? a woven sheen? a small controlled glow?) and prove it in F8.` },
  { key: 'mermer', name: 'Mermer (the idol)', thesis: `FORM FIRST. Aegean sculptural reduction: she is carved, not scanned. The head is a calm ovoid with a nose ridge and the shadow of a brow, in the family of the Cycladic marble idols of this very sea (which were once painted: eyes, brows, marks, now faded to ghosts). Her features are such paint ghosts: almost nothing in cool or flat light, and in warm firelight the faint drawn eyes and brows appear. Hands are simple but real, with a thumb and a grip. The body is planes and long curves under the coat; matte, mineral surfaces that take the game's light beautifully. Decide how far the reduction goes on the body, how hair is a carved mass with the braid loop as its one free element, and prove the face in F6 (plain light against flame).` },
  { key: 'boya', name: 'Boya (the painted figure)', thesis: `SURFACE FIRST. She is three-dimensional but painted: every surface a few planes of opaque colour as in gouache or tempera, edges found by value and not by outline, the face made of four or five strokes (the brows, the shadow of the eyes, the nose's plane, the mouth), the coat's wool a field of broken dark strokes, no skin pores, no photographic texture anywhere. A figure who has stepped out of the painting that the town's backdrops are (the director's rule: "the backdrop is a painting"). She must still take the game's moving light: decide how painted planes and real light live together (paint the local colour and let light do the rest? bake a painter's key into her? a shading rule?) and prove it in F1, F3 and F8.` },
  { key: 'serbest', name: 'Serbest (your own)', thesis: `YOUR OWN SURREAL IDEA, grown from THIS story and no other: the two selves of morning and evening; hours that fires keep; a woman who left at eighteen on the 05:30 bus and came back at thirty-one to wind a stopped clock; the ending in which she sees her eighteen-year-old self onto that bus and lets her go (${R}/docs/design/saatli/FINALE.md). Seeds you may take or leave: her shadow does not belong to this hour (it falls as if lit by the hour she carries, or it is the girl she was); she is seen doubled at a seam of two lights; a part of her is drawn only where firelight touches. It must be one clear visual idea a stranger can say back in a sentence, it must make the player's hands and eyes do something, and it must not need a paragraph to explain. Prove it in the frames where it lives.` },
]

function folderOf(text, key) {
  const re = new RegExp('BLIND_FOLDER\\s+' + key + '\\s+(\\/tmp\\/[A-Za-z0-9_\\-]+)')
  const m = re.exec(text || '')
  return m ? m[1] : null
}

function questionnaire(folder) {
  return `Please look at five pictures in the folder ${folder}, one at a time, in this order: 1.jpg, 2.jpg, 3.jpg, 4.jpg, 5.jpg. Open only these five files and nothing else on this machine. Answer the questions for a picture before you open the next one. We are not telling you what the pictures are; there are no right answers; answer frankly in your own words.

Picture 1 (look at it as it is; do not zoom or enlarge):
 a. What do you see, and what is happening? Two sentences.
 b. The small figure: a man or a woman? How sure (sure / fairly sure / guessing)? What tells you?
 c. What kind of thing is this picture from, and who is it made for: small children, teenagers or adults? Why?

Picture 2:
 d. The small figure here: a man or a woman, and how sure?

Picture 3:
 e. What is happening here?
 f. What would you still remember of this picture in a week?
 g. Does it remind you of any existing game, film, book or artwork? Name it and say exactly what is similar. If nothing, say nothing.

Picture 4:
 h. Who is this: sex, age, what work might they do, where and when do they live?
 i. Does this figure look designed on purpose and finished, or unfinished or cheap? What looks wrong?

Picture 5:
 j. Describe the face in your own words.
 k. How does it make you feel? One or two words.

Last:
 l. From 1 (a student's first character) to 10 (the best-designed characters of the atmospheric games you know), what score do you give this figure's design, and which one change would raise it most?

Give your answers as plain text labelled by letter. Do not add anything else.`
}

phase('Directions')
const designs = await pipeline(
  DIRS,
  d => agent(`${COMMON}

YOUR TASK: you are one of four character designers, each building ONE direction of the surreal heroine as a real figure in the same frames, so that the owner can choose with his eyes. Your direction: **${d.name}**.
${d.thesis}

READ FIRST: ${R}/docs/design/character/LALE.md (who she is and what stays); ${R}/docs/handoff/reports/lale__round1-selection.md sections 3 to 6 (what strangers said of the realistic models); ${R}/docs/design/character/KARALTI.md section 1 (what she must never be mistaken for); ${R}/docs/design/DIRECTION_V2.md section 4 (the look: adult, art in front, the backdrop is a painting); the principles the scout wrote for you and the frames kit, both below.

YOU WRITE ONLY in ${R}/pipeline/_explore/lale_surreal/${d.key}/ (code: build.py and helpers), ${R}/previews/character/surreal/${d.key}/ (pictures) and the file ${R}/docs/design/character/surreal/${d.key}.md.

DELIVER, in this order (the owner is at his desk waiting: the first look comes early):
1. WITHIN YOUR FIRST 40 MINUTES: ${R}/previews/character/surreal/${d.key}/first_look.png - her silhouette in three poses (stand, run, kneel) at 194 px and one rough night frame, however rough. Then go on.
2. THE FIGURE, built by code in Blender (build.py with a function build(pose) as the frames kit expects): real geometry you design (curves, lofted and subdivided surfaces, sculpted primitives, cloth shapes with folds you place on purpose; not a generated human, not a mannequin of capsules), hung on the joint positions the kit gives, in the poses stand, run, jump, strike, kneel and turn. Static posed builds are enough (no rig), but every pose must respect her 1.66 m and her joints, the coat must hang and open as cloth would in that pose (author it: the bell on take-off, the vent parting in the run, the hem pooling in the kneel), the braid loop and the red band must be there, the pole in her hand where the pose has it. Materials that take light well; nothing self-lit unless your idea is exactly that (then keep it honest and say how bright).
3. THE FRAMES: all eight of the kit, draft quality, plus any extra frame your idea needs to be understood. Open each one. Then IMPROVE: at least two rounds of looking and changing, like an artist, with what you changed and why. Judge yourself by the binding rules: adult? a woman at 194 px by night and at 40 px? hands that act? never a karaltı? clear of the named games?
4. ONE TOWNSPERSON in the same language: the baker Rahmi (a heavy man of about sixty in a white cap and apron, who kneads at four in the morning), standing beside her in one extra night frame 'F9_with_baker.jpg', to prove that the language carries a cast and that the two cannot be confused.
5. THE DESIGN PAGE (${R}/docs/design/character/surreal/${d.key}.md), one to two pages, a Turkish paragraph for the owner first: the idea in one sentence a stranger could say back; the silhouette rules at 194 and 40 px; the face; the cloth and which of our spring chains move what; the accent; what exactly is surreal and why it belongs to this story; how each verb reads (run, jump, vault, strike, kneel and light a match, wind a crank); morning against evening; how she stays apart from the karaltılar and the living; whether the tortoise stays a real animal beside her; how it would be built for the game (which parts by code, which could come from a generator: give at most two generator prompts in generic words, no names), how it is shaded in a real-time engine under moving lights; the three biggest risks; what you would do with one more day.
6. FOR THE STRANGERS: copy F1, F3, F4, F5 and F6 into a fresh folder directly under /tmp whose name says nothing (for example /tmp/s_<six random letters>), named 1.jpg, 2.jpg, 3.jpg, 4.jpg, 5.jpg in that order, with no text or caption in them.

FINAL ANSWER (plain text; it is read by two critics and the director): the first line exactly 'BLIND_FOLDER ${d.key} /tmp/<your folder>'; then the idea in one sentence; what you see in each frame, frankly, including what fails; your own verdict on each binding rule; the design page's content; the list of files.

=== THE SCOUT'S PRINCIPLES ===
${principles}

=== THE FRAMES KIT ===
${kit}`, { label: `design:${d.key}`, phase: 'Directions', model: 'opus' }),

  async (report, d) => {
    if (!report) return { key: d.key, name: d.name, report: null, blind: [] }
    const folder = folderOf(report, d.key)
    if (!folder) { log(`${d.key}: no blind folder in the designer's answer`); return { key: d.key, name: d.name, report, blind: [], folder: null } }
    const answers = await parallel([1, 2, 3].map(v => () =>
      agent(questionnaire(folder), { agentType: 'Explore', label: `blind:${d.key}:V${v}`, phase: 'Strangers' })))
    return { key: d.key, name: d.name, report, folder, blind: answers.map((a, i) => ({ viewer: i + 1, answer: a })) }
  }
)

phase('Strangers')
let baseline = { key: 'baseline', name: 'Gerçekçi (the realistic model of round 1)', blind: [] }
const bfolder = folderOf(kit, 'baseline')
if (bfolder) {
  const answers = await parallel([1, 2, 3].map(v => () =>
    agent(questionnaire(bfolder), { agentType: 'Explore', label: `blind:baseline:V${v}`, phase: 'Strangers' })))
  baseline.blind = answers.map((a, i) => ({ viewer: i + 1, answer: a }))
  baseline.folder = bfolder
} else { log('baseline: no blind folder from the frames kit') }

const done = designs.filter(Boolean).filter(x => x.report)
log(`${done.length} of ${DIRS.length} directions delivered`)

const DOSSIER = done.map(x => `##### DIRECTION ${x.key}: ${x.name}
--- the designer's report ---
${x.report}
--- three strangers (verbatim) ---
${JSON.stringify(x.blind, null, 1)}`).join('\n\n') + `

##### BASELINE: the realistic model of round 1, in the same frames (${R}/previews/character/surreal/_baseline/)
--- three strangers (verbatim) ---
${JSON.stringify(baseline.blind, null, 1)}`

// ---------------------------------------------------------------- Critics
phase('Critics')
const CRIT = {
  type: 'object',
  properties: {
    ranking: { type: 'array', items: { type: 'string' }, description: 'direction keys, best first; include "baseline" where it belongs' },
    per_direction: { type: 'array', items: { type: 'object', properties: {
      key: { type: 'string' }, verdict: { type: 'string' }, strongest: { type: 'string' }, fatal_or_worst: { type: 'string' },
      strangers_say: { type: 'string' }, fixes: { type: 'array', items: { type: 'string' } } },
      required: ['key', 'verdict', 'strongest', 'fatal_or_worst', 'strangers_say', 'fixes'] } },
    hybrid: { type: 'string', description: 'if the best answer is a combination, which parts of which, and why they do not fight' },
    for_the_director: { type: 'string' },
  },
  required: ['ranking', 'per_direction', 'hybrid', 'for_the_director'],
}

const critics = await parallel([
  () => agent(`${COMMON}

YOUR TASK: you are THE OWNER'S CRITIC. The owner is a Turkish first-time game maker with taste and no patience for the generic; he once passed on a critic's words ("this looks like a baby's game") and demanded an adult, deep game in which art stands in front and nothing is without detail; this morning he asked for a surreal heroine "like in Journey". Four designers have each built one direction; strangers looked at each. You change no file. Open EVERY picture yourself (${R}/previews/character/surreal/<key>/F1..F9, first_look, and the baseline in ${R}/previews/character/surreal/_baseline/) before you judge; assume the designers' reports are optimistic.
Judge each direction, and the baseline, as he would and as a seasoned character art director would: Would he say "oha" or shrug? Is it adult, or is any part of it cute, toy-like, mascot-like, student work? Is it OURS, or does it lean on a famous figure (read the strangers' answers to question g; name every resemblance you yourself see)? Does it still carry a thirty-one-year-old nurse who buried her grandfather, or has she become a symbol with nobody inside? Is she a woman at game size by night (questions b and d)? Would a Turkish player wince at anything (false folklore, exoticism)? Is the surreal idea one a stranger can say back in a sentence, and does it make the game better to PLAY, not only to look at? What is beautiful here that must not be lost? Which single direction, or which combination, should he be shown first, and what must be fixed before he sees it?
${DOSSIER}`, { label: 'critic: the owner', phase: 'Critics', model: 'opus', schema: CRIT }),

  () => agent(`${COMMON}

YOUR TASK: you are THE PRODUCTION CRITIC: a technical art director who has shipped stylized characters in real-time engines. Four designers have each built one direction of a surreal heroine; strangers looked at each. You change no file. Open the pictures and READ THE BUILD CODE of each direction (${R}/pipeline/_explore/lale_surreal/<key>/build.py) before you judge.
For each direction and the baseline: Can this be made into the game's real character with what this project has (a Blender pipeline driven by code, a mesh generator that makes realistic or stylized bases with fused fingers and helmet hair, a 3D-capable PC for renders, NO human modeller or painter unless the owner pays one; Unreal Engine 5 with dynamic lights whose colour is the gameplay; characters posed by our own core through bone transforms, with spring chains for braid, strands and 16 coat joints)? How does it deform in a run, a jump, a vault, a kneel: where will the cloth break, and does the design hide or expose that? How is it shaded under moving coloured lights without a custom renderer, and does any self-lit or colour-carrying part break the readability of the hour pools (the mechanic) or the rule that the flame is the visible sun of its pool? What does a cast of twelve townspeople cost in this language compared with the realistic route? Is the face workable in close-up (the cover, the last scene) without facial animation? What is the cheapest experiment that would prove or kill each direction in the real engine? Rank them by "most beautiful result we can actually finish", and say which parts of different directions can be combined without fighting.
${DOSSIER}`, { label: 'critic: production', phase: 'Critics', model: 'opus', schema: CRIT }),
])

// ---------------------------------------------------------------- Sheet
phase('Sheet')
const sheet = await agent(`${COMMON}

YOUR TASK: the CHARACTER LEAD who puts the four directions in front of the owner. You write ONLY: ${R}/previews/character/lale_surreal_yonler.jpg (the comparison sheet), ${R}/previews/character/surreal/yonler_1920.jpg (a smaller copy), ${R}/docs/design/character/SURREAL.md, ${R}/docs/design/character/SURREAL_TR.md, ${R}/docs/design/character/lale_surreal_gen.json, ${R}/docs/handoff/briefs/lale_surreal_pc.md, ${R}/docs/handoff/reports/lale__surreal-directions.md, and helper code in ${R}/pipeline/_explore/lale_surreal/sheet/.
1. THE SHEET (Pillow; fonts only from ${R}/pipeline/ui/fonts/; dark neutral ground): one column per direction and one for the realistic baseline, the same rows for all (night at game size F1 uncropped-but-scaled and a 1:1 crop around the figure; the run F2 crop; the cover F4; the head F6; the silhouettes F7; the hours F8 where it matters; the baker frame F9 small). Turkish column titles and one Turkish line under each ("fikir tek cümlede"), nothing else written on it. Open it and fix it until a person can compare the columns at a glance.
2. SURREAL_TR.md (one page, plain Turkish, no jargon, for a beginner): what each direction is in two lines, what strangers said of each in their own words (man or woman at game size; for children or adults; what it reminded them of; what they would remember; the scores), what the two critics say, your recommendation in one paragraph (one direction or a named combination) with what is still wrong in it, and the one question he should answer by eye. If nothing here is good enough to be the heroine yet, say so plainly.
3. SURREAL.md (English): the same in full, the binding rules restated, per direction the facts (blind tallies as numbers, the critics' fatal points, the fixes), the recommended next round (what to build next, by whom, on which machine), what in LALE.md and ROUND2.md would change if the owner says yes, and what it means for the townspeople and for the karaltılar.
4. THE PC ROUND for the next step: lale_surreal_gen.json (in the form of ${R}/docs/design/character/lale_round2.json: at most six generator prompts in generic words for the recommended direction(s), with negative prompts and settings, plus the exact commands to render each direction's frames at final quality on the owner's PC GPU through the frames kit) and the brief ${R}/docs/handoff/briefs/lale_surreal_pc.md in the form of ${R}/docs/handoff/briefs/lale_round2_pc.md (credits rule included: never work around a permission block). No name of the game, the town, the owner or the characters in any prompt.
5. The report file (lale__surreal-directions.md): what was made, the tallies, the critics, your recommendation, what is unverified.
Final answer: the Turkish page's content, then five lines in English for the director (the recommendation, the strongest objection to it, what to send to the PC, what to ask the owner).

THE TWO CRITICS:
${JSON.stringify(critics, null, 1)}

${DOSSIER}`, { label: 'sheet for the owner', phase: 'Sheet', model: 'opus' })

return { directions: done.map(x => ({ key: x.key, name: x.name, folder: x.folder, blind: x.blind })), baseline, critics, sheet }
