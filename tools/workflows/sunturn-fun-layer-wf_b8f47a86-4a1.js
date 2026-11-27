export const meta = {
  name: 'sunturn-fun-layer',
  description: 'The action layer of Sunturn (jump, bounce, strike, combos, rumble - "focus on fun"): web research, six competing designs, three judges, synthesis, three stress tests, revision into binding documents and a feel-lab brief',
  phases: [
    { title: 'Research', detail: 'five scouts on the web: game feel, strike and combo mechanics, world-state and light games, haptics, adult action-platformers', model: 'opus' },
    { title: 'Design', detail: 'five independent designs plus the director\'s seed', model: 'opus' },
    { title: 'Judge', detail: 'fun and feel, soul and originality, buildability', model: 'opus' },
    { title: 'Synthesize', detail: 'one design from the winner and the best grafts', model: 'opus' },
    { title: 'Stress', detail: 'play it in the head, break the rules and the tone, cost it', model: 'opus' },
    { title: 'Revise', detail: 'binding documents and the feel-lab brief', model: 'opus' },
  ],
}

const REPO = '/home/user/myfirst2dgame'
const OUT = `${REPO}/docs/design/action`

const GAME = `
THE GAME. GÜNDÖNDÜ / SUNTURN is an atmospheric 2.5D side-on journey for ADULTS (a story about time, loss and
letting go; cinematic, naturalistic look) built in Unreal Engine 5 around a portable C++ core. Its signature
rule: "Ateş, yakıldığı saati unutmaz" - the sky of a place keeps its hour and the player turns it with an
astrolabe, but every FLAME keeps the hour it was kindled with, and whatever its light touches lives by that
hour. A match gives the sky's hour, a flame lit from another flame takes that flame's hour, a lens gives its
own hour; when two burning flames meet, the more recently kindled one gives. Lale (a woman of thirty-one,
returned after the death of the grandfather who raised her, the town's timekeeper and lamplighter) carries
fire from flame to flame; Lokum, grandfather's old tortoise with a candle lantern on his shell, is the hearth.
Only things marked "of the place" follow a local hour; pools of hour-light only add light; hours never mix.

THE OWNER'S NEWEST INSTRUCTION (translated): "Jumping, bouncing, hitting and so on - these can have combos,
rumble and the like. You can research mechanics on the internet. Focus on it being FUN."
Until today the player only walked along a rail and solved puzzles. The owner is right that it was too quiet
in the hand. The game now gets an ACTION LAYER: movement and striking that feel wonderful second by second,
with combos and controller rumble - without losing the rule above, the adult tone, or the story.
Earlier instructions that still bind: not a children's game; deep and meaningful; never a moment without art
and detail; a story that raises the hair on your arms (not horror).
The director's default on violence: there is the FEEL of combat - impact, rhythm, pressure, mastery - but
Lale does not kill living things. Whether anything opposes her, and what, is open for design.

READ, in this order: ${REPO}/docs/design/DIRECTION_V2.md and ${REPO}/docs/design/DIRECTOR_NOTES.md (direction;
binding), ${REPO}/docs/design/MECHANIC.md (the rule in full), ${REPO}/docs/design/CHAPTERS_V2.md (the seven
chapters and their puzzles), ${REPO}/docs/GAME_BIBLE.md (the story as it stands tonight; other writers are
revising it), and skim ${REPO}/docs/design/CORE_DELTA.md and ${REPO}/docs/TECH_SPEC.md sections 3, 4 and 9
(how it is built: a deterministic portable core at 120 fixed steps per second decides everything; the Unreal
side only draws; nothing engine-side can be tested on this machine, a helper on the owner's PC builds it).

Ground rules: Sunturn is original - learn from other games, never copy their characters, names, levels or
signature moves as they are. Never put the owner's name or the project's name into a web search. You write
only the files your task names; no git command that changes state. Report honestly; mark what you are unsure of.
`

