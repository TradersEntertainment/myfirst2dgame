export const meta = {
  name: 'sunturn-story-art-v2',
  description: 'Rewrite the story, the scene designs and the art direction of Sunturn for adults from the director\'s brief v2; three adversarial reviews (the owner\'s critic, facts and originality, play without icons); fix',
  phases: [
    { title: 'Gate', detail: 'wait until the director releases the revised design', model: 'haiku' },
    { title: 'Write', detail: 'story and scenes  /  art direction and technical consequences', model: 'opus' },
    { title: 'Review', detail: 'the owner\'s critic, facts and originality, play without icons', model: 'opus' },
    { title: 'Fix', detail: 'apply the findings; one coherent set of documents; the owner\'s summary', model: 'opus' },
  ],
}

const REPO = '/home/user/myfirst2dgame'
const BASE = 'bb8e678'

const PREAMBLE = `
You are working on GÜNDÖNDÜ / SUNTURN, an atmospheric 2.5D journey game FOR ADULTS built in Unreal Engine 5.
Tonight the owner changed its direction with these words (translated): "I got a criticism during production:
it must not look like a game for small children. Both the story and the world are for adults; it will be a
deep, meaningful story and game; the best of everything, AAA." The creative director answered with a binding
brief, and a design team has just revised the mechanic and the puzzles and aligned them with that brief.

FIRST read, in full and in this order:
- ${REPO}/docs/design/DIRECTION_V2.md - the director's brief (BINDING: tone, story frame, art direction; it
  overrides every older document where they disagree),
- ${REPO}/docs/design/DIRECTOR_NOTES.md if it exists - the director's latest decisions,
- ${REPO}/docs/design/MECHANIC.md - the signature mechanic, rule by rule ("Ateş, yakıldığı saati unutmaz": the
  sky keeps its hour, every flame keeps the hour it was kindled with, what its light touches lives by it),
- ${REPO}/docs/design/CHAPTERS_V2.md - every puzzle of the seven version-1 chapters, with the wrong tries,
- ${REPO}/docs/GAME_BIBLE.md, ${REPO}/docs/CHARACTERS.md, ${REPO}/docs/ART_DIRECTION.md (the bible was partly
  rewritten tonight; the other two carry a banner and are mostly OLD),
- ${REPO}/docs/chapters/*.md - the scene designs, all OLD (a children's storybook tone, picture bubbles, a
  girl and her pet): they hold layouts, routes, sizes and positions that are still valid, and a tone and
  fiction that are not,
- skim ${REPO}/docs/TECH_SPEC.md (sections 3, 6, 7, 8) and ${REPO}/docs/design/OZET_TR.md.
Look at what the game looked like until today, so that you know what is being left behind:
${REPO}/previews/_explore/style_b_fluffy/closeup.png and dawn.png (Read tool).

Ground rules:
- The mechanic's rules and the puzzle logic STAND. You may re-dress a puzzle's fiction, change who a person is
  and what a scene means, and move furniture; you may not change what the player has to do, the hours, the
  reaches or the validator's obligations. Where the fiction cannot be made to work without touching a rule,
  say so in your report instead of touching it.
- Sunturn is original. Never copy characters, names, scenes or lines from existing games, books or films. The
  brief lists what to stay clear of; add to that list when you notice a neighbour.
- Owner-facing and in-game text is Turkish first, English second. Turkish must be good literary Turkish -
  plain, exact, unsentimental - not translated English.
- Never put the owner's name, the project's name or anything that identifies them into a web search.
- You write only the files your task names. No git command that changes state. Other teams are working in
  the repository (the core in Sunturn/Source and native/, the art pipeline in pipeline/).
  To see what the people before you in this workflow changed: git -C ${REPO} diff ${BASE} --stat -- docs
- Report honestly what you did and what you are unsure about.
`

