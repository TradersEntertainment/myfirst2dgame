export const meta = {
  name: 'sunturn-saatli-v3',
  description: 'The owner\'s premise "İki Ruh" turned into the full design of one town: research, four competing designs of Saatli (twelve households, the map, morning and evening passes, reunions, the story re-plotted), three judges, a synthesis, four stress tests, and a revision into binding documents',
  phases: [
    { title: 'Research', detail: 'one-town games, two-pass structures, the real town and its timekeeping, self and shadow, 2.5D hub design', model: 'opus' },
    { title: 'Design', detail: 'four lead designers, four different spines', model: 'opus' },
    { title: 'Judge', detail: 'soul, play, build', model: 'opus' },
    { title: 'Synthesize', detail: 'one design from the winner and the best of the rest', model: 'opus' },
    { title: 'Stress', detail: 'the rule lawyer, the owner\'s critic, the producer, the stranger\'s eye', model: 'opus' },
    { title: 'Revise', detail: 'binding documents and the owner\'s summary', model: 'opus' },
  ],
}

const REPO = '/home/user/myfirst2dgame'
const OUT = `${REPO}/docs/design/saatli`

const GAME = `
THE GAME. GÜNDÖNDÜ / SUNTURN is an atmospheric 2.5D side-on game FOR ADULTS (Unreal Engine 5), about time, loss and
letting go. Its rule: "Ateş, yakıldığı saati unutmaz" - every flame keeps the hour it was lit in, and what its light
touches lives by that hour. The sky of a place keeps its own hour; the player turns it with an astrolabe.

THE OWNER'S PREMISE (their own words, translated; they asked the director to "develop and complete this idea"):
"Something came to me that would give the whole game a soul: playing in the morning is one kind of play, playing in
the evening is another; the morning's progress and the evening's progress join somewhere. For example in the evening
there are monsters, in the morning no monsters but puzzles - or other things; at noon everything is mixed. In the
town everybody's morning soul and evening soul are coming apart, and ours tries to save them."
The owner's standing rules: not a children's game; story and world for adults, deep and meaningful; never a moment
without art and detail, with details for those who look; a story that gives goosebumps (not horror); it must be FUN
in the hand (she runs, jumps, strikes with a lamplighter's pole, in chains); hair and cloth move beautifully; "the
best of everything".

WHAT IS ALREADY DECIDED AND BINDING (read these, in this order, before anything else):
1. ${REPO}/docs/design/DIRECTION_V2.md - tone, the shiver, art direction, the honest meaning of "AAA".
2. ${REPO}/docs/design/PREMISE_V3.md - the director's development of the premise: morning souls and karaltılar, the
   four faces of the day, the reunion at a SEAM where a morning pool and an evening pool touch, nothing is killed,
   grandfather's two souls (the clock was his morning, the lantern his evening), Lale's own split, and the default
   that ALL OF VERSION 1 HAPPENS IN SAATLI: one town, twelve households. Its section 7 lists what is open: that list
   is your job.
3. ${REPO}/docs/design/MECHANIC.md - the hour-light rules R1..R15 and kindness K1..K11 (the marks "[action,
   2026-11-27]" are tonight's), and ${REPO}/docs/design/ACTION.md (revision 2, signed tonight): the evening's
   language - the pole (sweep, plant, vault, socket, cap), "tek nefes", the karaltılar lifted and never struck,
   morning pools as their walls, R12 "seams" as an unsigned placeholder. Read its sections 1, 3 (A11 to A14), 4, 7,
   8.1 ("Son Tur", the prologue's set piece in Saatli) and 8.4 (the Street at night).
4. ${REPO}/docs/GAME_BIBLE.md, ${REPO}/docs/CHARACTERS.md, ${REPO}/docs/design/NOTEBOOK.md,
   ${REPO}/docs/chapters/P_saatli.md and F_saatli.md - written earlier the same evening for a WORLD JOURNEY (Saatli,
   then five places abroad, then Saatli). The man they describe - Sabri Efendi, the muvakkit's boy who kept the
   tower clock and lit a lantern at every sunset; the second tea glass; the northern secret; the Book of Hours with
   twelve debts; the dry numerical voice of the notebook; Nebahat the neighbour; Lokum the tortoise - stays. The
   FRAME changes: the engine of the game is now the town and its split people. Nothing good is thrown away: it is
   re-homed. ${REPO}/docs/design/CHAPTERS_V2.md holds the puzzles designed for the journey (the Street of Four Hours
   belongs in Saatli more than anywhere).
5. ${REPO}/docs/design/character/LALE.md (who she is; her morning and evening; the cover image),
   ${REPO}/docs/design/DIRECTOR_NOTES.md (every decision of the night, sections 5 to 10).
6. ${REPO}/pipeline/_explore/hour_light/BLIND_ROUND1.md - what five strangers could and could not read in stills of
   the mechanic tonight. Its lessons bind every design: the flame must visibly be the sun of its pool; an hour that
   must be read at a glance comes from the OTHER half of the day than the sky; "day needs shade" is open (a kept
   dusk or night hour by day is nearly invisible under the rule "pools only add light"); line of sight does not
   read without staging; a state must look alive.

THE DIRECTOR'S SEEDS (use them, improve them or beat them - do not ignore them):
- THE TOWN IS A CLOCK. Saatli means "the one with the clock". Twelve households, twelve hours on the tower's face
  (PREMISE 4: a reunited household's lamp is lit on the tower's face). The old timekeeping the bible already carries
  (the muvakkit, the alaturka hours set to twelve at every sunset, the noon line cut in the wall, the two clocks of
  the first picture: the tower stopped at 5:17, the shop clock under his lantern at 6:47) is the premise at the
  scale of time itself: a town that had two times and one man who kept them together.
- THE ASTROLABE IS THE SWITCH BETWEEN THE TWO GAMES, AND FIRE IS WHAT CROSSES. Morning and evening need not be
  separate levels: they can be two states of the same street that the player turns between, carrying kept hours
  across. What persists through a turn of the sky is the design question (flames, moved things, opened doors, a
  calmed karaltı, what a karaltı undid).
- FORTY DAYS. The game could span the days of mourning - from the morning after the funeral to the fortieth day -
  as its calendar, with the last morning as the fortieth. Check the custom honestly before leaning on it.
- THE TWELVE DEBTS BECOME DEBTS TO NEIGHBOURS. The Book of Hours' twelve promises can be twelve small unkept
  promises in the town; the world he sailed (1946-1952) enters the town through what he brought back and gave away.
- THE COST. A whole person remembers what the morning half had been spared. Each reunion makes the town truer and
  heavier. The last karaltı is Lale's own.
- SMALL TEAM. Everything must be buildable by a very small team with a generator for models: density over extent.
  A street played twice is worth more than two streets.

Ground rules: Sunturn is original - never copy characters, names, places, levels or UI from an existing game, film
or book; name the nearest neighbours honestly and say how we stand apart. Owner-facing text is Turkish first.
NEVER put the owner's or the project's name (or the game's titles) into a web search or any outside service. You
write only the files your task names; no git command that changes state. Say what you are unsure of.
`