// ------------------------------------------------------------------ research
const DIGEST_SCHEMA = {
  type: 'object',
  properties: {
    topic: { type: 'string' },
    summary: { type: 'string', description: 'the ten most useful things you learned, concretely' },
    techniques: {
      type: 'array',
      items: {
        type: 'object',
        properties: {
          name: { type: 'string' },
          what: { type: 'string', description: 'what it is and why it feels good, with numbers where sources give them' },
          seen_in: { type: 'string', description: 'games or talks where it is documented' },
          source: { type: 'string', description: 'URL(s) you actually read' },
          use_for_us: { type: 'string', description: 'how it could serve THIS game, or why it should not be used' },
        },
        required: ['name', 'what', 'seen_in', 'source', 'use_for_us'],
      },
    },
    neighbours: {
      type: 'array',
      description: 'existing games close to what we might build: what exactly they do, so that we neither copy nor reinvent badly',
      items: {
        type: 'object',
        properties: { game: { type: 'string' }, what_it_does: { type: 'string' }, lesson: { type: 'string' }, stay_clear_of: { type: 'string' } },
        required: ['game', 'what_it_does', 'lesson', 'stay_clear_of'],
      },
    },
    file: { type: 'string', description: 'path of the markdown digest you wrote' },
  },
  required: ['topic', 'summary', 'techniques', 'neighbours', 'file'],
}

const SCOUTS = [
  {
    key: 'feel',
    topic: 'GAME FEEL of 2D / 2.5D movement: what makes running and jumping a pleasure',
    brief: `Find and read the best public material on platformer movement feel and "juice": developer talks,
post-mortems and breakdowns (for example the published movement notes of well-known precision and exploration
platformers, talks on screenshake and "juice", articles on jump design). Collect CONCRETE technique and numbers:
acceleration and deceleration curves, air control, variable jump height, gravity multipliers on the way up and
down, apex hang, coyote time, jump buffering, corner correction, ledge forgiveness, dash and momentum rules,
camera look-ahead and damping, landing and take-off animation tricks, squash and stretch, dust and trails,
hit-stop / freeze frames, screen shake models, sound layering and pitch variation. Note which of these matter
most for a heavier, more grounded adult human body (a grown woman in a coat) rather than a bouncy mascot, and
for a 2.5D camera 16 m away.`,
  },
  {
    key: 'strike',
    topic: 'STRIKING, BOUNCING AND COMBOS without ordinary combat: pogo strikes, chains, flow',
    brief: `Research mechanics in which hitting things is traversal and rhythm rather than killing: downward
strikes that bounce the player (pogo), strikes that redirect or launch, hitting targets to keep speed or flow,
chain and combo systems in platformers and skating-style games (how a combo starts, grows, is banked or lost;
timers, multipliers, style ranks), rhythm-action hybrids where actions on the beat are stronger, tool-based
traversal (poles, hooks, grapples, vaults, swings, zip-lines), and non-violent action games. For each: the exact
rules, why it is fun, how it is taught, how it stays readable at speed, and what frustrates players (read
player and critic discussion too). Also list games in which lighting lamps, torches or beacons is itself the
action, and what they do.`,
  },
  {
    key: 'worldstate',
    topic: 'WORLD-STATE SWITCHING at speed, and LIGHT as a mechanic: prior art and lessons',
    brief: `Research games in which the player flips or carries a second state of the world while moving:
two-world or two-era platformers and shooters, colour or polarity switching, bubbles or zones of another rule
around the player or around objects, light that decides what exists or what is solid, shadow-based platforming,
day-and-night mechanics that change the level, candle or lantern games. For each: the exact mechanic, how it
is made readable in motion, the best level idea built on it, and what players complained about. Then say
precisely what is ALREADY TAKEN (so we stay clear), and where the unclaimed ground is for a game in which
MANY LOCAL HOURS OF THE DAY, each owned by a flame, coexist on one screen and are copied from flame to flame.`,
  },
  {
    key: 'haptics',
    topic: 'CONTROLLER RUMBLE and feedback design, and how to drive it from code in Unreal Engine 5',
    brief: `Part 1 - design: principles and concrete patterns for rumble that players love rather than switch off:
short high-frequency ticks against long low swells, envelopes, rhythm, silence, what to map to impacts,
landings, charges, rising combos, proximity and heartbeat; mistakes; accessibility (intensity options, off).
Include what designers have published about "HD" haptics and trigger effects, and what still works on a plain
dual-motor Xbox-style pad on Windows, because that is the baseline. Part 2 - implementation: in Unreal Engine
5 (5.4 to 5.8), how does C++ code play rumble WITHOUT authoring an asset in the editor (our project has no
editor-made assets)? Read the official API documentation pages and quote the exact function names, owning
classes, parameters and header paths (for example dynamic force feedback on the player controller, latent
actions, force feedback parameters), the same for a camera shake that code can trigger without an asset, and
for a global time dilation or pause-free "hit-stop". Say what you verified from documentation and what you
only believe. Also: keyboard-and-mouse players get no rumble - list substitutes (sound, shake, flash, slow-in).`,
  },
  {
    key: 'adult-action',
    topic: 'ADULT, EMOTIONAL games that are also a joy to control: pacing, opposition without killing, neighbours',
    brief: `Research how acclaimed emotional or contemplative games combine a serious story with movement or
action that is fun in the hand: how they alternate quiet and intensity, how the controls themselves carry
meaning, how they handle failure (death, retry, checkpoints) without breaking tone, and what OPPOSES the player
when nothing may be killed (weather, time, pursuit, the environment, manifestations of an inner state, puzzles
under pressure, races, rhythm). Read reviews and player discussion for what worked and what felt bolted on.
Then the neighbours we must know now that our story is about a woman, grief, time and light AND has an action
layer: name every game that sits close (grief told through platforming; inner states as adversaries; time
manipulation with emotional framing; light against a creeping dark), say exactly what each does, and how a new
game could stand apart from all of them.`,
  },
]

