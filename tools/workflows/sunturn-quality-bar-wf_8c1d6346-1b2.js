export const meta = {
  name: 'sunturn-quality-bar',
  description: 'The owner should not have to ask: ten discipline directors audit the whole game against the standard of the best games of its kind, name every gap nobody mentioned, and write ready-to-run work packages; adversarial completeness critics until dry; a synthesis into a binding quality bar, a ranked gap plan and briefs',
  phases: [
    { title: 'Audit', detail: 'ten discipline directors: the bar, the gaps, the packages', model: 'opus' },
    { title: 'Completeness', detail: 'the owner\'s proxy, the launch reviewer, the small-team realist; gap-fill until dry', model: 'opus' },
    { title: 'Synthesize', detail: 'the binding quality bar, the ranked plan, the briefs, the owner\'s summary', model: 'opus' },
  ],
}

const REPO = '/home/user/myfirst2dgame'
const OUT = `${REPO}/docs/quality`

const GAME = `
THE GAME. GÜNDÖNDÜ / SUNTURN is an atmospheric 2.5D side-on action-adventure FOR ADULTS (Unreal Engine 5.8; all
logic in a portable, natively tested C++ core; art through a Blender pipeline driven by code and an outside 3D
model generator; sound through synthesis and a voice / sound generator), about time, loss and letting go. Its rule:
every flame keeps the hour it was lit in, and what its light touches lives by that hour. Its premise ("İki Ruh",
the owner's own idea): in the town of Saatli, on a hillside above the Aegean, the morning and the evening have come
apart since the timekeeper died, and with them every person's morning soul and evening soul; mornings are for
thinking (puzzles of light and routine), evenings for moving (running, jumping, striking lamps and iron with her
grandfather's lamplighter's pole in chains called "tek nefes"; the evening halves of people, the karaltılar, are
lifted with the right hour of light, never struck); the heroine, Lale, a night nurse of thirty-one, reunites the
halves at seams of light. The team: ONE owner (a beginner with the engine, on Windows, with a strong PC), a
director and many AI agents who write code, design, build assets and render previews; a helper agent on the
owner's PC builds and runs the real engine.

WHY YOU ARE HERE - the owner's words tonight (translated from Turkish), each said after seeing work in progress:
- "It must not look like a children's game... deep and meaningful... the best of everything, AAA."
- "Never, ever a moment without detail and without art."
- "Jumping, bouncing, hitting - with combos, rumble. Focus on it being fun."
- "Hair and such, the tortoise - they should move beautifully."
- "Have you prepared the visual of our main character? I want you to go to extreme lengths over it."
- "Pay attention to the background landscapes - and make them artistic."
- and then: "I SHOULD NOT HAVE TO SAY THIS KIND OF THING. DO NOT WAIT FOR ME TO TELL YOU EVERYTHING STEP BY STEP.
  FILL THE GAPS YOURSELF, FOR THE GOAL OF AN AAA GAME."
Every one of those sentences named a thing a seasoned director would have covered without being told. Your job is
to find ALL the remaining ones in your discipline before the owner has to, and to turn each into work that can
start tonight.

"AAA" HERE, honestly (docs/design/DIRECTION_V2.md): not the scale of a studio of hundreds; the picture, the light,
the motion, the sound and the FINISH of the best small-team atmospheric games; no placeholder ever shown as final;
every frame composed; every sound chosen; a short game with no weak scene rather than a long one with many.

READ THE STATE OF THE PROJECT before judging it (it moves fast; trust files over summaries):
${REPO}/HANDOFF.md (section 2d is tonight), ${REPO}/docs/design/DIRECTION_V2.md, ${REPO}/docs/design/DIRECTOR_NOTES.md
(sections 5 to 11: every decision of the night), ${REPO}/docs/design/PREMISE_V3.md, ${REPO}/docs/design/ACTION.md
(the action layer, signed), ${REPO}/docs/design/MECHANIC.md, ${REPO}/docs/ART_DIRECTION.md, ${REPO}/docs/TECH_SPEC.md,
${REPO}/docs/design/character/LALE.md and ROUND1_PROTOCOL.md, ${REPO}/docs/GAME_BIBLE.md and
${REPO}/docs/design/NOTEBOOK.md (written for a world journey; being re-plotted for one town tonight in
${REPO}/docs/design/saatli/), the reports in ${REPO}/docs/handoff/reports/ and the briefs in
${REPO}/docs/handoff/briefs/ (what is being built right now: the first frame of the new look "KF1", Lale's eight
candidates and her boards, her first motion test, the feel lab's body and rumble, core milestone M3, the vista
round, the town's design), and LOOK at what exists as pictures and sound: ${REPO}/previews/kf1/ (open the newest
pass of A and B), ${REPO}/previews/ui/_contact_sheet.jpg, ${REPO}/previews/character/, ${REPO}/previews/demo1/,
${REPO}/docs/handoff/pc_runs/2026-11-27/ (what the real engine showed), ${REPO}/Sunturn/Content/Sunturn/Data/audio.json
and the audio reports (audio__*.md; the eleven music pieces and 239 sounds were made for an earlier, storybook
look and have not been re-judged).

Ground rules: Sunturn is original - learn principles from the best, never copy characters, names, places, music or
UI. Owner-facing text is Turkish first. NEVER put the owner's or the project's name or the game's titles into a web
search or any outside service. You write only the files your task names; no git command that changes state. Say
what you could not check.
`