const SCOUTS = [
  { key: 'one-town', topic: 'Games and stories that hold a whole work inside one small town or one street, and make it carry hours of play: schedule-driven towns, towns learned person by person, towns that change as you help them',
    ask: `What makes one small place carry a whole game without feeling small? Study closely (with sources): a town whose people follow daily schedules that the player learns and intervenes in; a game set in one village across years; a game about returning to a home town; a hub town in a 2D or 2.5D action game; a game where helping each resident changes the town visibly. For each: the structure (how the place opens up), how residents' routines are authored and taught, how the player keeps track without quest lists, what made players love the place, what went wrong (repetition, backtracking, empty time). Extract design rules for a town of twelve households where every street is played by day and by night. Also: honest production scale - how big were those teams and how many characters did they really author?` },
  { key: 'two-pass', topic: 'Structures where the same place is played in two states that affect each other: day and night, light and dark world, past and present, awake and asleep - and how the two progressions are joined',
    ask: `Study the best and worst examples (with sources) of: a light world and a dark world layered on one map; day play that prepares night play (and night that changes the next day); time-switching inside a level (a device that flips the era); games where daytime is investigation and night is action; a loop where the world resets but knowledge or certain objects persist. For each: what persists across the switch and what resets, how the player is taught the link, where it became busywork ("do everything twice"), what the single cleverest crossing was. Extract rules for a game where the player TURNS the hour themselves with an instrument and carries flames that keep their own hour across the turn. What must persist for "the morning's progress and the evening's progress join" to be felt, and what must never persist? How do such games handle the mixed states (our noon shadows and midnight sleepwalkers)?` },
  { key: 'the-real-town', topic: 'The truth of the place: a small town in the hills above the Aegean in Turkey around 2004 - its households, trades, the rhythm of its day and night, its mourning customs - and the Ottoman timekeeping tradition (muvakkit, muvakkithane, alaturka hours)',
    ask: `Research with sources, for writers who must not exoticise or invent: (1) Who lives on the main street of such a town in 2004: trades and shops (baker, tea house, tailor, grocer, barber, blacksmith or tinsmith, pharmacist, teacher, imam and muezzin, municipal workers, the night watchman / bekçi, the bus agent, the midwife, farmers, a returned guest worker, a widow who rents rooms ...), which are dying and which are new, who is awake at which hour. (2) The real rhythm of a day there, hour by hour from the pre-dawn bread to the last tea, and what is different on market day and on Friday. (3) Mourning: what happens in the days after a death (the first days, the seventh, the fortieth, the fifty-second), the mevlit, food brought by neighbours, chairs, what people wear and say; what would be wrong or offensive to show. (4) The muvakkit and the muvakkithane: what the timekeeper did, the instruments (rubu tahtası, astrolabe, sundials, noon line), alaturka (ezani) time with twelve at sunset and the daily resetting of clocks, when and how it ended, clock towers of Anatolian towns and who wound them, lamplighters of the old towns and when street lighting became electric. (5) Night in such a town: what is lit, who walks, dogs, the watchman's whistle, the bakery. (6) Words in Turkish for the things a designer will name (thresholds, door lamps, the evening call, dusk, twilight terms such as alacakaranlık, gurup, şafak, kuşluk, ikindi, yatsı), with their real meanings. Flag every cliché a foreign designer would reach for.` },
  { key: 'self-and-shadow', topic: 'Stories and games of a self divided in two - a person and their shadow, double, night self, lost half - and of making someone whole; the originality map for our karaltılar and reunions',
    ask: `Map the territory honestly (with sources), in myth, literature, film and games: the shadow as the unlived self; doubles and doppelgängers; a town whose people are split or asleep; "shadows" of characters as enemies that must be faced or accepted; spirits calmed rather than killed; ferrying or guiding souls as play; a hero whose final opponent is their own double. For each close neighbour: exactly what is shared with our design (a living person's evening half walks as a dark figure, the karaltı; it is lifted with the right hour of light, never struck; the two halves are brought to the person's own threshold at a seam of two lights; the whole person then remembers what the morning half was spared) and the one change that keeps us clearly ourselves. Which images are worn out (a black silhouette with glowing eyes, a mirror fight, "accept your shadow" speeches)? What has almost never been done? Also collect what is true about how people actually split their days - shift workers, the bereaved, insomniacs, people who are one person at work and another at night - as material for twelve households that are not allegories.` },
  { key: 'hub-design', topic: 'Level and world design for a 2.5D side-on game set in one connected town: how a small place is laid out as streets, squares, stairs, roofs and interiors on play planes; how routes, shortcuts and landmarks work; how the same space serves a puzzle by day and movement by night',
    ask: `Study (with sources) how side-on games build a connected place: interconnected 2D maps and their landmarks, shortcuts and gating; 2.5D games that turn corners or change planes; hub towns in action platformers; how a vertical town (hill, stairs, roofs, a tower) reads side-on; how designers make backtracking a pleasure (new abilities, changed states, faster routes) and where it failed. Our constraints: one play plane per space, spaces joined by doors, stairs and portals (ACTION C9); a lamp post is the unit of level design (ACTION 2.6); the camera is 21 m away (14 to 16 m in action zones), the heroine 1.66 m; every street must work as a calm puzzle space by day (no agents in morning puzzles) and as an iron route with karaltılar by night; a tortoise companion who walks slowly must always be reachable. Extract: a good size and count of spaces for a town of twelve households that a very small team can dress densely; rules for landmarks seen from everywhere (a clock tower); how to make the town's map legible without a mini-map; how many unique set pieces versus kit pieces such games really have; a way to budget art per household.` },
]

