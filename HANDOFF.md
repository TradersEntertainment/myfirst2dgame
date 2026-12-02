# SUNTURN (Gündöndü) — Handoff

Last updated 2026-11-27 by the **second** production session (branch
`claude/quirky-pascal-11u958`). The first session was paused when the owner's usage quota ran
out and the project moved to a new Claude account. **A new session has none of the previous
conversations. This file plus `docs/` is the whole memory. Read it first.**

Owner: Turkish-speaking, beginner with Unreal, on Windows 11. Talk to them in Turkish.
The owner asked for: a cozy 2.5D world-journey adventure/puzzle game with very good visuals,
in **Unreal Engine 5**, with the coding done by **Opus sub-agents** while the main session
acts as the idea person / creative director. Quota is limited: **one workflow at a time, and
say how many agents and roughly how long before every big step.**

---

## 1. Read these, in this order
1. `docs/GAME_BIBLE.md` — the game (story, astrolabe mechanic, twelve-hour world tour, v1 scope).
2. `docs/TECH_SPEC.md` — **binding** architecture and rules. §0 explains why it looks the way it
   does; §9.6 holds the decisions of the first verification pass.
3. `docs/ART_DIRECTION.md`, `docs/STYLE_DECISION.md`, `docs/CHARACTERS.md`.
4. `docs/chapters/*.md` — scene designs (P and I are fully detailed; IV, IX, X, XII, finale are director's briefs).
5. `docs/CORE_ARCHITECTURE.md`, `docs/DATA_FORMATS.md`, `native/INTEGRATION_NOTES.md` — the core's design.
6. `docs/UE_API_FACTS.md`, `docs/SETUP_SCRIPT.md`, `docs/AUDIO.md`.
7. `docs/SHELL_PROBE_STATUS.md` — what the Unreal probe is, what was verified and how, ranked risks.
   `docs/KURULUM.md` — the owner's Turkish setup guide (keep it true whenever keys, paths or steps change).
8. `docs/handoff/reports/*.md` — the final reports of every agent that finished (`verify__*.md`
   are the step-1 verification workflow). `docs/handoff/pc_runs/<date>/` — evidence from real
   builds on the owner's PC. Read the ones for whatever you touch.

## 2. The one constraint that shapes everything — and how it loosened
Unreal cannot run in the cloud environment (no GPU, no engine download). All game logic is a
**portable C++ core** tested here; Unreal is a **thin shell**; content is **glTF / OGG / JSON**
verified here with Blender renders.

**The owner's PC (answers to the two questions the first session left open):**
- Windows 11. **Unreal Engine 5.8.4** from the Epic Games Launcher, installed at
  **`D:\Epic Games\UE_5.8`** (not the default `C:\Program Files\Epic Games\UE_5.8`).
  **Visual Studio 2022 17.14.45** (MSVC 14.44.35207) with the workloads "Game development with
  C++", "Desktop development with C++", ".NET desktop development". Visual Studio 2026 (18.12.1,
  MSVC 14.52) is installed side by side — Unreal 5.8 has reported problems with it; we want the
  VS 2022 toolchain (see the PC run report for which one UnrealBuildTool really picked).
- The repository is cloned with GitHub Desktop to **`C:\Sunturn`** (project: `C:\Sunturn\Sunturn`).
  The owner's Desktop / Documents live inside OneDrive with Turkish letters in the path — never
  put the project there.
- GPU: **RTX 3090** (the probe runs at about 135 fps at Epic quality with software Lumen). RAM and free
  disk were never asked; nothing has needed them yet.
- **Remote Control works, with one detour.** The owner runs `claude remote-control` in a console
  in `C:\Sunturn` (answers: enable = y, spawn mode = 1 same-dir) and leaves the window open.
  `list_computer_folders` stays empty (the folder cannot be attached to the cloud session), but
  `list_environments` then shows a **bridge** environment named like `DESKTOP-…:C:\Sunturn:…`,
  and `create_session` with that `environment_id` starts a helper Claude session **on the PC**.
  The first attempt is refused until the owner answers a trust card (`confirm_repository_trust`
  with the digest the refusal gives). Brief that helper like a colleague (it has only the repo),
  authorise it explicitly to commit and push to the session branch, and watch it with
  `get_session` / `list_events`. It has the **real engine headers and the real compiler**: this
  is how compile errors get fixed without human round-trips. It cannot press keys in the editor;
  Play and F9 are still the owner's two-minute job.

## 2b. News of the second session's evening (read this before §3 — it supersedes parts of it)

**The owner changed the brief** (2026-11-27, verbatim spirit): "Make a very innovative game, go beyond the
limits, everyone should say *wow, how is that a mechanic*; you have access to everything, run as many Opus
agents as you need, do not ask me for permission; the rest is yours." Quota is no longer the constraint it was;
still say how big a step is, but do not wait for an answer.

**The signature mechanic was redesigned.** A design contest (five independent designers, the director's own
seed, a prior-art researcher, three judges; record in `docs/design/contest/`) chose **"Işığın Saati / The Hour
in the Light"**: the chapter's sky keeps its hour (astrolabe, as before), but *every flame remembers the hour it
was lit in*, and whatever its light touches lives by that hour. Lokum's lantern carries an hour; a taper passes
it from flame to flame; the collected lenses are burning-glasses that kindle their hour anywhere; shadow blocks
it. Final design: `docs/design/MECHANIC.md`, `CHAPTERS_V2.md`, `CORE_DELTA.md`, Turkish one-pager
`docs/design/OZET_TR.md` (written by the workflow `tools/workflows/sunturn-mechanic-design-*.js`; **if those files
are missing, that workflow did not finish — re-run it**). The bible, the character sheet and the chapter
documents are updated by the same workflow. Things to stay clear of: Michael Ende's *Momo* (girl, tortoise,
frozen world, hours handed out) and the time-shift spheres of well-known games — "glints, not a globe".
The biggest open risk is readability by day; the first thing to build is the **readability slice** described in
`CORE_DELTA.md`.

**The Unreal probe has been built and photographed on the owner's PC without the owner.**
- Evidence and full reports: `docs/handoff/pc_runs/2026-11-27/` (REPORT.md, captures in `auto/`, `auto3/`).
  First build: 0 errors. Import: 3 meshes, 239 sounds, 0 errors. GPU: RTX 3090, about 135 fps.
- New shell switches for unattended runs: `-SunturnShot=<s>`, `-SunturnShotName=<tag>`, `-SunturnShotQuit`
  (run with `UnrealEditor.exe Sunturn.uproject -game -windowed -ResX=1920 -ResY=1080 -unattended ...`).
- The PC helper session (`create_session` on the bridge environment, see §2) runs in permission mode Auto; it
  is briefed in English, commits and pushes to the session branch, and cannot press keys.
  **Auto mode is something only the owner can give, on the PC**: `create_session` with `permission_mode: auto`
  is refused while this (parent) session is in default mode, and a default-mode helper stalls at its first
  permission prompt when the owner is away. So keep **one** helper session alive and reuse it with
  `send_message` (the one from 2026-11-27 is `session_01KvFQytNkJcHtABVGxQo5dK`, title "PC derleme mühendisi");
  open a new one only when the owner is at the PC to switch it to Auto.
- **The Linux gate lags behind the PC after every helper round**: when the helper changes shell or setup code
  against the real headers, `native/mock_compile.sh` and `pipeline/tests/test_setup.py` fail here until the
  facts files, the stub generator and the fake `unreal` module are taught the same facts. Run that catch-up
  after each round (one agent), with the helper's REPORT.md as evidence.
- Hardware ray tracing is pinned off (one start-up GPU hang with it on).
- **PC rounds 4 and 5 (same evening), both 0 errors / 0 warnings** (REPORT.md "Round 4", "Round 5"; pictures in
  `auto4/`, `auto5/`): the dial's phase names are Turkish; `-SunturnProbeFile=<name>` loads another probe file
  (`probe_gallery.json` exists); **MSVC accepted M2's rewritten core files without a complaint**; the first 14
  assets from `pipeline/cozykit` imported with 0 errors - masked two-sided foliage with its alpha and custom
  normals intact, `opaque_metal` and `emit_lamp` slots present, `KHR_materials_emissive_strength` arriving as
  the scalar `EmissiveStrength`, scales and orientation right. Learned: **statics have no emissive control**
  (the shell scales `emit_*` only for dynamic props, so a lamp placed as a static burns all day); Interchange
  makes one texture asset per material use of an image; the probe has **no camera switch** (no close-ups
  unattended); the probe's built-in figure and lantern stand at x = -3 and x = 6. The Linux gate is green
  after round 5 (mock compile, 70 setup tests).
- **Round 3 is caught up on the Linux side** (report: `docs/handoff/reports/gate3__catch-up-round3.md`): facts,
  stubs and the fake `unreal` module know the run-time font recipe and the instanced-mesh material flags; the
  gate is green again. Two changes made here are **waiting for a real build (PC round 4)**: the dial's phase
  names in Turkish (`SunturnProbeSky.cpp` / `SunturnProbeUi.cpp`) and the setup package's flag roll-back and
  `instancing_done` state mark (`sunturn_setup/importer.py`, `runner.py`).

**Tools the owner connected today.**
- **Tripo** (AI 3D models; annual plan, about 25,000 credits a month): the subscription credits work only
  through Tripo Studio and its **MCP server**, which is installed in Claude Code *on the owner's PC*
  (`claude mcp add ... tripo https://msapi.tripo3d.ai/mcp`, authorised). So model generation runs through a PC
  helper session. A REST key for `api.tripo3d.ai` is also stored as a network secret here, but that wallet has
  **0 credits**. A **style test** (six assets, hard budget 1,500 credits) was handed to the PC helper on the
  evening of 2026-11-27: results land in `pipeline/_explore/tripo_test/` (GLB files, previews, `manifest.json`,
  `REPORT.md`). **If that folder is missing, the test did not run.** No production asset may come from Tripo
  before the director has rendered the test set next to our own style-B assets and written the verdict into
  `docs/STYLE_DECISION.md`. Prompts sent to Tripo never contain the game's, the owner's or the characters' names.
- **ElevenLabs**: still broken — the secret is stored under the header `Authorization`; it must be `xi-api-key`.

**Scheduled reminders no longer work.** After the trust elevation needed for the PC helper
(`confirm_repository_trust`), `send_later` / triggers into this session fail with ACCESS_DENIED. Chain work
through task-completion wake-ups instead: workflows notify on completion, and a background shell loop that
polls `git ls-remote` wakes the session when the PC helper pushes.

**Concurrency.** A workflow here runs at most two agents at a time (4 CPU cores). Do not put a long side lane
into the same workflow as the critical path.

**The Workflow tool relays the owner's LATEST chat message to every agent as "the user request".** Learned the
hard way on 2026-11-27: the owner asked a side question in the middle of the work ("could you reach Tripo?"),
and every workflow launched after that told its agents that this question was the only user voice and that the
computed task could not extend it - a look-dev agent then answered the question and built nothing, and the
six "blind testers" behind it tested pictures that did not exist (2.5 minutes, 16 agents, no result). Workflows
launched BEFORE the message kept working. So: after any narrow owner message, do not launch a workflow for big
work. Either delegate with the **Agent tool** (its prompt is the whole context; chain the stages yourself on
the completion notifications), or wait until the owner has written something like "devam et" again. A
one-agent probe workflow ("quote the messages before this one") shows in five seconds what agents will see.

## 2c. The owner changed the direction again, later the same evening — READ THIS

**Verbatim spirit (2026-11-27, evening):** "I got a criticism during production: it must not look like a game
for small children. Both the story and the world are for adults; it will be a deep, meaningful story and game;
the best of everything, AAA."

- The director's answer is **`docs/design/DIRECTION_V2.md`** (binding; it overrides the bible, the character
  sheet, the art direction, the style decision and the chapter documents wherever they disagree, until those
  are rewritten from it). In short: an atmospheric journey for adults about time, loss and letting go; Lale is
  a woman of thirty-one who returns after her grandfather's (the town timekeeper's) death; the mechanic IS the
  story (a kept light brings back the hour, not the person; nothing grows in a kept hour; the last act is to
  put his lantern out); naturalistic proportions, worn real materials, a hushed palette in which only the light
  has colour; skinned characters; high-fidelity PBR assets, mostly from Tripo at its HD setting; no picture
  bubbles; the notebook as the only voice. "AAA" is defined honestly there.
- **What stands:** the mechanic (`MECHANIC.md`), the puzzle logic of `CHAPTERS_V2.md`, the core, the shell,
  the pipeline. **What is retired:** the storybook / toy look (style B), rigid-part puppets for people, the
  frozen-town frame, "cozy" as a goal.
- State of that turn when this was written: `pipeline/cozykit` is being finished by ONE agent as style-agnostic
  infrastructure (contract profiles "storybook" / "cinematic", an ingest path for external GLB files); its
  storybook assets are pipeline proofs only. The first Tripo test set (`pipeline/_explore/tripo_test/`, 14
  models, toy prompts) is done; a second set in the new direction, with rigging and a walk cycle for the
  character, was handed to the PC helper (`pipeline/_explore/tripo_test2/`; **if that folder is missing it did
  not run**). The Blender readability experiment (`pipeline/_explore/hour_light/`) is in the OLD look: it
  answers "do the cues read", not "is this the look".
