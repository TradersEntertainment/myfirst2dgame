export const meta = {
  name: 'sunturn-items-I1',
  description: 'Items, phase I1: the first things she owns, in the feel lab. One engineer builds the portable half (the model, the data, the lab\'s rules, the book as a page model, records), a second the Unreal shell (keys, the book drawn, saving, the PC brief); three reviewers read the rules, the play and the Unreal side; one engineer repairs; the director closes it himself (gate, merge, PC round)',
  phases: [
    { title: 'Portable', detail: 'engineer A: the floor, the model, the data, the lab\'s rules, earning, the book\'s page model, records, the tool', model: 'opus' },
    { title: 'Shell', detail: 'engineer B: keys, the book drawn, saving, the owner\'s guide, the PC brief', model: 'opus' },
    { title: 'Review', detail: 'three reviewers: the rules, the play, the Unreal side', model: 'opus' },
    { title: 'Repair', detail: 'one engineer repairs what the reviewers found', model: 'opus' },
  ],
}

const WT = (args && args.wt) || '/home/user/wt/east'
const BRIEF = WT + '/docs/handoff/briefs/items_I1_lab.md'
const DESIGN = WT + '/docs/design/ITEMS.md'
const PROGRESS = WT + '/docs/handoff/reports/items__I1_PROGRESS.md'
const BASE = (args && args.base) || 'HEAD'
const EXTRA = (args && args.extra) || ''
const KEEP_OFF = (args && args.keep_off) || '/home/user/myfirst2dgame and /home/user/wt/feel-j (an animator works there on the figure\'s motion)'

const BUILD_SCHEMA = {
  type: 'object',
  properties: {
    summary: { type: 'string', description: 'what was built, item by item of the brief, in plain sentences' },
    core_tests_green: { type: 'boolean' },
    lab_tests_green: { type: 'boolean', description: 'make -C native/demo test JOBS=2 in five configurations' },
    mock_green: { type: 'boolean' },
    old_digests_unchanged: { type: 'boolean' },
    new_records: { type: 'string', description: 'each new record: its file, what it shows, its digests' },
    economy: { type: 'string', description: 'embers and cogs earned by time in the loop record; minutes to each purchase' },
    unreal_calls_added: { type: 'string', description: 'every Unreal class and function this part uses that the shell did not use before, each with the place whose pattern it follows; "none" for the portable half' },
    budgets: { type: 'string', description: 'glows, text lines and the probe state\'s size against their limits' },
    not_built: { type: 'string', description: 'every item of the brief that is not built or only partly, with the reason; empty if none' },
    unverified_until_pc: { type: 'string' },
    weakest: { type: 'string' },
  },
  required: ['summary', 'lab_tests_green', 'mock_green', 'old_digests_unchanged', 'not_built', 'weakest'],
}

const REVIEW_SCHEMA = {
  type: 'object',
  properties: {
    read: { type: 'string', description: 'which files and how much of them you read; which commands you ran' },
    findings: {
      type: 'array',
      items: {
        type: 'object',
        properties: {
          file: { type: 'string' },
          line: { type: 'number' },
          severity: { type: 'string', enum: ['will not compile', 'wrong at run time', 'moves an old digest', 'breaks the design', 'breaks a project rule', 'an exploit', 'risk', 'nit'] },
          what: { type: 'string' },
          evidence: { type: 'string', description: 'the command and its output, the documentation page, the existing pattern, or the sentence of the design this rests on' },
          fix: { type: 'string' },
        },
        required: ['file', 'severity', 'what', 'evidence', 'fix'],
      },
    },
    measured: { type: 'string', description: 'the play reviewer: minutes from nothing to the first cog and to each purchase, the best round with each set of items, as measured; others: empty' },
    verdict: { type: 'string', description: 'in two sentences: would you put this in the owner\'s hands as it is' },
  },
  required: ['read', 'findings', 'verdict'],
}