function scout_prompt(s) {
  return GAME + `
## Your task: you are a RESEARCH SCOUT. Topic: ${s.topic}
Use web search and page fetches; read primary sources (developer talks, written breakdowns, official
documentation, interviews) before commentary; follow at least fifteen distinct sources and give the URL for
every claim you keep. ${s.brief}
Write your full digest as ${OUT}/research_${s.key}.md (clear headings, numbers, sources as links), then return
the structured summary. Be concrete: a designer and an engineer will build from this tonight.
`
}

// ------------------------------------------------------------------ design
const SEED = `
ENTRY F - the director's own seed, "FENERCİ" (The Lamplighter). Judge it as hard as the others.
Grandfather kept the town's hours AND lit its lamps at dusk; Lale inherits his LAMPLIGHTER'S POLE: brass tip
with a wick, a hook, a snuffer cap. The pole is movement, strike and flame-carrier in one.
- Move: run, a grounded adult jump with variable height; plant the pole to VAULT (higher, farther, timing
  bonus); HOOK-swing from lamp brackets and branches, slide along laundry lines and wires.
- Strike: hit a lamp in passing or in the air to pass fire; ring bells; knock shutters open. Every strike has
  a few frames of hit-stop, a tuned note from the chapter's scale and a rumble tick.
- Pogo: a downward strike on a lamp, bell or drum bounces Lale upward (and passes fire).
- Copy and paste hours with a stick: the rule "the younger flame gives" at speed. Strike with a freshly lit
  pole: the lamp takes your hour. Snuff the pole with a quick button and strike: the pole takes the lamp's
  hour. So a run reads: grab noon from one lamp, paint three lamps with it in a chain - their awnings open
  (bounce pads), frost appears where dawn was painted (a slide), shutters close where night was painted
  (ledges) - the hours you spread build the path you are running on.
- Combo, "alev zinciri" (the flame chain): consecutive strikes without touching the ground, or inside a beat
  window, build a chain: the pole's flame stands higher (longer reach), the notes climb the scale, the rumble
  rises; ending a chain blooms every lamp in it at once.
- Lokum rides in the pack while she runs; set down at a paw mark he is checkpoint, hearth and a large safe
  pool that banks the hour she carries.
- Opposition, "Durgunluk" (the Stillness): where clocks have stopped, a grey heaviness settles that gutters
  flames and thickens movement. It is not alive. Light and bell-sound push it back; "encounters" are holding
  several lamps at the right hours while it presses in; each chapter's large stopped mechanism wrapped in it
  is that chapter's climax. The last one is around grandfather's own lantern, kept burning too long - and it
  ends not by a strike but by putting that lantern out.
Unresolved in the seed: whether flames may be blown out by wind (tension) against the rule that nothing is
consumed; how much of this the keyboard can do; how many animations a realistic adult body needs.
`

