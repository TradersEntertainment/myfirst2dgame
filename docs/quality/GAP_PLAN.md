# Gap plan — every package of the quality audit in one ranked list, arranged in waves

*Eksik planı — tek sıralı liste ve dalgalar. Sahip için özet: `docs/quality/OZET_KALITE_TR.md`. Çıta: `docs/QUALITY_BAR.md`.*

Written 2026-11-27 (night) by the director's chief of staff. Sources: the ten audits in `docs/quality/` (151
packages), `addendum_round1.md` (33), `addendum_round2.md` (30) — 214 packages — and the six critics' verdicts.
This file is the project's **one ranked backlog** (AD-54): agents start only what is marked for the current wave.

## How to read it

- **Merged.** Where packages are one piece of work they are one row; the row lists what it absorbed. 214 packages
  became **107 rows**. The three big merges every critic asked for: **one judge kit** (11 tool packages → Q01), **one
  parity harness** (5 parity / capture / regression packages → one row), **one strike team per creature** (karaltı:
  4 packages → Q06; Lokum: 3 → Q07). Settings (7), input (2), saves (2), credits and shipping words (6), capture and
  trailer (4), production paperwork (7) are each one row.
- **Impact and cost** are the audits' 1–10 scales (cost 1 ≈ one agent, one hour; PC rounds noted separately). For a
  merged row, cost is re-estimated for the merged work, never the sum of the parts. **I/C** = impact ÷ cost.
- **Rank** is not I/C alone. It is: impact; then *is everything else judged through it* (the instruments, the image,
  the fire, the body, the evening); then the critics' votes (six verdicts); then whether it can start now. A cheap
  thing that waits on an unbuilt thing ranks below the thing it waits on.
- **State**: *not started*; *running tonight under <name>*; *partly covered by <brief>*; *covered by this plan*.
- **Q-ids** are this plan's merged packages; the fifteen with a brief in `docs/handoff/briefs/quality/` are marked ★.

## What was merged, cut or postponed — and why