const DIGEST = {
  type: 'object',
  properties: {
    summary: { type: 'string', description: 'the ten most useful findings, each one line' },
    rules: { type: 'array', items: { type: 'string' }, description: 'design rules extracted for our town' },
    neighbours: { type: 'array', items: { type: 'object', properties: { name: { type: 'string' }, shared: { type: 'string' }, apart: { type: 'string' } }, required: ['name', 'shared', 'apart'] } },
    file: { type: 'string' },
  },
  required: ['summary', 'rules', 'file'],
}

phase('Research')
log('Five scouts: one-town games, two-pass structures, the real town, self and shadow, 2.5D hub design')
const digests = (await parallel(SCOUTS.map(s => () =>
  agent(GAME + `
## Your task: you are a RESEARCH SCOUT. Topic: ${s.topic}
Use web search and read primary sources where you can (developer talks and post-mortems, interviews, design
analyses, ethnography and local history for the real town). ${s.ask}
Write a digest of 250 to 400 lines to ${OUT}/research_${s.key}.md: findings with their sources (name the work, the
author or studio, the year; give links), each marked [S] sourced, [D] your deduction from sources, or [P] your
proposal for our game; then "Rules for Saatli" (ten to twenty one-line rules); then "Neighbours" (who is closest
to us, what exactly is shared, what keeps us apart); then what you could not find. You write only that file.`,
    { label: `scout:${s.key}`, phase: 'Research', model: 'opus', schema: DIGEST })
    .then(d => (d ? { key: s.key, topic: s.topic, ...d } : null))))).filter(Boolean)