const DIRECTORS = [
  { key: 'art-environment', title: 'ART DIRECTOR - environments, materials, light, colour',
    scope: `the look of every scene that is not a character or the far vista (the vista round covers backdrops): the materials library and its truth to an Aegean hill town of 2004; props with history; interiors (the timekeeper's workshop above all); street furniture, signage and the hand-painted and printed typography of the place and year; vegetation near the play; decals, wear, dirt, wetness; lighting design scene by scene; a COLOUR SCRIPT for the whole game (the strip of small frames that sets the emotional colour of every beat - does one exist?); exposure and grade; how density of detail is budgeted and composed; set dressing as storytelling (the three layers of detail); how a scene is reviewed before it is called finished; style consistency across generated and code-built assets.` },
  { key: 'characters-creatures', title: 'CHARACTER ART DIRECTOR - people, animals, the karaltılar',
    scope: `everyone who is not the heroine getting the same care as the heroine: Lokum the tortoise and his lantern (species truth, gait, shell, age, the object on his back - designed to "extreme lengths" too?); the people of twelve households (faces, bodies, ages, clothes of the place and year, how each is told apart at 190 pixels, how many unique bodies versus variations); the neighbour Nebahat; grandfather's presence without a body; animals (street cats, dogs, pigeons, starlings, a rooster, a donkey?); THE KARALTILAR - the hardest visual problem of the game: a living person's evening half as a dark figure that is uncanny and sad, never a cartoon monster, readable against the night, each drawn from its person - how is it designed, modelled, shaded and moved?; skin, hair, cloth and eye shading at game size and in close shots; hands; wear stages; levels of detail; the character pipeline from generator to engine (the rigging, the extra bones, the profile, export) and its review gates.` },
  { key: 'animation-acting', title: 'ANIMATION DIRECTOR - motion, acting, weight',
    scope: `how every living thing moves and acts: the heroine's full clip set and its authoring method (key poses authored as data and sampled by the core - decided tonight; is the tooling there? who reviews motion and how, when agents cannot watch video?); weight, anticipation, follow-through, timing charts; idles and fidgets that carry character (the watch check, the sunflower seeds, the yawn); interactions with the world (hands on a door, kneeling to a lantern, lifting, pushing); inverse kinematics for feet and hands; transitions and blending; the mirrored character; hair and cloth; the tortoise's true gait; townsfolk routines and acting without dialogue (how a person "says" grief or courtesy at 190 pixels); animals; the karaltı's weightless motion; cut-scene acting; facial expression (how much, at what distance); animation events driving sound, rumble and VFX; an animation bible and review gates.` },
  { key: 'camera-cinematics', title: 'DIRECTOR OF PHOTOGRAPHY AND CINEMATICS',
    scope: `the camera as a storyteller: the lens and framing language of play (when it is wide, when it closes in, how it leads, how it frames two flames and a face), camera behaviour in action (look-ahead, landing, the breath camera) and in stillness; composition rules per space; depth of field, exposure, tone mapping, colour grading, grain, motion blur, bloom on flames - a finished IMAGE PIPELINE with exact engine settings; the letterbox; cuts and transitions; the reunions as directed scenes (staging, blocking, shot list, sound-led); the opening (the first sixty seconds from the logo to control), the title card, chapter cards, the ending and credits as cinema; a photo mode for a game people stop to look at; capture quality for stills and trailers; how a shot is reviewed.` },
  { key: 'audio', title: 'AUDIO DIRECTOR - sound, music, voice, mix',
    scope: `everything heard: an audio direction for the adult tone (what replaced the storybook sound? the existing eleven music pieces and 239 sounds were made for the retired look - audit them by their names, the audio reports and the data, and say what survives); the score (a THEME: the stopped tower's phrase that the player plays link by link and hears whole only at the end - who composes it, in what mode and instrumentation true to the place without cliché, how it adapts to morning and evening, to stillness and to "tek nefes"); ambience by hour and weather for one town through forty days (the day's soundscape as a clock: roosters, the bakery, the call to prayer handled with respect, tea glasses, the evening, dogs, the watchman's whistle); foley of the heroine (quiet crêpe soles, the pole's ferrule, cloth), the tortoise's bell, fire and flame as sound, iron, bells, the karaltı's voice without words; the notebook's voice-over (casting grandfather's and Lale's voices in Turkish and English, direction, recording through a generator and its limits, lip-less delivery, subtitles); the mix (loudness targets, dynamic range, ducking, silence as an instrument, hush volumes), spatialisation for a side-on game, haptics written together with sound; middleware or engine-native; the audio pipeline, naming, review by ear when agents cannot listen (how do we judge sound at all - spectrograms, loudness meters, the owner's ears, a listening protocol).` },
  { key: 'vfx-atmosphere', title: 'VFX AND ATMOSPHERE DIRECTOR',
    scope: `fire first, because flame is the star of this game: how a flame looks, moves, leans, gutters, is kindled and put out, carries the colour band of its hour, and reads at 6 pixels and in close-up (shader, cards or particles, light flicker, heat, smoke of a pinched wick); pools of an hour as light (the flame visibly the sun of its pool), motes born at the flame, the seam where two pools touch as a visible, beautiful, readable line; "day needs shade" (a kept dusk by day); the karaltı's night coming off like dust and its wrong-hour smoke; the ember ribbon of a chain; iron sparks and bell shimmer; breath in cold air; chimney smoke, fog, mist in the valley, rain on cobbles and wet-down, wind in trees and laundry, leaves falling, dust in a sunbeam in the workshop, water (the fountain, puddles, the far sea); insects at lamps, birds; weather through forty days as a system; engine technique (Niagara versus the core's deterministic particles; what must be deterministic), budgets and quality levels; how effects are previewed in Blender and matched in the engine.` },
  { key: 'narrative-localisation', title: 'NARRATIVE DIRECTOR - story, writing, culture, localisation',
    scope: `the telling: whether the story, re-plotted for one town, will actually move an adult (structure, beats, the cost of each reunion, the ending); the notebook as the only voice (the quality of every line in Turkish, then in English as writing and not translation; how many lines; rhythm); environmental storytelling audited as a system (who writes the secrets for those who look and checks they are placed?); names of people and places true to region and year; the handling of death, mourning, faith and the call to prayer with respect and without preaching or exoticism; sensitivity reading; what is never said; onboarding the premise without exposition; chapter titles and cards; the two languages everywhere (interface, subtitles, store text), typographic correctness in Turkish; a glossary and style guide; credits; content notes; how story is tested on readers before it is built.` },
  { key: 'design-ux-accessibility', title: 'GAME DESIGN DIRECTOR - onboarding, pacing, difficulty, interface, accessibility',
    scope: `the player's hours: the first ten minutes and how each verb is taught without a word; pacing between thought and motion; puzzle design standards (fairness, the hint ladder, never stuck, no pixel hunting), action design standards (difficulty without death, assist options), checkpoints and saving; session length and total length; what brings a player back the next evening; progression and the feeling of growing mastery with fixed verbs; optional depth for those who look (collectable secrets without a checklist?); the interface as an instrument (the astrolabe, prompts, pause, journal, settings) on pad, keyboard and mouse; first-run experience (language, brightness and audio calibration, controller detection); ACCESSIBILITY to current published standards (remapping, hold versus toggle, colour-blind-safe hour bands, subtitle options, screen shake and flash controls, haptics options, text size, one-handed play, cognitive load) ; controller glyphs; error states; how the game is playtested with real people and what is measured.` },
  { key: 'technology-production', title: 'TECHNICAL DIRECTOR AND PRODUCER',
    scope: `whether this becomes a finished, shippable, stable product: the engine side beyond the probe (a real game mode driven by the core's frame, level streaming for one connected town, the character component, the vista layers, the audio director, input devices, save files); performance budgets and targets (frame rate and resolution on the owner's machine and on a modest one, shader compilation hitches, loading, memory, Lumen and shadow settings, quality presets, ultrawide, HDR, v-sync and frame pacing); a packaged build the owner can double-click and send to a friend (shipping configuration, installer or zip, crash reporting, logs, versioning); automated testing in the engine (the replay harness as regression, screenshot comparison), continuous checks on Linux; the asset pipeline at scale (hundreds of assets through the kit, naming, validation, levels of detail, texture budgets, the generator's licence terms for commercial use, fonts, sound and voice licences, the engine's licence); source control hygiene with large binary files; the schedule: an honest order of milestones from tonight to a vertical slice the owner can play, to a demo a stranger can play, to version 1; risks and their cheapest tests; what the owner must do with their own hands and when.` },
  { key: 'identity-presentation', title: 'CREATIVE DIRECTOR OF IDENTITY - title, key art, menus, trailer, store',
    scope: `how the game presents itself before and around play: the title and its two names (Gündöndü / Sunturn) as a designed wordmark; the logo animation; KEY ART (the one image - is it the cover the character team defined, and who paints the final?); the main menu as a scene of the game and not a list; the pause and journal screens as crafted objects; loading and transitions; the application icon; the typography system across game and materials; the end credits; screenshots that sell (which frames, how captured); a trailer plan (structure, shots that must exist, music); a store page (capsules, short and long description in Turkish and English, tags, what to promise and what never to promise); a demo's framing for strangers; the game's tone of voice in every word outside the notebook; naming things consistently; what must exist for the owner to show this to another person with pride tomorrow, next week and at launch.` },
]

