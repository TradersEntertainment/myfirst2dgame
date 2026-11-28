# Gündöndü · Sunturn — the quality bar (BINDING)

*Kalite çıtası — bağlayıcı. Sahip için iki sayfalık Türkçe özet: `docs/quality/OZET_KALITE_TR.md`.*

Written 2026-11-27 (night) by the director's chief of staff from the ten discipline audits in `docs/quality/`, the two
completeness addenda (`addendum_round1.md`, `addendum_round2.md`) and the critics' verdicts. Under `DIRECTION_V2.md`
(which it serves) and beside `TECH_SPEC.md` (which it does not change). **Every brief written from now on cites this
file** by section and statement id (e.g. "QUALITY_BAR §3 C-3"). The full numbers behind each short statement live in
the audit named in brackets; this file is the contract, the audits are the reasoning.

---

## 0. What finished means here

**Finished** is a word only the gate of a discipline may say, and it means all of these at once:

1. **It has been seen, heard or played in the place the player will meet it.** A picture is finished when the
   *engine* frame passes, not the Blender frame (§2 A-10, §4 C-6). A sound is finished when a human has heard it
   in an engine capture (§5 S-11). A motion is finished when its strip, its meters and a blind description agree
   (§3 M-12). A feel is finished when the owner has had it in his hands (§11 G-2).
2. **It passed the instruments and the blind viewer.** Agents cannot watch motion or hear sound, so nothing is
   called finished on an author's word: the shared judge kit (`pipeline/judge/`, brief `judge-kit`) measures it,
   and fresh agents with no project context (or humans) describe it without being told what it is.
3. **It stands beside the golden slice.** From the day the golden slice exists (90–120 s of one evening lane in the
   KF1 street, finished in every discipline, packaged, frozen; addendum AD-53), every review shows the new thing
   side by side with it, and every meter's pass marks are calibrated on it. Before it exists, KF1 and the signed
   design documents are the reference.
4. **It holds at every distance it is seen**: at game size (1080p, 117 px/m, Lale ≈ 194 px, her head ≈ 26 px, a
   wick flame ≈ 6 px), at 320 px wide (a phone, a store thumbnail), and — where the game ever shows it close — up
   close.
5. **It belongs to one game.** It obeys the hushed palette (only light has colour), the year (October–November
   2004, an Aegean hill town; the year never shown), the tone (adult, quiet, humane, dry humour, never cozy,
   never horror), and it contains nothing of the retired world journey or storybook look.
6. **It is in the build and it is safe.** It is registered, licensed, versioned, deterministic where the core owns
   it, inside its budget, and changes no outcome it should not (effects never feed back into rules).

**Shown to the owner** means the same as finished, with one honest exception: a working tool (a greybox lane, the
light maquette, a beat strip with greybox people) may be put in his hands **labelled** "kroki / test — oyunun
görüntüsü değildir". Nothing else that fails a statement below is ever shown to him as the game.

**Who says "finished"**: each discipline section ends with its gate. The director signs; the owner's word overrides
anything afterwards. A thing that passes its gate on paper but which the owner or a stranger calls "unfinished" goes
back to its gate.

## 0b. What we refuse (game-wide; each audit's refuse list stays binding for its discipline)

- **Placeholders shown as final**: boxes, blank signs, default materials, white-ball flames, stacked-sphere smoke,
  test overlays, storybook skylines behind UI, the engine's default icon.
- **Children's-game and "cozy" signals**: rounded fonts, big heads, candy colour, kalimba/music box/glass-sparkle,
  "you did it" sounds, mascots, cheering, cute clips (`hop`, `cheer`, `wave`), "Grandpa".
- **Reward machinery**: score, combo counters, grades on screen, collectible counters, "7 / 40", empty slots,
  achievements that list secrets, celebratory stings, sparkle on success.
- **Violence and horror grammar**: killing, health, death screens, a bestiary, glowing eyes, tendrils, growls,
  jump scares. Karaltılar are people's evening halves: lifted, never struck.
- **Explaining**: a narrator, a codex, tutorial text beyond one context glyph after idle, any line that names a
  feeling, music that tells the player what to feel.
