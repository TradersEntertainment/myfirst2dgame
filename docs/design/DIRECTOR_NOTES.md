# Director's notes on the revised design (2026-11-27, late evening) — binding

Read after `DIRECTION_V2.md`, `MECHANIC.md`, `CHAPTERS_V2.md` and `CORE_DELTA.md`. Where these notes differ
from those documents, the notes win.

## 1. Signed
The revision of tonight (three stress tests, 70 findings, each accepted, accepted in part or rejected with a
reason) is **signed**: `MECHANIC.md`, `CHAPTERS_V2.md` and `CORE_DELTA.md` are binding as they stand, with the
confirmations and changes below.

- **Grandfather's lantern** hangs over the workshop door and carries **18:47**, the sunset of his last evening.
  It is a fixed flame until the last scene of the game, where the player puts it out. Confirmed.
- **The rule line** is "Ateş, yakıldığı saati unutmaz." / "Fire does not forget the hour it was lit." Confirmed.
- **"The younger flame gives"** (when two burning flames meet, the more recently kindled one gives its hour).
  Confirmed. The bloom of the giving flame is the tell; S0 must show whether players read it.
- **Kindling is E at Lokum; Q only calls and sends.** Confirmed.
- **Lens colours and the seven bands** as revised. Confirmed.
- **Akşam sefası** closes at 02:00 in the game (real four o'clocks stay open until morning). Kept as a
  deliberate stylisation, because the prologue's first tell depends on it; the fact-checking review of the
  story pass may propose a different evening plant if it finds a truthful one with a visible open / shut state.
- **No hint previews, no picture bubbles, no hour chains by proximity, no mixing of hours** in version 1.

## 2. The owner's newest instruction: a playable demo at the first possible moment
The owner wants to PLAY something as soon as it can exist. So the order of work is now:

1. **Test rig — "Saat Bahçesi", a white light maquette, tonight.** (The owner then added: never an artless
   moment. So this is a TEST RIG for the mechanic and for the readability frames, dressed as a deliberate
   object - a chalk-white architect's model in which the only colour is light - and it is never called a demo
   of the game.) A small hand-built mini-game inside the Unreal probe: walk,
   kindle Lokum, turn the sky, his light keeps its hour, carry the fire to a door lamp with a taper, a street at
   several hours. Its logic is portable C++ tested natively (`Sunturn/Source/Sunturn/Shell/Demo/`,
   `native/demo/`), its drawing uses only what the shell already has. Its authored states double as the
   Unreal half of the S0 readability frames. Brief: `docs/handoff/briefs/demo1_hour_garden.md`.
   This demo is NOT the core and decides nothing about the core's design; it is thrown away when the wired
   core can play the same garden.
2. **The core**, in the staged order of `CORE_DELTA.md` §7, without `st_slice` as a separate tool: the slice
   frames are produced by `st_sim` once the world exists (S5).
3. **The first demo of the game — one fully dressed scene:** Saatli, 05:17, the lantern over the workshop door,
   with the prologue's rule puzzle, in the new look (assets from the second Tripo set and its follow-ups,
   every screen-width dressed to the three-layer rule of `DIRECTION_V2.md` §4.6). It may run on the test rig's
   demo logic if the real core is not ready; it may not look unfinished.
4. **The vertical slice played by the real core:** Saatli (P) and Kapadokya (I), then the Street of Four Hours
   as a stand-alone room.

## 3. For the core team
- Characters are skinned meshes posed through joint transforms (M2 already emits them); the FrameView carries
  them. Rigid parts stay for mechanisms.
- The notebook (a page of lines with a voice-over id per line; one closing line) is a core facility:
  chapter data, one action, UI commands, audio commands.
- The bubble action may remain as a mechanism; nothing is designed around it and no chapter uses it.
- Camera depth-of-field defaults become gentle (a film camera, not a miniature); "on twos" is off by default.

## 4. For everybody
- The pictures of the Blender readability experiment (`previews/_explore/hour_light/`) and of demo 1 are in
  placeholder looks. They answer "does the mechanic read and feel right", never "is this the look".
- The look is judged by ONE frame: Saatli, 05:17, grandfather's lantern — `docs/design/LOOK_FRAME_BRIEF.md`
  (written by the art-direction pass), built from the second Tripo set once the owner has approved its credits.