const ENTRY_SCHEMA = {
  type: 'object',
  properties: {
    name: { type: 'string', description: 'a short Turkish / English name for the design' },
    pitch: { type: 'string', description: 'three sentences: what the player does and why it is fun' },
    verbs: { type: 'string', description: 'every verb with its keyboard-and-mouse and gamepad input, and the movement numbers that define its feel (speeds in m/s, jump height in m, timings in ms, buffers, hit-stop frames)' },
    strike_and_combo: { type: 'string', description: 'what can be struck and why, the bounce, the chain: how it starts, grows, ends, what it gives; the skill ceiling' },
    fusion_with_the_hour_rule: { type: 'string', description: 'exactly how the action layer uses "fire does not forget the hour it was lit"; which rules of MECHANIC.md change, and each change argued' },
    opposition: { type: 'string', description: 'what presses against the player, why it is not killing, failure and retry' },
    feedback: { type: 'string', description: 'the rumble map (event -> pattern), hit-stop, shake, sound; and what keyboard players get instead' },
    sixty_seconds: { type: 'string', description: 'sixty seconds of play in one concrete place of the game, beat by beat, as the player experiences them' },
    chapters: { type: 'string', description: 'what changes in the prologue, in Kapadokya and in the Street of Four Hours; one set piece each' },
    story_and_tone: { type: 'string', description: 'why this belongs in an adult story about grief and time, and where the shiver comes from' },
    cost: { type: 'string', description: 'animation clips needed for Lale (list), new systems in the core, level-design load, what a first playable test of the feel needs' },
    risks: { type: 'string' },
    file: { type: 'string', description: 'path of the full entry you wrote' },
  },
  required: ['name', 'pitch', 'verbs', 'strike_and_combo', 'fusion_with_the_hour_rule', 'opposition', 'feedback', 'sixty_seconds', 'chapters', 'story_and_tone', 'cost', 'risks', 'file'],
}

const ANGLES = [
  { key: 'A-tool', angle: 'TOOL FIRST. One beautiful object in Lale\'s hands does everything - movement, striking, carrying fire. Design the object and let every verb come out of it. (The director\'s seed uses a lamplighter\'s pole; you may take the pole further than he did or choose another tool, but do not simply restate his seed.)' },
  { key: 'B-music', angle: 'MUSIC FIRST. Striking is playing: every hit is a note, a chain is a phrase, and the chapter\'s music is partly performed by the player. Rhythm gives power without demanding perfection. The fun is that of an instrument.' },
  { key: 'C-world', angle: 'THE WORLD AS THE PLAYGROUND. Movement first, almost no striking: the pleasure is traversal, and the hours you carry and leave behind change what the world lets you do (what is taut, frozen, open, shut, flowing, asleep). The fun is that of a route you build and then run.' },
  { key: 'D-opposition', angle: 'OPPOSITION FIRST. Start from what presses against Lale - design the most interesting thing to strike at, hold back, outrun or wake, without killing anything living - and derive the verbs and the combos from it. The fun is that of a fight that means something.' },
  { key: 'E-minimal', angle: 'THE SMALLEST THING THAT IS A JOY. Two or three verbs at most beyond walking, each perfect, each with depth that comes from combination; cut everything a small team cannot polish. Protect the story and the quiet. The fun is that of a few verbs that never get old.' },
]

