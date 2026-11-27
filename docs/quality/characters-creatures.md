# Karakterler ve canlılar — kalite çıtası, denetim, iş paketleri
# Characters and creatures — the bar, the audit, the work packages

Character art director's audit, 2026-11-27 (night). Scope: everyone who is not the heroine — Lokum and his
lantern, the people of the twelve households, Nebahat, grandfather's presence without a body, the animals of the
town, **the karaltılar**, skin / hair / cloth / eye shading, hands, wear, levels of detail, and the character
pipeline from the generator to the engine with its review gates. Lale herself is in hand (`docs/design/character/`)
and is judged here only where her pipeline is everybody's pipeline.

## Sahip için özet (Türkçe)

- **Lale'ye gösterilen özen, şimdilik yalnızca Lale'de.** Kaplumbağanın iskeleti, yürüyüşü, tasarım belgesi yok;
  denenen model yanlış tür (Afrika mahmuzlu kaplumbağası gibi dikenli bacaklar, parlak kabuk). KF1 karesinde Lokum
  oyun boyunda **parlayan küçük bir kutu** gibi okunuyor, kaplumbağa gibi değil.
- **Karaltılar oyunun en zor görsel sorunu ve henüz kimse onların görünüşünü tasarlamadı.** Davranışları
  (ACTION.md A11) ve yasakları (araştırma, 18 kural) var; ama nasıl modelleneceği, hangi malzemeyle boyanacağı,
  gecede nasıl okunacağı, nasıl yürüyeceği hiçbir belgede yok. ART_DIRECTION.md'de karaltı kelimesi hiç geçmiyor.
- On iki hanenin insanları henüz yok (tasarım iş akışı sürüyor); ama **kaç benzersiz beden, kaç varyasyon,
  190 pikselde birbirinden nasıl ayrılacakları** sorusu kimsenin işi değil. Ayrıca yıl çelişkisi var:
  DIRECTION_V2 "birkaç on yıl önce, gaz lambaları" diyor, yönetmen notu "Ekim 2004, elektrik var" diyor — kıyafetler
  buna göre değişir.
- Ten ve saç: ilk portrede yüz **mum gibi, plastik** parlıyor; el, göz, saç için ortak bir standart yok.
- Aşağıda 16 iş paketi var; ilk beşi bu gece başlayabilir: karaltının görünüş çalışması, Lokum'un "aşırı özenli"
  tasarımı ve yürüyüşü, karakter profili ve kontrol kapıları, ve **ajanların hareketi görmeden yargılayabileceği
  araçlar** (siluet dizileri, kaymayı ölçen sayaçlar, kör izleyiciler).
- Bir uyarı: Lokum'un oyun hızı 0,6 m/s; gerçek kaplumbağa bunun onda biri. Dürüst bir yürüyüş bu hızda
  "koşturma" gibi görünür. Bunu tasarımcılar karara bağlamalı (paket 3).

---

## 1. The bar (testable statements)

What a reviewer checks before saying "this is finished". Every line can be passed or failed by a person or an
agent looking at a named picture, strip or number. "Game size" = the default camera, 117 px/m at 1080p (an adult
of 1.66 m ≈ 194 px, a head ≈ 26 px, Lokum ≈ 44 px long).

### 1.1 The cast as a whole
- B1. Every named person (12 household principals + Nebahat + the baker and any other named neighbour) is
  identified by name from a **black silhouette at game size** by a blind viewer who has seen each once on a card:
  ≥ 90 % correct over the whole cast, and no pair confused more than once in ten.
- B2. Every named person is identified at game size **at the two hardest lights**: the 05:17 night value and
  noon flat light. Identification uses at most three cues, written in the cast bible: a silhouette shape, a value
  block, one held or worn object.
- B3. **Nobody reads as Lale** (no long dark coat, no loop of hair at the nape, no red at the throat, no long
  vertical held) and **nobody reads as a karaltı** (every living person has a lit face plane and a light
  accent at collar, headscarf or cuffs).
- B4. Proportion: adults 7.5 heads, old people 7–7.25 by stoop, children 5–6 heads; no head larger than 1/7 of
  the body; eyes not enlarged; measured on the turnaround with the height scale (ART_DIRECTION §2.1).
- B5. Clothes belong to **one fixed year and place** (the cast bible states it) and to each person's age, trade
  and money; a costume reviewer finds zero anachronisms on the boards.
- B6. No two principals share a face; extras may share a base body but never a face and a costume at once in
  the same screen-width.
- B7. Each household principal has **four dressings** (morning, noon, evening, after-reunion) that differ in at
  least one visible element each, and the after-reunion version shows one habit of each half (research rule 7).

### 1.2 Lokum
- B8. A herpetologist-level checklist passes on the board: *Testudo graeca* shape (high dome ≈ 45 % of length,
  single undivided supracaudal, large flat overlapping scales on the forelimbs, the thigh spurs, blunt horny
  beak, no sulcata/leopard spikes), 0.38 m, worn scutes, the healed chipped left rear marginal.