const STORY_PROMPT = PREAMBLE + `
## Your task: you are the WRITER - story, people and scenes
The brief gives the frame; you make it a story worth an adult's evening. The danger now is the opposite of the
old one: a game that is sad wallpaper - mournful, tasteful and empty. Depth is specificity: what exactly did
this man owe that woman, and what does it cost Lale to learn it.

### Deliver
1. ${REPO}/docs/GAME_BIBLE.md - complete, in one voice (the revision of tonight is a start, not a finish):
   the premise in one paragraph; what the game is about, in claims a critic could argue with; grandfather as a
   whole man (what he was good at, what he failed at, what he never said), Lale (what she wants, what she
   refuses to know), Lokum; the twelve debts of the Book of Hours as a list (place, hour, person, what he took,
   what he promised - twelve lines; seven are told in version 1, five stay as one-liners for later); for each of
   the seven chapters the short story it tells - the person, their relation to an hour, what Lale learns about
   him and about herself, and how the chapter's PUZZLES are the telling of it, beat by beat (every puzzle in
   CHAPTERS_V2 keeps its steps; give each a meaning or admit it is only a lock); the shape of the whole (what
   changes in Lale between chapters; where she holds on harder; where it turns); the ending played out beat by
   beat (the five lamps, the town at five hours, what she understands, the hand on the lantern, the dark, the
   first sunrise, the key in the clock, the last line); and the rules of the telling (no dialogue, the notebook,
   murmurs, what the camera may and may not do).
2. THE NOTEBOOK, in ${REPO}/docs/design/NOTEBOOK.md: the actual text. For each of the seven chapters, the page
   grandfather wrote (four to eight lines, spoken at the chapter's opening - a working man's precise, dry,
   observant prose about clocks, light and people; he never explains himself and never mentions feelings by
   name) and the one line Lale adds at the end. Turkish first - write it IN Turkish, then translate it into
   English faithfully. The first line of the game is fixed: "Dedem kasabanın saatini kurardı." The last is
   fixed: "Bu sabah ben kurdum." Also the twelve page headings. These lines will be recorded by a voice actor:
   read them aloud in your head; cut every word that is there to sound literary.
3. ${REPO}/docs/CHARACTERS.md - rewritten: for Lale, grandfather (seen only in traces: his hand, his chair, his
   tools, photographs turned to the wall?), Lokum, and the person of each chapter: age, body, clothes and their
   wear, how they move, what their hands do, what they look at, how they acknowledge Lale without a word, and
   the one gesture a player will remember. People of real places: get the clothes, crafts and manners of
   mid-century Anatolia, the Nile valley, Prague, a Japanese mountain temple and a northern lighthouse right,
   and avoid costume clichés.
4. ${REPO}/docs/chapters/P_saatli.md and I_kapadokya.md rewritten as SCENE DESIGNS at build detail, and
   IV_nil.md, IX_prag.md, X_japonya.md, XII_kuzey.md and a new F_saatli.md as two-page briefs: keep the valid
   layouts and positions, apply every layout change of CHAPTERS_V2, and stage every beat WITHOUT picture bubbles:
   for each interaction, wrong try and refusal say exactly what the player sees and hears that tells them what
   they need to know (a gesture, a look, an object's behaviour, a sound, the light) - if a beat cannot be
   understood without an icon, redesign the staging until it can, and list the ones you are not sure of.
   Include for each chapter: the opening image, the closing image, and the one frame that could be a poster.

You write: ${REPO}/docs/GAME_BIBLE.md, ${REPO}/docs/CHARACTERS.md, ${REPO}/docs/design/NOTEBOOK.md,
${REPO}/docs/chapters/*.md. A colleague (the art director) is rewriting docs/ART_DIRECTION.md and parts of
docs/TECH_SPEC.md at the same time: do not touch those.

Final answer (plain text, complete - it is saved as your report): what the story now is in ten lines; the seven
chapter stories in one line each; the notebook's first page in Turkish; where you changed a puzzle's fiction;
the beats you are not sure can be read without icons; what you think is still weak.
`