function design_prompt(a, digests_text) {
  return GAME + `
## Your task: you are a GAME DESIGNER in a design contest - the action layer of Sunturn
Five designers (you are one) each write a complete design from a different starting point; the director's own
seed is a sixth entry. Three judges will choose, and the best ideas of the others will be grafted on.
YOUR STARTING POINT: ${a.angle}

What the research scouts found on the web tonight (their full digests are in ${OUT}/research_*.md - read the
ones that matter to you):
${digests_text}

Hard constraints:
- It must be FUN in the first ten seconds with a controller in the hand and still deep after three hours:
  name the pleasures (mastery, rhythm, flow, surprise, expression) and where each comes from.
- It must USE the hour rule, not sit beside it. If your design would work unchanged in a game without the
  rule, it is the wrong design. You may propose changes to the rules of MECHANIC.md; argue each.
- Adult, grounded, humane. Lale is a grown woman in a coat, not a mascot; nothing living is killed; no
  celebration, no points fountain. Feel may be intense; tone may not be childish.
- The quiet must survive: the game alternates stillness and motion; say how.
- Buildable: a deterministic portable core does the physics (authored 2D collision in the play plane; no
  engine physics); characters are skinned and every animation clip must be made, so count them; a plain
  dual-motor gamepad on Windows is the rumble baseline and keyboard-and-mouse must be good too.
- Originality: say which existing games your design is closest to and how it stands apart.
Write the full entry as ${OUT}/entry_${a.key}.md (as long as it needs; include a one-page "rules card" a
player could learn from), then return the structured summary.
`
}

// ------------------------------------------------------------------ judges
const JUDGMENT_SCHEMA = {
  type: 'object',
  properties: {
    scores: {
      type: 'array',
      items: {
        type: 'object',
        properties: {
          entry: { type: 'string' },
          fun: { type: 'number', description: '0-10 from your lens' },
          fit: { type: 'number', description: '0-10: uses the hour rule and belongs in this game' },
          buildable: { type: 'number', description: '0-10' },
          comment: { type: 'string' },
        },
        required: ['entry', 'fun', 'fit', 'buildable', 'comment'],
      },
    },
    winner: { type: 'string' },
    why: { type: 'string' },
    grafts: { type: 'array', items: { type: 'string' }, description: 'specific ideas from other entries that must be grafted onto the winner' },
    cuts: { type: 'array', items: { type: 'string' }, description: 'things in the winner that must be cut or changed' },
    biggest_risk: { type: 'string' },
  },
  required: ['scores', 'winner', 'why', 'grafts', 'cuts', 'biggest_risk'],
}

const JUDGES = [
  { key: 'feel', who: 'a veteran designer of action platformers who has shipped games famous for how they control. You judge by imagining the controller in your hands for the first ten seconds, the first ten minutes and the third hour. You have no patience for mechanics that are clever on paper and dead in the thumb.' },
  { key: 'soul', who: 'the keeper of this game\'s soul: its rule, its adult story about grief and time, its originality. You ask of each entry whether it is THIS game or a good generic one, whether the action deepens the meaning or drowns it, and which existing games it would be accused of copying.' },
  { key: 'build', who: 'the producer and lead engineer: a small team, a deterministic portable core, skinned characters whose every clip must be made, an asset pipeline that leans on an outside 3D generator, an engine that cannot be run on the development machine. You cost each entry honestly and say what a first playable feel test needs.' },
]