log(`${digests.length} of ${SCOUTS.length} digests in`)

const DIGEST_TEXT = digests.map(d => `### ${d.key} (${OUT}/research_${d.key}.md)\n${d.summary}\nRules: ${(d.rules || []).join(' | ')}`).join('\n\n')

const DELIVERABLE = `
A complete design of version 1 in ONE TOWN, as one document of 700 to 1100 lines, with these sections:
1. THE SPINE in one page: what the player does for the whole game, hour by hour of play; what "morning play" and
   "evening play" are and exactly how their progress joins; the calendar of the game; what is new in the last third.
2. THE TOWN: Saatli as one connected place - a map drawn in words and as an ASCII diagram with distances in metres:
   the spaces (streets, squares, stairs, roofs, interiors; one play plane each), how they join, the landmarks (the
   tower above all), where the twelve thresholds are, where his workshop, the muvakkithane, the bus stop and the
   cemetery are; the iron of each street (lamp posts, bollards, brackets, bells, sockets) as the evening's
   staircases; how the town looks and sounds at each face of the day; how many unique pieces and how many kit pieces.
3. TWELVE HOUSEHOLDS, each on half a page: who lives there (real people of such a town, not allegories), their hour
   on the dial, what they lost or will not look at (specific, small, true), the morning soul's routine (what the
   player observes and what is missing from it), the karaltı (its shape drawn from the person's silhouette, what it
   walks toward, the hour it cannot bear, how it uses the street's iron and lights), the threshold, the reunion
   (which two flames, at which seam of the day, what the player does with their hands, the shiver - caused by the
   player, led by sound, never explained - and what it costs), their debt in the Book of Hours, the three layers of
   detail (what a passer-by sees, what a looker finds, the one secret), and how this household's play differs from
   every other one (no two reunions may be the same puzzle or the same chase).
4. THE RULES this design needs, written as rules: the SEAM (R12) exactly - geometry, what may stand on it, what it
   does to karaltılar, sleepwalkers and things of the place; noon shadows and midnight sleepwalkers as play; what
   persists across a turn of the sky and across a night; "day needs shade": your answer, with the test that would
   settle it; anything in MECHANIC or ACTION that must change, as old rule -> new rule -> why. No rule may need a
   word of explanation on screen.
5. THE STORY RE-PLOTTED: the beats from the 05:17 arrival to "Bu sabah ben kurdum", told as what the player does;
   where the notebook speaks and what it says (keep its dry voice; give the lines in Turkish and English); what
   happens to the second tea glass, the northern secret, the twelve debts, Nebahat, the world he sailed; Lale's own
   karaltı and how it is met; what the ending costs and gives. No twist for its own sake; no speech that explains.
6. THE FIRST THREE HOURS in detail: the prologue (keep P's first picture and ACTION's "Son Tur") and the first two
   households by day and by night up to the first reunion - space by space, with what teaches each verb, where the
   first shiver falls, and what the vertical slice is (the smallest part that proves the whole).
7. COST AND RISK, honestly: spaces, unique models, people with rigs, clips, lines of notebook, minutes of music;
   what a very small team with a model generator can really build in what order; the three biggest risks and the
   cheapest test of each.
8. ORIGINALITY: the nearest neighbours and how this stands apart.
`

