# Mechanic design contest — results (2026-11-27)

Six anonymous entries (five independent designers with different lenses plus the director's own seed), a prior-art
researcher, three judges (audience, technical producer, festival critic). Weights: wow 30, readable and kind 20,
depth 20, feasible 20, theme 10. Full material: `entries.json`, `scout.json`, `judges.json` in this folder.

| Rank | Entry | Name | Total | Wow | Readable | Depth | Feasible | Theme | Researcher's novelty |
|---|---|---|---|---|---|---|---|---|---|
| 1 | entry-A | Işığın Saati / The Hour in the Light | **8.03** | 8.0 | 7.3 | 9.0 | 7.3 | 9.0 | 6 |
| 2 | entry-C | Taşınan Saat / The Carried Hour | **7.87** | 7.7 | 8.0 | 8.3 | 7.3 | 8.3 | 6 |
| 3 | entry-D | Cep Saati — Kaplumbağanın Taşıdığı Saat / The Pocket Hour | **6.70** | 6.0 | 7.3 | 6.7 | 7.0 | 7.0 | 5 |
| 4 | entry-B | Cep Saati: Lokum'un fenerinde taşınan saat / The Pocket Hour | **6.57** | 7.3 | 6.3 | 6.0 | 6.0 | 7.0 | 5 |
| 5 | entry-E | Fenerdeki Saat / The Carried Hour | **5.80** | 5.3 | 7.0 | 5.7 | 5.7 | 5.3 | 4 |
| 6 | entry-F | Saat Fanusu / Hour Jars (director seed) | **5.60** | 6.7 | 5.0 | 6.0 | 4.0 | 6.0 | 5 |

All three judges chose **entry-A**.

## Researcher's summary

All six entries are variants of one idea: a carried or placed zone where things live at a different time of day, sitting on top of the existing hour-turning sky. That shared core is not new. The closest precedent is The Legend of Zelda: Skyward Sword (2011). Its Timeshift Stones put a sphere of the past around a point, and inside that sphere machines run and creatures come alive. Its Timeshift Orb is built to be carried and set into sockets, and a Timeshift Stone rides on the Skipper's boat, carrying a moving circle of the past across the Sand Sea. Ary and the Secret of Seasons (2020) puts spheres of another season into the world: inside a sphere water freezes, plants change and snow falls. Its spheres form around the hero or are fired onto spots with a slingshot, and the studio published a devblog about them. Braid World 6 (a ring that slows time in a radius) and Unbound: Worlds Apart (a 2D portal bubble around the player where another world's rules apply) also support 'local zone of another state in a 2D or 2.5D scene'. Planet Alpha (2018, a 2.5D side-scroller) already sells 'turn the day and the world reacts', which is the base layer here. Flashlight games that show the past inside the light are common jam and indie fare (Brightened Past, Timelight, Duskbeam's beam-only reality). So none of the entries scores high on the 'pocket of another hour' alone. The new parts are specific: the zone is an hour of the day (a value you can pick and blend, not past versus present or a season); its contents are everyday routines; the hours are collected at real places and taken to other places; the carrier is a slow companion; and, mainly in A and C, the hour spreads by the ordinary physics of light (flame-to-flame inheritance, blocking, the player's own shadow, beams). I found no shipped game where the time of day is local and is spread by fire and shadow, though my searches cannot rule out small jam games. The biggest originality risk is not a game. Michael Ende's novel Momo (1973) has a time-keeper old man (Master Hora); a frozen city where only the girl and a tortoise (Cassiopeia) can move, because the girl carries an hour-lily; and hours as flowers or collectables. A frozen town in which only a girl and a tortoise carrying 'an hour' bring motion, with a grandfather figure behind the hours, reads as Momo. That affects the prologue of A, B, C, D and E most. Steer away by keeping the town's stuck-ness a calm stopped clock rather than a frozen tableau of people and water, and by not making the tortoise the only thing that moves. Keep Lokum's traits far from Cassiopeia's: no messages on his shell and no seeing the future. Do not frame the lenses as hours handed out by an old keeper of time.

## Judge: player — winner entry-A