- B9. His walk is a **true tortoise walk** on a strip from the game camera: diagonal-couplet footfalls, plastron
  clear of the ground, shell rolling a few degrees with the weight shift, the head forward and level; **zero
  foot slide** (meter ≤ 5 mm per planted frame).
- B10. At game size he reads as a tortoise **and** a lantern, at night and by day, in a blind test (≥ 4 of 5
  say "tortoise" unprompted). A lit box on the ground is a fail.
- B11. The lantern and its bell answer his gait on spring chains, settle within one and a half swings, the flame
  leans on stop and turn, nothing pops; the brass is tarnished with a bright ring, the panes are a separate
  glass material, the wax is on the felt only.
- B12. Every clip of `CHARACTERS.md` (sleep, wake, walk, turn, look, crane, settle with the flame standing up,
  rise, hint plod, eat, pull in with hiss, shove through a gap, ride in the basket, bask) exists as a strip and
  passes the motion meters; withdraw-and-peek from ACTION §9.3 too.

### 1.3 Animals of the town
- B13. Each species is field-guide true at its size, appears only where and when it would (October, Aegean
  hill town, the hour), has one individual trait, and has no costume or pose for the camera.
- B14. Any animal that walks on screen has a rig and a gait with no foot slide; birds fly with a wingbeat
  frequency within the species' range; flocks never move in lockstep.

### 1.4 The karaltılar
- B15. A blind viewer shown a karaltı at game size at night says a word from the "person" family (*biri,
  insan, kadın, adam, gölge*) and **never** a word from the monster family (*canavar, yaratık, hayalet,
  zombi, iblis*); asked how it makes them feel, ≥ 3 of 5 give a word of sadness, longing or unease, none of
  disgust or comedy.
- B16. Each karaltı is recognisable as **its own person**: shown the morning person's silhouette and four
  karaltılar, a blind viewer matches them ≥ 4 of 5 times.
- B17. It reads against the night: its body sits at a value measurably below the surrounding street at 05:17
  and at 20:00 (meter: mean L at least 0.04 under its local background), with an edge that separates it, and it
  never becomes a hole (never pure black, never flat).
- B18. It moves **without weight** and is still unmistakably a body: no foot contacts, no bounce, no snapping;
  its motion strip differs from a person's on the meter (no heel strike, a lag on the cloth of night).
- B19. The lift shows the person's face **in colour** for 0.6 s, turned to its window, and the night comes off
  upward like a cloth; no particles rising into the sky, no ink, tar, tendrils, glowing eyes or mouth (research
  rules 5, 10, 11).
- B20. The same karaltı renders the same in the previz and in the engine (side-by-side frame at 20:00, value
  difference ≤ 0.05 L on the body and the edge).

### 1.5 Surfaces at game size and up close
- B21. Skin is never waxy: in the candle portrait (the charboard `portrait.jpg` set-up) no specular sheet covers
  the cheek; roughness of skin 0.45–0.65 measured on the texture; subsurface used for close shots only.
- B22. Eyes: dark and without a catchlight at game size; in close shots a wet line on the lower lid, a shadowed
  upper lid, a visible caruncle; whites never brighter than the face's lit skin.
- B23. Hair is a mass with a few loose strands at the silhouette: never a helmet; every principal's hair has a
  form (yazma, kasket, bun, bald, perm) decided in the bible; cards where it moves.
- B24. Wool has fuzz at the silhouette in close light, linen creases, cotton prints are faded; no garment
  reads as plastic in the candle portrait.
- B25. Hands: five fingers of real length; the hand poses each person's story needs (tea glass by the rim, can
  tipped sideways, dough, worry beads, cigarette) exist and read as a silhouette of hand and forearm at game size.
- B26. Close-shot faces blink and their jaws move with speech; nobody is held in close frame for more than 2 s
  with a frozen face.

### 1.6 Pipeline and gates
- B27. Every character file passes the `character` profile: one skinned mesh, ≤ 4 influences, rest pose
  facing −Z, the shared skeleton's names, budget (hero 60k, townsfolk and animals 30k), textures base colour +
  normal + ORM, no leg weight on any skirt below the hip line (> 0.3), and it imports in the real engine as
  SkeletalMesh with 0 errors.
- B28. Every character passes six gates in order (G0 generation → G1 board → G2 lineup → G3 rig and weights →
  G4 motion strips → G5 engine frame) with the evidence filed; none is shown to the owner before G2.
- B29. Nothing derived from the engine vendor's content, no motion capture look, no sample clips (DIRECTOR_NOTES
  §8); generator prompts contain no names of the game, the owner or the characters.

---

## 2. The audit

States: **fine**, **in hand** (being built tonight; not a gap), **under-scoped** (in progress but the brief is too
small), **weak**, **missing**.