const DESIGNERS = [
  { key: 'A-dial', spine: 'THE TOWN AS A CLOCK. Build everything on the dial: twelve households at twelve hours, the town laid out so that walking it is walking the day; the astrolabe, the tower face and the map are one instrument; reunions relight the face hour by hour. Make the structure so clear that a player could draw the town from memory as a clock - and then find where a clock is a lie about people.' },
  { key: 'B-street', spine: 'ONE STREET, LIVED IN. Fewer places, deeper: the whole game on his street and the square at its end, with the twelve households as neighbours who see each other every day and whose losses are tangled together (a debt between two houses, a marriage, a quarrel over a wall). The player lives through days and nights there; routines interlock; one reunion changes three other households\' mornings. Prove that density beats extent.' },
  { key: 'C-nights', spine: 'THE NIGHT IS THE GAME, THE MORNING IS ITS MEMORY. Design from the hands outward: twelve evenings that are each a great run through the town\'s iron with a karaltı to lift and lead home, each with its own way of moving; the mornings are short, quiet, exact - reading what last night changed and setting up the next. Make it the most FUN version, and prove the fun never turns the karaltılar into enemies.' },
  { key: 'D-forty-days', spine: 'FORTY DAYS OF MOURNING. Design from the story outward: a calendar from the morning after the funeral to the fortieth day; the town holds its seams a little more each week; visitors come and go; the neighbours\' food, the chairs, the mevlit, the bus that she keeps not taking. Each household\'s reunion is an event of a particular day. Prove that an adult story can be told with no dialogue, a notebook and what the player does - and that it gives goosebumps.' },
]

phase('Design')
log('Four lead designers, four different spines')
const entries = (await parallel(DESIGNERS.map(d => () =>
  agent(GAME + `
## Your task: you are a LEAD DESIGNER in a contest of four. Your spine: ${d.spine}
The research digests of five scouts are in ${OUT}/research_*.md (summaries below): read the ones your design leans on
in full. Then write your entry to ${OUT}/entry_${d.key}.md:
${DELIVERABLE}
Be concrete everywhere: names of people (true to the place and the year), hours, metres, what the hands do. Where the
director's seeds help your spine, use them; where your spine is better than a seed, say why. Do not write a neutral
survey: argue for YOUR game. You write only that file.

RESEARCH SUMMARIES:
${DIGEST_TEXT}

Final answer (plain text): your design in fifteen lines; the twelve households in one line each; the one thing in
your entry you would fight to keep; your entry's weakest point.`,
    { label: `design:${d.key}`, phase: 'Design', model: 'opus' })
    .then(r => (r ? { key: d.key, spine: d.spine, report: r, file: `${OUT}/entry_${d.key}.md` } : null))))).filter(Boolean)
if (entries.length < 2) { log('Fewer than two entries - stopping'); return { ok: false, digests, entries } }