const REPAIR_SCHEMA = {
  type: 'object',
  properties: {
    summary: { type: 'string' },
    repaired: { type: 'string', description: 'each finding you repaired and how' },
    declined: { type: 'string', description: 'each finding you did not act on and why; empty if none' },
    core_tests_green: { type: 'boolean' },
    lab_tests_green: { type: 'boolean' },
    mock_green: { type: 'boolean' },
    old_digests_unchanged: { type: 'boolean' },
    gate_green: { type: 'boolean' },
    new_records: { type: 'string', description: 'each new record with its final digests' },
    economy: { type: 'string' },
    unverified_until_pc: { type: 'string' },
    for_the_owner_tr: { type: 'string', description: 'three plain Turkish lines for the owner: what he can now do in the game, with which keys' },
  },
  required: ['summary', 'repaired', 'declined', 'lab_tests_green', 'mock_green', 'old_digests_unchanged', 'gate_green', 'unverified_until_pc', 'for_the_owner_tr'],
}

const COMMON = `The project is a side-view action game for adults about a woman who lights a town's lamps with a staff; every flame keeps the hour it was lit in. It is an Unreal Engine 5.8 C++ project whose logic lives in portable C++ tested natively on Linux. Unreal cannot run on this machine: nothing of the shell can be executed here, so the shell is kept thin and every new line follows a pattern the file already uses. The working copy is ${WT} (its base commit is ${BASE}). This machine has 4 cores and other agents work on it: at most 2 build jobs (JOBS=2), builds and tests under \`nice -n 10\`, anything over five minutes in the background (then wait for it); a slow test is not a failed test. Never run a state-changing git command (no add, commit, checkout, stash, reset); read-only git (status, diff, log, show) is fine. Do not touch ${KEEP_OFF}.`

function portablePrompt() {
  return `You are engineer A of "items, phase I1": the portable half of the first things the heroine owns. ${COMMON}\n\n` +
    `Your brief is ${BRIEF}: read it whole, then the design it serves, ${DESIGN}, whole; both are binding. You build **Part A** (A0 to A9) and nothing of Part B. Before you write, read how the lab holds its lamps, its pole's flame, the breath, the goal and its hints, its events and its records (Sunturn/Source/Sunturn/Shell/Demo/st_feel_lab.h whole, the parts of st_feel_lab.cpp those names lead to, Core/st_strike.h, Core/st_breath.h, Shell/Demo/st_rumble_page.h as the pattern of a page of text, Shell/Demo/st_demo_replay.h for records and retune events, native/demo/feel_tool.cpp for how records, the help text and probe_feel.json are written, and the tests that pin the four digests). The item system takes the roads that exist with as few new ideas as possible.\n\n` +
    (EXTRA ? `From the director, beyond the brief:\n${EXTRA}\n\n` : '') +
    `Work in the order A0, A1, A2, A3 (one modifier at a time, each with its tests and its record before the next), A4, A5, A6, A7, A8, A9. After each, run the suite and check the four old digests: if one moves, stop and find why before going on. Keep ${PROGRESS} current after every step, so that a successor could go on from it if you stopped; end it with the section "for the shell engineer" the brief asks for. If an item cannot be built as written, say so with the evidence and build the nearest honest thing; never claim something you did not run. Look at every picture you make.\n\n` +
    `Before you finish: make -C native test green, make -C native/demo test JOBS=2 green in five configurations, the four old digests unchanged, the new records replaying to their pinned digests, bash native/mock_compile.sh still green (you may have changed headers the shell includes), probe_feel.json regenerated. Your final message is the structured result, in plain complete sentences.`
}