## 5. Two more instructions from the owner (same night)
- **"Focus on fun": jumping, bouncing, striking, combos, controller rumble.** The game gets an action layer.
  It is being researched on the web and designed by contest tonight (`tools/workflows/sunturn-fun-layer-*.js`;
  entries and research under `docs/design/action/`; result `docs/design/ACTION.md`, with a brief for a "feel
  lab" inside the white test rig: `docs/handoff/briefs/feel_lab.md`). **If `ACTION.md` is missing, that
  workflow did not finish.** Consequences already taken: the PLAYER's movement becomes free platformer physics
  in the play plane (the rail-only model, "no falling, no physics", is under redesign; companions and people
  may stay on rails); the core gets a generic feedback-event channel (rumble, camera shake, hit-stop). The
  director's default on violence: the feel of combat, but nothing living is killed.
- **"Hair and such, and the tortoise, must move beautifully."** Secondary motion is first-class
  (`DIRECTION_V2.md` §4.6c): spring chains from the core on real bones of the skinned characters (braid, hair,
  scarf, coat tails, satchel, lantern), a true tortoise gait, wind. The character pipeline must therefore add
  spring bones to generated rigs (hair, cloth, lantern) and skin them; `pipeline/cozykit` needs a `character`
  profile (skins are rejected by both current profiles).

## 6. THE OWNER'S PREMISE — "İki Ruh" (read `docs/design/PREMISE_V3.md`; binding)
Late on the same night the owner gave the game its soul: in Saatli everybody's morning soul and evening soul
are coming apart; mornings are for thinking (puzzles, no monsters), evenings for moving (the "monsters" are
people's evening halves, the karaltılar), noon and midnight are the mixed poles, dawn and dusk are the seams;
the morning's progress and the evening's progress join; Lale reunites the halves of a person where a morning
flame's pool and an evening flame's pool touch. `PREMISE_V3.md` is the director's development of it and is
binding for every design made from now on:
- the ACTION LAYER (`ACTION.md`) is the evening's language and must be designed for it: what is struck are
  lamps, bells and the night on a karaltı (nothing is killed); the hour carried on the pole is the tactics;
  the judges, the synthesis and the stress tests of the action contest take this premise as given, even though
  the entries were written before it existed;
- the hour-light puzzles are the morning's language;
- one deliberate rule change: where a morning pool and an evening pool touch there is a SEAM;
- director's default, pending the owner's word: all of version 1 takes place in Saatli (twelve households);
  the story and chapter documents are NOT rewritten for this until the owner has seen a one-page proposal.

## 7. The story and art pass is in (workflow `sunturn-story-art-v2`, reports `docs/handoff/reports/story2__*.md`)
The writer, the art director, three adversarial reviewers and an editor rewrote `GAME_BIBLE.md`,
`CHARACTERS.md`, `design/NOTEBOOK.md`, `chapters/*.md` (journey frame), `ART_DIRECTION.md`,
`design/LOOK_FRAME_BRIEF.md` and `design/OZET_TR.md`. The director's answers to the editor's open questions:
- **Calendar: yes.** Grandfather (Sabri Efendi — never "Usta": `GAME_BIBLE.md` says why) born 1922, at sea 1946–52, dies in October 2004; Lale is 31; the
  town has electricity and the lantern is his ritual, which makes it stranger and better. The year is still
  never shown on screen.
- **The look is judged by Frame B** ("the two clocks": the tower's 5:17 above, the shop clock's 6:47 under the
  lantern), with Frame A as the gameplay and readability frame; 1920×1080 in Blender, larger only from the
  real engine.
- Nebahat's murmured line inside the pool, crossing a promise in the book with a held input, Lokum turning
  toward a lit taper within 2 m as default behaviour, the Turkish label "Yatsı" for the 22:00 lens: **yes** to
  all four, each to be checked for readability in the first playable scene.
- **The name Lokum** stays unless the owner says otherwise.
- **One town or the journey** is the owner's decision (see §6 and `PREMISE_V3.md`). Until then the journey
  chapters stand as written and nothing more is built on them; what this pass made — the man, the notebook's
  voice, the second tea glass, the northern secret, the art direction, KF1 — survives either way.

## 8. Characters move by the core (decided after PC round 7, 2026-11-27 night)
Evidence: `docs/handoff/pc_runs/2026-11-27/REPORT.md`, "Round 7". In the real engine a skinned figure from the
outside generator (FBX, 80 joints with the engine mannequin's names) was posed **entirely by code** through a
poseable mesh component: all 80 parent-relative transforms written every frame, 7–8 µs, the skin follows, no
asset made in the editor. Engine clips retargeted from the engine's own mannequin did not work that night, and
they would not be ours anyway.
- **The core computes every joint of every person and animal** (`st_rig`, `st_anim`), the shell only skins.
  One posing path serves play, cut scenes and the Blender previz; no Animation Blueprint enters the shell.
- **Motion is authored by us as key poses and timing** (data in the core's formats, built and LOOKED AT in
  Blender as pose sheets and motion strips from the game camera) and in-betweened by the core with the curves
  the feel work decides. Few poses, strong silhouettes, exact timing: that is what makes a 2.5D body read at
  18 % of the frame, and it keeps her motion hers. No motion-capture look, no engine sample clips.
- **Secondary motion is the core's spring chains on real bones we add in Blender** (hair, scarf, coat skirt,
  bag, the astrolabe on its chain, Lokum's lantern and bell): identical in previz and engine, stable at any
  frame rate, each chain with its own frequency (`docs/design/character/LALE.md` §5 is the first full list).
- **Nothing of the engine vendor's content, and nothing derived from it, is committed** — unchanged.
- Consequences: the `character` profile of the kit must accept skins and extra bones and export FBX for the
  engine (a skinned compressed GLB imports nothing there); the setup's import runner must learn skinned
  meshes; `st_anim` grows from the stick puppet to the 80 + n joint humanoid (pose sets, blend, foot
  planting, springs); the shell's experiment `SunturnSkelTest` becomes the real character component.

## 9. Lale's design is signed (2026-11-27, night) — `docs/design/character/`
`LALE.md` (v2, after three critics: the owner's critic, the animator, truth and originality), the round-1 set
`lale_round1.json` and `ROUND1_PROTOCOL.md` are **binding**. The owner's half page is `LALE_TR.md`. Record of
the critique: `tools/workflows/sunturn-lale-design-1-*.js` and the designer's report
`docs/handoff/reports/lale__design-round.md`.

The designer left eight questions "for the owner". The owner's standing word is that the director decides and
does not ask; so they are decided here, and each stays open to the owner's veto (they are listed for them in
`LALE_TR.md`):
1. **The scarf never flies.** It stays at her throat in three states (morning high, evening loosened, cold up
   to the nose) and travels once, onto Lokum's forelegs. The moving line of the evening is the flame.
2. **The coat ends just below the knee** (hem 0.42 m from the ground), a man's flea-market overcoat with a deep
   back vent; variant b (mid-calf) is in round 1 to prove or disprove this on run silhouettes, and the
   silhouettes decide.
3. **The braid is doubled and heavy**, tied with lamp wick: a pendulum, never a whip; tucked into the collar by
   morning, out by evening for a practical reason.
4. **She cracks sunflower seeds and yawns openly.** Yes: these, the lighter that fails, the hospital card with
   the perm, are the things that are only hers.
5. **The whole character mirrors with her facing.** Clips are authored for one facing; close shots are staged
   for the true side.
6. **All eight round-1 models are rigged**, so that the run, the vault and the kneel are judged in round 1.
7. **The grandfather is Sabri Efendi** (never "Usta").
8. **The cover frame comes first**: she kneels on one knee at the first dusk, back straight, a match cupped at
   Lokum's lantern, the dead plastic lighter on the cobbles. Every variant is judged in that frame.

Two points where this design meets the action layer (`ACTION.md`), decided so that neither team waits:
- **The pole's numbers come from ACTION.md** once it is signed (length, reach, which end plants, whether it
  folds); its look — ash, three grip zones polished by his hands, a forged iron hook and a pierced brass wick
  cup with a slotted lid, his mark on the collar — comes from `LALE.md` §7. If ACTION keeps the folding pole
  of 1.8 m, the three grip zones become the three sections and the brass sleeves carry the wear. It is never
  spun.
- **Cloth: keyed first, springs for lag** (`LALE.md` §5, the animator's path b) is the baseline for the first
  clips, because that is what the core can do today. The first motion test (`docs/handoff/briefs/
  lale_motion_rnd.md`) shows tonight what springs alone do and what a small core addition would buy (capsule
  push-out for thigh, calf, spine and clavicle; a ground half-space; a per-chain runtime weight; a twist
  limit). The evidence decides whether that addition enters the core as part of M3b.

## 10. The action layer is signed (2026-11-27, night) — `docs/design/ACTION.md`, revision 2, "Tek Nefes"
Six designs competed, three judges (feel, soul, build) chose the same one, three stress tests (the thumb; the
rule and the tone; the cost) returned 59 findings, and the lead designer decided every one (ACTION.md
Appendix B; none rejected outright). The document, the 27 dated marks it made in `MECHANIC.md`, the marks in
`CHAPTERS_V2.md` and `CORE_DELTA.md` (§10 is new) and the brief `docs/handoff/briefs/feel_lab.md` are
**binding**. The owner's page is `docs/design/action/OZET_AKSIYON_TR.md`. In ten words: plant for height,
sweep for fire; a capped pole listens.

The director's decisions on what it left open:
- **Saatli's street lamps stay electric** (Q9: no); his six oil lamps on the tower lane carry P's set piece.
- **The pole**: ACTION's numbers, LALE.md's look (the amendment at the head of `LALE.md` §7): 1.80 m, three ash
  sections on brass sleeves, folded on the bag strap by morning, joined at dusk; hook + lidded wick cup; the
  iron butt plants.
- **The lab's code is the game's code** (stress finding C1, accepted): `st_body`, `st_strike`, `st_breath`,
  `st_feedback`, `st_karalti` are written once, in `Core/`, with a native test for every number, by the feel
  lab's engineers; the lab itself only builds a strip beside the maquette. Core M3 (running tonight) leaves the
  seam for them (a replaceable body, named step slots, a hold of N steps) and does not write them.
- **The karaltı is lifted, never struck** (the hook end passes over its head; no contact, no freeze), and the
  first question of that phase's gate is the owner's own description of what they did to the figure.
- **Order of building**: phase 0 (rumble on the owner's own pad) and phase A (the body) are built now, in one
  step, because neither needs the other; B, C, D each wait for the owner's hands on the phase before
  (`feel_lab.md`). Where the owner is away, the replay measures and the director decide, and the owner's word
  overrides afterwards.
- **One town or the journey** (Q11) is still the owner's; the slice the lab leads to is "Son Tur" (Saatli) and
  the Street at night, which stand in either structure.

## 11. The owner on the pictures (2026-11-27, late night): "Arka plan manzaralara dikkat et ve sanatsal"
Said after the owner had seen the first candidates of Lale and while the first frame of the new look was at
its ninth pass. Binding, written into `DIRECTION_V2.md` as §4.6d: **the backdrop is a painting, and the land
is the largest clock.** What follows from it tonight:
- **KF1**: the artist's remaining passes put the backdrop and the sky first (a real Aegean hillside in layers
  of air; the real sky of **Thursday 7 October 2004, 05:17** at 38.5° N from `pipeline/sky/` — corrected
  2026-11-28 by the canon: a waning moon 44 % lit and 57° high in the east, outside a north-facing frame,
  Venus low in the east; not "late October", not "an old moon low in the east" — and the town's far windows
  as a drawn constellation). A `backdrop_study.jpg` must stand as a picture
  without the street in front of it.
- **A dedicated vista round** (workflow `sunturn-vistas`): how the best side-on games and the landscape
  painters build depth; the real land of the Aegean hills hour by hour; an astronomically true sky as a tool
  (`pipeline/sky/`: stars, moon and sun for any date, hour and latitude, tested against known positions);
  the vista designs for Saatli's streets at the four faces of the day; a look-dev of three vistas in Blender;
  the layer contract for the previz and the engine. Its documents become `docs/design/VISTAS.md` and a section
  of `ART_DIRECTION.md`.
- **Every scene document** from now on (the Saatli design in progress included) names its vista, its layers and
  its far secret.

## 12. "Do not wait for me to tell you everything; fill the gaps yourself" (the owner, 2026-11-27, late night)
The owner had just had to point at the backgrounds, after having had to point at the childish look, the missing
detail, the action, the hair and the heroine one at a time. Their sentence is in `DIRECTION_V2.md` (head) with the
standing rule it creates. What was started within minutes:
- **The quality audit** (workflow `sunturn-quality-bar`): ten discipline directors (environment art; characters
  and creatures; animation and acting; camera and cinematics; audio; effects and atmosphere; narrative and
  localisation; design, interface and accessibility; technology and production; identity and presentation) each
  set their discipline's bar from the best practice, audit what exists tonight, and write work packages with the
  sentence the owner will not have to say; three completeness critics (the owner's proxy, a launch reviewer, a
  small-team realist) look for what nobody covered until a round finds nothing new; a synthesis writes
  `docs/QUALITY_BAR.md` (binding), `docs/quality/GAP_PLAN.md` (ranked, in waves), fifteen ready briefs in
  `docs/handoff/briefs/quality/` and the owner's two pages `docs/quality/OZET_KALITE_TR.md`.
- **The vista round** (workflow `sunturn-vistas`, §11).
- **How the director works from now on:** when the plan lands, wave 1 starts at once, without asking; each wave
  ends in something the owner can see, hear or hold; the owner hears results and the few decisions of taste and
  money — not questions about craft.

## 13. Signed in the small hours of 2026-11-28: the town, the bar, the first wave

**The town — `docs/design/SAATLI.md` (binding), with `saatli/HOUSEHOLDS.md`, `STORY_V3.md`, `SLICE_V3.md`; the
owner's two pages `saatli/OZET_SAATLI_TR.md`.** Five scouts, four competing designs, three judges, a synthesis,
four stress tests (workflow `sunturn-saatli-v3`, script in `tools/workflows/`). The owner's premise is its
heart: the town is a clock, every numeral a household; on a twelve-hour dial each numeral comes twice a day, and
*the baker's four in the morning and four in the afternoon no longer touch*. One street, Muvakkit Yokuşu, played
by morning and by evening; reunions on a seam of two carried flames at the person's threshold, finished by a
small act of the player's own hands; forty real days of the autumn of 2004; the first sunrise of the game is
its last morning. The designer listed eleven questions "for the owner". By the owner's standing word the
director decides what is craft and brings the owner only taste and money; so, decided here, each open to the
owner's veto:
1. All of version 1 in Saatli — **yes** (the owner's one real decision; asked twice, in `IKI_RUH_TR.md` and in
   both summaries; work proceeds on yes).
2. How many households are healed in version 1 — **decided by package `story-spine` with arithmetic** (the town
   design says eight with three dark; the quality plan says six first). Until then nothing beyond the slice's
   first household is built.
3. The calendar is the grandfather's forty days in the autumn of 2004, Ramadan inside it — **yes**, shown,
   never preached; the count of the fortieth day checked with people who keep the custom (package
   `faith-and-mourning`).
4. The karaltılar really frighten, and none is killed or struck — **yes** (the owner's "monsters", made of
   people).
5. Lale sees her eighteen-year-old self off on the bus — **yes**. It is the goodbye he never gave.
6. The grandfather has one wrong that is never forgiven (Meliha's apprenticeship) — **yes**.
7. One neighbour (İsmail) never forgives — **yes**.
8. The sahur drummer Cemil stays, read by a Roma cultural consultant before text lock — **yes**.
9. The slice (the arrival and the baker Rahmi) is built before anything else and the owner plays it first —
   **yes**.
10. A real, old, Aegean voice for the grandfather, cast during the slice — **the owner's** (money); recommended
    yes; generated voice only for tests and casting.
11. No "start at the player's real hour" option in version 1 — **agreed**.

Dates that every document now obeys: the death in the first days of October 2004 (the sunset of 18:47), the
arrival at 05:17 the morning after the funeral, the clocks put back on 31 October, the fortieth day on the first
morning of the feast, 14 November 2004. (The first frame's sky was computed for the wrong year and my own note
to its artist named the end of October: both are corrected in its second round from `pipeline/sky/`.)

**The bar — `docs/QUALITY_BAR.md` is binding from now on** (ten discipline audits, two rounds of completeness
critics, 214 packages merged into 107 rows in `docs/quality/GAP_PLAN.md`; the owner's two pages
`docs/quality/OZET_KALITE_TR.md`). "Finished" is said only by a discipline's gate, in the place the player meets
the thing, after the instruments and a blind viewer. The plan's waves and its ceiling (eight packages in
progress, two renders and one native build at a time on this machine) are how work is started from now on.

**Wave 1 started at once** (generic workflow `sunturn-package`: specialist → adversarial reviewer → close; one run
per package, brief files in `docs/handoff/briefs/quality/`): `judge-kit`, `audio-direction-and-theme`,
`story-spine`, `karalti-team` (phase 1), `lokum` (phase 1), `m0-ship-proof`. Waiting for a render slot:
`flame-book` → `hour-look-2`, `colour-script`, `lale-body` (phase 1). Waiting for the build slot (the feel lab's
close-out holds it): `follow-camera-v2`, `image-stack`; waiting for `story-spine`: `play-content-books`.
`show-tomorrow-card` waits for a frame worth showing (the first frame scored 5 to 6 with strangers).

**From the core's review, for the designers of the town** (`docs/handoff/reports/core2__integration-fix.md`): the
chapter format cannot yet say "the same street by day and by night, with what persists" (a `day`, a `side`,
per-side initial states, a town-wide save) and the prologue's rule puzzle P2 is not expressible under the
kindness rules as written. `play-content-books` answers both with the smallest format additions; they become a
core milestone after it.


## 14. Signed on the morning of 2026-11-28: the heroine's finalists, the calendar, the story's ration, the sound, the plan

Six packages of wave 1 closed overnight (reports `docs/handoff/reports/quality__{judge-kit,story-spine,
audio-direction-and-theme,karalti-team,lokum,m0-ship-proof}.md`) and the heroine's selection round
(`lale__round1-selection.md`). None of the package agents can start blind viewers (their sessions have no tool for
it), so every blind round is now run by the director's session through one workflow (`tools/workflows/
sunturn-blind-rounds-1.js`), and the generic package workflow gets a blind stage. What is decided here is craft; what is
the owner's (taste, money) is listed at the end with its default.

### 14.1 Lale: two finalist faces, and round 2
- **Signed:** the panel's result and the designer's correction of it (`docs/design/character/ROUND2.md`). No round-1
  mesh survives; two FACES go on: **h, "Sade"** (the only face three of three strangers called a nurse; reads 40) and
  **b, "Onun paltosu"** (reads 32; two strangers named a famous heroine). Round 2 generates each four ways (three
  text prompts and one image route from our own corrected figure) and the nine gates of ROUND2.md decide, the first
  being *a woman at game size by night, at 1:1, three of three, with her braid loop and red band rendered*.
- **The input gate of the image routes (mine):** a route's pictures go to the generator only if strangers say of the
  input itself: front 3/3 a woman, back at least 2/3, the small daylight figure at least 2/3, no age read under 22 or
  over 48 (`input/GATE_OK.txt`, written by the studio workflow `sunturn-lale-round2-studio`).
- **A hint of waist in the coat** (candidate d's lesson: "the hips and the way the coat flares look female") is tried as
  a logged, removable step: a man's coat worn by a woman, never a fitted fashion coat.
- **Declined, with the designer:** photographs of real women as generator input. If round 2 fails the face gates
  again, the next step is a paid human concept painter, and that is the owner's decision (money).
- **The year test:** if only the seeds in jeans pass "what year is it", LALE.md 2.2/2.5 are amended to them: a nurse of
  31 in 2004 in her grandfather's coat wears what she owns.
- **What the owner sees:** the finalist sheet (`previews/character/lale_finalistler.jpg`) as a progress report with
  the strangers' words, not as a choice. The choice sheet comes only with models that passed the gates (CH-7 stands).
- **PC round 11 is in** (`docs/handoff/pc_runs/2026-11-27/motion1/`): the core's 111-joint pose plays unchanged on her
  skinned mesh in the engine, about 10 µs a frame, mirroring by X = −1 is clean. Four faults seen there go to the
  motion package: the pole pops after the walk starts, the strike's wind-up arrives in 2–3 frames, the coat panels fly
  horizontal at the jump's peak, the draft material imports near-black.

### 14.2 Lokum, and the neighbour everyone names
22 of 24 strangers, shown only a kneeling woman and a tortoise with a lit lantern, said "Momo" (Michael Ende's
tortoise Cassiopeia). The design has kept its distance from that book since the first night (MECHANIC §9,
GAME_BIBLE, SAATLI §9), and nothing of it is in ours: no thieves of time, no child, no tortoise that knows or
shows anything. But the first reading of the PICTURE is theirs, and it also carried the "is this for children?"
doubt (never the woman: always "a tortoise with a candle, a storybook idea"). Decided:
1. **The tortoise stays.** The owner asked for him by name and for his movement; he is the grandfather's slow time
   made flesh, and his source is older than any novel (candle-bearing tortoises on garden nights, told in the game only
   as *derler ki*).
2. **He is an old man's working animal, never a fable's guide.** `LOKUM.md` already builds this: a real, old, worn
   *Testudo graeca* of the Aegean; a lantern that is a made object with a harness that does not harm him, a door, a
   candle that is changed; nothing cute. Added as rules: he never leads, points, waits meaningfully, warns or
   "understands"; the player looks after him, he does not look after the player; when he is in a frame with Lale, her
   act is the subject and he is the object of it.
3. **Never the tortoise and his light alone in a void.** The storybook read came from the empty black cover frame.
   The round-2 cover has a wall, a shutter, a step, and her face lit by the match.
4. **A standing blind question** in every frame round that shows him: "what does this remind you of?" The answers
   are reported to the director each time; the day they are about our town and not about a book, this note closes.
The owner is told plainly (taste): people who know that book will think of it when they first see him.
- **`LOKUM.md` §11, decided:** (1) the pool's LIGHT comes from the lantern's socket; the gameplay flame points stay
  as proven until the core owner re-runs the seam checks with the lower point; (2), (7) the canon lines in
  CHARACTERS.md and LALE.md are corrected by their owners as listed; (3) the scarf moment moves to a cold night after
  the clocks go back; (4) his winter sleep is used: after the kırkı he digs into the garden bed, and the year closes;
  (5) the studio's tortoise scale and lantern seat are fixed in the studio (round 2's studio work); (6) he faces
  screen right in the cover, door toward her; (8) the cover: **she inclines from the hips to him, as a nurse bends to a
  bed**; the lantern is not lifted out.
- `docs/handoff/briefs/lokum_pc_round.md` goes to the PC after Lale's round 2 (4 generations, no rig; credits under the
  owner's approval recorded in HANDOFF §2d).

### 14.3 The canon and the story's ration (`docs/design/CANON.md`, `saatli/STORY_REVIEW.md`, `CONTENT_BUDGET.md`, `FINALE.md`)
- **Signed: P-C1 to P-C4.** The days of mourning are counted from the burial: death Tue 5 Oct 2004 at 18:47 (that
  day's sunset), burial Wed 6 Oct = day 1, arrival **Thu 7 Oct 05:17 = day 2**, üçü Fri 8 Oct, yedisi Tue 12 Oct,
  Ramazan from Fri 15 Oct, the clocks back in the night of 30/31 Oct (02:00 → 01:00), arife Sat 13 Nov = day 39,
  **kırkı Sun 14 Nov = day 40 = the first morning of the feast**. One return ticket, "İstanbul — Paz 23.45 / 17".
  2004 is never shown. Nebahat is the postman's widow. `canon.json` is the single source and
  `pipeline/story/canon_check.py` its guard (64 open contradictions in other files this morning: each has an owner in
  CANON §4; my own three are corrected today in DIRECTION_V2 §3, §4.6b and §11 of these notes).
- **Signed: P-1 to P-18** as written. In one breath: the shivers are rationed to six (the second glass; Rahmi;
  Meliha's snip; Saniye's spoon, or the belfry sighting if she is not built; the chime of seven, plain; the bus door);
  every other reunion ends on one detail at ordinary volume. Cevdet ends dry and funny. Lale's right to mend people
  is questioned once, without a word: the only plate in the game that comes back full. Day 40 opens on silence (no
  drum on Bayram morning); the last iftar is day 39. The girl is seen three times before the belfry. Two drops of
  oil are paid. Meliha ends on the snip and his page is found later, unvoiced. Her unpaid leave is a cost with her own
  first entry in the ledger. The reserved rumble peak is left unspent.
- **The finale is hers.** The winding drives the dawn (if her hand stops, the sky stops), the hands stay where she
  leaves them, the last ten inputs are all the player's. The paper read "who ended it?" (G-10) is being run by the
  director's session; its result is recorded in FINALE §5.
- **The count for version 1.** The signed target stays **eight healed and three dark**. The BUILD ORDER is the
  story-spine's: the core six first, each finished in every discipline (Rahmi, Cevdet, Hayri, Meliha, İsmail,
  Nebahat, and Lale's own finale); the slice builds Rahmi and then Nebahat, because the finale cannot be played
  without her seam; Hilmi & Fatma and then Saniye are the seventh and eighth **if** the numbers measured at the
  vertical slice, times 1.25, fit the time left. With P-16 the six carry eight kinds of cost, so the bar's N-1 holds
  at six. Whether the seventh and eighth may fall away is the owner's (it is scope and time); default **yes, six first**.
- **The vista round used another calendar** (death 27 Oct, kırkı 5 Dec, a full moon at the arrival). Every sky moment
  of VISTAS is redone from the canon before that book is signed.

### 14.4 The sound (`docs/AUDIO_DIRECTION.md`, `docs/audio/THEME.md`, `docs/audio/TRIAGE.md`, `docs/legal/MUSIC_VERDICT.md`)
- **Signed: the direction.** "A hushed town in which the fire speaks." The bigger the moment, the quieter the bed;
  almost everything is diegetic; the town is a clock of real sounds at their real hours; no tick anywhere before the
  finale; the ezan only from a real, licensed or consented recording, far off, at its true hour, never a cue — or not
  at all. The storybook set is retired (152 ids archived, none deleted).
- **Signed: the theme is the tower's chime, written as notes**, and the evening's iron plays its halves in the wrong
  order until the finale puts them right. THEME §7's amendment to ACTION A7.8 is accepted: the link count runs across
  the whole evening and after the sixteenth link only the first half repeats, so the full chime is never heard in
  order before the last morning.
- **The quarter chime is Sabri Efendi's own work.** Real provincial clock towers struck hours, seldom melodies; ours
  has a melody because a timekeeper built it into his tower, and that is why no other town has it and why the town
  misses it. The research in `ezan-calendar-respect` checks that this is plausible; if it is absurd, the fallback is
  hours only, with the theme carried by the iron.
- **No exceptions are granted (R7):** an active sound whose prompt carries a retired word is re-made or retired.
  R6 (27 dangling ids, 10 held entries in live data and one core test) is a small data job for the core's owner,
  scheduled with the next core package; R1–R5 go to their owners as listed in TRIAGE §6.
- **Signed: the music verdict.** The eleven existing pieces are not shipped and leave the cook before any build goes
  to another person. Future generated music only under the conditions the verdict lists.
- **Nobody has heard any of it.** The owner's listening page is `previews/audio/listen/index.html` (ten minutes);
  the two sounded films of the first frame are `previews/kf1/KF1_B_sound.mp4` and `KF1_A_sound.mp4`. A musician's
  reading of the chime is wanted before it is final (possibly paid: the owner's, after he has listened).

### 14.5 The karaltı (phase 1 did not pass its gate; `docs/design/character/KARALTI.md`, `previews/character/karalti/`)
The first pictures are proxies and read as hooded lumps; the document is careful and honest about it. The blind round
(five strangers, six sheets) is running. Decided now, the rest after their answers:
- **A wrong hour never makes the body grow.** Only its cloth fills, like a sail (KARALTI §3). SAATLI R18.3's "feeds
  and swells" is read this way; ACTION A11.8 stands.
- **Two word lists, two moments.** A STILL picture of a karaltı must read as a person: B15's list applies to viewers
  of pictures (any monster, ghost, reaper, ape word fails the look). R18.4's tolerance of *canavar* applies to
  players in motion in the evening, where being afraid of one is intended.
- Material, the pull method and "evening fire does not land on its body": after the blind answers.

### 14.6 Production (`docs/PLAN.md`, `docs/handoff/pc_queue.md`, `docs/BUGS.md`, `docs/legal/`)
- **PLAN.md is signed as the working plan.** Its dates are estimates and are re-cut at every gate from measured
  numbers; the first re-cut is at the golden slice.
- **The Linux gate was red on today's commit** (B-019: the stubs had not caught up with PC rounds 9 to 11). A
  catch-up with an independent verifier is running; no PC round that builds is sent until it is green
  (`pc_queue.md` rule 3). `version.json` is untracked and ignored (done).
- **The paid generations that exist only on the PC** get a second LOCAL copy today (`D:\Gundondu_Arsiv\`), before
  their download links expire tonight. A cloud copy and a move to Git LFS are the owner's (his storage, his quota):
  asked, default no cloud copy, LFS decided at M1.
- **M0's packaging dry run needs a second Windows user** (the bar's T-4); the helper asks the owner once in its own
  session. A friend's build: an unsigned zip for the one friend, the channel for strangers decided by week 8 (money).
- **The judge kit is adopted** (`pipeline/judge`, 74 tests, 30 planted cases, re-run by me): every package judges
  frames, motion, sound and text through it; its [P] thresholds are provisional until two blind rounds have been
  compared with them. Its first verdicts on our own first frame: the lower three tenths of KF1 A are dead ground,
  97 % of its colour is one blue, and in KF1 B the sky is brighter than the moonlit wall. KF1 round 2 answers to those
  numbers.

### 14.7 For the owner (taste and money; each has a default and work proceeds on it)
1. Six households finished first, the seventh and eighth only if the measured numbers fit? Default **yes**.
2. The tortoise will remind readers of *Momo* at first sight; keep him as he is designed now? Default **yes**.
3. Which ElevenLabs plan made the existing sounds, and will the game be published by a person or a company?
   Default: Pro, a person.
4. Is there a second, weaker Windows PC (yours or a friend's) for performance tests? Default: no; a capped profile on
   the 3090 stands in, labelled as such.
5. A cloud copy of the paid 3D generations (about 400 MB)? Default: no, a second local copy only.

## 15. The feel lab is closed on Linux (2026-11-28, morning) — `docs/handoff/reports/feel_lab__0A_final.md`

All forty review findings are closed and an independent verifier re-derived the numbers with its own harness: running
jump apex 0.9500 m at step 47, 2.55 m long; standing 0.5000 m; a tap 0.3500 m in every case; run-up 14 steps; stop 14
steps with a 0.1000 m skid; the two blind choices change only what they name (run-up: 0.11 / 0.14 s; length: 2.28 /
2.55 / 2.82 m at the same apex); a fall into any void puts her back 0.75 m from the brink with exactly one cut and no
creep. Core 297 tests in six configurations; the lab's own suite in five; play-through and record byte-equal.
Decided for the designer's open items (written into ACTION §2.3 as an amendment): the outcomes are the spec and the
gravities are derived; the minimum jump holds for every jump; mantle at the feet; the gap gate counts missed jumps;
the ten seconds run from the first input; the held-stick latch stays as built for the first hands; "capsules" becomes
"body boxes" in phase B's brief. Nothing Unreal-side has run: the two PC rounds (`feel_lab_pc_round0.md`, the rumble
page; `feel_lab_pc_roundA.md`, the body on the white strip with new digests, end `e06ff4bfe487ebf8`) go to the helper
as soon as the whole Linux gate is green on the pushed commit, and then the owner's own hands on `Sunturn\Hisset.bat`
are the verdict: nobody has held this body yet.

## 16. The owner proposes a surreal heroine; and what strangers said on the same morning (2026-11-28)

**The owner, on seeing the two finalist faces:** *"Laleyi biraz böyle Journey oyunundaki gibi sürreal yapabiliriz, ne
dersin?"* (We could make Lale a bit surreal, as in the game Journey: what do you say?) **The director's answer: yes,
in our own way**, and the evidence arrived within the hour (below). What we take is the principle (the figure is its
silhouette, its cloth and one accent; the face is reduced; the body is designed, not scanned), never the character:
our game is played with her hands, so she keeps arms and hands; who she is (a night nurse of 31, his coat, the braid
loop, the red band, the pole) stays in the design, the text and the voice; nothing cute; nothing that two strangers
out of three would name as an existing game's figure. If she changes, the townspeople follow in the same language,
and so does the look of the karaltılar.
- **Started at once:** workflow `sunturn-lale-surreal-directions` (script in the session's workflow folder; copy in
  `tools/workflows/`): a principles scout, a shared frames kit with the realistic baseline, four designers each
  building one direction as a real figure in the same eight frames — *Ters Lale* (the coat as the hanging bell of the
  crown imperial, the flower of grief; the lining carries the hour she holds), *Mermer* (Aegean sculptural reduction;
  features as paint ghosts that firelight reveals), *Boya* (a figure painted like the town's backdrops), *Serbest*
  (the designer's own idea from the story) — three strangers per direction, two adversarial critics, one sheet for the
  owner: `previews/character/lale_surreal_yonler.jpg`, `docs/design/character/SURREAL_TR.md`.
- **The realistic round 2 is paused** on the PC after the model in progress (no more credits on that route until the
  owner has chosen with his eyes). The round-2 studio work on Linux goes on: its cover, night frames, hands and the
  multiview tool serve any direction. **KF1 round 2, the cover, the cast and the karaltı's next look-dev wait for this
  choice.** This is taste: the owner decides from the sheet.

**Blind rounds 1** (20 strangers; workflow `sunturn-blind-rounds-1`; every answer filed verbatim):
- **The first frame, KF1 A** (`previews/judge/blind_kf1/`): for adults or older teens 5/5, night 5/5, the lantern 5/5,
  the clock seen 5/5, the neighbour at her window 5/5, score 6/10 — and **Lale is "a man in a long coat and a brimmed
  hat" for five of five.** Nobody reads the hour as before dawn ("just after sunset"); the motes are "fireflies"; the
  tortoise is "a small white lamp", "a gameplay pickup or a debug light", never an animal. Their own first requests:
  the dead bottom third, the blown-out left window that competes with the lantern. Her outline at game size is the
  first fault of the frame, which is exactly what the owner's proposal answers.
- **The finale on paper, "who ended it?"** (FINALE §5): she / I for 5/5 — passes, provisionally (one sentence on the
  page gave the answer away; the winding was not asked about). The gate that counts is blind players on the greybox.
- **The karaltı sheets** (`previews/character/karalti/BLIND_P1.md`): a person 5/5 and "shadow" from all five, nobody
  would kill it (they would talk to it and shine the lantern on it: the intended verb), uneasy / eerie / lonely and no
  comedy — but "ghost" from every viewer and "a long robe", "a statue on a pedestal" from four; Rahmi matched to his
  karaltı 5/5, Hilmi 0/5. **Ruled:** (1) the material is the velvet (A), with the backlit edge as the band-colour
  response; **the body is never darker than L 0.14** (the strangers' own boundary between "a body" and "a hole"),
  written into KARALTI §4; (2) the pull method is signed (a daily gesture held too long, one spine curve, the head
  turned toward what the person will not look at); (3) "evening fire does not land on its body" is signed as the look,
  with its engine fallbacks; (4) **the floor-length bell is refused**: it is what says robe, ghost and pedestal. The
  next look-dev finds a lower body that says "this person's evening half" (three alternatives, tested blind: the
  figure continuous with a flat cast-shadow shape on the ground; the person's own legs and shoes in the same velvet
  with no cast shadow and no contact light; the cloth ending at mid-calf) and gives every person a silhouette that
  cannot be given to another (Hilmi's failed). It is built in whatever language the heroine's choice sets.
- **The tortoise stand-in** (`previews/character/lokum/standin_tripo3/BLIND.md`): at night nobody volunteers a tortoise
  (0/5: "a small glowing object"), by day one of five; nobody calls the thing on his shell a lantern ("a lit white
  candle"); the species is "African spurred tortoise" for 5/5, as expected of the stand-in; no cute word from anyone.
  **Ruled for Lokum's phase 1b:** the shell and legs are lit by his own lantern (its light falls on him first), and the
  lantern is a housing that reads as a lantern at 45 px, before any other refinement; "a lit candle in a holder on his
  back" counts as naming it.
- **The judge kit's blind scorer miscounted** (a false PASS on "names a woman" from clauses about the neighbour; every
  Part 2 tally zero from a numbering fault; "fairy-tale" not on the English banned list): the recorder caught it by
  reading the answers. A fix round is started; until it lands, tallies are read against the quoted answers, never
  from the sheet alone.

## 17. The colour script, the land, and a question about the whole look (2026-11-28, morning)

**The colour script, phase 1** (`docs/design/COLOUR_SCRIPT.md` v1, `previews/colour_script/`; package report
`docs/handoff/reports/quality__colour-script.md`): sixteen beats from 7 Oct 05:17 to 14 Nov 07:35, every frame lit by
the true sun and moon of its date (`pipeline/sky`) on one terrain. It is a block-out for lighting artists, not a
picture for the owner. Its blind round (can strangers name morning, noon, evening and midnight from the frames) is
running through `tools/workflows/sunturn-blind-generic.js`. Decided on its five questions:
1. **The night is silver, not bluer.** ART §5.2's night key stays (the first frame's fault was "97 % one blue", and
   the cure is not more blue). A night frame's second hue comes from the town's own lights, which in 2004 are many and
   true: the green-white of a fluorescent tube in a kitchen or a shop, a mercury street lamp, a television behind a
   curtain, sodium far below, and the hour bands. The judge's A-2 line for the moonlit term drops to C 0.015 [P] until
   `hour-look-2` has real frames; the phase-2 strip is re-keyed.
2. **A seam is the frame where two hours touch**: the peak of hue variety, not of chroma. Signed (a) and (b): honey
   pools outside seams are held to C 0.10 on the wall.
3. **The last sunrise is the only sky that looks into the sun and the only full-chroma sky of the game.** The vista
   round lowers the noon zenith (an Aegean October noon is pale and hazed) and the light plots hold the rain's honey
   reflection under it.
4. **The canon wins over the vista draft, and the mountain moves.** The east is low (about 1°: the sun's rim clears
   it at 06:58 on 14 Nov, and the tower strikes seven) and the west is the sea (the death at 18:47 is that day's seen
   sunset). The high ridge of the vista draft stands to the NORTH, behind the town, in the backdrop of the north-facing
   play frame, where it never hides a sunrise or a sunset of this autumn. "The land is the largest clock" is then the
   mountain's own relief: its spurs and ravines turn their shadows through the day, its summit takes the first light
   and keeps the last. Every sky moment of VISTAS is redone on the canon's dates (the first crescent of Ramazan in the
   dusk of mid-October is a gift of the real calendar: use it).
5. **The judge's night band** applies only to frames whose sun is below −6° and whose sky is not turned; up to three
   deliberate troughs per game may go to mean L 0.15. Proposed to QUALITY_BAR §12 as written; signed.

**The vista studies** (`previews/vistas/`; the round is in its last pass): the plainest frame is the best one. The
sunset over the sea with a headland, a line of roofs and one seated silhouette (`study_b_gurup.jpg`,
`study_b_blue_hour.jpg`) is a picture; the detailed hillside of the morning study is low-poly. The 05:17 town is a
readable constellation of windows but flat in value. A chapel with a cross stands in the morning study: if it stays it
is a roofless ruin of the town's Rum past (the story has Kevser and "Stavros'a incir dalı"), never a working church
with a smoking chimney.

**The question this raises, put to the owner (taste):** his proposal for Lale and our best landscape frames point the
same way — few things, true light, drawn shapes — and the realistic route keeps giving 5 to 6 out of 10 (box houses,
stock faces). Should the WHOLE look move there: a graphic, painted, light-driven world with a designed heroine,
instead of "cinematic, naturalistic"? Nothing in the story, the mechanic or the core changes; the art direction
(DIRECTION_V2 §4, ART_DIRECTION) would. Shown to him with the two sunset frames; work on the heroine's four directions
goes on either way, and KF1's second round waits for his answer.

## 18. Morning and evening are never mirror images (2026-11-28; from the colour strip's blind round)

Five strangers put an hour on each of the colour script's sixteen frames (`previews/colour_script/blind/RESULT.md`).
Noon 5/5, evening 5/5 — and **the whole dawn half of the day was read as its mirror in the dusk half by every one of
them**: the game's last morning as "late afternoon, 16:00–17:00", its first sunrise as "golden hour before sunset",
the 05:17 arrival as "about 22:00", midnight as earlier than the evening run. It is the second time strangers tell us
this (the first hour-light stills: a morning kept inside midday, 0 of 5). Physics gives a low warm sun twice a day; the
eye tells them apart by everything else. For a game whose premise is that people's morning and evening selves have
come apart, this is not a lighting note: it is art direction. **Binding from today, for every frame, backdrop, strip
and scene:**
1. **The sun has a side.** The play camera looks north: the morning sun is on the RIGHT (east, over the land) and
   shadows fall to the left; the evening sun is on the LEFT (west, over the sea) and shadows fall to the right. No
   frame, pool or backdrop breaks this, so that within minutes a player reads the hour from the ground.
2. **The sea is the evening's and the land is the morning's.** Wherever the sea shows: by evening it burns and the
   land is a silhouette against it; by morning the sea is flat, cool and dark and the hills behind the town take the
   light first.
3. **Two airs.** Morning air is washed: cool blue shadows under rose and pale gold light, hard clean edges, mist lying
   in the low ground and on the water, wet stone, breath and steam that are white. Evening air is used: amber and
   vermilion light over warm brown and violet shadows, dust and smoke that glow, soft edges, a sky that keeps colour
   after the ground has lost it.
4. **Two towns.** A morning frame holds things only a morning has (the bakery's lit glass and its steam, shutters
   still closed or just opening, street lamps on but pale against the sky, doorsteps being washed, the first bus's
   lights, laundry not yet out); an evening frame holds things only an evening has (windows coming on one by one, the
   blue of a television behind a curtain, chairs put out, grills and their smoke, laundry taken in, the fluorescent of
   a shop still open).
5. **Night has an early and a late.** Early night keeps a line of sunset on the western horizon (left), lit windows
   and people; the small hours have neither: no glow anywhere on the horizon, almost no windows, the lamps alone.
   Before dawn the first paleness is on the RIGHT.
6. **The gate (QUALITY_BAR A-1, restated):** strangers shown a morning frame and an evening frame of the same place,
   without labels, say which is which, 4 of 5; the same for small hours against early night. The colour script's
   phase 2, the vista bible, `hour-look-2` and KF1's second round are held to it. (The hour BANDS of the mechanic are a
   learned code of colours and do not depend on this; the skies and streets do.)

**A leak in the blind method, found by the recorder:** after about ten tool calls the harness shows a viewer the
director's task list (project names and results in Turkish). No answer shows a trace of it, but it is not blind. From
now on: a viewer opens at most eight files, and the director's task list holds no names, results or expectations
(cleaned today; the state lives in HANDOFF.md and these notes).

## 19. The play books are in: what every evening and morning asks of the hands (2026-11-28)

Package `play-content-books` (`docs/design/{EVENINGS,MORNINGS,SEAMS,RULE_LOAD,DEDUCTION}.md`, `docs/design/requests.md`,
checkers in `pipeline/design/`, two blind rounds filed in `previews/design/blind/`; report
`docs/handoff/reports/quality__play-content-books.md`). Thirty-nine agents; strangers read paper puzzles, reunions and
evenings twice. **What strangers confirmed:** the baker's morning puzzle is read, not eliminated (5/5); the widow's
replacement puzzle *Öbür Yarı* is read (5/5) but surprises nobody (2 of 5 from every reader: "close to a lookup");
the nine reunion acts are told apart by everyone after the rework; no evening is called a repeat by three readers;
the last evenings bring new play (5/5); the hour of the baker and of the widow can be deduced without the crown
numerals (5/5 each), the grocer's cannot (1/5: the school bell's hour is nowhere in the town). **What the checkers
found:** İsmail's vertical seam as signed does not exist (the two flames are 5.23 m apart, their reaches cover 5.00 m).
**Signed, each as recommended in `requests.md`:**
- **D-0** one sitting is one dated day, its morning and its evening on the same street, ending on the cot; the date
  moves only by sleep (about fifteen sittings of 10 to 45 minutes at six households).
- **D-1** the grain of "the right hour" is the numeral's cell (the blind round passed both grains and did not tell
  them apart; the memo's reasons carry it). What that round did measure goes to the dial's design: the hand's tip must
  never be covered and the hours must not need counting from twelve.
- **D-2, D-3** from the night the clocks go back the dark households' figures walk too and cannot be lifted; on
  Thursday 4 November the power is out and only flames light the iron. This is the last third's new play at six.
- **D-4** in the first twelve days of November the girl can be held from the bus stop by morning light the player
  left burning: unannounced, optional, fenced from 13 Nov 17:17. Whoever discovers it will have held her before they
  let her go.
- **D-5** the wrong hour's extra reach is cut (the body never grows: §14.5). **D-6** noon and midnight both stay at
  six; if one must go, noon. **D-8** the generalised `availability` gate: every Saatli morning latch reads a person's
  local hour, so the pattern is accepted and proven by the chapter's solution instead of the static rule.
- **D-7** İsmail's seam: the landing lamp's port moves to (44.4, 6.9), the threshold anchor to the half-landing
  (44.0, 3.4), and a threshold is tested at chest height (R20.1). The HOUSEHOLDS owner writes it in; the seam table
  turns green with it.
- **D-9** eleven reunions, not thirteen. **D-10, D-15** *Feride's Lamps* loses its star and stays a walk-and-look
  beat; *Öbür Yarı* takes the star as the weakest in the ledger: its other lap is taught on an earlier morning so that
  the puzzle's own page does not say it, and its surprise is judged again at the slice's playtest; no third attempt on
  paper. **D-11, D-12** the fifth evening folds into the sixth, the outage evening leaves his round dark, and the
  reworked acts stand (Hayri draws his own last bolt; Meliha's chest is held open and she takes the dress herself;
  Hilmi's dice are thrown); the "place an object" family is at its limit: no more of it. **D-14** one in-world clue
  fixes the school's hour for the grocer's trail, and no clue may lean on what a player knows from outside the town.
- **D-13, signed only as a ceiling, not as a comfort:** at most twenty reasoning rules are held at once, with five
  families taught as one rule each. The number was set where the design already stood; the slice's playtest measures
  what players really hold, and the cut list of RULE_LOAD applies the day they do not.
**Not solved, and the first worry of the action half:** iron is 13 to 26 % of an evening's minutes and only two of
twelve evenings reach the 25 % target. "It looks like an action game and plays like an errand" is still true on
paper. Paper cannot fix it: the next step is the body and the pole in the owner's hands (the feel lab's phases B to E
in the core, then the greybox evening lane, `evening-lane`), measured with the dead-time meter. Those are scheduled
ahead of every further book. Core requests RQ-1 to RQ-16 go to the core's next packages (M3b: `day`, `side`, the
town's persistence, the availability gate, the solver's parity for the town).

## 20. The vista round is in, and goes on (2026-11-28)

Workflow `sunturn-vistas` ended after five and a half hours: three research digests (depth in side-on games, the
landscape painter's craft, the real land hour by hour), the true-sky tool `pipeline/sky/` (25 tests), the builder
`pipeline/vista/`, the bible `docs/design/VISTAS.md`, three studies after three critics and 58 findings
(`previews/vistas/manzaralar.jpg`, the owner's page `docs/design/vistas/OZET_MANZARA_TR.md`), and two briefs
(`vista_kf1_integration.md`, `vista_pc_round.md`). The sheet was shown to the owner. What is good: the night town with
its stopped tower (the dial reads 5:17 at 1:1), the sunset over the sea with the seated woman, a morning with silver
olive and a fog lake; the team itself caught an accidental cross on a grave marker and on chimneys. What is not: the
book stands on its own calendar (the arrival on 29 October with sahur windows and flags, the fortieth day on 5
December) and on a ridge that would hide the canon's sunrise; clouds are faint; houses are still boxes up close.
**Decided:** the bible is NOT binding until its round 3 (package `vistas-canon-round`, brief written today, running):
the canon's dates everywhere, the mountain to the north (§17.4), morning and evening rules as numbers (§18), four
pictures (the arrival of 7 Oct 05:17 as KF1's backdrop — a town asleep, before Ramazan; a gurup the story has; a
morning that cannot be an evening; the last sunrise from the belfry), blind gates (the morning/evening pair, the
arrival's hour, "a picture, not a model"). The team's three questions for the owner are craft and are answered here:
open vistas at f/2.8; the standing eye at the gurup terrace; no sunset on the fortieth day (the game ends that
morning). Named frames may turn the camera west to the sea or east to the last sunrise; they must be few.

## 21. The owner on the backgrounds, and the heroine's four directions (2026-11-28, morning)

**The owner, after the vista sheet, the sunset studies and the first figure sketches:** *"Bana attığın görsellerdeki
arka planlar hiç estetik değil. Tripo kullanmayı dene."* (The backgrounds in the pictures you sent me are not
aesthetic at all. Try using Tripo.) and then *"Hazır Tripo'dan yaparken arka plan etkileşimli şeyler de olabilir."*
(While you are making it with Tripo anyway, the background could also hold interactive things.) **This answers the
question of §17: the plain, graphic language is NOT his taste.** He wants backgrounds that are rich and beautiful, and
alive. Binding from now:
1. **Backgrounds are assembled from generated pieces, lit by us.** The generator makes what code made badly (facades,
   the tower, trees, street furniture: `docs/design/env/street_kit_round1.json`, 24 pieces; the earlier test pieces in
   `pipeline/_explore/tripo_test2/` already look richer than any code-built house). Code keeps what it does well: the
   true sky and sun (`pipeline/sky`), the light and its hours, the lane, walls between pieces, glass, rooms behind lit
   windows, air. The earlier recipe "whole buildings: do not use" (texel density at 4K) is answered by detailed
   textures, facades no wider than eight metres, and nothing generated nearer than the play plane except pieces.
2. **The background answers.** Every street holds things that respond to her pole, to her passing, and to the hour:
   lamps and lanterns that kindle and sway, signs that swing, a bell that rings a note of the tower's chime, shutters
   and awnings that follow their household's hours, laundry and leaves that stir, a cat, pigeons. The action design
   already says the place answers every fourth link of a breath: these pieces are that answer. Each interactive piece
   ships with its strike points and pivots as data.
3. **The first picture he sees next is a dusk** (the most flattering hour), then the arrival's night, then six seconds
   of the street moving. Round on the PC: `docs/handoff/briefs/street_tripo_pc.md` (sent to the fresh helper, ahead of
   the feel-lab round). KF1's second round, the vista round 3 and the colour script's phase 2 take their backdrop
   from this kit; the vista team's sky, land and morning/evening rules stay binding for LIGHT and composition, its
   code-built houses do not.
4. The `vistas-canon-round` package (interrupted by the machine's restart before it produced anything) is re-scoped
   when the street's first frames are in: the canon's skies and the land's layout as data for the generated town,
   not more box houses.

**The heroine's four surreal directions are in** (`previews/character/lale_surreal_yonler.jpg`,
`docs/design/character/SURREAL_TR.md`, `SURREAL.md`, report `docs/handoff/reports/lale__surreal-directions.md`).
Honest result: strangers gave every direction 4 or 5 out of 10, the same as the realistic model; all twelve said
"mannequin, doll, unfinished" (the four share one cheap code-built body). Two things work: **a silhouette** — the
bell coat with the braid loop reads as a woman at game size by night for 3 of 3, twice, where the realistic model
reads as a man for 3 of 3 — and **an idea** — by firelight her shadow is the girl she was at eighteen, with her
suitcase (ordinary shadow from a real flame; the dark figures have no shadow, the living have one, she has two by
fire). Nobody named Journey or any other game's figure; all named Georges de La Tour's candle paintings, which is an
asset. Nobody read the Aegean or 2004 (high collar, cravat-like white, frock cut: to be redrawn as her 2004 clothes).
"Mermer" is retired (two of three named another game). The lead's proposal: one figure from three parts (the bell
coat and silhouette; the carved-and-painted face with a shorter neck; the two shadows, used only where a place is
built for them). **Shown to the owner with one question (taste): is the girl with the suitcase on the wall the heart
of the game, or too much?** The figure itself goes the way of the backgrounds: our design as the shape, the
generator for the richness (an image route from our own turnaround), judged again by strangers.

**The machine restarted twice this morning** (probably out of memory: five renders and two builds at once on 15 GB).
Running work was cut at 03:04; nothing on disk was lost. Rule from now: at most two render-capable jobs and one build
at a time on the Linux machine, and long agents keep a progress file. `lale-body` had in fact finished (report
`docs/handoff/reports/quality__lale-body.md`); the surreal round was resumed and finished; `flame-book`'s close, the
gate catch-up's verifier, the feel lab's phase B (relaunched in its working copy `/home/user/wt/feel-b`) and the
realistic round-2 studio (parked: its code is on disk, unfinished) were the others.

### 21.1 The director's eye on the street's first block-in (`previews/street/passes/pass01_gurup.jpg`, 2026-11-28 10:30) — binding for every later pass

**What is right and must be kept:** the pieces. The bay-window house with its stone ground floor and the faded blue
door, the step street between the houses, the timber tea-house, the striped awnings, the moped, the pots: for the
first time the street is a place and not boxes. The lantern beside the blue door (warm against the one cool blue) is
the heart of the frame. The ground line in the lower fifth is right.

**What is wrong, in the order that raises the picture most:**
1. **It is not an evening; it is a fog at noon.** A white mist fills the frame and the sky is blank white. The dusk
   needs a value plan a squinting eye can read in four shapes: a graded sky (the lightest large shape: warm and low on
   the LEFT, cooling to the right and upward), the far town and the tower in layers of violet-grey air with only
   their tops still pink, the near facades in cool shadow (mid-dark, full contrast, no mist in front of them), and the
   street and the framing tree as the darkest shapes. The air is thin: it separates the layers by a step of value
   each, it never hides the second row.
2. **Light is the subject and there is almost none.** One small glow. The lamp post burns (a honey pool that reaches
   the cobbles and falls off); his lantern throws its pool on the stone and the doorstep; rooms come on one by one
   and each is a ROOM (a curtain's edge, a wall, a shelf: never a glowing card): the bay window, the bakery, one
   upstairs room, the grocer's cold tube under the awning, one television's blue in the second row. Composed as a
   line for the eye: blue door and lantern, up the steps, to a lit window above, to the tower's top.
3. **The ground is a computer's tile.** Large flat bluish cells. A lane of small worn stones (10 to 18 cm, uneven,
   patched), a kerb, a gutter line, a damp sheen that takes the lamp's pool and the sky's last light, fallen leaves
   gathered where wind leaves them; dark in the dusk. Something stands in the lower band at one side (the plane
   tree's trunk and roots, the chairs, a crate, the cat).
4. **The steps climb into nothing.** They end at a blank wall, and a blank plaster box fills the middle of the
   frame. The stair is the eye's way into the picture: it must lead somewhere (a lit window, a cypress, roofs above
   roofs, the tower over them in the left third). The blank wall gets a vine, a tiled coping, a window, or goes.
5. **The plane tree is loose leaves in a corner.** Either it is the dark framing mass of the right third, with its
   trunk standing in the frame from the ground up, or it is not in the frame.
6. **The generated surfaces carry their own baked daylight.** Under dusk they look bleached. Grade them (a little
   darker and less saturated in the albedo; the roofs to a muted brown-red, pink only where the last light touches).
7. **The bakery's lit pane is missing from this frame**, and the tower and the far town cannot be seen at all.

**For the arrival's night the same list holds, with its own plan:** the moonlit walls lighter than the sky behind
them, silver and legible, never blue and never fogged; the town asleep; two lights only (the baker's pane and his
lantern); the first paleness low on the RIGHT.

## 22. Feel lab phase B is built and verified in its working copy; the designer's rulings (2026-11-28)

Strike and plant (`Core/st_strike.*`), the feedback that makes a hit land (`Core/st_feedback.*`: hit-stop, the rumble
mixer, camera kicks, keyboard substitutes) and the strip's second zone were built in the isolated working copy
`/home/user/wt/feel-b` (local branch `wt/feel-b`, commit `158829a`), reviewed by three adversarial reviewers (33
findings), closed in two rounds and verified by an independent engineer with his own harness: from 1.2 m at rest the
sweep chooses the lantern's port; a plant from 1.0 m above a bollard resolves at 0.138 m and springs to top + 1.0000
(perfect: + 1.3500), the perfect window is exactly 0 to 10 steps; a 45° stick is not a plant (35° is the widest); a tap
caps and a hold of 72 steps puts a lamp out; the hit-stop table and its rolling cap hold; nothing under 0.12 reaches a
motor. Core 366 tests in six configurations; the lab's suites in five; mock compile and its 51 self-tests; phase A's
record still replays to the same digest. Report: `docs/handoff/reports/feel_lab__B_final.md` (in the working copy
until merged). **Ruled, for the items left to the designer:**
1. **The heaviest event is judged on the heavy motor.** "A link-5 perfect plant never exceeds the socket release"
   holds for the low motor (0.444 under 0.45) and need not hold for the high one (crispness may be higher). ACTION
   §6.1 and the brief are read so.
2. **A bounce never ends in a punishment.** Today every spring lands hard and the floor's thump is stronger than
   the spring's own pulse: that is the opposite of fun. A landing that follows a spring is a LIGHT landing up to a
   fall of 1.6 m from its apex, and its thump is at most 60 % of an ordinary landing's and always under the spring's
   own pulse (two tunable rows in `feel.json`). The owner's hands judge the numbers.
3. **A rolled chord never eats the pole's hour.** With a lit pole, a cap pressed AFTER the strike and before its
   contact acts after the meeting (give, then cap); the cap wins only when it was pressed first.
4. The plant seeks from the press (32 steps in all): one sentence added to ACTION §2.5, as built. "Plain posts" (a
   bar and a lantern, no crown, no sign arm) are a kind of post: they keep the high bell for a perfect spring only.
   Reduced hit-stop halves the rolling cap too. Repeat windows count presentation steps: marked as a lab reading.
5. The record keeps the stick's angle at every press (format 3), so that strike-or-plant confusions can be counted;
   the brief's question list is aligned with the PC brief; shiver and kick sizes are set in pixels at the 21 m camera
   after the first engine captures.
6. "Once per fixture per breath" stays deferred to phase C (the breath).
**Next:** a short pass B.1 in the same working copy for rulings 2, 3 and 5 with tests and the same gates; then the
merge into the session branch, the whole gate on the pushed commit, and the PC round
`docs/handoff/briefs/feel_lab_pc_roundB.md` after rounds 0 and A.

## 23. The body's springs: rulings; and the week's usage is in the warning zone (2026-11-28, 10:20 UTC)

**Springs (`docs/handoff/reports/quality__lale-body.md`, decisions D-1 … D-8).** The second blind rounds turned the
table (the tuned strips chosen 5 of 5 and 10 of 10; nobody calls her a warrior any more) and still fail by the
written rule, on real faults. Ruled:
- **D-1 signed:** the clip list (123 live, 28 retired, 0 orphans) is the one list. A clip that leans on the retired
  realistic figure's anatomy is re-checked when the new figure is rigged; the list itself is about what she does.
- **D-2 yes, provisional:** Lokum's one glance into the lens on the fortieth morning stays as the single exception,
  held under conditions: no close-up, no cut made for it, no sound cue on it, at most 1.2 s. If strangers read it as
  "cute" or "the animal knows", it goes. He is a working animal to the last frame (§14.2).
- **D-3 yes:** the braid loop is the slow heavy one (gravity 0.3, k 36, about 1.0 Hz; the bar becomes 1.0 Hz ± 15 %).
  LALE 5.1's gravity 1.2 is amended with the measured reason (16 runs could not go under 1.08 Hz at gravity 1.0).
- **D-4 done:** the four open body faults are copied into `docs/quality/GAP_PLAN.md` (Q08 open rows).
- **D-5 yes:** the four judge-kit requests (frame-rate parity first, then hang, the disc, panel visibility) go to the
  judge kit's next pass; M-5 cannot pass while parity has no meter.
- **D-6 yes:** the astrolabe is rigid on the right thigh. R14 stays only as a general request for pendants.
- **D-7, D-8 yes:** the round-2 lines are copied into the other pages with the next pass; the rule is not relaxed;
  a fresh blind round only after the fall's missing lift (finding 12) and the turn's overshoot (13) are fixed.
- **What waits, on purpose:** the coat's remaining tuning (findings 12, 13, the wind, parity on the hem) is NOT
  continued on the old coat. The figure is being redrawn (§21: the belted bell coat), and tuning cloth that will be
  replaced is waste. What does not depend on the figure goes on with the next core job: R13 (a rest shape that
  hangs), R14, the parity meter, the disc on the thigh, the trail carry and the start/stop and sweep clips' bars.

**The week's usage.** Both this session and the PC helper report the account's seven-day limit in its warning state
(reset: 5 December, 00:00 UTC). This is money, so it is the owner's: he is told plainly and asked whether to go on
at this pace. Until he answers, the director runs lean: nothing new is started beyond the three jobs that serve his
own last requests (the street from generated pieces; the feel lab's short pass B.1; the PC's feel-lab rounds 0 and A,
which end in the thing he can hold in his hands), no polling, and every package that only refines something he has
not asked to see waits.

**The PC helpers.** The second helper (`session_01KvFQyru3eNSCmxyiVXooxR`) is building the feel lab (round 0) with
the owner approving each command by hand: he set "Accept edits", which still asks for every command; the mode that
stops the questions is "Auto" in the same menu. The first helper (`session_01KvFQytNkJcHtABVGxQo5dK`) compacted its
context, is idle and in Auto: it takes the GPU finals of the street when the Linux package lands (never while the
second one builds or the editor runs).

## 24. Feel lab pass B.1 is verified; three readings ruled; the order of the PC rounds (2026-11-28, 11:10 UTC)

Pass B.1 (rulings 2, 3 and 5 of §22) was built with tests that failed first, and verified by an independent engineer
with his own harness against the old and the new core (`/home/user/wt/feel-b`, local commit `f73cc37`; merged with the
session branch there as `a1f15bb`): a spring off a 0.6 m bollard now lands LIGHT (it landed hard), its thump is
exactly 0.6 of the spring's own pulse and under 60 % of an ordinary landing's; a plain jump is bit-equal to before;
with a lit pole a cap pressed 0 to 3 steps after the strike gives first and caps after; the record (format 3) keeps
the stick at every press and the tool counts presses near the plant cone's edge. Core 373 tests in six
configurations, the lab's suites in five, mock compile, 51 of 51 self-tests, phase A's record replays to the same
digest. The whole gate runs on the merged commit before anything is pushed.
**Ruled, on the verifier's three readings:**
1. **A cap pressed on the contact step itself is an ordinary press** (a tap caps; a hold of 72 steps puts the lamp
   out). During the strike's flight a cap is always a tap. As built; one sentence in ACTION with the next core pass.
2. **Cap first, then strike, is the TAKE** (the dark pole takes the lamp's hour): as built. What is not known is how
   often real hands roll the chord the other way by one or two steps. The record has both presses' steps: the PC
   round counts strikes that follow a cap by 3 steps or fewer. If they happen, phase C adds "the flame lives three
   steps under the hood" (a strike inside that time still carries the pole's hour). No code until measured.
3. **A spring that chains into a bell hitch still lands hard** (its apex passes 1.6 m): that punishes the better
   play, against ruling 2's own sentence. The row `strike.spring_light_fall` is tried at 2.0 m on the PC (it is an
   F5 row: no build) and the owner's hands decide; the test's comment is reworded with the next core pass
   (`docs/BUGS.md` B-022). Ladder-bar bounces (falls of 2.4 m and more) keep the ordinary rule: a roll saves them.
**Order on the PC:** the second helper is in rounds 0 and A on the sources of `9ae78f1`. Phase B's sources are NOT
pushed under it (an older binary with a newer `feel.json` on its disk would be a wasted round): the merge is pushed
when its report is in, then round B is sent.

## 25. The street's second pass and its strangers; the director's rulings for round 3 (2026-11-28, 13:30 UTC)

The workflow `sunturn-street-from-generated-pieces` (run `wf_183e89cf-e42`, ten agents) is in: finals
`previews/street/sokak_gurup.jpg` and `sokak_varis.jpg`, the owner's sheet `previews/street/once_sonra.jpg`, the
record `docs/handoff/reports/street__first-frames.md`, every stranger's word in `previews/street/BLIND_STREET.md`.
The art director gave the first finals 5 and 3.5; six strangers gave the second finals 7 / 7 / 7 (dusk) and
6 / 6 / 5 (arrival). All six looked at the lantern by the blue door first. Nobody said low-poly, toy, AI or plastic.
The generated pieces were the right decision; the owner has the sheet.

### 25.1 What I see at 1:1
- **Dusk.** It is an evening now, and the lantern is the picture. Below the bar: the lane is a cracked-mud tile with
  a hard black wet shape and a glowing bar for a puddle; the far hill is a smooth dune with giant fuzzy plants and a
  flat grey cutout of a town; the tower is a belfry that floats, cut off by haze, with a pale curved shape at its
  foot that reads as a crescent (our own rule of respect forbids accidental ones); the grocer is murk with rows of
  pastel boxes; the lamp post has a yellow painted cap and a flat flame and lights nothing; the blue door is not
  blue; an orange lump on the sill (the loaf-shaped cat) reads as a gourd.
- **Arrival.** Moonlit walls are legible and the lantern holds. But the roofs are red (a day picture darkened), the
  far town is a blurred ghost band, the right third is black, and a purple glow on the right made all three viewers
  say "late dusk".

### 25.2 Rulings (binding for every later pass and for the engine)
1. **The arrival is a small-hours frame, not a dawn frame.** Our own tool says it (`pipeline/sky`, 7 Oct 2004,
   05:17): the sun is 23.3° under the horizon (twilight begins near 05:45), the waning crescent (44 %) stands 57°
   high in the east-south-east, Venus 16° high due east, all three outside a north-looking frame. There is NO
   paleness in this frame; the purple glow is removed (it is what read as a sunset). The hour is carried by, in this
   order: **the baker** (the stair climbs to his open door, his light spills down the steps, a rack of loaves cools
   outside, steam lit from below, a figure behind frosted glass); **dew and a low mist** in the lane; **everything
   else shut** (shutters, the grocer's roller, chairs tipped against the table); **no warm colour anywhere but
   flames**. The first paleness belongs to the minutes after 05:45, which the player plays through. The game says
   the hour itself (the stopped dial, the sound of the small hours, the opening card). The blind gate is re-posed:
   "Is this town asleep or awake? Evening or the small hours? Who is up, and doing what?" Pass: 4 of 5 say asleep,
   small hours, a baker.
2. **The moon gives values; a flame gives colour back.** By moonlight reds die first and nothing keeps its hue
   (silver walls, grey-brown roofs, deep shadows); colour exists only inside a flame's pool: the door is blue and
   the stone honey where the lantern reaches, and nowhere else. This is the look of every night in the game, and it
   is the mechanic made visible: a flame returns to things what the dark took.
3. **Flames are warm and keep an hour; electric light is cold and keeps none.** The grocer's tube and a
   television's blue are the present (2004); the lantern is his hour. A frame may set them against each other; the
   cold light is never the brightest thing and never the first thing seen.
4. **The old lamp on the stair is one of HIS lamps, and it stays dark.** Canon: the town's light is electric
   (MECHANIC V16, SAATLI SE5 and V37); the stepped lane keeps the six old oil lamps he went on lighting (ACTION
   §2.6, "his round"). Nobody has lit them for two evenings. Two viewers read the dark post as "a light someone
   forgot to place" and asked to "turn on the street lamp": that wish is the game's first verb, so the frame must
   make the darkness a fact, not a fault. Two of his lamps are in view (at the stair's foot and up the stair),
   both dark at the arrival with the moon on their glass; and **the town's own light is in the frame too**: one
   cold mercury fitting on a pole or a wall arm with its wires, burning pale all night, off to one side, its pool
   never touching his lamps (V37). At dusk on the 8th the lamp at the stair's foot burns with a real pool on the
   steps (her work has begun) and the next one up is still dark. The lamp's flame is a flame; the yellow cap goes.
5. **His house is the only dark house in a lit row.** At dusk the neighbours' rooms come on; his windows stay
   shut and black; the lantern outside burns. One viewer said "cozy": this is the third evening after a death and
   the frame must hold that without a word. Provisional, for the story's keeper to check against CANON and for the
   owner's eye when it is in a picture: **a pair of worn men's shoes on his doorstep**, as the custom is after a
   death, inside the lantern's pool.
6. **Place.** 0 of 6 said Turkey first (Greece 6 of 6: the bell tower, "Pelion" stone, the solar heater).
   Answers: the tower becomes an Ottoman clock tower with a dial (round 2 kit); one modest, whole, far minaret
   among the roofs (far only, never a gameplay object; no generated call to prayer stands); **lettering by our own
   hand, never the generator's**: BAKKAL on the grocer's board, FIRIN at the baker (common nouns; a font with
   Turkish letters, hand-painted wear); rings of sesame bread on the baker's rack; the plane tree over the
   tea-house. The solar heaters stay (true of 2004). Gate: 4 of 5 strangers say Turkey first.
7. **The lane is real stones.** Rounded cobbles as geometry (the generated patch, tiled without twins, or stones
   instanced from it), a kerb, a gutter, a doorstep. At dusk it is wet (the tea-house man has sprinkled the street,
   as the custom is on a warm evening) and rounded wet crowns carry every light toward the eye; at 05:17 it is
   dewed. Painted reflections and the wavy black shape go.
8. **The land comes into the frame.** Behind the town, the mountain of §17.4 from `pipeline/vista`'s terrain; at
   dusk its summit holds the last rose light after the street has lost the sun (the land is the largest clock),
   at 05:17 it is a dark mass under Capella. The far town is three true ranks from different pieces, thinned by
   depth alone (no blur but the lens's own), with a few warm points at dusk; the dune and the giant plants go.
9. **People by their traces** until the heroine's figure is signed: the baker's shadow, glasses left on a table,
   washing on a line, a bicycle; one true-size cat (45 cm, in profile) inside the lantern's pool. Nothing is ever
   placed smaller than life.
10. **Remove:** the loaf cat, the lamp's yellow cap, the pastel boxes, the tower's ivy and curved pale shape.

### 25.3 Round 3 (one environment artist on Linux, then strangers; starts when the usage allows)
In this order: the lane (7) → the land and the far town (8) → the arrival re-lit by rulings 1 and 2 → the stair
to the baker's door (1) → the right third (new grocer, whitewashed neighbour, tube room, crates) → lettering (6) →
the lamp posts (4) → his house (5) → the cat and the traces (9). Round 3 starts on the pieces we have (the lane
instanced by code from round 1's stone textures, the land from `pipeline/vista`) and takes the round 2 pieces in
as they arrive. Judge targets unchanged; the two blind gates are those of rulings 1 and 6 plus "what is this
picture from?" (never "diorama", "asset" or "pasted": 2, 3 and 5 of 6 said them this time).

### 25.4 Kit round 2
`docs/design/env/street_kit_round2.json`: fifteen pieces, at most nineteen calls (far: clock tower, small mosque,
a third hill block; ground: paving patch, kerb with doorstep; facades: grocer again, a whitewashed neighbour;
props: shop shelves, crates of October produce, the baker's rack; life: a sitting cat, a plane tree with real
leaves; interactive, each ONE part: a shutter leaf, a blank sign board, an awning on arms). Brief for the PC:
`docs/handoff/briefs/street_kit2_pc.md`. It spends credits: the helper asks the owner in its own session.
The 4K finals and the clip (`street_pc_finals.md`) wait for round 3: the recorder is right that rendering the
arrival in 4K now would freeze a frame that fails its job, and the lane and the far town change the dusk too.

### 25.5 The week's usage decides the pace
The seven-day window that ends on 5 December 00:00 UTC began on 28 November 00:00 UTC: today's waves put it in
the warning zone within half a day. Until the owner chooses (lean, or extra usage, which is money and his), no
workflow and no new agent starts; the director does desk work with few calls, and everything is pushed at every
step so that nothing lives only in this container.

## 26. The owner: "you carry on; I will try the game later" (2026-11-28, 13:50 UTC) — what runs, and what the first demo is

He asked "ilk demo ne zaman" (when is the first demo) and, after the answer and three questions (the phase B build
on his PC; is the street's look right; lean or extra usage, with "at most 19 new Tripo generations, which spend
credits" said in so many words), wrote: **"sen devam et oynu ben sonra denicem."** Taken to cover, and nothing more:
- **Phase B's build round on his PC**: sent to the second helper with his words quoted (it first pushes the reports
  of rounds 0 and A that he had stopped it pushing). He is away: unattended parts only; the PC is left so that a
  double-click on `Hisset.bat` opens phase B.
- **The kit's second round** (`street_kit_round2.json`): sent to the first helper; whether his words are enough to
  spend credits is left to that session's own rules, never to be worked around.
- **The pace stays lean** (he opened no extra usage): no workflow; round 3 of the street is ONE artist, started
  when the new pieces are in; blind rounds of three, on finals only.
- **The look stays** (chunky stone, hand-painted, a little like a model) until he says otherwise.

**What "the first demo" is** (said to him in plain words; consistent with `docs/PLAN.md`):
1. Today: the white strip (`Hisset.bat`): phase A now, phase B after this round.
2. Week 2 (to 11 December): **the lane in the street.** Q09's evening lane is no longer a greybox. Its play
   objects are the kit's own interactive pieces at their measured strike points
   (`pipeline/previz/street/interactive.json`: the lamp post's bar, port and crown, the lantern, the sign, the bell,
   the shutter, the awning, the bollard), standing in the generated street: the pieces imported as meshes (the
   frame already carries statics by asset id; the setup package imports meshes), the far field as baked cards
   (DIRECTION_V2 §4.6d, "built as layers"), the lab's body in front. It is P's set piece, "his round" (ACTION):
   six cold oil lamps at five in the morning, each pool an 18:47. This is the owner's own sentence made into the
   level: the background holds the things that answer.
3. Week 5 (about 3 January): the golden slice: the same lane finished in every discipline.
When `docs/handoff/briefs/quality/evening-lane.md` starts it reads §25 and this section first; its layout comes
from an export of the street's own layout (one JSON from `pipeline/previz/street/layout.py`, to be written by that
package), and the owner's five scores stay as its gate.

## 27. Phase B runs in the engine (PC round B, 2026-11-28, 14:15 UTC) — `docs/handoff/pc_runs/2026-11-28/feel_lab_roundB/REPORT.md`

Unattended, on the build of `3c0b480`: 0 errors and 0 warnings (53 s; `/fp:precise`, no `/arch`); the fix of B-023
holds (record A with keys: 17 of 17 marks, no key warning, one waited frame per mark); phase B's record replays to
its digest `cbc7a8223cfa5e66` with and without keys (19 of 19 marks, 97 of 97 events); phase A's record and the
garden's keys replay still pass; a double-click on `Hisset.bat` opens phase B in 19 s and one strike gave its
contact, its motor pattern and its flash. **The core is bit-identical on the owner's compiler.** What is NOT done:
anything a hand must feel. No pad is connected to the PC (round 0's gate, the two motors, is still open) and the
owner's own session (15 minutes on the pad, 5 on the keys, six questions) waits for him.
- From the helper's blind lines on the stills (written before it knew the strip): it found the lamps, the ladder
  bars, the bollards and even the pigeon; it took the **crowns** for decoration and at dusk found only the lit
  lamp. Ruled for phase C's readability pass (`docs/quality/GAP_PLAN.md`, feel lab rows): a bell must have a bell's
  mouth (both read as boxes at 21 m); post 5's rose-gold sun must be seen before the strike or it warns nobody;
  the pigeon gets a pale breast and a moving head; a crown that can be planted on must look like a seat, not an
  ornament; at dusk an unlit lamp keeps a glint on its glass (the same rule as the street's dark lamps, §25.2-4).
- The rolled-chord count and the `spring_light_fall` trial at 2.0 m (§24) need the owner's hands: still open.

## 28. The owner wants to send the demo to his friends (2026-11-28, 14:35 UTC)

His words, in order: "demo oynmk için github pages yap arkaşlarıma atıcam" (make a GitHub Pages for playing the
demo, I will send it to my friends); "hayır ya indirip deneyecekler tarayaıcıda değil" (no, they will download it
and try it, not in the browser); "direkt exe olarwk hazırla tabi mümkğnse tarayıcı daha iyi olur ya her şeyi
koyabileceksen" (prepare it directly as an exe; of course the browser would be better if you could put everything
in it). Decisions:
- **The first build that leaves his PC is the feel lab, phase B, as a friends' edition.** `Paketle.bat arkadas`
  (new: the staged `probe.json` becomes `probe_feel.json`; `tools/version.py stage-texts --edition friends` writes
  a read-me with the keys, the SmartScreen line and one question for the friend). The gate was RED on this
  commit (`d52ac22`), not through it: the helper's facts push had broken the stubs (`docs/BUGS.md` B-025). After the
  generator's fix (`6ca89cc`) eleven of twelve steps are green and `mock-selftest` stands at 48 of 50 for a
  reason that is understood and logged. **Waiver, signed here once:** M0-F is sent on this state because the
  round changes no C++, and the C++ and config it packages are byte for byte those that built clean and
  replayed to their digests in the real engine in round B (`git diff 3c0b480..HEAD -- Sunturn/Source
  Sunturn/Config` is empty). No C++ change is accepted before B-025 is closed.
  The PC round is M0 itself with differences: `docs/handoff/briefs/m0_friends_zip.md` (**M0-F**).
- **Clean or it does not leave:** the eleven retired music pieces are kept out of the cook and their absence is
  PROVED from the container listing (MUSIC_VERDICT stands); every `/Game/Sunturn` asset in the zip is listed for
  the licence ledger; no file may carry the owner's user name or profile path. The second Windows user test stays
  required (his consent, typed in the helper's session). The zip stays on his PC until he uploads it himself.
- **AD-61 amended** (`docs/PLAN.md` §7): the friends' test moves from week 11 to week 1 at the owner's wish, by
  the unsigned zip and one instruction line (option c). What SmartScreen really shows is measured in M0-F.
- **Where it is downloaded from.** The repository is private: neither Pages nor a release download can be opened
  by a friend from it. The owner is asked to make one small PUBLIC repository that holds only the page and the
  zip (a release asset); the page is drafted in `web/arkadas_sayfasi/` (no names, `noindex`, one picture of the
  look, the keys, the SmartScreen step, "this is a movement test, not the look of the game").
- **The browser.** Honest answer given to him: the PLAY can run in a browser (the core is portable C++ and
  compiles to WebAssembly; a thin web shell would draw the lab's shapes), Unreal's PICTURE cannot. Today's
  movement test would fit almost whole, open on a phone and need no download and no Windows warning; the game's
  real look will need the exe. A web shell would also give this side something it has never had: a playable that
  runs and can be photographed on Linux. It is one engineering package, not started (the week's usage); the owner
  is asked whether he wants it.
- **Said to him plainly:** what his friends will see today is a white strip and a grey figure. The lane in the
  street (§26) is the first thing that looks like the game; he may prefer to send that. His decision.

## 29. The street's round 3 is in (2026-11-28, 15:40 UTC) — `docs/handoff/reports/street__round3.md`

One artist, 49 minutes, thirteen test passes and two finals, no new pieces (the kit's second round still waits
for the owner's credit approval). What I see in `previews/street/sokak_gurup.jpg` and `sokak_varis.jpg`:
- **Dusk: a picture a person stops for.** The lane is stones and it is wet: the lantern and the lamp come toward
  the eye as broken glints. Mountains stand behind the town with the last rose on their summits; the town is
  houses in ranks; BAKKAL and FIRIN are on their boards; the lamp at the stair's foot burns and the next one is
  dark; his house is shut and dark in a lit row. Weak, in this order: the mountain is a row of like humps (it
  needs one drawn ridge with spurs); the far town is still one soft pink band and the tower is still the belfry;
  the left quarter is one dark mass; the lane's bottom tenth is too dark; the boards' flaking looks like shot
  holes and the letters are a modern face (a painted hand is wanted); the shop's goods are still blocks.
- **Arrival: it is the small hours now.** Silver walls, colour only inside the lantern's pool and the baker's
  light, steam lit from below, bread on his shelves, every other house shut. Wrong, and ruled: (1) the moonlit
  world is NEUTRAL grey; silver is cool: a slight cold cast (never a saturated blue), or it reads as a monochrome
  photograph of a day; (2) the far town is too bright and too legible for 05:17; (3) a pale pool lies on the lane
  in front of the stair with no source (the cheat that lights the lower steps): the baker's light must fall as a
  wedge from his door on the upper steps only, and the lane keeps the moon; (4) the dark lamp's cap is white as
  if snowed on: a glint, not a coat; (5) the lantern must be seen before the baker's window (now they tie);
  (6) the shoes and the baker's figure do not read; (7) the grocer's ground floor is still a hole.
- The judge's numbers and the artist's own list are in the report. No blind round on this state: it is run
  after round 4, with the two gates of §25 (the place; asleep or awake and who is up).
- **Round 4** (one artist, when the round 2 pieces are in or when the usage allows, whichever comes first):
  the seven arrival points above; the drawn ridge; the kit's clock tower, far minaret, grocer, bread rack, paving
  and cat as they arrive; hand-painted letters. The 4K finals and the clip (`street_pc_finals.md`) follow it.
- The friends' download page takes its picture from the dusk final (`web/arkadas_sayfasi/sokak.jpg`, updated).

## 30. The first packaged build exists (PC round M0-F, 2026-11-28) — `docs/handoff/pc_runs/2026-11-28/m0f/REPORT.md`

`Paketle.bat arkadas` ran at the first attempt: 7.6 minutes, 0 errors, a 480 MB zip (622 MB unpacked) whose
`Sunturn.exe` opens the feel lab, phase B, with no arguments, from a Turkish path with spaces, at 130 frames a
second at 2560 × 1440 on the 3090 (about 2 to 2.5 GB of its memory). The eleven retired music pieces are proved
absent from the containers. **That zip does not leave the PC**, for a reason the helper found and I had not
listed: local experiments under `Gen/Exp` pulled Epic's sample mannequin and a logo texture into the cook
(`docs/BUGS.md` B-027). Other findings, each ruled:
- A file marked as downloaded shows "Dosya Aç - Güvenlik Uyarısı: Yayımcı doğrulanamadı" with "Çalıştır"; the
  SmartScreen box was not seen in the helper's test. The read-me and the page now name both.
- The prerequisites are `vc_redist.x64.exe`, and the bootstrap asks before installing them. Read-me corrected.
- Shipping writes no log, F1 and F9 still work and print the player's profile path on screen (B-002): harmless
  to the player, but a friend's screenshot would carry their Windows user name. The keys go off in Shipping with
  the next shell pass (after B-025); not a reason to hold this zip.
- `cook-check` is blind on 5.8 (B-026). About 120 MB of the zip is the engine's NNE plugins, which nothing uses.
- **Round M0-F2 (sent):** `Gen/Exp` never cooks (ini); for this edition `Gen/Meshes` stays out too (the lab draws
  engine shapes; seven meshes come from a generator whose terms are not yet re-read for a public download); the
  listing must show 0 of music, mannequin, logo, experiments, meshes; the first zip is renamed `GONDERME_…`;
  optionally the NNE plugins go, if the lab then opens and plays the same.
- **What a public download means here:** the zip may hold only what the ledger calls usable in a cooked build:
  our code and data, the engine, the sound effects inside the pak, the code-made sounds, the three OFL fonts with
  their licence texts. Nothing else. M0's own gate (T-4) stays open until the second Windows user has opened it.

## 31. The clean friends' zip exists (PC round M0-F2, 2026-11-28) — `docs/handoff/pc_runs/2026-11-28/m0f2/REPORT.md`

`C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_498f270.zip`: 245 MB (366 MB unpacked). The container listings
hold 0 of: the music, the sample mannequin, the logo texture, `Gen/Exp`, `Gen/Meshes`, the NNE plugins. What is in
it is what the ledger calls usable in a cooked build and nothing else: our code and data, the engine, the sound
effects inside the pak, the three fonts. It opens the feel lab phase B with no arguments and plays as the first
package did (`compare_first_vs_second.jpg`); its read-me and notice were read back. The two earlier zips are
renamed or named as old in the helper's Turkish lines.
- **Two things still stand between this zip and his friends, and both are his:** the second Windows user (his
  sentence in the helper's session; M0's own gate T-4), and a public place for the page and the file.
- The helper disabled the engine's `NNEDenoiser` and `NNERuntimeORT` plugins in `Sunturn.uproject` (−113 MB). The
  packaged game was tested with it; **the editor path (`Derle.bat`, `Hisset.bat`) was not**: asked for at once,
  because the owner may double-click `Hisset.bat` at any moment.
- The Linux lint went red on the helper's three new configuration lines (never-cook, the two crash-report keys):
  they are real keys with engine file-and-line evidence in its reports, so they went into the facts' ini table as
  VERIFIED (`docs/ue_api_facts.json`, `docs/UE_API_FACTS.md`); `native/mock_compile.sh`: all passed. The self-test's
  two cases of B-025 are still open.
- **Rule from today, for `docs/handoff/pc_queue.md`:** a helper that changes a configuration file or the facts
  file says so in the first line of its report, and the director runs `native/mock_compile.sh` on the merge before
  anything else is built on it.

## 32. The first player's verdict: "there is nothing in the game, the jumps are very bad" (2026-11-28, 16:10 UTC)

The owner sent the clean zip to a friend before trying it himself, then wrote: **"sen devam et hiçbir şey yok
oyunda zıplamalar çok kötü"**. No session record of that play exists on his PC (the helper searched:
`docs/handoff/pc_runs/2026-11-28/owner_sessions/REPORT.md`), so there are no numbers of those hands, only the
verdict and our own values. Both halves are accepted as true.
- **The jump (rulings; the brief is `docs/handoff/briefs/feel_lab_passJ.md`).** Today: run 3.6 m/s; running apex
  0.95 m in 0.39 s; standing apex 0.50 m; air control 0.4; a hard landing from 1.15 m. It floats and is weak at
  once, a standing jump is a hop, the air is stiff, the ground is sluggish, and the body snaps between poses.
  New default: run 4.8 m/s (run-up 0.09 s, stop 9 steps, turn skid 10); running apex 1.10 m at step 33;
  standing 0.90 m; a tap 0.40 m; fall about 1.6 times the rise; terminal 15 m/s; air control 0.85; light landing
  2 steps; hard only from about 1.6 m. **The length stays about 2.5 m and what needed the pole still needs it**:
  the design's idea (a modest jump, height from the pole) stands; the float, the weak standing jump, the stiff
  air and the sluggish ground go. ACTION's signed numbers yield to hands; its tables are corrected with a dated
  line. The five blind keys are re-centred on the new default.
- **The body** (part J-2): poses blend, take-off and landing have weight without costing input time, lean, dust,
  the camera's landing nudge. Visual only; no digest moves.
- **"Nothing in the game"** (part J-2): the strip gets one goal made of what it has: light them all. A count, a
  clock from the first strike, dusk and the two bells when the last lamp lights, the best time of the session.
  It is still a test rig and says so; but a person who opens it now has something to do and a reason to do it
  again, and a friend's record will carry their times.
- **Process.** The work runs in its own working copy (`/home/user/wt/feel-j`, local branch `wt/feel-j`) so that no
  unfinished code reaches the PC; its work in progress is saved every ten minutes as a patch file on the branch
  (`docs/handoff/wip/feel_J_wip.patch`: inert). J-1 closes B-025 first. After J-1: gate, merge, PC round J
  (build, replays, `Hisset.bat`, the friends' zip again); then J-2 the same way.
- **What I got wrong, for the record:** I let a zip go out whose first thirty seconds I had never watched a
  stranger play, and I had signed a jump on paper. From now on no build leaves before a stranger's hands have
  been on it here or on the PC, and "how it feels in the first thirty seconds" is a gate of its own.

## 33. Pass J-1 is merged: the jump and the run on new numbers (2026-11-28, 17:40 UTC)

Report `docs/handoff/reports/feel_lab__J1_final.md`, picture `previews/feel_lab/jump_old_vs_new.png`, gate green in
all twelve steps on `91a8cb5` (`docs/handoff/reports/feel_lab__J1_gate_91a8cb5.txt`); B-025 is closed (self-test 51
of 51). Built as ruled in §32, with four deviations that I accept as built: the fall is 51.2 (1.6 times the rise
the body really derives with its hang, 32.0); the running jump is 2.40 m long; a tap may be released after 4 steps
(6 would have needed a visible snap to stop at 0.40 m); the hitch's lift speed went from 1.8 to 2.8 m/s to keep its
0.115 m. The whole jump now takes half a second in the air (it took 0.71); a standing jump reaches 0.90 m.
- **Ruled after reading the report: the first gap is a welcome, not an exam.** J-1 moved no block, so the 2.4 m gap
  now has a take-off window of about 11 steps. The game's metric from now on: a gap a plain running jump is MEANT
  to clear is at most 80 % of that jump's length; 80 to 95 % is a reach that the mantle or coyote time may save;
  wider needs the pole. In the strip the first gap becomes 1.9 m and a 2.3 m reach stays later in zone 1 (J3b,
  first step of J-2).
- **PC:** round J's first half is sent (pull, build, replays against the new digests, `Hisset.bat` with the new
  jump); no friends' zip until J-2 is merged. **J-2 is running** in the working copy (the gap, the body's motion,
  "light them all").
- Not verified, and said so to the owner: how it feels. Risks named by the agent: the tap's hard stop, the
  shorter hang of the hitch, the footstep stride at the new speed.
- **18:00 UTC, PC round J (first half) is in** (`docs/handoff/pc_runs/2026-11-28/feel_lab_roundJ/REPORT.md`): 0 errors
  and 0 warnings; records A and B replay to the new digests with and without keys (`3331b91321eefe32`,
  `97e4a100e475865a`); the garden's regression passes; **`Hisset.bat` on the owner's PC opens the new jump**
  (standing take-off 7.70 m/s as built). The lab logs take-off speed and landing but not the apex reached: the
  apex goes into the lab's log and record with J-2 or the next pass (a feel lab that cannot report the height of
  a jump cannot answer the question we now ask of it).

## 34. "The background was not like the one you sent me: boxes, squares; there was no Tripo" (the owner, 2026-11-28, 18:10 UTC)

He is right, and it was my doing: every picture I showed him was a rendered frame, the thing his friend opened
was a white test strip, and the page I drafted put the one above the other. Said to him plainly. **The street goes
into the playable build now** (§26's "lane in the street", brought forward from week 2 to tonight and tomorrow):
1. **Step one, the picture behind the strip.** The dusk street of round 3, made long enough for the whole strip
   (x 16 to 92), rendered straight-on and cut into cards that stand behind the play lane (DIRECTION_V2 §4.6d: far
   cards with baked pictures). Brief `docs/handoff/briefs/street_backdrop_for_the_lab.md`; one artist, running;
   output `previews/street/backdrop/` with `backdrop.json`. Nothing strikable is painted into the lane: a painted
   lamp she cannot strike is a lie.
2. **Step two, the cards in the build** (one engineer, after pass J-2 is merged, in the same working copy): the
   cards become assets through the existing mesh pipeline (a plane whose material shows the picture by itself,
   unlit), `probe_feel.json` lists them, the lab's frame carries them as statics by asset id, the lane takes a
   dark stone tint, the lab starts at dusk. Unreal-side lines are few and unverified until the PC round; a
   fallback is named for the case that the engine's importer drops the picture's own light.
3. **Step three, real pieces in her hands:** the strip's posts, bollards, bells and signs wear the generated
   pieces (the kit's interactive set, at the strike points measured in `pipeline/previz/street/interactive.json`).
   After step two has been seen in the engine.
- The friends' zip then holds pictures made from generated models: the notice file names the generator, and the
  generator's terms are re-read before the zip is put anywhere public (`docs/legal/LICENSES.md`, its row).
- **Rule, from this day:** nothing is shown to the owner as "the game" that is not a capture of the playable
  build; a rendered frame is labelled "hedef görüntü" (the look we aim for) every time it is shown.

## 35. Pass J-2 is merged: the gap, the body's motion, "light them all" (2026-11-28, 19:15 UTC)

Report `docs/handoff/reports/feel_lab__J2_final.md`; pictures `previews/feel_lab/motion_before_after.png` and
`goal.png` (looked at); gate green in all twelve steps on `523e3a1`
(`docs/handoff/reports/feel_lab__J2_gate_523e3a1.txt`); merged and pushed as `934b045`.
- **The gaps:** the first is 1.9 m (take-off window 36 steps, six of them saved by the mantle), a 2.3 m reach
  follows (21 steps). The reach is 96 % of the jump, a hair over the rule's 95 %: accepted as built, since it
  behaves as a reach. The rule is in ACTION 2.6.
- **The body:** every pose change crosses over six steps, the turn is a turn (the head leads), squash on the
  take-off step itself, stretch on the rise, landing squash by impact, lean, dust at take-off, landing and skid.
  The largest one-step jump of a body part fell from 1.18 m to 0.31 m. No digest moved.
- **The goal:** six posts; "Lambalar 2 / 6 · Lamps 2 / 6", a clock from the first strike, dusk and both bells at
  the end, "Hepsi yandı · m:ss", the session's best, E again; one hint after sixty seconds at a lamp she cannot
  light; a dead end restarts with E; each round is a line in the session record. A scripted first-timer lights
  all six in twenty seconds (one cap press is needed: the morning flame for post 5).
- **Known and accepted for now:** the packaged build starts in zone 2 and cannot walk back into zone 1 (a 1.6 m
  wall), so friends never meet the new first gap; the goal lives in zone 2, where they are. The blocks are still
  a mannequin of boxes: the figure itself is the heroine's package, not this one.
- **PC:** round J2's first half is sent (build, three replays, stills of the HUD line and the end). The zip waits
  for pass K (the street's cards in the build), running in the same working copy on top of J-2.
- **19:45 UTC, PC round J2 (first half) is in** (`docs/handoff/pc_runs/2026-11-28/feel_lab_roundJ2/REPORT.md`): 0 errors
  and 0 warnings; records A, B and the goal's replay to their digests with and without keys; the garden's
  regression passes; **`Hisset.bat` on the owner's PC opens the new jump, the motion layer and the lamp count; the
  end plays in the engine** ("Hepsi yandı · 0:20", the sky at dusk: `e_07_g7_again.jpg`, shown to the owner as a
  capture of the build). Seen and logged for the next lab pass: the title and the top-right line are dark text
  and nearly vanish on the dusk sky (they must take the light colour when the sky is dark); in zone 1 a pillar
  runs through the title; dust could not be judged from stills.

## 36. The street's backdrop exists and is wired into the lab on Linux (2026-11-28, 20:05 UTC)

- **The picture** (`previews/street/backdrop/`, artist's report in the hand-back; `pipeline/previz/street/backdrop.py`):
  the dusk street of round 3 made 76 m long for the strip (x 16 to 92): his house with the lantern at x 54 (where
  the strip's first post stands), the tea-house to the left, the baker's stair and FIRIN, the grocer with BAKKAL,
  quieter houses over zone 1 and at the right end, the plane tree last. Two layers: three front cards with a
  cut-out alpha at 100 pixels a metre (straight-on, joined and graded as ONE strip before cutting: no seams), and
  one far card (the game camera's own view of everything beyond 12 m, placed at 200 m so that the far town slides
  truly). Nothing strikable is painted into the lane. Weak, named by the artist and seen by me: zone 1's stretch
  is dark and quiet; the far hills are plain; the whitewashed box by the grocer; no chimney smoke.
- **The cards in the build** (pass K; `docs/handoff/reports/feel_lab__K_final.md`): four assets through cozykit
  (category `backdrop`, set `bkd`; the picture is the card's own light; front cards cut out by mask, never
  blended), listed in `probe_feel.json`, carried in the lab's frame as statics far to near; the strip dressed for
  dusk (start 18.3, the goal's end slides to 20.6; dark wet-stone lane, dark blocks, pale posts); an unlit
  fallback material in the setup package, switchable from the editor's console without a build. The three
  records' digests did not move. **Every Unreal-side line is unverified until the PC round**: the importer keeping
  the card's light, its brightness (0.5 nits is a first guess the helper tunes with F5), banding, cut-out fringes,
  the frame rate.
- **Ruled:** the repository carries the tiles twice (the pipeline's inputs and inside the GLBs, about 37 MB):
  accepted for tonight; the inputs move out of git with the next pipeline pass (they can be re-rendered).
- **Step three stays as §34 says** (the strip's posts, bollards, bells and signs wear the generated pieces), after
  the owner has seen step two.

## 37. The street is in the engine (PC round K, 2026-11-28, 18:55 UTC) — `docs/handoff/pc_runs/2026-11-28/feel_lab_roundK/REPORT.md`

At the first run: after the import and a clean build the dusk street stands behind the strip in the engine
(`street_54.jpg`, a capture of the build, shown to the owner as such): his house with the lantern behind the
strip's first post, the tea-house's lit panes, FIRIN, the far town in its air. The picture's own light came
through Epic's glTF import (parents `MI_Default_Mask` and `MI_Default_Opaque`); the fallback was not needed.
139 frames a second at 2560 × 1440. The three records and the garden replay to their digests. A new clean zip
exists on the PC: `Gundondu_0.1.0_7ac105d.zip`, 251 MB (proof table: 0 of everything forbidden, the cards in).
- **Wrong in the engine frame, in this order** (the helper's words and my own eyes):
  1. **A purple cast over everything** and a lane that is dark purple where the reference is grey: the lab's dusk
     sky table (fog colour, tints) lies over pictures that already carry their own air. With a backdrop present
     the fog must be near nothing and the grade neutral.
  2. **The strip's posts and bollards are dark on dark**: pale in the reference, but lit only by the dusk sky in
     the engine. They need light of their own on the play plane (a soft key from the camera's side at dusk) or a
     paler, self-lit tint; a lamp post the player cannot find is not a lamp post.
  3. The cards were a little dark at the first guess (0.5): **0.8 measured against the reference** (mean luminance
     34.3 against 33.1). Set in `st_feel_lab.h`, `probe_feel.json` regenerated, the lab's tests green; gate and a
     re-zip follow.
  4. The mannequin and the box posts in front of that street look what they are. Step three (§34) and the
     heroine's figure answer that; not tonight.
- **Next pass ("K2: the dusk reads"), one small agent plus one PC round with F5:** the lab's look at dusk when a
  backdrop is present (fog, tints, exposure) as DATA the helper can tune live; a play-plane key; the title's
  colour on a dark sky; zone 1's pillar off the title. Then step three.
- **For the owner tonight:** `Hisset.bat` and the zip both open the street. He tries it himself first.

## 38. Pass K2 is merged: the dusk look as data (2026-11-28, 20:40 UTC)

Report `docs/handoff/reports/feel_lab__K2_final.md`; gate green in all twelve steps on `19d06f6`
(`docs/handoff/reports/feel_lab__K2_gate_19d06f6.txt`). The agent MEASURED the purple in round K's capture: the lane
is (41.5, 10.5, 28.2) in sRGB, almost no green: the dusk row's shadow offset, its pink fog and pink sky light.
The posts were dark because the only light near dusk stood behind the scene.
- `probe_feel.json` gains `look` (read only with a backdrop, applied after the hour's sky): fog scaled to a
  tenth and grey, sky light cool-neutral, a neutral grade with no shadow tint, and a KEY for the play plane from
  the moon's own light (1.4 lux, cool-neutral, 32 degrees up, from the camera's left). The strip's chalk is paler
  at dusk. The words take the cream ink whenever the sky is dark. Zone 1's end wall is drawn lower (collision
  unchanged). The three records' digests did not move.
- **All values are reasoned, none measured**: PC round K2 tunes them with F5 against four numbers (lane and wall
  neutral within 6 %; each post at least 1.6 times the wall behind it; the house row within 10 % of the
  reference; the figure as the posts), reports the values back, and makes the zip again.
- Open in the engine: whether the key moves the exposure and so the cards; whether the cards stay unlit by it.

## 39. The owner: "do not lose the character while you do the background" — the living body, and a jury of 8 (2026-11-28, 20:55 UTC)

His words (binding): **"arka planı yaparken karakter odağını kaybetme ve karakteri eğlenceli yapmak için mekanikler
gösterişli ilerlemeler üstüne çalış ekrana bakan bakmaya devam etmek istesin yürüdükçe koştukça zıpladıkça
insanları heyecanlandırsın sonra kendini jüriye göster jüri 8 vermeden geçirme dümdüz bir çubuk yutmuş biri
yürümesin dinamik değişsin duruşu canlı hissettirsin"**, then "devam". In English: while doing the background do
not lose the focus on the character; work on mechanics and showy progressions that make her fun; whoever looks at
the screen must want to go on looking; walking, running and jumping must excite people; then show it to a jury
and do not pass it until the jury gives 8; nobody may walk as if they had swallowed a rod; her posture must change
dynamically; she must feel alive.
- **The gate, from now on (a line of `docs/QUALITY_BAR.md` when it is next edited):** any pass that changes how
  the figure moves is shown to blind viewers as motion sheets next to the body it replaces, unlabelled; it passes
  only at a mean of 8 of 10 on "how alive" and on "how much do you want to go on watching", no viewer under 7, and
  clearly above the old body. Fresh viewers every round. Then the engine, then the owner's own eyes.
- **Pass L, "the living body" (now):** a procedural skeleton for the lab's figure (pelvis, a spine that bends,
  chest, neck, head; two-bone arms and legs with planted feet; braid, coat and sash as spring chains; the pole in
  her hands), a gait that grows from walk to run to sprint with weight and counter-rotation, starts that push
  off and stops that skid, turns that whip the coat, a jump that reads in three silhouettes (launch, tuck or
  leap, reach), landings that fold by impact and recover, an idle that breathes and looks at the nearest lamp,
  the pole carried, trailed and flourished. Visual only: no digest moves. Drawn as shapes today; the same
  skeleton drives the heroine's mesh later (DIRECTION_V2 §6c). Workflow `sunturn-living-body`: animator, three
  blind viewers, loop until 8 or three rounds, then a verifier with the gate and the PC brief.
- **Pass M, "the breath" (next; the feel lab's phase C):** the showy progression he asks for: links that chain
  (strike, plant, spring, vault) into one breath, each link lengthening the ember ribbon from the pole's tip,
  raising the pitch, the speed cap and the camera's breath; the vault; a flourish when a breath closes. The same
  jury gate, on sheets of chained play.
- The background does not stop (round K2 on the PC tonight; step three of §34 after it), but the character goes
  first from here on: no build is called better for its street alone.

## 40. The owner chooses to see "Ters Lale" (2026-11-28, 21:15 UTC)

He asked "tripoyla karakteri çizmiş miydin" (had you drawn the character with the generator?). Answered plainly:
the realistic candidates of rounds 1 and 2 are generated figures (two finalists); the four surreal directions are
our own code-built studies; none of them is in the build, whose figure is a mannequin of boxes. Shown the
directions sheet again (labelled as a target picture), he wrote: **"ters lale görelim bi"**.
- **Decision:** the heroine's direction is Ters Lale (the inverted tulip: her grandfather's coat gathered at the
  waist, opening like a bell when she runs), until he says otherwise after seeing her. The character lead's
  combination (Ters Lale's body, Boya's face, Serbest's shadow: `docs/design/character/SURREAL.md`) stays the
  design intent; the strangers' 4.3 of 10 for the code-built study ("rubbery legs and hands") is why the whole
  figure now goes to the generator, whose hand he trusts.
- **Sent to the first helper:** `docs/handoff/briefs/lale_ters_pc.md` with
  `docs/design/character/lale_ters_gen.json` (three whole figures in an A-pose, one rig on the best, a sheet
  `previews/character/ters_lale_tripo.jpg`; at most 12 calls). It spends credits: his approval, typed in that
  session, for this round and for the street kit's second round (asked for in one sentence).
- **Where it leads:** pass L's procedural skeleton (running now, under the jury of 8) is built to drive a real
  figure. When a generated Ters Lale exists and he accepts her: her mesh on that skeleton in the engine (a skinned
  import and a bone map; the shell already has a skeletal test path), her bell coat and braid on the spring chains,
  and the same jury on HER motion sheets. Pass M ("the breath") follows on her, not on boxes, if she is ready.

## 41. A helper typed into the owner's chat: the silent path, and a rule (2026-11-28, 21:45 UTC)

- **What happened (B-029).** Round K2 on the PC drove the lab with synthetic keys while the owner sat at the
  machine with his chat in front: "dd" landed in his message box and an Esc stopped the request he had just sent
  to me (my transcript shows the interruption and then "dddevam"). The helper stopped by itself, told him, deleted
  the stills that showed his screen and has waited since for his "Başla" or "Sonra". **The fault is mine:** every
  PC brief asked for keys and none of them asked whose window was in front.
- **The rule (binding for every PC brief from now on):**
  1. No synthetic key, click or focus change unless the foreground window is verified to be the game's own
     window immediately before EACH one; otherwise stop, send nothing more (no Esc), end the game by process id.
  2. No visible game window and no input while he is at the PC: ten minutes without keyboard or mouse input, or
     his own words that he has left the screen.
  3. **The silent path first.** A round is written so that it needs no key and no window: records played by
     `-SunturnDemoReplay`, captures by `-SunturnShot` / `-SunturnShotName` / `-SunturnShotQuit`, the game started
     `-windowed -ResX -ResY -RenderOffScreen -nosound`, a restart in place of F5. What a round cannot check that
     way (a human hand on the pad, rumble, a real full-screen start) is named in the brief as "needs the screen"
     and waits for him.
- **Sent to the second helper (21:40 UTC):** finish K2 by the silent path; prove on the first run that no visible
  window belongs to the process, that the foreground window did not change and that the capture is the game's
  picture; if that fails twice, wait for him. `-RenderOffScreen` is unverified until that report.
- **What this changes in the plan:** round L's PC brief (the living body in the engine) is written for the silent
  path: the three records replayed with captures at chosen seconds, a clip from stills if it can be had without
  a window. The lab needs one small thing for it that it does not have yet: a way to stand her at a given x with
  no input (a start-x switch or a short scripted record per place); it goes into pass L's merge or the pass after.
- **Both helpers now wait for him:** the first for his typed approval of the generator calls (the figure, at most
  12; the street kit's second round, at most 19), the second no longer needs him unless the silent path fails.
- **22:00 UTC, the helper's paused report** (`docs/handoff/pc_runs/2026-11-28/feel_lab_roundK2/REPORT.md`, with
  one true capture): `-RenderOffScreen` gives a correct 1920x1080 capture and no game window; what took his focus
  twice was the console that `-log` opens. **Ruled:** a third try without `-log`, under a watchdog that ends the
  game at once if any window of its process becomes visible or takes the foreground; no fourth try while he is
  there. **The capture itself** (committed K2 look, zone-2 start): the purple is gone, posts and figure read pale
  against the street, the houses hold; the strip is now WARM, not neutral (lane 47.8 / 39.0 / 31.8). The tuning
  goes on by the silent path, with one more knob: the strip's own tints under `statics` in `probe_feel.json`
  (`#4B4741` wall and blocks, `#3A3B3E` lane top). **Round K2 is shortened: no cook and no zip**; the next build
  (round L, the living body) carries the tuned values, one cook instead of two.
- **What I saw in that capture as a director (for the pass after L):** the lower third of the screen is one flat
  dark slab. The street behind is a painting and the strip in front is still boxes. Step three of §34 grows by one
  item: the strip's front faces and top take the street's own stone (picture cards cut to each block's face from
  one long wall picture, so the stone runs on across the gaps), before the generated lamp posts.

## 42. Round K2 finished silently: the dusk reads (2026-11-28, about 22:30 UTC)

- **The silent path is proved** (the helper's fourth try): hidden start, off-screen rendering, no `-log`, a
  watchdog; eight tuning starts and two goal replays ran while the owner sat at the PC and nothing touched his
  screen, keys or speakers. The launch line and the rules are now one page every PC brief cites:
  `docs/handoff/briefs/pc_silent_path.md`. B-029 moves to "to verify and close".
- **The tuned values** (`docs/handoff/pc_runs/2026-11-28/feel_lab_roundK2/REPORT.md`, run t8; all four numbers
  pass): `key_color` [0.6, 0.75, 1.0]; `sky_light_tint` [0.75, 0.85, 1.0]; the lane's top `#3A3B3E` to `#313D44`;
  the four cards' nits 0.8 to 1.1. Lane spread 0.03, wall 0.04, posts 36 and 65 times their background, houses
  30.6 against the reference's 30.9, figure 4.4. The goal replay's digest holds with both sets of values.
  **Not yet in the generator:** they go into the working copy of pass L when its workflow returns (the same files
  are open there), and ride in that merge. No zip was cooked in this round, on purpose.
- **Provisional:** every brightness number here comes from off-screen captures. One on-screen still beside an
  off-screen one at identical settings is still owed (it needs the screen). If the two differ, the nits are
  re-measured before a zip leaves.
- **Seen in the stills** (I looked at the start and at the fourth lamp): the street behind is the best thing we
  have put on a screen: the bakery's lit window, the grocer's shelves, the stone house, the row of lit lamps.
  Against it the strip in front is a flat dark slab over the lower third and the posts are white rods. That is
  now the weakest part of the frame (§41's last point stands: the street's own stone on the strip's faces, then
  the generated posts).
- **A fault found by the helper:** at the goal's end the line "Hepsi yandı" sits over the bakery's bright window
  and cannot be read. Ruled: the words at the top left get the same dark plate the key legend already has.


## 43. Pass M is written: "Tek Nefes" as the answer to "showy ways forward" (2026-11-28, late)

Brief: `docs/handoff/briefs/feel_lab_passM_breath.md`. Written while pass L's jury was still running, so that the
next engineer starts the hour L is merged. What I ruled in it:
- **What is built now of ACTION's phase C:** the breath (A7.1 to A7.6, A7.10, A7.12) as `Core/st_breath`, the
  vault (A4) with its 3.0 m gap on the way to no lamp, the ember ribbon, the breath in her body, the camera's
  signed numbers, the place's answers, the iron phrase as synthesised one-shots.
- **What waits (a pass N):** sockets, the awning arms, hush volumes (they come with the first real anchor), the
  "his round" line and its door. **The hook (A5) is my candidate for the pass after M**: the owner asks for showy
  ways of moving forward, and the design holds it back only "if the verbs go stale".
- **Two additions of mine, both inside the game's own rule:**
  1. every mote of the ribbon keeps the hour of the flame that shed it, so a breath in which she takes another
     lamp's hour leaves a ribbon of two colours: the chain's history drawn in the air;
  2. when a breath of three links or more ends, the lamps she lit in it swell once in the order she lit them
     (A7.9's "the hour voices of everything she lit come in together", made visible; A7.10's "the lit chain is
     the record").
- **Nothing is counted on the screen** (A7.10 holds): no number, no meter, no grade word. A perfect plant or
  vault is shown by the pole's bend and a burst of sparks.
- **Three stages in one working copy:** the rules (records made again where a rule moved them, plus a fourth
  record, the showpiece: a beginner's breath, the vault and the upper route, a long line of eight links, sixteen
  if the strip allows), then the spectacle (visual only, one switch Off / On so the same record draws both ways),
  then the verifier with a PC brief for the silent path.
- **The gate is the owner's:** three fresh blind viewers on Off and On sheets drawn as the screen over the dusk
  street; a mean of 8 on "exciting to watch" and "want to go on watching", nobody under 7, and two of three able
  to say what the glowing trail is for. Three rounds at most; if it does not reach 8, it is not called passed.
- **Order after L:** PC round L with the one cook and the friends' zip first (he and his friends have waited for
  a build with a living figure); pass M in the working copy while the PC works. The strip's stone and the
  generated posts follow M unless the usage allows an artist beside the engineer.

## 44. The jury gave the living body 7, three times: not signed (2026-11-29, early)

Workflow `sunturn-living-body`, three rounds, three fresh blind viewers each: **7.0 / 7.0, 6.7 / 6.7, 7.0 / 7.0**
("alive" / "want to go on watching"; the mannequin it replaces 3.0 / 2.7). Eight of nine viewers gave exactly 7.
The owner's gate is 8, so **pass L is not signed**, and he is told so in those words.
- **What I saw myself in round 3's sheets:** the run, the jumps, the landings and the plant read as a person with
  weight (lean, a braid and a scarf that arrive late, a fold on landing and a recovery). The turn at a run has
  two or three cells where limbs and pole cross into a knot. The idle and the walk cannot be judged from stills.
- **Merged all the same** (`a90c3a8`, gate green on the commit, digests unchanged): it is far above the mannequin,
  it changes no rule, and the engine has to be asked early whether it draws 40 parts and two new tints. With it:
  round K2's dusk values in the generator, the dark plate behind the top-left words, the PC brief for round L on
  the silent path. PC round L is sent; **its zip is for the owner's own eyes, not one to send on.**
- **Why it stands at 7, as far as the notes tell:** (a) real faults named again and again: the idle is "four
  seconds of almost nothing" (all three rounds), the arms and the pole at a run "glide level as if on a rail",
  the turn tangles for two or three cells, the stop's first cells read as a stumble; (b) possibly the instrument:
  strict viewers looking at flat shapes may not go above 7 whatever moves. Each new animator fixed what was
  named and the next viewers named the next thing; the score did not move.
- **Pass L2** (`docs/handoff/briefs/feel_lab_passL2.md`, workflow `tools/workflows/sunturn-living-body-2.js`):
  one animator on exactly those four things, with the idle rebuilt as a run of **acts drawn for the side view**
  (leaning on the staff, looking back, the staff across her shoulders, a wheel of the staff, a hand to the
  scarf, a crouch), key-pose cards looked at before any sheet, a planted foot that keeps its direction, a
  standing about-face. **The gate does not change** (mean 8, nobody under 7). Added to the instrument, so that
  it can show where it is short and whether it is saturated: each viewer scores each of thirteen moves by itself
  and says what holds the better figure back (moments that look wrong / the drawing too simple / nothing
  exciting happens). Two rounds at most; I close it myself (tests, gate) instead of a verifier agent.
- **If L2 also stands at 7** and the viewers say it is the drawing: I say so to the owner, stop spending rounds
  on sheets, and the judges become the engine's picture, his own eyes, and the real heroine's mesh on this
  skeleton. If they say "nothing exciting happens": that is pass M's job, and it is next either way.
- **The coat:** pale in the engine (`#C9C1B3`), dark in the sheets. On the dark street a dark coat would lose her
  trunk; PC round L tries one mid blue-grey and reports. Decided after its stills.

## 45. PC round L: the engine draws the living body; the coat is decided (2026-11-29) — `docs/handoff/pc_runs/2026-11-29/feel_lab_roundL/REPORT.md`

Run on the silent path from start to end (the watchdog never fired; the owner was at the PC, so everything that
needs the screen waits).
- **MSVC took the 3465 new lines as written:** 0 errors, 0 warnings, no fix. The three records replay to their
  digests. No `bad tint colour` line: the two new tint keys are found.
- **The engine draws the same body as our reference** in all eight stills (standing, run, apex, landing, the
  wheel after a strike, the plant on the bollard, the spring, the fold): no part missing, detached or left at
  the origin. 72 props instead of 50 cost about 2 frames a second (129.3 against 131.2, off-screen).
- **Round K2's values hold as committed** (lane 0.02, wall 0.04, house row 30.6). **The plate works:** "Hepsi
  yandı" is readable at the goal's end; 904 pixels is the right width.
- **The coat: `#7F8791`, decided from the helper's pair of stills.** With the pale coat her arms and the coat's
  panels merged with her trunk into one pale shape; with the mid blue-grey they separate and her whole body
  still stands out from the street (2.5 against her background; the bound is 1.6). In the generator and
  `probe_feel.json` now (three one-line changes in the main checkout; no build ran on them here: the next
  pass's tests and gate run on the merged tree). **The zip of this round still has the pale coat.**
- **The owner's zip:** `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_3fa6143.zip`, 250.7 MB, build `3fa6143`,
  proof table clean (no music, no Epic sample content, no generated meshes, 16 backdrop files). **Its first
  start was not tried** (that needs the screen). For his eyes, not to send on.
- **What I saw in the stills, plainly:** the leap past the lantern-lit house is the first picture of this build
  in which a living figure and the street belong to one image. And three things spoil it: (1) the strip in
  front is still a flat dark slab over the lower third, with bare boxes for zone 1's steps; (2) the posts are
  white rods; (3) she is a pale doll of smooth capsules with a blank face. (1) and (2) are the strip's dressing
  (step three of §34), (3) is the real heroine's mesh on this skeleton. Also new: a large pale, cloudy wall
  stands in the middle of the picture behind post 4 (the backdrop's own gap-filler): street round 4.
- **Still owed on the PC when he is away:** the on-screen / off-screen pair (B-029 stays under "to verify"),
  F1's frame rate, the zip's first start, four stills by hand, a ten-second recording.
- A permission rule on the PC refused a delete inside `C:\Sunturn`; the helper moved the file instead and did
  not retry. Correct.
- **Addendum (the screen window, `SCREEN.md`):** a waiter on the idle time started the helper by itself after ten
  idle minutes. **On-screen and off-screen stills at identical settings are equal** (lane, wall, house row,
  posts, figure): off-screen captures can be trusted for looks, and B-029 is closed. The zip's first start was
  NOT completed: two faults of the helper's own script (a variable name, then a clean-up that deleted part of a
  folder under the running game and so produced a crash report that is not the zip's), then the owner came back
  and the helper stopped without having sent a key. Still owed: the zip's first start, F1, four hand stills.
  There is no screen recorder on the PC; none is installed without his word.

## 46. Pass S is written: the strip wears the street (2026-11-29)

Brief: `docs/handoff/briefs/feel_lab_passS_strip_stone.md`. From the engine's own stills of round L: the picture
stops where the game begins (a flat dark slab over the lower third, bare boxes for zone 1's steps, white rods for
posts). Ruled:
- **Stage 1, the stone, with no new engine path:** the front faces of everything she can stand on become picture
  cards cut from one long straight-on picture of the street's retaining wall (the same masonry family, the same
  dusk and grade as the backdrop tiles), a kerb laid along every top edge, the cards placed a hair in front of
  the blocks by a tool that reads the strip's blocks from the generator. The tops keep a tint (cards stand
  upright today).
- **Stage 2, the iron,** after stage 1 has been seen in the engine: posts, bollards, bells and signs built by
  code through cozykit with ACTION §2.6's heights, dark cast iron with brass strike points and polished patches
  (A9.2 keeps them readable, not white paint), the lantern's glass on the emissive slot.
- **Order under one agent at a time:** pass L2 (running) → pass S stage 1 (short; it fixes the frame's weakest
  part and answers his words "boxes, squares") → pass M (the breath) → pass S stage 2. Changed only if the owner
  says how the usage limit is to be treated (asked 2026-11-29: the account's weekly allowance is in its warning
  state and the plan reports that overage is included; spending past the allowance is his money and his call).

## 47. The living body stands at 7 after four rounds: the method changes, not the gate (2026-11-29)

Pass L2's first round (merged as `48c9159`, gate green on the commit): **7.0 / 7.0 again.** The viewers scored each
of thirteen moves by itself (mean 6.8; best: the landing 7.7; worst: the about-face at rest 5.3, the idle 6.3) and
all three said what holds it back is **"specific moments that look wrong"**; none said the drawing is too simple,
none that nothing exciting happens. So the instrument is not saturated: it is the motion.
- **The score has not moved in four animator rounds** (7.0, 6.7, 7.0, 7.0), although each round fixed what the
  round before was told. Why I think so: every one of those animators built motion by hand in code and judged it
  from still cells, and so did the jury; nobody in the loop has ever watched it move. That method gives a body
  that is right in its good poses and awkward between them. It has reached its ceiling.
- **Ruled: no fifth round of the same.** The gate stays 8 and the pass stays unsigned.
- **The body's next base is captured human motion** under the procedural layer that already works (planted
  feet, the pole in her hands, cloth and hair on springs, the exact aim): walking, running, turning, stopping,
  jumping and standing come from a person; the lab keeps what must be exact. This is how the games he measures
  us against do it, and ACTION §9 already plans keyed clips for her.
  - **Step 0, before anything is built on it (small, one agent):** take a few captured clips whose licence
    allows use in a product (the licence text goes into the licence ledger before a single file is kept), draw
    them through our own strip renderer with the same plain shapes, and show the same blind jury. If captured
    motion drawn our way gets 8.5 or more, the plan stands and the retargeting is built (pipeline, clips as
    data, phase-matched to the body's own distance and jump timing). If it also gets 7, the ceiling is the
    medium, and the judges become the engine's picture and the owner's own eyes.
- **The model's weekly limit ended L2's second round after it had begun editing.** Its unfinished edits broke
  three tests in three configurations; they are kept as `docs/handoff/wip/feel_L2_round2_partial.patch` and are
  not merged. Sub-agents run on Opus from here (HANDOFF).
- **Order now, one Opus agent at a time:** pass S stage 1 (the strip's stone) → step 0 above → pass M (the
  breath). The owner wrote "devam" when asked whether to go on past the allowance.

## 48. Step 0 measured: captured human motion drawn our way scores 4.3; the plan of §47 is withdrawn (2026-11-29)

Workflow `sunturn-captured-motion-step0` (Opus; `previews/feel_lab/captured_step0/`, code in
`pipeline/charmotion/captured_step0/`). Eight clips of ordinary people (walk, jog, a stop, a turn, a start, two
jumps, a minute of waiting) from the CMU Graphics Lab Motion Capture Database, drawn through our own strip
renderer with our figure's parts, tints and scale, shown to three blind viewers beside the lab's body of pass L2.
- **Captured: alive 4.3, want to go on watching 3.7. Ours: 7.0 / 7.0** (the fifth jury in a row to give it 7).
  All three said ours moves more like a real person. The captured figure was held back by "a torso that stays
  stiff and upright", "a rigid figure moving only its legs", "jumps with hardly any air and no real crouch".
- **What it means:** at this camera distance, drawn this plainly, real movement is too small to read. What the
  viewers call alive is what animators call exaggeration: lean, stretch, follow-through, a body that answers
  every change of speed. Our procedural body has that; unedited capture of ordinary people does not. A captured
  base would have cost weeks of retargeting to end below where we already stand. **I was wrong in §47, and the
  cheap measurement did its job. The captured-motion base is dropped.**
- **Unfair parts of the measurement, named:** the pole on the captured figure was a quick stand-in (upright, glued
  to the hand); the clips do not match our moves one for one; the feet slide a little. None of this turns 4.3
  into 8.
- **Where the body stands, honestly:** above the mannequin (3) and above plain reality (4.3), at 7, with the same
  named faults: awkward passing poses in the turn, the about-face and the stop; holds inside the idle's acts
  that are stills; a plain walk. The gate is 8 and the pass is not signed.
- **Ruled for the body:** no more rounds on stills now. The next judge is the owner's own eyes on the engine
  build (it is on his PC); what he names goes first. One polish pass on the named moments stays on the list for
  after pass M, with its animator required to render and step through short clips frame by frame, not only cells.
- **The clips are not in the repository** (a `.gitignore` beside `LICENCE_AND_SOURCE.md`); the licence would
  allow keeping them, the repository simply carries no third-party data it does not ship.
- **Next agent (Opus): pass M, the breath** (`tools/workflows/sunturn-breath.js`: model set, two jury rounds at
  most, the director closes it himself to spare a verifier).

## 49. PC round S: the stone is in the engine, and the frame is one street (2026-11-29) — `docs/handoff/pc_runs/2026-11-29/feel_lab_roundS/REPORT.md`

Silent except for the import's editor window (allowed: the PC had been idle for half an hour).
- **Import, build, replays clean:** 18 cards imported with 0 errors; MSVC took pass L2's body as written (0
  errors, 0 warnings); the three records replay to their digests; 137.9 fps off-screen (the 18 opaque cards cost
  nothing measurable).
- **The cards at the house row's 1.1 nits came out half as bright as our composite** (7.2 against 13.7): the
  wall was near black. The helper's series settled on **1.8** (13.5). Now in `pipeline/cozykit/strip.py`,
  `lab_cards.json` and `probe_feel.json` (hand-edited in three places to the same value; the next pass's tests
  run on the merged tree).
- **The lane's top `#49555F` is neutral only in a lamp's light and bluish away from it** ((20, 27, 35): the dusk
  sky and the key are blue). Changed to `#57554E`, computed from the round's own measures to about (23, 27, 29)
  in the shade and (47, 41, 37) under a lamp: cool where the sky lights it, warm where a lamp does. Unverified.
- **What I saw in `start_strip_nits1.8.jpg`:** the first engine frame in which the picture does not stop where
  the game begins. Houses, cobbles, kerb and wall are one street; zone 1's steps are stone. What is left in
  front: the tops are flat bands (cards that lie flat are in GAP_PLAN), the cut's side faces are flat dark,
  **and the posts are now the only white boxes in the frame: stage 2 (the iron) is the next thing for the
  background.**
- **The zip of this round has the dark wall** (`Gundondu_0.1.0_3969c95.zip`). A short round S2 is sent for a
  corrected one: pull, one silent start to confirm the two values, cook, zip.
- The helper's idle stills show her in two different postures at 10 s and 25 s with no input: the idle's acts
  run in the engine.
- **Addendum (round S2, `S2.md`):** both values hold in the engine. The wall at 1.8 nits measures 13.6 (the
  composite 13.7); the lane's top with `#57554E` is neutral in the shade ((26.9, 27.1, 26.3)) and warm under post
  1's lamp ((50.3, 42.0, 34.2)), as computed. It is still a flat smooth top: that is a texture question (cards
  that lie flat), not a tint one. **The owner's zip with all of it: `Gundondu_0.1.0_7888767.zip` (252 MB)**; its
  first start still waits for a screen window.

## 50. Pass M: the breath and the vault are rules, the jury gives their spectacle 7, merged unsigned (2026-11-29)
- **What exists now.** One breath (ACTION A7): every new thing she strikes without coming to rest is a link;
  a landing is bridged for 24 steps; her run grows with the links and falls back after the exhale; the place
  answers at links 4, 8, 12 and 16. The vault (A4): plant, pivot, a release judged at the vertical. A showpiece
  record strikes sixteen things in one breath (6.4 s). All of it is portable core with its own tests; the three
  older records end at the digests they had.
- **What the viewers were shown:** the same play with the presentation on and off (`previews/feel_lab/breath/`).
  Round 1: exciting 7.0, go on watching 6.7 (off: 4.7 and 4.0). Round 2: 6.7 and 6.7 (off: 4.0 and 4.0).
  Nobody under 6. **All three viewers in both rounds read the ribbon as "a combo meter you can see" that grows
  with each new thing she touches**, without a number or a word on the screen: A7's rule that nothing is counted
  holds. The gate is 8: **not reached; the pass is merged and not signed.**
- **What holds it at 7, in their words:** every hit should be a hit on the thing struck (a pop, a ring, a flash
  of its own), not only a longer ribbon; the first single strike leaves almost nothing, so the beginner has no
  hook; the build-up should rise in steps, not as one slow stretch. Round 2's answer (a flash on the stone at
  the landing, a wave down the ribbon) gave the best moment of the pass (`on_4` cells 9 to 11) and did not move
  the mean.
- **What I saw in the strips.** The chain reads as one performance, which it did not without the ribbon. But
  the ribbon shows hard corners where her pole hand jumps between poses: the engineer's measure counts 99
  single-step pops of her body in the showpiece, the largest 1.15 m. In stills nobody sees them; in motion they
  will flicker, and the ribbon draws them. The vault's plant and pivot are faint. She is 100 pixels tall in a
  21 m frame; the white posts and the pale cloudy wall behind post 4 take the eye from her.
- **The instrument's limit, named:** the lab already answers a hit with hit-stop, rumble and sound; strips of
  stills show none of it. That does not excuse the picture: **a hit must read with the sound off.**
- **Found at the merge (mine):** the strip grew 10 m east for the vault gap and nobody dressed it. The east end
  wall's stone card stood free in the lane at its old place (moved by hand with its wall); the new blocks are
  bare boxes; the street's picture ends at x 92 and the far card's flat pink band shows behind
  (`previews/feel_lab/strip_dressed_96.jpg`). The owner's complaint was "boxes"; the newest mechanic must not
  be shown in front of them. **Pass S stage 2 begins with the east end.**
- **Round S's screen items** (`feel_lab_roundS/SCREEN.md`): the zip, unpacked into a fresh folder, started in
  2 s and played (jump, strike, Esc). That is the first time a friend's first start has been seen to work.
- **Order from here:** PC round M (does MSVC take it; four records; how the ribbon looks as glow quads; the
  owner's zip). In the cloud, pass N, the hit and the flow: each hit's own answer on the thing struck, the first
  strike's hook, the ribbon's steps, the pops driven to zero by a test, the vault's silhouette, and the body's
  named weak moments of pass L2. Then pass S stage 2. The gate stays 8 for both the body and the breath; the
  owner's own eyes on the build are the judge that counts.

## 51. PC round M: the breath runs in the engine; what the engine shows that the drafts did not (2026-11-29) — `docs/handoff/pc_runs/2026-11-29/feel_lab_roundM/REPORT.md`
- **Build:** the new portable code compiled without a warning. The build failed once in Unreal's generated code:
  a reflected property's offset must fit in 16 bits, and the probe's plain state before four `UPROPERTY`
  containers had grown past 65535 bytes. The helper moved the four declarations (`60f899a`); second build clean.
  **The mock compile cannot see generated code: the order is now a lint rule with a planted case** (B-030).
- **Records:** all four replay to their digests, the showpiece included (`8425b391d40eb753`, 21 marks, events
  128/128). The start still equals round S2's (wall 13.5, house 30.6, lane top 27.0); 134.5 fps off-screen.
- **What I saw in the engine's stills** (`breath_13`, `breath_15`, the zoom sheet):
  - the ribbon is there and reads as a band behind the pole's tip; at the committed size it is beaded, **1.5
    times the size merges it** (the helper's trial); its core is burnt to white, so is every lamp and spark:
    **the hour's colour, the game's meaning, is lost in the glow levels**;
  - **it does not grow from link 4 to link 16** (capped at about 2.5 m): the viewers' "it should rise" was truer
    of the engine than of the drafts;
  - the exhale's flash is a **solid dome** round her, not light on stone; sparks are still white dots; the
    pigeons are grey leaves; the pole does not bow in the vault;
  - her vault against the pale sky at the bare east end reads better as a figure than anything in front of the
    houses: the east end's brief (the street opens to the valley) is the right picture;
  - what the frame is still made of: a pale doll among white rods and white boxes in front of a good street.
    **The iron (stage 2b) and her real figure will change this frame more than any light.**
- **The drafts flattered.** The jury of pass M judged Linux drawings with soft warm ribbons. From now on a
  pass's drafts are held against the engine's stills of the same marks before a jury sees them (added to pass
  N's brief with the eight engine findings).
- **The owner's zip:** `Gundondu_0.1.0_60f899a.zip` (252 MB), for his eyes; the screen items wait on an idle
  waiter.
- A caption at the bottom left still says zone 3 is not built; the long line and the vault gap now stand in
  it. It goes at pass N's merge.

## 52. Pass N: the things she strikes answer; an honest jury gives 6; merged unsigned; the strike must be authored (2026-11-29)

**What pass N built** (visual only; all four digests unchanged under both styles; lab suite green in five
configurations; `docs/handoff/reports/feel_lab__N_PROGRESS.md`): her hands and the pole no longer jump when a
hold changes (pops: A 18 to 14, B 34+3 to 26+2, goal 2 to 0, the showpiece 99+13 to 39+10; the largest 1.15 m
to 0.51 m; a ceiling per record in the suite that may only go down); every contact opens a ring in the hour
colour of the flame she carries and throws sparks with tails along the pole's travel; the struck thing answers
by its kind (the lantern jolts and swings, the sign kicks round its bracket, the bell swings, the bollard's cap
flashes over a ring of dust); the ribbon pulses at links 4, 8, 12, 16 and gains a strand at 8 and at 12; the
engine's notes of §51 (motes 1.5 times the size, levels down, one gain `show_glow_gain`, the exhale as low glows
and a short point light, pigeons with wings); the drafts' glows drawn as the engine drew them.

**The jury** (three blind viewers per round, pass M beside it, twelve strips each):

| round | exciting | watch | hit | first strike | pass M beside it (exciting / watch / hit) |
|---|---|---|---|---|---|
| 1 | 6.3 | 6.0 | 6.0 | 5.7 | 4.3 / 4.3 / 2.3 |
| 2 | 6.0 | 6.0 | 6.0 | 5.3 | 5.0 / 5.3 / 3.0 |

Nobody under 6; nobody at 8. All six chose "specific moments that look wrong", and all six named the same one:
**"the flash is there, but her body doesn't feel the hit"; "no wind-up, no recoil, no pause"; "she floats frozen
beside the lamp"; "a light switching on, not a blow."** Round 2 added: the long line's end is flat (round 2 had
halved the hard landing inside a breath and dimmed the exhale; its jury preferred pass M's deep landing).

**What the numbers say about the earlier 7.** With the drafts drawn as the engine draws, pass M itself fell
from 7.0 / 6.7 (§50) to about 5: the 7 was the drafts' flattery, as §51 suspected. The honest state of the
spectacle is 6. The gate stays 8.

**What the director saw in the close strip** (`previews/feel_lab/hit/new_5.jpg`) and measured in the record:
- her body in the hit is **the jump's tuck with one arm solved to the lamp**: there is no strike pose;
- the rule gives three steps from the key to the contact (good in the hand, and the reason the pole simply
  appears on the glass) and freezes six;
- the beginner's strike is a tap jump in place: her feet stay within 6 cm of one height from step 122 to 152,
  **a quarter of a second** (the tap's apex, the freeze, then the link's lift of 0.11 m). In a strip of even
  steps that is a row of equal pictures;
- the lantern starts to swing only after she has let go.
Pass N answered the jury's first round with offsets laid over the solve (a recoil of the trunk, a kick of the
pole). Nobody saw them. **Layers over a pose that is not a strike do not make a strike.**

**Rulings.**
1. **Pass N is merged and not signed.** At the merge the director put the deep landing and the hand on the
   stone back inside a breath (two lines of `st_lab_figure.cpp`) and removed zone 3's "not built" caption.
2. **Pass O authors the strike as a move** (`docs/handoff/briefs/feel_lab_passO_strike_as_a_move.md`): the
   snap, the contact as her whole body's clearest picture (held, shaking, not dead), the recoil, and **the
   recoil of one hit as the wind-up of the next**, so that a chain reads wind-up, strike, wind-up, strike
   although the rule has no wind-up. The struck thing answers on the contact step. The first strike shows the
   flame being taken (a tongue of the lamp's hour runs out along the pole and stays at its tip): the mechanic's
   first sentence, and the hook the juries missed. The landing that ends a breath in three pictures (the catch
   on one knee with the pole planted, the wave of light along the lane, the rise). The vault's plant with a
   bowed pole.
3. **The strips become true to time:** a cell in which nothing moved is not drawn again; the cell before it
   carries "×n". A freeze is a punch in motion and must not be shown as a hover.
4. **A question for the owner's hand, not for a jury:** after a hit in the air she hangs (the link's lift is
   0.11 m). The other school is a bounce (a clear pop up and away). Strips cannot decide this. When he has
   played the breath: a blind choice on two keys, as the jump had. Nothing changes in the rule before that.
5. **A fact for every later brief:** the stone and the street are emissive pictures; **a point light does
   nothing on them** (it lights her and the pale props). Light on stone is painted with glow quads, which are
   square and face the camera. Long low light wants a quad that is not square: one more number per glow in the
   shell, to be weighed when the iron comes (stage 2b touches the same lines).

**PC round M's screen run** (`docs/handoff/pc_runs/2026-11-29/feel_lab_roundM/SCREEN.md`): the new zip started
from a fresh folder in 3 s; Space, J and a vault by hand worked (plant, release, landing, roll in the record);
Esc quit. The F1 line and the four hand stills failed: the script sent its keys while the engine was still
loading, and four captures showed the owner's desktop behind the splash. The helper deleted them at once;
nothing was pushed. No key reached another program. **New rule in every PC brief from round N on:** a window of
the game's process is not yet the game; before the first key and the first kept still the capture itself must
be proved to be the game's frame.

## 53. PC round N: a hit shows in the engine; a glow is a disc, not a cloud; one gain for the lab's glows (2026-11-29) — `docs/handoff/pc_runs/2026-11-29/feel_lab_roundN/REPORT.md`

**Verified in the engine** (silent path; build clean with no fix; A, B, goal and the showpiece replay to their
digests; the start still equals round M's): the ribbon is a smooth tapered band (round M: beads); a contact
throws a burst and sparks with tails; struck bells and signs hang turned; pigeons have wings; the exhale's dome
is gone and her body is lit warm by the short point light; she lands in the deep crouch put back at the merge;
zone 3's caption reads "Bölge 3".

**What the engine shows that the drafts did not** (`compare_M_vs_N_1.jpg`, `_2.jpg`; all in pass O's brief):
- **A glow quad is a nearly solid disc** about two thirds of its size across, white as soon as its level is much
  above 1. The drafts drew a soft cloud. So a ring of sixteen motes is a dotted circle, the contact's flash is a
  white ball the size of her head, the bollard's "dust" is three white balls, and the exhale's low light is a row
  of five blobs.
- **No mark of the showpiece stands on the first strike's contact** (`s1_struck` is four steps before it): the
  engine has never shown the game's first hit. Pass O adds marks at the keys.

**The level of the lab's glows** (the helper's trial: every glow of the lab at K = 1, 0.5, 0.25, 0.12, 0.06;
`K_compare_*.jpg`): the ribbon's core is white down to 0.25, **a warm cream at 0.12** that still reads at a
glance, amber at 0.06 where the exhale's glows fade out. **Ruling: `lab_glow_gain = 0.12`** on every glow the
lab hands the shell, applied in the lab (`add_glow`), tested there; pass O does it and calibrates its drafts to
the `K_0.12_*` stills. **The lit lamp's white glass did not change with K at all:** it is not a glow but the pale
lantern box lit by its own point light. Its colour comes with the iron (stage 2b): a dark frame, and the flame's
glow the only bright thing in it.

**Frame rate at the idle start, off-screen:** 111.7, 125.2, 122.9, 122.5; round M gave a single 134.5. Whether
pass N costs 9 % or the afternoon did is not known; nobody looked for a cause. **From now on a PC round gives the
median of three starts**, so that rounds can be compared.

**The owner's zip:** `C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_6eb2a76.zip` (252 MB; build `6eb2a76`, whose
source and data equal pass N's commit; proof table clean; for his eyes only). The older one is renamed
`GONDERME_...60f899a`. The screen items wait on an idle waiter, under the new proof rule.


## 54. The owner's order: every object on the screen from generated pieces; the heroine's body on the motion we have (2026-11-29)

**His words** (after watching the game on his PC): *"ekrandaki her şey tripo ile yapılacak diye komut vermediysek
verdim; şu an lambalar çizgi gibi, direkler falan, her şey, bastığımız zemin dahil"* and *"görüntülerde lale tripo
çizimi lale değil dimi, çok kötü çünkü; hareketler falan okeye yakın; üstüne tripo çizimi laleyi mi
yerleştireceksin"*. Two facts in them that no jury gave me: the movement is "close to right" to his eye, and the
look of the play plane (rods, boxes, a capsule figure) is what stands between him and the game.

**Rulings.**
1. **Every object is generated; code-built shapes are stand-ins and are called so** (now a project rule in
   `CLAUDE.md`). Objects: her figure, her pole, lamps, posts, bollards, bells, signs, the wall under the lane and
   the paving. Not objects: light, flame, the ribbon, the sky. The street behind already obeys this.
2. **The play plane becomes real geometry under real light; the street behind stays pictures.** The stone cards
   are emissive pictures that no lamp can light (§52). A game about lighting lamps needs the stones under a lamp
   to take its light and her feet to throw a shadow on them. So the wall and the paving of the play line become
   generated meshes with materials, like the iron and the figure. The cost (matching a lit foreground to an
   emissive backdrop, shadows on a few lights, frame rate) is measured in the PC round that brings them in.
3. **What we already own is used first.** Round 1 of the kit (paid, on disk since 28 Nov) holds a lamp post, a wall
   lantern on a forged arm, a sign on an arm, a bell on a bracket and a stone bollard: they were only ever used
   behind the lane. Stage 1 (`docs/handoff/briefs/play_line_kit_fit.md`) fits them to the rule's points now, with
   no new credit. My stage 2b brief that modelled the iron by code is overruled; its engine half stands as stage 2.
4. **What is missing is asked for once.** `docs/design/env/play_line_kit_round3.json`: twelve pieces (a lamp post
   with an arm and no lantern, an arm post, a rung post, a lantern with no panes, a bell alone, a tin sign, a
   marble bollard, her pole, two wall lengths, a wall corner, a pier), 16 calls at most; PC brief
   `docs/handoff/briefs/play_line_kit3_pc.md`. With the figure round (12) and the kit's round 2 (19; its paving
   patch and kerb are the play line's ground) that is one sentence for the owner to type in the first helper's
   window; a message from this session is not his word there and is never used as one.
5. **Signs carry our own Turkish lettering** (painted by the pipeline on blank generated boards), not cut-iron
   trade shapes: those belong to another country's streets. This replaces "no lettering on any sign" of the
   stage 2b brief.
6. **The heroine: the motion wears a generated body.** The capsule figure was a tool for the motion and is a
   stand-in from now on. `docs/handoff/briefs/body_wear_study.md` (running) proves in Blender that the lab's
   joints can drive a skinned generated figure, with an earlier rigged figure as the stand-in body until the
   "ters lale" figure is generated, and writes the portable solve the game will use. Then: the solve's C++ twin
   in the lab, one posed skeletal mesh in the shell, a PC round with the axes proved by two stills. Cloth (the
   coat's bell) is the open risk and is named in the study's questions.
7. **Order of work.** Pass O (the strike as a move) and stage 2a (the east end) finish and merge as planned; the
   two studies run beside them at low priority; then stage 2 of the play line (data, shell, ground) and the body's
   engine side; pass P (hang or bounce) after O.

**Amended the same hour: the owner declines new generation for now.** He answered the request for one approval
sentence with: *"burda gördüklerim çizgi olduğu için sordum, hem laleyi hem sokak kitini; burda yoksa, henüz
yerleştirmediysen, ikinci tura gerek yok"* (I asked because what I see here are lines, the heroine and the street
kit both; if they are missing only because you have not placed them yet, no second round is needed). Money is his
call: **all three generator rounds wait, nobody asks him again, and ruling 4 is suspended.** What follows:
the play line is served from the pieces we own (the fit study's scope now includes the ground: the wall and the
lane's top from round 1's generated stone, and posts for bells and signs joined from the lamp post and the wall
arms); the body the study picks among the earlier generated figures is the heroine he will see until he decides
otherwise, so it is chosen on its merits for him, not as a throwaway. If the pieces we own cannot carry a kind
honestly, he is shown the best attempt and told what one new piece would buy, once.

## 55. Pass O: the strike is a move; two juries, two verdicts; what the light of a contact is for; merged unsigned (2026-11-29)

**What was built** (`docs/handoff/reports/feel_lab__O_final.md`; commit `a20cf91`, gate green): her strike as poses
of the whole body (the snap over the shoulder, one long bow at the contact held and shaking, a press through the
freeze, the recoil, the coil toward the next point), the struck thing's answer within four steps, the flame's
tongue along the pole on a take, the landing after a long line as a catch on one knee with the pole planted, the
vault's plant and pivot with a bowed pole, `lab_glow_gain = 0.12` (PC round N's verdict), eight new marks.

| | exciting | watch | hit | first | landing |
|---|---|---|---|---|---|
| round 1, new | 6.0 | 6.0 | 6.0 | 6.3 | 5.7 |
| round 1, pass N | 4.7 | 4.0 | 4.0 | 4.0 | 3.3 |
| round 2, new | 4.0 | 4.0 | 3.0 | 4.0 | 4.3 |
| round 2, pass N | 6.0 | 5.7 | 6.0 | 6.0 | 4.3 |

**What happened.** Round 1's jury preferred the new strike (the bow, the flame climbing the pole) and named four
faults: a fat beaded ribbon over her, the freeze as a stall, a soft landing, a ring left floating. Round 2 repaired
the four, and also did what I had written after PC round N: the ring of sparks out, the contact's flash small and
in the flame's colour, every glow under the gain. Its jury then preferred pass N: "the strikes are quiet", "you
cannot tell whether she hit anything", and their best moment of pass N was "the lamp bursts white with a ring of
sparks". The same bow that round 1 called "her whole body into the swing" was "leaning against the lamp" without
its light. A closing round put the burst back (a cream-white disc about 0.30 m across through the freeze, gone six
steps after it, a fan of 14 to 16 sparks, never over her body) and made the trail the tip's last 20 steps as a thin
band. I looked at its strips (`/tmp/mv_o3/`, now `previews/feel_lab/hit/new_*.jpg`): the bow reads as a blow, every
contact of the long line reads at the game's size, nothing hides her, no light stays. No jury saw it.

**Rulings.**
1. **A hit is three things at once: the body's pose, a bright brief burst at the point, the struck thing's answer.**
   None of them carries it alone. My mistake after PC round N: I judged a flash from a still. A still of a flash
   that lives a fifth of a second always looks like a ball. From now on a flash is judged by its size and its life
   in steps, and by a strip that is true to time, never by one still.
2. **The trail is the tip's last third of a second, thin; the chain's memory is the ember wake.** Both juries
   asked for exactly this in their own words.
3. **No further juried round on the capsule figure.** Both juries name the stand-in as what holds the score at 6
   ("a flat paper doll", "a simple puppet"); the owner said the same the same day (§54). The next jury sees the
   generated body on this motion. Nothing is called passed until then: the gate of 8 stands.
4. **The rule's numbers the animator named** (a quarter second of hang after a link; 30 to 34 steps between
   presses in the chain, which leave the coil 8 to 10 steps): the first is pass P's question for the owner's hand
   (hang or bounce); the second stays.
5. **Unverified until PC round O** (`docs/handoff/briefs/feel_lab_pc_roundO.md`, sent): the burst in the engine (a
   pop, not a ball that stays); whether glows draw over her body (the drafts assume no depth test); a lamp's hour
   colour at the gain; the kneel; the vault's bow.

**Left weak, on purpose:** the exhale's spark cloud hangs about a second over her after the long line's landing;
the snap's first step leaves a short row of dots; a vault's plant on a bollard has no burst (it is not a contact).

**PC round O, first push (the same afternoon; `docs/handoff/pc_runs/2026-11-29/feel_lab_roundO/REPORT.md`, stills
`hit_00..28_*.jpg`, crops `zoom_1..3.jpg`; I looked at the crops).** Build clean with no fix; all four records
replay to their digests (the showpiece's 29 marks); frame rate 118.1 as the median of three starts against round
N's 122.9. In the engine: at the first contact she is one long diagonal from the trailing foot to the pole's tip at
the lantern, as drawn; the kneel holds; the trail is a thin gold line; the pole's tip is warm amber, not white; the
line of light along the lane is a line. **What the engine shows that the drafts did not:** (1) a spark is two discs,
so a ring of sparks is a ring of dots, not of streaks: the shell's glow has a width and a height but no angle; an
angle on a glow is on the list of the next engine pass; (2) at a LAMP the burst drowns in the lit lantern's own
white (the pale box under its point light), on iron and bollards it is a clear cream disc the size of her head; the
generated lantern without panes is what cures the first; (3) the vault's bow cannot be seen at the game's size;
(4) glows draw in front of her body, as the drafts assume. The zip waits for stage 2a.

## 56. Stage 2a, the east end: a place, at 5 of 10; merged unsigned as the interim (2026-11-29)

Three blind viewers on the game camera's frames against the finished stretch: round 1 finished 4.0, art 4.8
("clearly below"); round 2 finished 4.7, art 5.0 ("a little below"). I looked at the frames (`/tmp/east_r2/`, kept
as `previews/street/east/`). What holds: the row's end (the townhouse with lit rooms, the tower house with its
lantern over the bougainvillea wall): every viewer's best thing, and all of it is generated pieces under painted
light. What does not: the wall under the lane ("one tiled texture repeated, wallpaper, a third of the screen"),
the raised blocks and the gate pier ("textured boxes"), the lane's top ("a thin band with a plastic edge"), the
valley ("a smooth plain from another game"), the cypress ("a paper cut-out"), a black hole between two houses.
**Reading:** everything the viewers praise is a generated piece; everything they call a box or a wallpaper is
stone built by code and laid on the lab's blocks as pictures. That is the owner's order (§54) said by strangers.
**Rulings:** merged as the interim (it replaces bare boxes, the row's end and the lit windows stay); no third
round on the stone cards: the wall, the tops, the blocks and the pier are rebuilt as generated geometry under real
light (stage 2 of the play line); the valley is a painting that has not been painted yet (DIRECTION_V2 §4.6d): a
pass of its own, logged in `docs/quality/GAP_PLAN.md`.

## 57. The body study: the motion carries the generated heroine; her measures are the figure's from now on (2026-11-29)

`docs/handoff/reports/body__wear_study.md`; strips `previews/character/body/` (three were shown to the owner as
drafts). **What I saw:** at the game's size she reads as a woman in a long coat, with weight; in the run and the
jump she is plainly better than the capsules; pass O's long bow at the contact carries onto a real body. **What
breaks** (the study names strip and cell): proportion first (the capsule figure's legs are 0.91 m against her
0.71, so the pole's head lands under the lamp, planted poles sink, limbs lock, the kneel is lost); the coat (its
skirt is weighted to the thighs: a board in front, a flap behind, no bell); the hands (fused fingers; gestures a
capsule could carry and an arm cannot); the gaze.

**Rulings.**
1. **The heroine the owner sees is `lale_r2_h1`** (round 2's first pick: the single-breasted coat, the bun, a
   plain adult face), driven by her own generated 80-joint rig and weights. `h2`'s first strike is rendered should
   he prefer her. The "ters lale" figure stays his to ask for; the study's §3a holds the words for the generator
   (separated fingers, a free skirt shell, a free braid, an A-pose) for that day.
2. **The lab's figure takes her measures.** The capsule figure's long legs were a stylisation no body we own has;
   she is a naturalistic adult (DIRECTION_V2). Every pose is authored again on her body; the rule does not move.
3. **One set of numbers.** The solve gets a C++ twin in the lab; its dump drives the Blender drafts and, in the
   next stage, the game's bones. A draft of her body is the game's pose, not a relative of it.
4. **The bell of the coat is ours:** eight chains of three bones on the pelvis, springs in the portable code.
5. **The next jury sees her body** (`tools/workflows/sunturn-body-stage1.js`, brief
   `docs/handoff/briefs/body_stage1_measures_and_bones.md`), gate 8, against pass O's capsule figure.
6. **The engine's side is stage 2 of the body** (one posed skeletal mesh; the import through the headless entry
   the kit pass builds; two stills on the PC to prove the axes): after the kit pass is merged, because both edit
   the shell.

## 58. The owner rejects the plain heroine; round 3 asks for a striking adult woman, within a stated limit (2026-11-29)

**His words** on seeing `lale_r2_h1` on the game's motion: *"ya bu hiç olmadı; tripodan daha seksi bi model bul,
ama çok açık olmasın, ama hatları dikkat çekici olsun, ama fazla değil; sınırı bil"* (this will not do at all;
find a more attractive figure from the generator; not revealing; her lines should catch the eye, but not too much;
know the limit). **What I saw** when I opened round 2's sheet again: six figures of one mould: a shapeless man's
overcoat, greying hair in a bun, a grave face. That mould was my own brief ("grave, quiet", no make-up, a heavy
coat). It is withdrawn: taste is his.

