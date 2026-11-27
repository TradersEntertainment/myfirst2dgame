export const meta = {
  name: 'sunturn-lale-design-1',
  description: 'The main character\'s look, with every effort: a design document for Lale, eight distinct design variants with exact generator prompts, three adversarial critics, a revision, and the protocol for judging the first round of models',
  phases: [
    { title: 'Design', detail: 'who she is in body, clothes, silhouette and motion; eight variants with prompts', model: 'opus' },
    { title: 'Critique', detail: 'the owner\'s critic; the animator and technical artist; truth and originality', model: 'opus' },
    { title: 'Revise', detail: 'the binding design document, the round-1 generation plan, the judging protocol', model: 'opus' },
  ],
}

const REPO = '/home/user/myfirst2dgame'
const OUT = `${REPO}/docs/design/character`

const GAME = `
THE GAME. GÜNDÖNDÜ / SUNTURN is an atmospheric 2.5D side-on game FOR ADULTS (Unreal Engine 5), about time, loss
and letting go. Its rule: "Ateş, yakıldığı saati unutmaz" - every flame keeps the hour it was lit in, and what
its light touches lives by that hour. Its premise ("İki Ruh"): in the town of Saatli the morning and the
evening have come apart since the timekeeper died, and with them every person's morning soul and evening soul;
mornings are for thinking, evenings for moving; Lale reunites the halves with fire she carries.

THE OWNER'S INSTRUCTION FOR THIS TASK (translated): "Have you prepared the visual of our main character? I want
you to go to extreme lengths over it." The owner's standing rules: it must not look like a children's game;
story and world are for adults; never a moment without art and detail, with details for those who look; the
art stands in front; hair and cloth must move beautifully when she moves; the game must be FUN in the hand
(she runs, jumps, strikes with a lamplighter's pole, in combos).

THE CHARACTER. Lale, thirty-one, a night nurse on a medical ward in Istanbul, raised from the age of seven by
her grandfather Sabri Usta - Saatli's last timekeeper, who wound the tower clock every dawn and lit a lantern
every dusk - in a house with meals on time and no conversation. She left at eighteen on the 05:30 bus without
a goodbye and did not come back while he lived; she arrives the morning after the funeral. She inherits his
old tortoise Lokum (a small brass candle lantern strapped to his shell), his astrolabe, his notebook and his
lamplighter's pole.

READ, in this order: ${REPO}/docs/design/DIRECTION_V2.md (binding direction; section 4 with 4.6, 4.6b, 4.6c),
${REPO}/docs/design/PREMISE_V3.md (the premise; her own split; the pole), ${REPO}/docs/design/DIRECTOR_NOTES.md,
${REPO}/docs/CHARACTERS.md (what the writers say about her and the others tonight), ${REPO}/docs/GAME_BIBLE.md
(her story), ${REPO}/docs/ART_DIRECTION.md (people, palette, the chroma ceiling, camera; section 11: how to
prompt the outside 3D generator and its negative prompt), ${REPO}/pipeline/_explore/tripo_eval/EVALUATION.md
and ${REPO}/pipeline/_explore/tripo_test2/REPORT.md and tripo_test3 (what that generator really does: adult
realistic bases from text; it does not obey small details; hair comes as a sculpted mass; it rigs to an
80-joint skeleton with Unreal's mannequin names; it has image-to-3D, multi-view-to-3D and retexturing), and if
they exist ${REPO}/docs/design/action/research_feel.md and research_strike.md (what a body needs to read well
in motion). LOOK at the first draft of her, rendered in our own light: ${REPO}/previews/character/lale_taslak_0.jpg
(a generated base: competent and anonymous - a mannequin in a coat; no one would remember her), and at the
other people the generator has made for this world: ${REPO}/previews/_explore/tripo_eval/tripo_set3_look_frame_assets.jpg.

Ground rules: Sunturn is original - never copy an existing character's look. Owner-facing text is Turkish
first. Never put the owner's or the project's name into a web search. You write only the files your task
names; no git command that changes state.
`