| # | Item | State | Evidence | Why it matters |
|---|---|---|---|---|
| A1 | Lale's design, round 1, boards tool, first motion test | **in hand** | `docs/design/character/LALE.md`, `pipeline/_explore/lale_round1/REPORT.md` (8 rigged variants), `pipeline/character/`, `pipeline/charmotion/`, brief `lale_motion_rnd.md` | the standard everyone else must meet |
| A2 | Karaltı behaviour and its prohibitions | **in hand** | ACTION.md A11, §9.4; feel lab phase D (`st_karalti`, person-shaped stand-in); `docs/design/saatli/research_self-and-shadow.md` rules 1–18 | behaviour exists; look does not |
| A3 | **Karaltı look: modelling, shading, motion, readability** | **missing** | no design document, no picture anywhere in `previews/`; `ART_DIRECTION.md` has no karaltı section; ACTION §9.4 gives it one line ("one shared rig; silhouettes per person; the lift is a material effect") | the hardest visual problem; the evening half of the game is built on it; a wrong look makes the game a monster game |
| A4 | Karaltı engine material and the lift as a material | **missing** | ACTION §9.4 calls the lift "a material effect"; TECH_SPEC §6.2 has no material contract for it; the shell scales only `emit_*` | the lift is the evening's care gesture; it must be identical in previz and engine |
| A5 | Lokum's design document | **weak** | only `CHARACTERS.md` "Lokum" and `ART_DIRECTION.md` §2.2/§8.4: good prose, no board, no reference set, no scale drawing, no lantern drawing | the owner named the tortoise; he is in every scene |
| A6 | Lokum model | **weak** | `pipeline/_explore/tripo_test3/cmn_tortoise/model_preview.webp` (looked): spiky sulcata-like forelegs, glossy lumpy shell; REPORT says the same | species truth is the brief; a wrong animal is noticed by every Turkish player who kept one |
| A7 | Lokum's lantern | **weak** | `cmn_lokum_lantern`: new saturated gold, soft melted edges, glass not separate (tripo_test3 REPORT) | the brief's oldest image (candle on a tortoise) |
| A8 | Lokum rig, gait, clips | **missing** | `Sunturn/Content/Sunturn/Data/rigs/` holds only `lale_draft.json`, `stick.json`; nothing in `pipeline/charmotion/` mentions him | "the tortoise should move beautifully" — unanswered |
| A9 | Lokum at game size | **weak** | `previews/kf1/pass_10_A.jpg`: at x≈645 he is a small glowing pale box by the chairs; the shell is not legible | B10 fails tonight |
| A10 | Lokum's speed vs a real gait | **missing (decision)** | MECHANIC §5 ≈ 0.6 m/s; lab tortoises walk ≈ 0.06 m/s (self-righting study); ART §8.4 admits the risk and defers | at 0.38 m carapace an honest stride gives a scurry at 0.6 m/s |
| A11 | Cast bible for the twelve households | **under-scoped** | workflow #19 (SAATLI.md, HOUSEHOLDS) designs stories and schedules; nothing in its outputs list asks for faces, bodies, ages, silhouettes, costumes, or the 190 px distinction | without it each person is generated ad hoc and the town looks like a stock crowd |
| A12 | The year and the clothes of the place | **weak (conflict)** | `DIRECTION_V2.md` §3 "some decades ago: oil lamps, gas lamps"; `DIRECTOR_NOTES.md` §7 "October 2004, the town has electricity"; `CHARACTERS.md` has plastic slippers and a plastic lighter (2004) | every costume and prop depends on it |
| A13 | Unique bodies vs variations | **missing** | `CHARACTERS.md` "Townsfolk share one rig with outfits of the time" — no count, no kit, no head/body/costume plan | decides cost and whether the town looks cloned |
| A14 | Nebahat | **weak** | `tripo_test3/chr_neighbour` (looked): convincing face and yazma, but the tea glass is a green goblet fused to the hand, she sits on nothing, legs fused into the dress; no rig; in `pass_10_A.jpg` she reads at the window (good), under-lit by physics (PASSES.md) | the first person the owner will see after Lale; she carries the only spoken "Sabri Efendi" |
| A15 | Grandfather's presence without a body | **fine on paper, missing as assets** | `CHARACTERS.md` "Sabri Efendi" (shoes worn on the outside edge, sleeve-covers, mark, chair dip) is exemplary; no wear-by-his-hand material layer, no trace list per scene | the most moving character is made of wear; it must be consistent |
| A16 | Animals | **weak** | species named across `ART_DIRECTION.md` §2.2, `CHARACTERS.md`, ACTION A10 (sill cats, birds on crowns), `research_the-real-town.md` (dog packs); models only `cmn_street_cat_loaf`, `v2_street_cat`; no rigs, no schedules, no October check (swallows gone; starlings arrive) | "never a moment without life"; animals are the dry humour of DIRECTION §2 |
| A17 | Skin shading | **weak** | `previews/character/lale_taslak_0b/parts/portrait.jpg` (looked): a waxy orange sheen on cheek and lip under the candle, the hair a helmet | B21; at 26 px faces are three planes, up close they are the cover frame |
| A18 | Eyes, hair, cloth standard for non-heroes | **missing** | ART §8.1–8.2 give principles for all; only LALE.md turns them into numbers | townsfolk will be judged in close shots too (F, the reunions) |
| A19 | Hands | **under-scoped** | LALE.md designs her hands; `chr_neighbour` shows the generator fuses held objects; the 80-joint rig has fingers but there is no hand-pose library | the most expressive thing at 18 % of frame (ART §8.2) |
| A20 | Close-shot faces | **missing** | the generated rigs have no face joints or blend shapes (lale_round1 REPORT: 80 body joints); no plan for blinks or a jaw | reunions and F are close; frozen faces are the uncanny valley |
| A21 | Wear stages and story states for others | **under-scoped** | Lale has §2.23; nobody else has states; karaltı states (wrapped, unveiled, calmed, reunited) are behaviours with no visuals | "the cost is visible the next day" (research §6) is a costume job |
| A22 | `character` profile in cozykit | **missing** | `pipeline/cozykit/profiles/` holds only `cinematic.json`, `storybook.json`; TECH_SPEC §6.2 "not built yet" | every character is blocked on it; LALE §10 lists it as a prerequisite |
| A23 | Engine import of skinned characters | **in hand, partial** | PC round 7: FBX → SkeletalMesh with 80 bones, posed by code in 7–8 µs; GLB skins import nothing; `r7_pose_strip_x3.jpg` (looked) shows arms still near T and a wine coat | the path works; it has only ever carried one figure |
| A24 | Levels of detail | **missing** | TECH_SPEC §6.1/6.2 give budgets, no LOD rule; nothing for people in the far layers (windows, vista) | a side-on camera keeps most figures at one distance — the need is two levels plus far cards, not a generic chain |
| A25 | Tools to judge motion without seeing it | **under-scoped** | `pipeline/charmotion/measure.py` exists for Lale; no foot-slide meter for quadrupeds, no pop detector, no lineup/confusion test, no blind-viewer protocol for creatures | agents cannot watch motion; without meters "it moves beautifully" is never checked |
| A26 | Review gates for characters | **under-scoped** | ROUND1_PROTOCOL has gates for Lale only | B28 |