- **Studio-scale habits that would hurt a team of one**: motion capture, motion matching, Animation Blueprints,
  Sequencer, Niagara, World Partition, MetaHuman, cloth simulation, middleware audio, hardware ray tracing, an
  engine upgrade mid-production, a 40-day weather *simulation*, a 600-asset pipeline before one street is
  finished, nine separate judging tools, five separate parity tests, a seven-stage paper gate per scene.
- **Cultural falseness**: generated or processed ezan; Qur'anic or Arabic script as ornament; the mosque as a
  platform; orientalist clichés (evil eyes on every door, hookahs, domes in every skyline, Hicaz-as-"East",
  darbuka grooves); real brands, parties or living people; swallows in October.
- **Hype**: exclamation marks, superlatives, "epic / cozy / relaxing / magical", promises the build does not keep.
- **Scale creep**: a second town, extra interiors, more households, more languages, photo mode, HDR, consoles —
  before the main street, the workshop, the first household and the golden slice pass their gates.

## 0c. Do not fix (the praised things our own fixes must not sand away — AD-55)

Each package checks this list before it closes. Lokum is slow and is never carried (he catches up off screen). An
authored walk-and-look beat is not dead time. Noon shadows and midnight sleepwalkers are decided by AD-39, not by a
rule count. Overheard murmurs stay uncaptioned by default (captions carry meaning, not every murmur). No HUD unless
the player opts in. One warm pool per frame: hour bands are separated by **shape and drift before hue**. Restraint
beats juice (AD-43 tonal gain). The real 2004 mourning calendar (üçü, yedisi, Ramazan, kırkı on Bayram morning,
14 Nov 2004; the 31 Oct clock change) is the structure. The stopped tower and the 05:17 catch are never "skipped" by
a black-out. The dry humour of the town (the cat at her supper, the snore, the baker talking to his dough) survives
every "adult" pass. At least one household refuses or cannot be joined (İsmail refuses; Hilmi & Fatma cannot be cured; three households stay dark). No death, no fail screen. The
grandfather's voice is a human Turkish voice. The game is short: density, not minutes.

---

## 1. Play: space, content and feel  [addenda AD-01…AD-16, AD-34…AD-46; ACTION.md; design-ux §1.3–1.6]

The critics' main finding: the audits judged frames, not hours. This section owns the hour in the player's hands.

- **G-1 Feel is hers.** Every number of `ACTION.md` §2–§3 is a native-tested core value; the owner calls the jump
  "hers" (not floaty, not stiff) and finds strike and bounce unprompted (feel lab gates A, B).
- **G-2 Fun is measured in hands, early and always.** Every playable build gets the owner's 10 minutes and five
  1–10 scores (fun, control, weight, rumble, "again?"); any score < 6 opens a tuning task before more art is spent
  on that half of the day (AD-02). From the first dressed scene, one person who is not the owner plays each
  milestone build cold (DX14).
- **G-3 Streets flow.** Every evening street has a metric greybox built from `feel.json` numbers, passes the flow
  meter (no unauthored stop > 1.5 s, no chain gap that breaks a 3-link rhythm, next goal visible ≥ 80 % of run
  time) and scores ≥ 7/10 "akıyor mu?" from the owner **before art dresses it** (AD-01).