const VERDICT = {
  type: 'object',
  properties: {
    ranking: { type: 'array', items: { type: 'string' }, description: 'entry keys from best to worst' },
    scores: { type: 'array', items: { type: 'object', properties: { entry: { type: 'string' }, score: { type: 'number', description: '0 to 10' }, why: { type: 'string' } }, required: ['entry', 'score', 'why'] } },
    winner_must_keep: { type: 'array', items: { type: 'string' } },
    graft_from_others: { type: 'array', items: { type: 'object', properties: { from: { type: 'string' }, what: { type: 'string' }, why: { type: 'string' } }, required: ['from', 'what', 'why'] } },
    cut_from_winner: { type: 'array', items: { type: 'string' } },
    fatal_flaws: { type: 'array', items: { type: 'object', properties: { entry: { type: 'string' }, flaw: { type: 'string' } }, required: ['entry', 'flaw'] } },
  },
  required: ['ranking', 'scores', 'winner_must_keep', 'graft_from_others', 'cut_from_winner'],
}

const JUDGES = [
  { key: 'soul', lens: `THE SOUL. You are the reader the owner wants to move: an adult who reads novels and has buried someone. Which design would give you goosebumps, and where exactly? Which households are people and which are allegories or clichés of a Turkish town? Which reunion would you remember in ten years? Where does a design explain what it should let the player feel? Does the owner's own idea - morning and evening souls coming apart, their progress joining - sit at the centre, or was it bent to fit something else? Is the cost of a reunion real? Is the ending earned?` },
  { key: 'play', lens: `THE PLAY. You are a designer who ships action-adventure games. Hour by hour, what does the player DO, and is it fun in the hand and in the head? Does morning play differ from evening play in verbs, tempo and pleasure, and do they truly join (name the crossings)? Is there variety across twelve households, or one puzzle and one chase twelve times? Does the town open up well; is backtracking a pleasure; can a player keep track without lists? Do the rules (the seam, the shadows, the sleepwalkers, persistence, shade) work without a word on screen, given what five strangers could and could not read tonight (BLIND_ROUND1.md)? Where would a player get stuck or bored?` },
  { key: 'build', lens: `THE BUILD. You are a producer and technical director for a very small team (one owner new to the engine, AI agents writing code and building assets through a model generator and Blender scripts; a portable C++ core with a headless simulator; Unreal as a thin shell). Count what each design asks for: spaces, unique models, rigged people, karaltı rigs and behaviours, clips, set pieces, lines, music; rules the core does not have (compare CORE_DELTA.md and ACTION section 10). Which design reaches a slice that proves the whole soonest, and which can be finished at all? What can be cut without losing the soul? Where is a design's cost hidden?` },
]

phase('Judge')
log('Three judges read all the entries')
const verdicts = (await parallel(JUDGES.map(j => () =>
  agent(GAME + `
## Your task: you are a JUDGE of the design contest for Saatli. Your lens: ${j.lens}
Read every entry in full: ${entries.map(e => e.file).join(', ')} (and the research digests in ${OUT}/research_*.md where
you need them). Score each from 0 to 10 through your lens only, rank them, name what the winner must keep, what
should be grafted from the others (be specific: a household, a rule, a scene), what should be cut from the winner,
and any fatal flaw. Do not edit files.`,
    { label: `judge:${j.key}`, phase: 'Judge', model: 'opus', schema: VERDICT })
    .then(v => (v ? { lens: j.key, ...v } : null))))).filter(Boolean)
log(`Rankings: ${verdicts.map(v => `${v.lens}: ${(v.ranking || []).join(' > ')}`).join(' | ')}`)