What I could **not** check: any motion (no clip of anyone but Lale exists; Lale's motion film was not on disk);
the eight round-1 boards (only `lale_r1_ilk4_ham_onizleme.jpg`, a raw T-pose preview, is in `previews/`); skin
in the real engine (no close capture); whether the generator's rigging offers a quadruped skeleton (believed, not
verified); any animal or murmur sound (nothing listened to).

---

## 3. Work packages (ordered)

Each brief is ready to hand over. Common to all: read `DIRECTION_V2.md`, `DIRECTOR_NOTES.md`, `PREMISE_V3.md`,
`ART_DIRECTION.md` §2 and §8, `CHARACTERS.md`, this file; Python `/opt/sunturn/venv/bin/python`; renders with
`nice -n 10`, two threads, one at a time; look at every picture you produce; generator calls only through the PC
helper with prompts that carry no names; write only your assigned folders.

### P1 · `karalti-lookdev` — the karaltı, designed, modelled, shaded and moved (impact 10, cost 6)
**Needs:** nothing (uses the draft Lale and `chr_neighbour` as test persons until households exist).
**Deliverables:** `docs/design/character/KARALTI.md`; `pipeline/_explore/karalti/` (Blender build);
`previews/character/karalti/` (boards, strips, blind-test sheets).
**Design brief to answer, with pictures:**
1. *Built from the person.* The karaltı is the person's own mesh and skeleton, posed by a **pull** (a held
   posture of what they suppress: the baker's reach toward warmth, the seamstress's bowed shoulders), and
   draped in the **night cloth**: a second skinned shell 3–6 cm outside the body, longer than the body (hem to
   the ground, hiding the feet), on spring chains. No new anatomy, no claws, no size change (ACTION neighbours
   table: "the size of a person").
2. *Shading.* A matte, velvet-like dark (no specular), value below the street; the edge takes the hour-band
   colour only when a flame of that band is near (A11.8); the hem frays into soft fibres that drift, not
   tendrils; never pure black. Three candidate materials rendered side by side at 05:17 and 20:00.
3. *Motion without weight.* Feet hidden; the root glides; the cloth lags; try one idea worth testing: **the
   body moves on a stopped clock** — its pose updates in held steps (e.g. 6 per second) while its night cloth
   moves smoothly. Compare against smooth motion in a blind strip test.
4. *The lift.* The cloth drawn upward off the head like a birdcage cover; beneath, the person's face as a
   coloured, lit plane (the shadow-theatre image of research §1.5), 0.6 s, turned to its window.
5. *States:* wrapped round its lamp, walking, reaching (the lean), pressing at a pool's edge, unveiled,
   calmed (looking in at its window), following, reunited (gone into the person — no particles).
6. Two slice karaltılar (seamstress, clockmaker) designed in full as the proof.
**Done means:** B15–B19 pass in a blind test with 5 viewer agents who were never told what a karaltı is; the
chosen material, pull and motion are written as numbers in `KARALTI.md`; the director signs one of three.
**Owner would have said:** "Karaltılar canavar gibi değil, insan gibi ve hüzünlü görünsün; çocuk oyunu
yaratığı olmasın."