function shellPrompt(a) {
  return `You are engineer B of "items, phase I1": the Unreal shell's half. ${COMMON}\n\n` +
    `Your brief is ${BRIEF}: read it whole, then ${DESIGN}. Engineer A built Part A in this working copy; read ${PROGRESS} whole (its last section is written for you). A says: ${a.summary}\nNot built by A: ${a.not_built || 'nothing'}.\n\n` +
    `You build **Part B** (B1 to B4). Before you write, read the whole of how the lab's inputs, pages and texts travel through the shell today: Sunturn/Source/Sunturn/Shell/SunturnPlayerController.cpp (how keys become the lab's inputs, and how the rumble page takes keys while it is open), the part of Sunturn/Source/Sunturn/Shell/SunturnProbeDemo.cpp that draws the lab's HUD lines, the rumble page, the hint's line and the glows, how the session record is written to a file and how a replay's file is read, and the switches the lab already takes on the command line. Every line you add repeats one of those patterns; where no pattern exists for something the brief asks, build the nearest thing a pattern does cover and say so.\n\n` +
    (EXTRA ? `From the director, beyond the brief:\n${EXTRA}\n\n` : '') +
    `Write the list of every Unreal call you add as you add it (three reviewers read after you, one of them only the Unreal side). Add your steps to ${PROGRESS}. If A left something of Part A unfinished that Part B needs, finish it the portable way with its tests.\n\n` +
    `Before you finish: bash native/mock_compile.sh green with its selftest, make -C native test and make -C native/demo test JOBS=2 green in five configurations, the four old digests unchanged, probe_feel.json regenerated, docs/KURULUM.md and the PC brief written, and ${WT}/docs/handoff/reports/items__I1_final.md written as the brief says. Your final message is the structured result, in plain complete sentences.`
}

function reviewRulesPrompt(a, b) {
  return `You are a careful engineer reviewing the portable C++ of a pass before it is merged. ${COMMON}\n\n` +
    `Review ONLY; change no file. Read the brief ${BRIEF} and the design ${DESIGN}, then the diff against the base outside the Unreal shell: \`git -C ${WT} diff ${BASE} -- Sunturn/Source/Sunturn/Core Sunturn/Source/Sunturn/Shell/Demo native Sunturn/Content/Sunturn/Data\` (large data files by name only) plus untracked new files (\`git -C ${WT} status --porcelain\`). The engineers say: old digests unchanged ${a.old_digests_unchanged} / ${b ? b.old_digests_unchanged : 'n/a'}; not built: ${a.not_built || 'nothing'}.\n\n` +
    `Check, with evidence: (1) **the old rule did not move**: are the four old records' digests still asserted by tests that run, and is there any path by which a modifier that is neutral still changes a float's rounding or an order of evaluation in the old code (read every place the rules now read a modifier); run \`nice -n 10 make -C ${WT}/native/demo test JOBS=2\` only if no build is running there, otherwise read the sources; (2) **each modifier does what ITEMS.md says and its guard holds**: the passing flame never touches a burning lamp, never lights a refusing lamp, adds no link and holds no breath open; the twin wick's kept flame is touched by nothing but the swap; the match can be struck only as a standing act at a lamp that has refused her flame in this round, never at a fixed lamp, never by accident, and returns only when the brief says; find the input sequence that breaks each and say whether a test covers it; (3) **earning cannot be farmed**: each lamp once a round, each bell once a breath, each cog once ever; look for a way to earn by capping, putting out, restarting or opening the book; (4) determinism: the new records replay to their digests in all five configurations, purchases inside a record are events, nothing reads a clock or an unordered container's order; (5) the model's text form reads back to an equal state, tolerates unknown ids and a broken text, and its digest covers every field; (6) the portable code rules of docs/TECH_SPEC.md (no Unreal includes, no exceptions or RTTI, no locale-dependent functions, snake_case functions, no ALL_CAPS identifiers, no macros); (7) budgets and array bounds (glows, text lines, the probe state's size against docs/BUGS.md B-030); (8) tests that cannot fail: name each. Report defects only, each with its evidence and a concrete fix.`
}