const ART_PROMPT = PREAMBLE + `
Then read ${REPO}/docs/STYLE_DECISION.md and ${REPO}/docs/handoff/reports/style__style_b_fluffy.md (the retired
look and its technique), ${REPO}/docs/COZYKIT.md (the asset pipeline as it stands: contract profiles
"storybook" and "cinematic", ingest of external models), ${REPO}/pipeline/_explore/tripo_test/REPORT.md and
look at ${REPO}/previews/_explore/tripo_eval/*.jpg (what the outside 3D generator the owner subscribed to
produced from toy-style prompts; a second set in the new direction is being generated tonight - if
${REPO}/pipeline/_explore/tripo_test2/ contains models or previews when you read this, look at them, and if
${REPO}/pipeline/_explore/tripo_eval/EVALUATION.md exists, read it), and the real-engine captures in
${REPO}/docs/handoff/pc_runs/2026-11-27/auto4/ (the engine's current rendering of a placeholder scene: note
what its light and depth of field do).

## Your task: you are the ART DIRECTOR - "Suskun dünya, konuşan ışık" (a hushed world; the light speaks)
Turn section 4 of the brief into a document that an artist, a generator-prompt writer, a lighting engineer and
a reviewer can each work from tomorrow, and into the technical consequences. The owner will judge the new
direction by pictures, not by this document: so everything in it must be checkable in a frame.

### Deliver
1. ${REPO}/docs/ART_DIRECTION.md - rewritten completely:
   - the picture we are chasing, in one paragraph, and what it is NOT (name the traps: toy, twee, "stylised
     game asset", desaturated-and-dull, grimdark, photo-scan collage, the miniature tilt-shift look);
   - the rules of the look as testable statements: proportion (people, animals, architecture - with numbers:
     head counts, door heights, wall thickness), surface and material (a short library: lime-washed stone, grey
     timber, hammered copper, brass, iron, wool and kilim, terracotta, glass, water, snow - how each is worn,
     its base-colour chroma range, its roughness), colour (the world's chroma ceiling in numbers; where
     saturation is allowed; a palette script of five to seven colours for each of the seven chapters, with hex
     values, that sits inside the ceiling; Lale's own colours and why they read against all seven), light (the
     key at each great hour; the colour of shadow; practicals; exposure and contrast targets so that night is
     dark AND legible; atmosphere - fog, dust, smoke, rain, snow - per chapter), camera (lens, distance, height,
     depth of field as f-stop and focus numbers that do NOT read as a miniature, parallax layers and how soft
     each may be, letterbox, what moves), composition for a side-on stage (where the eye rests, how much empty
     wall and sky, how interactables are found without UI in a hushed palette);
   - people: how a face is treated at 18 percent of frame height, hands, cloth, hair; skinned bodies and what
     animation must and must not do (no mugging, no bounce); Lokum as an animal;
   - THE HOUR-LIGHT, the one loud thing: what a pool of another hour looks like by night and by day in this
     look - the flame, the glass, the light on surfaces, the dust turning in it, the state of the things
     inside - with the seven band colours placed against the palette scripts, and what must never happen (a
     globe, a wall, a hard edge, darkening);
   - the interface as an instrument: the astrolabe, the notebook page, prompts - materials, type, sizes;
   - a guide for prompting outside 3D generators in this direction: the vocabulary that pulls toward our look,
     the words that pull toward toy or toward generic game art, negative prompts, and what to request
     technically (maps, scale, pose);
   - TEN KEY FRAMES described precisely enough to be built and to be judged (hour, place, what is in frame,
     where the light comes from, the palette, what the viewer should feel) - the first is "Saatli, 05:17: the
     lantern over the workshop door";
   - the per-asset and per-scene checklists, rewritten for this direction (reject and redo if any fails).
2. ${REPO}/docs/TECH_SPEC.md - edit ONLY these parts, minimally and exactly: section 6.1 (the asset contract
   now has profiles; give the "cinematic" profile's numbers - triangle budgets, texture kinds and sizes, material
   count - consistent with docs/COZYKIT.md, and say which profile is the game's), section 6.2 (characters are
   skinned meshes posed by the core through joint transforms; rigid-part puppets remain possible for
   mechanisms), section 7 if a lighting value must move, section 8 (camera and depth of field), and add a short
   dated entry to section 9.6 listing these decisions. Do not touch anything else in that file.
3. ${REPO}/docs/STYLE_DECISION.md - replace its content with a short dated note: what was decided before, that
   it is retired and why, and where the look now lives.
4. ${REPO}/docs/design/LOOK_FRAME_BRIEF.md - the brief for the first picture in the new look, "Saatli, 05:17,
   grandfather's lantern": the exact scene (what stands where, in metres, in the game's side-on space), the
   asset list with the kind of source for each (outside generator with its prompt, or code), the light set-up
   in the units of TECH_SPEC section 7, the camera, the grade, and the three things that would make the owner
   say "this is not a children's game" at first glance.

You write: ${REPO}/docs/ART_DIRECTION.md, ${REPO}/docs/STYLE_DECISION.md, ${REPO}/docs/design/LOOK_FRAME_BRIEF.md
and the named parts of ${REPO}/docs/TECH_SPEC.md. A colleague (the writer) is rewriting the bible, the
characters and the chapter documents at the same time: do not touch those; where you need a fact about a
person or a place, take it from the brief.

Final answer (plain text, complete - it is saved as your report): the look in ten lines; the chroma and
proportion numbers; the seven palette scripts; the camera numbers; the hour-light treatment; the exact
TECH_SPEC changes; what you are unsure about.
`