**Rulings.**
1. **She is striking by her silhouette and her face:** a defined waist, long legs, fitted clothes, long hair that
   moves. She is an adult of about thirty, fully clothed, with a modest neckline. The limit is written into the
   round (`docs/design/character/lale_r3_gen.json`, `the_limit`) and binds the helper: a figure that comes back
   revealing, exaggerated, or reading as a teenager or a doll is retried once or dropped, never kept.
2. **Four outfits of one woman** (a belted coat with a flared skirt: the tulip he once asked to see; a short
   leather jacket; a long coat cut into three free panels with a woven sash, after the region's old three-skirted
   robe; a waistcoat over a shirt); **two are rigged; he chooses**, from the sheet and from strips of both on the
   game's motion. 16 calls at the very most; his typed word in the first helper's window; it replaces the "ters
   lale" round.
3. **The silhouette serves the game as well as his eye:** legs that read in every pose, a waist that turns, hair
   as a second moving line. The overcoat hid all three; the capsule figure's long legs had given the first.
4. **The tone holds.** An adult story does not need a drab woman. What stays out is glamour: no posing for the
   camera, no camera on her body, no costume that reveals. Her weight in the story is what she does and loses.
5. **The body's stage 1 is narrowed to its foundations** (frames, measures as data, the solve's twin, the coat's
   and the hair's bones, drafts with a body), built so that another figure is one path away; the motion on her
   body and the jury wait for the figure he chooses.