const AUDIT = {
  type: 'object',
  properties: {
    verdict: { type: 'string', description: 'where the project stands in your discipline against the bar, in five lines, honest' },
    bar: { type: 'array', items: { type: 'string' }, description: 'the quality bar as testable statements (a reviewer can say pass or fail)' },
    gaps: { type: 'array', items: { type: 'object', properties: {
      title: { type: 'string' }, state: { type: 'string', description: 'missing | weak | in progress but under-scoped | fine' },
      evidence: { type: 'string', description: 'the file, picture or absence that shows it' },
      why_it_matters: { type: 'string' } }, required: ['title', 'state', 'evidence', 'why_it_matters'] } },
    packages: { type: 'array', items: { type: 'object', properties: {
      id: { type: 'string', description: 'short kebab-case id' }, title: { type: 'string' },
      impact: { type: 'number', description: '1 to 10: how much the finished game gains' },
      cost: { type: 'number', description: '1 to 10: agent-hours and machine time; 1 = one agent one hour' },
      needs: { type: 'string', description: 'what must exist first; "nothing" if it can start tonight' },
      deliverables: { type: 'string' }, done_means: { type: 'string' },
      owner_would_have_said: { type: 'string', description: 'the sentence, in the owner\'s voice, that this package makes unnecessary' } },
      required: ['id', 'title', 'impact', 'cost', 'needs', 'deliverables', 'done_means', 'owner_would_have_said'] } },
    refuse: { type: 'array', items: { type: 'string' }, description: 'AAA habits this team should refuse (scope that would hurt)' },
    file: { type: 'string' },
  },
  required: ['verdict', 'bar', 'gaps', 'packages', 'refuse', 'file'],
}