All six entries rest on the same core idea: a carried or placed zone that lives at a different hour, laid over a sky the player still turns. The researcher is right that this core on its own reads as "Skyward Sword timeshift with hours" or "Ary's seasons". So I judged mainly on what each entry adds on top of the pocket, and on whether that addition makes a 6-second clip readable and still surprising after 30 minutes. Entries A and C add the strongest layer: the hour behaves like a property of light. Flame passes it to flame, shadow blocks it, beams throw it, and Lale's own body can shade it. That is the part a viewer would describe to a friend: "lamps keep the hour of the flame that lit them, so a whole street holds four times of day at once." A has the richer and more emergent rule set (Lale as a moving time-shade, pool edges that herd animals, a "rumour of morning" spreading from lamp to lamp), the cleanest kindness proof, and the most honest fallback that works in the shell. C has the single best puzzle (the Street of Four Hours) and a more disciplined render stance (a pocket only adds light). B has the best single image (a column of real noon sun with its own shadows, cut through by fog), but needs a new verb, a shade disc and a lot of lighting tuning, and it is the closest of the six to a plain bubble. D is a solid, careful bubble whose one fresh idea is pinning the current hour to pause an ember. E adds little beyond B and D and carries the highest Momo risk. F has the boldest abstract idea (overlap mixes hours, opposite hours make an eclipse), but it is underspecified and hard to read without text. I would build A, simplified, with C's showpiece puzzle and C's light-only render stance grafted on.

**Grafts:** Take from C:
- The Street of Four Hours as IX's main puzzle, replacing A's baker-and-cat puzzle. It is the best demonstration of fire inheritance and the trailer shot for the whole game.
- C's render rule that a pocket only ever adds light and state changes, never local darkness. This pushes A's 'held earlier hour' cases toward state readouts rather than shading.
- C's Noon-lamp lighthouse that cuts a lane of clear water through fog (where a Dawn lamp makes the fog worse), merged with A's version for XII.
- C's arrangement where several puzzles accept two hours (causeway lamps as an alternative to low tide).

Take from D:
- Pin the current hour to pause anything that runs on time (the X incense ember), as one extra use of A's existing 'held' setting. No new rule is needed.
- D's pour feel details: the kneel-tap, the flame bloom, a distinct glass note per lens.

Take from B, as an optional dressing layer only:
- In night chapters, a lens pool may add one spot light from that hour's sun direction, for the directional-shadow beauty shot. Gameplay must never depend on it.

Take from E:
- The two-windows clock idea as an optional secondary beat if IX needs one.

Cut from A:
- The frozen-tableau prologue: glass water, the hanging pigeon, the frozen moth. Make Saatli a calmly stopped clock with breathing life, which defuses Momo. Lokum's 19:40 'Grandpa's last evening' glass can stay as a warm memory, never as a mystic giver of hours.
- The causeway 'dry circle through the sea' as the trailer: it reads as Skyward Sword's timeshift boat and as Moses. Lead marketing with flame-to-flame hours and Lale's shadow instead.
- Shrink the rule surface. The beam-carries-hour rule (rule 8) is used only once, at the XII lighthouse. Teach 'held' with a single prompt. Introduce the Lale-as-occluder rule only where it is harmless and optional.

Do not graft F's overlap mixing: it conflicts with A's nearest-source-wins rule and is hard to read.

**Biggest risk:** The biggest risk is whether a stranger reads 'this light carries a different hour' in a 6-second clip, especially by day. Against a 10-lux noon or a gold dawn sky, a 25 cd pool plus motes may read as nothing more than 'a tortoise with a lamp'. If it does, both the wow and the wordless teaching collapse, and what remains reads as a generic Zelda-style bubble.

Cheapest early test (about a day, before any chapter rewrite):
1. Build one stripped scene from existing IV Nil assets: noon sky, Lokum with a Dawn pool, a sleeping farmer, a closed lotus, a flame-lit lamp that keeps dawn after Lokum walks away.
2. Implement only local_hour, nearest-unblocked-source and the light_from action in the core, and verify them with st_sim.
3. Render the 6-second sequence twice: once with the Blender previz from a FrameView dump, and once with a single owner-PC Unreal screenshot pass using the layer-1 cues only (point light, mote ring, state changes).
4. Show the clip without sound or text to three people who know nothing about the game, and ask them what happened.

If they cannot say 'the lamp/tortoise made it morning there', fix the readout first: bigger state changes, a modulate disc, the optional directional spot. Do that before committing the chapters to the concept.

## Judge: producer — winner entry-A