function judge_prompt(j, entries_text) {
  return GAME + `
## Your task: you are a JUDGE of the action-layer contest. You are ${j.who}
Six entries are summarised below; the full texts are ${OUT}/entry_*.md (the director's seed is entry F, in
${OUT}/entry_F-seed.md) - READ THE FULL TEXTS before scoring. Score every entry, choose one winner to build on,
and name the grafts and the cuts. Do not be kind to the director's seed because it is the director's.

${entries_text}
`
}

// ------------------------------------------------------------------ run
phase('Research')
log('Five research scouts on the web')
const digests = (await parallel(SCOUTS.map(s => () =>
  agent(scout_prompt(s), { label: `scout:${s.key}`, phase: 'Research', model: 'opus', schema: DIGEST_SCHEMA })
    .then(r => (r ? { key: s.key, ...r } : null))))).filter(Boolean)
if (!digests.length) { log('No research came back - stopping'); return { ok: false, stage: 'research' } }
const digests_text = digests.map(d => `### ${d.key}: ${d.topic}\n${d.summary}\nTechniques: ${d.techniques.map(t => `${t.name} (${t.seen_in})`).join('; ')}\nNeighbours: ${d.neighbours.map(n => `${n.game} - ${n.stay_clear_of}`).join('; ')}\nFull digest: ${d.file}`).join('\n\n')

phase('Design')
log('Five designers from five starting points; the director\'s seed is the sixth entry')
const seed_writer = agent(GAME + `
## Your task: file the director's seed as a contest entry
Write the text below, unchanged in substance, as ${OUT}/entry_F-seed.md, tidied into the same headings a
designer would use (pitch, verbs, strike and combo, fusion with the hour rule, opposition, feedback, cost,
open questions). Do not improve it, do not add ideas, do not judge it. Then answer "filed".
${SEED}`, { label: 'design:F-seed-filed', phase: 'Design', model: 'opus', effort: 'low' })
const entries = (await parallel(ANGLES.map(a => () =>
  agent(design_prompt(a, digests_text), { label: `design:${a.key}`, phase: 'Design', model: 'opus', schema: ENTRY_SCHEMA })
    .then(r => (r ? { key: a.key, ...r } : null))))).filter(Boolean)
await seed_writer
if (entries.length < 2) { log('Too few entries - stopping'); return { ok: false, stage: 'design', digests } }
const entries_text = entries.map(e => `### Entry ${e.key}: ${e.name}\nPitch: ${e.pitch}\nVerbs: ${e.verbs}\nStrike and combo: ${e.strike_and_combo}\nFusion: ${e.fusion_with_the_hour_rule}\nOpposition: ${e.opposition}\nFeedback: ${e.feedback}\nSixty seconds: ${e.sixty_seconds}\nCost: ${e.cost}\nRisks: ${e.risks}\nFull text: ${e.file}`).join('\n\n') + `\n\n### Entry F-seed: Fenerci (the director's seed)\n${SEED}`

phase('Judge')
log('Three judges: feel, soul, build')
const judgments = (await parallel(JUDGES.map(j => () =>
  agent(judge_prompt(j, entries_text), { label: `judge:${j.key}`, phase: 'Judge', model: 'opus', schema: JUDGMENT_SCHEMA })
    .then(r => (r ? { judge: j.key, ...r } : null))))).filter(Boolean)

