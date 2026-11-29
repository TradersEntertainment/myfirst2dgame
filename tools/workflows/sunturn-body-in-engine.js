export const meta = {
  name: 'sunturn-body-in-engine',
  description: 'The heroine\'s body, stage 2: her rigged body becomes a skeletal mesh of the project, the lab hands the shell her pose, the shell poses one mesh; two reviewers read the Unreal side and the data side; the engineer repairs what they find; the director closes it himself (gate, merge, PC round)',
  phases: [
    { title: 'Build', detail: 'one engineer: the body as an asset, the lab\'s pose in the world view, the shell\'s posed mesh, tests, PC brief', model: 'opus' },
    { title: 'Review', detail: 'two reviewers: the Unreal side against the engine\'s documentation, the data and rules side', model: 'opus' },
    { title: 'Repair', detail: 'the engineer repairs what the reviewers found', model: 'opus' },
  ],
}

const WT = '/home/user/wt/east'
const BRIEF = WT + '/docs/handoff/briefs/body_stage2_in_engine.md'
const BASE = (args && args.base) || 'HEAD'
const EXTRA = (args && args.extra) || ''

const BUILD_SCHEMA = {
  type: 'object',
  properties: {
    summary: { type: 'string', description: 'what was built, item by item of the brief, in plain sentences' },
    tests_green: { type: 'boolean' },
    mock_green: { type: 'boolean' },
    digests_unchanged: { type: 'boolean' },
    gate_green: { type: 'boolean' },
    unreal_calls_added: { type: 'string', description: 'every Unreal class and function this pass uses that the shell or the editor Python did not use before, each with the place whose pattern it follows' },
    budgets: { type: 'string', description: 'world parts, glows, lights and the probe state size against their limits' },
    not_built: { type: 'string', description: 'every item of the brief that is not built or only partly, with the reason; empty if none' },
    unverified_until_pc: { type: 'string' },
    weakest: { type: 'string' },
  },
  required: ['summary', 'tests_green', 'mock_green', 'digests_unchanged', 'unreal_calls_added', 'not_built', 'unverified_until_pc', 'weakest'],
}

const REVIEW_SCHEMA = {
  type: 'object',
  properties: {
    read: { type: 'string', description: 'which files and how much of them you read' },
    findings: {
      type: 'array',
      items: {
        type: 'object',
        properties: {
          file: { type: 'string' },
          line: { type: 'number' },
          severity: { type: 'string', enum: ['will not compile', 'wrong at run time', 'missing from the cooked build', 'breaks a project rule', 'risk', 'nit'] },
          what: { type: 'string' },
          evidence: { type: 'string', description: 'the documentation page, the existing pattern in the file, or the rule this rests on' },
          fix: { type: 'string' },
        },
        required: ['file', 'severity', 'what', 'evidence', 'fix'],
      },
    },
    verdict: { type: 'string', description: 'in two sentences: would you send this to the PC as it is' },
  },
  required: ['read', 'findings', 'verdict'],
}

const REPAIR_SCHEMA = {
  type: 'object',
  properties: {
    summary: { type: 'string' },
    repaired: { type: 'string', description: 'each finding you repaired and how' },
    declined: { type: 'string', description: 'each finding you did not act on and why; empty if none' },
    tests_green: { type: 'boolean' },
    mock_green: { type: 'boolean' },
    digests_unchanged: { type: 'boolean' },
    gate_green: { type: 'boolean' },
    unverified_until_pc: { type: 'string' },
  },
  required: ['summary', 'repaired', 'declined', 'tests_green', 'mock_green', 'digests_unchanged', 'gate_green', 'unverified_until_pc'],
}

const COMMON = `The project is a side-view action game: an Unreal Engine 5.8 C++ project whose logic lives in portable C++ tested natively on Linux. Unreal cannot run on this machine: nothing of the shell can be executed here, so the shell is kept thin and every new line follows a pattern the file already uses. The working copy is ${WT} (its base commit is ${BASE}). This machine has 4 cores and other agents work on it: at most 2 build jobs (JOBS=2), builds and tests under \`nice -n 10\`, anything over five minutes in the background (then wait for it); a slow test is not a failed test. Never run a state-changing git command (no add, commit, checkout, stash, reset); read-only git (status, diff, log, show) is fine. Do not touch /home/user/myfirst2dgame or /home/user/wt/feel-j (an animator works there on the same figure's motion).`