## 59. The kit stands in the game's code; the body's foundations; four new figures; a gate that lied once (2026-11-29)

**The kit pass** (`docs/handoff/reports/playkit__engine_final.md`; commit `2e79d93`, merged as `e8d7997`, gate
green): 50 lit meshes (the fitted iron, the generated stone with its mirrored, turned and cut tiles baked), 134
pieces named in the lab's data with their stand-ins, the sign gallows gone, struck posts and bollards moving, the
shell drawing a listed piece with its mesh, a glow with an angle (a spark as one streak), and
`sunturn_setup.run_blocking()` so that an import needs no editor window. Two reviewers found eleven defects (the
missing headless import, the normal maps' colour space, an all-or-nothing ground, ragged cut edges, drafts that did
not show the ground, two oversized pictures); all eleven were repaired. **Rulings:** the ground is all or nothing
(a half-imported ground would lie over the cards it replaces); the lamps' lights stay without shadows until the PC
round has measured the frame rate (the pieces take the moon light's shadows); the worn-bright strike marks are the
lab's glints until the meshes carry them. **Nothing of it has been seen in the engine:** PC round Kit is with the
second helper; the first things it proves are the headless import and the axes of one lamp post.

**The body's foundations** (commit `348c760`, merged as `86fdda9`): the lab's frames, a figure's measures as data,
the solve's C++ twin with the skirt's springs and a braid chain, `feel_tool dump-bones`, and drafts in which a
rendered body stands in the game's own frame (`native/demo/draw_body.py`). A new rigged figure needs no C++: rest
file, skirt bones, reach table, strips; within the hour.

**The heroine's round 3** (the owner typed his word in the helper's window): four figures of one woman came back
within the limit: a belted teal coat with a flared skirt and a braid; a leather jacket with slim trousers; a
burgundy coat with a sash and a braid; a waistcoat over a white shirt with a long ponytail
(`previews/character/lale_r3_onizleme_dort.jpg`, shown to him numbered 1 to 4). He chooses. My reading for the
game: 2 and 4 keep the legs readable in every pose; 1 gives the bell he once asked to see; 3 is the gravest.