phase('Synthesize')
const synth = await agent(GAME + `
## Your task: you are the LEAD DESIGNER who makes ONE design out of the contest
Four entries (${entries.map(e => e.file).join(', ')}) and three judges' verdicts (below). Read every entry in full.
Choose the spine (the judges' rankings guide you; where they disagree, choose and say why), graft the best households,
rules and scenes of the others, cut what the judges cut, and write the synthesis to ${OUT}/SAATLI_DRAFT.md:
${DELIVERABLE}
Plus a section 9: "What I took from whom, and what I refused" (so the entries can be retired). Do not average: a
design that offends nobody moves nobody. Twelve households that are people. A first reunion that would make the
owner's hair stand up. You write only that file.

VERDICTS: ${JSON.stringify(verdicts, null, 1)}

Final answer (plain text): the design in twenty lines; the twelve households in one line each; the seam rule in
five lines; what you are least sure of.`, { label: 'design:synthesize', phase: 'Synthesize', model: 'opus' })
if (!synth) { log('Synthesis failed - stopping'); return { ok: false, digests, entries, verdicts } }

const FINDINGS = {
  type: 'object',
  properties: {
    verdict: { type: 'string' },
    findings: { type: 'array', items: { type: 'object', properties: {
      where: { type: 'string' }, severity: { type: 'string', description: 'breaks | hurts | polish' },
      title: { type: 'string' }, detail: { type: 'string' }, fix: { type: 'string' } },
      required: ['where', 'severity', 'title', 'detail', 'fix'] } },
    must_not_be_lost: { type: 'array', items: { type: 'string' } },
  },
  required: ['verdict', 'findings', 'must_not_be_lost'],
}

const STRESS = [
  { key: 'rule-lawyer', brief: `THE RULE LAWYER AND THE SIMULATOR. Take every rule the draft adds or changes (the seam R12, noon shadows, midnight sleepwalkers, persistence across a turn of the sky and across nights, shade by day, anything touching R1 to R15, K1 to K11, A1 to A14) and try to break it: contradictions with MECHANIC.md and ACTION.md as signed; states the player can reach that strand them or let them skip a household; sequence breaks through carried hours; what happens when the player turns the sky in the middle of an evening, kindles a flame at the wrong hour, leaves a karaltı half-led, takes Lokum's flame away from a seam; whether each household's morning puzzle and evening route can be expressed as DATA in the core's formats (DATA_FORMATS.md, CORE_DELTA.md section 10) and proven by the validator and st_sim; whether "nothing needs a word on screen" survives. Walk the first two households step by step as a player who does everything in the wrong order.` },
  { key: 'owners-critic', brief: `THE OWNER'S CRITIC. You are the person who said of an earlier version "this is for small children" and you will say it again if it is true. Read the draft as the owner would live it. Is this an adult story or a fable with a moral? Are the twelve households PEOPLE (would a Turkish reader of forty recognise their aunt, their baker, their town's bekçi - or a tourist's idea of them)? Is any reunion sentimental, any karaltı a cartoon monster, any detail exotic decoration? Where is the goosebump, and is it earned by what the player did? Does the game respect mourning (check against research_the-real-town.md)? Is the owner's own idea - two souls, two kinds of play that join - still theirs and at the centre? Is it FUN, or is it homework with candles? Where would you stop playing?` },
  { key: 'producer', brief: `THE PRODUCER. Cost the draft line by line against what this team has actually built tonight (read ${REPO}/HANDOFF.md section 2d and 3, ${REPO}/docs/handoff/reports/tripo__evaluation.md, ${REPO}/docs/design/SLICE_ASSETS.md): count spaces, unique models, kit pieces, rigged people, karaltı variants, clips per person, set pieces, notebook lines, music minutes, new core rules, new validator obligations. Give an honest order of building and say where the first playable household lands. Find the hidden costs (twelve unique chases; every street dressed twice; interiors; crowds; a tower seen from everywhere). Propose the cut that keeps the soul: which households are full, which are light, what the slice is, what can wait for after version 1.` },
  { key: 'strangers-eye', brief: `THE STRANGER'S EYE. Five strangers looked at stills of the mechanic tonight (${REPO}/pipeline/_explore/hour_light/BLIND_ROUND1.md): they read a pool of day in the dusk, could not read a pool of morning at midday, and nobody saw what brought the hour. For every moment in the draft that depends on the player READING an hour, a seam, a shadow, a sleepwalker, a karaltı's hour or its want, ask: what exactly is on screen, in which half of the day, lit by what, at the game camera (the heroine is about 190 pixels tall) - and would a stranger read it without a word? List every moment that depends on a same-half hour difference, on line of sight, on a source that is not visibly the source, on a lit window in daylight, on reading a small dial. Judge the draft's answer to "day needs shade" and say what picture would settle it. Propose staging fixes, not rule changes, where you can.` },
]