function buildPrompt() {
  return `You are the engineer of stage 2 of "the heroine's body": she goes into the game as one posed skeletal mesh. ${COMMON}\n\n` +
    `Your brief is ${BRIEF}. Read it whole before anything else; it is binding, and it names what to open first. Work in the order of its items. Before you write shell code, read the whole of how the kit's meshes travel today, end to end (pipeline/cozykit/kit.py and its profile, the sidecars under Sunturn/SourceAssets/meshes/kit/, Sunturn/Content/Python/sunturn_setup/ with run_blocking, the part of Sunturn/Source/Sunturn/Shell/SunturnProbeDemo.cpp that places kit pieces and draws the lab's parts, the pack step), and how the project posed a skeletal figure once before (Sunturn/Source/Sunturn/Shell/SunturnSkelTest.cpp and every skeletal entry of docs/ue_api_facts.json). Her body takes the same road with as few new ideas as possible.\n\n` +
    (EXTRA ? `From the director, beyond the brief:\n${EXTRA}\n\n` : '') +
    `Keep ${WT}/docs/handoff/reports/body__stage2_PROGRESS.md current after every step, so that a successor could go on from it if you stopped. If an item cannot be built as written, say so with the evidence and build the nearest honest thing; never claim something you did not run. Two reviewers will read your Unreal code and your data after you: write the list of every Unreal call you add as you add it.\n\n` +
    `Before you finish: make -C native/demo test JOBS=2 green in five configurations, bash native/mock_compile.sh green, the four records' digests unchanged, probe_feel.json regenerated, and the gate as the brief says. Your final message is the structured result, in plain complete sentences.`
}

function reviewUnrealPrompt(build) {
  return `You are a senior Unreal Engine 5 engineer reviewing code that cannot be compiled or run before it reaches the owner's PC, where every failed round costs hours. ${COMMON}\n\n` +
    `Review ONLY; change no file. Read the brief ${BRIEF} (items 1, 3, 4 and 7), then the diff of the Unreal side against the base: \`git -C ${WT} diff ${BASE} -- Sunturn/Source/Sunturn/Shell Sunturn/Source/Sunturn/Sunturn.Build.cs Sunturn/Content/Python tools Paketle.bat\` plus any untracked new files there (\`git -C ${WT} status --porcelain\`), and enough of the files around each change to judge it. The engineer's own list of new Unreal calls: ${build.unreal_calls_added}\n\n` +
    `For every Unreal class, function, property and Python editor call the diff adds, check: does it exist with that signature in UE 5.8 (look it up in the engine's documentation on the web, dev.epicgames.com/documentation; the engine source is not on this machine; if the web is not reachable say so and judge from the patterns already in the file); is its header included and its module in the Build.cs dependencies; are stored UObject pointers kept alive (UPROPERTY or a rooted owner) and components created, attached, registered and given the right mobility for things that move every frame; are assets loaded by a path that matches where the import puts them; and above all three things. First, **will her skeletal mesh, its skeleton and its materials be in the COOKED build**: an asset loaded only by a path string at run time is not cooked unless something the cooker sees references it or a setting lists its folder: read how the kit is made to cook and whether her body follows exactly that. Second, **the import**: will the headless run make a SKELETAL mesh with its skeleton from the file as exported (the glTF route and, if shipped, the FBX route), what the importer does with bone names and with a root, and whether the log line the PC brief waits for can be relied on. Third, **the posing**: the component used, how its reference pose is read, the space each bone is set in, the order (parent first), the axis conversion against the brief's formula, what happens on the first frame before the mesh is ready, and whether anything else (an animation instance, a physics asset) will fight the pose. Compare every call with Sunturn/Source/Sunturn/Shell/SunturnSkelTest.cpp and the verified entries of docs/ue_api_facts.json. Check docs/BUGS.md B-030 (the probe's reflected state and the 64 KB limit). Report defects only, each with its evidence and a concrete fix; do not pad with style remarks.`
}