| Decision | Packages | Why |
|---|---|---|
| **Merged into Q01 judge-kit** | art env-judge-tools, env-motion (strip tool); chars judge-tools; anim motion-judge; cam dp-judge-kit; audio audio-judge-tools; vfx fx-judge; nar nar-meter, nar-beatstrips (renderer); ux ux-judging-kit; identity identity-instruments | ≈ 35 cost points of overlapping strips, sheets, histograms and blind viewers (all three critics, both rounds). One library, one strip engine, one blind protocol, plug-ins per discipline built when that discipline starts. |
| **Merged into one parity harness** | grade-parity, fx-parity, engine-motion-parity, audio engine-capture, AD-11 light-equals-rule; later engine-regression + AD-58 | PC rounds are the bottleneck (> 40 needed): one capture script, four digests, one nightly. |
| **Strike teams** | karaltı: karalti-lookdev, karalti-motion, karalti-voice, karaltı rows of evening-fx, karalti-engine → Q06. Lokum: lokum-extreme, lokum-gait, Lokum half of lokum-and-animals-acting → Q07 | The hardest visual problem split four ways guarantees four mismatched halves. |
| **One Lale body** | springs-beautiful, anim-bible, lale-locomotion, AD-45 eye-contact rule → Q08 | Same pipeline (`charmotion`), same figure, same meters; one owner keeps the clip list honest. |
| **One evening lane** | AD-01 saatli-greybox (first lane), AD-02 fun-in-hands, AD-03 live-tuning-panel → Q09 | The fun test, the metrics and the panel are one loop: build, play, nudge, play. |
| **Audio direction + theme** | audio-direction, audio-triage, sounded-frames, audio-assets-format, theme-chime → Q10 | One audio director, in order: direction → clean catalogue → the owner hears KF1 → the theme. |
| **Proof of shipping** | shipping-build (dry run), legal-ledger, ci-gate, lfs policy, plan-risks residue, AD-27 ledger seed, AD-31 PC queue, AD-32 archive, AD-59 pins, AD-61 test plan → Q11 | Tech's milestone M0 as one package; the music licence verdict is urgent. |
| **Story spine** | nar-canon, nar-structure, AD-30 content-budget, AD-38 finale (design half) → Q12 | The count of households, the beat board, the costs and the ending decide everything downstream. |
| **Play content books** | AD-04 evening-book, AD-05 morning-book, AD-06 seam-variety, AD-10 rule-load, AD-37 deduction-trail → Q13 | The critics' biggest finding: nobody owned the hours of play. |
| **Covered by this plan** | AD-54 one-ranked-backlog (this file), AD-55 do-not-fix (QUALITY_BAR §0c), AD-57 decision-card (OZET_KALITE_TR's questions are the first card), AD-33 quota ceiling and WIP ceiling (below), AD-56 standing cut review (rule below; first run at M3), plan-risks P15 (waves below; `PLAN.md` with weeks is in Q11) | Production paperwork written once, here. |
| **Changed in kind** | vfx st-weather (a 40-day deterministic simulation, cost 6) → an **authored weather table** inside forty-days (cost 3); art scene-gate (7 stages) + camera shot-review + dressing-ledger → **one sign-off sheet**; characters close-faces → limited to the few close shots; townsfolk-kit and animals-of-saatli → re-costed at the household count (cat, pigeons, dogs first) | Every critic: studio-scale for what four authored states, one checklist and a few close shots can do. |
| **Postponed past v1 / until measured** | camera photo-mode (after launch); tech town-streaming (only if the M2 measurement demands it); tech pipeline-scale (after one street ships); identity key-art-cover, posters, trailer-plan, show-next-week-reel, store-press-demo (M4, made from the golden slice); characters far-figures (folded into the vista round's light cards); vfx small-life (a research note inside animals and air-kit) | Each would be made twice, or depends on finals that do not exist. |

---

## The ranked table

| Rank | Id | Title | Discipline | Imp | Cost | I/C | Needs | State | Wave | Absorbs |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | **Q01 ★ judge-kit** | One shared judge library: frame report, strips, motion / fx / audio / ux / text meters, blind-viewer protocol | all | 10 | 6 | 1.7 | nothing | not started (pieces exist: `previz/kf1/measure.py`, `charmotion/measure.py`, `audio/qa.py`, `_explore/hour_light/blind.py`) | 1 | 11 tool packages |
| 2 | **Q02 ★ flame-book** | Flame bible and look-dev of every flame | vfx | 10 | 5 | 2.0 | Q01 strips (may start alone) | not started | 1 | — |
| 3 | **Q04 ★ image-stack** | One camera canon + the finished engine image (manual exposure, tonemap, bloom, DOF, grain, no clipping) | camera | 10 | 7 | 1.4 | PC round | not started; ground band partly covered by `kf1_round2.md` fix 5 | 1 | cam-canon, kf1-camera-notes |
| 4 | **Q10 ★ audio-direction-and-theme** | Audio direction v2, retire storybook set, true catalogue, KF1 sounded, the tower chime + iron phrase | audio | 10 | 12 | 0.8 | nothing | not started | 1 | audio-direction, audio-triage, sounded-frames, audio-assets-format, theme-chime |
| 5 | **Q06 ★ karalti-team** | The karaltı designed, shaded, moved and voiced as one (engine in phase 3) | chars+anim+audio+vfx | 10 | 12 | 0.8 | nothing (test persons) | not started | 1→3 | karalti-lookdev, karalti-motion, karalti-voice, evening-fx karaltı rows, karalti-engine |
| 6 | **Q08 ★ lale-body** | Springs worth watching, the one clip list, all Tier-1 evening motion | anim | 10 | 13 | 0.8 | core-motion-runtime for final; bake-time stand-ins until then | partly covered by `lale_motion_rnd.md` (running: first test) | 1→2 | springs-beautiful, anim-bible, lale-locomotion, AD-45 |
| 7 | **Q09 ★ evening-lane** | Metric sheet, first greybox evening lane, live tuning panel, packaged zip in the owner's hands | play+tech | 10 | 13 | 0.8 | feel lab phase A gate (running), Q11 packaging | not started | 1→2 | AD-01 (first lane), AD-02, AD-03 |
| 8 | **Q03 ★ hour-look-2** | The pool as the flame's sun, motes as dust, day as shade — new look on KF1's street | vfx | 10 | 5 | 2.0 | Q02 lantern/candle, Q01 | not started | 1 | — |
| 9 | **Q12 ★ story-spine** | Canon file + checker, beat board and rationing, costs, household count, the finale as play (design) | narrative+production | 10 | 10 | 1.0 | Saatli synthesis (entry A until it lands) | not started; Saatli design running (task 19) | 1 | nar-canon, nar-structure, AD-30, AD-38 design |
| 10 | **Q13 ★ play-content-books** | Evening book, morning book, seam variety, rule load, deduction trail | play | 10 | 18 | 0.6 | Q12 count; Saatli households | not started | 1 (after synthesis) | AD-04, AD-05, AD-06, AD-10, AD-37 |
| 11 | **Q11 ★ m0-ship-proof** | Shipping zip dry run, licence ledger and music verdict, CI gate, pins, archive, bug ledger seed, PC round queue, PLAN.md | tech | 10 | 11 | 0.9 | owner: which ElevenLabs/Tripo plans (2 min) | not started | 1 | shipping-build (dry), legal-ledger, ci-gate, lfs policy, P15 residue, AD-27 seed, AD-31, AD-32, AD-59, AD-61 plan |
| 12 | **Q05 ★ follow-camera-v2** | The play camera number by number in the core | camera | 9 | 5 | 1.8 | core integration landed (task 9) | not started | 1 (late) | — |
| 13 | **Q07 ★ lokum** | Lokum and his lantern to Lale's lengths: design, regeneration, rig, true gait, attention | chars+anim | 9 | 12 | 0.8 | PC helper for generation | not started | 1→2 | lokum-extreme, lokum-gait, Lokum half of P10 acting |
| 14 | **Q14 ★ colour-script** | Provisional colour strip of Saatli now; full script when SAATLI.md lands | art | 10 | 3 (+4) | 3.3 | PREMISE_V3, research calendar | not started | 1 (full: 3) | — |
| 15 | **Q15 ★ show-tomorrow-card** | One card the owner can show anyone | identity | 9 | 1 | 9.0 | KF1 B (in hand; round-2 finals better) | not started | 1 | ID-3 |
| 16 | AD-29+ID-4 purge | One game only: retire journey/toy fonts, strings, clips, sounds, skylines; migrate to EB Garamond; grep gate | tech+identity | 9 | 4 | 2.3 | nothing (data edits through owners) | not started | 1 (if a slot frees) / 2 | AD-29, ID-4 migration half, nar-loc-ui cleanup half |
| 17 | AD-53 golden-slice | 90–120 s evening lane in the KF1 street, finished in every discipline, packaged, frozen as the reference | all | 10 | 6 (assembly) | 1.7 | wave-1 and wave-2 rows below | milestone | 2 (its gate) | — |
| 18 | core-motion-runtime | st_anim: spring fixes, inertial transitions, phase-synced blends, foot/hand IK, mirror, event payloads | anim/core | 10 | 7 | 1.4 | core integration landed | not started | 2 | — |
| 19 | wired-shell + render-interp | Shell driven by st::Game's FrameView; render interpolation and the pacing strip | tech | 10 | 5 | 2.0 | task 9 (running) | partly running (task 9 lists the wiring last) | 2 | P04 |
| 20 | character-profile-gates | cozykit `character` profile, FBX export, gates G0–G5 | chars/pipeline | 9 | 5 | 1.8 | cozykit lead | not started | 2 | — |
| 21 | flame-engine | st_flame_fx (one flicker signal) + engine effect renderer without Niagara | vfx/core/shell | 9 | 10 | 0.9 | Q02 numbers; PC round | not started | 2 | st-flame-fx, fx-render |
| 22 | fire-iron-bells + motion-events | Action-layer sounds paired with rumble; body events with surface payload | audio+anim | 9 | 8 | 1.1 | Q10 pitch set; feel lab phase B | not started | 2 | fire-iron-bells, motion-events |
| 23 | engine-parity-and-nightly | One capture harness: grade, fx, motion, audio, pool-equals-rule digests; nightly with stale-not-red replays | tech | 9 | 8 | 1.1 | PC helper; Q04 | not started | 2 (nightly part 3) | grade-parity, fx-parity, engine-motion-parity, engine-capture, AD-11, engine-regression, AD-58 |
| 24 | figure-component | Real character component: code-posed skins, bounds, motion vectors, shadow LOD | tech | 9 | 5 | 1.8 | profile gates; Lale rig | not started (round-7 experiment exists) | 2 | P05 |
| 25 | hour-band-access | Hour marks on every glass, band colours for colour-blind players, carried-hour echo, numerals option | ux | 10 | 4 | 2.5 | Q01, Q02, Q03 | not started | 2 | DX3 |
| 26 | evening-fx | Ribbon, sparks, bells, landing dust (karaltı rows in Q06) | vfx | 8 | 4 | 2.0 | ACTION, feel lab C–D | not started | 2 | — |
| 27 | body-foley | Lale's and Lokum's foley and breath | audio | 8 | 4 | 2.0 | Q10; pole numbers | not started | 2 | — |
| 28 | town-clock-ambience | Saatli's 24-hour sound score; first street beds in W2, all faces/calendar in W3 | audio | 9 | 6 | 1.5 | Q10 | not started | 2→3 | — |
| 29 | input | One input map, rebinding, hold/toggle, glyphs from bindings, devices, pad-beyond-rumble decision | ux+tech | 9 | 8 | 1.1 | ACTION §2.2 | not started; **the pad X / keyboard J double bindings are a one-hour fix for the core integrator tonight** | 2 | controls-contract, input-devices, AD-44 |
| 30 | saves | Loss budget, slots, indicator, where-was-I, atomic writes, migration corpus | ux+tech | 8 | 5 | 1.6 | st_save (done), Game facade | not started | 2 | save-and-resume, save-safety |
| 31 | shading-standard | Skin, eyes, hair, cloth at game size and close; wax meter | chars | 8 | 4 | 2.0 | Q01 | not started | 2 | — |
| 32 | tonal-gain-table | Feedback scaled by the story state of the scene | play | 8 | 3 | 2.7 | ACTION §6–7 | not started | 2 | AD-43 |
| 33 | seam-look | The seam where two hours touch | vfx | 8 | 3 | 2.7 | Q03 | not started | 2 | — |
| 34 | dark-room-and-video | Luminance-rise ceiling, night paper, banding meter, compression test | camera | 8 | 6 | 1.3 | Q04, golden slice | not started | 2 | AD-47, AD-48 |
| 35 | solid-sets | 2.5D sets built for Lumen: leak sweep, reveal camera, geometry lint | tech+art | 8 | 3 | 2.7 | KF1 engine street | not started | 2 | AD-49 |
| 36 | scene-and-shot-signoff | One sign-off sheet per scene and shot (stages, pictures, meters, blind answers) + dressing ledger | art+camera | 8 | 4 | 2.0 | Q01 | not started | 2 | scene-gate, shot-review, dressing-ledger |
| 37 | nar-glossary-style + names-and-voice | Glossary, style guides, name registry, one spelling of the title, voice lint list | nar+identity | 8 | 5 | 1.6 | Q12 canon | not started | 2 | nar-glossary-style, ID-2 |
| 38 | faith-and-mourning | Ezan, funeral, Ramadan, national-imagery rules; sensitivity-reader brief | nar+audio | 9 | 5 | 1.8 | research file, Q12 | not started | 2 | nar-faith-culture, ezan-calendar-respect, AD-34 imagery rule |
| 39 | story-tests | Blind-reader protocol (AI, humans, table read) incl. the no-Turkish cohort | nar | 9 | 5 | 1.8 | Q01 beat strips | not started | 2 | nar-readers, AD-24 |
| 40 | playtest-programme | Telemetry log, stuck maps, bot players, human rounds, the standing "owner 10 min" rule | ux | 9 | 4 | 2.3 | Q09 zip | not started | 2→3 | DX14, AD-02 standing rule |
| 41 | dead-time-meter | `st_sim --deadtime`, caps, designed fixes | play | 8 | 3 | 2.7 | solve scripts | not started | 2 | AD-07 |
| 42 | noon-and-midnight decision | Keep noon shadows or sleepwalkers in v1; build the kept one in W3 | play+chars | 8 | 1 (+5) | 8.0 | Q13 rule load | not started | 2 decide / 3 build | AD-39 |
| 43 | no-single-point | Weekly copy of everything not in git; new-PC rehearsal | tech | 8 | 2 | 4.0 | Q11 archive | not started | 2 | AD-60 |
| 44 | grandfather-traces | Sabri Efendi made of wear; "his hand" wear layer | chars | 6 | 2 | 3.0 | nothing | not started | 2 | — |
| 45 | perf-budget | Budgets, presets, hitch hunter, PSO cache, modest-machine stand-in | tech | 9 | 5 | 1.8 | wired shell, KF1 engine frame | not started | 3 | P10 |
| 46 | reunion-grammar + directed-scenes-core | Reunions as directed scenes; shot sequences, pushes, rack focus, cuts in the core | camera | 10 | 9 | 1.1 | households; Q12 | not started | 3 (paper in 2) | reunion-grammar, directed-scenes-core, staging half of staging-and-faces |
| 47 | first-hour | First ten minutes and first hour beat by beat; teaching İki Ruh without words; launch to control | ux+nar+camera | 10 | 10 | 1.0 | signed Saatli design; Q04 | not started | 3 | DX4, N-05, first-sixty-seconds |
| 48 | finale-build | The last evening and dawn as play, built right after the slice | play | 10 | 5 | 2.0 | Q12 design; golden slice | not started | 3 | AD-38 build |
| 49 | nar-notebook-v3 | The book rewritten for one town (text lock before voice) | nar | 10 | 4 | 2.5 | Q12, glossary, households | not started | 3 | — |
| 50 | matlib | Material library as code with the 2004 additions | art | 9 | 6 | 1.5 | Q01 | not started | 3 | — |
| 51 | cast-bible | The people of Saatli as a cast, states matrix, signature repeats | chars | 9 | 6 | 1.5 | households; year (2004, settled) | not started | 3 | cast-bible, states-and-wear, AD-14 design half |
| 52 | workshop | The timekeeper's workshop, designed and proven in one frame | art | 9 | 6 | 1.5 | matlib | not started | 3 | — |
| 53 | lale-character | Idles, tells, morning gait, dusk/dawn changes, her body by act | anim | 9 | 8 | 1.1 | Q08; core runtime | not started | 3 | lale-character, AD-13 |
| 54 | night-affordances | Ledges in the dark, decor that does not lie, KF2 evening keyframe | art+play | 9 | 8 | 1.1 | Q09 metrics; KF1 standard | not started | 2→3 | AD-12, AD-46 |
| 55 | hint-ladder | Never stuck, never told too early; last rung on request | ux | 9 | 4 | 2.3 | input | not started | 3 | DX6 |
| 56 | teach-before-test | Validator rules V26–V28 | ux/core | 8 | 3 | 2.7 | first-hour | not started | 3 | DX5 |
| 57 | nar-secrets | Secrets that can be seen: pixel meter, linger insert | nar | 9 | 4 | 2.3 | ledger | not started | 3 | — |
| 58 | civic-autumn-2004 | Fener alayı, 10 Kasım 09:05, Kadir, harvest as set pieces | nar+play | 9 | 4 | 2.3 | faith rules; Q13 | not started | 3 | AD-34 |
| 59 | town-comes-back + thinning | The world changes with each reunion; unreached houses fade by act | art+audio+nar | 9 | 6 | 1.5 | households | not started | 3 | AD-15, AD-36 |
| 60 | hour-voices | What an hour sounds like inside a pool and on a seam | audio | 9 | 4 | 2.3 | ambience beds | not started | 3 | — |
| 61 | score-plan | The adaptive score — after the theme and beds are liked | audio | 9 | 5 | 1.8 | Q10 theme heard | not started | 3 | — |
| 62 | options-and-first-run | One options model: access, display, brightness, aspect, first run, loading, errors, Windows citizenship | ux+tech+camera | 9 | 14 | 0.6 | input, saves, Q04 | not started | 3 | settings-and-access, display-settings, brightness-and-display, first-run, loading-firstrun-save, error-states, AD-25 |
| 63 | ui-legibility-pass | The instrument at size over the real picture | ux | 8 | 3 | 2.7 | Q01 | not started | 3 | DX9 |
| 64 | town-ledger | The journal for one town; watch a reunion again | ux | 8 | 6 | 1.3 | households | not started | 3 | DX11, AD-42 |
| 65 | pacing-chart | Beat chart, session unit, next-evening hook, minutes per frame, the 2-hour mark | ux | 8 | 4 | 2.0 | Q12, Q13 | not started | 3 | DX12, AD-16, AD-63 |
| 66 | type-and-letters | Signage of Saatli 2004 and the game's type scale | art+identity | 8 | 7 | 1.1 | names-and-voice | not started | 3 | signage-type, typography-system scale |
| 67 | wear-kit | Decals, trims, grime, wetness parameter | art | 8 | 5 | 1.6 | matlib | not started | 3 | — |
| 68 | ingest-parity | Generated and code assets as one world; lineups | art | 8 | 4 | 2.0 | matlib | not started | 3 | — |
| 69 | light-plots | Light design per space and face | art | 8 | 4 | 2.0 | colour script full | not started | 3 | — |
| 70 | space-cards | A composed card per camera zone; occluder rules | camera | 8 | 5 | 1.6 | zone list | not started | 3 | space-cards, AD-20 |
| 71 | transition-grammar + rituals | Cuts, dips, fades; the daily turns that stay beautiful the twentieth time | camera | 8 | 5 | 1.6 | directed scenes | not started | 3 | transition-grammar, AD-09 |
| 72 | air-kit + flame-shadows | Smoke, steam, breath, dust; Lale's shadow from her flame | vfx | 8 | 8 | 1.0 | flame-engine | not started | 3 | air-kit, AD-17 |
| 73 | forty-days-authored | Weather, season, calendar as an authored table; one wind; outage and storm nights | art+vfx+play | 8 | 7 | 1.1 | colour script | not started | 3 | forty-days, st-weather (as table), one-wind, AD-35 |
| 74 | household-interiors | Rule and budget for the rooms where the losses live | art+camera | 8 | 5 | 1.6 | count; workshop method | not started | 3 | AD-40 |
| 75 | wayfinding | Landmarks, sound beacons, shortcuts, the lost test | play | 8 | 4 | 2.0 | greybox | not started | 3 | AD-08 |
| 76 | town-acting | Routines and gestures of Saatli; on-purpose repeats | anim | 8 | 7 | 1.1 | cast bible | not started | 3 | town-acting, AD-14 build half |
| 77 | hands | Hand poses and interactions, the cover kneel | anim+chars | 8 | 9 | 0.9 | core runtime grips | not started | 3 | hands-kit, hands-on-the-world |
| 78 | world-answers-her | Reactions to her passage with owners and budget; set motion inventory | vfx+art | 8 | 4 | 2.0 | flame-engine | not started | 3 | AD-19, env-motion inventory |
| 79 | nar-captions | Captions for story sounds; murmurs option | nar | 8 | 2 | 4.0 | Q12 | not started | 3 | — |
| 80 | engine-mix | Buses, side-on space, loudness, options in the engine | audio+tech | 8 | 8 | 1.0 | parity harness | not started | 3 | mix-space-shell, audio-director P07 |
| 81 | townsfolk-kit | Bodies and costumes, re-costed at the household count | chars | 8 | 5 | 1.6 | cast bible, gates | not started | 3 | — |
| 82 | staged-scenes-acting | Cut-scene acting; faces only for the few close shots | anim+chars | 7 | 6 | 1.2 | reunion-grammar | not started | 3 | staging-and-faces (faces), close-faces (limited) |
| 83 | animals | Cat, pigeons, dogs first; October truth; attention layer | chars+anim+vfx | 7 | 6 | 1.2 | gates | not started | 3 | animals-of-saatli (reduced), animal half of P10, small-life note |
| 84 | quiet-verbs | Sit, drink, take tea, touch, look | play | 7 | 3 | 2.3 | hands | not started | 3 | AD-41 |
| 85 | stillness-ladder | What happens when the player stops; attract mode | anim | 7 | 3 | 2.3 | idles | not started | 3 | AD-21 |
| 86 | ui-sound | The instrument-world interface sounds | audio | 7 | 2 | 3.5 | Q10 | not started | 3 | AD-22 |
| 87 | nar-loc-ui | Both languages everywhere: context, glyph sheets, print option, diegetic text list | nar | 7 | 3 | 2.3 | glossary | not started | 3 | remaining half of nar-loc-ui |
| 88 | pause-and-journal-objects | Pause and journal as crafted objects | identity | 8 | 4 | 2.0 | town-ledger | not started | 3 | ID-10 |
| 89 | fx-budget-access | Tiers, budgets, flash and motion safety | vfx | 7 | 3 | 2.3 | flame-engine timings | not started | 3 | FX13 |
| 90 | props-2004 | Period prop and street-furniture catalogue | art | 7 | 5 | 1.4 | households | not started | 3 | — |
| 91 | foliage-near | Plane, fig, vine, olive, cypress, pots; season and wind | art | 7 | 6 | 1.2 | matlib | not started | 3 | — |
| 92 | water | Fountain, puddles, far sea | vfx | 6 | 4 | 1.5 | forty-days | not started | 3 | — |
| 93 | nebahat-hero | The neighbour to the heroine's standard | chars | 7 | 4 | 1.8 | gates, shading | not started | 3 | — |
| 94 | weather-on-bodies | Rain, wind, cold on people; Lale's wardrobe across the forty days | chars | 7 | 4 | 1.8 | forty-days | not started | later | AD-18 |
| 95 | deck-and-modest-verdict | Decide the Deck and the low preset | tech | 7 | 3 | 2.3 | perf-budget | not started | 3 | AD-28 |
| 96 | reaches-a-friend + streamer-safe | SmartScreen, antivirus, delivery channel; Content ID and provenance | tech+audio | 9 | 4 | 2.3 | Q11 | not started (test plan in Q11) | before M3 friend build | AD-61, AD-52 |
| 97 | lfs-hygiene | LFS policy executed, `_explore` pruned, mono bells | tech | 6 | 2 | 3.0 | Q11 archive + director's go | not started | 2 | P03 |
| 98 | voice-casting | Casting pack and recording of the two notebook voices | audio+nar | 9 | 6 | 1.5 | text lock; owner's money decision | not started | later (after text lock) | notebook-voice, nar-voice-pack |
| 99 | one-voice-sings | Whether a human voice sings once, and where | audio | 7 | 3 | 2.3 | theme | not started | later | AD-51 |
| 100 | shipping-words-and-credits | Titles, cards, ending and credits roll, credits content, licences, content notes, store text, rating, boot warning, after-the-end | nar+camera+identity+tech | 7 | 10 | 0.7 | slice; legal ledger | not started | M4 | cards-ending-credits, credits-content-and-legal, nar-shipping-words, nar-titles, AD-26, AD-23 |
| 101 | identity-marks | Wordmark with small cut, still studio mark, app icon, window metadata | identity | 9 | 7 | 1.3 | names-and-voice; owner: studio name | not started | 3/M4 | ID-5, ID-8 (still mark), ID-12 |
| 102 | main-menu-scene | The menu as a live place that knows the hour | identity | 9 | 6 | 1.5 | marks; workshop door set | not started | M4 | ID-9, AD-50 |
| 103 | capture-and-films | Capture pipeline, screenshot programme, trailer plan, mood reel — from the golden slice on | camera+identity | 9 | 10 | 0.9 | golden slice | not started | M4 (capture tool in 3) | capture-pipeline, screenshot-programme, trailer-plan, show-next-week-reel |
| 104 | key-art-and-posters | The cover as master key art; place and evening posters | identity | 10 | 9 | 1.1 | Lale r2, Lokum final, karaltı design, KF1 set | not started | M4 | ID-6, ID-7 |
| 105 | store-and-demo | Store page, press kit, demo frame and hygiene, price and the two-hour mark | identity+tech | 9 | 8 | 1.1 | everything above | not started | M4 | ID-16, AD-62, AD-63 |
| 106 | pipeline-scale / town-streaming | Scale the pipeline and stream the town — only when measured need appears | tech | 8 | 11 | 0.7 | M2 measurement | **postponed** | later | P14, P06 |
| 107 | photo-mode | Photo mode | camera | 6 | 4 | 1.5 | image stack, directed scenes | **postponed past v1** | after v1 | P12 |
| — | kf1-finish | KF1 corrective passes (empty street band, single hue, value steps, blank sign) | art | 9 | 3 | 3.0 | — | **partly covered by `kf1_round2.md` (running)**; residue: Q01's frame report run on its finals (hue band ≤ 85 %, sky darker than walls) | 0 | kf1-finish |
| — | vista round | Backdrops, true sky, layer contract; far figures as light cards | art | — | — | — | — | **running tonight (workflow `sunturn-vistas`)** | 0 | far-figures |
| — | Lale round 1 / boards / motion test / feel lab 0+A / core integration / Saatli design | — | — | — | — | — | — | **running tonight** (tasks 9, 18–23) | 0 | — |

---

## Rules that govern the waves

- **Work-in-progress ceiling: 8** packages of this plan in progress at once (AD-54). The running work above does not
  count against it, but it does count against the machine.
- **The Linux machine has 4 cores and no GPU.** At most **two renders** (each `nice -n 10`, two threads) and **one
  native build** at a time across everything running. Tonight the KF1 round 2, the vista round and the character
  boards already hold the render slots, and the core integration and feel lab hold the build slot. Render and
  compile packages of this plan therefore start **as those slots free**, in the order of the queue below; design,
  writing and tool packages (cheap on CPU) start at once.
- **The PC helper is the critical path** (> 40 rounds across the plan). One brief file per round; rounds queue in
  `docs/handoff/pc_queue.md` (created by Q11).
- **Each wave ends in something the owner can see, hear or hold**, and its gate is a test on that thing.
- **Standing cut review** (AD-56): at each milestone the weakest scene, puzzle or set piece (blind strips + session
  logs) is cut or reworked, checked against QUALITY_BAR §0c first.
- **Quota.** Tonight's ten-director audit was roughly the size of one large workflow (≈ 10 agents over an hour and
  more, several million tokens). Each wave below states its size in agent-hours so the director can hold a ceiling;
  **at most a quarter of any wave is tools and documents**, the rest is things the owner can play or hear (AD-33).

---

## Wave 1 — the eyes, the ears, the fire, the spine (starts tonight; ≈ 3–4 nights of the machine)

Everything later is judged through what this wave makes: the judge kit, the engine image, the flame, the hour-light,
the sound direction and the theme, the shape of the story and of its hours, and the first proof that a zip reaches
the owner.

| Shift | Runs side by side | CPU class |
|---|---|---|
| **Tonight (A)** | Q01 judge-kit · Q10 audio-direction-and-theme (direction + triage + KF1 sound sketch first) · Q11 m0-ship-proof (with the PC helper) · Q12 story-spine (canon checker + beat board on entry A) · Q06 karalti-team phase 1 (design document and pull/material ideas on paper) · Q07 lokum phase 1 (LOKUM.md + generator prompts sent to the PC queue) · Q15 show-tomorrow-card | desk + light CPU; one PC round |
| **As the first render slot frees (B)** | Q02 flame-book → then Q03 hour-look-2 (same artist, same slot) · Q14 colour-script (480×270 block-outs, low samples) · Q08 lale-body phase 1 (springs and clip list on the draft) | two render slots, never more |
| **As the build slot frees (C)** | Q05 follow-camera-v2 (after the core integration lands) · Q04 image-stack (shell change, mock compile, then a PC round) · Q13 play-content-books (desk; starts when the Saatli synthesis lands) · AD-29 purge (if a slot frees) | one build at a time |

**What the owner will see, hear and hold after wave 1**
- *Hold:* one card to show anyone (Q15); the first double-click zip on his own PC (the maquette, labelled a test) (Q11).
- *Hear:* KF1 at 05:17 as a 60-second sound sketch, no music (Q10); the tower's chime and the evening's iron phrase as
  bells (Q10).
- *See:* every flame of the game as a sheet, "flame or bulb" at 6 px (Q02); a morning kept in the night and an
  evening kept in the day on KF1's street, with motes as dust (Q03); KF1 rendered by the real engine with the
  finished image stack beside the Blender frame (Q04); the karaltı's first three looks and Lokum as a true
  tortoise (Q06, Q07); the braid and coat in slow motion (Q08); the colour strip of the whole story (Q14).
- *Read (half a page in Turkish each):* the beat board and the recommended household count (Q12); what each evening
  and each morning asks of the hands (Q13).

**Gate that closes wave 1** (all must hold; the director signs):
1. Q01's frame report finds the known faults in KF1 pass 10 and none in a clean test image; its motion, audio and
   UX plug-ins catch their planted faults.
2. Flame: ≥ 4/5 blind viewers say "flame, not bulb" and name the band from glass at 6 px (QUALITY_BAR FX-1).
3. Hour-light: source named ≥ 4/5; 0/5 "fireflies / magic" (FX-4).
4. Engine image: KF1 A from the engine passes C-6 (walk into the pool moves the wall ≤ 0.02 L; ≤ 0.2 % clipped).
5. The owner has heard the KF1 sketch and the chime and given a verdict line each (S-11).
6. The music licence verdict is written; the maquette zip opened on the owner's PC (T-4).
7. The household count is chosen (owner's yes/no on the recommendation) and the beat board signed (N-1, G-13).

**Honest cost of wave 1:** ≈ 100 agent-hours (Q01 6, Q02 5, Q03 5, Q04 7, Q05 5, Q06 ph1 6, Q07 ph1 5, Q08 ph1 6,
Q10 12, Q11 11, Q12 10, Q13 18, Q14 3, Q15 1) plus 3–4 PC rounds (maquette zip, image stack, Lokum generation, KF1
engine frame if not done). With the render queue it is three to four nights, not one. The owner's time: about 30
minutes in total (open a zip, listen twice, answer the card).

## Wave 2 — the golden slice (≈ 2–3 weeks; ends in 90–120 s the owner plays)

One evening lane in the KF1 street, finished in every discipline at once, packaged, played on the owner's PC, then
frozen as the reference (AD-53). Everything in this wave is a layer of that minute.

| Track | Packages (rank) | Runs |
|---|---|---|
| Body | Q08 phase 2 lale-body (locomotion), core-motion-runtime (18), Q07 phase 2 (Lokum gait), Q06 phase 2 (karaltı motion and lift in previz) | anim renders: one slot |
| Engine | wired-shell + render-interp (19), figure-component (24), character-profile-gates (20), flame-engine (21), engine-parity (23), solid-sets (35) | build slot + PC rounds (≈ 8–10) |
| Feel | Q09 evening-lane (greybox lane → owner zip → tuning panel), Q05 follow-camera-v2 in the lab, tonal-gain-table (32), dead-time-meter (41) | build slot |
| Sound | fire-iron-bells + motion-events (22), body-foley (27), first street beds of town-clock-ambience (28) | light CPU |
| Picture | evening-fx (26), seam-look (33), hour-band-access (25), shading-standard (31), dark-room-and-video (34), night-affordances start (54) | second render slot |
| Words and process | nar-glossary-style (37), faith-and-mourning (38), story-tests (39), playtest-programme phase 0 (40), scene-and-shot-signoff (36), input (29), saves (30), noon-and-midnight decision (42), no-single-point (43), grandfather-traces (44), AD-29 purge if not done | desk |

**The owner will:** hold a greybox evening lane in his hands in the first week (Q09: "kroki", five scores), then the
golden slice: Lale running, bouncing and striking under the real camera, her flame on the pole, iron answering in
tune with the rumble, one karaltı lifted, the street's sound, a fade in from a menu and out.

**Gate:** the owner and two strangers watch and play the golden slice and nobody says "unfinished"; every meter's
values on it are written into the judge kit as pass marks; Q09's owner scores ≥ 7 on fun and control; 0 hitches
> 25 ms on the owner's PC after warm-up; the slice's shot cards are green on the engine capture.

**Honest cost:** ≈ 130 agent-hours and 8–10 PC rounds; the PC rounds, not the agents, set the pace.

## Wave 3 — the vertical slice: one morning, one evening, one seam, two households (≈ 5–6 weeks; M3)

From the golden slice outward: the first household and its morning, the first reunion directed (reunion-grammar),
the first hour scripted and tested on humans (first-hour, teach-before-test, hint-ladder), the finale built right
after (finale-build), the town's materials, wear, signs, light plots, workshop, cast and acting, the notebook
rewritten for one town and locked before voice, the options and first run, the interface over the real picture,
and the first friend's PC (reaches-a-friend). Ranks 45–96 run here, at most eight at a time, ordered by rank.

**The owner will:** play a 30–40 minute stretch: arrival, a morning puzzle, an evening, a reunion; walk into the
workshop; hear the town tell the hour; send the zip to one friend and forward their sentence.

**Gate:** QUALITY_BAR §10 T-1…T-3 on the owner's PC and T-2 on a modest machine or stand-in; a friend plays the zip
without help; 5 new humans play the first hour and meet U-1's measures; the first standing cut review is logged.

**Honest cost:** ≈ 250 agent-hours and ≈ 15 PC rounds. This is where the household count (Q12) decides the size of
everything after.

## Later — content complete, stranger demo, version 1 (M4–M6)

The remaining households at the chosen count; voice casting and recording after text lock; the score recorded; the
identity set made from the golden slice and the vertical slice (marks, menu scene, key art and posters, capture,
screenshots, trailer, store, demo, credits and shipping words); polish ≥ 25 % of the schedule; photo mode, HDR,
streaming and pipeline scale only if measured need appears. Dates are kept in `docs/PLAN.md` (Q11 writes it from
technology-production §5, with the household count from Q12).

---

## Q08 open rows (copied by the director from `docs/design/ANIMATION_BIBLE.md` §10, 2026-11-28)

| Fault (PC round 11 / judge kit `motion`, keyed test sequence) | Today | Bar | What fixes it |
|---|---|---|---|
| the pole pops shortly after the walk starts | walk-start transition contact 277.1 mm (right foot, 0.89 s) | ≤ 15 mm | the `start` clip (ACTION 9.1) and the trail carry (`run_trail`): the pole carried low behind |
| the strike's wind-up arrives in 2–3 frames | pop at the clip change 405.4 mm (left hand into the overhead strike, 6.28 s); tips 89.0 mm | ≤ 15 mm body, ≤ 40 mm tips | `sweep` with a held gather (≥ 4 frames at 60 Hz) and an inertial transition (M-3) |
| the walk loop drifts | 14.2 mm (left foot) | ≤ 5 mm | `walk` re-keyed in part C |
| the coat is black and glossy in the engine | engine only | mid-tone L 0.25–0.30, roughness ≥ 0.8 | the new figure's material (the springs PC brief's step 1 is the experiment) |
| frame-rate parity of the springs (M-5) | 3.1° / 1.87° / 1.68° at 30 / 60 / 144 fps | ≤ 1° | R8 re-tuned; a parity meter in the judge kit first (DIRECTOR_NOTES §23, D-5) |
| the fall shows no lift of hair and hem; the turn's hem overshoots into a flat disc | strangers, round 2 (3 of 5 and 5 of 5) | the same blind rule, fresh viewers | on the NEW coat, not the old one (DIRECTOR_NOTES §23) |

---

## What I could not check

- I did not run any tool or listen to any sound. I looked at `previews/kf1/KF1_A.jpg`, `KF1_B.jpg`, the UI contact
  sheet and the eight Lale candidates; they agree with the audits (A: empty dark lower band, motes as pinpoints,
  Lale a hatted silhouette; B: one blue, box town, centred tower; UI: storybook skyline and journey chapters;
  candidates: naturalistic, A-pose, not for showing). I did not open the motion test film or the PC captures.
- The Saatli synthesis (`SAATLI.md`, `HOUSEHOLDS`, `STORY_V3`) is not on disk; rows that need it are marked.
- Costs of merged rows are my re-estimates; agent-hours to quota is an estimate, not a measurement.
- Which running workflows will finish tonight is unknown; wave 1's shifts B and C start on their completion.

## Feel lab: readability rows for phase C (from PC round B, 2026-11-28; DIRECTOR_NOTES §27)

| Row | Seen | Wanted |
|---|---|---|
| Bells | both bells read as dark boxes on gallows at 21 m | a bell's silhouette (a flared mouth, a clapper) |
| Post 5's sun | the small rose-gold sun over the morning-only lamp cannot be made out at 21 m | seen before the strike (size or glow), or the refusal teaches nothing |
| Pigeon | a dark lump on the floor | a pale breast, a head that moves: the check-swing's cause must be seen |
| Crowns | taken for decoration by a fresh eye | a crown that can be planted on looks like a seat |
| Unlit lamps at dusk | only the lit lamp is found at once | a glint on unlit glass (the street's rule too) |

## Feel lab pass S: what the stone cards do not do yet (brief feel_lab_passS_strip_stone.md, 2026-11-29)

| Row | Seen | Wanted |
|---|---|---|
| Tops as cards | the lane's tops, steps and ledge are still one tinted cube each (cards stand upright) | cards that lie flat: the tops painted as cobbles and the kerb's worn upper face |
| Light on the wall | the stone cards carry their own dusk light and take neither the lab's lamps nor her shadow | the lamps' pools on the wall and on the wet lane |
| Foreground | nothing between the camera and the lane | an out-of-focus layer at the frame's lower edge (railings, plants, a chain) |
| The cut's sides | the side faces of the blocks at the cut in the lane (x 51.4, 52.4) stay flat dark | stone there too (a card cannot turn; needs a side card or a real mesh) |
| The street's middle | a pale cloudy wall in the middle of the street's own picture | street round 4 |

## Feel lab pass M: what the breath does not have yet (brief feel_lab_passM_breath.md, 2026-11-29; DIRECTOR_NOTES §50)

| Row | Seen | Wanted |
|---|---|---|
| The strip's east end | the vault gap (x 93 to 103) stands on bare boxes; the street's picture ends at x 92 and the far card's flat pink band shows; the end wall's stone card was moved by hand | pass S stage 2, first item: the wall picture to the new end, the house row closed, no flat band in any frame |
| A hit as a picture | a strike answers with hit-stop, rumble and sound; on the thing struck almost nothing is seen | pass N: each kind of point answers visibly; a hit reads with the sound off |
| The breath's sound | the iron-phrase notes of ACTION A7.8 were not made | every struck thing a note of one phrase per breath, the phrase closing at the exhale (`pipeline/audio/synth`) |
| Pops | single-step jumps of her parts in every record (99 in the showpiece, the largest 1.15 m) | pass N: none over 6 cm, held by a test |
| Not in the lab | sockets, awning arms, hush volumes, "his round", the hook (ACTION's later sections) | their own passes after the owner has played the breath |
| Motion for the owner's eyes | only strips of stills exist outside the build; the PC has no screen recorder | short clips drawn from the lab's own frame dumps, or a recorder he agrees to |
| The camera in a breath | the dolly and the apex rise exist but no viewer has judged them (the strips keep the camera still) | judged in the engine, PC round M |

## Feel lab pass N: what a hit does not have yet (brief feel_lab_passN_hit_and_flow.md, 2026-11-29; DIRECTOR_NOTES §52)

| Row | Seen | Wanted |
|---|---|---|
| Her body in a hit | the jump's tuck with one arm solved to the point; offsets over it that nobody sees | pass O: the strike authored in keys (snap, contact, recoil, carry); the recoil of one hit is the wind-up of the next |
| The struck thing's timing | the lantern starts to swing after the freeze and the aimed beat | pass O: its far swing within four steps of the contact |
| The first strike's meaning | a flash on the glass; nothing says that the pole took the lamp's hour | pass O: a tongue of the lamp's flame runs out along the pole and stays at its tip in that hour's colour |
| The landing that ends a breath | pass M's heap with a hand down (put back at the merge); the exhale's low glows are faint and beaded | pass O: the catch on one knee with the pole planted, a wave of light along the lane, the rise |
| The ribbon's length | ends at 2.5 m (link 8); from 8 to 16 only its strands change | pass O: grows visibly to link 16 within 256 glows |
| Hang or bounce after a hit in the air | a hang (the link lifts her 0.11 m); a tap jump's strike hovers a quarter second | the owner's hand decides, by a blind choice on two keys, after he has played the breath |
| Posts and bollards when struck | statics: they cannot shake; a cap's flash and a dust ring stand in | stage 2b (the iron): struck iron as moving parts with a shudder |
| Long low light on stone | glow quads are square and face the camera: a pool is a dome, a streak is a row of beads | a quad with its own width and height (one number more per glow in the shell), weighed at stage 2b |
| Pops | not zero: legs, the spine at a sweep's contact, cloth (the showpiece's largest 0.51 m) | pass O lowers the ceilings; the snap's own steps are exempt by rule |
| The engine's look of a hit | never seen: rings, tails, strands, the gain | PC round N (`docs/handoff/briefs/feel_lab_pc_roundN.md`) |
| Marks at the keys of a hit | the showpiece's marks stand on events, not on a hit's contact, recoil or landing pictures | marks added with pass O's record so the engine's stills show the same moments as the close strips |


## The east end after stage 2a (2026-11-29; `DIRECTOR_NOTES.md` §56)

| What the best game of this kind would have | State | Next |
|---|---|---|
| The valley behind the gap as a painting: terraces, olive and cypress rows, haze in layers, a lit sky | a smooth rendered plain, "from another game" | a painter's pass on the view card, in the hand of the facades |
| The cypress with tone and a rim of the last light | a black cut-out | with the view's pass |
| No black hole between the townhouse and the tower house | a void with a pole | a readable wall or stair there, with the view's pass |
| The wall, the lane's top, the raised blocks and the gate pier as stone that is there | pictures of code-built stone on boxes | generated geometry under real light (stage 2 of the play line) |
| Sparks as streaks | two discs per spark: dots | an angle on the shell's glow quad |

## What the owner's first evening with the kit build showed (2026-11-29)

| What the best game of this kind would have | State | Next |
|---|---|---|
| A refusal that teaches at once: the lamp that takes only a morning flame says why the moment it turns a flame away | the owner: "whatever I did, one lamp did not light"; the hint comes only after 60 s beside the lamp (`lab_goal_hint_steps`), and the dead end (the morning flame overwritten) only says "E: again" after the same wait | a small pass: on a refused strike the hint shows at once for a few seconds; the moment the last flame of a needed hour is overwritten the game says so; the lamp that holds the needed hour is marked for her eye (its hour's colour on its shaft, as the refusing lamp wears its own) |
| One layout a newcomer finds unaided: one hand on W A S D, the other on the mouse | being built (`docs/handoff/briefs/keys_defaults.md`) | the next zip |
| An engine-common name at file scope in the shell is caught before the PC builds | `SunturnBody.cpp`'s `Map` broke the unity build (C4459) | a lint rule and a selftest mutation |

## What PC round Body showed (2026-11-29; `DIRECTOR_NOTES.md` §64)

| What the best game of this kind would have | State | Next |
|---|---|---|
| A heroine who reads at the game's size in every light: a rim, a fill, her own flame | her coat reads 21.7 beside a lit lane at 69.6: a dark green shape with a lit face | her own light on her lighting channel (a cool rim, a warm fill, the staff's flame); measure: the coat at six tenths of the lane or more, the rim brighter than the fill |
| Brass that is brass | the FBX road gives the legacy Phong parent, no roughness/metal picture: the shoulder plate is dull grey-green | her material built by the setup from our lit parent with her three pictures |
| A coat without holes | a dark slit in the skirt at the vault and the contact, in Blender too | the skirt chains' weights (`pipeline/body/rig_extras.py`) |
| A landing judged in motion | one held still, which differs from its draft (a deep kneel against a long lunge) | the PC brief asks for a burst of five steps at the landing |
| A pack check that can be believed | `SunturnCookCheck.txt` names all 408 paths missing in a build with no loose cooked files | the check reads the container listing (`UnrealPak -List`) |
| The packaged exe started once before the owner starts it | not done: the screen was the owner's | the next round, when the screen is free |

## The item system (2026-11-29; `docs/design/ITEMS.md`, `DIRECTOR_NOTES.md` §65)

| What the best game of this kind would have | State | Next |
|---|---|---|
| A reason to light the next lamp beyond the lamp itself: something that grows | nothing: no embers, no cogs, no staff steps | phase I1 in the feel lab |
| Powers that change how a street is played without making it play itself | designed with guards (passing flame, the all-hours match, the winding stem) | I1 builds four; a reviewer plays the lab with each and reports what it breaks |
| Growth seen on her: the staff's nine parts, the wardrobe | designed; the staff and four more figures exist as generated pieces | I2, after I1 is in the owner's hand |
| A book that is the only screen, in her grandfather's hand | designed; in I1 a plain page of text | I2 |
| What she owns is kept between sittings | no saving in the lab | I3 |
| The chapters' keys under the one-hand rule | the lab takes Tab (the book), Q (the wick) and E (the match); in the chapters those are the astrolabe, Lokum's call and the hands (`ACTION.md` §2.2) | when the chapters take the layout: the book on Tab everywhere, the astrolabe and Lokum's call re-homed under the left hand |

## The rework's phase 1: what the lab's figure does not do yet at the new speeds (2026-12-01; `docs/handoff/reports/phase1__final.md`)

| What the best game of this kind would have | State | Next |
|---|---|---|
| A turn at 6 m/s that reads as a turn: the body is round in 4 steps and crosses 0.6 m in what was pass L2's square beat | the brake and the drive are drawn; the post (the pole dug in at her side) is switched off, both feet are down wide only as she comes round | the animation pass: a turn about a pole planted where she will be, or a skid-turn, judged by the blind jury |
| No single-step pops in the new records | A 28 / 5, B 37 / 8, the goal 4 / 0, the showpiece 17 / 9 (body / cloth); worst: a chained plant's latch throws her right hand 1.10 m (B 3290), the tap's mantle her right foot 0.40 m (A 2697) | taken out one by one; `pops_ceiling.awk` only comes down |
| The new verbs posed with care (ruling 31): dash, hurt, focus kneel, light-out kneel, up-slash, pogo, combos, wave, parry | the dash has a first procedural pose (low and long, the pole trailing); the others have none in the lab yet | each verb's pose kind as it is built; the animation pass with the blind jury polishes them |

## The rework's effects and props (2026-12-01; `docs/handoff/reports/fx__final.md`)

| What the best game of this kind would have | State | Next |
|---|---|---|
| Light that reads as light: a slash, a crescent, a ring that glow and never look like solid objects | opaque emissive meshes (the asset contract's rule); their dim parts can read as a shape against a bright backdrop; the sun crescent still reads a little like a solid gold moon | an additive or translucent emissive material chosen by the shell for the `combatfx` set, verified in the engine's frame on the PC |
| A slash whose head is a true crescent close up | a slight hook at its head at 1.75 m radius | try a 1.15 m radius once the engine shows it at the 19 m camera |
| Brightness judged where it is seen | the emissive strengths are guesses from Blender previews | the PC round's stills of a fight at night and at noon |
| Dust and smoke that move like dust and smoke | stylised meshes (a billow of lumps, twisted bands) | the engine's particles where the shell can drive them from the portable view, or flipbook cards |
| Every object a generated piece (`DIRECTOR_NOTES.md` §54) | the eight props and three solid projectiles are code-built stand-ins, marked `"standin": true` | a generated round with the owner's word |
| Creature parts that never show a gap | the splitter's cut edges are open; a part turned far shows a hole; the specs are untested on the four real creatures | the PC's fit pictures, then caps on the cuts if the engine shows holes |
| The kit's own tests all green | `pipeline/tests/test_cozykit.py`: 4 red since before the fx pass (the self-test's probe category exists in two profiles only; the catalogue fragment is stale); not in the gate | refresh the fragment, give the probe category to every profile, then add the file to the gate |

## The rework's shell, integration engineer C (2026-12-02; `docs/handoff/reports/integration__final.md`)

| What the best game of this kind would have | State | Next |
|---|---|---|
| A fight heard as well as seen: her steps and landings, the body's cloth and leather, the crow's caw, a struck bell and the bell's theme, a crate splitting, keeper I's toll, a music theme | the shell maps every cue to a sound that exists (`audio_manifest.json` active and held only; ruling 32 unwired the retired ones and the music beds); none of these has a sound of its own: a crate breaks with a pottery clink, keeper I's toll is the clock's tock pitched more than an octave down, the dungeon's Memory Bell is Lokum's small bell an octave down, and steps, landings and the crow have nothing | a sound generation round with the owner's word (his credits): footsteps on stone and wood, two landings, cloth and leather, a crow, a temple bell struck and its theme, a wood crate, a deep toll, the music theme |
| Player text in the two alphabets only (ruling 36) | the shell's own strings are checked (`uht_lint` "glyph", self-test case); the data is not: the curly apostrophe U+2019 is in `probe_chapter2..5.json` (seams, the townsperson, subtitles), `probe_feel.json` `chapter_subtitle_en` ("Grandfather's") and `probe_combat_lab.json` `seams[0].title` ("The Clockmaker's House") | the content pass and `tools/levels` write a plain `'` (or the reader maps U+2019 to it); a data check beside `uht_lint` |
| A creature's flash proved in the engine (ruling 30) | the setup gives every part's opaque slot an emissive add at import (`EmissiveFactor` black, `EmissiveTexture` white where the instance has it; the texture parameter's name is UNSURE) and the shell drives it per slot; nothing of it has run in the engine | PC round 1 (`docs/handoff/briefs/rework_pc_round1.md` sections 2 and 6): the 17 `foes emissive add` lines, the `part look` lines and the slash still |
| A memory dungeon's door told from the small room's in the street | the dungeon's house (from `seams[].dungeon`, any house) is drawn parted without the small room's bell and relic; the street's E pill says "Zaman Dikişinden Gir"; nothing else marks it | a door piece of its own for the dungeon's house (a generated piece) once the dungeons have their art |
| The editor setup run safely by anyone | a full run no longer drops, moves or replaces what other tools made (`docs/SETUP_SCRIPT.md`); the round tools (`use_hero_buildings.py`, `use_npcs.py`) still restore what older runs undid | fold the round tools' imports (townspeople, hero buildings, the chapter scenery and cards of `.render-scratch`) into the setup's own sets, so one run owns every entry |

## The rework's generation round A, the Linux side (2026-12-02; `docs/handoff/reports/genprep__final.md`)

| What the best game of this kind would have | State | Next |
|---|---|---|
| Water that reads as water in chapter I's harbour inlet (a surface, not an object: the plan's section 10) | the shell draws no water surface; the inlet's stand-in slab stays (the description's rule keeps it, `keep_standin`) and the generated quay walls stand behind it | a water material plane drawn by the shell (like the sky), then the slab's rule loses `keep_standin` |
| Rusted teeth on the sea wall (the plan: copies of the gear on edge, sunk, with a rust tint) | the builder stands the generated gear on its edge and sinks it (`fit: edge`); a static's tint does not reach a generated piece's own material, and the cut step has no tinted copy yet | a slice with a `grade` (cozykit `prep.grade` exists) written as its own piece (`pk_prop_gear_platform_rust`), named by the rule |
| Tiles that never read as tiles (the workshop's 13 x 5 wall, its floor, its benches) | alternate copies are mirrored (negative x scale); a mirrored instance in an instanced static mesh is unverified in this project's engine | round A's stills (`genA_workshop_*`); inside-out copies: the rules' `"mirror"` off, or a second variant piece (one call) |
| Arches whose openings match the way she runs under them (the alley's 2.2 m, the sea wall's 1.62 m) | the arcade is fitted by its length and a fixed scale; its opening's height is the generator's | round A's stills; then a fit by the opening (a measured soffit height in the intent, the rule scaling to it) |
| Street lamps that hang from something | a pogo bulb's chain ends in the air on the street (the workshop's hang under the beams) | a hook or a bracket piece over the street's bulbs (a generated piece; the view hangs it at the bulb's origin) |

## The repair after the integration's Unreal review (2026-12-02; `docs/handoff/reports/integration__final.md`, "Repair after review")

| What the best game of this kind would have | State | Next |
|---|---|---|
| A memory dungeon that is its own place (design 10: its own light, dark gold, clockwork, the house's memory) | the shell eases into `Content/Sunturn/Data/region_looks.json`'s "memory" look at the door (no sun, no sky, no moon key, the street's cards hidden, a dark gold haze and grade, the street's sound beds faded out); the numbers are first guesses, never seen in the engine; with a black sky the engine's sky light captures almost nothing, so the ambience is the haze, her light and the lamps' | PC round 1's `verify_memory_dungeon.png` and the helper's words, then the numbers tuned in that one file; a per-chapter look only if the five dungeons ask for it |
| A dungeon heard as its own place: a clockwork bed, the house's memory in sound | the street's beds fade out inside; nothing plays in their place but her lantern and the fight | a sound generation round with the owner's word: a clockwork room tone, one per house's memory if it earns it |
| Niches and cracked floors that are pieces of their country (a carved tuff niche, a temple's cracked paving) | the view draws a niche's breakable and a cracked floor's slab at their boxes (`pk_prop_niche`, `pk_prop_cracked_slab`, or a piece the breakable's data names with `"asset"`); none exists yet: grey stand-in boxes | generated pieces with the owner's word (a niche cover and a slab per country, named by `tools/levels` through `"asset"`) |
| Kyoto's gallery gate answering Yanki Kesmesi itself | the loop has the echo-struck gong (`combat.buttons[].echo`: her echo presses it for good, never Lokum's shell); the gong is not drawn (buttons have no view yet) and III's gate is still a door by ability | `tools/levels` (content pass): the gate names `gallery_gong`; a gong piece and its view (a button part beside the plate's) |
| A pause screen that lists the abilities she owns | the help strip teaches the slam, the echo, the slow parry and the seal where a chapter's `"teach"` rows ask (keys `slam`, `echo`, `slow`, `seal`), while she owns them; the pause screen's full list (`play_help_lines`) is design 2's fixed verbs only | the pause list from the gear: one line per owned ability (the slam, the echo, the slow parry, the seal) |
| IV's hour gate answering 05:17 Ağır Çekim itself (stage 2b's request 1: a wheel the slow makes passable) | the slow parry slows foes, projectiles and the keeper only (the fight's world at 30 %); the moving platforms keep their own clock; IV's hour gate is a door that opens for good once she owns the ability | a rule first (the design's: what the slow reaches; a platform clock the slow divides, recorded), then the gate in the data and the bot (content pass); every record whose slow meets a moving platform is made again (a change of the fight's rules) |
| A burner that can burn under II's warm column (stage 2b's request 4) | the loop has hazards (`combat.hazards`: I's arcade teeth, II's rock vent) and the bot passes those; II's burner grate under the column is decoration | the content pass puts a hazard under the column and teaches the bot to ride over it (II's record made again); a help line for a danger would be a new kind of line (the strip teaches verbs): the director's call |
| Swinging platforms that read as pendulums and bells (III's bell, IV's pendulum) | the view hangs each arc platform on a rod from its pivot (`pk_prop_pendulum_rod`, a grey stand-in box until its piece exists; stage 2b's request 2) | a rod and a bob per country (a bell rope, the clock's pendulum rod) as generated pieces, named per chapter if one rod does not suit both |