function reviewPlayPrompt(a) {
  return `You are a game designer who has shipped action games with light progression, reviewing the first playable slice of an item system before it reaches the one player it was made for. ${COMMON}\n\n` +
    `Review ONLY; change no file under the working copy except files of your own under /tmp. The owner asked, in his words: progression enough to hook a player, and no fiddly arranging of items. Read the design ${DESIGN} and the brief ${BRIEF}, then ${PROGRESS}. Then PLAY it, through the tool the engineers built (${WT}/native/demo: build it with \`nice -n 10 make -C ${WT}/native/demo -j2\` targets as the progress log names; the records are scripts of inputs: read the existing ones and the new ones, and write your own under /tmp). The engineer says about the economy: ${a.economy || 'nothing stated'}.\n\n` +
    `Measure and report: (1) from nothing, playing as a newcomer would (not optimally), the minutes to the first ember, the first cog, the first purchase, and to owning everything that is built; is there a stretch of more than three minutes in which nothing moves forward; (2) the best round you can script with each set of items (none; each staff step alone; all), and whether any item makes the street play itself, makes another item pointless, or is never worth buying first; (3) **every way to earn without playing** (capping and relighting, putting out, restarting, opening the book, standing still): try each; (4) the hour rule: with every item owned, is "which hour does this lamp take, and who holds it" still a question the player answers; (5) the book: can each purchase be made with one hand on W A S D and the mouse without reading a manual; does a line always say the one thing missing; (6) the Turkish of every line the player reads (items.json, the book's lines, the hints): is it natural, short and adult; give a better wording where it is not; the English under it; (7) what the best game of this kind would have here that nobody asked for (name at most three things, each small enough for this phase's repair round). Report defects as findings with evidence (the script and the numbers); put your measurements in "measured".`
}

function reviewUnrealPrompt(b) {
  return `You are a senior Unreal Engine 5 engineer reviewing code that cannot be compiled or run before it reaches the owner's PC, where every failed round costs hours. ${COMMON}\n\n` +
    `Review ONLY; change no file. Read the brief ${BRIEF} (Part B), then the diff of the Unreal side against the base: \`git -C ${WT} diff ${BASE} -- Sunturn/Source/Sunturn/Shell Sunturn/Source/Sunturn/Sunturn.Build.cs Sunturn/Content/Python tools Sunturn/Paketle.bat Sunturn/Config\` minus Shell/Demo, plus any untracked new files there (\`git -C ${WT} status --porcelain\`), and enough of the files around each change to judge it. The engineer's own list of new Unreal calls: ${b.unreal_calls_added || 'none stated'}\n\n` +
    `For every Unreal class, function, key name and property the diff adds, check: does it exist with that signature in UE 5.8 (look it up in the engine's documentation on the web, dev.epicgames.com/documentation; the engine source is not on this machine; if the web is not reachable say so and judge from the patterns already in the file); is its header included and its module in the Build.cs dependencies; and above all four things. First, **the keys**: Tab, Q, E and the mouse buttons in the lab against what the garden and the editor's play window already do with them (Tab and the mouse's focus, a key bound twice in one place, a key that reaches both the book and the play while the book is open); what the gamepad does. Second, **the saved file**: the folder it is written to in a packaged build (is it writable when the game runs from a folder the owner unzipped), what happens when it cannot be written or is half written, that a replay never reads or writes it, and that nothing of the owner's name or path is logged. Third, **the book drawn**: the text's size and wrap at 1920 pixels with the longest Turkish line of items.json, Turkish letters in the font the HUD uses, what is drawn on the first frame. Fourth, **the unity build**: any file-scope name in a shell .cpp that an engine header could also declare (Map, Set, Array, Name, Text, Lock, Min, Max, Log and their like); the mock compile cannot see this. Compare every call with the nearest existing pattern and the verified entries of docs/ue_api_facts.json; check docs/BUGS.md B-030 (the probe's reflected state and the 64 KB limit). Report defects only, each with its evidence and a concrete fix; do not pad with style remarks.`
}