const FINDINGS_SCHEMA = {
  type: 'object',
  properties: {
    summary: { type: 'string' },
    verdict: { type: 'string', description: 'one sentence: does the set of documents meet the owner\'s instruction, from your lens?' },
    findings: {
      type: 'array',
      items: {
        type: 'object',
        properties: {
          where: { type: 'string', description: 'document and section, or chapter and beat' },
          severity: { type: 'string', description: 'breaks | hurts | polish' },
          title: { type: 'string' },
          detail: { type: 'string', description: 'what is wrong, with the passage quoted or the fact and its source' },
          fix: { type: 'string', description: 'the concrete change you recommend' },
        },
        required: ['where', 'severity', 'title', 'detail', 'fix'],
      },
    },
    best_things: { type: 'array', items: { type: 'string' }, description: 'what must not be lost in the fix pass' },
  },
  required: ['summary', 'verdict', 'findings', 'best_things'],
}

const REVIEW_COMMON = PREAMBLE + `
Then read what was written tonight: ${REPO}/docs/GAME_BIBLE.md, ${REPO}/docs/design/NOTEBOOK.md,
${REPO}/docs/CHARACTERS.md, every file in ${REPO}/docs/chapters/, ${REPO}/docs/ART_DIRECTION.md,
${REPO}/docs/design/LOOK_FRAME_BRIEF.md and the changed parts of ${REPO}/docs/TECH_SPEC.md (sections 6, 8, 9.6).

You are an ADVERSARIAL REVIEWER. You do not edit files. Report only real problems, with the passage quoted;
no compliments in the findings, but list what must not be lost.
`