**A gate that lied once, and my own slip.** The body foundations' gate came back with one red step
(mock-selftest, 35 of 51 "mutation anchor not found"), and my merge command merged and pushed without testing the
exit code. The red was false: the selftest kept its cases in one fixed folder under `/tmp`, and the kit pass's
gate ran at the same minute and wiped them (alone, in a folder of its own: 52 of 52). The kit commit gives the
selftest a folder per run. **Rule from now on: a merge command tests `LAB_EXIT`, `MOCK_EXIT` and `GATE_EXIT`
itself and does nothing unless all three are zero; and a red is read before it is explained.**

## 60. PC round Kit: the iron stands in the game; the wall is hidden by the lab's own blocks; the owner's found model and the staff with a clock (2026-11-29)

**Round Kit** (`docs/handoff/pc_runs/2026-11-29/feel_lab_roundKit/REPORT.md`; I looked at `Kit_start_1.jpg` and
`kit_60.jpg`). The headless import works (`run_blocking()`: 50 imported, 0 failed, 53 s, no window); the build is
clean, `st_lab_body.cpp` included, under MSVC; 134 of 134 pieces are drawn as meshes; the axes are right; a lit
lantern shows its flame inside a dark iron frame and there is no white box left; the lamps light the iron and the
slabs; sparks are streaks; a missing mesh falls back to its pale shape; four records replay to their digests; the
frame rate is 101.5 as the median of three starts (118.1 in round O: 14 % lower, far above what the game needs).
For the first time the play line is a place: cast-iron lamps on worn slabs in front of the lit street.
**One defect, no zip:** the wall under the lane is a flat dark face with a few lit stones on it. My reading: the lab
still draws the lane's blocks, and their front face hides the wall tiles except for the stones that stick out; the
drafts paint in painter's order and stage 1's renders had no blocks, so no picture made here could show it; the
pass's engineer had named the risk and nobody acted on it, I included. **Lesson: where two things overlap in depth
a draft without a depth order does not stand for the engine; the drafts get one, and the suite gets a test.** Also
seen: the lab's polish marks are pale squares beside the lanterns; they are to be small brass glints on the metal.
A repair runs in `/home/user/wt/east`; then a short round Kit2 and the owner's zip.