phase('Stress')
log('Four stress tests: the rule lawyer, the owner\'s critic, the producer, the stranger\'s eye')
const stress = (await parallel(STRESS.map(s => () =>
  agent(GAME + `
## Your task: you are an ADVERSARIAL STRESS TESTER of the synthesised design ${OUT}/SAATLI_DRAFT.md. Do not edit files.
${s.brief}
Report only real problems, each quoting or citing the passage, each with a concrete fix; and list what must not be
lost in revision.`, { label: `stress:${s.key}`, phase: 'Stress', model: 'opus', schema: FINDINGS })
    .then(r => (r ? { lens: s.key, ...r } : null))))).filter(Boolean)
const all = []
for (const r of stress) for (const f of r.findings || []) all.push({ source: r.lens, ...f })
log(`${all.length} findings (${all.filter(f => f.severity === 'breaks').length} that break)`)

phase('Revise')
const revise = await agent(GAME + `
## Your task: you are the LEAD DESIGNER again - revise the design after four stress tests and make it binding
Read ${OUT}/SAATLI_DRAFT.md, then the findings below. For each finding: accept and change the design, accept in part,
or reject with a reason (a decision log, one line each). Where testers pull in different directions, choose.
Then write, all inside ${REPO}/docs/design/ (only the files named here):
1. ${REPO}/docs/design/SAATLI.md - the binding design of version 1 (sections 1 to 8 of the contest's deliverable,
   revised; plus "Appendix A: decisions on every finding" and "Appendix B: what was taken from which entry").
2. ${OUT}/HOUSEHOLDS.md - the twelve households as full dossiers (one page each: everything in deliverable section 3,
   plus the people's look in five lines for the character artists and the generator, their clips, their sounds, the
   exact data their morning routine and their karaltı need).
3. ${OUT}/STORY_V3.md - the story re-plotted, beat by beat, with every notebook line in Turkish and English, and a
   table "what happens to each thing written for the journey" (kept as is / re-homed where / set aside for later).
4. ${OUT}/SLICE_V3.md - the vertical slice: the prologue and the first household by day and by night to the first
   reunion - spaces with metres, every asset with its source (generator, kit, code), people, clips, rules the core
   must have (as a delta to CORE_DELTA.md section 10 and ACTION section 10), the validator's new obligations, the
   order of building.
5. ${REPO}/docs/design/MECHANIC.md - ONLY dated marks "[saatli, 2026-11-27]" where a rule changes or is added (R12
   in its final form; persistence; shade if adopted), in the style of tonight's "[action, 2026-11-27]" marks; never
   delete an existing rule's text - mark it.
6. ${OUT}/OZET_SAATLI_TR.md - two pages of plain Turkish for the owner: what their idea has become; the town; the
   twelve households in one line each; what a morning and an evening of play are; the first reunion told as an
   experience; what is cut and why; the questions only the owner can answer, each as a yes-or-no question with your
   recommendation.

FINDINGS: ${JSON.stringify(all, null, 1)}

MUST NOT BE LOST: ${JSON.stringify(stress.flatMap(s => s.must_not_be_lost || []), null, 1)}

Final answer (plain text, complete - it is saved as your report): the design in twenty lines; the twelve households
in one line each; the final seam rule; per finding accepted / partly / rejected in one line; what the slice is; the
questions for the owner with your recommendations; what remains unproven and the cheapest test of each.`,
  { label: 'design:revise', phase: 'Revise', model: 'opus' })

return { ok: true, digests: digests.map(d => ({ key: d.key, file: d.file, summary: d.summary })), entries: entries.map(e => ({ key: e.key, report: e.report })), verdicts, synth, stress: stress.map(s => ({ lens: s.lens, verdict: s.verdict, count: (s.findings || []).length })), findings: all, revise }