phase('Synthesize')
const synth = await agent(GAME + `
## Your task: you are the LEAD DESIGNER - write the action layer of Sunturn
The contest is over. Read every entry (${OUT}/entry_*.md), the research digests (${OUT}/research_*.md) and the
three judgments below. Build ONE design: take the entry the judges favour (if they disagree, decide and say
why), graft what they ask for, cut what they ask to cut, and resolve every contradiction with the hour rule
by walking a player through the prologue's rule puzzle, Kapadokya's "The Calm" and the Street of Four Hours
(CHAPTERS_V2.md) with the new verbs in hand: what becomes better, what breaks, what you change.
Write ${REPO}/docs/design/ACTION.md, for a designer, an engineer and an animator to work from tomorrow:
1. the pitch and the pleasures; 2. the verbs with inputs (keyboard and mouse, gamepad) and ALL numbers of
feel (speeds, accelerations, jump heights, gravity up and down, coyote time, buffers, hit-stop, timings),
stated as starting values to be tuned; 3. the strike, the bounce and the combo, rule by rule, numbered like
MECHANIC.md so that tests can cite them; 4. how the action layer and the hour rule are one thing, with every
change to MECHANIC.md listed as old rule -> new rule -> why; 5. opposition, failure and retry (kindness: what
can and cannot be lost); 6. the feedback map: controller rumble patterns for a plain dual-motor pad, hit-stop,
camera shake, sound, and the substitutes for keyboard players; 7. quiet and motion: the pacing rules;
8. what each of the seven chapters gains (one set piece each; the vertical slice in detail); 9. the animation
list for Lale and Lokum, with counts; 10. what the core must add (physics in the play plane, collision data,
strike and combo state, feedback events) and what the Unreal side must add; 11. THE FEEL LAB: the smallest
playable test of the feel that can be added to the existing white test rig (docs/handoff/briefs/
demo1_hour_garden.md) so that the owner can hold it in their hands - exactly what to build, in what order,
and what must feel right before anything else is built; 12. open questions and the test that settles each;
13. originality notes (neighbours and how we differ). Also write a one-page Turkish summary for the owner as
${OUT}/OZET_AKSIYON_TR.md.

JUDGMENTS:
${JSON.stringify(judgments, null, 1)}

Final answer: the design in fifteen lines, where you departed from the judges and why, and the five things
most likely to be wrong.`, { label: 'design:synthesize', phase: 'Synthesize', model: 'opus' })

phase('Stress')
log('Three adversaries: the thumb, the rule and the tone, the cost')
const STRESS_SCHEMA = {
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
  },
  required: ['verdict', 'findings', 'best_things'],
}
const STRESSORS = [
  { key: 'thumb', brief: 'PLAY IT IN YOUR HEAD, MINUTE BY MINUTE. You are a demanding player with a controller. Take the numbers and rules of docs/design/ACTION.md literally and play the first ten minutes, then a late chapter, in detail: every input, every result. Where is it dull, floaty, fiddly, unreadable at speed, unfair, exhausting or over too soon? Where does the combo have no reason to exist? Where does the rumble become noise? Where does a keyboard player lose? Check the numbers against the research digests (docs/design/action/research_*.md): which values are outside what the best games use, and which are missing? Propose exact replacements.' },
  { key: 'rule-tone', brief: 'BREAK THE RULE AND THE TONE. Check docs/design/ACTION.md against docs/design/MECHANIC.md rule by rule and against docs/design/CHAPTERS_V2.md puzzle by puzzle: every contradiction, every puzzle that the new verbs trivialise (a jump over the lock, a strike that skips the thinking), every softlock the new freedom opens, every place where "kindness" (nothing is lost, no dead ends) is silently dropped. Then the tone: read docs/design/DIRECTION_V2.md - is this still an adult story about grief and time, or has it become a mascot platformer with a sad cutscene? Is the opposition meaningful or a monster of the week? Where would a critic say the action and the story do not belong to each other? Name the neighbours it now resembles too closely.' },
  { key: 'cost', brief: 'COST IT AND CUT IT. You are the producer. From docs/design/ACTION.md, docs/design/CORE_DELTA.md and docs/TECH_SPEC.md: count the animation clips and say how each could realistically be made (an outside generator\'s rig and motion library, hand-keyed by code, procedural); count the new core systems and their tests; estimate the level-design load per chapter now that the player can jump; list what in the existing design and code must be thrown away (the rail model, the validator\'s reachability proofs, the chapter layouts). Then propose the cut list that keeps the fun and halves the cost, the order of building in which the owner can FEEL it earliest, and what must be true of the feel lab before anything else is built.' },
]
const stress = (await parallel(STRESSORS.map(s => () =>
  agent(GAME + `\n## Your task: you are an ADVERSARY of the new action design. Do not edit files.\n${s.brief}\nReport only real problems, with the passage quoted and a concrete fix.`,
    { label: `stress:${s.key}`, phase: 'Stress', model: 'opus', schema: STRESS_SCHEMA })
    .then(r => (r ? { lens: s.key, ...r } : null))))).filter(Boolean)