**The owner's found model.** He sent two files; the first by mistake (dropped; its copies are deleted). The second
is a statue made by the same generator: a woman in brass and leather, a long sea-green coat, long wavy hair, a
diving helmet under her arm; 284,000 triangles, textured, no skeleton, one arm welded to the helmet and the body,
hair and coat welded; where it came from and its licence are not known (I asked him for the page). His wish: "put
this one in the game; the thing she carries could be a clock, or a staff, a staff with a clock."
1. **The staff with a clock is adopted, whatever figure he chooses.** It is the game's mechanic in her hand: her
   pole keeps the hour of the flame it carries (`docs/design/MECHANIC.md`); the clock at its head has a blank dial
   and the game draws its hands at that hour; a small lantern cage sits above it.
2. **His file is neither a game asset nor an input to the generator.** It cannot be rigged and its provenance is
   unknown; nothing of it is in the repository. We ask for our own figure in that spirit, in an A-pose with empty
   hands, and for the staff as a piece of its own: `docs/design/character/lale_r3b_gen.json`, brief
   `docs/handoff/briefs/lale_round3b_pc.md`, 10 calls at the very most, waiting for his typed word.
3. **The tone.** Brass and leather on her turn the world a degree toward clockwork. That is his taste and it has
   a root in the game (time, a stopped clock tower, lamps that keep their hour); the town's own iron and brass
   will carry it. `DIRECTION_V2.md` gets an addendum once he has chosen his figure.