### P2 · `lokum-extreme` — Lokum and his lantern, designed to the same lengths as Lale (impact 9, cost 5)
**Needs:** nothing; generation via the PC helper.
**Deliverables:** `docs/design/character/LOKUM.md`; `previews/character/lokum/board.jpg` (charboard run with
`--height 0.17 --length 0.38`); regenerated tortoise; lantern + harness rebuilt.
**Steps:**
1. Reference sheet from public natural-history sources (written descriptions, not copied photos): *Testudo
   graeca* carapace, plastron, scale pattern of forelimbs, thigh spurs, beak, eye, how old animals wear; an
   old 70-year-old animal's shell (smoothed scutes, faded growth rings, pyramiding absent).
2. LOKUM.md: scale drawing, the chipped left rear marginal, the one newer pane, the bright ring, bell, felt
   pads, harness buckled under the bridge, how the lantern sits so the shell can still roll; morning/evening/
   cold states (moss after wet scenes, his scarf moment from LALE §3.3).
3. Generate 3 variants (HD, "smooth flat overlapping scales on the forelegs", "low matte sheen", negative:
   spikes, sulcata, leopard pattern, glossy); choose by the checklist of B8.
4. Lantern: the generated body kept only if re-graded to tarnished brass; panes in the `glass` slot; wax drips
   and harness by code; flame point measured.
5. Board: turnaround, head close-up, legs close-up, the lantern detail, at game size day/night with Lale.
**Done means:** B8, B10, B11 (static parts) pass; a blind viewer names the species group from the board.
**Owner would have said:** "Kaplumbağa da Lale kadar özenli olsun; gerçek bir kaplumbağa gibi."

### P3 · `lokum-gait` — the rig, the true walk and his clips (impact 9, cost 5)
**Needs:** P2's mesh (can start on `cmn_tortoise` as a stand-in); the core's `st_rig`/`st_anim`.
**Deliverables:** `Sunturn/Content/Sunturn/Data/rigs/lokum.json` and clips; Blender rig script in
`pipeline/charmotion/`; `previews/character/lokum/strips/`; a one-page speed memo to the designers.
**Steps:**
1. Custom quadruped rig (not the biped auto-rig): shell root, 4 legs × 3 joints + foot, neck 3, head, a
   retract channel (neck and limbs pull in), tail stub, lantern chain (2) and bell (1), with names and springs.
2. Gait as data: diagonal-couplet walk, duty factor high (feet down most of the cycle), shell roll ±3–5° and
   slight pitch on the weight shift, head level with a slow swing; foot planting on uneven cobbles (ground
   probe from the core).
3. **The speed question:** measure stride against carapace and plot cycle rate at 0.3, 0.45 and 0.6 m/s; render
   all three as strips; write which reads as "an unhurried plod" and hand the choice (lower speed, or a
   longer authored stride accepted as stylisation, or Lale waiting) to the design team. Never a scurry.
4. All clips of `CHARACTERS.md` + withdraw-and-peek; the settle with the flame standing up a moment later.
**Done means:** B9, B11, B12 pass on the meters of P5 (foot slide ≤ 5 mm, settle ≤ 1.5 swings, no pop) and in a
blind strip description ("a tortoise walking slowly" from ≥ 4 of 5).
**Owner would have said:** "Kaplumbağa yürürken güzel oynasın, kayarak gitmesin."

