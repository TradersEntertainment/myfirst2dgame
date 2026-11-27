# Animasyon ve oyunculuk — kalite çıtası, denetim, iş paketleri

*Animation and acting — the bar, the audit, the work packages.*
Written 2026-11-27 (night) by the animation director brought in for the AAA quality-bar round. Scope: how every
living thing moves and acts — Lale's full clip set and how it is authored, weight and timing, idles and tells,
hands on the world, feet on the ground, transitions, the mirror, hair and cloth, Lokum, the townsfolk, animals,
the karaltı, cut-scene acting, faces, animation events that drive sound, rumble and effects, and the gates that
let agents who cannot watch video judge motion. Binding above this document: `DIRECTION_V2.md`,
`DIRECTOR_NOTES.md` (§8 "characters move by the core", §9, §10), `ACTION.md` (numbers of the body), `LALE.md` (§5,
§7, §9), `TECH_SPEC.md`. Sister audits: `docs/quality/characters-creatures.md` (models, rigs, Lokum's gait rig,
karaltı look, judge tools for appearance) — where a package there already covers a thing, this file names it
and adds only the motion half.

## Sahip için özet (Türkçe)

- **Yön doğru ve araç sağlam.** "Pozları biz yazarız, çekirdek ara kareleri hesaplar" kararı küçük bir ekip
  için en doğru yol (Overgrowth'un az anahtar pozlu yöntemi gibi). `pipeline/charmotion/` bu gece çalışıyor:
  poz dosyaları, ayak sabitleme, iskelet, eteği bacaklardan söküp paneller, çekirdeğin hesapladığı döküm,
  ölçümler. Bu ciddi bir temel.
- **Ama ilk ölçümler, hareketin henüz "bitmiş" olmadığını söylüyor:** yürüyüşe geçişte sağ ayak 28 cm
  kayıyor; vuruş başlarken bir eklem tek karede 43 cm sıçrıyor (göz bunu "takılma" diye görür); örgü
  tasarlanan hızın yarısıyla sallanıyor ve yürürken 33° geride asılı kalıyor (çekirdekteki bir sınır
  hatası; düzeltmesi yalnız prototipte); paltonun ön panelleri koşunun çoğu karesinde bacağın içinden geçiyor.
- **Çekirdekte oyunun ihtiyaç duyacağı dört şey yok:** hıza göre yürüyüş-koşu harmanı, yumuşak geçiş
  (takılma önleyici), merdiven ve yokuşta ayak oturtma (Saatli bir yamaç kasabası — en büyük eksik bu),
  ayna (yüz çevirince karakteri çevirme).
- **Karakterini taşıyan hareketler henüz yok:** saate bakış, esneme, çekirdek çitleme, alacakaranlık
  değişimi, diz çökme (kapak karesi), kapıya el koyma. Kasabalıların oyunculuğu (taziye, el öpme, çay
  bardağını kenarından tutma, "yok" için baş kaldırma) için bir hareket kütüphanesi ve rutin planı yok.
- **Karaltının ağırlıksız yürüyüşü, Lokum'un davranışları, yakın çekim yüzler ve ara sahne oyunculuğu**
  tasarlanmadı; ses tarafında palto, cepteki bozuklukların şıngırtısı, sırığın "tak"ı için hiç efekt yok.
- **Ajanlar hareketi izleyemez:** bu yüzden ilk iki paket bir "animasyon kitabı" ve hareketi ölçen /
  şeride döken / kör izleyiciye anlattıran araçlar. Aşağıda 13 paket sıralı; ilk dördü bu gece başlar.

---

## 0. Frame of reference

Game camera: side-on, long lens, Lale ≈ 194 px of 1080 (117 px/m), head ≈ 26 px, Lokum ≈ 44 px long. The core
steps at 120 Hz (`feel.json` steps), the display at 60 Hz; "frame" below means a 60 Hz frame unless written
"step". Speeds are `ACTION.md` §2.3 (walk 1.4, run 3.6, cap 4.5 m/s; jump apex 0.95 m in 0.39 s). Every
statement in §1 names how it is measured; "blind viewer" means a fresh agent shown only the picture/strip and a
fixed question, never the design text (protocol in P2).

## 1. The bar (testable statements)

What players and reviewers of the best small-team side-on games notice at once when it is absent. Each line is
pass/fail.

### 1.1 Body and locomotion
- **M1 Feet stick.** A planted foot moves ≤ 5 mm per contact in every loop, ≤ 15 mm across any start, stop,
  turn or clip change (meter: foot drift per contact; today's worst 279 mm).
- **M2 Stride matches speed at every speed.** From 0 to 4.5 m/s the cadence and stride come from one
  phase-synced blend (walk ↔ run), never a single clip played faster; cadence stays in adult ranges (walk
  ≈ 1.8–2.0 steps/s at 1.4 m/s, run ≈ 2.6–3.0 steps/s at 3.6 m/s); the 0.11 s acceleration to a run shows a
  push-off, not a slide.
- **M3 No pops.** No joint moves more than 15 mm (body) or 40 mm (chain tips) in one 60 Hz frame beyond what
  the pose itself does, at every transition of the master clip list (meter: per-frame joint jump minus the
  local velocity trend; today's worst 432 mm at strike start).
- **M4 Input beats animation, and the pose catches up.** The body leaves the ground on the press step
  (`ACTION` 2.3); the visible pose reaches the new action's first key within ≤ 3 frames; no clip ever delays
  the body or locks input to finish itself.
- **M5 Weight signature.** Pelvis bob walk 3–5 cm, run 6–9 cm with the low point just after contact; the head
  lags the pelvis by 2 frames on landing; landing drop ∝ fall speed as `ACTION` 2.3 says (0.05–0.25 m).
  A blind viewer of a run strip says "heavy / grown woman / tired" before "light / bouncy".
- **M6 The air is driven, not played.** Airborne poses come from vertical velocity (rise / apex / fall), so a
  0.35 m hop, a 0.95 m jump, a 1.35 m perfect bounce and a 1.60 m vault each look complete; no fixed-length jump
  clip, no apex pose held through a short hop.
- **M7 The ground is real.** On steps, slopes and cobbles each sole is within 2 cm of the surface it stands on,
  no toe hovers, the pelvis drops to the lower foot; on stairs every foot lands on a tread.
- **M8 Turns lead with the head.** In the 0.18 s turn skid the head turns ≥ 2 frames before the shoulders,
  the shoulders before the pelvis; the coat swings the old way for one beat (`LALE.md` §5.3).
- **M9 Silhouette per key pose.** Every key pose of every clip passes the `LALE.md` §3.4 tests at 194 px and
  40 px; consecutive key poses differ (silhouette overlap IoU < 0.85), so the action reads in thumbnails.
- **M10 One line of action at contact.** Strike, plant and vault contact poses show one continuous line from
  rear toe to pole head; the contact pose is held through the hit-stop frames; follow-through overshoots and
  settles.
- **M11 No twins.** Left and right limbs never move in mirror lockstep for more than 6 frames outside
  deliberate symmetric poses (meter: left/right correlation).

### 1.2 Hair, cloth, carried things
- **M12 Designed frequencies.** Each spring chain swings within ±15 % of its designed frequency and settles in
  ≤ 1.5 swings after a stop; residual motion < 2° one second after she stops (no jelly).
- **M13 Frame-rate independent.** The same input gives chain angles within 1° at 30, 60 and 144 fps.
- **M14 Nothing passes through her.** Braid and back tails: zero bone tips inside body capsules; front
  panels ≤ 2 % of frames and never visible at the game camera (render check of the worst frames).
- **M15 Hierarchy.** At the game camera only the primary chains (back tails, braid loop) exceed 10° of
  amplitude; tertiary chains (strands, astrolabe, watch) are near-still (`LALE.md` §5.6).
- **M16 Cause.** Every swing has a cause in her motion or in the space's one wind field; zero wind indoors.

### 1.3 Character
- **M17 Idles carry her.** Standing ≥ 4 s never shows a visible loop repeat within 30 s; at least 4 idle
  variants per face of the day; one-shot fidgets chosen by context (cold, waiting for Lokum, after a long
  breath, tired), never the same fidget twice in a row, none inside a hush volume.
- **M18 Her tells exist and fire.** `check_watch`, `yawn` (also mid-walk), `seeds`, the knee rub are authored
  and triggered by data; a blind viewer of a 20 s idle strip uses words like "tired", "practical", "waiting",
  never "heroic", "cute", "warrior".
- **M19 Morning and evening are two gaits.** Blind viewers tell a morning walk strip from an evening walk
  strip (silhouettes only) 4 of 5 times (`LALE.md` §4: heel-first and stopping short vs longer, lower).
- **M20 Hands meet the world.** On every contact frame (door, lantern bail, taper, crank, astrolabe, basket)
  the hand is within 1 cm of the authored grip and never inside the object; the head or eyes reach the target
  ≥ 6 frames before the hand.
- **M21 Changes are played.** Prop and mesh swaps (braid out, scarf state, pole join, glove, bag on the hook)
  happen on frames where hands or body hide them; no prop appears or vanishes in view.

### 1.4 Others
- **M22 Lokum is a tortoise.** Diagonal-couplet gait, duty factor ≥ 0.75, foot drift ≤ 3 mm, shell roll
  ±3–5°, plastron clear; lantern and bell lag his gait; he never performs for the camera
  (`ART_DIRECTION.md` §8.4). Blind: "a tortoise walking slowly" from ≥ 4 of 5.
- **M23 The karaltı has no weight.** No visible foot contact, no pelvis bob, no heel strike; the weight meter
  reads it as the opposite of Lale; it still reads as "a person" with a posture (blind: "a person", "sad",
  "lost"; never "monster", "enemy").
- **M24 Townsfolk act.** Every person on screen is doing something with a purpose; no two people in phase
  (desync meter); each principal's "gesture to remember" (`CHARACTERS.md`) is recognisable in a 40 px strip;
  grief and courtesy read at 190 px through posture alone (blind test); every Turkish gesture checked for
  truth by a cultural reviewer.
- **M25 Animals are animals.** Each species' gait from field references, foot drift ≤ 5 mm, flocks never in
  phase, reactions to her running and to a karaltı authored (`ACTION` A10).

### 1.5 Faces, cut scenes, events
- **M26 Faces by distance.** At the game camera the face carries only head direction (and a blink nobody
  sees); in close shots: blinks every 3–6 s (100–150 ms), gaze shifts, breathing, the jaw on murmurs; no face
  frozen more than 2 s in a close shot; no lip-sync to words (nobody speaks on screen).
- **M27 Story beats are acted.** Every authored beat (the door, the cover, the second tea glass, F) has a
  staging sheet with ≤ 3 strong poses, timing, look-at targets and camera; played by the same core path as
  play; no mocap look, no generic "sad" clip.
- **M28 Events are frame-exact.** Every footstep, landing, pole tap, coin-hem clink, contact and cloth swish
  fires from an animation event within ±1 frame of the visible contact, with the right surface; rumble only
  from contact events (`ACTION` §6.1); dust and splashes from the same events.
- **M29 The mirror is invisible.** A turned Lale is the mirrored character (props swap sides, `LALE.md` §5.8);
  no shading or normal error in the engine; close shots only in the authored facing.

### 1.6 Process
- **M30 Gate before eyes.** No clip is shown to the owner or merged into the game before it has a spec sheet,
  a strip, a meters JSON that passes M1–M16, and a blind description that matches its intent.

## 2. The audit (what exists tonight)

States: **missing**, **weak**, **in progress but under-scoped**, **in hand**, **fine**.

| # | Item | State | Evidence | Why it matters |
|---|---|---|---|---|
| D1 | Authoring method: key poses as data, sampled by the core | **fine** (decision) | `DIRECTOR_NOTES.md` §8; `pipeline/charmotion/README.md` (pose files, curves, IK solved at bake, `st_motion_dump`) | the right method for one figure at 18 % and a tiny team |
| D2 | The motion toolchain | **in hand** | `pipeline/charmotion/` (bake, build_rig, measure, proto, render, engine_dump, stick); one command rebuilds in ≈ 90 s | the base every package below stands on |
| D3 | First motion test: pictures | **in progress** | `previews/character/motion/` holds 4 PNGs + measurements; the run/jump/strike strips, slow-motion sheets and film named in the brief and README are **not on disk** yet | jump and strike cannot be judged tonight |
| D4 | Run, as seen | **weak** | `lale_coat_length_long_vs_knee_run_gamesize.png`, `lale_skirt_weights_before_after_run.png` (looked): legs read well under the re-weighted coat, the vent opens; but the pole is carried level at chest-hip height, ≈ 1 m of it ahead of her face — at 40 px it reads as a lance charge, against `LALE.md` §7 (5–10° down behind, flame low behind); left fist pumps high at the chest; torso nearly upright with little forward lean for 3.6 m/s | "not a warrior" is the tone; a lance silhouette is the first thing a reviewer sees |
| D5 | Coat re-weighting | **in hand** | the before/after sheet: skirt off the thighs, four chains, vent | the trousers effect is gone |
| D6 | Cloth through the body | **weak** | `lale_motion_measurements.json` `sequence`: with core springs, `coat_fl` 324 and `coat_fr` 330 tip-in-capsule counts over the run; with the prototype push-out 59/47 | M14; panels in thighs are visible at 3× and in close shots |
| D7 | Spring accuracy | **weak** | same file, `tools.core`: braid 0.49 Hz (design 0.9), steady 33° lean at a walk (core limit-clamp bug, fixed only in the prototype copy); strands need 6 half-swings to settle (bar 3); `watch` 21.6 Hz (design 3: aliasing at the sub-step) | "the hair should move beautifully" is measured here and fails |
| D8 | Pops at transitions | **weak** | `clip_change_jumps`: walk 217.6 mm, jump 110.9, stop 94.1, strike 432.4, idle 107.3 mm max per frame | M3; the most common "unfinished" tell in a game |
| D9 | Foot drift | **weak** | `foot_contacts`: run 0.1 mm (by construction, good); walk contacts 11–28 mm; walk start 279 mm; idle 44 mm; strike 8.6 mm | M1; sliding feet are the owner's own "statue" rejection |
| D10 | Jump as a fixed clip | **under-scoped** | `specs/lale_draft_clips.json` "jump": 125 frames on a fixed ballistic arc (ACTION numbers, good); `ACTION.md` §9.1 asks for an air pose set driven by vy | release cut, apex hang, bounces and vaults change the arc every time |
| D11 | The master clip list | **missing** | three lists disagree: `st_player.h` (rail era: `hop`, `cheer`, `wave`, `paint`, `stairs_*`, Lokum `pack_ride`, `flame_sneeze`, `trot`); `ACTION.md` §9.1 (16 Tier-1); `LALE.md` §11 (+ yawn, seeds, dusk/dawn change, basket carry, one-hand mantle) and §9 (ten poses) | "cheer" and "hop" are the children's game the owner rejected; nothing can be scheduled without one list |
| D12 | Core runtime: blending | **missing** | `st_anim.h`: two layers (base + upper mask), cross-fade only, no blend spaces, no phase sync (one `root_speed` rate scale) | M2, M3, M6 |
| D13 | Core runtime: feet and hands on the world | **missing** | no IK, no ground probe, no foot locking in `st_anim`/`st_rig` (IK exists only at bake time in `charmotion`) | Saatli is a hillside of steps and cobbles (`DIRECTION_V2.md` §4.6d); M7, M20 |
| D14 | Mirroring | **in progress** | decided (`LALE.md` §5.8); not in the core; the negative-scale test is capture 6 of `lale_motion_pc_round.md`, not yet run | M29; a wrong mirror ruins every second screen |
| D15 | Idles, fidgets, tells | **missing** | only `idle_a`, `idle_b` poses; `check_watch`, `yawn`, `seeds`, the knee rub exist only as text (`LALE.md` §1.2, §9.9) | the owner asked for "the character"; this is where she lives |
| D16 | Interactions (kneel, door, lantern, taper, crank, astrolabe, basket) | **missing** | the cover is specified to the degree (`LALE.md` §9.2); no clip, no stand-point / alignment data, no hand targets | M20; the cover frame is the image that sells her |
| D17 | Morning/evening change clips | **missing** | `LALE.md` §4 (dusk 3 s, dawn 2 s, buttons 1.5 s) | the premise made visible on her body |
| D18 | Camera-distance motion levels | **missing** | `LALE.md` §5.6 asks for halved limits at game distance; no parameter in the rig format | M15 |
| D19 | Lokum's motion and acting | **missing** | characters audit A8; no rig, no clips; `CHARACTERS.md` "settling" gesture designed | the owner named the tortoise |
| D20 | Karaltı motion | **in progress** (behaviour) / **missing** (motion language) | `ACTION.md` A11 timings (telegraph 0.35 s, lunge 2.6 m/s, unveil 4.0 s, follow 1.6 m/s) and §9.4 pose list; nothing about how a weightless body moves | the evening half of the game; M23 |
| D21 | Townsfolk acting and routines | **under-scoped** | `CHARACTERS.md` gives each person one "gesture to remember" (good); "townsfolk share one rig"; Saatli design (workflow #19) plans schedules, not acting; no gesture library, no desync rule, no cultural review | "never a moment without life"; grief and courtesy are the town's language |
| D22 | Animals' motion | **missing** | characters audit A16; only static cat models | M25 |
| D23 | Faces | **missing** | 80-joint rigs, no face joints (lale_round1 REPORT); `ART_DIRECTION.md` §8.1 gives the restraint rule (fine on paper) | close shots in F and the reunions; frozen faces read as dolls |
| D24 | Cut-scene acting | **missing** | the action runner (fibers) can lock input and teleport (`DATA_FORMATS.md` §R); no staging format, no camera switch in the probe (round 5) | every "shiver" moment is staged acting (`DIRECTION_V2.md` §2b) |
| D25 | Events → sound | **weak** | clip events exist (`footstep_l/r`, `land`, `contact`); `SourceAssets/audio/sfx`: footsteps 8 surfaces × 4 from the storybook set, `sfx_cmn_hop`; **no** coat, coin hem, pole tap, ferrule plant, astrolabe tick, braid on collar, crêpe-sole steps, walk vs run steps | M28; motion without its sound reads as weightless |
| D26 | Events → rumble | **in hand** | `ACTION.md` §6.1–6.2 (complete map, classes, mixer); `st_feedback` in the feel lab | contact-only rumble is exactly right |
| D27 | Events → effects | **missing** (except the flame) | flame lean/stretch/gutter is specified (`LALE.md` §5.7); no landing dust, puddle splash, breath vapour at 05:17 in October, ember from a strike | the small things that make a landing land |
| D28 | Review of motion by agents | **under-scoped** | strips, silhouettes and meters exist for one test; no motion bible, no gate file, no blind-motion protocol, no strip standard | M30; without it "moves beautifully" is never checked |
| D29 | Engine parity | **in progress** | round 8 brief `lale_motion_pc_round.md` (111 bones, 60 Hz dump, captures) not yet run | previz and engine must be one motion |
| D30 | Feel lab's mannequin vs Lale's clips | **in progress, risk** | `feel_lab.md` Tier 0 blocked poses; `st_body.h` exposes landing class, turn skid, recovery; no written contract mapping body states to clips | two motion languages would grow apart |
| D31 | Stale rules | **weak** | `ART_DIRECTION.md` §8.3 still says walk 2.4 m/s and forbids "fidget loops" while `LALE.md` designs fidgets (one-shots) | agents read the older text and obey it |

Already in hand tonight and **not** gaps: the method (D1), the toolchain (D2), the re-weighted coat (D5), the
rumble/hit-stop map (D26), the round-8 engine brief (D29), `LALE.md`'s motion design and ten poses, `ACTION.md`'s
numbers, the characters audit's packages for Lokum's rig, karaltı look, close-face joints and appearance judge
tools.

## 3. Work packages (ordered)

Common to all: read `DIRECTION_V2.md`, `DIRECTOR_NOTES.md` §8–§10, `ACTION.md` §2, §6, §9, `LALE.md` §4–§9, and
`ANIMATION_BIBLE.md` once P1 exists. Python `/opt/sunturn/venv/bin/python`; renders `nice -n 10`, two threads,
one at a time; core code only by the core team under `TECH_SPEC` §4.1 with native tests; look at every strip you
make; nothing of the engine vendor's; never copy another game's motion. Order: **P1, P2, P3, P4 start tonight**
(no dependencies); P5–P7 when P3's first pieces land; P8–P13 as their inputs arrive.

### P1 · `anim-bible` — the animation bible and the one clip list (impact 9, cost 3)
**Needs:** nothing.
**Deliverables:** `docs/design/ANIMATION_BIBLE.md` + `docs/design/ANIMASYON_TR.md` (one page for the owner);
`docs/design/anim/clip_list.json` (the master list, machine-readable).
**Contents:**
1. The game's motion principles in its own words: weight without cartoon (the coat is the squash and
   stretch), few poses and exact timing, input beats animation, posture is emotion, stillness is a rule.
2. **The master clip list** merging `ACTION.md` §9.1–9.4, `LALE.md` §9 and §11, the puzzle verbs of
   `CHAPTERS_V2.md` and the story beats; for each clip: id, owner (keyed / procedural / blend), tier, layer,
   loop, root speed, key poses (named), frame counts at 60 Hz, events with frames, keyed chains, props and
   attachment variants, the gate it needs. Retire the rail-era names (`hop`, `cheer`, `wave`, `paint`,
   `stairs_*`, `ladder`, `pack_ride`, `flame_sneeze`, `trot`) and write the replacement contract for
   `st_player.h` as a patch proposal for the core lead (`CORE_DELTA.md` §10.8).
3. **Timing charts** for the ten poses and the Tier-1 cycles (keys, breakdowns, spacing, holds) as tables
   and as generated pictures (P2's tool).
4. The body-state → clip contract with `st_body` (grounded/air/landing class/roll/mantle/turn skid) so the
   feel lab's mannequin and Lale's clips speak one language (D30).
5. Acting rules: the gesture vocabulary of Saatli (seed list for P9), what is never done (`ART_DIRECTION`
   §8.3 "must not", `LALE.md` §1.3), facial budget by distance (M26).
6. The gates G-M1…G-M5 (spec, strip, meters, blind description, engine parity) and who signs.
7. Corrections to stale text: `ART_DIRECTION.md` §8.3 speeds and "fidget loops" (proposed wording for the
   art director).
**Done means:** every clip named in any binding document appears once in `clip_list.json`, or in its "retired"
list with a reason; a validator script reports zero orphans; the director signs.
**Owner would have said:** "Hareketlerin bir planı olsun; her biri tek tek benden çıkmasın."

### P2 · `motion-judge` — meters, strips and blind viewers for motion (impact 9, cost 4)
**Needs:** nothing (extends `pipeline/charmotion/measure.py` and `stick.py`; coordinate with characters P5, which
owns appearance lineups — this package owns everything that moves).
**Deliverables:** `python -m charmotion.judge <dump> --clip <id>` → `gate.json` + sheets under
`previews/character/motion/<clip>/`; `docs/design/anim/BLIND_MOTION.md`.
**Tools:**
1. Meters for M1–M16 on any core dump: foot drift per contact; cadence and stride vs root speed; pop
   detector (per-frame joint jump minus local trend); pelvis bob and head lag; left/right twin correlation;
   spring frequency, settle swings, residual; penetration counts per chain against capsules; frame-rate
   comparison (the same script at 30/60/144 fps); hand-to-grip distance on contact frames.
2. **Strips** (the animator's eyes for an agent): contact sheet at even spacing; onion-skin ghost of one
   cycle; silhouette row at 194 and 40 px; **spacing chart** (dots of pelvis, head, hand, braid tip per
   frame: even spacing = no ease, the curve shows the arc); a timing bar with events and hit-stop frames.
3. **Blind viewers:** fixed prompts in Turkish and English ("what is this person doing, how heavy, what
   mood, what age?"), five fresh agents, banned-word lists (`ACTION` A11.12; "cute", "warrior"), a scorer
   that matches answers to the clip's intent words in `clip_list.json`.
4. A planted-fault self-test: a sliding foot, a 100 mm pop, a twin and a jelly braid must each fail.
**Done means:** the tool runs on the six dumps of tonight and reproduces the numbers of D6–D9; the four
planted faults fail; one blind round on the run strip is recorded.
**Owner would have said:** "Hareketi göremiyorsanız bile ölçün; 'güzel oynuyor' diye geçiştirmeyin."

### P3 · `core-motion-runtime` — what `st_anim` must grow (impact 10, cost 7)
**Needs:** nothing to start; the core lead schedules it beside M3 (it is the M3b animation half).
**Deliverables:** additions in `Core/st_anim*`, `st_rig*` (new files allowed: `st_ik`, `st_blend`), native tests in
`native/tests/`, data-format sections in `DATA_FORMATS.md` §4, a report.
**Scope, each with a test that names its bar line:**
1. **Spring fixes:** the limit-clamp bug the prototype found (D7), capsule push-out for thigh, calf, spine,
   clavicle and a ground half-space (`proto.py` is the reference algorithm), `set_spring_weight(chain, w,
   fade_s)`, a twist clamp, a per-chain distance level (game / close) (M12–M15, D18).
2. **Inertial transitions** instead of plain cross-fades (decay the offset between old and new pose; one
   pose evaluated, cheaper than a cross-fade; Bollo, Gears of War) — the fix for D8 (M3).
3. **1-D blend spaces with phase sync** by foot-contact markers: walk↔run by speed, air rise/apex/fall by
   vy, lean by acceleration (M2, M6).
4. **Feet:** ground probe from the world (heights under heel and toe from the collision data `st_body` already
   has), two-bone leg IK, pelvis drop to the lower foot, foot locking during stance (M1, M7).
5. **Hands:** grip targets with a reach weight and an alignment warp of the root over the last 8–12 frames of
   an approach (M20). The pole's own slide stays as `ACTION` §9.2 says.
6. **Mirror in the core:** a name-mapped left/right pose mirror applied after sampling, so the shell never needs
   negative scale (fallback for D14; keeps one skeleton asset).
7. **Events with payload:** surface id from the ground probe, foot, intensity (fall speed) — for P11.
**Done means:** native tests for every item; `st_motion_dump` reruns tonight's sequence and P2 reports M1 ≤ 5 mm,
M3 ≤ 15 mm, braid within ±15 % of 0.9 Hz and walking lean < 5°, front-panel penetrations ≤ 2 %; MSVC builds it on
the PC; cost per character per frame stated.
**Owner would have said:** "Takılmasın, kaymasın, merdivende ayağı havada kalmasın."

### P4 · `springs-beautiful` — hair and coat tuned until they are worth watching (impact 9, cost 3)
**Needs:** nothing on the draft (prototype tool), then P3 item 1 for the core version.
**Deliverables:** tuned `springs` in `pipeline/charmotion/specs/lale_draft.json`; keyed cloth layers for
take-off, landing, turn, kneel; `previews/character/motion/springs/` (slow-motion strips of the eight moments
of `LALE.md` §5.1/5.3 behaviour lists: run, jump, landing, turn, strike, stop, kneel, wind); a short report.
**Steps:** fix frequencies to the design (braid 0.9 Hz pendulum, never a whip; tails 1.4; fronts 1.2; coin hem
heavier and late); remove the watch's aliasing (raise its sub-steps or make it rigid at game distance); author the
hem's 2–4-frame lag on landing and its bell on take-off as keyed cloth; one wind field; compare "springs
only" and "keyed + springs" side by side for each moment.
**Done means:** M12–M16 pass on P2's meters; a blind viewer of the landing and turn slow-motion strips uses the
words "heavy", "wool" or "swings" and none of "rubber", "stiff", "floaty".
**Owner would have said:** "Saçı, paltosu güzel oynasın — lastik gibi değil, yün gibi."

### P5 · `lale-locomotion` — the evening body: all Tier-1 motion on her (impact 10, cost 7)
**Needs:** P1 list; P3 items 2–4 (until then, bake-time IK and the prototype); the round-2 finalist (until
then the draft — every file carries over, same 80 joints).
**Deliverables:** poses and specs in `pipeline/charmotion/`, clips in the core's format, gates per clip.
**Clips** (`ACTION.md` §9.1): idle (evening), walk, run with the trail carry, start, stop with the 0.10 m skid,
turn skid, air set (rise/apex/fall by vy), light and hard landing (pelvis drop by fall speed), roll (Tier 2 flag),
mantle (one hand, pole swung clear), sweep (one clip + aim additive), plant extend, spring off iron, vault
run-plant and pivot-release, socket plant-in/hold, check-swing gather, people stop + look-at.
**Craft notes:** re-pose the run carry to `LALE.md` §7 (pole 5–10° down behind, flame low behind, never a
lance; D4), more forward lean at 3.6 m/s, left arm pumping low; the vault is a push-over, never a pogo; the
sweep is a carpet-beater's arc, never a spin; the contact pose holds through hit-stop.
**Done means:** every clip passes G-M1…G-M4; a 60 s "breath" sequence played by the core (run, jump, plant,
bounce ×3, vault, sweep, land, stop) passes M1–M11 end to end; blind viewers describe the sequence as "a woman
running and vaulting with a long pole", not as fighting.
**Owner would have said:** "Zıplama, sekme, vurma — elde güzel hissettirsin ama gözle de güzel görünsün."

### P6 · `lale-character` — idles, tells, morning gait and the changes (impact 9, cost 5)
**Needs:** P1; P3 item 2 (else bake transitions); P2.
**Deliverables:** clips + a small idle director in data (`docs/design/anim/idles.json`: context conditions,
cooldowns, weights), strips.
**Clips:** morning idle ×2 (hands in pockets; arms folded, hands tucked in the opposite elbows), evening idle ×2
(pole planted, hands at the middle zone; pole on the shoulder), `check_watch` (head drops to the chest and comes
back, thumb on the case back; leaves the set after XII), `yawn` (full-body and as an upper-body layer mid-walk),
`seeds` (crack, spit into the fist, into the right pocket), knee rub (dawn step), cold (hands to the mouth, the
scarf pulled up), the lighter that fails (shake, try, set down), morning walk (heel first, stopping short, a look
held a beat), `dusk_change` 3 s, `dawn_change` 2 s, `buttons` 1.5 s while walking. Prop swaps on hidden frames
(M21), braid chain keyed while it is moved.
**Done means:** M17–M19 and M21 pass; a 60 s idle strip passes the blind test ("tired", "waiting", "practical");
the morning/evening gait test 4 of 5.
**Owner would have said:** "Karakter dururken de kendisi olsun; saate bakışı, esnemesi, çekirdeği."

### P7 · `hands-on-the-world` — interactions and the cover (impact 8, cost 6)
**Needs:** P3 item 5 (stand-in: bake-time IK); characters P11 hand poses; the interactable list from the Saatli
design.
**Deliverables:** an interaction schema in `docs/design/anim/interactions.md` (stand point, approach side, align
frames, grip sockets per object, look target, hand pose, events) proposed to the core and data teams; clips;
the cover rendered as a motion (match strike → cup → light → shake out → look).
**Clips:** kneel to Lokum's lantern (the cover, right knee, back straight; the coat keyed to pool), taper meeting
at a lamp and at Lokum, palm on the door (laid flat, taken away without pushing), lantern off its bracket with the
hook, astrolabe raise/turn/lower (in the evening with the pole in the elbow), put out (pinch through the lid),
basket carry with the pole, crank (F, sleeve-covers), sit on the step, pick up / set down, hood repair (P3, close).
**Done means:** M20 on every clip; the cover pass of the character studio uses this clip's key frame; a blind
viewer of each strip names the action and the object.
**Owner would have said:** "Bir şeye dokunduğunda eli gerçekten ona değsin."

### P8 · `karalti-motion` — how a weightless person moves (impact 9, cost 4)
**Needs:** characters P1 (look) runs in parallel — this package owns the motion numbers; `ACTION.md` A11.
**Deliverables:** a motion section for `docs/design/character/KARALTI.md` (proposed to its owner), poses and clips
on a person stand-in, strips beside Lale's.
**Design to test with pictures:** root glides at 1.0 m/s with no bob; feet hidden by the hem; pose held in steps
("a stopped clock": e.g. 6 updates per second) against smooth cloth — vs fully smooth, decided by a blind strip
test; the person's **pull** (the suppressed posture) as the one keyed pose of each; the telegraph lean 0.35 s with
the edge brightening; the 2.6 m/s lunge as a reach, never a pounce; wrapped round its lamp; pressing at a pool's
edge; the lift (head tilts up as the cloth is drawn, the face turned to its window 0.6 s); calmed stand; follow at
2 m with its head turned to its window; the reunion as stillness, not particles.
**Done means:** M23 (weight meter opposite to Lale's; blind: "a person", "sad"); no banned words; the lift strip
reads as "care" 4 of 5.
**Owner would have said:** "Karaltılar canavar gibi değil, insan gibi ve hüzünlü hareket etsin."

### P9 · `town-acting` — routines and gestures of Saatli (impact 8, cost 6)
**Needs:** characters P6 (cast bible) and the Saatli households (workflow #19); research starts tonight.
**Deliverables:** `docs/design/anim/TOWN_ACTING.md` (+ Turkish half page); a gesture library of 20–30 clips on the
shared rig; routine schedules per household as loops with offsets; strips per principal at 194 and 40 px.
**Contents:**
1. **Gestures of the place, sourced** (described from ethnographic and film references, never copied
   footage): condolence (*başınız sağ olsun*, the hand on the heart, the slight bow), kissing an elder's hand
   and touching it to the forehead, tea held by the rim and stirred, the upward head-tilt "no" with raised
   brows, worry beads, hands clasped behind the back on a walk, the slow sit of old knees, shaking a rug from a
   window, the baker slapping dough, the seamstress biting a thread, the neighbour's eyes resting on the red.
2. **Acting at 190 px:** the posture lexicon (grief: weight sunk, chin down, hands still; courtesy: a lean in,
   the hand to the chest; refusal: the head back) with silhouette tests.
3. **Routines:** each person's loop through the four faces of the day with purposeful actions; desync rule (no
   two people within 0.25 cycle of phase in one screen-width); reactions to Lale (look-at, step aside, murmur
   with a head turn, `ACTION` A10.5).
4. A cultural reviewer agent checks every gesture for truth in an Aegean town of 2004 and for stereotypes.
**Done means:** M24 by blind test on three principals and a street strip; the reviewer passes the library.
**Owner would have said:** "Kasabalılar da yaşasın; konuşmadan acısını, nezaketini anlatsın."

### P10 · `lokum-and-animals-acting` — behaviour on top of the gaits (impact 7, cost 4)
**Needs:** characters P3 (Lokum rig and gait) and P10 (animal models and rigs).
**Deliverables:** a procedural attention layer for Lokum (head and neck look-at with slow, tortoise-limited speed,
the extended neck as the hint, `MECHANIC.md` §5.1), clips: settle (the flame standing up a moment later),
basking stretch, startle hiss and withdraw, withdraw-and-peek (`ACTION` §9.3), half-second blink; his lantern and
bell on chains with the gait; the same attention layer reused for cats (ear and head) and dogs (head lift).
**Done means:** M22, M25; a blind viewer of a 30 s Lokum strip writes "tortoise", "old", "slow" and never "cute"
or "pet trick"; attention reads as an animal noticing, not pointing.
**Owner would have said:** "Kaplumbağa da canlı gibi baksın, dursun, saklansın."

### P11 · `motion-events` — sound, rumble and effects from the body (impact 8, cost 4)
**Needs:** P3 item 7 (surface payload); the audio lead (new foley is theirs to make).
**Deliverables:** `docs/design/anim/EVENTS.md` (the taxonomy: foot by surface and gait — walk/run/land, heel vs
crêpe; coat swish by speed; coin-hem clink on landings ≥ 4 m/s; braid onto the collar; ferrule tap every second
step; astrolabe tick on right steps when the music is quiet; bag thud; Lokum's shell scrape and bell; each with
its frame rule and intensity source); the event columns in `clip_list.json`; an event-strip tool (frames with
markers and the sound names under them); a foley request list for the audio lead (none of these exist in
`SourceAssets/audio/sfx`); landing dust, puddle splash, breath vapour and strike embers as effect requests to the
effects lead.
**Done means:** every Tier-1 clip has events at the visual contact ±1 frame (P2 meter on contact frames); the
event strip of the 60 s sequence shows no missing footstep; rumble fires only from contact events (`ACTION` §6.1).
**Owner would have said:** "Adımı, paltosu, sırığın tıkırtısı duyulsun; inişte toz kalksın."

### P12 · `staging-and-faces` — cut-scene acting and close faces (impact 8, cost 6)
**Needs:** characters P12 (face joints); the core's action runner; the camera discipline's shot grammar.
**Deliverables:** a staging format proposal (`docs/design/anim/STAGING.md`: beat list, key poses per beat,
look-at targets, holds, camera shot, events, played by the core through the action runner); staging sheets for
the slice beats (arrival at the door, the cover at first dusk, the second tea glass, the F lantern and the
winding); procedural face layer rules (blink, saccades toward look targets, breathing, a jaw on murmurs from the
audio envelope); close-shot strips.
**Done means:** M26–M27; each slice beat has a 12-frame storyboard strip rendered from the core's poses at the
real shot; a blind viewer names the feeling without being told (no music, no words).
**Owner would have said:** "Önemli anlarda karakter oynasın; yüz donuk, poz rastgele olmasın."

### P13 · `engine-motion-parity` — the mirror and one motion in two places (impact 7, cost 3)
**Needs:** the PC helper; round 8 (`lale_motion_pc_round.md`), then P3.
**Deliverables:** round 8 run and reported; a frame-diff tool (Blender previz frame vs engine capture of the same
dump frame: silhouette IoU, joint screen positions); the mirror decision recorded (negative scale works, or the
core mirror of P3 item 6); a 30/60/144 fps capture of the run proving M13 in the engine.
**Done means:** silhouette IoU ≥ 0.97 on the nine run frames, the landing and the strike; mirror verdict written
into `UE_API_FACTS.md` by its keeper; no stray vertex in 111-bone skinning.
**Owner would have said:** "Blender'da gördüğüm hareket oyunda da aynı olsun."

## 4. What to refuse

- **Motion capture and the motion-capture look**, and every engine sample clip or retarget from the vendor's
  mannequin (`DIRECTOR_NOTES.md` §8). At 18 % of the frame, mocap's noise reads as mush; our authority is pose
  and timing.
- **Motion matching, animation databases, ragdoll blending, full-body physics.** Studio-scale tools for
  thousands of clips; we have about 60. Inertial transitions, 1-D blends and two-bone IK give the same finish
  here.
- **An Animation Blueprint or engine-side state machine.** One posing path in the core (`DIRECTOR_NOTES` §8).
- **Cloth simulation of the coat or a hair groom.** Keyed cloth plus springs is the decision and is
  frame-rate stable; a solver would make previz and engine differ.
- **Facial performance capture, lip-sync, blend-shape libraries.** Nobody speaks on screen; blinks, gaze and a
  murmur jaw in close shots are the whole budget.
- **Cartoon devices:** squash and stretch on bodies, smears, anticipation wind-ups on her run, bouncy idles,
  victory or "cute" clips, fidget loops on a timer, synchronised crowds, a spinning pole, a whipping braid, a
  flying scarf, karaltı death or despawn animations.
- **Clip count as a goal.** A short game with no weak motion: cut a clip before shipping a weak one; anything
  procedural stays procedural (`ACTION` §9).
- **Uniqueness everywhere.** Townsfolk share one rig and the gesture library; only principals get a gesture of
  their own.
- **Judging motion by a single still or by "it runs".** Every claim goes through P2's strips, meters and blind
  viewers.

## 5. What I could not check

I could not watch any motion: there is no film on disk yet, and the jump and strike strips named in the motion
brief are missing, so the jump, strike, stop and idle are judged only from their numbers. I read the measurements
as written by `measure.py` without re-running the dumps. I did not open the eight round-1 boards beyond the raw
contact sheet (A-poses only; their motion sheets are not there). Nothing was checked in the real engine. The
Saatli household design (workflow #19) and the vista round were still running; P9 depends on them.

## 6. Sources

Read in the repository (all looked at tonight): `HANDOFF.md` §2b–2d; `docs/design/DIRECTION_V2.md`,
`DIRECTOR_NOTES.md`, `ACTION.md` (§2, A10–A14, §6, §9, §10), `PREMISE_V3.md`, `character/LALE.md`,
`character/ROUND1_PROTOCOL.md`, `docs/ART_DIRECTION.md` §8, `docs/CHARACTERS.md` (gestures), `docs/AUDIO.md`;
`docs/handoff/briefs/lale_motion_rnd.md`, `lale_motion_pc_round.md`, `feel_lab.md`;
`pipeline/charmotion/README.md` and `specs/`; `Sunturn/Content/Sunturn/Data/clips/lale_draft.json`;
`Core/st_anim.h`, `st_rig.h`, `st_player.h`, `st_body.h`; `previews/character/motion/*.png` and
`lale_motion_measurements.json`; `previews/character/lale_r1_sekiz_aday_ham_onizleme.jpg`;
`previews/kf1/pass_10_A.jpg`; `docs/handoff/pc_runs/2026-11-27/REPORT.md` round 7;
`pipeline/_explore/lale_round1/REPORT.md`; `docs/quality/characters-creatures.md`.

Craft references (principles only; nothing copied):
- David Rosen, "An Indie Approach to Procedural Animation", GDC 2014 Animation Bootcamp — few key poses plus
  simple procedural layers for fluid interactive motion: https://gdcvault.com/play/1020049/Animation-Bootcamp-An-Indie-Approach
- David Bollo, "Inertialization: High-Performance Animation Transitions in Gears of War", GDC 2018:
  https://gdcvault.com/play/1025165/Inertialization-High-Performance-Animation-Transitions ; SIGGRAPH 2017 talk:
  https://history.siggraph.org/wp-content/uploads/2022/09/2017-Talks-Bollo_High-Performance-Animation-in-Gears-of-War-4.pdf
- Jonathan Cooper, *Game Anim: Video Game Animation Explained* (CRC Press, 2019) — feel, fluidity,
  readability, context, elegance; posing for the game camera; the 12 principles in games:
  https://www.gamedeveloper.com/production/the-12-principles-of-animation-in-video-games
- Naughty Dog, Uncharted 4 animation workflow (Yates, Soria, GDC 2017) — prototyping, seamless transitions,
  feedback: https://naughtydog.com/blog/naughty_dog_gdc_2017 ; https://www.slideshare.net/mobile/naughty_dog/uncharted-animation-workflow
- Roche and Torres-Cros, "Fitting the World: A Biomechanical Approach to Foot IK" (Ubisoft, GDC):
  https://gdcvault.com/play/1023009/Fitting-the-World-A-Biomechanical
- Playdead, INSIDE presentations (animation and the Huddle): https://blog.playdead.com/articles/inside_presentations/inside_publications.html ;
  https://gdcvault.com/play/1024126/Huddle-up-Making-the-SPOILER
- Jakobsson and Therrien, "Animating Rain World" (GDC 2016), procedural creatures:
  https://gamedeveloper.com/art/video-animating-i-rain-world-i-and-its-many-squishy-stretchy-creatures
- Wishfully, Planet of Lana — 3D characters in a 2.5D world; an autonomous animal companion:
  https://gamedeveloper.com/business/exploring-the-art-and-animation-behind-hand-painted-odyssey-i-planet-of-lana-i-
- Rune Skovbo Johansen, thesis on semi-procedural locomotion (phase-synced foot placement):
  https://runevision.com/thesis/rune_skovbo_johansen_thesis.pdf