I judged this as the producer who has to ship it, against TECH_SPEC sections 0, 4.2, 7 and 9 and DATA_FORMATS 1.3 and R. All six entries need the same core change: an hour-bound bind or actor schedule must be evaluated at the hour where its owner stands (`local_hour(owner)`) instead of the one global `hour`. That is one code path in st_rules/st_world, so it is no reason to pick one entry over another. The real differences are four. (1) How much extra state each entry adds that the validator has to search. (2) Whether the look depends on things the shell cannot do: making one area darker than the rest, or a translucent dome over the scene. (3) How many props need hour keys across the full 24 h. (4) Whether the rules stay simple enough for a child. Two facts matter for the validator claims. Today's validator is static checks plus `--solve` plus `--soak` (DATA_FORMATS section 6). No BFS over abstract states exists yet, so every entry that promises a "proof by search" is asking for new tooling, and I counted that as a cost.

A and C are the strongest. Both keep the hour as plain data that light carries: flame inheritance is a stored value, occluders reuse the beam evaluator's blocker format, and gameplay uses the analytic core answer, not the rendered shadow. A has the richest rule set: Lale's body blocks the hour, beams carry an hour, and lenses are the only way to bring an hour that lies outside the chapter's arc. It also has the most concrete fallback ladder (point light, then the mote ring, then the optional disc). C is the most honest about the shell. Hour effects are opt-in per object (`of_place` default false), which caps the 24 h authoring work, and a pocket only ever adds light, which avoids the impossible "patch of night inside day". Its Street of Four Hours is the best single puzzle in the contest.

B's virtual-sun spot light plus a hidden shade disc is clever and uses only allowed features, but it is the most fragile look. Large scenery can block the virtual sun, the shade disc stretches into an ellipse at low sun, and every hour-bound bind is evaluated at two hours and blended. It also spends the one new verb. D is solid and modest. Its pause trick (pin the current hour so an ember stops) is the one idea none of the others has. E repeats B and D, adds a modulate sphere that will tint the far backdrop, and has a fully frozen town that needs a playback rate on every animation and emitter. Its prologue is also the closest to Momo. F is hand-waving. It assumes a hidden hemisphere can keep sky light out, which a hidden shadow caster cannot do against the sky light, and it gives no validator, no data model and no fallback beyond "a ring of beads".

**Grafts:** Build on entry-A's rules, with these changes.