- **Still to do for the turn:** rewrite `GAME_BIBLE.md`, `CHARACTERS.md`, `ART_DIRECTION.md` and the chapter
  documents from the brief (fiction and staging; puzzle steps stay); update `TECH_SPEC.md` §6.1, §6.2 and §8;
  re-judge the eleven music pieces; produce ONE frame in the new look (Saatli, 05:17, grandfather's lantern) in
  Blender and in the real engine - the owner judges the direction by that frame.

**Never message a workflow's agent by its id.** `SendMessage` to an agent that is running inside a workflow
does not reach that run: it RESUMES A COPY of the agent from its transcript. On 2026-11-27 this produced two
cozykit leads writing the same files with different briefs for ten minutes (one moved six generators out, the
other kept building them). To redirect a workflow, stop it (`TaskStop`) and start the remaining stages again
with new briefs. Agents started with the Agent tool can be messaged safely.

## 2d. The night of 2026-11-27 — the owner's later words, and where everything stands (READ THIS)

**The owner's later instructions, in order (all binding; originals are Turkish):**
1. *"Let me play a demo at the first possible moment."*
2. *"Never, ever a moment without detail and without art; art in front, details for those who look; and a
   story that gives goosebumps — not in the sense of horror."*
3. *"Jumping, bouncing, hitting — these can have combos, rumble; you can research mechanics on the internet;
   focus on it being fun."*
4. *"Hair and such, the tortoise — they should move beautifully."*
5. **The "İki Ruh" premise** (the owner's own idea): morning play and evening play are different games that
   join; in the town everyone's morning soul and evening soul are coming apart and ours tries to save them.
6. *"Have you prepared the visual of our main character? I want you to go to extreme lengths over it."*
7. Standing: *"you have access to everything, run as many Opus agents as you need, do not ask me for
   permission; make a very innovative game."* (So §4's old "one workflow at a time, ask first" no longer
   holds; keep the owner informed, do not ask.)

**The director's documents that answer them (read after `DIRECTION_V2.md`):**
- `docs/design/DIRECTOR_NOTES.md` — signed decisions and the order of work (binding).
- `docs/design/PREMISE_V3.md` — "İki Ruh" developed: morning souls and *karaltılar*, the four faces of the
  day, the reunion at a **seam** where a morning pool and an evening pool touch, nothing is killed, the hour
  on the pole is the tactics. **Director's default, pending the owner's word: all of version 1 happens in
  Saatli (one town, twelve households).** The world-journey story written earlier the same evening
  (`GAME_BIBLE.md`, `CHARACTERS.md`, `docs/chapters/*`) is the same man and the same notebook, but its frame
  is superseded; the re-plot is task "İki Ruh integration" and has NOT been done.
- `docs/design/ACTION.md` (+ `docs/design/action/`: five research digests, six contest entries) — the action
  layer ("the evening's language": platformer movement, the lamplighter's pole, combos, haptics). Written by
  workflow `sunturn-fun-layer` (script in `tools/workflows/`); **check whether its last stages finished**:
  the owner's summary `docs/design/action/OZET_AKSIYON_TR.md` and the brief `docs/handoff/briefs/feel_lab.md`
  are its final outputs. Until the director has read and signed ACTION.md it is a proposal.
- `docs/design/character/` — Lale's design: `LALE.md` (who she is in body, clothes, silhouette, what moves,
  morning and evening, the pole, ten poses), `lale_round1.json` (eight variants as exact generator prompts,
  pole and bag prompts), `ROUND1_PROTOCOL.md` and `LALE_TR.md` once the workflow `sunturn-lale-design-1`
  has finished its critique and revision. Name fix: the grandfather is **Sabri Efendi** (never "Usta").

**What was running when this was written, and where each leaves its work:**
| Work | Where the result lands | Then |
|---|---|---|
| Lale design workflow (designer → 3 critics → revision) | `docs/design/character/` | send the eight prompts to the PC helper (Tripo, HD, + rig `unreal` each); boards with `pipeline/character`; blind-viewer check; two finalists; round 2 |
| Character studio (Agent) — brief `docs/handoff/briefs/character_studio.md` | `pipeline/character/`, `previews/character/<id>/board.jpg` | the instrument for judging every character model |
| KF1 look frame (Agent) — brief `docs/handoff/briefs/kf1_look_frame.md` | `previews/kf1/` (passes, `KF1_A.jpg`, `KF1_B.jpg`), `pipeline/previz/kf1/`, `docs/handoff/briefs/kf1_pc_round.md` | blind "is this a children's game?" check; PC round for the engine frame; show the owner |
| Maquette replay (Agent) — brief `docs/handoff/briefs/demo1_replay.md` | `Shell/Demo/st_demo_replay.*`, `native/demo/`, `Content/Sunturn/Data/probe_demo_replay.txt`, `docs/handoff/briefs/demo1_pc_round8.md` | run the gates yourself; send round 8 to the PC helper |
| Linux gate catch-up after PC round 7 (Agent) | `docs/ue_api_facts.json`, `native/ue_stubs/`, `docs/handoff/reports/gate7__catch-up-round7.md` | `bash native/mock_compile.sh` must print "all passed" |
| Core M4: UI, notebook, localisation, save (Agent) | `Core/st_ui*`, `st_loc*`, `st_save*`, `st_text*`, `native/tests/test_{ui,loc,save,text}.cpp` | verify with `make -C native JOBS=2 test`; save its report under `docs/handoff/reports/` |
| Hour-light readability look-dev, OLD look (Agent) | `pipeline/_explore/hour_light/`, `/tmp/sunturn-hourlight*` | blind picture tests; fold into `MECHANIC.md` §4 |
If a session dies, nothing of these can be resumed by id: read what is on disk, and re-brief from the brief
files (they are complete and tested).

**State of the engineering (verified by the director unless marked):**
- Core: architect delta + `st_hourlight` done; **M1** (catalogue, chapter loader, rules, bindings, puzzles,
  validator V1–V18, `native/build/st_validate_data`, `pipeline/validate_data.py`) verified — report
  `docs/handoff/reports/core2__m1-data-rules.md`; **M2** (sky, mood, rig, anim) done; **M4** running;
  **M3 (world simulation) is blocked on ACTION.md**: its brief `docs/handoff/briefs/core2/core_M3-world-sim.md`
  still assumes rail movement and must be rewritten for platformer physics before use. Then the integrator,
  three reviews and the fix round (briefs in `docs/handoff/briefs/core2/`).
- Real engine (owner's PC, UE 5.8.4, MSVC 14.44, RTX 3090), rounds 1–7 in
  `docs/handoff/pc_runs/2026-11-27/REPORT.md`:
  round 6 — the **light maquette** ("Saat Bahçesi", a chalk-white test rig of the mechanic; never call it a
  demo of the game) builds with 0 errors, 19 captures, started with `Sunturn\Oyna.bat`; **nobody has played
  it yet** (hence the replay work); Esc did not quit;
  round 7 — **characters**: a skinned FBX imports through Interchange (SkeletalMesh + Skeleton +
  PhysicsAsset, 80 bones with mannequin names); a skinned meshopt GLB imports nothing; **bones driven by code
  through `UPoseableMeshComponent` work** (80 joints, 7–8 µs per frame, the skin follows, no editor-made
  asset); engine clips retargeted from Epic's mannequin collapse the body (a rig-scale problem, not fixed).
- **Decision (director): characters are posed by the core.** Lale's motion is authored as key poses and
  timing in our own data and sampled by the core; hair, scarf, coat tails, bag are the core's spring chains on
  extra bones we add in Blender. Epic's mannequin clips are not used: nothing of Epic's, and nothing derived
  from it, enters the repository.
- Tripo: three test sets (`pipeline/_explore/tripo_test{,2,3}/`, evaluation in
  `docs/handoff/reports/tripo__evaluation.md`). Use the HD family; good for adult character bases (rig spec
  `unreal`), doors, fountains, lanterns, pots; not for trees, fur, foliage, or objects whose exact details
  carry gameplay. Credits are spent only by the PC helper and only under the owner's own approval typed in
  that session (given twice: "…up to 4,500 credits…", then "you have credit approval, everything is allowed").
- The PC helper session (`session_01KvFQytNkJcHtABVGxQo5dK`, Auto mode) was idle and connected, with its
  context nearly full; it re-reads briefs from files, so always send it a file path, never a long message.

## 2e. The small hours of 2026-11-28 — two more sentences from the owner, and the state after them (READ THIS FIRST)

**The owner, on seeing the first pictures:** *"Pay attention to the background landscapes — and make them
artistic."* and then the sentence that now governs everything: *"I should not have to say this kind of thing.
Do not wait for me to tell you everything step by step; fill the gaps yourself, for the goal of an AAA game."*
Both are in `DIRECTION_V2.md` (head and §4.6d) and in `CLAUDE.md`. **How the director works since then:** hold
every discipline to `docs/QUALITY_BAR.md`, start what the plan says without asking, show the owner results, and
ask them only about taste and money (at most three questions a week).

**Signed that night (all binding; `docs/design/DIRECTOR_NOTES.md` §9–§13 hold every decision):**
| What | Where | The owner's page |
|---|---|---|
| The town: one street by morning and by evening, a clock of households, forty real days of autumn 2004 | `docs/design/SAATLI.md`, `docs/design/saatli/{HOUSEHOLDS,STORY_V3,SLICE_V3}.md` | `docs/design/saatli/OZET_SAATLI_TR.md` |
| The action layer "Tek Nefes" (revision 2) | `docs/design/ACTION.md`, marks in `MECHANIC.md`, `CORE_DELTA.md` §10 | `docs/design/action/OZET_AKSIYON_TR.md` |
| The heroine's design v2 and her round-1 protocol | `docs/design/character/` | `LALE_TR.md` |
| The quality bar and the one ranked plan (107 rows, in waves) | `docs/QUALITY_BAR.md`, `docs/quality/GAP_PLAN.md`, ten audits in `docs/quality/`, fifteen ready briefs in `docs/handoff/briefs/quality/` | `docs/quality/OZET_KALITE_TR.md` |
| The backdrop rule; the vista round (in progress) | `DIRECTION_V2.md` §4.6d; `docs/design/vistas/`, `pipeline/sky/`, `pipeline/vista/` | `docs/design/vistas/OZET_MANZARA_TR.md` when it lands |

**Verified by the director that night (the gates, run by hand):**
- Core: integrated and reviewed — **293 tests, 0 failed, in each of six compiler configurations**; three sample
  chapters solved by `st_sim`; slice frames byte-identical; `docs/CORE_STATUS.md` tells the shell team how to
  drive `st::Game`. New Makefile targets `snapshot-check` and `committed` test the **committed** tree (the PC
  builds commits, not this working tree — half-committed states broke its build twice that night).
- Light maquette: the real engine **replayed the scripted play-through bit for bit** (PC round 8: RESULT OK in
  both runs, same digests as Linux; Esc quits). Feel lab phases 0 and A built (the body in the core, a rumble
  page, a white strip, `Sunturn\Hisset.bat`); its review close-out was running (`sunturn-feel-lab-0A-closeout`).
- Shell gate: mock compile all passed, self-test 51/51 (27/27 before the catch-up of 2026-11-28), setup tests 70.
- **Render farm on the owner's PC works**: bpy 5.3.0 + Cycles/OptiX on the RTX 3090, about 25× this machine; a
  whole character board in 20 s (`docs/handoff/pc_runs/2026-11-27/render1/REPORT.md`; set-up commands there).
  Pipeline tools must run on Windows from a fresh checkout to use it (absolute output paths, bundled fonts,
  `SUNTURN_RENDER_DEVICE`, denoise on GPU).

**What strangers said (blind viewers = fresh agents of type `Explore`, which get no project context; neutral
folder; never tell them what a thing is):**
- Hour-light stills (old look): day kept in the night reads 5/5; morning kept in midday 0/5 unprompted; nobody
  reads what brought the hour. Lessons bind the design (`pipeline/_explore/hour_light/BLIND_ROUND1.md`).
- The first frame of the new look, KF1: "not for children; a return; the eastern Mediterranean" — and **5 to 6
  out of 10**: backdrop and people weak, both clocks misread, the heroine taken for "a man in a hat"
  (`previews/kf1/BLIND_KF1.md`). Round 2 brief: `docs/handoff/briefs/kf1_round2.md` (waits for the vista study
  and her finalist model).

**Running when this was written — where each leaves its work:**
| Work | Result lands in | Then |
|---|---|---|
| Wave 1 of the quality plan, one `sunturn-package` workflow per package (specialist → adversarial reviewer → close): `judge-kit`, `audio-direction-and-theme`, `story-spine`, `karalti-team` (phase 1), `lokum` (phase 1), `m0-ship-proof` | `docs/handoff/reports/quality__<id>.md` and each brief's own paths | open and run what they made; send their PC briefs; start the next packages as slots free (`GAP_PLAN.md`, wave 1 shifts B and C) |
| Vista round (`sunturn-vistas`) | `docs/design/VISTAS.md`, `previews/vistas/manzaralar.jpg`, two briefs | look; show the owner; KF1 round 2 |
| Character studio (Agent) — all eight candidates through the round-1 protocol | `previews/character/<id>/`, comparison sheets | blind viewers per candidate; two finalists; round 2 |
| Feel lab close-out | `docs/handoff/reports/feel_lab__0A_final.md`, the two PC briefs | PC rounds; the owner's hands |
| PC helper queue | KF1 in the engine → `core_pc_round9.md` → `lale_motion_pc_round.md` → feel lab rounds → final boards on the GPU | read each round in `docs/handoff/pc_runs/2026-11-27/REPORT.md`; catch the Linux gate up |
To start a package of the plan: `Workflow({scriptPath: tools/workflows/sunturn-package-*.js, args: {id, title,
scope, note, lens}})` — the script reads `docs/handoff/briefs/quality/<id>.md`. Ceiling: eight packages, two
renders and one native build at a time on this machine.

**The owner's only open decisions** (everything else is decided in `DIRECTOR_NOTES.md` §13 and stays open to
their veto): version 1 entirely in Saatli (work proceeds on yes); a human voice for the grandfather (money);
later, small budgets for a musician, readers and testers. Two facts they were asked for: which ElevenLabs plan
made the existing sounds (the music licence verdict depends on it), and whether a second, weaker Windows PC
exists.

## 2f. The morning of 2026-11-28 — six packages closed, the heroine's finalists, what is running (READ THIS FIRST)

**Signed this morning: `docs/design/DIRECTOR_NOTES.md` §14** (read it; it holds every decision below and the five
questions for the owner with their defaults).
- **Lale:** round 1 ended with no usable mesh and two finalist FACES, h "Sade" and b "Onun paltosu"
  (`docs/handoff/reports/lale__round1-selection.md`, `docs/design/character/ROUND2.md`, sheet
  `previews/character/lale_finalistler.jpg`). Round 2 = six text prompts (sent to the PC helper with
  `docs/handoff/briefs/lale_round2_pc.md`) + two image routes from our own corrected figure, whose input pictures
  the Linux studio is making (workflow `tools/workflows/sunturn-lale-round2-studio.js`: tool `character.mvinput`, the
  new cover frame, the 1:1 night frame with her braid loop and red band, both hands, a mid-thigh section, then a
  blind input gate that writes `pipeline/_explore/lale_round2/<route>/input/GATE_OK.txt`). **When GATE_OK.txt exists
  and is pushed: message the helper to run the two image routes and to re-render all eight boards with the updated
  tool.** Then: comparison sheets, three strangers per model with `docs/design/character/BLIND_ROUND2.md`, the nine
  gates of ROUND2.md; only passing models go to the owner as one choice sheet.
- **PC round 11** (`docs/handoff/pc_runs/2026-11-27/motion1/`): the core's pose plays unchanged on her skinned mesh in
  the engine; film `lale_motion_engine.mp4`. Four faults logged for the motion package (`lale-body`).
- **The canon** (`docs/design/CANON.md`, `canon.json`, checker `pipeline/story/canon_check.py`): death Tue 5 Oct 2004
  18:47, arrival Thu 7 Oct 05:17 (day 2, counted from the burial), kırkı Sun 14 Nov (day 40, the feast). 64
  contradictions remain in other files, each with an owner in CANON §4; the vista round used another calendar and
  must redo its skies. The story's ration (P-1…P-18), the finale as play (`saatli/FINALE.md`) and the build order
  (core six first; target still eight healed, three dark) are signed.
- **Sound:** direction and theme signed (`docs/AUDIO_DIRECTION.md`, `docs/audio/THEME.md`: the tower's chime as
  notes; the evening's iron plays its halves in the wrong order until the finale). Nobody has heard anything: the
  owner's page is `previews/audio/listen/index.html`; films `previews/kf1/KF1_{A,B}_sound.mp4`. The eleven old music
  pieces do not ship (`docs/legal/MUSIC_VERDICT.md`). Open data job R6: 27 dangling audio ids (`docs/audio/TRIAGE.md`).
- **Production spine:** `docs/PLAN.md` (signed as the working plan), `docs/BUGS.md`, `docs/RISKS.md`,
  `docs/TOOLCHAIN.md`, `docs/LFS_POLICY.md`, `docs/legal/`, `docs/handoff/pc_queue.md`, the gate `tools/ci/gate.sh`
  (`bash tools/ci/gate.sh --head`). **The gate was red at the mock step (B-019)**: a catch-up with a verifier is
  running (`tools/workflows/sunturn-gate-catch-up-rounds-9-11.js`). No PC round that BUILDS is sent until
  `gate.sh --head` is green on the pushed commit; then `feel_lab_pc_round0.md` / `roundA.md` and `m0_pc_round.md`
  (the first packaged zip; needs `m0a` first and a second Windows user).
- **Judge kit:** `pipeline/judge` (`docs/quality/JUDGE_KIT.md`), 74 tests and 30 planted cases, re-run by the director.
- **Karaltı** phase 1 did not pass (proxies read as hooded lumps; `docs/design/character/KARALTI.md`,
  `previews/character/karalti/`); **Lokum** phase 1: design and generation set ready (`LOKUM.md`,
  `docs/handoff/briefs/lokum_pc_round.md`, to send after Lale's round 2); 22 of 24 strangers named *Momo* on seeing
  the tortoise with a light (decision in §14.2: he stays, as a working animal, never a fable's guide).

**Blind rounds are run by the director's session** (package agents have no Agent tool): one workflow with `Explore`
agents and a recorder (`tools/workflows/sunturn-blind-rounds-1.js`); and **the package workflow is now
`tools/workflows/sunturn-package-v2.js`**, which runs the blind rounds a specialist prepares (blocks
`BLIND_ROUND <name> viewers=<n>` in its final answer). Start a package:
`Workflow({scriptPath: 'tools/workflows/sunturn-package-v2.js', args: {id, title, scope?, note?, lens?}})`.

**Running when this was written:** blind rounds 1 (KF1 A, the finale page, the karaltı sheets, the Lokum stand-in);
the gate catch-up; Lale's round-2 studio; `play-content-books` (v2 workflow); `flame-book`; `colour-script`; the vista
round; the feel-lab close-out. **PC helper:** Lale round 2 (text routes), then a LOCAL safety copy of the paid Tripo
files (`D:\Gundondu_Arsiv\`; their links expire 2026-11-28 ~20:30 UTC), then `m0a_archive_pc_round.md`,
`lokum_pc_round.md`.
**Next packages as slots free:** `hour-look-2` (after flame-book), `lale-body` (motion; render slot),
`follow-camera-v2` and `image-stack` (build slot; with the audio data job R6), `show-tomorrow-card`,
`karalti-team` phase 1 remainder after the director rules on its blind answers, KF1 round 2
(`docs/handoff/briefs/kf1_round2.md`) when the vista study and a passing Lale model exist.

## 2g. Later on 2026-11-28 — the owner proposes a surreal heroine; isolated working copies; what is running (READ THIS FIRST)

- **The owner (2026-11-28):** *"Laleyi biraz böyle Journey oyunundaki gibi sürreal yapabiliriz, ne dersin?"* The
  director said yes, in our own way (`DIRECTOR_NOTES.md` §16) and asked him whether the WHOLE look should follow
  (§17; not answered when this was written; default: explore, do not change binding art documents yet). Running:
  `tools/workflows/sunturn-lale-surreal-directions.js` — four directions as real figures in the same frames
  (`previews/character/surreal/<key>/`, kit in `pipeline/_explore/lale_surreal/kit/`), strangers, two critics, then
  the owner's sheet `previews/character/lale_surreal_yonler.jpg` + `docs/design/character/SURREAL_TR.md` and a PC
  brief `docs/handoff/briefs/lale_surreal_pc.md`. **The realistic round 2 is paused** (six text models exist with
  boards: `previews/character/lale_r2_*`, quick sheet `lale_r2_hizli_bakis.jpg`; the two image routes were not run).
  KF1 round 2, the cover, the cast and the karaltı's next look-dev wait for his choice.
- **Blind rounds so far** (§16–§18): KF1 A — adults 5/5, score 6/10, **the heroine "a man in a hat" 5/5**, the
  tortoise "a small lamp"; the finale on paper 5/5 (provisional); the karaltı — a person and "shadow" 5/5, nobody
  would kill it, but "ghost" 5/5 and "robe" 4/5: **the floor-length bell is refused**, body never darker than L 0.14;
  the colour strip — **dawn read as dusk by 5/5: morning and evening are never mirror images** (binding rules in §18:
  the sun has a side, the sea is the evening's, two airs, two towns). The judge kit's blind scorer was fixed
  (B-020 lists its remaining limits); a blind viewer opens at most eight files; the director's task list holds no
  names or results (it leaks into viewers after about ten tool calls).
- **Signed since §2f:** the play books (`docs/design/{EVENINGS,MORNINGS,SEAMS,RULE_LOAD,DEDUCTION}.md`,
  `requests.md`; §19), the colour script phase 1 (§17), the feel lab's close with an amendment in ACTION §2.3 (§15).
- **The Linux gate:** the catch-up for PC rounds 9–11 landed (stubs, facts, self-test 51/51) and a five-line fix was
  applied to `Shell/SunturnSkelTest.cpp`; the mock compile is green; `bash tools/ci/gate.sh --head` was started on
  commit `9ae78f1` (output: scratchpad `gate_head_run1.txt`). **When it is green: send `feel_lab_pc_round0.md` and
  `feel_lab_pc_roundA.md` to the PC helper, naming the commit** (first check `git diff --stat <commit>..HEAD -- Sunturn native`
  is empty or re-run the gate), then `m0_pc_round.md`.
- **Isolated working copies for core and shell work (new rule):** anything that edits `Sunturn/Source/` over hours
  runs in its own git worktree, so that the director's snapshot commits never put half-written code on the branch
  the PC builds. Feel lab **phase B** (strike, plant, hit-stop, rumble mixer; `tools/workflows/sunturn-feel-lab-B.js`)
  runs in `/home/user/wt/feel-b` (branch `wt/feel-b`, local only, never pushed). When its verifier says
  ready: in that worktree `git add -A && git commit`, merge the session branch into it, re-run the gates there, then
  `git merge wt/feel-b` in the main checkout, `gate.sh --head`, push, and send `feel_lab_pc_roundB.md`.
  `image-stack` and then `follow-camera-v2` (both edit the core's camera) are started the same way, one after the other.
- **PC helper:** told to finish the model in hand, then the local safety copy (`D:\Gundondu_Arsiv\`) and M0a, then
  wait. Queued for it: feel lab rounds 0 and A (after the green gate), M0 packaging, the surreal generation brief,
  `lokum_pc_round.md`.

## 2h. 2026-11-28, mid-morning — the owner wants generated backgrounds that answer; two PC sessions; restarts (READ THIS FIRST)

- **The owner (2026-11-28):** *"Bana attığın görsellerdeki arka planlar hiç estetik değil. Tripo kullanmayı dene."*
  and *"Hazır Tripo'dan yaparken arka plan etkileşimli şeyler de olabilir."* Decided in `DIRECTOR_NOTES.md` §21:
  backgrounds are assembled from GENERATED pieces and lit by us; every street holds things that answer (lamps,
  signs, a bell, shutters, awnings, laundry, a cat). The plain graphic look is NOT his taste.
  Kit: `docs/design/env/street_kit_round1.json` (24 pieces). PC brief: `docs/handoff/briefs/street_tripo_pc.md`.
- **Two helper sessions on the owner's PC, both in C:\Sunturn:**
  - the EARLIER one (`session_01KvFQytNkJcHtABVGxQo5dK`, auto mode, holds the owner's typed credit approval, its
    context nearly full): asked to GENERATE the 24 pieces only and push after every three
    (`pipeline/_explore/street_kit/round1/`);
  - the FRESH one (`session_01KvFQyru3eNSCmxyiVXooxR`, default permission mode: **it waits for the owner's click on
    every command until he sets it to Auto**; it refuses to spend credits without his word typed there, correctly):
    asked to assemble and render the street (dusk first, then the arrival's night, then a six-second clip:
    `pipeline/previz/street/`, `previews/street/`), then the feel-lab rounds 0 and A on the gate-checked commit
    (`9ae78f1`; build inputs unchanged since: `git diff --stat 9ae78f1..HEAD -- Sunturn native` prints nothing).
  When the first dusk frame arrives: LOOK at it, send notes, show the owner.
- **The heroine's four surreal directions are delivered** (§21; sheet `previews/character/lale_surreal_yonler.jpg`;
  the owner was asked one question: is the girl with the suitcase on the wall, her shadow by firelight, the heart of
  the game or too much?). Next for her: our silhouette (the bell coat, the braid loop) as the design, the generator
  for the richness (`docs/handoff/briefs/lale_surreal_pc.md`, `docs/design/character/lale_surreal_gen.json`: not sent
  yet; wait for the owner's answer and for the street's first frames).
- **The Linux machine restarted several times this morning** (probably out of memory). Rule: at most two
  render-capable jobs and one build at a time. A workflow cut by a restart is resumed with
  `Workflow({scriptPath, resumeFromRunId, args})` (finished agents come from cache; the arguments of a cut run are
  NOT saved anywhere except this session's transcript: `scratchpad/wf_args_recovered.json` shows how they were dug
  out). Running now: feel lab phase B in `/home/user/wt/feel-b` (`tools/workflows/sunturn-feel-lab-B.js`; its strike
  engineer returned an empty report: the review and close stages must read the code), `flame-book`'s close (resumed),
  the gate catch-up's verifier (resumed). Finished and unread by the director: `quality__lale-body.md` (springs:
  strangers' second round 5/5 for the tuned strips; decisions asked in its last section). Parked: the realistic
  round-2 studio (`pipeline/character/mvinput*.py`, unfinished) and `vistas-canon-round` (to be re-scoped: the
  canon's skies and the land as data for the generated town).

## 2i. 2026-11-28, 10:20 UTC — the street is assembled on Linux, the feel lab's pass B.1, the usage warning (superseded where 2j says otherwise)

- **Usage: the account's seven-day limit is in its WARNING state** (seen in `get_session` of this session and of the
  PC helper; reset 5 December 00:00 UTC). The owner was told and asked how to go on (money is his). Until he answers:
  run lean. Nothing new beyond the three jobs below; no polling; packages that only refine things he has not asked to
  see wait (`DIRECTOR_NOTES.md` §23).
- **The 24 generated street pieces arrived** (`pipeline/_explore/street_kit/round1/<id>/model_2k.glb`, contact sheet
  `previews/street/kit_round1_onizleme.jpg`, shown to the owner). **The street is being assembled on Linux** because
  the fresh PC helper needs a click per command: workflow `tools/workflows/sunturn-street-from-generated-pieces.js`
  (environment artist → art director → second pass → three strangers per frame → recorder). It writes
  `pipeline/previz/street/` (read its `PROGRESS.md`), `previews/street/passes/pass01_gurup.jpg` first, then
  `sokak_gurup.jpg`, `sokak_varis.jpg`, `once_sonra.jpg`, `BLIND_STREET.md`, the report
  `docs/handoff/reports/street__first-frames.md` and the PC brief `docs/handoff/briefs/street_pc_finals.md` (4K
  finals, the six-second clip, `interactive.json`: send to the EARLIER helper, which is idle, in Auto, with a
  compacted context; never while the other one builds). If a restart cut it: resume with its run id from the
  transcript, or relaunch (the artist reads PROGRESS.md and continues).
- **Feel lab.** Phase B and its pass B.1 are built, independently verified and GATE-GREEN, but NOT pushed: they
  live in the working copy `/home/user/wt/feel-b` (local branch `wt/feel-b`, never pushed): `158829a` phase B,
  `f73cc37` pass B.1, `a1f15bb` the merge with the session branch, on which `bash tools/ci/gate.sh --head` was
  GREEN at 11:13 UTC (all twelve steps, 541 s; table in the scratchpad `gate_b1/run.txt`). Rulings:
  `DIRECTOR_NOTES.md` §22 and §24; follow-ups `docs/BUGS.md` B-022. **Do not push it while the PC helper is inside
  rounds 0 and A** (an older binary with a newer `feel.json` on its disk wastes the round). When its report is in:
  in the main checkout `git merge wt/feel-b`, check that `git diff --stat a1f15bb..HEAD -- Sunturn native tools/ci
  pipeline/tests` prints nothing (else run the gate again), push, then send the PC round
  `docs/handoff/briefs/feel_lab_pc_roundB.md` (it arrives with the merge; it tries the row
  `strike.spring_light_fall` at 2.0 and counts strikes that follow a cap by three steps or fewer: §24).
- **PC:** the fresh helper (`session_01KvFQyru3eNSCmxyiVXooxR`) is doing the feel lab's rounds 0 and A on the
  gate-checked sources (11:05 UTC: the module built, run (a) passed, it noted that the keys replay loses a press
  after `sec7_second_pass`) with the owner approving each command (he set "Accept edits"; "Auto" in the same menu stops
  the questions). After it: the owner tries `Sunturn\Hisset.bat` with a gamepad. That is the first thing he PLAYS.
- **Springs ruled** (`DIRECTOR_NOTES.md` §23): clip list signed; braid at 1.0 Hz; the astrolabe rigid on the thigh;
  the old coat's cloth is not tuned further (the figure is being redrawn); open rows copied to `GAP_PLAN.md`.
- **Still waiting for the owner:** the "two shadows" question (§21); six households first (default yes); the
  ElevenLabs plan and person/company (default Pro, person); the second Windows user test; four licence pages as PDF.

## 2j. 2026-11-28, 13:45 UTC — the owner can PLAY; phase B is pushed; the street's round 2 is judged (READ THIS FIRST)

- **Usage is the hard limit.** The seven-day window began 28 November 00:00 UTC and ends 5 December 00:00 UTC
  (03:00 in Turkey); it went into its warning state within half a day. The owner was told three times and asked
  (lean, or extra usage = money, his decision). **Until he answers: no workflow, no new agent; desk work with few
  calls; push at every step** (a container that sleeps through a blocked week is reclaimed with everything
  unpushed). The local working copy `/home/user/wt/feel-b` is now fully merged and pushed: nothing lives only here.
- **The owner asked "when is the first demo?" (13:20 UTC).** Answer given: (1) NOW: `C:\Sunturn\Sunturn\Hisset.bat`
  (phase A: the body on the white strip; keys A/D, Shift, Space, Esc; a pad if he connects one); (2) the version
  with the strike, the spring and rumble (phase B) needs one build round on his PC: he was asked for a "yes";
  (3) the first demo WITH the look (the body walking the generated street in the engine): after 5 December, a few
  days, no firm date because nothing Unreal-side can be tested here.
- **Feel lab, PC.** The second helper (`session_01KvFQyru3eNSCmxyiVXooxR`, now in Auto) finished rounds 0 and A:
  build clean, replay without keys OK, garden regression OK, `Hisset.bat` opens, NO pad connected (nothing felt:
  round 0's gate is open), replay WITH keys failed (the rig lost a press: `docs/BUGS.md` B-023). **The owner
  interrupted it as it began to commit and push its reports (12:05 UTC); it waits for his word "devam".** Do not
  send it anything until the owner answers "yes" here or types there: his stop is his.
- **Feel lab, Linux.** Phase B + pass B.1 + the fix of B-023 are merged and PUSHED (`003939c`; the gate was green
  on `caa3538`, table `docs/handoff/reports/feel_lab__B2_gate_caa3538.txt`, and the merge changed no code path).
  The PC's binary is still phase A: **after any pull there, `Derle.bat` before `Hisset.bat`** (an old binary reads
  the new `feel.json` as faulty and falls back to built-in numbers). On the owner's "yes": message the second
  helper: push its reports, pull, then `docs/handoff/briefs/feel_lab_pc_roundB.md` (its new section 0 is the first
  check: record A with keys must now pass).
- **The street.** Round 2 is in and judged: `docs/handoff/reports/street__first-frames.md`,
  `previews/street/once_sonra.jpg` (shown to the owner), strangers 7/7/7 dusk and 6/6/5 arrival. **The director's
  rulings and round 3's ordered list: `DIRECTOR_NOTES.md` §25** (the arrival is a small-hours frame with no dawn
  glow; moon gives values, flame gives colour; the lane as real stones; the mountain and a three-rank far town;
  lettering by our hand; a far minaret; the stair climbs to the baker's door; his two oil lamps dark beside one cold electric town
  lamp; his house the only dark one). **Kit round 2 is written, not sent:** `docs/design/env/street_kit_round2.json` (15
  pieces, at most 19 calls) with `docs/handoff/briefs/street_kit2_pc.md` (for the EARLIER helper,
  `session_01KvFQytNkJcHtABVGxQo5dK`: idle, Auto, small context; never while the other builds or the game runs).
  `street_pc_finals.md` (4K + the six-second clip) waits for round 3.
- **Asked of the owner, unanswered:** is the look of the street right (chunky, hand-painted, model-like) or should
  it be more realistic; lean or extra usage; "yes" for the phase B build on his PC; and the older ones in 2i.

- **13:55 UTC, after 2j was written: the owner answered "sen devam et oynu ben sonra denicem"** (you carry on; I
  will try the game later). Rulings in `DIRECTOR_NOTES.md` §26. **Two PC rounds were sent at once:** the second
  helper (`session_01KvFQyru3eNSCmxyiVXooxR`): push its reports, pull, `feel_lab_pc_roundB.md` unattended (section
  0 first), leave `Hisset.bat` opening phase B; the first helper (`session_01KvFQytNkJcHtABVGxQo5dK`): kit round 2
  (`street_kit2_pc.md`), generation only. Neither can message this session (they lack a trusted device): **their
  pushes are the signal**. Look for `docs/handoff/pc_runs/2026-11-28/feel_lab_roundB/REPORT.md` and
  `previews/street/kit_round2_onizleme.jpg` on the branch; read both reports, LOOK at the contact sheet, tell the
  owner in Turkish what to double-click. Then: round 3 of the street as ONE environment artist (brief =
  `DIRECTOR_NOTES.md` §25.3 with §25.2 binding), lean.

- **14:15 UTC: PC round B is in and GREEN** (`DIRECTOR_NOTES.md` §27; report
  `docs/handoff/pc_runs/2026-11-28/feel_lab_roundB/REPORT.md`): clean build, B-023 fixed in the engine, phase A and
  B records replay to their digests with and without keys, the garden regression passes, **`Hisset.bat` opens
  phase B** (keys: A/D, Shift, Space, J strike, K cap, S down, E restart, Esc; pad: stick, A, X, LB, B). Open:
  no pad connected (round 0's gate), the owner's own play session and six questions (the second helper asks them
  when he has played), the rolled-chord count and the `spring_light_fall` trial (§24). Kit round 2 was still
  running on the first helper at this time (signal: `previews/street/kit_round2_onizleme.jpg` on the branch).

- **14:35 to 15:00 UTC: the owner wants to send the demo to friends as a downloaded exe** (`DIRECTOR_NOTES.md`
  §28). Done: `Paketle.bat arkadas` + the friends' read-me (commit `d52ac22`). **The gate is RED on one step**
  (`mock-selftest` 48 of 50, `docs/BUGS.md` B-025, table `docs/handoff/reports/m0f_gate_6ca89cc.txt`): the helper's
  facts push broke the stubs; the generator is fixed, two self-test cases still need re-modelling. M0-F was sent
  under a written waiver (`DIRECTOR_NOTES.md` §28: the round changes no C++ and packages exactly what built in the
  engine in round B). **No C++ change may be accepted before B-025 is closed.** Also done: the PC brief
  `docs/handoff/briefs/m0_friends_zip.md` (M0-F: the first packaging ever, feel lab start, music proved absent,
  zip stays on the PC), the page draft `web/arkadas_sayfasi/` (placeholders SITE_URL, DOWNLOAD_URL, ZIP_MB, VERSION).
  **Needs the owner:** a small PUBLIC repository for the page and the zip (this one is private), then Pages
  switched on in its settings and the zip uploaded as a release; his typed consent for the second Windows user
  test; whether he also wants a browser version (one package, after the usage resets). **Running:** the street's
  round 3 (one artist, `docs/handoff/briefs/street_round3.md`, snapshots every ten minutes); kit round 2 waits in
  the first helper's session for his typed credit approval.

- **About 15:35 UTC: the first packaging WORKED** (`DIRECTOR_NOTES.md` §30; `docs/handoff/pc_runs/2026-11-28/m0f/`):
  a 480 MB zip that opens the feel lab; music proved absent; **not to be sent** (Epic's sample mannequin came in
  through `Gen/Exp`: B-027). **Round M0-F2 is running** on the second helper (clean cook: no experiments, no
  meshes, optionally no NNE plugins; first zip renamed `GONDERME_…`); signal:
  `docs/handoff/pc_runs/2026-11-28/m0f2/REPORT.md` on the branch. When it is in: read it, tell the owner the path
  of THE zip, and what still stands between it and his friends: (1) his sentence for the second Windows user,
  typed in that helper's session ("Geçici bir yerel standart hesap açıp oyunu orada denemene, sonra hesabı ve
  klasörünü silmene izin veriyorum."); (2) a public repository for the page and the release (he creates it; then
  `add_repo` with push, push `web/arkadas_sayfasi/` to its main branch with SITE_URL, DOWNLOAD_URL, ZIP_MB and
  VERSION filled in, he switches Pages on and uploads the zip as a release asset). **The street's round 3 is in
  and judged (§29)**; round 4 waits for the kit's second round (his credit approval in the first helper's session).

- **16:05 UTC: THE zip to send exists and the editor path is checked** (`DIRECTOR_NOTES.md` §31):
  `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_498f270.zip` (245 MB; proved clean; opens the feel lab phase B).
  After the helper disabled two unused engine plugins, `Derle.bat` reports up to date and `Hisset.bat` opens phase B
  (report section "Editor path after the plugin change"). **Open, all the owner's:** his sentence for the second
  Windows user (second helper's session); a public repository for `web/arkadas_sayfasi/` and the release; his
  credit approval for the kit's second round (first helper's session: still 0 pieces; the background wait for
  its contact sheet ran out after two hours and was NOT restarted: look at the branch when he has answered);
  whether he wants a browser version. Linux lint: `native/mock_compile.sh` all passed; B-025's two self-test cases
  still open (no C++ change before they are closed).

- **16:30 UTC: the first player's verdict and the jump pass** (`DIRECTOR_NOTES.md` §32). The owner sent the zip
  to a friend untried; verdict: "nothing in the game, the jumps are very bad". **Running:** pass J-1 (B-025's
  repair, then the jump and the run on new numbers) by ONE agent in the working copy `/home/user/wt/feel-j` (local
  branch `wt/feel-j`, base `91cc586`); brief `docs/handoff/briefs/feel_lab_passJ.md` (it is in that working copy
  until the merge); its progress file `docs/handoff/reports/feel_lab__J_PROGRESS.md` (there); a background loop
  saves the work every ten minutes as `docs/handoff/wip/feel_J_wip.patch` on the branch (apply it to `91cc586`
  with `git apply` if this container is lost). **When J-1 reports:** commit in the working copy, `bash
  tools/ci/gate.sh --head` there, merge into the main checkout, push, send
  `docs/handoff/briefs/feel_lab_pc_roundJ.md` to the second helper; then launch J-2 (the body's motion and the
  goal "light them all") in the same working copy. Ask the owner nothing new; he said "sen devam et".

- **17:40 UTC: pass J-1 is merged and pushed (`c537fe7`; gate green on `91a8cb5`; `DIRECTOR_NOTES.md` §33).**
  **Running:** (1) PC round J, first half, on the second helper (signal:
  `docs/handoff/pc_runs/2026-11-28/feel_lab_roundJ/REPORT.md`); (2) pass J-2 by one agent in `/home/user/wt/feel-j`
  (J3b the gaps, J4 the body's motion, J5 "light them all"; report `feel_lab__J2_final.md`, PC brief
  `feel_lab_pc_roundJ2.md`). **When J-2 reports:** one clean commit in the working copy, `gate.sh --head` there,
  merge, push, send round J2 (it ends with the friends' zip as M0-F2 made it), tell the owner to try it HIMSELF
  before any friend does. The patch backup of the working copy is `docs/handoff/wip/feel_J_wip.patch` (against
  `91cc586`).

- **18:20 UTC: the owner: "the background was boxes; there was no Tripo"** (`DIRECTOR_NOTES.md` §34). The street
  goes into the playable build. **Running now, three things:** (1) pass J-2 in `/home/user/wt/feel-j` (one agent);
  (2) the long dusk backdrop for the strip by one artist in the main checkout
  (`docs/handoff/briefs/street_backdrop_for_the_lab.md`; output `previews/street/backdrop/` + `backdrop.json`;
  snapshots every ten minutes); (3) nothing on the PC (round J's first half is in: `Hisset.bat` there opens the
  new jump). **Next, in order:** J-2 reports → clean commit, `gate.sh --head`, merge, push; then ONE engineer in the
  same working copy puts the backdrop cards into the lab (§34 step two; write its brief from the artist's
  `backdrop.json` and the lab's frame: statics by asset id through the existing mesh pipeline, dusk start, dark
  lane); gate; merge; then ONE PC round: pull, the setup's asset import, `Derle.bat`, replays, stills WITH the
  street, and the friends' zip (this time `Gen/Meshes` must keep the backdrop cards and drop the rest; prove the
  listing). The owner tries it himself before any friend does.

- **19:15 UTC: pass J-2 is merged and pushed (`934b045`; gate green on `523e3a1`; `DIRECTOR_NOTES.md` §35).**
  **Running, three things:** (1) PC round J2, first half (signal
  `docs/handoff/pc_runs/2026-11-28/feel_lab_roundJ2/REPORT.md`); (2) the backdrop artist in the main checkout
  (final tiles and `backdrop.json` in `previews/street/backdrop/`; `test_*` files there are its small tests);
  (3) pass K, one engineer in `/home/user/wt/feel-j` on top of `41dad84` (brief
  `docs/handoff/briefs/feel_lab_passK_street_cards.md`; progress `docs/handoff/reports/feel_lab__K_PROGRESS.md`
  there; patch backup `docs/handoff/wip/feel_K_wip.patch` against `41dad84`). **When K reports and the tiles
  exist:** run the engineer's ONE command that builds the cards from the real `backdrop.json` (if it ran on test
  tiles), one clean commit, `gate.sh --head`, merge BY HASH (never the wip commits), push, send
  `docs/handoff/briefs/feel_lab_pc_roundK.md` (stills with the street, then the friends' zip), then tell the owner
  to try it himself first.

- **20:20 UTC: pass K is merged and pushed (`7ac105d`; gate green on `cd6a786`; `DIRECTOR_NOTES.md` §36).** The
  dusk street stands behind the strip on Linux (four card assets `bkd_gurup_*`, `probe_feel.json`'s `backdrop`
  list, dusk dressing); **nothing of it has run in the engine**. **Running: PC round K** on the second helper
  (`docs/handoff/briefs/feel_lab_pc_roundK.md`: import, build, does the street show, the unlit fallback if not,
  nits by F5, four stills against `previews/feel_lab/street_behind_*.jpg`, replays, then the friends' zip only if
  the street shows); signal `docs/handoff/pc_runs/2026-11-28/feel_lab_roundK/REPORT.md`. **When it is in:** LOOK
  at its stills; show the owner a capture of the build (labelled as such); if the helper tuned nits, regenerate
  `probe_feel.json` here with those values (`make -C native/demo probe_feel` reads
  `pipeline/backdrop/gurup/backdrop.json`) and gate; tell the owner the zip's path and to try it himself first.
  Then step three (§34): the generated lamp post, bollard, bell and sign on the strip's own objects. The working
  copy `/home/user/wt/feel-j` is fully merged; nothing lives only there. No agent is running on Linux.

- **19:00 UTC: THE STREET IS IN THE ENGINE** (`DIRECTOR_NOTES.md` §37; PC round K's report and stills in
  `docs/handoff/pc_runs/2026-11-28/feel_lab_roundK/`). `Hisset.bat` on the owner's PC opens the dusk street behind
  the strip with the new jump, the motion layer and the lamp goal; the clean zip
  `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_7ac105d.zip` (251 MB) holds the same at card brightness 0.5.
  **In flight:** the cards' brightness is 0.8 now (commit `96efbb3`: `st_feel_lab.h` + regenerated `probe_feel.json`);
  its gate runs; when green: push, then ask the second helper for pull, `Derle.bat`, one still, and the zip again
  (older zips renamed `GONDERME_…`). **Next:** pass "K2: the dusk reads" (§37: the purple cast, posts dark on
  dark, the title on a dark sky), then step three (§34). **The owner tries the build himself before any friend;
  his sentence for the second Windows user and a public place for the page are still open.**

- **20:45 UTC: the state at the end of the day's push** (`DIRECTOR_NOTES.md` §32 to §38). On the owner's PC:
  `Hisset.bat` and the zip `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_6452296.zip` (251 MB, proved clean)
  open the dusk street behind the strip, the new jump (pass J-1), the motion layer and the goal "light them all"
  (J-2), the cards at 0.8 nits. **Pass K2 (the dusk look as data) is merged and pushed (`1f5e822`, gate green on
  `19d06f6`); PC round K2 is RUNNING** on the second helper (`docs/handoff/briefs/feel_lab_pc_roundK2.md`: F5 tuning
  against four numbers, then the zip); signal `docs/handoff/pc_runs/2026-11-28/feel_lab_roundK2/REPORT.md`.
  **When it is in:** look at its before/after stills; if its `look` values or nits differ from the committed
  ones, put them into the generator (`native/demo/feel_tool.cpp` / `st_feel_lab.h` constants), `make -C native/demo
  probe_feel`, `make -C native/demo test`, gate `--head`, push, one short PC round for the zip; show the owner a
  capture of the build. **Then step three** (§34): the generated lamp post, bollard, bell and sign on the strip's
  own objects (the kit's measured strike points: `pipeline/previz/street/interactive.json`). **Patch backups are
  text only now** (B-028). No agent is running on Linux; `/home/user/wt/feel-j` is fully merged.
  **Open with the owner:** he has not yet tried any build himself; his sentence for the second Windows user; a
  public place for `web/arkadas_sayfasi/` (its picture and texts now promise less than the build shows: update
  the page's "Bu ne?" paragraph when the zip he approves exists); Tripo credit approval for the kit's second
  round (first helper's session); the browser version (asked, unanswered).

- **20:55 UTC: THE OWNER'S NEW BINDING INSTRUCTION: the character first, alive and exciting, and a jury of 8**
  (`DIRECTOR_NOTES.md` §39, his words verbatim). **Running:** workflow `sunturn-living-body` (pass L: animator →
  three blind viewers on motion sheets, old body against new, unlabelled → loop until a mean of 8 or three rounds
  → verifier with gate and PC brief) in `/home/user/wt/feel-j`; a text-only patch backup
  `docs/handoff/wip/feel_L_wip.patch` every ten minutes. Also running: PC round K2 (the dusk look; signal
  `docs/handoff/pc_runs/2026-11-28/feel_lab_roundK2/REPORT.md`). **When the workflow returns:** read its history
  of scores; LOOK at the motion sheets and clips in `previews/feel_lab/motion/`; one clean commit in the working
  copy, `gate.sh --head`, merge by hash, push; send the clips to the owner (he can watch motion); PC round L;
  then pass M ("the breath": the feel lab's phase C: links, vault, ember ribbon) under the same jury gate.

- **21:15 UTC: the owner chose to SEE "Ters Lale"** (`DIRECTOR_NOTES.md` §40). Sent to the FIRST helper
  (`session_01KvFQytNkJcHtABVGxQo5dK`): `docs/handoff/briefs/lale_ters_pc.md` + `lale_ters_gen.json` (three whole
  generated figures, one rig, the sheet `previews/character/ters_lale_tripo.jpg`; at most 12 calls). **It waits for
  his approval typed in that session** (the same session still waits for the street kit's second round; it was
  asked to give him one sentence for both). Signal: `previews/character/ters_lale_tripo.jpg` on the branch. When
  it is there: LOOK at it, show him (labelled: a generated figure, not yet in the build), and plan "Ters Lale wears
  the living body" (skinned import, bone map onto pass L's skeleton, coat and braid on the spring chains).
  **Three things run now:** workflow `sunturn-living-body` (task `woifq8527`, run `wf_ce1cd468-b6c`; resume with its
  script path and run id if a restart cuts it), PC round K2 (second helper), and the first helper waiting for his
  word.

## 3. State of the work

### Finished and verified here
| Area | What exists | Evidence |
|---|---|---|
| Design | bible, tech spec, art direction, characters, 7 chapter designs | `docs/` |
| Audio v1 | 239 files: 11 music pieces, 23 ambience layers, 10 positional loops, ~90 foley, 105 synthesised tuned / UI sounds | `docs/AUDIO.md`; QA 223 pass / 16 accepted warnings / 0 fail. Nobody has *listened* to any of it. |
| Calibration assets | `cal_board`, `cal_axes`, `cal_cube` + generator + expected-scene render | `Sunturn/SourceAssets/meshes/cal/`, `previews/assets/cal/` |
| Unreal API reference | every engine API the shell may use, labelled VERIFIED / KNOWN / UNSURE | `docs/UE_API_FACTS.md`, `docs/ue_api_facts.json` |
| Art style | technique chosen with export proof | `docs/STYLE_DECISION.md`, `previews/_explore/` |
| Core architecture | module map, data formats, all headers, foundations (math, JSON, curves, strings, rng), native Makefile, lint, sample chapters | `docs/CORE_ARCHITECTURE.md`; `make -C native test-all` → 6 configurations, 54 tests |
| **Mock-compile harness** (new) | stub headers generated from the facts JSON, UHT-ish lint, name-collision check, mutation self-test | `bash native/mock_compile.sh` → 15 files × 4 runs PASS; `--selftest` → 17 / 17 caught (re-run after PC round 3) |
| **Unreal shell probe** (step 1 done) | scaffold + ~5,500 lines in `Source/Sunturn/Shell/`, verified by mock compile, three adversarial reviews (compile / runtime / editor-setup), a fix pass and an independent release gate: 21 findings, 0 blockers, all majors fixed, verdict "ship" | `docs/SHELL_PROBE_STATUS.md`, `docs/handoff/reports/verify__*.md` |
| **Editor setup script** (step 1 done) | `Sunturn/Content/Python/` + strict fake `unreal` module; reviewed and fixed (resumable imports, probe sounds first, intermediate manifests, no progress dialog) | `/opt/sunturn/venv/bin/python pipeline/tests/test_setup.py` → 70 tests OK |
| **Owner's guide** | `docs/KURULUM.md` (Turkish first) + `Sunturn/Derle.bat` (build helper with log capture), written and then walked through by a "beginner" reviewer | the guide itself; `Derle.bat` has run on the owner's PC (finds the engine on D: through the launcher's list) |

### Verified on the owner's PC (real engine, real compiler)
- **The shell probe builds and runs** with UE 5.8.4 + MSVC 14.44: first build 0 errors; the automatic
  import brought in 3 meshes and 239 sounds with 0 errors; three unattended capture rounds at five hours of
  the day. Round 3 shows crisp TTF fonts, coloured stand-ins, the RGB axes, the checkered cubes and the mood
  changing with the hour. Evidence: `docs/handoff/pc_runs/2026-11-27/` (REPORT.md §1-16 and "Round 3").
- **Never exercised on the PC:** Play-in-Editor key handling (every capture ran with `-game`), the F-keys
  pressed by a human, a packaged build, anything with sound (nobody has listened).
- **Open after round 3** (details in the report): one start-up GPU hang in 15 runs (cause unknown;
  `-unattended` keeps it from blocking on a dialog); stars are not drawn (nothing reads `StarVisibility`);
  the emissive square barely blooms at night; the z = 40 calibration cube is hidden behind the board in the
  reference layout itself; the dial's phase names are still English in the build the PC has (a Turkish-first
  change was made on the Linux side afterwards and **has not been compiled by the real engine yet**).

### Interrupted in the first session (partial work is on disk, untouched since)
- **Core M1** (data loading, expressions, rules, puzzle evaluators, validator) and **M2** (sky,
  puppet animation): roughly 30 minutes in when stopped. All 28 core `.cpp` files compile
  warning-free in the six configurations and the 54 existing tests pass, but `make -C native test`
  **fails at lint** (`st_anim.cpp:364` file-scope object with dynamic initialisation). Unit-test
  status of the half-done modules is unknown. Treat every M1/M2 file as "started, unfinished".
- **Style A** finished its renders but returned no report; **style C** never started. Neither is needed.

### Not started
Core M3 (world simulation, `st::Game` facade, `st_sim`), core M4 (UI draw list, loc, save),
core integration + reviews; the Blender production toolkit (`pipeline/cozykit`); Lale and
Lokum puppets, rigs, clips; every chapter's assets and scene files; wiring the shell to the
core.

### Small follow-ups
- From the release gate (all minor): write the manifest with `allow_nan=False` and sanitise
  non-finite bounds (`sunturn_setup/fileio.py`, `discover.py`); F2's quality restore is skipped
  when the editor's scalability is "custom" (−1) — store / restore all groups; do not start new
  import jobs while Play-in-Editor is active (needs a verified is-in-PIE query).
- Fold the engine facts the PC helper learned from the real headers into `docs/UE_API_FACTS.md`,
  `docs/ue_api_facts.json` and `native/ue_stubs/gen_stubs.py`, then re-run the mock compile.
- The shell now uses `Core/st_json` + `st_str` (TECH_SPEC §9.6): the core has still never been
  through `cl.exe` except via the PC build; the MSVC command line is in `native/INTEGRATION_NOTES.md`.
- `Sunturn/SourceAssets/audio/tuned/` is 63 MB of stereo WAV: render long bells as OGG or mono.
- Convert `SourceAssets/audio/audio_manifest.json` into the core's `Content/Sunturn/Data/audio.json`.
- Two clock-tick loops exist (one generated, one synthesised): keep one.
- `mus_cmn_menu` is 76 s instead of ~90 s; prologue and finale themes share colour, not melody.

## 4. What to do next, in order
**The list below is the plan of the first two sessions and is partly overtaken: read §2d first (the
order of work is in `docs/design/DIRECTOR_NOTES.md` §2).** The owner has since given full autonomy
("run as many Opus agents as you need, do not ask me"); keep them informed in short Turkish notes.
The workflow scripts are saved in `tools/workflows/` —
they cannot be resumed by run id in a new session, but their prompts are the tested briefs:
reuse them stage by stage. (`sunturn-shell-verify-fix-*.js` is the step-1 script that ran in the
second session: 10 Opus agents, 75 minutes, about 2.5 M sub-agent tokens.)

1. ~~Verify and fix the Unreal shell, write the Turkish setup guide.~~ **Done** (see §3). What
   remains of it is the loop on the owner's PC: finish the real build, get the two screenshots and
   the diagnostics, fix what they show (lighting balance and fonts are the likeliest), and fold
   the learned engine facts back into the facts files and the stubs.
2. **Finish the core** (≈ 8 agents): from `tools/workflows/sunturn-portable-core-*.js` skip the
   architect; re-run M1 and M2 with one extra line in their prompts — "your module was started
   by a previous engineer and left unfinished; read what exists, make `make -C native test`
   green first, then complete it" — then M3 ∥ M4, the integrator, the three reviews, the fix.
   New since step 1: the Unreal build compiles every core `.cpp` with MSVC, so the core team must
   keep to TECH_SPEC §4.1 strictly and read the SHELL-VERIFY entry in `native/INTEGRATION_NOTES.md`;
   after a core milestone, have the PC helper rebuild.
3. **Production toolkit and characters**: build `pipeline/cozykit` per `docs/STYLE_DECISION.md`
   (seed from `pipeline/_explore/style_b_fluffy/`, rock / terrain from `style_a_clay/`), then
   Lale and Lokum as rigid-part puppets with rigs and clips in the core's formats, with
   rendered frame strips for every clip.
4. **Vertical slice**: prologue (`docs/chapters/P_saatli.md`) and Kapadokya
   (`docs/chapters/I_kapadokya.md`): asset sets, scene files, rules, previz renders through the
   game camera at several hours, and a headless playthrough in `st_sim`.
5. **Wire the shell to the core** (replace the probe driver with `st::Game`'s FrameView), mock
   compile, review, push, build on the owner's PC.
6. Then chapters IV, IX, X, XII and the finale.

Cheaper ways to work if quota is tight: fewer reviewers per stage; a lighter model for
mechanical stages (lint fixes, format conversion, manifest work); never run two workflows at once.

## 5. Environment needed in a new session
- Network: unrestricted in the second session's environment ("gfbgame"). If a new environment
  is limited, it needs package registries (PyPI, npm, apt) plus `raw.githubusercontent.com`
  (fonts), `dev.epicgames.com` (Unreal Python API reference used for verification) and, only if
  more audio is generated, `api.elevenlabs.io`.
- ElevenLabs: the key is stored as a **network secret** on the environment, but it was saved
  under the header `Authorization` and every call returns 401. ElevenLabs wants the header
  **`xi-api-key`** with no prefix: the owner must change the header name in the environment's
  settings (Network secrets). Test without spending credits:
  `curl -s https://api.elevenlabs.io/v1/user/subscription` (send no key header yourself).
  Only needed to generate more audio; about 30,200 credits were used for the v1 set.
- Tools: `bash pipeline/setup_env.sh` recreates the Python environment with Blender
  (`/opt/sunturn/venv`, about three minutes; it is gone in every fresh container). For the full
  compiler matrix: `apt-get update && apt-get install -y libc++-18-dev libc++abi-18-dev libclang-rt-18-dev`
  (without them `make -C native configs` silently drops the libc++ configuration).
- Checks to run before trusting the tree: `make -C native -j4 test-all` (skips the lint that is
  known to fail), `bash native/mock_compile.sh`, `bash native/mock_compile.sh --selftest`,
  `/opt/sunturn/venv/bin/python pipeline/tests/test_setup.py`.
- Branch: the second session works on `claude/quirky-pascal-11u958` (the first session's
  `claude/brave-shannon-hfl19u` is its ancestor). The owner's clone and `docs/KURULUM.md` name
  the branch: if a new session gets a new branch, tell the owner to switch in GitHub Desktop and
  update the guide.
- A stop hook in the cloud environment asks for untracked files to be committed and pushed.
  Agents therefore must not rely on `git diff HEAD` to see their own work: give them a fixed
  baseline commit to diff against.

## 6. Decisions already made — do not reopen without the owner
- Engine: Unreal Engine 5 (owner's explicit choice, for visuals); version 5.8.x, Visual Studio 2022.
- Title, story, characters, the astrolabe mechanic, the twelve-hour dial, v1 = prologue +
  chapters I, IV, IX, X, XII + finale.
- Architecture of TECH_SPEC §0–§9 (portable core, thin shell, glTF content, Blender previz),
  including the §9.6 decisions.
- Art technique: `docs/STYLE_DECISION.md`.
- Sub-agents doing the coding run on Opus (owner's request); the main session directs.
- Sunturn is original: never copy characters, names, levels or UI from an existing game.
- **21:45 UTC: A HELPER TYPED INTO THE OWNER'S CHAT (B-029); THE SILENT PATH IS NOW THE RULE**
  (`DIRECTOR_NOTES.md` §41). Round K2 on the PC stopped half-way at 19:34 UTC (build clean, nothing committed):
  its synthetic keys went into the owner's message box. New binding rule for every PC brief: no keys unless the
  game's window is verified in front before each key, nothing visible while he is at the PC, and rounds written
  for the silent path (`-SunturnDemoReplay`, `-SunturnShot`, `-SunturnShotQuit`, `-windowed -RenderOffScreen
  -nosound`, restart instead of F5). The second helper was told at 21:40 UTC to finish K2 that way; signal:
  `docs/handoff/pc_runs/2026-11-28/feel_lab_roundK2/REPORT.md` on the branch. The first helper still waits for
  the owner's typed approval (figure round, street kit round 2). Pass L (living body) is still in round 1 of its
  workflow (run `wf_ce1cd468-b6c`, working copy `/home/user/wt/feel-j`).
- **22:00 UTC: round K2 goes on by the silent path, shortened.** The helper's paused report is on the branch with
  one true off-screen capture (purple gone; strip now warm, not neutral). `-RenderOffScreen` works; the `-log`
  console was what stole the focus. Told the helper: third try without `-log` under a watchdog, then the tuning
  table and stills only, **no cook, no zip** (round L's build carries the values), and the strip's `statics`
  tints as an extra knob. Signal: a newer commit on that `REPORT.md` (waiter in the background). When it comes:
  put the tuned `look` values, nits and the two tints into the generator (`native/demo/feel_tool.cpp`,
  `st_feel_lab.h`), `make -C native/demo probe_feel`, test, gate, and let them ride in pass L's merge.
  The director's notes on pass L's first sheets are in the working copy:
  `/home/user/wt/feel-j/docs/handoff/reports/feel_lab__L_DIRECTOR.md` (stance, walk, head flicker, landing).
- **About 22:30 UTC: ROUND K2 IS DONE, SILENTLY** (`DIRECTOR_NOTES.md` §42; the report and eight stills in
  `docs/handoff/pc_runs/2026-11-28/feel_lab_roundK2/`). The silent path is proved and written down once:
  **`docs/handoff/briefs/pc_silent_path.md` (every PC brief cites it; never `-log`; never keys while he is at the
  PC).** Tuned values NOT YET in the generator: `key_color` [0.6, 0.75, 1.0], `sky_light_tint` [0.75, 0.85, 1.0],
  lane top `#3A3B3E` -> `#313D44` (17 uses), card nits 0.8 -> 1.1 (`lab_card_nits_front/far`). Apply them in the
  working copy `/home/user/wt/feel-j` when pass L's workflow returns (same files), regenerate
  (`make -C native/demo probe_feel`), test, and merge with pass L. Also owed there: a dark plate behind the top-left
  HUD words (the end line is unreadable over the bakery window), and round L's PC brief rewritten for the silent
  path. Owed on the PC when he is away: one on-screen / off-screen pair, the frame rate. No zip was made.
- **Late on 28 Nov: PASS M IS WRITTEN, NOT STARTED** (`docs/handoff/briefs/feel_lab_passM_breath.md`,
  `DIRECTOR_NOTES.md` §43): the breath, the vault, the ember ribbon, in three stages (rules, spectacle with the
  blind jury of 8, verifier with a silent-path PC brief). It starts only after pass L is merged, in the same
  working copy. Pass L's workflow (`sunturn-living-body`) was in its second round at this point; the backup
  loop was restarted (snapshots 23 to 34).
- **29 Nov, early: PASS L IS MERGED AND NOT SIGNED** (`a90c3a8`; `DIRECTOR_NOTES.md` §44; report
  `docs/handoff/reports/feel_lab__L_final.md`). The jury gave the living body 7.0, 6.7, 7.0 (gate 8). Merged with
  it: round K2's dusk values in the generator, the dark plate behind the top-left words. **PC round L is sent to
  the second helper** (`docs/handoff/briefs/feel_lab_pc_roundL.md`, silent path; its zip is for the owner's eyes
  only); its push of `docs/handoff/pc_runs/<date>/feel_lab_roundL/REPORT.md` is the signal. **Pass L2** (the idle
  as acts, arms and pole at a run, the turn, the stop; `docs/handoff/briefs/feel_lab_passL2.md`, workflow
  `tools/workflows/sunturn-living-body-2.js`, two rounds at most, the director closes it) runs in the working
  copy `/home/user/wt/feel-j` on base `/home/user/wt/.feel_l2_base`. Pass M's workflow
  (`tools/workflows/sunturn-breath.js`) starts after L2 is merged. The container restarted once in this stretch:
  files survived, background waiters did not (re-create them).
- **29 Nov: PC ROUND L IS DONE, SILENTLY** (`DIRECTOR_NOTES.md` §45; report and stills in
  `docs/handoff/pc_runs/2026-11-29/feel_lab_roundL/`): MSVC clean, three replays OK, the engine draws the whole
  body, K2 values hold, the plate works, 129 fps off-screen. **The owner's zip:**
  `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_3fa6143.zip` (251 MB; its first start NOT tried; pale coat).
  **The coat is now `#7F8791`** in the generator and `probe_feel.json` (main checkout, after the zip; not built
  here: when pass L2 closes, merge the main head INTO the working copy first, then run tests and the gate
  there). Owed on the PC when he is away: the on-screen / off-screen pair, F1, the zip's first start, hand
  stills, a recording.
- **29 Nov, later: THE FABLE MODEL'S WEEKLY LIMIT IS SPENT** (the session's `rate_limit_info.status` reads
  `rejected`; it resets 5 Dec 00:00 UTC). Pass L2's second animator failed on it ("You've hit your Fable limit ...
  Switch to another model to continue"). **From here every sub-agent is started with `model: 'opus'`** (the owner's
  first word was "Opus agents"; the workflow scripts inherited the session's model until now). If this session
  itself stops answering, the owner switches its model to Opus in the model picker. The owner wrote "devam"
  after being asked whether to go on when the allowance ends: read as "go on".
  **Pass L2 round 1: the jury gave 7.0 / 7.0 again** (moves mean 6.8; lowest: about-face 5.3, idle 6.3, walk,
  both jumps and the strike 6.7; all three viewers: "specific moments that look wrong", none "the drawing is too
  simple"). Four animator rounds in all have stood at 7: the method (agents hand-building procedural motion
  from strips) has reached its ceiling. Not signed. Its work is in `/home/user/wt/feel-j` (text patch
  `docs/handoff/wip/feel_L2_wip.patch` on the branch) and is being merged; **merge the main head into the working
  copy first (the coat), then tests, mock compile, gate.** Next, in this order, one Opus agent at a time: pass S
  stage 1 (`docs/handoff/briefs/feel_lab_passS_strip_stone.md`), pass M (`tools/workflows/sunturn-breath.js`, add
  `model: 'opus'` to every `agent()`), and for the body a new base: captured human motion under the procedural
  layer (to be written up in `DIRECTOR_NOTES.md`).
- **29 Nov: PASS L2 ROUND 1 AND PASS S STAGE 1 ARE MERGED** (`48c9159`, `d7dda8a`; gate green on each commit;
  `DIRECTOR_NOTES.md` §47). **PC round S is sent** to the second helper (`docs/handoff/briefs/feel_lab_pc_roundS.md`:
  import of 18 stone cards, build, replays, five stills against `previews/feel_lab/strip_dressed_<x>_full.jpg`,
  two idle stills, the owner's zip; then an idle waiter for the screen items). Signal: its push of
  `docs/handoff/pc_runs/<date>/feel_lab_roundS/REPORT.md`. **Running in the cloud (Opus):** workflow
  `tools/workflows/sunturn-captured-motion-step0.js` (captured human clips drawn through our strip renderer,
  three blind viewers; decides whether the body's new base is built) in `/home/user/wt/feel-j` on base
  `/home/user/wt/.feel_c_base`. Then pass M (`tools/workflows/sunturn-breath.js`: add `model: 'opus'` first).
  The street's local cache is linked into the working copy (`pipeline/previz/street/_cache`, excluded from git).
- **29 Nov: STEP 0 MEASURED AND WITHDRAWN; PC ROUND S DONE** (`DIRECTOR_NOTES.md` §48, §49). Captured human
  clips drawn our way scored 4.3 against the lab body's 7.0: no captured-motion base. PC round S: import, build,
  replays clean; the stone cards need **1.8 nits** (in the pipeline and the data now), the lane top is
  `#57554E` (unverified); the round's zip `Gundondu_0.1.0_3969c95.zip` has the dark wall, **round S2 is sent**
  for a corrected zip (signal: `docs/handoff/pc_runs/<date>/feel_lab_roundS/S2.md`). **Pass M's workflow is
  running** (Opus; `tools/workflows/sunturn-breath.js`, run `wf_637ee81b-59b`, working copy base
  `/home/user/wt/.feel_m_base`; a backup loop writes `docs/handoff/wip/feel_M_wip.patch`). When it returns:
  merge the main head into the working copy first (nits, tint), regenerate, tests, mock compile, gate, then the
  PC brief for round M (the director writes it; no verifier agent in this run). After M: pass S stage 2 (the
  iron posts), then one polish pass on the body's named moments.

- **29 Nov, late: PASS M IS MERGED AND NOT SIGNED** (`c41819d`, gate green on that commit; `DIRECTOR_NOTES.md` §50; engineer's report
  `docs/handoff/reports/feel_lab__M1_rules.md`, progress `feel_lab__M_PROGRESS.md`, the jury's strips
  `previews/feel_lab/breath/`). The breath (`Core/st_breath`) and the vault (`Core/st_strike`) are rules with
  820 lines of tests; the ember ribbon, sparks, the exhale and the place's answers are presentation
  (`Shell/Demo/st_breath_show`). Three blind viewers, two rounds: exciting 7.0 then 6.7, go-on-watching 6.7 (the
  same play without the layer: 4.0). **The gate is 8: not reached.** Records A, B, goal keep their end digests;
  the new showpiece record ends `8425b391d40eb753`. **Nothing of it has run in the engine: PC round M is sent**
  to the second helper (`docs/handoff/briefs/feel_lab_pc_roundM.md`; signal:
  `docs/handoff/pc_runs/<date>/feel_lab_roundM/REPORT.md`). Round S's screen items: the zip's first start from
  a fresh folder works (2 s; `feel_lab_roundS/SCREEN.md`); F1 and the hand stills still wait.
  **Known raw place:** the strip grew 10 m at its east end (the vault gap, x 93 to 103): its blocks are bare,
  the street's picture ends at x 92, the far card's pink band shows (`previews/feel_lab/strip_dressed_96.jpg`);
  the east end wall's stone card was moved by hand in `pipeline/backdrop/serit/lab_cards.json` (x 103.3).
  **Next in the cloud, one agent at a time, every agent on Opus:** pass N (the hit and the flow:
  `docs/handoff/briefs/feel_lab_passN_hit_and_flow.md`), then pass S stage 2 (the east end, then the iron).
- **29 Nov, night: PASS N IS MERGED AND NOT SIGNED** (the commit "Feel lab pass N"; gate green on it;
  `DIRECTOR_NOTES.md` §52; `docs/handoff/reports/feel_lab__N_PROGRESS.md`; drafts in `previews/feel_lab/hit/`).
  Honest jury (drafts drawn as the engine draws): exciting 6.0, watch 6.0 (pass M beside it about 5: the earlier
  7 was the drafts' flattery). All six viewers: "her body doesn't feel the hit". At the merge the director put
  the deep landing back inside a breath and removed zone 3's "not built" caption.
  **Running since 29 Nov about 10:35 UTC, both on Opus, both from the head `d7dc3c5`:** pass O is workflow run
  `wf_79aba909-9fc` (working copy `/home/user/wt/feel-j`, base in `/home/user/wt/.feel_o_base`); stage 2a is run
  `wf_e318fb59-690` (working copy `/home/user/wt/east`, base in `/home/user/wt/.east_base`, the street's cache
  linked in). One bounded backup loop (`backup2.sh 1 10` in the session's scratchpad; its text is the loop of
  this file's earlier passes for two working copies) writes `docs/handoff/wip/pass_O_wip.patch` and
  `pass_S2a_wip.patch` every ten minutes and ends by itself after ten: start it again with `11 20` while a pass
  is open. PC round N was sent to the second helper at the same time; a waiter watches the branch for
  `feel_lab_roundN/REPORT.md`. When a pass returns: read the scores, LOOK at its pictures, merge the main head
  into its working copy first, tests, mock compile, one clean commit, `gate.sh --head`, fast-forward, remove its
  wip patch, push, write its PC brief. **The two passes:** **pass O**, the strike authored as a move (`docs/handoff/briefs/feel_lab_passO_strike_as_a_move.md`,
  workflow `tools/workflows/sunturn-strike-as-a-move.js`, one animator on Opus, working copy
  `/home/user/wt/feel-j`), and **pass S stage 2a**, the east end (`docs/handoff/briefs/feel_lab_passS2_east_end.md`,
  one technical artist on Opus, its own working copy). **PC round N** goes to the second helper with
  `docs/handoff/briefs/feel_lab_pc_roundN.md` (the engine's first look at the hits, a gain trial, the owner's
  zip); its report feeds pass O's second round. After 2a: stage 2b, the iron (`docs/handoff/briefs/feel_lab_passS2b_iron.md`: meshes through cozykit, the
  lab's statics and moving parts by asset id, struck iron as moving parts, a glow quad with its own width and
  height, the pack step must keep those meshes in the zip; its workflow script is not written). After O: pass P,
  small (`docs/handoff/briefs/feel_lab_passP_hang_or_bounce.md`): hang or bounce after a hit in the air as a
  blind choice on keys 6 and 7 for the owner's hand (§52 ruling 4). The machine has 4 cores: two passes at once
  at most, each told to use 2 jobs.
- **1 Dec 2026, about 20:00 UTC: THE OWNER RENEWED THE QUOTA ("kotayı yeniledim devam", about 16:00 UTC); THE
  REWORK RUNS AGAIN, WITH THE AGENT TOOL, AT MOST TWO HEAVY AGENTS AT ONCE** (workflows need the owner's opt-in again;
  `DIRECTOR_NOTES.md` §68, §69). The entry below (15:10 UTC) is overtaken where this one differs.
  - **On the branch, green** (core suite, lab suite in five configurations, mock compile and its self-test 105/105,
    lint, the gate): **phase 1** (`docs/handoff/reports/phase1__final.md`): one wide camera at 19 m (arenas 21 m),
    the dead zone +2.3 / −0.4 m, her 0.78 picture (about 15 % of the screen), the grip from the fist, W = up, Left
    Shift = the dash (a body phase), coyote 13, buffer 14, the cancels, the four lab records re-pinned. The PC's
    record of the old combat prototype came in as `1b1e1a3` (`docs/handoff/wip/combat_prototype_pc.patch`,
    `docs/legal/GENERATIONS.md` §9): it is NOT built anywhere and its "Hollow Knight" comments must not carry over.
  - **The gameplay core is whole** (`docs/handoff/reports/gameplay__architecture.md`, `gameplay__PROGRESS.md`):
    `Core/st_combat*`, `st_foes`, `st_boss`, `st_gear`, `st_lokum`, `Data/combat.json`, `Data/gear.json`, the combat
    sandbox (`native/sandbox`), 148 tests; balance: keeper I about 71 s for a good player, the final keeper about
    120 s, a button-masher loses 478 of 480 fights. It lives in the integration copy, not yet on the branch.
  - **Update 2 Dec, 06:30 UTC:** the balance pass is merged (`DIRECTOR_NOTES.md` §74; every keeper and guardian measured
    in its own arena; all chapter records re-pinned). The PC's round 1 (on `a2e4a8a`) has packaged and smoke-tested the
    combat build and is verifying its report; it pushes on the owner's word. Next: read its report and stills, then the
    screen review with real stills, round 2's brief (chapter I's stills found again on its re-pinned record), and
    generation round A when the owner types its sentence.
  - **Update 2 Dec, 04:30 UTC:** generation round A's Linux side is merged (`a2e4a8a`, gate and lab green): cooked sets
    `env` and `mem`, the `gen` profile and `pipeline/cozykit/cut.py`, chapter I placing the pieces only once their
    sidecars exist, `tools/gen_round_check.py`, the PC brief `docs/handoff/briefs/rework_gen_roundA_pc.md`
    (`docs/handoff/reports/genprep__final.md`). The PC was told; round A waits for the owner's sentence, after round 1.
  - **Update 2 Dec, 03:45 UTC: THE WHOLE REWORK IS ON THE BRANCH (`815317f`, gate green, lab green; `DIRECTOR_NOTES.md`
    §73).** The PC helper has the round 1 work order (`docs/handoff/briefs/rework_pc_round1.md`; it starts only on the
    owner's word in its window; its phase 1 report `053cc38` is still unpushed there). **Running:** the preparation of
    generation round A (`/home/user/wt/genprep`: cooked sets for the new pieces, their placement in chapter I, the PC
    brief `rework_gen_roundA_pc.md`). **Waiting for the owner's money:** the plan `docs/design/env/rework_generation_plan.md`
    (round A: "Rework A turu için en fazla 25 Tripo çağrısına onay veriyorum."; the keepers: "Savaş modelleri 1. tur için
    en fazla 6 Tripo çağrısına onay veriyorum.").
  - **Update 2 Dec, 01:45 UTC:** the cloud machine restarted twice (00:15 and 01:40 UTC); each time the files survived,
    the director committed every working copy and resumed the stopped agents with SendMessage (they keep their
    context). Integration C is done and was reviewed (Unreal side: no compile blocker found; two round blockers, three
    majors; `integration__final.md`). **Running:** the repair (`/home/user/wt/repair`, from `d4c278f` = C merged with
    chapters II-III; it also fixes the gate, which skips the audio manifest the new retired-sound check needs) and
    content stage 2b (`/home/user/wt/content`). Neither C's merge nor the repair is on the branch yet: they go in
    together when the repair's gate is green. Snapshots every 20 minutes (`pass_Repair_wip.patch`,
    `pass_Content_wip.patch`). **If the machine restarts:** commit each `/home/user/wt/*` copy, snapshot, then resume
    the agents; never push a local merge before its gate (the snapshot script refuses to).
  - **Update 2 Dec, 00:15 UTC:** content stage 2a (chapters II and III with their dungeons) is MERGED (`e51fe23`, gate
    green). The PC's phase 1 round is done (installed `0.1.0+27e869c`; her ~140 px of 900; its report waits on the PC for
    the owner's "Evet, push et"; `DIRECTOR_NOTES.md` §72: the setup breaks the manifest and the 2K cards, C fixes it).
    **Running:** integration C in `/home/user/wt/shell` (base `b9d5611`) and content stage 2b (IV Prag and V Kuzey on
    plans of their own, then distinct dungeons for I-III; §72) in `/home/user/wt/content` (base `ed83443`).
  - **Update 23:30 UTC:** integration A + B and content stage 1 are MERGED (`1516cbd`; gate green on `b9d5611`, the
    lab suite green; `DIRECTOR_NOTES.md` §71). **Running:** integration C (the Unreal shell: `SunturnProbeCombat.cpp`,
    the HUD, the forge panel, keys and pad, saving, the setup's `_raw` skip, `use_enemies.py --check`, the PC brief
    `rework_pc_round1.md` with the owner's seven stills) in `/home/user/wt/shell` (branch `wt/shell`), and content stage
    2a (chapters II and III with their dungeons) in `/home/user/wt/content`; both from `b9d5611`; text patches
    `docs/handoff/wip/pass_Shell_wip.patch` and `pass_Content_wip.patch` against `b9d5611`. Next: four reviews (rules,
    play, unreal, screen; prompts in the session's `scratchpad/intReview_fn.txt`), the repair, the merge, then the PC
    round 1 and content stage 2b (IV and V). The PC's phase 1 round runs on `27e869c` (the owner approved it).
  - **Update 21:00 UTC:** the effects and props pass is merged (gate green, `DIRECTOR_NOTES.md` §70); integration A
    is done (`integration__PROGRESS.md`, commit `5597601` in `wt/integrate`). **Running now:** integration B (the
    world view, the Memory Bell's reward, a turning platform, `probe_combat_lab.json` and its records, the play check
    re-run) in `/home/user/wt/integrate`, and content stage 1 (the level builder `tools/levels/`, the reachability
    check, chapter I at 150–180 m with its memory dungeon, a bot record) in `/home/user/wt/content` (branch
    `wt/content`); both from `bde3390`. Their text patches: `docs/handoff/wip/pass_Integration_wip.patch` and
    `pass_Content_wip.patch`, both against `ccc8586` (a branch commit). The PC's phase 1 round is pinned to
    `27e869c`. Prompts: the session's `scratchpad/intB_final.txt`, `content1_final.md`; C, reviews and repair in
    `intC_prompt.txt`, `intReview_fn.txt`, `intRepair_prompt.txt`.
  - **Earlier (20:00):** integration A (the loop `Shell/Demo/st_play.{h,cpp}`, the chapters' `"combat"` data, seams and
    the townsperson as data, checkpoints and death, inputs F R Q U, record format 5) in `/home/user/wt/integrate`
    (branch `wt/integrate`, base `15c4cba`, the core merged in); the fx finisher (the `combatfx` and `props` meshes,
    the setup's routing, the parts splitter) in `/home/user/wt/fx` (base `be5b99d`). **If this machine is
    replaced:** `docs/handoff/wip/pass_Integration_wip.patch` (base `15c4cba`) and `pass_Fx_wip.patch` (base
    `be5b99d`) hold their work: a worktree at the base, `git apply -3`, then resume from the agents' PROGRESS files
    (`integration__PROGRESS.md`, `fx__PROGRESS.md`). Snapshots: the session's `scratchpad/snap.sh integrate
    Integration .integrate_base fx Fx .fx_base`.
  - **Next:** integration B (the world view, `probe_combat_lab.json` and its records), C (the shell:
    `SunturnProbeCombat.cpp`, the HUD, the forge panel, saving, the PC brief `rework_pc_round1.md`), four reviews
    (rules, play, unreal, screen), the repair, the merge; then the content pass (`docs/handoff/briefs/rework_content.md`).
    The B and C prompts are in the session's `scratchpad/integration.js` (usable as Agent prompts).
  - **On the owner's PC (helper "Tripo Studio diorama hero binaları"), waiting for HIS click or sentence there:** the
    phase 1 round (`docs/handoff/briefs/rework_pc_round_phase1.md`; the helper backs up today's installed game under
    `Sunturn/Saved/Builds/` first, because `Paketle.bat oyna` replaces it and phase 1 has no fights); the Tripo round
    for the four new keepers (at most 6 calls; his sentence: "Savaş modelleri 1. tur için en fazla 6 Tripo
    çağrısına onay veriyorum."). The PC's two local commits are pushed (merged as `1b1e1a3`).
- **1 Dec 2026, 15:10 UTC: THE REWORK STOPPED HALF-WAY ON THE ACCOUNT'S WEEKLY USAGE LIMIT ("You've hit your weekly
  limit · resets Dec 5, 12am (UTC)").** Every agent of four workflows failed with that message; nothing can be
  delegated until **2026-12-05 00:00 UTC**. The owner then wrote "devam et"; the director took it as the go-ahead to
  push this session's work to the session branch (asked twice, never answered otherwise), so that nothing is lost
  when this cloud machine is reclaimed. State, and how to resume:
  - **Merged and green-checked:** the design (`docs/design/REWORK_2026_12.md` with rulings §15–§17, the asset ids
    §16; `docs/design/SAVAS_TR.md`; the order verbatim `docs/handoff/briefs/rework_2026_12_order.md`; the code map
    `docs/handoff/reports/rework__code_map.md`; the briefs `rework_integration.md`, `rework_content.md`,
    `rework_foes_round1_pc.md`) and **the safety-net repair** (`docs/handoff/reports/safety_net__repair.md`: the mock
    compile passes every shell file again, its self-test 70/70, uht lint clean, the lab compiles; the lab records and
    many lab tests stay red until phase 1's records stage).
  - **Kept as text patches (NOT built into the branch; apply into a fresh worktree to resume):**
    `docs/handoff/wip/rework_phase1_wip.patch` (base `824a49b` = the safety net's first commit merged with the design):
    the movement (every §4 target measured and met, the dash as a body phase, coyote 13, buffer 14, W as up, the
    combat switch, the frozen digest list; core suite 410/410 in six configurations) and the body and grip (0.78
    picture, the grip from the fist in both body paths, the staff through the pipeline as `pk_staff_r3` with a sidecar,
    MacroHand facing-aware). **The camera, done by the director by hand after the limit** (in the same patch): one
    wide camera at 19 m in all five chapters (her 0.78 figure ≈ 15 % of the screen), no key changes it (the nav-up
    toggle is gone), the dead zone +2.3 / −0.4 m, her feet a quarter from the bottom; Left Shift sends the dash, the
    trigger walks; the lab's camera test rewritten (passes); the mock compile passes. **Not done:** the backdrop
    cards' scale for the wider camera (chapter I's middle row may show its bottom edge at 19 m: the PC must look), the
    W-as-up mapping (W still jumps, as the owner is used to), the records stage (the four lab records re-authored and
    re-pinned), the lab figure for the crisper movement, the reviews, the repair.
    `docs/handoff/wip/rework_gameplay_core_wip.patch` (base `6085ee7`): the architecture of combat, foes, keepers, the
    forge and Lokum (headers, `combat.json`, `gear.json`, the sandbox, 36 tests green) and whatever the four builders
    wrote before the limit (unreviewed, possibly half-written). `docs/handoff/wip/rework_fx_props_wip.patch` (base
    `2618594`): part of the effect meshes, props, the parts splitter and the setup's new sets (unreviewed; the GLBs and
    previews were left out: they are rebuilt by code).
  - **Resume (after 2026-12-05 00:00 UTC):** if `/home/user/wt/feel1`, `/home/user/wt/combat`, `/home/user/wt/fx`
    still exist (branches `wt/feel1`, `wt/combat`, `wt/fx`, last commits "wip: … stopped by the weekly usage limit"),
    re-run their workflows with `resumeFromRunId` (`wf_d9813b76-2d0` phase 1, `wf_3a61d074-4ad` gameplay core,
    `wf_609b5296-489` fx; scripts under the session's workflows folder and `/tmp/claude-0/…/scratchpad/phase1_feel_camera.js`);
    the finished agents come back from cache. If the machine was replaced: make worktrees at each base, `git apply -3`
    the patch, and run the workflows anew from their stage. Then the integration (script drafted:
    `scratchpad/integration.js`, brief `rework_integration.md`), the content, the PC round.
  - **On the owner's PC, waiting for HIS word in that window (session "Tripo Studio diorama hero binaları"):** pushing
    its two local commits (the prototype kept as `docs/handoff/wip/combat_prototype_pc.patch`, the `.gitignore` line
    for the 180 MB raw folder, `GENERATIONS.md` §9 for the 4 models made today), and the Tripo round reduced to the four
    new keepers (at most 6 calls; the sentence: "Savaş modelleri 1. tur için en fazla 6 Tripo çağrısına onay
    veriyorum."). The four creatures made today on the PC (moth, crab, crow, warden) are kept as the art for the moth,
    the beetle, the crow and keeper I.
- **1 Dec 2026, afternoon: THE OWNER'S REWORK ORDER (camera, scale, feel, combat, forge, Lokum, memory dungeons,
  long chapters) IS IN THE DIRECTOR'S SESSION.** The order verbatim: `docs/handoff/briefs/rework_2026_12_order.md`;
  the binding design: `docs/design/REWORK_2026_12.md`; his summary: `docs/design/SAVAS_TR.md`; the director's
  reasons: `DIRECTOR_NOTES.md` §67. Found first: the v1.0 sprint left the Linux safety net red (39 core tests, the
  lab compile, 44 mock-compile runs) — being repaired in `/home/user/wt/stubs`; **no combat code exists on the
  branch** (the order names `SunturnProbeCombat.cpp` and `use_enemies.py`; only on his PC, if anywhere) — he was asked
  to have it pushed. **He was asked whether his "no git push without his word" binds this session; until he
  answers, the work lives in `/home/user/wt/rework` (branch `wt/rework`) and the other `/home/user/wt/*` copies.**
- **1 Dec 2026: THE OWNER ENDED THE BREAK WITH ONE ORDER, THE v1.0 SPRINT ("GÜNDÖNDÜ · SUNTURN — TAM SÜRÜM (v1.0)
  TAMAMLAMA SPRINTİ"). IT WAS DONE IN ONE SESSION ON HIS PC (Opus 5.5, branch `claude/quirky-pascal-11u958`).** The order was the
  whole scope. After it, a new session again asks him before starting anything new (the break's rule, below,
  stands for anything outside that order). His rules for it, still binding:
  - Tripo only for the five townspeople: at most 10 calls, one at a time.
  - `r3_e` and the TripoDiorama slots are never remade.
  - `SUNTURN_SETUP_DISABLE=1` before every Unreal command.
  - `use_hero_buildings.py --check` before packaging.
  - Every `-game` check runs hidden and off-screen, never with `-unattended` or a map path.
  - Test switches go inside `#if !UE_BUILD_SHIPPING`.
  - No glyph outside TR/EN Latin plus `·` `—` `…` `“` `”`.
  - **No `git push` without his word.**

  What landed:
  - **Phase 1:**
    - The AYARLAR screen (title and pause; `Saved/SunturnSettings.json`): three volumes, window mode, quality, TR/EN, and a progress reset that asks twice.
    - Music for the title, each country and the finale, crossfaded (`USunturnAudio::SetMusic`).
    - Every player-facing string in both languages, switched live (`SunturnLoc`).
    - The cook's root cause: `/Game/Sunturn/Gen/Meshes` is now never cooked. `tools/version.py cook-check` now reads the shipped `.utoc`, so its old false alarm is gone (0 missing out of 501).
  - **Phase 2:** five townspeople from Tripo (5 calls), described in `SourceAssets/meshes/tripo_npcs/REPORT.md` and placed by `SunturnProbeNpcs.cpp`.
  - **Phase 3**, in `SunturnProbeSeams.cpp`:
    - In every country the Time Bridge wakes with the Memory Bell (no longer with the parting alone).
    - II: a warm updraft column. `FeelLab::set_updraft` acts in live play only, never in a replay.
    - III: a struck bell shows each unlit lamp's hour colour, and blossom falls.
    - IV: with both seams rung, the gears turn in step and a golden bell strikes.
    - V: Signe's lamp (the last one) raises an aurora that bends west.
  - **Phase 4**, in `SunturnProbeFinale.cpp`:
    - When chapter V is done and the completed mask is `0x1F`, its gate (or N) leads to the Saatli morning.
    - Five lights meet on grandfather's clock, a card shows "n / 10" and her line, then the credits roll.
    - The title comes back, and `finale_seen` is written to the progress file.
  - **Phase 5:**
    - `Paketle.bat` now stops before the cook when a hero building or a townsperson is missing from `gen_manifest.json` (both `--check` tools).
    - `Paketle.bat oyna` installed `0.1.0+2a77abe.dirty` in `C:\Sunturn\Oyun`.
    - The Shipping exe ran the five countries plus an English settings file: hidden, exit 0, no errors.

  Non-shipping still switches:
  - `-SunturnNpcTalk`
  - `-SunturnSeamFx`
  - `-SunturnFinale=<s>`
  - `-SunturnStartX=<m>`
  - `-SunturnShowSettings`
  - `-SunturnLang=en|tr`

  Not verified:
  - The townspeople of II, IV and V on screen.
  - The thank-you lines.
  - A full play through to the finale by hand.
  - The title and settings screens in Shipping (the switches that open them are, by his rule, not in Shipping; they were checked on the editor build).

  Where his order and the older binding documents disagree (dialogue boxes, a memory counter, finale music, the
  painterly wording), his newest order was followed. The generator prompts carry no names.
- **29 Nov, 19:15 UTC: THE OWNER CALLED A BREAK. CODE AND UNREAL WORK ARE STOPPED UNTIL HE SAYS OTHERWISE.** His
  words: *"Temizlik ve WASD tuş işi bitince tamamen DUR. Yeni hiçbir kod, eşya sistemi, Lale jüri turu, ışık
  yaması veya workflow başlatma; bundan sonra kod ve Unreal tarafını durduruyoruz. Mola vereceğiz."* **A new
  session starts NOTHING on its own: no agent, no workflow, no PC round, no generation. It reads this entry and
  asks the owner what he wants.** The standing autonomy of 27 Nov ("do not ask me for permission") is suspended by
  this order until he lifts it. Where everything stands:
  - **Done before the stop, at his request:** (a) *the cleanup* on the PC
    (`docs/handoff/pc_runs/2026-11-29/disk_cleanup/REPORT.md`): 13 old zips, their stage folders, old symbols,
    screenshots and closed rounds' scratch deleted on his own word in the helper's window; C: went from 25.1 to
    45.3 GB free. (b) *No more zips* ("beni bu ziplerden kurtar"): the game stands unpacked in **`C:\Sunturn\Oyun`**
    (build `0.1.0+ad245f0`), started by the Desktop shortcut **Gündöndü** (made on his "Evet") or
    `C:\Sunturn\GUNDONDU.bat`; `Sunturn\Paketle.bat oyna` (new mode, written on Linux, NEVER RUN) replaces that
    folder at each build for him; `Paketle.bat arkadas` (a zip) only for a friends' copy
    (`docs/handoff/briefs/pc_play_without_zip.md`, `docs/KURULUM.md` §14). (c) *The keys* (one hand on W A S D, the
    other on the mouse): **merged at `796197e`** (the lab's suite, the mock compile and the gate all ended with
    zero on `7ba0b83`; report `docs/handoff/reports/keys__defaults.md`); **PC round Keys was sent to the second
    helper as the last job** (`docs/handoff/briefs/feel_lab_pc_roundKeys.md`, sections 2, 3, 4 and 6: build, the
    replays, one still, `Paketle.bat oyna` into `C:\Sunturn\Oyun`; the keys by hand are left to the owner). **PC ROUND KEYS
    CLOSED** (`docs/handoff/pc_runs/2026-11-29/feel_lab_roundKeys/REPORT.md`; I looked at `Keys_panel.jpg`): the
    build is clean (the three new key names compile), the four replays and B through the controller's keys end at
    their digests with no warning, the help lines are whole, and **`Paketle.bat oyna` worked on its first run**
    (173 s, exit 0, no zip): **`C:\Sunturn\Oyun` is build `0.1.0+796197e`, the game the owner's Desktop shortcut
    starts, with the new keys.** Not done: the keys by hand (the owner tries them) and the packaged exe's first
    start (the screen was his). The cook check's warning is the known false alarm (`DIRECTOR_NOTES.md` §64.5).
    **Both helpers are idle and start nothing. Everything the owner asked to be finished before the break is
    finished.**
  - **Stopped in flight, work kept:** the heroine's third motion round (workflow run `wf_3a03541d-603`, stopped by
    me at his order, before its jury): the animator's files are in `/home/user/wt/feel-j` (last commit "wip: pass
    Body round 3", base `ef48f73`) and as text in `docs/handoff/wip/pass_Body_wip.patch` (st_lab_figure, st_lab_body,
    draw scripts, `pipeline/body/wear.py`, the progress report `docs/handoff/reports/body__stage1_PROGRESS.md`
    inside the patch). Not built, not tested, not juried. To resume: the workflow script
    `tools/workflows/sunturn-body-motion.js` with the same args, the animator told to read the progress report first.
  - **Designed, not started (no code exists):** the item system, phase I1 (`docs/design/ITEMS.md`,
    `docs/design/ESYALAR_TR.md`, brief `docs/handoff/briefs/items_I1_lab.md`, script
    `tools/workflows/sunturn-items-I1.js`; the refusal that teaches at once is its item A0); her own light and
    her brass (`DIRECTOR_NOTES.md` §64 rulings 1 and 2); the staff with a clock as a mesh; pass P.
  - **Waiting on the owner as before:** street kit round 2, play line kit round 3 (credits), the names and the
    outfits of the item design.
- **29 Nov, 18:55 UTC BY THE MACHINE'S CLOCK (the hours written in the entries below ran about four and a half
  hours fast): ROUND BODY IS CLOSED, THE OWNER HAS THE ZIP WITH HER INSIDE; THE ITEM SYSTEM IS DESIGNED**
  (`DIRECTOR_NOTES.md` §64, §65). (1) **`C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_ad245f0.zip`** (365 MB;
  the heroine `r3_e` inside, old keys, plain pole; the packaged exe's first start untested); the owner was told
  and sent two engine frames. Rulings from the round: she gets her own light (coat 21.7 beside a lane at 69.6; a
  cool rim, a warm fill, her flame, on her lighting channel only); her material is to be built from our lit parent
  with a roughness/metal picture; the coat's slit is in the weights (`pipeline/body/rig_extras.py`); the landing is
  to be captured as a burst of five steps; `SunturnCookCheck.txt` reports every path missing in this kind of build
  and must read the container listing instead; `*.fbm/` is ignored. (2) **The owner asked for an item system**
  ("asa gelişsin, kıyafet değişsin, geçerken yakma, saat fark etmeksizin yakma; bağımlı edecek kadar ilerlemeli,
  eşya dizmesi karışık olmasın"): the design is `docs/design/ITEMS.md` (binding) and `docs/design/ESYALAR_TR.md`
  (his summary): three slots (the staff grows in nine steps, one outfit, one charm), two currencies (köz, çark),
  the book as the only screen, guards on the two powers he named. **Next: phase I1 in the feel lab** (brief
  `docs/handoff/briefs/items_I1_lab.md`), started when a working copy is free (after the keys pass and the
  refusal-hint pass in `/home/user/wt/east`). Still running: the keys pass (`/home/user/wt/east`), the third
  motion round (`/home/user/wt/feel-j`, run `wf_3a03541d-603`).
- **29 Nov, about 23:20 UTC: THE OWNER PLAYS; THREE THINGS FROM HIM** (1) "The default keys are not clever", then
  corrected: **one layout, one hand on W A S D and round it, the other on the mouse**: brief
  `docs/handoff/briefs/keys_defaults.md` (rewritten for that), one engineer running in `/home/user/wt/east`
  (base `/home/user/wt/.keys_base`, backup `backup3.sh 1 8 east Keys .keys_base`); when it returns: merge on three
  zero exit codes, then a PC round with a new zip. (2) He asked for the exe: he has
  `Gundondu_0.1.0_38dff7e.zip` (unzip, `Sunturn.exe`); the second helper was told to make round Body's zip (the
  new heroine inside) before its remaining measurements; **tell him the moment that zip's path is in round Body's
  REPORT.md** (a waiter watches). (3) "Whatever I did, one lamp did not light": post 5 takes only a morning flame
  and he had overwritten post 4's; explained to him; **the refusal must teach at once** (`docs/quality/GAP_PLAN.md`,
  newest section): a small pass after the keys pass, in the same working copy (the 60 s of `lab_goal_hint_steps` is
  pinned by a test and the goal record has a digest: the hint is presentation, the record must not move).
- **29 Nov, about 22:40 UTC: PC ROUND BODY'S FIRST PUSH: SHE STANDS IN THE GAME** (`DIRECTOR_NOTES.md` §63; the
  stills `body_128.jpg` and `body_rest.jpg` of that round were shown to the owner). FBX road, 104 bones, axes right
  with no yaw, the showpiece replays to its digest. The helper repaired one build error by a rename in
  `Shell/SunturnBody.cpp` (`cb89631`, on the branch): **to do here: a lint rule (and a selftest mutation) against
  engine-common names such as `Map` at file scope in the shell's .cpp files; the mock compile cannot see a unity
  build's collisions.** A waiter watches that report for its zip section; when it comes: the owner gets the path,
  a task entry, and what is still a stand-in in it (the plain pole, the round-2 strike).
- **29 Nov, about 22:00 UTC: THE BODY'S STAGE 2 IS MERGED (`51fd4cd`, gate green on `6104cff`) AND PC ROUND BODY
  IS WITH THE SECOND HELPER** (brief `docs/handoff/briefs/feel_lab_pc_roundBody.md`; a waiter watches for
  `docs/handoff/pc_runs/<date>/feel_lab_roundBody/REPORT.md`). Workflow `wf_4b371a8f-6eb`: nine review findings,
  five repaired, the conflict over the animator's body files resolved at the merge (the animator's rest file and
  manifest kept; her body re-exported in `BODY_WORK=/tmp/sunturn_body_work_merge` and shipped again: 103 bones;
  reference stills re-rendered). What it gives: `pipeline/cozykit/body.py` (ship, check),
  `Sunturn/SourceAssets/bodies/body_r3_e.{fbx,glb,asset.json}`, the setup's skeletal import into
  `/Game/Sunturn/Gen/Body/`, `Data/body.json`, `FeelLab::set_body`, `Shell/SunturnBody.{h,cpp}`, `wear_tests`.
  **Every time the animator's pass changes her bones (the third round runs now): keep the animator's
  `pipeline/body/rest_r3_e.json` and `out/r3_e/`, then in a work folder of its own run `wear.py rest`,
  `rig_extras.py`, `python -m cozykit.body ship --tag r3_e` and `check` (from `pipeline/`), `feel_tool dump-bones
  <showpiece> --from 1 --to 128 --body Data/body/rest_r3_e.json` and `body_pcref.py --steps 126,128`, then the
  suite; restore the two animator's files if only their absolute "source" path changed.** Known wart: that
  "source" field holds an absolute path of whichever working copy ran the recipe; it should be repository-relative.
  In the PC round the motion is round 2's (the leaning strike); her pole is still the lab's plain pole: the staff
  with a clock enters the game in the next stage (the final report of stage 2 says where a staff's mesh hooks in).
- **29 Nov, about 21:00 UTC: THE MOTION PASS ON `r3_e` IS MERGED (`ef48f73`, gate green; jury 6.0 / 6.0 twice,
  not signed; `DIRECTOR_NOTES.md` §62) AND A THIRD AUTHORING ROUND RUNS** (workflow `wf_3a03541d-603`,
  `tools/workflows/sunturn-body-motion.js`, in `/home/user/wt/feel-j` reset to `ef48f73`; base file
  `/home/user/wt/.body1_base`; backup `backup3.sh 1 11 feel-j Body .body1_base`): the strike as a two-handed swing
  with the body turning, no halo, a coat that lags, the vault readable, the landing as an impact; jury of three,
  gate 8, two rounds at most. Drafts of round 2 shown to the owner: `previews/character/body/r3_e_tur2_P5_taslak.jpg`
  and `_P1_`. **Still running:** the body's stage 2 (`wf_4b371a8f-6eb` in `/home/user/wt/east`). When stage 2
  returns it must take main in first (the motion pass changed `st_lab_figure`, `st_lab_body`, `pipeline/body`,
  the draft scripts), then re-export `r3_e` (her manifest now has 7 coat chains and a ponytail chain) before its
  PC round.
- **29 Nov, about 20:10 UTC: THE OWNER'S ZIP WITH THE KIT INSIDE IS
  `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_38dff7e.zip`** (360 MB; build `38dff7e`, code and data equal
  to `3eaaf72`; proof table clean, `Gen/Kit/pk_` 536 entries; his eyes only; every older zip carries `GONDERME_`).
  Not done: the packaged exe's first start and the screen items (they need the screen; the helper waits for ten
  idle minutes). Her figure in it is still the capsule doll.
- **29 Nov, about 19:50 UTC: ROUND KIT2'S FIRST PUSH IS IN: THE WALL IS STONE IN THE ENGINE; THE ZIP IS BEING
  MADE** (`DIRECTOR_NOTES.md` §61; `docs/handoff/pc_runs/2026-11-29/feel_lab_roundKit2/REPORT.md`; the still
  `kit2_engine_g4_post6.jpg` was shown to the owner). A waiter watches that report for the zip's name
  (`Gundondu_0.1.0_<hash>.zip`); when it comes: tell the owner the path, make a task entry, note that her figure
  in it is still the capsule doll.
- **29 Nov, about 19:20 UTC: THE GROUND FIX IS MERGED (`3eaaf72`, gate green) AND ROUND KIT2 IS WITH THE SECOND
  HELPER; THE BODY'S STAGE 2 (SHE STANDS IN THE GAME) RUNS** The ground: the lab drew the lane's block and 82 % of
  the wall's seen surface lay behind its face; now a bed behind the complete ground, tiles on the rule's surface,
  a depth buffer in the drafts and the test `kit_ground_seen`, 33 worn-brass strike marks; no Unreal-side line
  changed. A waiter watches for `docs/handoff/pc_runs/<date>/feel_lab_roundKit2/REPORT.md`; the owner's zip with
  the kit inside is made in that round only if nothing looks worse than `978e0bf`. **Three things run now:**
  (1) the motion pass, workflow `wf_e419c67e-41a`, in `/home/user/wt/feel-j` (tag `r3_e`, `BODY_WORK` default);
  (2) the body's stage 2, workflow `wf_4b371a8f-6eb` (`tools/workflows/sunturn-body-in-engine.js`, brief
  `docs/handoff/briefs/body_stage2_in_engine.md`, args base `5a66de5` and four extra points) in
  `/home/user/wt/east` with `BODY_WORK=/tmp/sunturn_body_work_stage2` (base file `/home/user/wt/.body2_base`,
  backup `backup3.sh 1 11 east Body2 .body2_base`): engineer, two reviewers, repair; then gate, merge on three
  zero exit codes, PC round Body (`feel_lab_pc_roundBody.md`); (3) round Kit2 on the PC. Whichever of (1) and (2)
  returns second is merged over the first (merge main into its working copy first); after both: re-export `r3_e`
  with the animator's coat and hair bones, the staff with a clock as a mesh on the pole, pass P.
- **29 Nov, about 18:40 UTC: `r3_e` IS RIGGED AND ON THE MOTION; THE MOTION PASS RUNS** The helper pushed
  `pipeline/_explore/lale_round3/r3_e/rigged_2k.glb` and the staff `r3_staff/model_2k.glb` (both shown to the
  owner as previews). The recipe ran in `/home/user/wt/feel-j` with tag `r3_e` (rest, rig extras, reach: lowering
  0, legs 0, arms short up to 5.5 cm in the strips); her first-strike strip in the game's frame was shown to him
  as a draft (`previews/character/body/r3_e_ilk_vurus_taslak.jpg`). **The skirt rule found no skirt on her** (a
  long coat with an open front and a vent behind: two tails) and no free hair: both are the motion pass's first
  jobs. **Running: workflow `wf_e419c67e-41a` (`tools/workflows/sunturn-body-motion.js`, args tag `r3_e`, the
  director's six extra points incl. the staff with a clock in place of the pole) in `/home/user/wt/feel-j`**
  (base in `/home/user/wt/.body1_base`; backup `backup3.sh 1 11 feel-j Body .body1_base`): animator rounds and a
  jury of three, gate 8, two rounds at most. When it returns: scores, LOOK at `/tmp/body_m<round>/` and
  `previews/character/body/r3_e/`, the merge recipe (strips over 8 MB become JPG first), then the body's stage 2
  (the shell reads the rest file and poses one skeletal mesh; the import of `pipeline/body/out/r3_e/`; a PC round
  that proves the axes with two stills). **Not yet known here:** whether the helper made `r3_e` from the text
  prompt alone or with the owner's reference page, and what that page's licence line says: read the helper's
  manifest or report before `r3_e` goes into any build.
- **29 Nov, about 18:05 UTC: THE OWNER APPROVED ROUND 3b; `r3_e` CAME BACK AND WAS SHOWN TO HIM** (our own
  figure in the spirit of his found model: a laced corset over an open-collar blouse, a long teal coat that hangs
  free, brass shoulder and knee guards, boots, hair tied back, an A-pose with empty hands; preview
  `pipeline/_explore/lale_round3/r3_e/model_preview.webp`). He had sent the page of his found model
  (`docs/design/character/lale_r3b_gen.json`, `owner_reference`: a public page of the generator's studio; not
  readable from here; the helper reads its licence line on the PC; **which way the helper took, text only or the
  page as reference, is not known here until its report or manifest arrives: read it before anything of `r3_e`
  goes into a build**). Still to come from the helper: `r3_staff`, the rig of `r3_e` (a waiter watches for
  `pipeline/_explore/lale_round3/r3_e/rigged*`), the sheet `previews/character/lale_r3e.jpg`. **When the rig is on
  the branch:** in `/home/user/wt/feel-j` (reset to the main head) the recipe at the end of
  `docs/handoff/reports/body__stage1_PROGRESS.md` with tag `r3_e`, LOOK at the weights picture and one strip, show
  the owner her on the motion, then `tools/workflows/sunturn-body-motion.js` with
  `{wt, tag: 'r3_e', rest: 'pipeline/body/rest_r3_e.json', who}`. Also on the branch, from the helper at the
  owner's own request in its window: `pipeline/_explore/lale_round3/owner_upload_dressed/` (his FIRST upload,
  which he then told me was the wrong file, dressed in Blender): a derivative of a public model of unknown
  licence; it is in `_explore` only, goes into no build, and should leave the tree before any public release.
- **29 Nov, about 17:30 UTC: PC ROUND KIT IS IN (iron good, the wall hidden by the lab's blocks, NO zip); THE
  OWNER SENT A FOUND MODEL AND ASKED FOR A STAFF WITH A CLOCK** (`DIRECTOR_NOTES.md` §60). The owner's zip stays
  `Gundondu_0.1.0_978e0bf.zip`. **Running in `/home/user/wt/east` (reset to `2bd5a01`; base in
  `/home/user/wt/.kit3_base`; backup `backup3.sh 1 11 east KitFix .kit3_base`): one engineer on the ground's
  repair** (covered blocks not drawn, tiles on the rule's surface, a depth order in the drafts and a test, brass
  glints for the strike marks, the join at x 52.4, PC brief `feel_lab_pc_roundKit2.md`, progress
  `docs/handoff/reports/playkit__ground_fix_PROGRESS.md`). When it returns: look at its frames
  (`previews/feel_lab/kit_engine/`), one clean commit, lab tests + mock + `gate.sh --head`, **merge only on three
  zero exit codes**, push, send round Kit2 to the second helper with a waiter. **The heroine:** the owner did not
  pick among round 3's four; he sent `steampunk_woman_3d_model.glb` (a statue, unriggable, licence unknown; copies
  only in the session's scratchpad, never in git) and wants that look and a staff with a clock. Prepared and
  pushed: round 3b (`docs/design/character/lale_r3b_gen.json`: `r3_e` our own figure in that spirit, `r3_staff`;
  brief `docs/handoff/briefs/lale_round3b_pc.md`; 10 calls at most). The first helper was told and asks him for:
  "Lale 3b turu (pirinç ve deri figür ile saatli asa) için en fazla 10 Tripo çağrısına onay veriyorum." He was
  also asked for the page he downloaded the model from. Signals: `pipeline/_explore/lale_round3/r3_e/`,
  `previews/character/lale_r3e.jpg`; round 3's rigs and sheet may still arrive (a waiter watches).
- **29 Nov, about 16:50 UTC: THE KIT IS MERGED (`e8d7997`, gate green) AND PC ROUND KIT IS WITH THE SECOND
  HELPER; THE OWNER APPROVED ROUND 3 AND FOUR FIGURES CAME BACK** (`DIRECTOR_NOTES.md` §59). Waiters here: round
  Kit's `docs/handoff/pc_runs/<date>/feel_lab_roundKit/REPORT.md`; the first rigged figure or the helper's sheet
  under `pipeline/_explore/lale_round3/` / `previews/character/lale_r3_adaylar.jpg`. **The owner was shown the four
  previews numbered 1 to 4 (`previews/character/lale_r3_onizleme_dort.jpg`; 1 = `r3_a` coat with flared skirt,
  2 = `r3_b` leather jacket, 3 = `r3_c` sash coat, 4 = `r3_d` waistcoat) and asked which; his answer is awaited.**
  When he answers and that figure's `rigged.glb` is on the branch (if the helper rigged two others, send it one
  message naming his choice: it is within the approved 16 calls): in `/home/user/wt/feel-j` (reset it to the main
  head first) run the recipe at the end of `docs/handoff/reports/body__stage1_PROGRESS.md` (rest file, skirt
  bones, reach table, one strip), LOOK, show him strips of her on the motion, then start
  `tools/workflows/sunturn-body-motion.js` with args `{wt, tag, rest, who}` (animator rounds and a jury of three;
  gate 8) and a backup loop (`backup3.sh 1 11 feel-j Body .body1_base`, base file = the head it was reset to).
  Both working copies under `/home/user/wt/` are free now.
- **29 Nov, about 16:20 UTC: THE BODY'S FOUNDATIONS ARE MERGED (`86fdda9`); THE KIT PASS RETURNED AND IS ONE
  CLEAN COMMIT `2e79d93`** on the local branch `wt/east` (parent: main at `86fdda9`), its lab tests, mock compile
  and `gate.sh --head` running in the background. **Merge it only if the output says `GATE_EXIT 0`.** A lesson of
  this hour: the body foundations' gate came back RED in one step (mock-selftest, 35 of 51) and my merge command
  did not look before it merged and pushed. The red was false (two gates at once shared
  `/tmp/sunturn-stubs/selftest`; alone, in a folder of its own, 52 of 52 on `348c760`), and the kit commit gives
  the selftest a folder per run; but a merge command must test the gate's exit code itself. The kit pass
  (workflow `wf_67cb1825-08a`): all eight items built, eleven review findings, all repaired, none declined (the
  result is in the session's task output; reports `docs/handoff/reports/playkit__engine_final.md` and
  `_PROGRESS.md` in the commit); 50 lit meshes under `Sunturn/SourceAssets/meshes/kit/` (83 MB), 134 pieces in
  the lab's data, `sunturn_setup.run_blocking()` for a headless import, a glow with an angle. Merging it with
  the body foundations took two small conflicts (`native/demo/Makefile`, `draw_breath.py`: both sides kept).
  **After the merge: send `docs/handoff/briefs/feel_lab_pc_roundKit.md` to the SECOND helper with a waiter**
  (its report: `docs/handoff/pc_runs/<date>/feel_lab_roundKit/REPORT.md`); the first thing it proves is the
  headless import and the axes of one lamp post.
- **29 Nov, about 15:50 UTC: THE BODY'S FOUNDATIONS ARE BUILT** (the engineer's report is in the session; log and
  the new-figure recipe: `docs/handoff/reports/body__stage1_PROGRESS.md` in the commit). One clean commit `348c760`
  on the local branch `wt/feel-j` (parent: main at `0edf394`); lab tests, mock compile and `gate.sh --head` run in
  the background. If green: `git merge 348c760` in main, push. What it gives: `LabFigure::frames()`, measures at
  run time (defaults = pass O's figure, so the game is unchanged), `Shell/Demo/st_lab_body.{h,cpp}` (the solve's
  twin, skirt springs, a braid chain), `feel_tool dump-bones` and `--body <rest.json>`,
  `pipeline/body/rig_extras.py`, `native/demo/draw_body.py` (a rendered body in the game's frame: all eight strips
  in 17 minutes). **A new rigged figure: `wear.py rest`, `rig_extras.py`, `reach.py`, one strip, eight strips; no
  C++.** Raw strips of the rejected test body: `previews/character/body/stage1_raw/S1..S8.jpg` (she is too dark on
  the dusk at game size: the body's light needs a cool rim; the free hand and the catch are for the animator).
  With a generated figure's measures the pops ceilings are exceeded: the motion pass must bring them down before
  the shell switches. Next for the body, when round 3's rigged figures land (the owner's word is still awaited):
  both on the motion, strips to the owner, his choice, then the motion pass and the jury.
- **29 Nov, about 15:25 UTC: PC ROUND O IS CLOSED WITH STAGE 2a INSIDE; THE OWNER'S ZIP IS
  `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_978e0bf.zip`** (254 MB; pass O + the east end; his eyes only;
  every older zip carries `GONDERME_`). `docs/handoff/pc_runs/2026-11-29/feel_lab_roundO/REPORT.md` section 7:
  the editor was opened for the import after ten idle minutes (25 cards, 0 errors); the cards that lie flat and
  stand side-on came in as built; 44 cards at every start; four records OK; the old stretch unchanged to 0.1; the
  east end's stills agree with the drafts (`east_S2a_<mark>.jpg`; I looked at the upper landing: stone tops, the
  lit tower house, the valley, a stone pier); no flicker in stills (motion not checked); behind her flight the view
  is pale and so is the capsule figure: weak contrast there until she has a body. Not done: the screen items
  (the approach by hand, F1 at x 97, shimmer), mips. The headless import is still missing (the kit pass builds it).
- **29 Nov, about 15:10 UTC: THE OWNER REJECTED THE ROUND 2 HEROINE; ROUND 3 WAITS FOR HIS TYPED WORD**
  (`DIRECTOR_NOTES.md` §58). He wants a more attractive figure, not revealing, "know the limit". Prepared and
  pushed: `docs/design/character/lale_r3_gen.json` (one adult woman, four outfits, `the_limit` binding, two rigs,
  16 calls at most), PC brief `docs/handoff/briefs/lale_round3_pc.md`; the FIRST helper was told and asks him for:
  "Lale 3. tur (yeni figür) için en fazla 16 Tripo çağrısına onay veriyorum." Signals on the branch:
  `pipeline/_explore/lale_round3/`, `previews/character/lale_r3_adaylar.jpg` (a waiter watches). When the rigged
  figures land: put both on the motion with the foundations' recipe (end of
  `docs/handoff/reports/body__stage1_PROGRESS.md`), show the owner strips of both, he chooses; then the motion on
  her body and the jury (`tools/workflows/sunturn-body-stage1.js` from its Motion phase: write a short script
  that starts there). **The body workflow `wf_b46074e3-d81` was STOPPED** (it would have authored poses for the
  rejected figure). **Running instead in `/home/user/wt/feel-j`: one engineer on the foundations only** (items 1
  to 5 of `body_stage1_measures_and_bones.md`, figure-independent, `lale_r2_h1` as the test body); its backup
  loop is the same (`backup3.sh ... feel-j Body .body1_base`).
- **29 Nov, about 14:40 UTC: THE BODY STUDY IS DONE; THE BODY'S STAGE 1 RUNS BESIDE THE KIT PASS**
  (`DIRECTOR_NOTES.md` §57). The study: the lab's joints drive the generated figure `lale_r2_h1` by her own rig;
  strips `previews/character/body/` (three shown to the owner as drafts); code `pipeline/body/`. **Running:
  workflow `wf_b46074e3-d81` (`tools/workflows/sunturn-body-stage1.js`, brief
  `docs/handoff/briefs/body_stage1_measures_and_bones.md`) in `/home/user/wt/feel-j` (reset to `3a278af`; base in
  `/home/user/wt/.body1_base`):** an engineer (frames, her measures, the solve's C++ twin, the coat's bones and
  springs, drafts with her body), then an animator (every pose on her body), then three blind viewers, two rounds
  at most. Its backup: `backup3.sh 1 11 feel-j Body .body1_base` (restart with `12 22` while the pass is open).
  It must not touch the shell, `st_feel_lab`'s strip data, `pipeline/playkit`, `cozykit` or `sunturn_setup` (the
  kit pass edits those); both passes add a small hook to `native/demo/draw_breath.py` and lines to the lab's
  Makefile and `feel_tool`: expect small conflicts at the second merge. **Order of merging: whichever returns
  first; merge main into the other working copy before its clean commit.** Then: PC round Kit; the body's stage 2
  (the engine's side); pass P. A waiter watches round O's report for stage 2a's import or the final zip.
- **29 Nov, about 13:50 UTC (the clock here; the entries below guessed the hour a little late): STAGE 2a IS MERGED;
  THE KIT GOES INTO THE GAME** Stage 2a: gate green on `53fd046`, merged as `dd0b24a`, pushed; the second helper was
  told "stage 2a is merged" and does `feel_lab_pc_roundS2a.md` inside round O, then ONE zip (a fallback zip of pass
  O alone already exists: `Gundondu_0.1.0_84379a9.zip`; it becomes `GONDERME_...` when the final one is made; a
  waiter here watches round O's REPORT.md for the stage 2a section). **The fit study is done**
  (`docs/handoff/reports/playkit__fit_study.md`; 32 meshes and `manifest.json` under `pipeline/playkit/out/`;
  drafts `previews/feel_lab/kit/frame_*_ground*.jpg`; two of them were shown to the owner as drafts): every iron
  thing and the ground from x 52.4 to 93 from round 1's pieces, no rule point moved, no new credit. **Running:
  workflow `wf_67cb1825-08a` (`tools/workflows/sunturn-kit-in-engine.js`, brief
  `docs/handoff/briefs/play_line_kit_engine.md`) in `/home/user/wt/east` (reset to `dd0b24a`; base in
  `/home/user/wt/.kit2_base`): engineer, two reviewers (the Unreal side, the data side), repair.** Its backup:
  `backup3.sh 1 11 east Kit .kit2_base` (patch `docs/handoff/wip/pass_Kit_wip.patch`; restart with `12 22` while
  the pass is open). When it returns: read the findings and what was declined, look at its drafts, then the merge
  recipe (merge main into the working copy first, one clean commit, lab tests + mock + `gate.sh --head`, merge,
  push), then PC round Kit (`feel_lab_pc_roundKit.md`). `/home/user/wt/feel-j` is reset to `dd0b24a` and free
  (pass P). The body study still runs in the main checkout. **14:05 UTC: the helper built `dd0b24a` cleanly but
  could NOT import stage 2a's cards silently:** `sunturn_setup.run()` works on the editor's tick and the
  command-line commandlet never ticks (round O's REPORT.md, section 7). It waits for ten idle minutes of the
  owner's PC, then imports with the editor, does stage 2a's stills and the one final zip. Until then the zip of
  record is `Gundondu_0.1.0_84379a9.zip` (pass O alone). The kit pass's brief gained a paragraph in item 1 (both
  copies): a synchronous entry point of `sunturn_setup` for the commandlet, so that the kit's import can run with
  no window; the running engineer may have read the brief before that: the Unreal reviewer and the repair round
  read it after.
- **29 Nov, about 14:00 UTC: PC ROUND O'S FIRST PUSH IS IN; STAGE 2a RETURNED AT 5 AND IS BEING MERGED**
  (`DIRECTOR_NOTES.md` §55 addendum and §56). Round O: build clean, four records OK, 118.1 fps median; the strike's
  poses read in the engine; sparks are dots (the shell's glow needs an angle); at a lamp the burst drowns in the
  lantern's white. **The helper HOLDS the zip** until a message from here says "stage 2a is merged" with the commit
  id. Stage 2a (workflow `wf_e318fb59-690`: finished 4.7, art 5.0, not signed) is ONE clean commit `53fd046` on the
  local branch `wt/east` (parent: main at `2b06b62`); its lab tests, mock compile and gate run in the background.
  If green: commit the studies' files in main, `git merge 53fd046`, push, then send the second helper "stage 2a is
  merged, commit <id>" (its brief: `feel_lab_pc_roundS2a.md`; a defect in the flat or side-on cards means the zip
  is made from pass O's state `a5ec4b5`). Both backup base files under `/home/user/wt/` are removed (nothing left
  to back up there).
- **29 Nov, about 13:10 UTC: PASS O'S WORKFLOW RETURNED, NOT AT 8** (run `wf_79aba909-9fc`; full result in the
  session's task output; strips in `/tmp/mv_o1/` and `/tmp/mv_o2/`). Round 1 beat pass N on its jury (exciting
  6.0 against 4.7, hit 6.0 against 4.0; disliked: the fat ribbon, the freeze as a stall, the soft landing, a
  floating ring). Round 2 repaired those and applied `lab_glow_gain = 0.12`, and its jury then preferred PASS N
  (6.0 against 4.0; hit 6.0 against 3.0): "the strikes are quiet". The director's reading: the poses are right
  (the bow into the lamp, the kneeling landing, the vault's plant); the contact's light sells the pose and round 2
  took it away. **A closing agent works in `/home/user/wt/feel-j` now:** the burst back (bright, brief, a fan of
  sparks), the trail thin but visible, then tests, data, `feel_lab__O_final.md` and the PC brief
  `feel_lab_pc_roundO.md`. When it returns: look at `/tmp/mv_o3/`, then the merge recipe. No further juried round
  on the capsule figure: both juries name the flat stand-in figure as what holds the score at 6; the body study
  is the lever. **About 13:35 UTC: the closing agent is done** (strips `/tmp/mv_o3/`: every hit reads at the game's
  size, nothing hides her, no ball stays; not juried). Pass O is ONE clean commit `a20cf91` on the local branch
  `wt/feel-j` (parent: main at `4e5f1cc`); the lab's tests, the mock compile and `gate.sh --head` run on it. If
  green: in main commit the studies' files, `git merge a20cf91`, push, send `feel_lab_pc_roundO.md` to the
  second helper with a waiter. `/home/user/wt/.feel_o_base` is removed so that the backup loop leaves pass O alone.
  **13:20 UTC: DONE.** Gate green on `a20cf91`; merged into main as `a5ec4b5`, pushed; `DIRECTOR_NOTES.md` §55.
  **PC round O is with the second helper** (brief `feel_lab_pc_roundO.md`; it pushes
  `docs/handoff/pc_runs/<date>/feel_lab_roundO/REPORT.md` after its sections 2 to 4; a background waiter here
  watches for that file). The helper was told: before the zip, fetch once more; if stage 2a's PC brief is on the
  branch AND a message from here says "stage 2a is merged", do its items in the same round and make one zip.
  The main checkout's `feel_tool` is rebuilt with pass O (the two studies read it). `/home/user/wt/feel-j` is free
  for pass P (hang or bounce; reset it to the main head first). One PC round for pass O and stage 2a together if 2a returns in time.
- **29 Nov, about 12:30 UTC: THE OWNER'S ORDER: EVERY OBJECT FROM GENERATED PIECES; THE BODY ON THE MOTION**
  (`DIRECTOR_NOTES.md` §54; now a rule in `CLAUDE.md`). He watched the game on his PC: the lamps and posts are
  "lines", the figure "very bad", the movement "close to right"; everything on the screen, the ground included,
  is to be made with Tripo, and the generated heroine goes on the motion. **Running since then, in the MAIN
  checkout, new folders only, at `nice -n 19`:** (1) `docs/handoff/briefs/play_line_kit_fit.md`: the five
  generated iron pieces we already own (`pipeline/_explore/street_kit/round1/`: lamp post, wall lantern, sign,
  bell, bollard) fitted to the rule's points, renders, draft frames, meshes and a manifest under
  `pipeline/playkit/out/`, report `docs/handoff/reports/playkit__fit_study.md`; (2)
  `docs/handoff/briefs/body_wear_study.md`: the lab's joints drive an earlier rigged generated figure in Blender,
  strips under `previews/character/body/`, the portable solve, report `docs/handoff/reports/body__wear_study.md`.
  If either report is missing, that study did not finish: start it again from its brief and its PROGRESS file.
  **CHANGED ABOUT 13:00 UTC: THE OWNER DECLINED NEW GENERATION FOR NOW** ("ikinci tura gerek yok": what is
  generated is simply not placed yet; `DIRECTOR_NOTES.md` §54, amendment). All three rounds below WAIT; do not
  ask him again; the first helper was told. The fit study's scope now includes the ground from round 1's stone;
  the body study's pick is the heroine he will see. What was prepared, should he ask for it later:
  **waiting in the FIRST helper's window** ("Sunturn — PC derleme mühendisi (ilk gerçek
  derleme)"): three generator rounds, one sentence: figure (12 calls at most, `lale_ters_pc.md`), the play line
  kit (16, `play_line_kit3_pc.md`, list `docs/design/env/play_line_kit_round3.json`), the street kit's round 2
  (19, `street_kit2_pc.md`). Signals on the branch: `previews/character/ters_lale_tripo.jpg`,
  `previews/street/kit_round3_onizleme.jpg`, `previews/street/kit_round2_onizleme.jpg`. **Next, when passes O and
  S2a are merged:** stage 2 of the play line (`feel_lab_passS2b_iron.md`, its note on top: the lab's data names
  meshes, the shell draws them, the ground becomes real geometry under real light) and the body's engine side
  (the solve's C++ twin in the lab, one posed skeletal mesh in the shell). The main checkout's merge recipe
  changes while the studies write here: no `git stash`; commit their new files first, then merge.
- **29 Nov, about 11:30 UTC: PC ROUND N, FIRST PUSH** (`docs/handoff/pc_runs/2026-11-29/feel_lab_roundN/`;
  open `compare_M_vs_N_1.jpg` and `_2.jpg`: the game itself, pass M left, pass N right). Build clean, no fix;
  four records OK. In the engine the ribbon is a smooth band now, a hit shows (a burst at the contact, sparks
  with tails, bells and signs hang turned, pigeons have wings), the exhale's dome is gone. Still wrong, and
  already appended to pass O's brief in the main checkout AND in its working copy (eight points): the ring is a
  circle of sixteen dots; the contact's flash is a white ball the size of her head; the bollard's dust is three
  white balls; the exhale's light on the lane is a row of five blobs; cores, lamps and the pole's tip are white
  (the lab's own lamps are at levels 6 and 12). Pass O may give a glow a height (one field of `LabGlow`, one
  line of the shell: the engine's glow already has a width and a height). **The gain trial and the frame rate came back about 12:20 UTC** (report sections A and B): with every
  glow of the lab at 0.12 of its level the ribbon's core is a warm cream that still reads; at 0.06 the exhale's
  glows fade. Ruling: `lab_glow_gain = 0.12` in the lab's `add_glow` (appended to pass O's brief as point 9, both
  copies; pass O applies it and calibrates the drafts to the `K_0.12_*` stills). The lit lamp's glass did not
  change with the gain: it is the pale lantern box lit by its own point light, and becomes iron and glass at
  stage 2b. Frame rate at the idle start: 111.7, 125.2, 122.9, 122.5 against round M's single 134.5: no cause
  sought; from now on a PC round gives the median of three starts. **The owner's zip of pass N:
  `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_6eb2a76.zip`** (252 MB, his eyes only; `DIRECTOR_NOTES.md` §53).
  The screen items wait on the helper's idle waiter (`feel_lab_roundN/SCREEN.md` if it fires). **What was asked:**
  one gain K on every glow of the lab (0.5, 0.25, 0.12, 0.06; a working-copy edit of the shell's copy loop;
  stills `K_<value>_<mark>.jpg`) to find the level at which a flame keeps its hour's colour; the idle start's
  frame rate three more times (it read 111.7 against round M's 134.5, once, off-screen: unverified, no cause
  sought yet); then the zip and the screen items. When K is known: put it into the lab's levels (a constant in
  `st_feel_lab.cpp`'s `add_glow`, tested), not into the shell.
- **29 Nov, late: PC ROUND M DONE** (`DIRECTOR_NOTES.md` §51; `docs/handoff/pc_runs/2026-11-29/feel_lab_roundM/`).
  MSVC took the new code; one build failure in UHT's generated code (a property's offset past 64 KB), fixed by
  the helper (`60f899a`) and now guarded by a lint rule (`uht-offset` in `native/ue_stubs/uht_lint.py`, B-030).
  Four records OK. **The owner's zip: `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_60f899a.zip`** (his eyes
  only). Engine findings (ribbon beaded: motes x1.5; glows burn to white; the ribbon does not grow after link 4;
  the exhale is a dome; sparks are dots; pigeons are leaves; no bow in the pole) are appended to pass N's brief
  in the main checkout AND in the working copy: **when pass N closes, merge the main head into the working copy
  first** (the helper's `SunturnDirector.h` fix and the lint are only in main), and remove the stale zone-3
  caption. The screen run came (`feel_lab_roundM/SCREEN.md`): the zip starts and vaults by hand; F1 and the hand stills failed (keys sent during loading; four captures of the owner's desktop deleted at once, nothing pushed); see §52.