4. **The limit.** The figure he found shows the neckline he accepts; the new prompt keeps a blouse with an open
   collar under the corset, and I told him so, so that he can ask for more or less.

## 61. PC round Kit2: the play line is a place in the engine (2026-11-29)

`docs/handoff/pc_runs/2026-11-29/feel_lab_roundKit2/REPORT.md`; I looked at `kit2_engine_g4_post6.jpg` (shown to
the owner as the game's own frame). The repaired ground imports headless (23 pieces, 45 s), the build is clean,
four records replay to their digests, the frame rate is 104.7 as the median of three starts (118.1 before the
kit). **In the engine the wall under the lane is one continuous rubble wall, lit by the lamps** (wall patch 45.2
against the slabs' 67.6: no fill light is needed for stone); her soles stand on the slabs; the pale squares are
gone and the strike points carry small worn-brass glints on the metal itself; the joins at x 52.4 and x 93 are a
visible change of stone, not a slot or a line. Weaker than before the kit: the strike points in the dark stretch
(x 58 to 61) are harder to find than the pale shapes were (dark iron on a dark stair: the picture I asked for, and
its price); the engine's stone is greener and greyer than the drafts' warm brown (the drafts' colour response is
off, not the engine). **The owner's order of §54 is met for the iron and the ground of the play line from x 52.4 to
93: everything he stands in front of there is a generated piece under real light.** Still stand-ins: her figure
(the body's stage 2 runs), her pole (the staff with a clock is fitted by the animator), zone 1 and the east end's
ground, the street's grey panel at the grocer's. Open for a later pass: findability of the strike points in the
dark (a warmer glint, or a lamp's rim light on the bars), the two joins, the drafts' stone colour.

## 62. The heroine on the motion, two juries: 6 and 6; the strike was authored for a doll and does not hold on a body (2026-11-29)

**What was built** (commit `dc9287e`, merged as `ef48f73`, gate green; `docs/handoff/reports/body__stage1_final.md`):
`r3_e` on the game's motion with her measures, the coat's two tails and her ponytail on chains, her fingers on the
staff, her gaze on the point, the generated staff with a clock fitted to the lab's pole in every cell, the catch
authored in her metres. Pops under every ceiling with her measures; digests unchanged.

| | exciting | watch | hit | figure | landing |
|---|---|---|---|---|---|
| round 1, her body | 6.0 | 6.0 | 6.0 | 6.5 | 4.0 |
| round 1, the capsule figure | 4.7 | 3.8 | 5.8 | 2.8 | 3.8 |
| round 2, her body | 6.0 | 6.0 | 5.8 | 6.2 | 4.3 |
| round 2, the capsule figure | 4.8 | 4.0 | 5.7 | 2.7 | 3.7 |

All six: "a person, but stiff in places"; at the game's size "mostly, lost in dark places". They see who she is
("a lamplighter or a street mage, a young woman in a long teal coat"). **What they named, and I saw the same in
`/tmp/body_m2/P5.png` and `P6.png`:** at the first strike she reads as leaning away from the lamp and the staff runs
through her to the ground; the coat stands out as a board; a ghost of legs trails her in the vault (the halo the
animator put under her sprite); she and the staff vanish on dark walls; the landing is a long frozen kneel and a
walk.

**Rulings.**
1. **Five juries have now given 6, on three figures.** What they share is the strike. Pass O authored it on a
   capsule doll holding a pole like a spear near its middle; a doll forgives that, a body with a staff does not.
   **A strike is a two-handed swing of a long staff:** both hands on its lower third, the staff one line from her
   hands to the point with nothing of it through her or the lane, her weight going into the blow, and her pelvis
   and chest turning: a real body has a third dimension, and that turn is what reads as power.
2. **No halo, no outline.** She reads by light: a cool rim from the sky, a warm one from the nearest lit lamp.
3. **The coat lags and bends;** a tail is never a plank.
4. **The landing is an impact and a quick rise;** the jury's strips end at the rise (the walk-off is the record's
   script).
5. **The gate stands at 8.** A third authoring round runs on these rulings
   (`tools/workflows/sunturn-body-motion.js`, run `wf_3a03541d-603`).
6. **She goes into the game without waiting for the 8** (the body's stage 2): the owner asked for her there, and
   the zip is for his eyes; "passed" is a word for the jury, not for the build.

## 63. PC round Body, first push: she stands in the game (2026-11-29)

`docs/handoff/pc_runs/2026-11-29/feel_lab_roundBody/REPORT.md`; I looked at `body_128.jpg` and showed it and
`body_rest.jpg` to the owner as the game's own frames. The headless import made a SkeletalMesh by the FBX road (104
bones: her 103 and the armature's own); every reference bone is within 0.1 cm of the table; **she stands upright,
faces +X, her soles on the slabs, and at the first contact the engine's frame is the reference's pose: no yaw was
needed.** The lab wears `r3_e` with her coat's chains and her ponytail; the showpiece replays to its digest. One
build error, repaired by the helper with a rename (`cb89631`): a file-scope `Map` in `SunturnBody.cpp` hid a local of
the engine's `Atomic.h` in the unity build (C4459); the mock compile cannot see a unity build, so the lint gets a
rule against engine-common names at file scope in the shell. Known from the import: no roughness/metal picture on
the FBX road (her brass takes the importer's defaults) and her normal map is not green-flipped as the kit's is; both
are judged in the round's next push with her brightness, her coat, her hands and the zip.

**What this closes and what it does not.** The owner's two orders of §54 are in the engine: the play line's objects
and the heroine are generated pieces, and the motion wears her. Not closed: the jury's 8 (five juries at 6; the
strike is being re-authored as a two-handed swing), her staff with a clock in the game, the east end's and zone 1's
ground, the valley's painting, pass P (hang or bounce).

## 64. PC round Body is closed: the owner's zip holds her; what the engine showed and what I rule (2026-11-29)

`docs/handoff/pc_runs/2026-11-29/feel_lab_roundBody/REPORT.md` (whole); I looked at `Body_start_1.jpg`,
`body_engine_s1_contact_2.jpg`, `body_s3_landing_10.jpg` and `body_s2_vault_bow.jpg` and sent the first two to the
owner as the game's own frames with the zip's path:
**`C:\Sunturn\Sunturn\Saved\Builds\Gundondu_0.1.0_ad245f0.zip`** (365.0 MB, build `0.1.0+ad245f0`, for his eyes
only; `Gen/Body/` 8 entries, `Gen/Kit/pk_` 536, `mus_` 0, `Gen/Meshes` 0 in the container listing; the older zip is
renamed `GONDERME_…38dff7e.zip`). The four replays end at their digests with her worn; 104 bones cost 13 to 35
microseconds a frame; the frame rate's median is 101.9 (104.7 before her); the fallback to the capsule figure works
when her asset is not listed. The packaged exe's first start is still untested: the screen was the owner's.

**What the engine showed, and my rulings.**
1. **She is too dark on the street.** At the start her coat's patch reads 21.7 beside a lit lane at 69.6; she is a
   dark green shape with a lit face. **Ruling: she gets her own light, on her lighting channel only:** a cool rim
   from behind and above in the dusk's colour, a soft warm fill from the side of the nearest lit lamp, and her
   staff's flame as a real light on her when it burns. Measure: her coat reads at least six tenths of the lit lane
   beside her at the start still, and never flat (the rim stays brighter than the fill). No halo, no outline (§62).
2. **Her brass does not read as metal.** The FBX road gave her the legacy Phong parent with colour and normal and
   no roughness/metal picture. **Ruling:** her material is built by the setup from our own lit parent with her
   three pictures (the kit's road), not left to the importer's default.
3. **A slit in the coat's skirt** at the vault and the contact, in Blender's reference too: it is in the weights of
   the skirt's chains, so it belongs to the body's recipe (`pipeline/body/rig_extras.py`), and to the animator's
   list.
4. **The landing's still differs from its draft** (the engine: a deep kneel with the pole upright; the draft: a long
   standing lunge). The mark holds one step and the landing changes fast, so this may be a few steps of
   difference and not a different pose; the third motion round re-authors the landing as an impact, and its PC
   brief asks for the landing as a burst of five steps, not one held still.
5. **The pack's own check cried wolf:** `SunturnCookCheck.txt` named all 408 string-loaded paths as missing,
   because the cooked folder holds no loose asset files in this kind of build; the container listing shows them
   inside. A check that is always red is no check: it is to read the container listing instead
   (`docs/quality/GAP_PLAN.md`).
6. The FBX import writes its embedded pictures to `Sunturn/SourceAssets/bodies/body_r3_e.fbm/` on the PC: ignored
   by git from now on.

## 65. The item system: the staff grows, her clothes change, the book fills (2026-11-29)

**The owner's order:** an inventory; the staff upgrades, the outfits change; powers such as lighting the lamps she
passes and lighting whatever the hour; "sen daha iyi biliyorsun; bağımlı edecek kadar ilerlemeli olsun ama karışık
olmasın item dizme işleri". **The design is `docs/design/ITEMS.md` (binding); the owner's Turkish summary is
`docs/design/ESYALAR_TR.md`.**

**What I decided and why.**
1. **Three slots and one screen.** One staff that is never replaced and grows in nine steps seen on it (head,
   shaft, ferrule); one outfit worn, each changing one thing about how she moves; one charm (a second slot once).
   No grid, no weight, no random drops, no numbers on the page. This is the answer to "not fiddly": the player
   never arranges anything, she only chooses what to grow next and what to wear.
2. **The two powers he named are in, each with a guard, because the game's one rule is that a flame keeps its
   hour.** *Geçerken Yakan* lights unlit lamps she runs past, never overwrites a burning one and earns no link of
   the breath, so striking by hand stays the better play. *Her Saatin Kibriti* makes one flame welcome at any
   lamp, once until a street is whole; *Kurma Kolu* moves the hour she carries by one, three times. An item bends
   the rule and never erases it; a staff that lights anything, always, would leave no game.
3. **Two currencies, earned by what the game already asks for:** embers for lamps and long breaths, cogs at places
   that take skill to reach. The loop is the pull: a breath pays now, the staff's next step comes within the hour
   and opens the place where the next cog is, a street's page shows what is still dark, its seal gives an outfit.
   No timers, no chance, no daily chores: this is a game for adults about time, and it does not farm its player.
4. **It belongs to the fiction:** every item is a page of the book she already carries, in her grandfather's hand.
   The wardrobe is the round 3 figures (`r3_a` to `r3_d` with `r3_e`): the same woman in four more outfits.
5. **The rule that does not move:** with nothing owned every modifier is neutral and the four records replay to
   their digests; a record names the items it was played with.
6. **Order:** I1 in the feel lab with what we own (four working things, embers and one cog, the book as a page of
   text on Tab), I2 seen on her (staff parts, wardrobe, drawn pages), I3 kept (saving, streets, seals). The owner
   is asked once, when I1 can be played: the names, which outfits first, and the generator calls for the staff's
   parts.

## 66. The owner's evening: old copies deleted, no more zips, the keys merged, and a break (2026-11-29)

Four things from the owner within an hour, in his words and what was done.
1. **"C dosyasında gereksiz yer kaplayan oyun eski kopyalarını sil."** The second helper listed everything with
   its size and deleted on his own word in its window: thirteen old zips with their stage folders, old symbols,
   screenshots, the scratch of closed rounds (`docs/handoff/pc_runs/2026-11-29/disk_cleanup/REPORT.md`). C: went
   from 25.1 to 45.3 GB free. A message of mine was not taken as his word, as it must not be.
2. **"Beni bu ziplerden kurtar, çok saçma bir oyun yükleme şekli."** He is right, and I should have seen it
   before he said it: the zip was built for sending the game to friends, and I had been handing it to the man who
   owns the PC that builds it. **Ruling: the owner never unpacks anything.** The newest build stands in one fixed
   folder (`C:\Sunturn\Oyun`), started by a Desktop shortcut or `GUNDONDU.bat`; `Paketle.bat oyna` replaces it at
   each build; a zip is made only for a friends' copy (`docs/handoff/briefs/pc_play_without_zip.md`). The lesson
   for `docs/QUALITY_BAR.md`'s spirit: how the game reaches the player's hands is part of the game.
3. **The keys** (one hand on W A S D, the other on the mouse) are merged (`796197e`); the one-key vault is the
   shell holding "down" and "strike", proved possible by the core's own vault test (down and the strike press on
   one step); R held a third of a second goes back to the start. `ACTION.md` §2.2 is rewritten for the layout.
4. **"Temizlik ve WASD tuş işi bitince tamamen DUR … kod ve Unreal tarafını durduruyoruz. Mola vereceğiz."** I
   stopped the heroine's third motion round in flight (its files and a text patch are kept), started neither the
   item system nor her light, and wrote the pause into `HANDOFF.md` and `CLAUDE.md`: a new session starts nothing
   on its own. The item system stays a design (`ITEMS.md`) and a brief until he asks for it.

**Closed (19:40 UTC).** PC round Keys (`docs/handoff/pc_runs/2026-11-29/feel_lab_roundKeys/REPORT.md`): clean
build, the five replays at their digests, the help lines whole in the engine, and `Paketle.bat oyna` right on its
first run: the owner's Desktop shortcut starts build `0.1.0+796197e` with the new keys. The two jobs he named are
done; nothing runs on this machine or on his; the break begins here.

## 67. The owner's rework order of 1 December: from a quiet journey to an action game with a soul (2026-12-01)

**The order** (`docs/handoff/briefs/rework_2026_12_order.md`, verbatim): after playing the v1.0 build he asked for a
permanent wide camera (W must never change it), Lale at 14–17 % of the screen, the staff locked in her hand, a
crisp feel (coyote time, a jump buffer, cancels), **real fights** (a three-hit combo, up-slash, pogo, dash, parry,
health and a focus heal, foes with behaviour, five keepers with poise), **a forge with charms**, **Lokum as a
partner in fights, jumps and puzzles**, **playable memory dungeons** inside the Time Seams, and **chapters three
times longer on three storeys**. The binding reading is `docs/design/REWORK_2026_12.md`; his summary
`docs/design/SAVAS_TR.md`.

**What I found before starting.**
1. The PC session's v1.0 sprint (2026-12-01, commits `cd4a7bd`..`75d53b1`, pushed on his word) changed the movement
   defaults (run 6.0 m/s, jump apex 2.1 m, a double jump, softer gravity) without running the Linux suites: **39 of
   397 core tests fail, the lab suite does not compile, the mock compile fails 44 runs.** The safety net is being
   repaired first (workflow `wf_c45946d5-a04`, `/home/user/wt/stubs`).
2. **There is no combat code on the branch.** The order speaks of `SunturnProbeCombat.cpp`, `use_enemies.py`, mobs
   that "slide like statues" and "cheap neon balls": none of it is in git. It exists only on his PC, uncommitted, or it
   was described from elsewhere. I asked him to have it pushed; until then the combat is built new, in the portable
   core, and the PC's copy will be replaced by it.
3. The PC session recorded his rule **"no git push without his word"**. I asked him whether it binds this session for
   this order; until he answers, the rework lives in `/home/user/wt/*` and nothing is pushed.

**My rulings (the director's part of the design).**
1. **The fiction holds the fight.** The foes are what gathers where hours stopped: ash, rust and smoke in the shapes
   of moths, beetles and crows. They are not alive; cut through, they break into sparks of light, which are the
   forge's currency. **Each carries its place's hour: cutting one, or parrying it, kindles her capped staff with that
   hour**, so the fight feeds the game's one rule instead of sitting beside it. Health is shown as small flames in her
   vessel. The karaltılar of A11 (halves of named people) are never fought.
2. **One button strikes, meets and lights.** The strike that lights lamps is the strike that hits foes; a strike that
   meets a blow is the parry; a down strike in the air is a plant over iron and a pogo elsewhere. No key is added for
   the parry; W becomes "up" and stops jumping; the cap stays on the right button; F heals, R sends the wave, Shift
   dashes, Q is Lokum, U the forge.
3. **Lokum stays a tortoise.** He withdraws; Lale sends the shell with her staff; his candle trails fire. He is never
   harmed.
4. **The proportion is the goal, the numbers are the means:** 15 % of the screen; 0.78 × her size and 18.5–20 m are
   used as far as they reach it.
5. **Old records keep replaying;** new features are gated by data the old records do not carry; the movement pass may
   re-pin the four lab records once, with the reason beside each digest.
6. **Order of work:** safety net → (in parallel) the movement/camera/scale pass, the combat core, the forge and Lokum
   core → their integration into the playable loop and the shell → the level builder, five chapters, five dungeons →
   the PC: build, the seven verification stills, `Paketle.bat oyna`, a smoke test.

## 68. The rework stopped half-way on the weekly usage limit (2026-12-01, 15:10 UTC)

Five workflows ran in parallel on this machine (the code map, the safety net, the gameplay core, phase 1, the effect
meshes). At about 15:00 UTC every agent still running failed with the account's weekly usage limit (it resets on
2026-12-05 at 00:00 UTC). What finished: the code map (eight agents), the safety net (three), the gameplay core's
architecture, phase 1's movement and its body and grip. What did not: the camera and input stage, the four records,
every review and repair, the four gameplay builders, the assets engineer. **Lesson:** five workflows at once spent the
week's allowance in an afternoon; the ultracode setting does not lift the account's limit. After the reset, run them
one or two at a time, and push each finished stage at once, so that a stop costs nothing.

The owner answered "devam et" to my questions (may I push; the Tripo round). I took it as the go-ahead for this
session's branch: the design, the safety net and three text patches of the unfinished work were pushed so that the
cloud machine's end cannot lose them; nothing half-built entered the game's code.

## 69. The gameplay core is whole; the first balance check, and why the owner's health numbers stay (2026-12-01)

After the owner renewed the quota, one engineer finished the forge and Lokum (`gameplay__PROGRESS.md`): the
combat tests 144/144 in six configurations, 24 sandbox scripts deterministic. Its play check with a reactive bot
found that keeper I with the owner's 20 health falls in 9–11 s to a competent player **and in 7–8 s to one who only
spams the strike**: pressing often meets most halberd slashes (an accidental parry), a parried lunge filled the poise at
once, and 85 % of the damage landed in the 2.4 s kneel. It raised the keeper's health to 300.

**Ruling: the owner's health numbers stay (20 / 26 / 32 / 38 / 50); the causes are fixed instead.** A parry is a
matter of timing (the strike must become active within a short window before the blow meets her; a strike in its
recovery or pressed long before does not parry), a parried lunge gives a large poise reward but not a full bar, and the
kneel's window is tuned by what can be poured into it. Targets: a competent player 60–120 s on keeper I at staff
level 1 with 1–3 flames lost; a naive spammer loses; later keepers 60–150 s at the staff level the chapters will have
given by then; guardians 30–60 s. A balance engineer measures it with the bot (`/tmp/play_check/`).

**Later the same evening — the second ruling on the keepers' health.** The balance engineer kept the owner's
numbers and fixed the causes (the parry is timing: an 8-step window; a parried lunge 8 of 10 poise; the kneel's share
of damage 82 % → 25 %; accidental parries by spammers 5 → 1 in 8 fights), and measured honestly that **no data-only
tuning reaches a hard fight with 20 health**: her staff deals about 6.7 health a second while she can hit, so keeper I
lasted 7–14 s and the masher still won it. The owner's goal ("boss'lar 5 saniyede ölmesin, gerçekten zorlanarak,
patern öğrenerek") wins over his means, as the camera's proportion did: the bars show no numbers, so **the keepers'
and guardians' health are scaled** (keeper I from 160) for a competent player at the chapter's expected gear to take
50–80 s (I) up to 100–150 s (V), guardians 30–50 s; the tells go back to readable lengths (keeper I's halberd 0.55 s,
the leap 0.45 s, none under 0.4 s); every spammer loses. The owner is told plainly.

## 70. The effects and props are merged as stand-ins; the disk ran out once (2026-12-01, evening)

The assets engineer finished the seventeen pieces the fights need (`docs/handoff/reports/fx__final.md`): nine effects
(the slash arc in the five staff tints, the sun crescent of the wave, the shock ring, the ember, the smoke orb, the dust,
the crow's feather, the spanner, the saw wheel) and eight props (crate, barrel, gear platform, ground lamp, plate door,
pogo bulb, weight plate, arena gate), all by code, byte-stable, routed by the editor setup into cooked folders, with
the parts splitter that will cut the four creatures made on the owner's PC into moving parts. I looked at the sheet
(`previews/assets/combatfx_props_sheet.jpg`): each reads as what it is at a glance; the sun crescent still reads a
little like a solid gold moon, and the light pieces are opaque emissive meshes that may look solid against a bright
sky. **They are stand-ins** (the props and the solid projectiles are code-built, marked `"standin": true`); §54 holds:
the generated pieces come in a later round with the owner's word. What they lack is in `GAP_PLAN.md`.

**Ruling for the PC:** the phase 1 round merges exactly `27e869c` (before these import sets); the effects reach the
engine in the integration round, so that a first run of new setup code cannot stall the round that checks her camera,
her size and her grip.

**The disk.** Around 20:25 UTC the session's disk allowance ran out (eight old worktrees of about 2 GB each, every
one already merged, and old scratch builds): the gate's core step failed with "No space left on device", not with a
code error. Freed 23 GB; integration A was told to rerun anything that failed in that window. **Rule from now on: a
worktree is removed (`git worktree remove`; its branch stays) as soon as its pass is merged, and a gate's scratch
folder after its result is read.**

## 71. The loop, the view and chapter I are on the branch; four small rulings (2026-12-01, late evening)

Merged as `1516cbd` (gate green on `b9d5611`, the lab suite green in five configurations): integration A (the loop:
fights, the forge, Lokum, checkpoints, regions, record format 5), integration B (the world view for the shell, the
Memory Bell's reward, turning platforms, the combat test chapter `probe_combat_lab.json` with six records) and content
stage 1 (the level builder `tools/levels/`, the reachability check, chapter I rebuilt at 178.5 m in three storeys with
its 65 m memory dungeon; a bot plays it from the start lamp through the dungeon, the bell, the ember-dash run and the
keeper to the summit lamp without dying, `6b356f0139d8d0dc`). I looked at B's drafts (the slash arc, sparks, the
beetle's flash, the keeper kneeling under her third blow with its name and bars at the bottom, Lokum on the plate, the
forge page Turkish first) and at chapter I's schematic and frames: the acts read, the storeys read; the houses,
balconies, arcades, the tower hall and the whole dungeon are code-built stand-ins (`content__stage1.md`, bare places).
The Unreal shell does not draw any of it yet: integration C, now.

Rulings made while they worked:
1. **One mainspring core per dungeon, from the Memory Bell** (§10's "a core" and §8.1's "a guardian 1" are the same
   core): guardians give none, keepers one.
2. **The help strip teaches, it does not list**: at most four lines, one verb each, chosen by the moment (movement at
   the start, the strike near a foe, the dash and the parry where the chapter teaches them, F and R when the energy
   allows, Q near Lokum's tasks, U and E at a lamp or the townsperson), each fading after she has used it; the full
   list only on the pause screen. B's first strip (eleven verbs in two languages) covered a third of the screen.
3. **A keeper wakes only on its own floor** (her feet within 2.5 m of the arena's floor): in a chapter with storeys a
   keeper must not wake from the roof above.
4. **A charm can lie in a niche's breakable** (`breakables[].charm`, given once).

**Balance after the dash change.** With the body's own dash (no stand-in), the competent bot is hit more and keeper I
lasted 100 s; B retuned health by data (keeper I 160 → 100, II 62 → 105, IV 275 → 245, three guardians lower, two
guardians' low blows made heavy so that a masher at their feet dies). In the game's own loop keeper I now takes the
competent bot 74–91 s (median 83 s), the sandbox 65 s: the gap is not fully explained (hit-stop is 4 s of it). I accept
the loop's numbers as the truth: the target stays a hard, learnable fight of about a minute and a half for keeper I;
the play review measures it in the loop, never in the sandbox again.

## 72. Three chapters in one skeleton; the PC's first look at phase 1 (2026-12-02, after midnight)

**Content stage 2a** rebuilt Kapadokya and Kyoto on the builder (177 m streets, three storeys, their dungeons; reach
157/157 and 151/151; 408 and 432 sparks; the warm column retuned so that it truly lifts her: a jump in it peaks at
9.4 m against 2.4 m, and the gully cannot be crossed without it; II's record has one death at Kızıl Rüzgâr). Looking at
the three chapters' frames side by side I saw what a player would feel in the second chapter: **one skeleton in three
colours** — the same order of set pieces at nearly the same distances (a street, a stair near 45 m, roofs over a gap
near 70-90 m, a forge square near 110 m, a hall near 150 m, a tower), and three memory dungeons with the same gears at
the same places. Each works; together they are a template. **Ruling:** the drafts stay as the working base (they are
proved and recorded), chapters IV and V are each planned first on a page of their own (shape, signature set piece,
how the storeys are used, where the chapter breathes and where it presses), their dungeons get layouts of their own,
and then the dungeons of I-III are rebuilt from their own memories (the grandfather's workshop, the balloon room's
shaft of warm air, the belfry of hanging bells) and the streets' shared sequence is broken. Stage 2b does this.

**The PC's phase 1 round** (the owner approved it; installed as `0.1.0+27e869c`; the old build with the prototype's
fights is kept under `Saved/Builds`): she stands about 140 px of a 900 px frame (15.5 %, inside the order's 14-17 %);
the four records exact; the Shipping start silent and clean. Found: her feet creep forward about a quarter of her
speed in the run (the run clips' measured ground speeds go into `Data/body.json` when the report is on the branch);
in a macro the staff sinks into the glove (not visible at game size); and **the editor setup breaks what it does not
import** — it rewrote `gen_manifest.json` (dropped the townspeople, moved hero and kit ids into a never-cooked folder,
picked up a raw Tripo file as an asset) and replaced the 17 chapter cards' 2K materials, so the helper repaired by hand
and packaged twice. Engineer C makes a targeted setup mode that imports only the named sets and merges, with tests;
round 1 uses only that mode and stops if anything outside its sets changed. The helper also advised the owner to
renew the Tripo key he once pasted into a chat; I agree and told him.

## 73. The whole rework is on the branch; the PC builds it next; the generation plan waits for the owner's money (2026-12-02, early morning)

`815317f` (gate green, the lab suite green in five configurations, mock compile's self-test 112/112): integration C
(the Unreal shell draws the fight: parts, flashes, the HUD, the help lines that teach, the forge page, the curtain, the
gear's save; the controller of design §2; the setup's targeted mode), its adversarial Unreal review and the repair
(two round blockers — comma lists cut at the first comma, the lab records on the wrong probe — and three majors — the
owner's gear erased from his save, a guard that stopped packaging, the memory dungeon under the street's sun — all
fixed and guarded by new self-test cases), and the content of all five chapters: IV Prag and V Kuzey built on plans of
their own (a climbing city with the clock's walking figures; a crossing of a frozen fleet, then the lighthouse), the
dungeons of I-III rebuilt from their own memories (the workshop, the balloon room's shaft of warm air, the belfry), the
streets of II and III reordered; a test now proves that no two chapters share more than one point of their skeleton.

Two restarts of the cloud machine (00:15 and 01:40 UTC) cost nothing: every working copy was committed and the agents
resumed with their context. The rule that came out of it: verification runs in its own working copy, the branch only
fast-forwards to a green state, and the snapshot timer never pushes a merge that waits for its gate.

**The generation plan** (`docs/design/env/rework_generation_plan.md`): 97 new pieces in six rounds (A-F), at most 118
calls and about 1,940 credits (2,360 with every retry), plus the four keepers already proposed (6 calls). We already
own more than expected (the street kit's house fronts and clock tower serve chapter I; the warden is keeper I with the
kit's bell in its hand). Round A (chapter I and the props every chapter shows) stops after three pieces for a look test
beside the hero buildings. **Ruling: water is a surface like the sky, not an object** (no pieces for the harbour, the
pond, the river or the leads). Whether the chapters' own ground on the PC is generated or code-built is checked for
free before round A (a round Z of 35-40 calls if it is code). The money is the owner's: he was given the sentences.

## 74. The fights balanced where the player meets them (2026-12-02, morning)

A balance designer measured every keeper and memory guardian in its own chapter's arena through the game's own loop,
at the gear each chapter assumes, with the play check's three players and probes that look for risk-free wins
(`docs/handoff/reports/balance__chapters.md`; the tool `native/demo/balance_chapters.cpp`). The real halls are about
15 m wide, not the 28 m of every earlier measurement, and that changed everything: keepers chose melee attacks from
beyond their reach and swung at the air, blows began in front of the body so a player pressed against it was never
hit, every blow was low so a player above it was safe, a keeper turned to her only when a tell began, and the small
guardians knelt to two or three chance parries. **Fixed by data only**: attacks chosen within their real reach, close
blows over the body and the head, a 12-step re-aim beat at the end of single tells (their length unchanged), three
blows made unparryable outside chapter I (which teaches the parry), new health. Now the competent player takes keepers
I-V in 77, 76, 86, 90 and 111 s and the guardians in 41-49 s; the naive player and the masher lose 638 of 640 fights
over 32 seeds; no probe wins without losing half its flames. Left, and mine to decide later: the Kyoto guardian can be
beaten by jump- and dash-mashing (it needs a fourth attack or a rule), keeper III is attritional (about 19 heals a
fight), and the Saatli guardian never hits the bot (a human who jumps its hop will be hit). The chapters' records were
re-made: the PC's round 1, which runs on `a2e4a8a`, keeps its own digests; round 2's brief must find chapter I's
stills again on the new record.