From C:
- Hour effects are opt-in per object (`of_place`, default false), plus a validator lint that lists any opted-in object with no keys outside the chapter's arc. This caps the 24 h authoring work.
- A pocket only ever adds light and changes states, never local darkness. Drop A's modulate disc 'cool dawn shade at noon' as a requirement; keep it only as optional polish.
- The Street of Four Hours replaces A's IX baker/cat-on-loaf puzzle: four lamps, four concurrent routines, the basket passing between windows.
- Make flame inheritance a stored `<flame>.hour` (C's ignite action).
- Use C's `sweep` evaluator for the lighthouse, folded into the existing beam evaluator as an hour payload rather than a new evaluator kind.

From D:
- Pinning the current sky hour pauses integrators that read the local hour (X incense ember), using forward-only accumulation.
- The painted-shadow strip fallback for any shadow readout.
- Hour-gated rail segments are tested only on entry.

From E:
- The `placed()` guard, so Lokum's hint walk previews the answer and never latches.
- The hour reach is scoped to Lokum's zone, so walls between rooms stop it for free.

From B:
- The virtual-sun spot light only as an optional layer for night chapters (IX, XII), where it has no world sun to compete with. Never in IV, and no shade disc.

From F:
- Nothing in v1. Overlap mixing could come later as a finale-only flourish.

Cut from A:
- The frozen-glass prologue tableau (Momo). Keep Saatli stopped but breathing, as the researcher advised.
- The dry-circle-through-the-sea trailer shot (Skyward Sword and Moses). Lead the marketing with flame-to-flame hours and Lale's shadow instead.
- Lale's body as an occluder in any progress-critical step. Keep it for optional delight with chunky occluders only.
- The full BFS validator promise. Ship structural proofs first (latches only move forward, every source can be reset, Lokum is always recallable) plus `--solve` and `--soak` with glass and fire tokens. Add a bucketed search only where those checks fall short.

**Biggest risk:** The risk is that a pool of another hour does not read as another hour on screen. Without masks or local darkness, all that shows is a coloured point light (invisible at 10 lux noon), a mote ring and the state changes of the props inside the reach. If players see 'some things changed near the turtle' rather than 'it is dawn in that circle', the wow collapses into a radius toggle.

The cheapest test is about two days of work and one owner round-trip:
1. Add `local_hour(e)`, a single hour source with reach and exit hysteresis, and `binds by: local` to the core.
2. Build it in the sandbox chapter with one Lokum source, six opted-in props (flowers open and closed, a window emissive, a lamp, a drift scale_y), one schedule actor (a sleeping and waking cat) and one 2D occluder.
3. Dump two FrameViews from `st_sim` (sky 12:00 with Dawn in the glass; sky 20:00 with Noon) and render them through the Blender previz.
4. If the previz reads, send exactly two automatic Unreal screenshots of the same frames to the owner's PC.

Show the frames to someone who knows nothing about the design. If they cannot say which part of the frame is a different hour, without text, the concept needs a stronger cue before any chapter is rewritten.

## Judge: critic — winner entry-A

All six entries share one idea: a carried or placed zone of another hour on top of a sky you can turn. The researcher is right that the bubble on its own is Skyward Sword's Timeshift Stones and Ary's season spheres, so no entry wins on the zone. What decides it is what happens around the zone. Two entries treat the hour as something light carries and passes on: A and C. In them a flame lit from Lokum keeps his hour, light that is blocked carries no hour, Lale's own body casts a 'time-shade', and a lighthouse throws an hour across a fjord. That is the only grammar here with no shipped precedent. It also fits the story best: a game about keeping time kindly, where Grandpa's light is handed from flame to flame and finally to the town clock. I would remember a year later a street holding four times of day under four lamps. I would not remember another sphere. A is the most rigorous version: exact rules, hysteresis, nearest-unblocked resolution, a BFS validator, and emergent behaviour that falls out of the rules without being authored (herding creatures with the edge of a pool, a 'rumour of morning' running lamp to lamp). C has the single strongest puzzle and the warmest emotional object (Grandpa's amber glass). B, D and E are well-crafted bubbles with directional pocket suns, so their main asset is a nice visual and their originality is weak. E also carries the heaviest Momo risk. F has the most original combination rule (overlapping jars blend their hours, and opposite hours make an eclipse) but is too thin to build and looks the most like Ary. A has two problems to fix: its prologue is a frozen tableau that reads as Momo, and its noon readability is unproven.

**Grafts:** Grafts onto A. (1) From C, make the Street of Four Hours the IX centrepiece: four lamps, each lit from a taper carrying a different glass, make four routines true at once and pass the rooster basket down the street. It replaces A's baker-and-cat puzzle, which can become optional. Also take C's XII fog that answers to the beam's hour, where a Dawn beam thickens the fog and a Noon beam clears a lane. It is a kinder, funnier wrong answer than A's single correct lens. (2) From C, Grandpa's amber glass as Lokum's first, prologue-only hour, but framed as a warm memory (the last afternoon they spent together), never as an hour Grandpa gave out. A's 19:40 already gestures at this; use C's framing and avoid any keeper-of-time reading. (3) From D, the pause: holding the current sky hour stops time-integrating things (the X incense ember). It deepens X at no extra rule cost, because A already has 'held'. (4) From B/D, use the hour's real sun direction for the Lokum pool, but only for the IV shadow-key beat (D's Nil shadow clock, which needs a 9.5° sun), with a painted-shadow-strip fallback. Do not make it a general rule. (5) From F, consider overlap-blending as a late-game twist (XII or the finale only): where two hour-lights overlap, the overlap takes the midpoint hour. Do it only if the validator and readability tests pass; otherwise keep A's nearest-wins rule. Cuts from A: drop the frozen-tableau prologue, the glass jet and the pigeon hanging mid-flap. Saatli stays a calmly stopped clock with breathing life (cats, wind), and Lokum's pool makes clocks and routines run rather than unfreezing the world. Also change the XII 'dry circle through the sea' trailer, which echoes Skyward Sword and Moses; lead the marketing with flame passing an hour and Lale's own shadow instead. Use fewer modes in the glass: fold 'held' into a simpler gesture, and introduce the beam evaluator only in XII.

**Biggest risk:** Readability: players have to see where an hour-light ends and that a flame passed its hour on. That must work without text, at 16 m camera distance, including against Nil noon sun, using only point lights, mote rings and state changes. If the pool and its inheritance do not read, the idea collapses into 'invisible rules change NPC states'. The cheapest early test needs one core plus previz slice, before any chapter rewrite. Add a toy hour_field evaluator to the core with two sources, one occluder and about 10 tagged props (flowers, a cat schedule, a lamp). Script st_sim so a flame lights a lamp, Lokum walks away, and Lale steps between the lamp and the cat. Render previz frames at IV 12:00 and IX 20:00, then do one owner-PC Unreal screenshot pass of the same FrameView dump (point light plus mote ring plus modulate disc). Show five silent frames to two non-gamers and ask what is happening. If they cannot say which things live at the other hour, enlarge the motes and state changes before committing.