- **G-4 Evenings escalate.** Every karaltı changes what the player does (a one-line verb test: "this evening I had
  to ___"); no two consecutive evenings share their centrepiece pressure; every act adds a never-seen combination;
  testers name something on evening five they did not do on evening one (≥ 4/5) (AD-04).
- **G-5 Mornings surprise.** Every ★ puzzle has one trick, stated in one sentence by ≥ 4/5 blind readers of its
  solve strip; no trick is the core of more than two puzzles; "fair but dull" twice → reworked once, then cut (AD-05).
- **G-6 Reunions differ as play.** No two consecutive reunions share flame source and threshold type; a blind
  reader describes ≥ 10/13 as different acts (AD-06). The karaltı's hour is **deduced** from ≥ 2 morning clues,
  never guessed (blind readers name it from the morning strips ≥ 4/5; cycling ≥ 4 bands is flagged) (AD-37).
- **G-7 Rule load is counted.** A curve of active rules per hour of play exists; no new rule after hour five
  without the director's signature; the "right hour" grain (band or numeral) is decided and the picture shows it (AD-10).
- **G-8 Dead time is capped.** Decision-free time ≤ 25 % per household; no uninterrupted transit > 30 s unless it
  is an authored walk-and-look beat (AD-07).
- **G-9 The town answers.** Every reunion leaves a seen and heard change in every later scene; unreached households
  thin by act (never by a timer); a script fails a lane whose early and late states do not differ (AD-15, AD-36).
- **G-10 The finale is played.** Putting out the lantern and winding the clock are held inputs, never
  auto-completed or skippable; blind players asked "who ended it?" answer "I did" ≥ 4/5; the finale is built right
  after the slice and played at every milestone (AD-38).
- **G-11 Readable night.** Playable iron catches flame light; decor that looks playable is unpolished or broken in
  silhouette (≤ 1 of 5 blind viewers picks decor as "I'd jump there"); a ledge reads at 190 px (AD-12, AD-46).
- **G-12 Never stuck, never told too early.** K1–K11 hold by validator; a hint ladder with a last rung on request;
  teach before test is a validator rule; after 3 failures of a leg the assist is *offered*, never imposed (DX5, DX6, D17).
- **G-13 Content budget is honest.** The household count is decided against measured cost per household (morning
  minutes, evening minutes, seam, assets, bodies, lines, voice minutes) before content production (AD-30).

**Gate:** the design lead (level and encounter design) with the replay meters (flow, dead time, rule load) and the
headless solves; the owner's scores on the packaged build; blind readers for G-5/G-6. **Finished** when the street,
evening or household passes its meters, the owner's score ≥ 7, and, from M3, one stranger's cold play.

## 2. Art: environments, materials, light, colour  [art-environment.md B1–B30; AD-12, AD-40, AD-46, AD-49]

- **A-1** A colour script exists (one frame per beat on one strip); every built scene names its cell; a blind viewer
  tells the four faces of the day from the strip ≥ 4/5; no two adjacent beats share key hue and mean value.
- **A-2** Only light has colour, and the frame is never monochrome: at night ≥ 2 light hues each ≥ 1.5 % of the
  frame; no 30° hue band holds > 85 % of chromatic pixels; the hour-light is the most saturated thing in its frame.
- **A-3** Values: the 160 px five-value thumbnail shows focal point, play path and layers; layers step ≥ 0.04 L; the
  night sky is ≥ 0.04 L darker than the moonlit wall; no dead horizontal band; rest ≥ 30 %, detail ≤ 40 % and
  detail peaks on the focal point and the play path.
- **A-4** Exposure targets of `ART_DIRECTION.md` §5.4 hold on the displayed frame; at 320 px the pool, Lale and the
  story window still read.
- **A-5** Every surface comes from the coded material library (with the 2004 materials: render, concrete, asphalt
  patch, galvanised steel, enamel, plastic, PVC); generated and code assets are indistinguishable in a lineup.
- **A-6** Nothing in the play and near layers is clean: wear with a cause, a mend, grime in corners; wetness is a
  parameter and appears only where water stands or falls.
- **A-7** Every visible sign is designed Turkish of 2004 (brush logic or period print), correct to the dotted i, or
  deliberately unreadable; no blank board, no English, no real brand.
- **A-8** Every screen-width has the three layers (large read, life at hand scale, a secret) recorded in the scene
  ledger and checked by script; each household's dressing says who lives here, what they do, what they lost; the
  other half of the day leaves a trace.
- **A-9** Plants and life are true to an Aegean October–November and move with the scene's one wind; no flower
  competes with the scarf or an hour band.
- **A-10** Every scene × face has a light plot; every practical lights something and shows the mark of its life
  (soot, dust-free disc, moths on mild nights).
- **A-11** Sets are solid for Lumen: no light leaks through façades, backs present where reflections can see them.
- **A-12** The backdrop is a painting (DIRECTION_V2 §4.6d; the vista round's `VISTAS.md` sets its own bar): layers
  of air, a drawn skyline, the true sky of the date, a far thing that moves the heart.

**Gate:** the environment art director with the judge kit's frame report (A-1…A-4), the material and lineup sheets
(A-5), the ledger script (A-8), three blind viewers ("is this finished / a children's game / where does your eye
go"), and from the image-stack round on, the engine frame of the same camera. **Finished** = one sign-off sheet per
scene (`previews/<scene>/GATE.md`: block-out played → lit → dressed → secrets placed → engine frame → blind test),
signed by the art director and the director; never a seven-document process.

## 3. Characters and creatures  [characters-creatures.md B1–B29]

- **CH-1** Every named person is identified by name from a black silhouette at game size ≥ 90 %, at the 05:17
  value and in noon flat light; nobody reads as Lale, nobody living reads as a karaltı.
- **CH-2** Proportions are naturalistic (adults 7.5 heads); clothes belong to an Aegean town in 2004 and to each
  person's age, trade and money (zero anachronisms on review); four dressings per principal.
- **CH-3 Karaltı**: blind viewers say a "person" word and never a "monster" word; feeling words of sadness or longing
  ≥ 3/5; each matches its own person ≥ 4/5; it sits ≥ 0.04 L below its background, never pure black; it moves
  without weight; the lift shows the face in colour for 0.6 s and the night comes off like a cloth; previz and
  engine within 0.05 L.
- **CH-4 Lokum** passes a *Testudo graeca* checklist (no sulcata spikes, matte worn scutes, the chipped rear
  marginal), reads as "a tortoise and a lantern" at game size by day and night ≥ 4/5, walks a true diagonal-couplet
  gait with ≤ 5 mm foot slide, and his lantern and bell settle within 1.5 swings.
- **CH-5** Skin is never waxy (wax meter in the candle portrait); eyes dark with no catchlight at game size; hair a
  mass with loose strands, never a helmet; wool, linen and print read as cloth; hands hold things by the rim,
  nothing fused.
- **CH-6** Animals are field-guide true, in season, rigged, never dressed or performing.
- **CH-7** Every character passes the `character` profile and gates G0–G5 (generation → board → lineup → rig and
  weights → motion strips → engine frame), with evidence filed; nobody is shown to the owner before G2.

**Gate:** the characters director with lineup and confusion sheets, the wax meter and five blind viewers who were
never told the design; G5 engine frame from the PC helper. **Finished** = G5 passed and the figure seen beside Lale
at game size in the golden slice's light.

## 4. Animation and acting  [animation-acting.md M1–M30; AD-13, AD-14, AD-45]

- **M-1 Feet stick**: ≤ 5 mm drift per contact in loops, ≤ 15 mm across starts, stops, turns and clip changes.
- **M-2 No pops**: ≤ 15 mm (body) / 40 mm (chain tips) per 60 Hz frame beyond the pose's own motion, at every
  transition of the master clip list.
- **M-3 Input beats animation**: the body leaves the ground on the press step; the pose reaches the new action's
  first key within ≤ 3 frames; no clip ever locks input.
- **M-4 Weight**: pelvis bob walk 3–5 cm / run 6–9 cm; air poses driven by vertical velocity (no fixed jump clip);
  blind viewers say "heavy / grown woman / tired" before "light / bouncy"; the run carry is never a lance.
- **M-5 Hair and cloth**: each spring chain within ±15 % of its designed frequency (braid 0.9 Hz pendulum, never a
  whip), settles in ≤ 1.5 swings, < 2° residual after 1 s, identical within 1° at 30/60/144 fps, nothing through
  her body at the game camera; every swing has a cause.
- **M-6 Character**: ≥ 4 idles per face of the day, no visible loop in 30 s; her tells (watch, yawn, seeds, knee
  rub) fire by data; morning and evening gaits told apart blind 4/5; her action body follows the mourning arc
  (early acts "tired / grieving", late acts "freer").
- **M-7 Hands meet the world** within 1 cm of the grip, eyes before hand; prop swaps on hidden frames only.
- **M-8 Others**: Lokum is a tortoise (M22), the karaltı has no weight, townsfolk always do something with a
  purpose and are never in phase — except the morning souls' signature repeats, which read "on purpose" ≥ 4/5.
- **M-9 Faces by distance**: at game size head direction only; in the few close shots blinks, gaze, breathing and a
  murmur jaw; nothing looks into the lens except one authored moment.
- **M-10 Events are frame-exact**: every step, landing, tap and swish fires sound, rumble and dust within ±1 frame
  of the contact.
- **M-11** No mocap look, no vendor clips, no retired children's clips.
- **M-12 Gate before eyes**: spec sheet, strip, meters JSON passing M-1…M-5, a blind description matching intent.

**Gate:** the animation director with the judge kit's motion meters and strips and five blind viewers; engine parity
silhouette IoU ≥ 0.97 from the parity harness. **Finished** = M-12 passed and the clip played in the golden slice.

## 5. Camera and cinematics  [camera-cinematics.md C1–C37; AD-20, AD-47, AD-48]

- **C-1 One canon**: 21 m, 24.7° vFOV, 64 mm filmback, f/1.4, look height 1.9 m — the same numbers in core, previz,
  probe files and briefs, enforced by a diff test; far layers blur 5–7 px, play ≤ 0.5 px.
- **C-2 Framing in play**: walking line 22–26 % from the bottom; Lale 33–45 % from the trailing edge; ≥ 9.5 m of
  street visible ahead at run speed; lead eases 0.6–0.9 s, follow ≤ 0.25 s; no jump-arc follow, re-frame on
  landing 0.35–0.5 s, look-down on falls > 1.5 m; karaltılar and glinting targets kept ≥ 1 m inside the frame.
- **C-3 Stillness**: when she stops, the camera settles within 1 s and then drifts ≤ 1 px/s; kicks, not shake.
- **C-4** Foreground never hides her: > 30 % occlusion of Lale or a karaltı is a meter failure; framers fade.
- **C-5** Every camera zone has a card (distance, ground band, focal area, far thing, rest area, hours) whose 160 px
  thumbnail reads as five values.
- **C-6 One image in two renderers**: the grade-parity chart differs ≤ 0.03 L and ≤ 0.02 C per patch between previz
  and engine; manual exposure from the hour's mood key (walking into a pool moves the moonlit wall ≤ 0.02 L);
  window and lantern glass never clip (≤ 0.2 % of pool pixels); no chromatic aberration, flare or dirt; grain
  shadow-weighted and kept on so dark gradients never band, and night footage survives H.264/VP9 at platform bitrates.
- **C-7 Dark-room comfort**: mean frame luminance never rises faster than the AD-47 ceiling (start: +0.15 L/s, never
  +0.08 L in one frame) across dawn, menus, the notebook at night (night paper), loading and first run.
- **C-8 Cuts and letterbox**: 2.39:1 only for set pieces, arrivals, shivers, reunions; a written transition grammar
  (J-cut doors, dips to the scene's darkest colour, fades only for ellipses; never a dissolve or wipe); every cut
  resets temporal history.
- **C-9 Directed scenes**: the player's causal input happens in the play frame and the camera answers ≥ 0.5 s
  later; every reunion has a shot list and an animatic strip; sound leads the cut; return to play blends 1.2–2 s.
- **C-10 Opening and ending**: control within 60 s warm / 90 s first run; no engine splash, studio mark ≤ 3 s; the
  first image is a composed vista; the ending and credits are cinema over the town at its new dawn.

**Gate:** the DP (camera director) with the judge kit's frame-position plot, exposure-over-time and temporal-ghost
meters, a shot card per shot (frame, meters, strip, blind answer, pass/fail per statement) and the engine capture.
**Finished** = the shot card is green on the engine capture, not the previz.

## 6. Audio  [audio.md A1–J3; AD-22, AD-23, AD-51, AD-52]

- **S-1 Tone**: zero retired timbres or reward sounds (grep of catalogue and prompts); the karaltı never growls;
  sound leads every shiver (a fall ≥ 10 LU for ≥ 2 s, then exactly one new sound).
- **S-2 One theme**: the tower's chime exists as notation before any recording; the evening's iron phrase is built
  from its intervals; it is never heard whole before F; a Turkish musician signs "not pastiche, not exotic";
  generated music never carries the theme.
- **S-3 Music is rationed** (≤ 40 % of ordinary play), changes by layers on musical boundaries, never restarts.
- **S-4 The town is a clock**: blind listeners name the face of the day from 20 s captures ≥ 5/6; real events at
  real hours as positioned emitters; no bed < 120 s and no audible repeat; four calendar states differ in ≥ 3 events;
  no pulse or tick while the tower is stopped.
- **S-5 Her, him, fire, iron**: Lale's crêpe steps are the quietest in the game; everything she carries sounds only
  when it moves; fire has a voice per state (gives / takes / refuses sorted blind ≥ 4/5); struck iron within ±5
  cents of the phrase; Lokum sounds like a tortoise.
- **S-6 Rumble is written with sound**: every row of `ACTION.md` §6.1 has its paired sound, aligned ≤ 1 frame.
- **S-7 Voice**: the notebook's voices are cast and signed by the owner; every Turkish line passed by a native Aegean
  speaker; −23 LUFS ±1; real Turkish murmurs, never gibberish.
- **S-8 Respect**: the ezan only as a licensed or consented real recording at true hours, from a distance, never
  under action, never generated, never a cue.
- **S-9 Mix**: −24 LUFS ±2 integrated, ≤ −1 dBTP, LRA ≥ 12 LU default and ≤ 8 LU in night mode; the voice ≥ 10 LU
  above every bus; hush volumes ≥ 6 LU quieter; side-on pan and depth; folds to mono; the interface has its own
  quiet instrument-world sounds; focus loss mutes.
- **S-10 Rights**: every cue has a provenance row; nothing is registered with Content ID; a private upload test
  passes before any public video.
- **S-11 Heard**: every shipped sound has `heard_by` and a verdict, from an engine capture. Measured-only is not finished.

**Gate:** the audio director with the judge kit's audio plug-ins (loudness curve under the event timeline, repeat
detector, phrase verifier) on an engine capture, the owner's blind A/B listening page, and a native listener where
S-2, S-7, S-8 apply. **Finished** = S-11.

## 7. Effects and atmosphere  [vfx-atmosphere.md F1–T6; AD-11, AD-17, AD-35]

- **FX-1 Fire is fire**: dark zone, blue base, luminous body, soft tip; never a sphere or a bulb; reads as a flame
  at 6 px and its band reads from glass, halo and the lit surface (≥ 4/5 blind); a bulb fails the same test.
- **FX-2 Still air, steady flame**: idle drift 0.5–3 Hz ≤ 8 %; flutter only as an event; light, shape, glass and
  sound flicker from one core signal (correlation ≥ 0.8); it leans and recovers; it never freezes (not in hit-stop).
- **FX-3 Every state change is drawn** (kindle, give, refuse, cap, snuff, blow-out, pinch); none is a cut.
- **FX-4 The pool's sun is its flame** (≥ 4/5 name the source); motes are dust, never sparkle (0/5 "fireflies");
  bands differ in drift as well as colour; a kept evening by day reads through shade (≥ 3/5); the seam is one
  beautiful line made of the two pools' own matter (≥ 4/5) and appears nowhere else.
- **FX-5 The picture's pool equals the rule's pool**: edge error ≤ 5 px at 1080p, lag ≤ 2 frames at run speed.
- **FX-6 The evening's language**: the ember ribbon reads as fire ("embers", never "sword trail"); contacts are
  sparks, dust and bloom, never a white flash; the night comes off a karaltı upward like dust; the wrong hour is
  cold smoke, told apart from the lift ≥ 4/5; her flame throws her shadow, the karaltı throws none.
- **FX-7 Air**: every frame has one to three kinds of airborne matter; every smoke has a source and all smoke bends
  with one wind; breath shows on cold nights; rain, wet-down and drying are finished and never hide the hour cues.
- **FX-8 Technique**: the core computes every effect deterministically; effects never feed back; gameplay cues are
  identical at every quality level; ≤ 2.5 ms GPU at Epic 1440p on the owner's PC (measured); ≤ 3 large flashes per
  second (meter), "reduce flashing / particles" options.

**Gate:** the effects director with the judge kit's strip, six-pixel, flicker, pop, flash and overdraw meters, five
blind viewers, and the parity harness (Blender vs engine at the same core step). **Finished** = engine capture passes.

## 8. Narrative and localisation  [narrative-localisation.md N1–N43; AD-24, AD-34]

- **N-1 Structure**: one beat board for the one-town story; ≤ 6 shivers (one per act, two in the finale), every
  other reunion ends on a detail; ≥ 8 distinct kinds of cost; ≥ 2 warm or funny outcomes and ≥ 1 refusal that stays;
  Lale's right to intervene questioned once; the ending is a renunciation she performs.
- **N-2** Every shiver's cost is named by ≥ 4/5 blind readers of its beat strip; first and last lines fixed and paid.
- **N-3 The notebook**: ≤ 110 voiced lines, ≤ 12 minutes; one refrain ("…, dedim."), one break; no line names a
  feeling; his hand is his generation's; the English is written, not translated; every Turkish line read aloud by
  a native Aegean speaker over 60.
- **N-4 Canon**: one canon file; a checker recomputes dates, weekdays, Ramadan and Bayram 2004, the 31 Oct clock
  change, sun and moon at 38.45° N, every age — zero contradictions (the KF1 sky must be 2004's).
- **N-5 Secrets** are legible at play scale (≥ 24 px) or reachable by the linger insert; never explained, never counted.
- **N-6 Faith and mourning** are shown as the town lives them, checked by two native reviewers (one devout, one
  not) and paid sensitivity readers; national imagery (10 Kasım, flags) likewise.
- **N-7 Onboarding without words**: after the first evening ≥ 4/5 say the karaltı is part of a person; after the
  first reunion ≥ 4/5 say the halves were one person; no-Turkish readers understand each household ≥ 4/5.
- **N-8 Both languages everywhere**: key parity, context comments, Turkish typography lint (quotes, apostrophes,
  İ/ı, 05.17), every glyph designed; no journey or toy string survives (CI grep).
- **N-9 Captions**: subtitles on by default (≥ 46 px option, box ≥ 4.5:1); story-carrying sounds captioned as writing.
- **N-10 Glossary and style guide** exist and the lint enforces them; credits, content notes and store text exist in
  both languages and promise nothing the build does not keep.

**Gate:** the narrative director with the text meter and lint, the canon checker, beat strips read by blind agents
then paid human readers (Turkish, ≥ 2 Aegean, ≥ 2 over 60; English natives). **Finished** = meters green, blind
reads pass, native read logged.

## 9. Design, interface and accessibility  [design-ux-accessibility.md D1–D46; AD-41, AD-44, AD-50]

- **U-1** Control within 60 s warm; every verb taught safe → tested → twisted; no text instruction unless the player
  idles 8 s in a teaching space; the first ten minutes measured on 5 new humans (D4).
- **U-2** The session unit (an evening-to-morning) ends cleanly with an autosave, a written line and one open wish;
  ≤ 2 min lost at any kill; three slots; a "where was I" beat after long gaps.
- **U-3** No persistent HUD; text body height ≥ 26 px at 1080p (≥ 9 px at 1280×800), contrast ≥ 4.5:1 over the real
  picture, measured on renders.
- **U-4** Glyphs come from live bindings for the last device (Xbox, PlayStation, keyboard); one button never carries
  two verbs in one context (today's pad X / keyboard J double bindings are bugs); full remapping; every hold has a
  toggle; one-hand presets.
- **U-5** The seven hours are separable without hue (engraved marks on every glass; drift; sound); cross-side pairs
  pass all colour-vision simulations; the carried hour is knowable at a glance (opt-in echo).
- **U-6** Options (Turkish first) for text size, subtitles, captions, print instead of handwriting, shake, kicks,
  dolly, flashes, motion, rumble, game speed, timing, hints, numerals; presets set values, never lock them.
- **U-7** Errors (pad lost, save failed, disk full, audio device lost) pause and explain in Turkish first, in the
  instrument style; no engine dialog ever.
- **U-8** Quiet verbs exist (sit, drink at the çeşme, take the tea, touch the shell, look) and are never counted;
  the journal shows people and what is known, never a checklist; a reunion can be watched again.

**Gate:** the design director with the judge kit's text, contrast, colour-vision and binding meters on every UI
render; the stalled-bot hint run; human playtests per DX14. **Finished** = meters green at every layout and text size,
and the first-hour measures met by humans.

## 10. Technology and production  [technology-production.md B1–B32; AD-25…AD-33, AD-53…AD-63]

- **T-1 Stability**: 0 crashes in 30 unattended slice replays; a 2-hour soak within 5 % memory; a player-findable
  crash file, nothing uploaded; alt-tab, unplug, sleep and monitor change leave the game paused and sane.
- **T-2 Pacing**: owner's PC 1440p locked 60, p99 ≤ 16.9 ms; modest machine (or labelled stand-in) 1080p 60, p99
  ≤ 18 ms; no hitch > 25 ms after first boot (PSO included); render interpolation so Lale's screen position is
  monotonic at 60/75/120/144/165 Hz and VRR; jump to photon ≤ 3 frames.
- **T-3 Boot**: double-click to the first composed frame ≤ 12 s cold on the modest machine; no "compiling shaders"
  text; never a loading screen in normal play over 2 s.
- **T-4 Product**: one command makes a Shipping zip that runs by double-click from a Turkish path with spaces on a
  clean Windows account; it reaches a friend through SmartScreen and antivirus with a one-line instruction or a
  signed channel; version string everywhere; `THIRD_PARTY.txt` backed by dated licences; the ElevenLabs music
  licence verdict written before any public build.
- **T-5 Saves**: atomic, backed up, versioned, migrated; 200 kills during a save never corrupt.
- **T-6 Checks**: every push runs the Linux gate; nightly engine replay with digest match, parity sheets and goldens
  (stale, not red, after tuning); toolchain pinned (UE 5.8.4, MSVC 14.44, Blender, generator model ids).
- **T-7 Production**: one ranked backlog with at most **8 packages in progress**; dated milestones with exit tests;
  text lock before voice; polish ≥ 25 % of the schedule; the weakest scene is cut at every milestone; at most three
  owner decisions a week on one card (`docs/handoff/KARAR_KARTI.md`), each with a default.
- **T-8** Nothing is called final until seen in the real engine, in a packaged build, at the modest preset.

**Gate:** the technical director with the gate summary, the pacing strip, the frame-time strip, the build card (zip
size, cold/warm boot, log path), the nightly sheet. **Finished** = green on the owner's PC in a Shipping build.

## 11. Identity and presentation  [identity-presentation.md I1–I61; AD-26, AD-61…AD-63]

- **I-1** One spelling: **GÜNDÖNDÜ · SUNTURN** as lock-up, *Gündöndü* / *Sunturn* in running text, everywhere.
- **I-2** Every word outside the notebook passes the voice lint (no "!", no superlatives, no hype, Turkish first).
- **I-3** A drawn wordmark with a small-size cut keeps all six diacritics at 184×69; it belongs to brass, dial and
  lamp-black, not to fantasy or children (blind ≥ 3/3).
- **I-4** One master key image — the cover of `LALE.md` (the first dusk, the kneel, the match at Lokum's lantern) —
  rendered from the game's final assets in the game's light; reads at 10 % size; no "children's game".
- **I-5** The main menu is a live scene of the game that knows the hour and shows restored households without a
  counter; pause holds the live frame; the journal is the physical notebook organised by the town.
- **I-6** Only EB Garamond and the two hand-lettered hands ship; the retired rounded fonts are absent (test).
- **I-7** A Windows icon at all sizes; window title and metadata use I-1.
- **I-8** Screenshots and trailers come only from the engine; the trailer's first six seconds read without sound,
  spoil no shiver, never play the chime whole.
- **I-9** Store page, press kit, demo, rating answers and boot photosensitivity screen exist before any public
  build; the demo is a cut of the real game with no spoilers in its paks and no "THANK YOU FOR PLAYING!".
- **I-10** Tomorrow the owner can show one card; next week one mood film — each made only of finished frames.

**Gate:** the identity director with the judge kit's ladder (every size), brand wall, store mock, micro-trailer and
type lint; three blind viewers ("what game, for whom, what do you do, what is the name"). **Finished** = the brand
wall reads as one hand and nothing on it is a stand-in.

---

## 12. How this file is used and changed

- A brief names the statements it must meet; its "done means" quotes them. An agent that cannot meet one says so in
  its final answer — it never calls the work finished.
- A number here is a starting value where the audit marks it [P]; the golden slice calibrates it once, and the change
  is written here with the date.
- This file is changed only by the director, with a dated line below.

*Changes:* 2026-11-27 — first version.