const LENSES = [
  {
    key: 'owners-critic',
    prompt: REVIEW_COMMON + `
## Your lens: THE PERSON WHO SAID "THIS LOOKS LIKE A GAME FOR SMALL CHILDREN"
You are that critic: an adult who reads novels, plays the best atmospheric games and has no patience for
sweetness. Go through every document and find (1) every remnant of the children's game - a twee name, a cute
beat, an animal doing something adorable for the camera, a puzzle whose fiction is a nursery errand, a line
that winks, a "cozy" adjective, an icon, a celebration - and (2) every place where the new seriousness is
FAKE: grief as decor, a melancholy that costs nobody anything, a "deep" line that says nothing, people who
exist only to be sad at, symbolism explained to the player, an ending that is asserted rather than earned.
Read the notebook pages aloud in your head in Turkish: would a good Turkish novelist cut this line? Is
grandfather a man or a device? Does Lale want anything? Is there one scene in each chapter an adult would
remember next week - name it, or say there is none. Is the art direction a look, or a list of prohibitions?
Would the first frame it describes really make someone say "this is not for children" - and would it also
make them want to play? Be as hard as the person who made the owner change the whole game.`,
  },
  {
    key: 'facts-originality',
    prompt: REVIEW_COMMON + `
## Your lens: FACTS, CULTURE AND ORIGINALITY (use web search and page fetches; never search for the project)
Part 1 - facts. An adult audience includes people who know. Check every claim of fact and every cultural
detail in the documents against sources, and report what is wrong, anachronistic, exoticising or merely
decorative: the Ottoman timekeeper (muvakkit, muvakkithane), the alaturka reckoning (the day ending at sunset,
clocks set to twelve at sunset) and when and how Turkey changed to the 24-hour day; candles on tortoises in the
gardens of the Tulip Era (is it documented, and how should it be referred to); four o'clock flowers and when
they really open and close; hot-air balloons, pigeon houses and cave dwellings in Cappadocia in a
"some decades ago" setting; the shaduf and village life on the Nile; gas lamps, lamplighters, the astronomical
clock and street life in Prague; incense clocks, temple bells and snow monkeys in Japan; lighthouses, tides,
fog and the aurora on a northern coast; clothing, crafts, food, gestures and manners in each place; the
astrolabe and what it can plausibly do. Give the source for each correction. Also check the Turkish of the
notebook and of every in-game term for errors and for translated-sounding phrases.
Part 2 - originality. Search for existing games, books and films that sit close to this story and this
mechanic NOW that it is an adult story: a woman returning after a grandfather's death; grief told through time
manipulation; light that carries memory; a town clock stopped at a death; a journey paying a dead man's debts;
an ending in which a flame is put out. Name each neighbour, say what exactly it shares, and how to steer clear
or what to own openly. The brief's list (Momo, time-shift sphere games) is the start, not the end.`,
  },
  {
    key: 'play-without-icons',
    prompt: REVIEW_COMMON + `
## Your lens: PLAY IT WITHOUT A SINGLE ICON - and check the fiction against the rules
Part 1. The picture bubbles are gone. Walk through EVERY beat of every chapter document as a first-time player
with no text, no icons and no knowledge of the rules: at each point, what do you see and hear, what do you
think you are supposed to do, what do you try, and what does the scene answer? Wherever the staging leaves you
without the information the old bubble carried (which key, which hour, why the lamp refused, what the pilot is
waiting for, that the taper went out because you put it back), that is a finding - with the cheapest staging
that would carry it (a look, a gesture, an object, a sound, the light). Be especially hard on the two rule
puzzles of the vertical slice (the cat's supper in the prologue, the calm in Kapadokya), on the Street of Four
Hours and on every "wrong try".
Part 2. Check the new fiction against MECHANIC.md rule by rule and against CHAPTERS_V2.md puzzle by puzzle:
any scene, prop, person or line that contradicts a rule (a flame that is not a flame prop, something that
lives by a local hour without being of the place, a person brought back by a light, an hour that mixes, a
darkness made by a pool), any puzzle step, position, reach or hour that the writer changed, any hint that
shows knowledge of the future, and any place where the story needs the player to do something the rules do
not allow. Also check ART_DIRECTION.md's hour-light treatment against the cue stack of MECHANIC section 4 and
the two rules "light, not a globe" and "a pool never darkens".`,
  },
]