const DESIGN_PROMPT = GAME + `
## Your task: you are the CHARACTER DESIGNER - make Lale a person someone would remember
A character design for an adult game is not a costume: it is a set of decisions about a person, each of which
a stranger can read at a glance, and each of which pays off somewhere in the game. You have four clients at
once: the story (who she is), the camera (she is about 18 percent of the frame height, 16 metres away, in a
hushed palette, often at night), the hands (she runs, jumps, vaults and strikes with a pole: her silhouette
must read in motion, and her hair and cloth are the motion lines), and the pipeline (her base is generated
from text or images by an outside tool, rigged to 80 joints, then given extra bones by us for hair and cloth).

### Deliver
1. ${OUT}/LALE.md - the design document:
   - Who she is in the BODY: age that shows, posture of someone who has worked nights for ten years, hands of a
     nurse, how she stands when she thinks nobody looks; her face (specific: what kind of face, what it does
     when she is moved and does not want to show it) - and what is deliberately NOT designed (no glamour, no
     action-heroine armour, no cuteness).
   - What she WEARS and why, piece by piece, with the wear on each and one secret per piece for those who look
     (the owner's rule): what she had on when she got on the night bus; what of his she puts on in Saatli and
     when (his lamplighter's coat? his gloves?) so that her look changes with the story; what she carries (the
     Book of Hours, the astrolabe at her hip, the pole, a nurse's fob watch pinned upside down on her chest is
     the kind of object worth considering - time worn so that only she can read it).
   - Her SILHOUETTE at thumbnail size, standing and in motion: the three shapes a stranger would draw from
     memory; how she differs from every other person in the game; the one saturated colour and where it sits.
   - What MOVES (the owner asked for it by name): hair (decide its form for motion - a long braid, a loose
     tail, strands - and how it is tied by morning and by evening), scarf, coat tails, bag, the pole's wick
     and flame; for each: how many bones, where it hangs from, what it does in a run, a jump, a landing, a
     turn, a strike, in wind; what must never happen (a statue with sliding feet; cloth through the body).
   - Morning and evening: the premise splits everyone; show how HER look carries both halves (what changes
     between her morning self and her evening self - worn differently, lit differently, never a costume swap).
   - The pole: her signature object, designed as carefully as she is (length, weight, the wick, the hook, the
     snuffer, the wear of his hands on it, how it rides when she walks and when she runs).
   - Lokum next to her: the pair as one composition (scale, rhythm, the two lights).
   - Ten poses that define her, in words precise enough to pose a rig (standing at his door; kneeling to light
     the tortoise's lantern; the first step of a run; the vault; the strike at a lamp in the air; the landing;
     turning the astrolabe; putting a flame out; sitting on his step at dawn; winding the clock).
2. EIGHT VARIANTS for the first round of generation, ${OUT}/lale_round1.json - not eight colourways: eight
   different ANSWERS to "who is she at first glance", each defensible from the story, each with a one-line
   idea, the full generator prompt (written with the vocabulary and the negative prompt of ART_DIRECTION
   section 11; realistic adult proportions; a true A-pose with arms 40 degrees down and open hands; hair
   described so that it can be separated later; no props in the hands; generic words only - never the game's
   or the character's name), the settings (family hd, newest version, texture and PBR on, face limit, texture
   quality, whether to try image-to-3D or multi-view from one of our own renders), and what to check in the
   result. Plus three prompts for the pole and two for her bag as separate objects.
3. ${OUT}/LALE_TR.md - half a page of plain Turkish for the owner: who she is to look at, what will be tried in
   the first round, and what they will be shown.

You write only inside ${OUT}/.

Final answer (plain text): her design in ten lines; the eight variants in one line each; what you are least
sure of.
`

const FINDINGS = {
  type: 'object',
  properties: {
    verdict: { type: 'string' },
    findings: {
      type: 'array',
      items: {
        type: 'object',
        properties: {
          where: { type: 'string' }, severity: { type: 'string', description: 'breaks | hurts | polish' },
          title: { type: 'string' }, detail: { type: 'string' }, fix: { type: 'string' },
        },
        required: ['where', 'severity', 'title', 'detail', 'fix'],
      },
    },
    best_things: { type: 'array', items: { type: 'string' } },
    ranking: { type: 'string', description: 'the eight variants ranked from your lens, with one line each' },
  },
  required: ['verdict', 'findings', 'best_things', 'ranking'],
}

const CRITICS = [
  { key: 'owners-critic', brief: `THE OWNER'S CRITIC. You are the person who looked at an earlier version of this game and said "this is for small children". You read novels and play the best games made. Read ${OUT}/LALE.md and ${OUT}/lale_round1.json and look again at the draft render. Is she a PERSON or a brief? Would you remember her face a week later, and from what? Is anything here a cliché of the "strong female lead", of the sad heroine, of the folkloric Turk, of the indie-game girl with a scarf? Is the red scarf a design or a habit? Does anything here still smell of a children's game - or of its opposite, fake seriousness? Does the art stand in front: is there one image of her you would put on the cover, and is it in the document? Which of the eight variants is the real one, and what would you fuse from the others?` },
  { key: 'animator', brief: `THE ANIMATOR AND TECHNICAL ARTIST. Read ${OUT}/LALE.md and ${OUT}/lale_round1.json, the generator reports and docs/TECH_SPEC.md sections 6 and 8. Judge the design for a body that must run, jump, vault and strike at 18 percent of frame height, and for a pipeline that generates a fused single mesh, rigs it to 80 joints with no hair or cloth bones, and then has to add spring chains. For each moving part: can it be built - how is the hair separated from a generated head, how many bones for braid, scarf and coat skirt, where do the weights come from, what clips through what in a vault or a kneel, what the long coat does to leg readability in a run (the classic problem), whether the pole needs sockets on hand and back. Does each prompt ask for what a generator can deliver (pose, separable hair, no fused bag)? Which variants are unbuildable or will animate badly, and what is the smallest change that saves each? What must the first round's renders include so that these questions can be answered from pictures (silhouette at game size, run-pose mock-ups)?` },
  { key: 'truth', brief: `TRUTH AND ORIGINALITY (use web search; never search for the project or the owner). Part 1 - truth: a nurse of thirty-one who works nights in an Istanbul hospital and takes the night bus to a small town in the hills above the Aegean in October, in the early 2000s; an old timekeeper and lamplighter of such a town and what his working coat, gloves and pole would really be; what a mourning household looks like. Check every piece of clothing and every object in ${OUT}/LALE.md against what such people really wore and carried, and flag costume, anachronism and exoticism; propose the truer detail. Part 2 - originality: search for well-known heroines of games, films and animation whose look this design is close to (a long coat and a red scarf, a braid as a motion line, a staff or pole, a lantern-bearer with an animal), name each neighbour, say what exactly is shared and what one change would make Lale unmistakably herself.` },
]