phase('Audit')
log(`${DIRECTORS.length} discipline directors audit the game`)
const audits = (await parallel(DIRECTORS.map(d => () =>
  agent(GAME + `
## Your task: you are the ${d.title} of a studio whose last game was praised for exactly your discipline. You have been
brought in tonight to audit this project and to set your discipline's bar.
YOUR SCOPE: ${d.scope}

Do three things.
1. SET THE BAR. Research (web search; developer talks, post-mortems, craft writing; published standards where they
   exist) what the best games of this kind and the best practice of your craft actually do, and write the bar for
   THIS game as testable statements - specific to a 2.5D side-on game of one town, hushed palette where only light
   has colour, a heroine at 190 pixels, a very small team. Not a wish list: the things that, when absent, make a
   player or a reviewer say "this is not finished".
2. AUDIT. Read and LOOK at what exists tonight (the reading list above; open the pictures; read the data) and say,
   item by item, what is missing, weak, in progress but under-scoped, or already fine - with the file, the
   picture or the absence as evidence. Be hard and exact. Things already in hand tonight (name them) are not
   gaps; under-scoped briefs are.
3. PACKAGES. For every gap that matters, a work package that AI agents could start: a clear deliverable (documents,
   tools, assets, pictures, tests), what it needs first, what "done" means in a way that can be checked, its impact
   and cost, and the sentence the owner will no longer have to say. Order them. Include the tools that let agents
   JUDGE your discipline when they cannot see motion or hear sound (strips, sheets, meters, blind viewers).
   Also list what to REFUSE.
Write it all to ${OUT}/${d.key}.md (300 to 600 lines: the bar; the audit as a table; the packages as full briefs of
10 to 25 lines each, ready to hand to an engineer or artist; what to refuse; sources). You write only that file.`,
    { label: `audit:${d.key}`, phase: 'Audit', model: 'opus', schema: AUDIT })
    .then(a => (a ? { key: d.key, title: d.title, ...a } : null))))).filter(Boolean)