const findings = []
for (const r of stress) for (const f of r.findings || []) findings.push({ source: r.lens, ...f })
log(`${findings.length} stress findings (${findings.filter(f => f.severity === 'breaks').length} that break)`)

phase('Revise')
const revise = await agent(GAME + `
## Your task: you are the LEAD DESIGNER again - revise the action layer after its stress test and make it binding
Three adversaries attacked docs/design/ACTION.md (the thumb; the rule and the tone; the cost). Their findings
are below. For EACH: accept and change the design, accept in part, or reject with a reason. Then:
1. Rewrite ${REPO}/docs/design/ACTION.md as the binding document (numbered rules; starting values; the cut list
   applied; the order of building).
2. Apply the consequences to ${REPO}/docs/design/MECHANIC.md (only the rules that really change; mark each
   change with the date), ${REPO}/docs/design/CHAPTERS_V2.md (only what the new verbs force: gates that a jump
   would skip, set pieces; keep every puzzle's logic) and ${REPO}/docs/design/CORE_DELTA.md (a new section for
   the movement model: physics in the play plane, authored collision, strike and combo state, feedback events,
   what replaces the rail-only reachability in the validator; and the build order).
3. Write ${REPO}/docs/handoff/briefs/feel_lab.md: the complete brief for the engineer who will add the FEEL
   LAB to the white test rig (read docs/handoff/briefs/demo1_hour_garden.md and what exists under
   Sunturn/Source/Sunturn/Shell/Demo/ and native/demo/): portable logic first with native tests of every
   number, then the thin Unreal part, then a round on the owner's PC; what the owner should be asked after
   playing it.
4. Rewrite ${OUT}/OZET_AKSIYON_TR.md: one page of plain, good Turkish for the owner - what they will be able
   to do with their hands, why it will be fun, what it means in the story, and what they will get to try first.
Do not touch documents other writers own tonight: docs/GAME_BIBLE.md, docs/CHARACTERS.md, docs/ART_DIRECTION.md,
docs/chapters/*.md, docs/design/NOTEBOOK.md.

FINDINGS:
${JSON.stringify(findings, null, 1)}

MUST NOT BE LOST: ${JSON.stringify(stress.flatMap(s => s.best_things || []), null, 1)}

Final answer (plain text, complete - it is saved as your report): per finding accepted / partly / rejected in
one line; the final rules in ten lines; the verbs and their inputs; what changed in MECHANIC.md; the feel lab
in five lines; what is still unproven; the questions only the owner can answer, each as a yes-or-no question
with your recommendation.`, { label: 'design:revise', phase: 'Revise', model: 'opus' })

return {
  ok: true,
  digests: digests.map(d => ({ key: d.key, topic: d.topic, summary: d.summary, file: d.file, techniques: d.techniques.length, neighbours: d.neighbours.length })),
  entries: entries.map(e => ({ key: e.key, name: e.name, pitch: e.pitch, file: e.file })),
  judgments,
  synth,
  stress: stress.map(s => ({ lens: s.lens, verdict: s.verdict, count: (s.findings || []).length })),
  findings,
  revise,
}