function reviewDataPrompt(build) {
  return `You are a careful engineer reviewing the portable C++ and the asset pipeline of a pass before it is merged. ${COMMON}\n\n` +
    `Review ONLY; change no file. Read the brief ${BRIEF}, then the diff against the base outside the Unreal shell: \`git -C ${WT} diff ${BASE} -- Sunturn/Source/Sunturn/Shell/Demo Sunturn/Source/Sunturn/Core native pipeline Sunturn/SourceAssets Sunturn/Content/Sunturn/Data docs/handoff/briefs\` (binary files by name only) plus untracked new files (\`git -C ${WT} status --porcelain\`). The engineer says: tests ${build.tests_green}, digests unchanged ${build.digests_unchanged}; not built: ${build.not_built || 'nothing'}.\n\n` +
    `Check, with evidence: (1) the rule did not move: run \`nice -n 10 make -C ${WT}/native/demo test JOBS=2\` only if no build of it is running, otherwise read the test sources: are the four records' digests still asserted, and do the new tests assert something that could fail (name any test that cannot fail); (2) the figure the data file names exists with its rest file and its sidecar, the rest file the lab reads is byte-equal to the one Blender wrote, and the world view's bones are exactly solve_body's output for the same step (run the tool and compare numbers for the showpiece's step 126); (3) the fallback: with no body the game's data and drawing are what they were before this pass (compare probe_feel.json and the capsule parts); (4) the portable code rules of docs/TECH_SPEC.md in Shell/Demo and Core (no Unreal includes, no exceptions or RTTI, no locale-dependent functions, snake_case functions, no ALL_CAPS identifiers, no macros); (5) budgets and array bounds (the number of driven bones against its limit, the probe state's size against docs/BUGS.md B-030); (6) the PC brief docs/handoff/briefs/feel_lab_pc_roundBody.md: its silent-path lines and its capture-proof rule are word for word those of docs/handoff/briefs/feel_lab_pc_roundKit.md, each of the brief's item 7 questions is asked, and the two reference stills of item 5 exist and were looked at; (7) file sizes: nothing over 8 MB added. Report defects only, each with its evidence and a concrete fix.`
}

function repairPrompt(findings) {
  return `You are the engineer of stage 2 of "the heroine's body", back for the repair round. ${COMMON}\n\n` +
    `Read the brief ${BRIEF} and ${WT}/docs/handoff/reports/body__stage2_PROGRESS.md (your predecessor's log; the working copy is its state). Two reviewers read the work. Their findings:\n\n${findings}\n\n` +
    `Repair every finding of severity "will not compile", "wrong at run time", "missing from the cooked build" and "breaks a project rule"; weigh each "risk" and repair it unless the repair is riskier than the risk (say why); ignore nits unless they are one line. If you believe a finding is wrong, do not act on it and say why with evidence. Then finish what the brief's items left open if anything was reported as not built, as far as it is safe.\n\n` +
    `Before you finish: make -C native/demo test JOBS=2 green in five configurations, bash native/mock_compile.sh green, the four digests unchanged, probe_feel.json regenerated, the gate green (GATE_JOBS=2, GATE_TMP an empty folder of your own under /tmp, the mode that fits an uncommitted tree), the final report and the PC brief brought up to date with what changed. Your final message is the structured result, in plain complete sentences.`
}

phase('Build')
const build = await agent(buildPrompt(), { label: 'engineer', phase: 'Build', model: 'opus', schema: BUILD_SCHEMA })
if (!build) { log('the engineer returned nothing'); return { built: false } }
log(`build done: tests ${build.tests_green}, mock ${build.mock_green}, digests ${build.digests_unchanged}; not built: ${build.not_built || 'nothing'}`)

phase('Review')
const reviews = (await parallel([
  () => agent(reviewUnrealPrompt(build), { label: 'review: the Unreal side', phase: 'Review', model: 'opus', schema: REVIEW_SCHEMA }),
  () => agent(reviewDataPrompt(build), { label: 'review: data and rules', phase: 'Review', model: 'opus', schema: REVIEW_SCHEMA }),
])).filter(Boolean)
const all = reviews.flatMap((r, i) => (r.findings || []).map(f => ({ ...f, reviewer: i === 0 ? 'Unreal' : 'data' })))
const serious = all.filter(f => f.severity !== 'nit')
log(`review done: ${all.length} findings, ${serious.length} above a nit`)

let repair = null
if (serious.length > 0) {
  phase('Repair')
  const text = all.map((f, i) => `${i + 1}. [${f.severity}] (${f.reviewer}) ${f.file}${f.line ? ':' + f.line : ''}: ${f.what}\n   evidence: ${f.evidence}\n   fix: ${f.fix}`).join('\n')
  repair = await agent(repairPrompt(text), { label: 'engineer: repair', phase: 'Repair', model: 'opus', schema: REPAIR_SCHEMA })
}

return { built: true, build, reviews, findings: all, repair }