log(`${audits.length} audits in, ${audits.reduce((n, a) => n + (a.packages || []).length, 0)} packages proposed`)

const PKG_LIST = () => audits.map(a => `### ${a.key} - ${a.verdict}\n` + (a.packages || []).map(p => `- [${a.key}/${p.id}] ${p.title} (impact ${p.impact}, cost ${p.cost}; needs: ${p.needs})`).join('\n')).join('\n\n')

const MISSING = {
  type: 'object',
  properties: {
    verdict: { type: 'string' },
    missing: { type: 'array', items: { type: 'object', properties: {
      title: { type: 'string' }, discipline: { type: 'string', description: 'which audit should have had it, or "nobody\'s"' },
      what: { type: 'string' }, why_it_matters: { type: 'string' }, the_sentence: { type: 'string', description: 'what the owner or a reviewer would say when they notice' } },
      required: ['title', 'discipline', 'what', 'why_it_matters', 'the_sentence'] } },
    overrated: { type: 'array', items: { type: 'string' }, description: 'packages that are not worth their cost, with the reason' },
    top_ten: { type: 'array', items: { type: 'string' }, description: 'the ten package ids (discipline/id) that buy most of the perceived quality, in order' },
  },
  required: ['verdict', 'missing', 'overrated', 'top_ten'],
}