### P4 · `character-profile-gates` — the pipeline from generator to engine, with its gates (impact 9, cost 5)
**Needs:** nothing; coordinate with the cozykit lead (do not edit their files without the director's word).
**Deliverables:** `pipeline/cozykit/profiles/character.json` + validator support (proposed as a patch if the kit
is owned); `docs/design/character/PIPELINE.md` (gates G0–G5); tests in `pipeline/tests/`.
**Contents:**
1. Profile: skins allowed; ≤ 4 influences; rest pose facing −Z; skeleton name check against the shared
   80-joint biped + declared extras (`braid_*`, `coat_*`, `cloth_*`, `veil_*`); quadruped and bird skeletons as
   named families; budgets hero 60k, townsfolk/animal 30k, close-shot head insert 15k; textures BC/N/ORM 2K
   (4K face island for principals); the skirt leg-weight check (> 0.3 below hip line fails).
2. Ingest: meshopt decode, real-size scaling from the bible, feet on the ground, front detection, grade to the
   palette ceiling, held-object separation (cut fused cups/glasses and replace with code meshes).
3. Export: FBX for the engine (a skinned GLB imports nothing — round 7), one sidecar with the rig id.
4. **Levels of detail:** "play" (the game camera; textures 1K for townsfolk), "close" (the full asset), and
   "far" (baked 2-frame cards for people at windows and in the vista, per hour). No generic LOD chain.
5. Gates: G0 generation sanity; G1 board; G2 lineup (P5); G3 rig and weights board; G4 motion strips + meters;
   G5 engine frame from the PC helper; each writes `gate.json` with pass/fail and pictures.
**Done means:** the draft Lale, `chr_neighbour` and the tortoise pass G0–G3 by command; a mutated file (5
influences, wrong facing, leg-weighted skirt) fails with a clear message.
**Owner would have said:** "Her karakter aynı kalite kapılarından geçsin; birini unutmayın."

### P5 · `judge-tools` — lineups, meters and blind viewers for characters and creatures (impact 8, cost 4)
**Needs:** nothing; extends `pipeline/character/` and `pipeline/charmotion/measure.py` (copy, do not edit others'
modules while they run).
**Deliverables:** `python -m character.lineup`, `python -m charmotion.meters`, `docs/design/character/BLIND.md`.
**Tools:**
1. **Lineup:** every cast member as a black silhouette at 194 px and 40 px, at 05:17 and noon values, in a row
   with Lale and one karaltı; a value-histogram of each figure's lit pixels; outputs a sheet and a JSON.
2. **Confusion test:** shuffled crops + name cards → a blind viewer agent matches; the tool builds the
   confusion matrix and fails B1/B16.
3. **Motion meters** on any skinned clip sampled by the core: foot slide per planted frame; root speed vs
   stride; maximum joint angular acceleration (pop detector); spring settle swings after a stop; interpenetration
   count against capsules; "weight" signature (vertical root oscillation, heel strike) to tell a person from a
   karaltı (B18).
4. **Strips:** onion-skin at the game camera (12 frames over one cycle), contact sheet at 3×, and a
   silhouette-only row.
5. **Blind viewer protocol:** fixed prompts in Turkish and English, the banned-word lists of B15 and ACTION
   A11.12, five fresh agents, never shown the design text.
**Done means:** the tools run on the draft Lale and on `chr_neighbour`; a planted foot-slide fault and a planted
pop are caught; a lineup of four test figures produces a correct matrix.
**Owner would have said:** "Hareketi göremiyorsanız bile ölçün; 'güzel oynuyor' diye geçiştirmeyin."

### P6 · `cast-bible` — the people of Saatli, as a cast (impact 9, cost 4)
**Needs:** the households list from workflow #19 (`HOUSEHOLDS`); the research can start tonight.
**Deliverables:** `docs/design/character/CAST.md` (+ `CAST_TR.md`, half a page for the owner); a cast sheet
`previews/character/cast/cast_sheet.jpg` (paint-over of silhouettes, before any generation).
**Contents:**
1. **The year settled** with the director (A12): if October 2004, then the clothes of a small Aegean town that
   year — old women in white *yazma* with *oya*, *şalvar* or print dresses, knitted cardigans; old men in
   *kasket*, waistcoats, worry beads; middle-aged men in synthetic trousers and V-neck pullovers; younger
   people in fleece and tracksuits; plastic slippers, rubber galoshes; a few mobile phones. Sourced, not
   remembered; no stereotypes.
2. Per principal: age, height, body type, posture, face facts (3 large, 2 small), hair, the four dressings,
   the held object, the three identifying cues (B2), the palette (inside the chroma ceiling), and what never
   to put on them (Lale's cues, B3).
3. Their **karaltı pull** (for P1): the posture the suppressed thing gives.
4. The ensemble: age spread, height spread, silhouette families (round, column, wedge, stoop) so no two
   principals share family and value.
**Done means:** a silhouette lineup of the paint-overs passes B1 with blind viewers before a credit is spent;
the costume reviewer finds no anachronism.
**Owner would have said:** "Kasabanın insanları da ayrı ayrı insanlar olsun, figüran yığını değil."

### P7 · `shading-standard` — skin, eyes, hair, cloth at game size and up close (impact 8, cost 4)
**Needs:** nothing (tests on the draft Lale, `chr_neighbour`, round-1 variants).
**Deliverables:** `docs/design/character/SHADING.md`; a material set in `pipeline/character/` (Blender) and the
engine's material parameters as a contract for the PC helper; before/after boards.
**Contents:**
1. Skin: roughness range, specular level, a faint warm subsurface only in close shots (the engine's subsurface
   profile is weak at distance — spend game-size effort on value and hue), ageing (sallow, liver spots, red
   knuckles) as texture layers; a **wax meter** (share of face pixels above a specular threshold in the candle
   portrait) — B21.
2. Eyes: dark, no catchlight at game size; close shot: wet lower lid, upper-lid shadow, caruncle (B22).
3. Hair: card guidelines, root darkening, flyaways at the silhouette; headscarf cloth as cloth, not hair.
4. Cloth: wool sheen and fuzz, linen, faded print; the "delight" textures of the generator re-graded.
5. A re-shade of the draft Lale and `chr_neighbour` as proof.
**Done means:** wax meter under threshold on both; a close-shot candle portrait judged "a real person" by 4 of 5
blind viewers; the same parameters written for the engine.
**Owner would have said:** "Yüzler mum heykel gibi parlamasın."

### P8 · `nebahat-hero` — the neighbour to the heroine's standard (impact 7, cost 4)
**Needs:** P4 profile (stand-in path allowed), P7.
**Deliverables:** Nebahat regenerated standing and at the window (two models or one with poses), a code-built
tulip tea glass and oil can, her hands, rig, clips (watering with the can tipped, glass held by the rim, the
look that rests on Lale in F, lifting the lantern in), her board.
**Done means:** G0–G5; at `pass_10_A.jpg`'s window she reads as a woman of 74 with oya at game size; her murmur
staging works in a strip; nothing fused in her hands.
**Owner would have said:** "Komşu kadın da gerçek biri gibi görünsün, eli bardakla kaynaşmış olmasın."

### P9 · `townsfolk-kit` — bodies, heads and costumes for the whole town (impact 8, cost 7)
**Needs:** P6, P4, P7.
**Deliverables:** `pipeline/character/kit/`; the plan as numbers in CAST.md.
**Plan (proposed, to be confirmed by P6):** 12 principals + Nebahat + the baker unique (generated HD, each its
own face and costume); 6 base bodies (old woman, stooped old man, heavy middle-aged man, middle-aged woman, young
adult, child) with proportion scaling on the shared skeleton, × 10–12 heads, × costume swaps by mesh and
texture for 20–30 extras; no extra reuses a principal's face. Variation rules: never two identical extras in one
screen-width; tint and pattern variation inside the palette. Rigged with the same 80 joints + cloth chains for
skirts, aprons, cardigan hems.
**Done means:** a "street at 20:00" lineup of 10 extras passes the confusion test against the principals (no
extra mistaken for a principal); triangle and texture totals per scene within budget.
**Owner would have said:** "Kalabalık kopyala-yapıştır görünmesin."

### P10 · `animals-of-saatli` — the town's animals, true to October (impact 7, cost 6)
**Needs:** P4, P5; species list confirmed against the Saatli design.
**Deliverables:** `docs/design/character/ANIMALS.md`; models, rigs, gaits; `previews/character/animals/`.
**Contents:** ginger cat (torn ear, white chin) and the black wall cat — full rigs, walk, sit, loaf, wash,
jump to a sill; street dogs (a sleeping pack on warm stone, one that walks, the night bark relay as staging);
pigeons on the tower (rig, idle, flight); starlings as an autumn flock (instanced, boids, no lockstep); a
rooster at dawn; a hedgehog in F; a donkey only if the town design calls for one. Each: where and when it is,
its one trait, how it reacts to Lale running and to a karaltı (ACTION A10: never struck, sill cats away from
the lamp). Field-guide proportions; October truth (no swallows).
**Done means:** B13–B14; cat and dog strips pass the foot-slide meter; a flock strip shows no two birds in phase.
**Owner would have said:** "Sokaklarda kediler, köpekler, kuşlar olsun; gerçek hayvanlar gibi."

### P11 · `hands-kit` — hands and what they hold (impact 7, cost 3)
**Needs:** the 80-joint rig (exists).
**Deliverables:** `pipeline/character/poses/hands/*.json` (≥ 16 hand poses: tea glass by the rim, can tipped,
cupped match, pocket, folded arms, worry beads, dough, cigarette, basket handle, door key, oil can, pole grip
×3, shading a flame, a raised palm); a hand board per principal; held-object sockets.
**Done means:** every pose reads as a hand-and-forearm silhouette at game size (lineup) and at 3×; no finger
through an object at close range; held objects separate meshes.
**Owner would have said:** "Eller de doğru olsun; çay bardağı kenarından tutulur."

### P12 · `close-faces` — blinks, jaw, brows for close shots (impact 6, cost 4)
**Needs:** P4, P7.
**Deliverables:** a face-joint addition (jaw, upper/lower lids ×2, brows ×2, lips corners ×2) skinned on the
principals' heads; core-driven blink and murmur jaw (from audio envelope); a close-shot strip per principal.
**Done means:** B26; blink 100–150 ms every 3–6 s at rest; no lid through the eye; a blind viewer judges a 4 s
close strip "alive" 4 of 5.
**Owner would have said:** "Yakın çekimde yüzler donuk kalmasın."

### P13 · `karalti-engine` — the night cloth and the lift in the real engine (impact 8, cost 5)
**Needs:** P1 signed; P4.
**Deliverables:** the material contract (parameters `lift` 0..1, `band_colour`, `edge_glow`, `hem_drift`) as
core outputs in the FrameView; shell support (dynamic material parameters on skeletal meshes, facts verified on
the real headers via the PC helper); a PC round brief; side-by-side previz vs engine frames.
**Done means:** B20; the lift plays in the engine from the core's value with 0 errors; the facts file and stubs
updated.
**Owner would have said:** "Blender'da gördüğüm karaltı oyunda da aynı olsun."

### P14 · `grandfather-traces` — the man made of wear (impact 6, cost 2)
**Needs:** nothing.
**Deliverables:** `docs/design/character/SABRI_TRACES.md`: a list per scene of his traces (chair dip, sleeve-
covers on the nail, worn crank, saucer on the left, his mark, the shoe-worn step), and a **"his hand" wear
layer** (polish on the outside of handles, at the height of a tall stooped man) for the props team; a lint that
no asset is ever a body of him.
**Done means:** every scene document references the list; the layer exists as a cozykit material option.
**Owner would have said:** "Dedenin yokluğu her yerde hissedilsin."

### P15 · `states-and-wear` — morning, evening, after; and the karaltı's states (impact 6, cost 3)
**Needs:** P6, P1.
**Deliverables:** a state matrix in CAST.md (person × face of the day × story state) with the visible
difference of each cell; texture and mesh swaps listed; boards of one household through all states.
**Done means:** every cell has a named visible change and a test picture for the slice households.
**Owner would have said:** "Birleşen insanın ertesi gün değiştiği görünsün."

### P16 · `far-figures` — people in windows and in the vista (impact 5, cost 3)
**Needs:** P4, the vista layer contract (workflow #23).
**Deliverables:** baked cards (2–3 frames) of townsfolk silhouettes per hour for far windows, the tea house, the
tower lane; rules for where they appear.
**Done means:** a vista frame at 20:00 with far figures passes a blind "is the town lived in?" test without
any figure reading as a sprite pasted on.
**Owner would have said:** "Uzaktaki pencerelerde de hayat olsun."

**Order tonight:** P1, P2, P5 start now (no dependencies); P4 in parallel; P3 on the stand-in at once; P6 starts
its research and waits for HOUSEHOLDS; then P7, P8, P11; P9, P10, P12, P13 after the gates exist; P14 any time.

---

## 4. Refuse

- A bestiary: no karaltı templates, no "types" with names, no boss forms, no scale-up, no unnamed karaltılar.
- Glowing eyes, mouths, ink, tar, tendrils, goo, particle dissolves into the sky, black-hole silhouettes.
- Motion capture, engine sample clips, store-bought animation packs, or any vendor content.
- Strand-hair grooms and full facial rigs for townsfolk: cards and a dozen face joints are the right scale.
- MetaHuman-style faces for a game whose faces are 26 px; spend on posture and silhouette.
- A generic LOD chain of five levels; a side-on game needs play, close and far.
- Unique generated bodies for every extra; a kit with honest variation is better than 40 uneven generations.
- Dressing animals (no collar on Lokum beyond his harness, no bows, no hats), pets that perform, a cat that
  "helps".
- Children as comic relief; old people as props; dementia, grief or illness made into a creature.
- Ragdoll and physics cloth simulation in the engine: the core's springs, keyed contact, identical everywhere.
- Showing any person to the owner before gate G2 ("no placeholder ever shown as final").
- Copying any existing game's characters, costumes, creatures or silhouettes.

---

## 5. Sources (consulted tonight)

- Playdead, *INSIDE* presentations (Huddle talk: arms on physics bodies, physics and animation unified by
  shading) — https://blog.playdead.com/articles/inside_presentations/inside_publications.html ;
  https://gdcvault.com/play/1024126/Huddle-up-Making-the-SPOILER
- "The rendering of INSIDE: low complexity, high fidelity" — https://80.lv/articles/the-rendering-of-inside-low-complexity-high-fidelity
- Rain World animation talk (procedural creatures driven by code) — https://gamedeveloper.com/art/video-animating-i-rain-world-i-and-its-many-squishy-stretchy-creatures
- Epic, Subsurface Profile shading (effect harder to perceive at distance; screen-space) —
  https://dev.epicgames.com/documentation/en-us/unreal-engine/subsurface-profile-shading-model-in-unreal-engine
- Epic, MetaHuman LODs and hair cards vs strands — https://dev.epicgames.com/documentation/metahuman/controlling-metahuman-levels-of-detail-lods-in-unreal-engine?lang=en-US
- Ewart et al. 2022, treadmill locomotion cost of spur-thighed tortoises — https://mdpi.com/2079-7737/11/7/1052
- Tortoise self-righting study (walking at 6 cm/s as comparison) — https://par.nsf.gov/servlets/purl/10415485
- Hermann's tortoise forelimb kinematics during walking — https://pmc.ncbi.nlm.nih.gov/articles/PMC7545857
- Modular crowd characters (a new head 5–7 h; combinatorial variation) — https://80.lv/articles/creating-characters-for-a-police-simulator-with-cc3-headshot-plug-in ;
  https://research.dreamworks.com/wp-content/uploads/2018/07/2-Dirksen-Edited.pdf
- Eye/face mismatch as a cause of eeriness — https://pmc.ncbi.nlm.nih.gov/articles/PMC4264966
- Emotion without facial animation in a small-team narrative game — https://www.etc.cmu.edu/projects/presence/index.php/lessons-learned-takeaways/creating-realistic-emotions-without-visual-realism
- Project research reused: `docs/design/saatli/research_self-and-shadow.md` (ikiryō, karagöz, karabasan,
  18 rules), `docs/design/saatli/research_the-real-town.md` (dogs, night sounds).