function repairPrompt(findings, measured) {
  return `You are the engineer of "items, phase I1", back for the repair round. ${COMMON}\n\n` +
    `Read the brief ${BRIEF}, the design ${DESIGN} and ${PROGRESS} (your predecessors' log; the working copy is its state). Three reviewers read and played the work. The play reviewer measured: ${measured || 'nothing stated'}\n\nTheir findings:\n\n${findings}\n\n` +
    `Repair every finding of severity "will not compile", "wrong at run time", "moves an old digest", "breaks the design", "breaks a project rule" and "an exploit"; weigh each "risk" and repair it unless the repair is riskier than the risk (say why); ignore nits unless they are one line. Where the play reviewer gives a better Turkish wording, take it unless it changes the meaning. If the economy as measured leaves a newcomer more than three minutes with nothing moving forward, or lets everything be owned in under five minutes, change the prices or the earnings in the data (not the design's structure) and say what you changed and what it measures now. If you believe a finding is wrong, do not act on it and say why with evidence. Then finish what the brief's items left open if anything was reported as not built, as far as it is safe. A record whose digest moves because of a repair is re-pinned with the reason written beside it; the four old digests never move.\n\n` +
    `Before you finish: make -C native test green, make -C native/demo test JOBS=2 green in five configurations, bash native/mock_compile.sh green with its selftest, the four old digests unchanged, probe_feel.json regenerated, the gate green (GATE_JOBS=2, GATE_TMP an empty folder of your own under /tmp, the mode that fits an uncommitted tree: read tools/ci/gate.sh for its modes), the final report ${WT}/docs/handoff/reports/items__I1_final.md and the PC brief brought up to date with what changed. Your final message is the structured result, in plain complete sentences.`
}

phase('Portable')
const a = await agent(portablePrompt(), { label: 'engineer A: the portable half', phase: 'Portable', model: 'opus', schema: BUILD_SCHEMA })
if (!a) { log('engineer A returned nothing'); return { built: false } }
log(`portable half done: lab tests ${a.lab_tests_green}, old digests unchanged ${a.old_digests_unchanged}; not built: ${a.not_built || 'nothing'}`)

phase('Shell')
const b = await agent(shellPrompt(a), { label: 'engineer B: the shell', phase: 'Shell', model: 'opus', schema: BUILD_SCHEMA })
if (!b) { log('engineer B returned nothing: the reviewers read the portable half only') }
else log(`shell done: mock ${b.mock_green}, lab tests ${b.lab_tests_green}; not built: ${b.not_built || 'nothing'}`)

phase('Review')
const reviewers = [
  { who: 'rules', run: () => agent(reviewRulesPrompt(a, b), { label: 'review: the rules', phase: 'Review', model: 'opus', schema: REVIEW_SCHEMA }) },
  { who: 'play', run: () => agent(reviewPlayPrompt(b || a), { label: 'review: the play', phase: 'Review', model: 'opus', schema: REVIEW_SCHEMA }) },
]
if (b) reviewers.push({ who: 'Unreal', run: () => agent(reviewUnrealPrompt(b), { label: 'review: the Unreal side', phase: 'Review', model: 'opus', schema: REVIEW_SCHEMA }) })
const results = await parallel(reviewers.map(r => r.run))
const reviews = results.map((r, i) => r ? { ...r, who: reviewers[i].who } : null).filter(Boolean)
const all = reviews.flatMap(r => (r.findings || []).map(f => ({ ...f, reviewer: r.who })))
const serious = all.filter(f => f.severity !== 'nit')
const measured = (reviews.find(r => r.who === 'play') || {}).measured || ''
log(`review done: ${all.length} findings, ${serious.length} above a nit; reviewers back: ${reviews.map(r => r.who).join(', ')}`)

let repair = null
if (serious.length > 0 || !b) {
  phase('Repair')
  const text = all.map((f, i) => `${i + 1}. [${f.severity}] (${f.reviewer}) ${f.file}${f.line ? ':' + f.line : ''}: ${f.what}\n   evidence: ${f.evidence}\n   fix: ${f.fix}`).join('\n') || 'none'
  repair = await agent(repairPrompt(text, measured), { label: 'engineer: repair', phase: 'Repair', model: 'opus', schema: REPAIR_SCHEMA })
}

return { built: true, portable: a, shell: b, reviews, findings: all, repair }