const CRITICS = [
  { key: 'owners-proxy', brief: `THE OWNER'S PROXY. You are the owner: not a developer, a person with taste who knows what the best games feel like and who is tired of having to point at the next missing thing. Read all the audits in ${OUT}/ and walk through the game as you would live it, minute by minute from double-clicking the icon to the credits, with a controller in your hands, headphones on, in a dark room - and then showing it to a friend. At every moment ask: what would I notice that nobody has written down? (The icon. The first black screen. The logo. What the menu sounds like. Whether the tortoise looks at me. What happens when I stand still for a minute. Rain. The way a door opens. The pause screen. What my hands feel. The ending. Whether I am proud to post a screenshot.) List every gap that is in NO audit or is treated too lightly, each with the sentence you would have had to say.` },
  { key: 'launch-reviewer', brief: `THE LAUNCH REVIEWER. You review games for a living and you have seen a hundred beautiful, empty, unfinished atmospheric games. Read all the audits in ${OUT}/. Write the paragraph of your review that starts "Unfortunately..." for this game if it shipped with every package done - what would still be wrong: sameness over hours, a mechanic that explains itself badly, action that fights the mood, puzzles that are chores, a story that tells instead of shows, technical roughness, a world that is beautiful and dead. Then list what is missing from the audits that would prevent each sentence. Also say what a reviewer would PRAISE that the team might cut by mistake.` },
  { key: 'small-team-realist', brief: `THE SMALL-TEAM REALIST. You have shipped two acclaimed atmospheric games with teams of under ten. Read all the audits in ${OUT}/ and the state of the project (HANDOFF.md section 2d and 3). Ten directors each asked for everything. Say what is overrated or wasteful for a team like this, which packages overlap or can be merged, which few buy most of what a player perceives as "finished and expensive" (order the top ten), what must come first because everything else is judged through it, and what is missing that only someone who has actually shipped would know (the unglamorous work: packaging, save bugs, the last ten percent, playtests, cutting).` },
]

phase('Completeness')
const seen = new Set()
const extra = []
let round = 0
let critiques = []
while (round < 2) {
  round++
  log(`Completeness round ${round}: three critics look for what nobody covered`)
  const res = (await parallel(CRITICS.map(c => () =>
    agent(GAME + `
## Your task: you are a COMPLETENESS CRITIC of tonight's quality audit. Do not edit files. ${c.brief}
The audits: ${audits.map(a => `${OUT}/${a.key}.md`).join(', ')}${extra.length ? `, and the addenda ${OUT}/addendum_round*.md` : ''}.
Their packages in one list:
${PKG_LIST()}
${extra.length ? `\nGaps already added by earlier critics (do not repeat them; find what is STILL missing):\n${extra.map(e => `- ${e.title}: ${e.what}`).join('\n')}` : ''}
Be specific. A gap is a thing that would be noticed, not a category.`,
      { label: `critic:${c.key}:${round}`, phase: 'Completeness', model: 'opus', schema: MISSING })
      .then(r => (r ? { lens: c.key, round, ...r } : null))))).filter(Boolean)
  critiques = critiques.concat(res)
  const fresh = []
  for (const r of res) for (const m of r.missing || []) {
    const k = (m.title || '').toLowerCase().replace(/[^a-z0-9]+/g, ' ').trim()
    if (!k || seen.has(k)) continue
    seen.add(k); fresh.push({ source: r.lens, ...m })
  }
  log(`Round ${round}: ${fresh.length} new gaps`)
  if (!fresh.length) break
  extra.push(...fresh)
  const add = await agent(GAME + `
## Your task: you are the DIRECTOR'S CHIEF OF STAFF - turn the critics' newly found gaps into work packages
Three completeness critics read the ten discipline audits (${OUT}/*.md) and found gaps that nobody covered or that
were treated too lightly (below). For each one: check it is real (read the relevant audit and the project files;
if an audit already covers it properly, say where and drop it), then write a work package in the same form as
the audits' packages (id, title, the discipline that owns it, impact 1 to 10, cost 1 to 10, what it needs first,
deliverables, what done means, the sentence the owner will not have to say) as a full brief of 10 to 25 lines.
Merge gaps that are one piece of work. Write them to ${OUT}/addendum_round${round}.md. You write only that file.

NEW GAPS: ${JSON.stringify(fresh, null, 1)}

Final answer (plain text): one line per gap: the package id you wrote, or "already covered in <file>", or "not real because ...".`,
    { label: `gapfill:${round}`, phase: 'Completeness', model: 'opus' })
  if (!add) log(`The gap-fill of round ${round} returned nothing`)
}