phase('Design')
const design = await agent(DESIGN_PROMPT, { label: 'lale:designer', phase: 'Design', model: 'opus' })
if (!design) { log('Designer failed - stopping'); return { ok: false } }

phase('Critique')
log('Three critics: the owner\'s critic, the animator, truth and originality')
const crit = (await parallel(CRITICS.map(c => () =>
  agent(GAME + `\n## Your task: you are an ADVERSARIAL CRITIC of the main character's design. Do not edit files.\n${c.brief}\nReport only real problems, quoting the passage, each with a concrete fix; list what must not be lost; rank the eight variants.`,
    { label: `critic:${c.key}`, phase: 'Critique', model: 'opus', schema: FINDINGS })
    .then(r => (r ? { lens: c.key, ...r } : null))))).filter(Boolean)
const all = []
for (const r of crit) for (const f of r.findings || []) all.push({ source: r.lens, ...f })
log(`${all.length} findings (${all.filter(f => f.severity === 'breaks').length} that break)`)

phase('Revise')
const revise = await agent(GAME + `
## Your task: you are the CHARACTER DESIGNER again - revise Lale after three critics and prepare the first round
Read ${OUT}/LALE.md, ${OUT}/lale_round1.json and ${OUT}/LALE_TR.md, then the critics' findings below (the owner's
critic; the animator and technical artist; truth and originality). For each finding: accept and change the
design, accept in part, or reject with a reason. Do not average the design into something nobody can object
to: where critics pull in different directions, choose.
Then deliver, all inside ${OUT}/:
1. LALE.md rewritten as the binding design document (keep its sections; add "Decisions after critique").
2. lale_round1.json rewritten: the EIGHT variants of the first round (replace, fuse or sharpen them using the
   critics' rankings; keep them genuinely different from one another), each with id (lale_r1_a ... lale_r1_h),
   idea, prompt, negative_prompt, settings and what_to_check; the pole and bag prompts; and "from_image": for
   two of the variants also a plan to generate from an image of ours (which render to use, or how to make it).
3. ROUND1_PROTOCOL.md: exactly what is done with the eight models when they come back - the sheets to render
   in Blender in our own light (turnaround, face, hands, the silhouette at game size next to a 0.38 m
   tortoise, a run-pose and a strike-pose mock-up if the rig allows, the same figure by lantern light at night
   and by day), the questions for blind viewers who know nothing ("who is this woman, how old, what does she
   do, where is she from, what kind of story is she in - and is this a game for children?"), the criteria and
   weights for choosing two finalists, and what the second round then does to a finalist (face at higher
   texture quality, hair as a separate piece, the coat cut for legs, the pole, extra bones, ten poses).
4. LALE_TR.md rewritten: half a page of plain Turkish for the owner.
You write only inside ${OUT}/.

FINDINGS: ${JSON.stringify(all, null, 1)}

RANKINGS: ${JSON.stringify(crit.map(c => ({ lens: c.lens, ranking: c.ranking, verdict: c.verdict })), null, 1)}

MUST NOT BE LOST: ${JSON.stringify(crit.flatMap(c => c.best_things || []), null, 1)}

Final answer (plain text, complete - it is saved as your report): Lale in ten lines; the eight round-1
variants in one line each with their ids; per finding accepted / partly / rejected in one line; the questions
only the owner can answer, each as a yes-or-no question with your recommendation.`, { label: 'lale:revise', phase: 'Revise', model: 'opus' })

return { ok: true, design, critics: crit.map(c => ({ lens: c.lens, verdict: c.verdict, ranking: c.ranking, count: (c.findings || []).length })), findings: all, revise }