function fix_prompt(findings_json) {
  return PREAMBLE + `
Then read what was written tonight: ${REPO}/docs/GAME_BIBLE.md, ${REPO}/docs/design/NOTEBOOK.md,
${REPO}/docs/CHARACTERS.md, every file in ${REPO}/docs/chapters/, ${REPO}/docs/ART_DIRECTION.md,
${REPO}/docs/STYLE_DECISION.md, ${REPO}/docs/design/LOOK_FRAME_BRIEF.md and docs/TECH_SPEC.md sections 6, 8, 9.6.

## Your task: you are the EDITOR - apply the three reviews and leave one coherent, binding set of documents
Three adversarial reviewers (the owner's critic; facts, culture and originality; play without icons and the
rules) report the findings below. They overlap and some are wrong. For EACH finding: decide - accept (and make
the change in the documents, in the voice of the document), accept in part, or reject with a reason a director
could argue with. Facts with sources are accepted unless you can show the source wrong. Do not sand the story
down to answer the critic: when a finding says a scene is false, make it true or cut it, do not soften it.
Keep the mechanic's rules and the puzzle steps exactly as they are; where a finding shows that the fiction
cannot work without a rule change, do not change the rule - list it for the director.
Then make the set consistent: one name for each thing in Turkish and English everywhere; the notebook's lines
identical wherever they are quoted; the chapter documents agreeing with the bible and with CHAPTERS_V2; the art
direction's palette scripts agreeing with the chapter documents.
Finally rewrite ${REPO}/docs/design/OZET_TR.md as the owner's summary of the WHOLE game as it now stands - two
pages of plain, good Turkish for a person who is not a designer: what the game is, who Lale is, what the rule
is and how you learn it, the seven places in two lines each, how it ends (they are the owner: tell them), what
it will look like, what "the best of everything" means for a game this size, and what happens next.
You write: every document named above (in docs/TECH_SPEC.md only sections 6.1, 6.2, 7, 8 and 9.6).

FINDINGS (JSON):
${findings_json}

Final answer (plain text, complete - it is saved as your report): per finding accepted / partly / rejected in
one line each; the questions only the director or the owner can decide, each as a yes-or-no question with your
recommendation; what is still weak.
`
}

// ================================================================== run
phase('Gate')
log('Waiting for the director to release the revised design documents')
const gate = await agent(`This is a waiting step, not a writing task. Do exactly this and nothing else.
Run this exact Bash command with a timeout of 590000 milliseconds:
  for i in $(seq 1 57); do [ -e /tmp/sunturn-gates/a2_revised ] && echo READY && exit 0; sleep 10; done; echo WAIT
If it prints READY, answer with the single word READY and stop.
If it prints WAIT, run the same command again. Repeat up to 14 times in total.
If it still prints WAIT after the 14th run, answer with the single word TIMEOUT and stop.
Do not read files, do not do anything else.`, { label: 'gate:design-released', phase: 'Gate', model: 'haiku', effort: 'low' })
if (!gate || !String(gate).includes('READY')) { log('Gate was not released - stopping'); return { ok: false, stage: 'gate', gate } }

phase('Write')
log('The writer (story, people, scenes) and the art director (look, technical consequences) in parallel')
const [story, art] = await parallel([
  () => agent(STORY_PROMPT, { label: 'write:story-scenes', phase: 'Write', model: 'opus' }),
  () => agent(ART_PROMPT, { label: 'write:art-direction', phase: 'Write', model: 'opus' }),
])

phase('Review')
log('Three adversarial reviewers: the owner\'s critic, facts and originality, play without icons')
const reviews = await parallel(
  LENSES.map(l => () =>
    agent(l.prompt, { label: `review:${l.key}`, phase: 'Review', model: 'opus', schema: FINDINGS_SCHEMA })
      .then(r => (r ? { lens: l.key, ...r } : null))
  )
)
const all = []
for (const r of reviews.filter(Boolean)) for (const f of r.findings || []) all.push({ source: r.lens, ...f })
const best = reviews.filter(Boolean).flatMap(r => (r.best_things || []).map(b => `${r.lens}: ${b}`))
log(`${all.length} findings (${all.filter(f => f.severity === 'breaks').length} that break)`)

phase('Fix')
const fix = await agent(fix_prompt(JSON.stringify({ findings: all, must_not_be_lost: best }, null, 1)), { label: 'edit:apply-reviews', phase: 'Fix', model: 'opus' })

return {
  ok: true,
  story,
  art,
  reviews: reviews.filter(Boolean).map(r => ({ lens: r.lens, summary: r.summary, verdict: r.verdict, count: (r.findings || []).length })),
  findings: all,
  fix,
}