phase('Synthesize')
const synth = await agent(GAME + `
## Your task: you are the DIRECTOR'S CHIEF OF STAFF - make ONE plan out of the audit, and make the bar binding
Ten discipline directors wrote audits with bars and packages (${audits.map(a => `${OUT}/${a.key}.md`).join(', ')}); completeness
critics found more (the addenda ${OUT}/addendum_round*.md, if any) and judged what matters most (their verdicts
below). Read all of it. Then write:
1. ${REPO}/docs/QUALITY_BAR.md - BINDING: the bar of this game, discipline by discipline, at most one page each, as
   testable statements with the review gate for each (who or what checks it, on what picture, strip, meter, test
   or playtest, and when a thing may be called finished). Start with one page: "What finished means here" and
   "What we refuse". Every later brief in this project will cite this file.
2. ${OUT}/GAP_PLAN.md - every package from every audit and addendum in ONE ranked table (id, title, discipline,
   impact, cost, impact per cost, needs, state: not started / already running tonight under <name> / partly
   covered by <brief>), merged where they are one piece of work, then arranged in WAVES by dependency: wave 1 =
   can start tonight and everything later is judged through it; wave 2; wave 3; later. For each wave: which
   packages run side by side (the machine has 4 CPU cores and no GPU on the Linux side - rendering and compiling
   packages must be spread out; design and writing packages are cheap), what each produces for the owner to SEE,
   HEAR or HOLD, and the gate that closes the wave. Be honest about what a wave costs.
3. ${REPO}/docs/handoff/briefs/quality/<id>.md - for the FIFTEEN highest-ranked packages that are not already
   running: a complete, self-contained brief in the form of this project's briefs (read three in
   ${REPO}/docs/handoff/briefs/ for the form: why, read first, deliver, conditions, done means, final answer) -
   written so that the director can hand each to an agent or a workflow tonight without adding a word. Each cites
   QUALITY_BAR.md and names the files the agent may write.
4. ${OUT}/OZET_KALITE_TR.md - two pages of plain Turkish for the owner: "you should not have had to say it" -
   what we found missing by ourselves, discipline by discipline in one or two lines each; what starts tonight;
   what they will be able to see, hear and hold after each wave; and ONLY the decisions that are truly theirs
   (taste and money), each as a yes-or-no question with a recommendation. No jargon.
You write only those files.

CRITICS' VERDICTS: ${JSON.stringify(critiques.map(c => ({ lens: c.lens, round: c.round, verdict: c.verdict, top_ten: c.top_ten, overrated: c.overrated })), null, 1)}

ALL PACKAGES (from the audits; the addenda are in their files):
${PKG_LIST()}

Final answer (plain text, complete - it is saved as the report): the bar in twenty lines; the ranked top twenty
packages with id, impact, cost and state; the waves in ten lines; the fifteen brief paths; the questions for the
owner; what you merged or dropped and why.`, { label: 'synthesize:plan', phase: 'Synthesize', model: 'opus' })

return { ok: true, audits: audits.map(a => ({ key: a.key, verdict: a.verdict, packages: (a.packages || []).map(p => ({ id: p.id, title: p.title, impact: p.impact, cost: p.cost, needs: p.needs })) })), critiques: critiques.map(c => ({ lens: c.lens, round: c.round, verdict: c.verdict, missing: (c.missing || []).length, top_ten: c.top_ten })), extra_gaps: extra.length, synth }
