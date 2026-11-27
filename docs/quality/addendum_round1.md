# Kalite çıtası — ek paketler, 1. tur (eksiksizlik eleştirmenlerinin bulduğu boşluklar)
# Quality bar — addendum, round 1 (gaps found by the completeness critics)

Written 2026-11-27 by the director's chief of staff. Source: three completeness critics (owner's proxy,
launch reviewer, small-team realist) read the ten audits in `docs/quality/`; each of their 41 gaps was checked
against the audits and the project files before it was kept. Same package form as the audits. Ids are `AD-nn`.

## Sahip için özet (Türkçe)

Eleştirmenlerin bulduğu 41 boşluğun hiçbiri tümüyle hayalî değildi; birkaçı başka bir denetimde kısmen
karşılanmıştı (aşağıda her pakette "zaten karşılanan" satırında yazıyor). Aynı iş olanları birleştirdim: **33
paket** çıktı. En önemlileri: (1) **Saatli'nin seviye tasarımı ve gri kutusu**: sokaklar sanattan önce koşulup
puanlanacak; (2) **bu hafta senin elinde bir akşam koşusu**: paketlenmiş, kolla oynanan, eğlencesi ölçülen tek
bir sokak; (3) **akşamların ve sabahların içerik kitabı**: her karaltının oyunda ne değiştirdiği, her
bulmacanın "aha"sı, tekrar yasağı; (4) **canlı ayar paneli**: zıplama "yüzer gibi" ise sen kendin bir sayıyı
değiştirip on saniyede yeniden deneyebilesin; (5) **hata defteri ve takılma botu**; (6) **kapsam hesabı**:
on iki hane mi, altı mı, şimdi karar; (7) **eski oyunun her izinin tek seferde temizlenmesi**: dikey dilim
tanımı hâlâ Kapadokya diyor. Hepsi bu gece başlayabilecek biçimde yazıldı; hangi sırayla başlanacağı en sonda.

## How the 41 gaps were treated

- **Real, owned by nobody:** most of them. Evidence: `greybox/blockout` appears 0 times as a work item in the
  ten audits (once as a label in N-07, once in vfx); no audit lists karaltı behaviours, a puzzle bank, a dead-
  time meter, a rule-load count, or a world-change ledger; `tuning panel` appears in no audit.
- **Partly covered (kept, narrowed to the residue):** Windows behaviour (tech B4, B14, P07 cover alt-tab,
  minimise, monitor change, sleep, window modes, mute on focus loss; cursor, desktop-pad input and a test card
  do not exist); upscaling (B8/P04 cover VRR and frame cap, P10 TSR %; DLSS/FSR absent); after-the-end (ID-9
  already changes the menu scene "after F"; credits music, last sound, keepsake, save naming do not exist);
  reactive world (vfx E5 landing dust and splash, the bell's pigeon feather, art WP16 motion inventory exist
  as fragments; no inventory of answers *to her* with an owner and a budget); live tuning (ACTION §8.11 and
  the feel-lab brief already give `feel.json` F5 reload and an F1 overlay; camera, springs, save-a-set and
  session replay do not); rating (N-15 drafts rating answers and content notes, P02/ID-13 cover the engine
  notice; boot warning, flash pass mark, Steam surveys, Steam Input layouts do not exist); Deck (tech §7
  refuses designing for it and checks once at M4).
- **Not real:** none. One seed item is stale: "Esc does not quit" was fixed in PC round 8 (tech A30, REPORT
  round 8); AD-27 seeds it as *verify-and-close*, not as open.
- **Merged:** greybox (owners-proxy + realist) → AD-01; fun slice + real humans from minute one → AD-02;
  karaltı variety + evening content book + evening half of content design → AD-04; puzzle quality + puzzle
  catalogue + morning half of content design → AD-05; QA/collision monkey + bug ledger → AD-27; slice
  redefinition + purge sweep → AD-29; Windows behaviour + upscaling → AD-20; quota budget + freeze dates → AD-33.

A note on DIRECTION_V2 §6b ("no grey box is ever presented as the game"): greybox here is a working tool, played
and scored internally and by the owner **labelled as a test** ("kroki — oyunun görüntüsü değildir"), exactly as
the light maquette is labelled today. It is never presented as the look.

---

## A. Play: space, content, feel

### AD-01 · `saatli-greybox` — level design and greybox of Saatli: metrics, routes, rhythm (impact 10, cost 6)
**Owner:** design-ux-accessibility (new role: level designer), with camera (zone cards) and art (dressing after).
**Needs:** ACTION.md (signed body numbers); the Saatli design's signed zone list (workflow #19; entry A's ring of
6 lanes + roof line + cemetery, ≈ 395 m, ≈ 24 frames at 21 m, until signed); core M3 world; feel lab phase A.
**Already covered:** nothing. DX4 covers teaching order, camera P5 composition, art WP12 dressing; none owns geometry.
**Deliverables:**
- `docs/design/level/METRICS.md`: the metric sheet derived from `feel.json` (jump height/length at walk and run,
  ledge-grab reach, pole-vault and swing radius, run-up to full speed, stair rise/tread rhythm, minimum landing
  pad, safe drop, iron-bell spacing for a chain at each tempo), with a Blender metric kit (`pipeline/level/`)
  of grey blocks snapped to those numbers.
- One beat map per street (`docs/design/level/<zone>.md` + strip PNG): where the player runs, breathes, looks,
  climbs, chains; lamp spacing in seconds at run speed; upper and lower lines with their risk and reward;
  sightline to the next lamp from every landing (next goal visible ≥ 80 % of evening run time).
- Untextured greybox of each slice zone as core scene data, playable in `st_sim` and in the engine through the
  wired shell, with the evening route, the morning puzzle footprint and the seam placed.
- A flow meter: from bot and human replays, plot speed over distance; flag stops > 1.5 s that are not authored
  beats, and any chain gap that breaks a 3-link rhythm.
**Done means:** the slice's evening street greybox passes the flow meter, is played by the owner (AD-02) and scored
≥ 7/10 for "akıyor mu?"; art may not dress a zone whose greybox has not passed (written into art WP13 scene-gate).
**Owner will no longer say:** "Sokaklar çok güzel ama koşarken akmıyor; bir lambadan ötekine ritim yok."

### AD-02 · `fun-in-hands` — one evening run in the owner's hands this week, then humans every build (impact 10, cost 4)
**Owner:** design-ux-accessibility with technology-production (packaging) and the PC helper.
**Needs:** AD-01's first street (a single greybox lane is enough); feel lab phases 0+A (in progress); tech P12
packaging dry run; AD-03 (tuning) ideally.
**Already covered:** DX14 phase 0 runs agents on the maquette; tech M2 puts the owner's first play at weeks 4–6.
This package pulls one fun test forward and adds the standing human loop the realist asked for.
**Deliverables:**
- A packaged zip "Akşam koşusu — kroki 1": one greybox evening lane (~90 s) with the feel lab's strike, chain,
  hit-stop and rumble, three lamps, one iron-bell chain, one karaltı stand-in to lift; labelled as a test.
- A one-page Turkish card: plug in the pad, play three times, answer five questions on a 1–10 scale (fun,
  control, weight, rumble, "bir daha oynar mısın?") plus one free sentence; the session log (DX14 telemetry)
  and a replay come back as files.
- The standing rule, written into `docs/design/PLAYTEST.md`: every playable build → owner 10 min + the fixed
  questions; from the first dressed scene, one person who is not the owner plays each milestone build cold,
  owner silent, phone video + log.
**Done means:** the owner has played the zip on his PC and his scores are in `docs/handoff/playtests/<date>/`;
any score < 6 opens a tuning task before more art is spent on evenings.
**Owner will no longer say:** "Haftalardır resimlere bakıyorum ama elime kolu alıp bir akşam koşusu oynayamadım."

### AD-03 · `live-tuning-panel` — tune feel, camera and springs by hand in ten seconds (impact 9, cost 3)
**Owner:** technology-production (shell + core UI), used by animation, camera and feel lab.
**Needs:** core integration (task #9); `feel.json` F5 reload (ACTION §8.11, feel-lab brief: exists on paper).
**Already covered:** feel.json hot reload and an F1 overlay of live tunables (ACTION §8, `briefs/feel_lab.md`).
Missing: camera and spring data, editing in place, saving a set, a replay per session.
**Deliverables:**
- A development-only panel drawn by the core UI (compiled out of Shipping): pages Beden (feel), Kamera
  (follow-v2), Yaylar (hair, coat, braid, lantern strap), Titreşim; d-pad/keyboard to pick a value and nudge it
  with live effect; reset-to-file per value.
- Hot reload of `feel.json`, `camera.json`, `springs.json` on one key; "Kaydet" writes
  `Saved/tuning/<date>_<name>.json` as a diff against the shipped files, which agents read back and merge.
- Every tuning session records an input replay plus the sequence of value changes, so a Linux agent can
  replay the exact feel the owner chose and render strips of it.
- A Turkish half-page "Zıplama yüzer gibiyse ne değiştirilir" mapping five common complaints to two values each.
**Done means:** the owner changes jump gravity on the PC, feels it within 10 s, saves, and an agent merges the
saved diff into the repo with a passing native test; the panel is absent from a Shipping build (checked).
**Owner will no longer say:** "Zıplama yüzer gibi. Bir gün beklemeden kendim düzeltebilir miyim?"

### AD-04 · `evening-book` — four hours of evenings: karaltı behaviours, combinations, escalation (impact 10, cost 5)
**Owner:** design-ux-accessibility (encounter design), with animation P8 (karaltı motion), characters P1 (look),
narrative N-04 (each person's story).
**Needs:** ACTION A11 (base behaviour), A11.10 (13 authored behaviours, story side), §7 pacing rules, §7.5 (evenings
≈ half of play); the signed household list; AD-01 metrics.
**Already covered:** D21 defines mastery (perfect-grade rates rise); DX12 draws iron density on a beat chart.
Nobody lists what the player must *do differently* per karaltı, or when each new pressure first appears.
**Deliverables:** `docs/design/EVENINGS.md`:
- For each authored karaltı, a gameplay design: its want, how it moves, how it reshapes an iron lane, what the
  player must change (route, timing, which hour to carry), and how it combines with one other karaltı and with
  the space; a one-line verb test ("this evening I had to ___").
- An escalation map of every in-game evening: who walks, the one new pressure or combination (two wants
  crossing, sahur moving the morning into the night, midnight sleepwalkers to protect, a lamp chain about to
  lapse, a want that moves), iron lanes and set pieces per minute, across the four calendar states.
- A stake check: is losing the pole's fire (≤ 20 s walk) felt? If not in AD-02 / feel-lab tests, authored
  pressure is added (never health, never death).
- Rule: no two consecutive evenings share their centrepiece pressure; every act adds at least one never-seen
  combination.
**Done means:** headless solves of each evening pass; on the feel lab, a player on evening five names something
they had not done on evening one (4 of 5 testers, agents first, humans at M3); director signs the map.
**Owner will no longer say:** "Üçüncü akşamdan sonra karaltılar hep aynı; yeni bir şey öğrenmiyorum."

### AD-05 · `morning-book` — the puzzle bank: one aha per puzzle, a quality bar, a cut rule (impact 10, cost 5)
**Owner:** design-ux-accessibility (puzzle design), with the core team for the ledger generator.
**Needs:** MECHANIC.md rules; validator V1–V25; DX5 concept list; the signed household list.
**Already covered:** fairness (D10–D13, K1–K11, hint ladder DX6, solve-time bands). Delight is graded nowhere.
**Deliverables:**
- `docs/design/MORNINGS.md` + `Data/puzzle_ledger.json` generated from scene data (cannot drift): per ★
  puzzle and per household — the trick in one sentence; the rule interaction it uses; which earlier idea it
  twists; its step on the novelty/difficulty curve; its validator proof id; its designer.
- Rules checked by the generator: no trick is the core of more than two puzzles; every household's morning has
  a distinct aha; no two consecutive households share their centrepiece verb; each act adds ≥ 1 never-seen
  interaction (last third budget: noon shadows, sleepwalkers, sahur, the clock change of 31 Oct).
- The aha test: five blind readers get the `st_sim --solve` script rendered as a strip and state the trick in
  their own words; ≥ 4/5 must state it, and two puzzles whose tricks are stated identically fail together.
- A cut rule: a puzzle with a "fair but dull" verdict from two reviewers is reworked once, then cut.
- A check on entry A's loop (set the sky to a number, watch the routine, find what is missing, carry an hour
  into shade): list how each household breaks that template.
**Done means:** ledger generated for the slice's two households and drafted for all; zero rule violations or each
signed by the director; aha test passed for the slice puzzles.
**Owner will no longer say:** "Takılmıyorum ama hiçbir bulmaca beni şaşırtmadı."

### AD-06 · `seam-variety` — every reunion built differently as play (impact 9, cost 3)
**Owner:** design-ux-accessibility, with camera P7 (reunion-grammar, staging) and narrative (costs).
**Needs:** PREMISE_V3 §4 (the four fixed steps); AD-04 and AD-05 drafts; camera P7's data shape.
**Already covered:** camera P7 stages each reunion; narrative row 7 fights for varied costs. Nobody varies what the
player's hands do.
**Deliverables:** a reunion construction table in `docs/design/SEAMS.md`, one row per reunion (13 doors):
- where the morning flame comes from (his lantern, a reunited neighbour's lamp, the sahur kitchens, the noon
  line); how the evening half arrives (led, chased, waits, comes on its own); the threshold type (door, roof,
  a wall splitting a marriage, the bus gate); the sky-turn constraint (the 05:17 catch, the 31 Oct clock
  change, two laps); what is new for the hands.
- Rule, checked by a script over the table: no two consecutive reunions share flame source and threshold type.
- A headless solve per reunion before any art (entry A §7.3 risk 2), with an "unlike the others" pass/fail column.
**Done means:** table complete, script green, solves pass; a blind reader of the 13 rows describes each as a
different act (≥ 10/13).
**Owner will no longer say:** "Kavuşmalar ince ince sahnelenmiş ama sekizincisinde ellerim ritüeli kalbimden önce biliyordu."

### AD-07 · `dead-time-meter` — measure and cap decision-free time (impact 8, cost 3)
**Owner:** design-ux-accessibility, with the core team (`st_sim` metrics).
**Needs:** `st_sim --solve` scripts; DX14 telemetry; ACTION A11.9 (escort ≤ 1.6 m/s), §4.1 (chains begin at Lokum);
V20 (walk back ≤ 20 s).
**Already covered:** D9 caps only backtracking runs > 60 s.
**Deliverables:**
- `st_sim --deadtime`: per household and per evening, seconds by category: walking to fetch an hour, escorting,
  waiting for a routine step, turning the sky the long way round the 05:17 catch, walking back to a flame after
  the hood shuts, travel to and from Lokum; a strip PNG per household.
- Caps: decision-free ≤ 25 % per household; no uninterrupted transit > 30 s unless it is an authored
  walk-and-look beat (flagged in data).
- Fixes designed before they are needed: escort catch-up when off screen, turning the sky to skip a routine
  forward, fire relays from reunited households' lamps, Lokum able to be carried or called.
**Done means:** the meter runs in the gate; slice households pass both caps or carry a signed exception.
**Owner will no longer say:** "Her saatin yarısı yavaş bir gölgeyi eve götürmekle ya da fırıncının kapıya gelmesini beklemekle geçti."

### AD-08 · `wayfinding` — knowing where to go in one town without arrows (impact 8, cost 4)
**Owner:** design-ux-accessibility with art-environment (landmarks) and audio (sound beacons).
**Needs:** the signed town plan; DX11 (Kadran journal); camera P5 cards; AD-01 greybox.
**Already covered:** design-ux §4 refuses waypoints and a mini-map; DX11's Kadran shows households and Lale's
position. Orientation in the street, shortcuts and walk-home cost are nobody's.
**Deliverables:** `docs/design/WAYFINDING.md`:
- A landmark plan: the tower, the çeşme, the sea and the plane tree, each visible (or audible) from a set share
  of frames; which direction each sits in on screen; a sound beacon per landmark (tower chime, water, gulls).
- How the next household is found: Lokum's gaze, the door numeral catching the carried hour, the far lamp; a
  rule that the current target or a pointer to it is in frame or audible ≥ 70 % of the time.
- Shortcuts that open across the forty days (a gate unbarred, a roof line, a neighbour's courtyard) and the
  measured walk-home time on day 1 vs day 30 (target: ≤ 60 s anywhere, falling over the game).
- A "lost" test: bot and blind readers given a strip and a target name pick the right direction ≥ 4/5.
**Done means:** plan signed; greybox measures attached; lost test passed on the slice.
**Owner will no longer say:** "Nereye gideceğimi bilmiyorum ve aynı merdiveni beşinci kez çıkıyorum."

### AD-09 · `ritual-variants` — the daily turns that stay beautiful the twentieth time (impact 8, cost 3)
**Owner:** camera-cinematics with audio and design-ux.
**Needs:** camera P11 (day ↔ night ellipsis), audio P4/P5 (chime, score), the 40-day calendar.
**Already covered:** nothing: P11 defines the transition once; no skip, no variants, no shortening.
**Deliverables:** `docs/design/RITUALS.md` for the dusk turn, dawn turn, walk home and tower chime:
- First viewing in full; then a short form (≤ 40 %) by default; a hold-to-skip after the first viewing (never
  on the first); the full form returns on authored days (first rain, Ramadan's first iftar, the clock change).
- Variants by calendar and healing: which lamps light themselves as households return, the chime's quarter
  that is heard, weather, who is in the street; at least 6 distinct versions of each ritual over the game.
- Data in the core (variant chosen by calendar state), a strip of five versions side by side.
**Done means:** five versions of the dusk turn previzualised and judged distinct by blind viewers; the skip and
short form exist in data with tests.
**Owner will no longer say:** "Akşam oluşu ilk seferde tüyler ürpertici, onuncuda atlamak istiyorum."

### AD-10 · `rule-load` — count every rule the player holds, and decide the "right hour" grain now (impact 9, cost 2)
**Owner:** design-ux-accessibility; vfx and art for the consequence on the picture.
**Needs:** MECHANIC.md, ACTION A11, entry A; DX3 (hour marks, numerals option); BLIND_ROUND1 (same-side 0/5).
**Already covered:** D38 limits one new idea per teaching space; DX3 adds marks and an optional numeral ring. Total
load is never counted, and the band-vs-numeral question is open.
**Deliverables:**
- `docs/design/RULE_LOAD.md`: every rule (seven bands; younger flame gives; two laps of the dial; the 05:17
  catch; öbür yarı; morning light as a wall; quiet pools; the seam; sockets; the hood that shuts; noon shadows;
  sleepwalkers; R6.2; R6.7 …) with the minute taught and a curve of active rules per hour of play; a cap on
  new rules after hour five; a cut list of rules that do not pay for their load.
- A decision memo for the director: a karaltı's right hour is a **band** (ACTION A11, signed) or a **numeral**
  (entry A). Numerals cannot be shown by colour (only seven bands), so the memo says what the picture and the
  DX3 carried-hour readout must then show, with a blind test of each option on strips.
**Done means:** the director has decided; DX3's brief is updated to match; the load curve is drawn on DX12's strip.
**Owner will no longer say:** "Üçüncü saatte kafamda yedi renk, iki tur saat, yasak bir yay ve bir dikiş kuralı vardı; oyun hangisinin önemli olduğunu hiç göstermedi."

### AD-11 · `light-equals-rule` — the picture's pool matches the core's pool (impact 9, cost 3)
**Owner:** vfx-atmosphere, with camera P2 (image stack) and tech P13 (engine regression).
**Needs:** the wired shell; core pool masks (radius, 0.8 s growth, 12-step shut, seam lines); P13 goldens.
**Already covered:** camera checks ghost trails on the flame sprite; nothing compares where light lands with the rule.
**Deliverables:**
- A core dump of pool masks per frame and a tool that overlays them on engine captures in every hour state.
- Pass: visible edge error ≤ 5 px at 1080p; light lag ≤ 2 frames behind a flame carried at full run speed;
  auto-exposure off in play (camera C19) so pool size never breathes.
- Named risks tested: Lumen temporal accumulation lagging a moving flame; fog and bloom spill past the rule's
  edge; seam lines blurred by TSR. Fallback: the readable edge comes from a direct-light term the core drives.
- Added to the nightly as a digest line.
**Done means:** overlay sheet for five hour states in a PC round, both thresholds met or the fallback adopted.
**Owner will no longer say:** "Işık bir şey söylüyor, bulmaca başka: karaltı ışıklı kapının içinden geçip gitti."

### AD-12 · `night-affordances` — how a ledge reads in the dark, and an evening keyframe KF2 (impact 9, cost 5)
**Owner:** art-environment with camera P5 and design-ux (AD-01 metrics).
**Needs:** KF1 finished standard; ACTION's traversal pieces; AD-01's metric kit.
**Already covered:** nothing; every frame so far is a still street at 05:17 with nothing to climb.
**Deliverables:**
- `docs/design/AFFORDANCES.md`: hand-polished brass and iron that catch any flame within a set range; a
  silhouette rule for ledges against the sky; minimum luminance contrast and size at 190 px; no accent paint,
  no outlines (art direction holds).
- A strip test: strangers find the next piece of iron within 2 s in 4 of 5 frames.
- **KF2**: an evening iron lane with Lale mid-breath and a karaltı, to the KF1 standard, judged before streets
  are dressed.
**Done means:** KF2 approved by the director; strip test passed; rules folded into art WP3/WP12.
**Owner will no longer say:** "Güzel karanlık sokaklarda hangi balkon tutunulacak yer, hangisi süs, hiç anlayamadım."

### AD-13 · `lale-grief-body` — her action body follows her mourning (impact 8, cost 4)
**Owner:** animation-acting with design-ux (pacing) and narrative.
**Needs:** animation P5/P6 (locomotion, idles); DX12 beat chart; the calendar of üçü, yedisi, Ramadan, kırkı.
**Already covered:** M17–M19 cover idles and day vs night gaits, not an arc over the story.
**Deliverables:** parameter sets per act: üçü (no upper lines offered, shorter breaths, a heavier hesitant vault);
yedisi (opening); Ramadan (full flow); kırkı (the reserved L 0.9 peak). A joy gate: the first real acrobatics
after the first reunion. Idles and tells change by act. Iron density in the beat chart follows her state as
well as ACTION §7. Blind strips: early acts read "tired / grieving", late acts "freer".
**Done means:** sets in `feel.json` by act with tests; blind strip test ≥ 4/5 for both ends.
**Owner will no longer say:** "Cenazenin ertesi gecesi Lale lamba direklerinden parkur yıldızı gibi atlıyor; bedeni kendi hikâyesini hiç okumamış."

### AD-14 · `uncanny-repeat` — the morning souls repeat on purpose, and it reads that way (impact 8, cost 3)
**Owner:** animation P9 (town-acting) with characters P6 and narrative N-05.
**Needs:** PREMISE_V3 §1; P9 routine schedules.
**Already covered:** P9 builds routines with a desync rule, but does not distinguish authored repetition from crowd looping.
**Deliverables:** each principal's signature repeat (same gesture at the same second, same dropped spoon, the same
word to the same cat), verifiable across two mornings; un-split life (cats, the imam, Saniye, children, birds)
visibly never repeats; a reunited person breaks the loop the next morning with one new act. Two-morning strips.
**Done means:** blind viewers say "he does it exactly the same, on purpose" (≥ 4/5), not "the NPC loops".
**Owner will no longer say:** "Kasabalılar her oyundaki gibi döngüde; bunun bilerek yapıldığını mağaza sayfasından öğrendim."

### AD-15 · `town-comes-back` — a ledger of permanent world changes per reunion (impact 9, cost 3)
**Owner:** art-environment with audio (town-clock ambience) and characters P15.
**Needs:** the household list; art WP12 dressing ledger; audio P6.
**Already covered:** characters P15 (people change next day), ID-9 (menu lamps), DX11 (numerals on the Kadran).
The street and its sound are nobody's.
**Deliverables:** per reunion, the additions seen and heard in every later scene: door lamp lit at dusk, a shutter
open by day, a radio, bread heard and steaming, a chair carried out, a window joining the far constellation in
the vista, a cat back on a sill, a different murmur at the tea house; in the last third, reunited lamps forming a
network the town keeps itself (entry A §1 point 3). A script compares each lane's early and late state and fails
if a lane does not differ visibly (art meter) and audibly (audio meter).
**Done means:** ledger in data for all households, script green on the slice.
**Owner will no longer say:** "On iki kişiyi bütünledim ama kasaba sonunda başta olduğu gibi görünüyor ve duyuluyordu."

### AD-16 · `frame-exposure` — minutes on screen per frame, and a schedule of reveals (impact 8, cost 2)
**Owner:** art-environment with camera-cinematics.
**Needs:** DX12 beat chart; `st_sim` solve scripts; camera P5 zones.
**Already covered:** the colour script and space cards plan how each frame looks, not how long it is seen.
**Deliverables:** an estimate of minutes per camera zone across the game (entry A: ≈ 24 frames for ≈ 9 h, so
20+ minutes each); a reveal schedule with a never-seen frame or vista every 30–45 min (roofs, cemetery shoulder,
tower stair, sahur kitchens, muvakkithane, the sea at a new hour); any frame over a threshold of minutes gets a
redress per calendar state (taziye chairs, Ramadan, Bayram), not only new light.
**Done means:** strip of reveals on DX12's beat chart with no gap > 45 min; redress list signed.
**Owner will no longer say:** "Saatli bir saat boyunca muhteşem; beşinci saatte her duvarını saatin iki yüzünden de görmüştüm."

---

## B. Picture, body and the world answering her

### AD-17 · `flame-shadows` — Lale's shadow thrown by her flame, and the karaltı's lack of one (impact 8, cost 3)
**Owner:** vfx-atmosphere with art-environment (light plots WP9) and tech P05/P10 (cost).
**Needs:** the wired shell; Lale's skinned mesh in the engine; tech P10 budgets.
**Already covered:** nothing on character shadows from moving lights; P05 only mentions shadow LOD and popping.
**Deliverables:** a shadow rule: the carried pole flame and Lokum's lantern cast movable shadows of Lale (and of
townsfolk near them) on walls within a set range; size and softness by flame distance; the karaltı casts **no**
shadow from evening fire (a deliberate, readable image); a cost test of one to three shadow-casting moving
lights under VSM at "Orta" and "Düşük" (fallback: one capsule/contact shadow from the nearest flame); three
poster stills of her shadow climbing plaster.
**Done means:** PC capture with the shadow at 60 fps on "Orta" within budget; stills approved; karaltı rule in
characters P1.
**Owner will no longer say:** "Elinde ateş var ama duvarda gölgesi yok."

### AD-18 · `weather-on-bodies` — rain, wind and cold on people, and Lale's clothes across forty days (impact 7, cost 4)
**Owner:** characters-creatures with animation-acting and vfx FX9 (weather).
**Needs:** FX9 st_weather; art WP5 wetness parameter; characters P7 shading; LALE.md costume.
**Already covered:** wetness of surfaces (art B18, WP5), breath as an effect (FX8). Nothing on bodies.
**Deliverables:** a wetness parameter on characters driven by FX9 (coat darkening and clinging, braid clumping,
skin sheen, drops on Lokum's shell) with a drying curve; posture variants (collar up, shoulder hunched into
wind, hand shielding the flame); breath in cold tied to her breath set (audio P8); a wardrobe plan for Lale
across an Aegean autumn (layers, scarf, the coat on cold nights) and for principals, in CAST.md.
**Done means:** a rain and a dry board of Lale and Lokum at game size and close; wardrobe table signed.
**Owner will no longer say:** "Yağmur yağıyor ama Lale'nin saçı kuru."

### AD-19 · `world-answers-her` — an inventory of reactions to her passage, with owners and a budget (impact 8, cost 3)
**Owner:** vfx-atmosphere (inventory owner) with art WP16, animation P10 (animals) and audio.
**Needs:** FX7/FX12, art WP16, animation P10.
**Already covered (fragments):** vfx E5 (landing dust and splash), bell feather (FX7), WP16 motion inventory.
**Deliverables:** `docs/design/REACTIONS.md`: one row per reaction (wet footprints that fade, leaves kicked by a
run, puddle splashes, pigeons lifting, cats retreating, laundry swaying at a jump, a shutter rattling on a
landing, a dog lifting its head, a curtain moving behind a window), with trigger, owning package, cost, and
density (≥ 1 answer per screen-width of an evening run); core events that drive them.
**Done means:** inventory complete; the slice street has ≥ 8 implemented in previz strips.
**Owner will no longer say:** "Koşuyorum ama dünya beni fark etmiyor; ne yaprak kalkıyor ne kedi kaçıyor."

### AD-20 · `occluder-rules` — foreground never hides her (impact 7, cost 2)
**Owner:** camera-cinematics with art-environment.
**Needs:** camera P5 (framer zones), P3 (meters).
**Already covered:** camera §1.2 (line 78) notes a contact under a foreground framer as a meter failure; no rule for density,
fade or silhouette-through.
**Deliverables:** rules in CAMERA.md: maximum foreground coverage along action lanes; foreground objects within a
band fade to ≤ 30 % opacity (dithered, never a hard pop) when Lale or a karaltı is behind them; an optional
silhouette-through for the heroine; a meter on replays reporting frames where Lale is > 30 % hidden.
**Done means:** meter green on the slice replay; a strip showing the fade on KF1's framer.
**Owner will no longer say:** "Ön plandaki direk yüzünden Lale'yi göremedim ve zinciri kaçırdım."

### AD-21 · `stillness-ladder` — what happens when the player stops, and an attract mode (impact 7, cost 3)
**Owner:** animation-acting with audio and camera.
**Needs:** animation P6 idles; audio P5 (score layers); camera P4.
**Already covered:** Lale's idles (M17). Nothing around her.
**Deliverables:** a stillness ladder at 30 s, 1 min, 3 min: Lokum approaches and settles; the camera eases a few
centimetres (no AFK spin, no handheld noise); music thins to ambience; the town's life passes through the
frame (a neighbour, a cat, a bird, a light going on); a written line in her hand at 3 min once per game. An
attract mode for an untouched main menu (the menu scene's life continues; no gameplay video).
**Done means:** a 3-minute strip of the ladder; audio capture shows music → ambience; the owner's "one minute" test
passed by a blind viewer ("something happened").
**Owner will no longer say:** "Bir dakika hiç dokunmadım, hiçbir şey olmadı."

---

## C. Sound and presentation

### AD-22 · `ui-sound` — what the menu and interface sound like (impact 7, cost 2)
**Owner:** audio, with identity ID-9/ID-10.
**Needs:** audio P1 direction; P4 pitch set.
**Already covered:** audio row 5 counts 7 UI sounds as under-scoped; no package owns them.
**Deliverables:** a UI set from the instrument world (brass, paper, wick): navigation tick, confirm, back, pause in
and out (the world dimming under a held breath), journal page turn, slider tone, volume test sound per bus,
save-flame sound, the hush between menu and play; levels and spacing so repeated ticks never tire (round
robin, ≤ −28 LUFS short-term); captions where they carry meaning.
**Done means:** set rendered and judged by audio P3 tools; menus in the engine play it.
**Owner will no longer say:** "Menüde dolaşırken hiç ses yok, ucuz hissettiriyor."

### AD-23 · `after-the-end` — credits music, the last sound, a keepsake, a named save (impact 7, cost 2)
**Owner:** audio with identity-presentation.
**Needs:** audio P5; camera P10; ID-9 (menu changes after F: already covered); ID-13.
**Deliverables:** the music under the credits (the chime heard whole for the first time is reserved for F, so the
credits answer it); the final sound before black; a keepsake on the finished save (a page of the notebook in
his hand with her last line); save naming in the slot screen (household and day, e.g. "Kırkı — sabah");
D24's free return framed as "kasaba bütün".
**Done means:** a sound capture of the last minute; save names in previews TR/EN.
**Owner will no longer say:** "Oyunu bitirdim, menüye döndüm ve her şey ilk günkü gibiydi."

### AD-24 · `no-turkish-cohort` — households understood without Turkish (impact 8, cost 2)
**Owner:** narrative-localisation, with design-ux DX14.
**Needs:** N-06, N-07 beat strips; the glossed-sign list (≤ 25).
**Already covered:** N-06 tests readers in general, not the no-Turkish player.
**Deliverables:** a cohort of blind readers and later players with no Turkish; after each household: "who was this,
what did they lose?" without murmur captions; pass ≥ 4/5 per household; failures get staging, objects, a gloss,
or one captioned line; a check that the 25 glossed signs are the right ones.
**Done means:** slice households pass; results logged per household.
**Owner will no longer say:** "Türkçe bilmeyen biri için mırıltılar gürültü kaldı; haneler insan olmadı, adres oldu."

---

## D. Platform, shipping, quality

### AD-25 · `pc-citizen` — Windows behaviour, cursor, upscalers and refresh options (impact 7, cost 2)
**Owner:** technology-production (shell), with camera P2.
**Needs:** tech P04, P07, P11; DX13.
**Already covered:** B4 (alt-tab, minimise, monitor change, sleep pause), B14 (window modes, frame cap, v-sync),
B8/P04 (VRR, interpolation), P07 (mute on focus loss as a setting).
**Deliverables (the residue):** focus-loss mute **on by default**; cursor hidden in play, shown on mouse movement,
hidden again after 2 s, always shown in menus; pad input ignored while the window is unfocused; resolution
change and monitor move keeping the UI safe area; TSR quality steps named in settings; DLSS and FSR as options
only if the plugins are free, maintained for 5.8 and verified on the PC (else a written "no"); a frame cap that
respects VRR; a one-page Turkish test card for the owner covering all of it.
**Done means:** the test card is filled on the owner's PC; every line passes or has a recorded decision.
**Owner will no longer say:** "Alt-tab yaptım, oyun arkada bağırmaya devam etti ve fare imleci ekranın ortasında kaldı."

### AD-26 · `rating-and-boot-warning` — age rating, store surveys, the photosensitivity screen (impact 7, cost 2)
**Owner:** technology-production with narrative N-15 and identity ID-16.
**Needs:** N-15 (content notes, draft rating answers), FX13 flash meter, P02 (engine notice), ID-13.
**Deliverables:** IARC/PEGI questionnaire answers and Steam mature-content survey answers, drafted and checked
against the build; a boot photosensitivity warning (Turkish first, calm, ≤ 4 s, skippable after first viewing)
placed in camera P8's first sixty seconds; a flash test with a written pass mark (≤ 3 flashes/s, the Harding-style
red-flash limit) run on the brightest sequences; Steam Input default layouts for Xbox, PlayStation and the Deck;
a dated checklist with an owner.
**Done means:** checklist complete before M4; flash test passes; answers approved by the director.
**Owner will no longer say:** "Steam sayfası yaş derecelendirmesi yüzünden reddedildi; kimse bilmiyordu."

### AD-27 · `bugs-and-monkey` — one bug ledger, a zero-blocker bounce, and a collision bot (impact 9, cost 3)
**Owner:** technology-production.
**Needs:** P13 nightly; the wired shell.
**Already covered:** nothing; findings live in 36 reports and HANDOFF prose; P13 replays only solution paths.
**Deliverables:**
- `docs/BUGS.md` (or GitHub issues if the director chooses): id, severity (blocker / major / minor / polish),
  owner, repro or replay file, status; triage at each milestone; a "zero blockers, zero majors" bounce before
  any build goes to a stranger; a known-issues policy and a day-one patch plan.
- Seeded tonight from disk: the start-up GPU hang (1 in 15); stars not drawn; emissive does not bloom (R3.7)
  and lamps burning all day (R5.3); English phase names on the PC HUD; the calibration cube setup; Esc quit
  (fixed in round 8: verify and close).
- A collision "monkey" in the engine: off the solution path, tries every jump, wall and depth seam on stairs and
  steps; logs stuck or fall-through positions with a capture; pass = zero stuck positions without a void-cut
  recovery. A full human playthrough at each milestone after the slice.
**Done means:** ledger seeded and triaged; the monkey runs one night on the greybox with a report.
**Owner will no longer say:** "Arkadaşım açtı, Esc ile çıkamadı. Bunu haftalar önce görmemiş miydik?"

### AD-28 · `deck-and-modest-verdict` — decide the Deck and the low preset early (impact 7, cost 3)
**Owner:** technology-production.
**Needs:** KF1 engine frame; the light maquette; P10 presets.
**Already covered:** tech §7 checks the Deck once at M4 and refuses designing for it.
**Deliverables:** run KF1's engine frame and the maquette on a Deck-class profile (800p, capped GPU) with the night
look (volumetric fog, many small flames, Lumen or the "Düşük" fallback); a decision "Verified target with this
preset" or "not supported"; the night-legibility targets (hour pools readable, DX3 marks visible) applied to the
low preset; a Deck verification checklist with a date; the decision passed to ID-16 store text.
**Done means:** decision signed with pictures; checklist dated.
**Owner will no longer say:** "Deck'te saat havuzları çamura döndü, oyun okunmuyor."

### AD-29 · `one-game-only` — redefine the slice and purge everything retired in one sweep (impact 9, cost 3)
**Owner:** one agent (technology-production); edits to binding documents are proposed as a diff for the director.
**Needs:** nothing.
**Already covered (pieces, kept for the replacements):** audio P2 (new catalogue), ID-4 (new type system), N-12
(new strings), animation P1 (new clip list). This package does the removal and the guard, once.
**Deliverables:**
- A one-line redefinition of the vertical slice in DIRECTOR_NOTES §2 item 4 and HANDOFF §4 step 4 (both still
  say "Saatli (P) and Kapadokya (I)"): "one morning, one evening and one seam in Saatli, two households"
  (already the definition in tech §5 M3).
- A "SUPERSEDED — world journey" header on every journey document and data file (`docs/chapters/`, journey
  sample chapters, GAME_BIBLE and NOTEBOOK sections as the director marks).
- Removal or archive: Nunito and Patrick Hand; the 239 storybook sounds and audio.json's dead ids; "Postcards",
  "Lenses", "Grandpa's sketches" strings; the hop, cheer, wave and paint clips; the storybook skyline behind UI
  previews; the storybook cozykit profile. One list of what went.
- A grep gate in tech P01 that fails if a retired id or word returns.
**Done means:** gate green; the UI contact sheet re-rendered shows no retired font or skyline.
**Owner will no longer say:** "Menü hâlâ o yuvarlak çocuk yazısıyla. Çocuk oyunu değil demiştim."

### AD-30 · `content-budget` — the two-games tax costed, and the household count decided now (impact 10, cost 2)
**Owner:** technology-production (plan) with design; the director decides.
**Needs:** AD-04/AD-05 drafts; tech §5 schedule; entry A's numbers.
**Already covered:** tech §5 cut list fires only "if M3 slips" (12 → 8 households).
**Deliverables:** a one-page sheet: per household (minutes of morning, minutes of evening, one seam, unique assets,
unique bodies, lines of text, voice minutes, music cues, puzzles and encounters and their designer) × count →
v1 length, asset count, voice minutes; set against agent quota and PC-round capacity per week; a decision
memo with a recommended count (the realist proposes 6 core + 6 stretch) and what the story needs to stay
whole at that count.
**Done means:** the director has chosen the count; PLAN.md and the beat chart use it.
**Owner will no longer say:** "Otuzuncu haftayız ve hanelerin yarısı hâlâ gri kutu. On ikinin fazla olduğunu neden kimse söylemedi?"

### AD-31 · `pc-throughput` — the PC helper as the critical path: a round queue and an autopilot (impact 9, cost 2)
**Owner:** technology-production.
**Needs:** P13 nightly; the helper's brief conventions.
**Already covered:** P13 nightly regression; tech §4 notes the helper's context risk.
**Deliverables:** a count of PC rounds the packages need (critic estimate > 40); fixed weekly round files, each one
brief, one zip of changes and one capture script; the nightly task doing routine capture-and-digest without
the helper's context; a rule to restart the helper before its context fills, with a re-read-from-files
checklist; a queue file showing what waits on the PC and since when.
**Done means:** the queue exists and the first weekly batch has run.
**Owner will no longer say:** "Hep 'PC'yi bekliyor' diyorsun. Neden her şey hep PC'yi bekliyor?"

### AD-32 · `paid-generation-archive` — keep every paid generation before any pruning (impact 7, cost 1)
**Owner:** technology-production; must land before P03's pruning.
**Needs:** nothing.
**Deliverables:** every Tripo and ElevenLabs output that cost credits copied to durable storage outside the working
tree (an LFS archive branch or the owner's drive, director's choice) with a manifest (prompt, task id, seed,
plan, date); the 25+ `/tmp/sunturn-*` work directories (including `sunturn-hourlight*`, `sunturn-lale`,
`sunturn-tripo-*`) reviewed: moved into the repo or deleted on purpose; the manifest feeds P02's ledger and the
AI disclosure.
**Done means:** manifest covers Lale's eight candidates and all Tripo sets; P03's rule references it.
**Owner will no longer say:** "İlk Lale modelleri nereye gitti? Onlara kredi ödemiştim."

### AD-33 · `locks-and-quota` — freeze dates, an honest polish share, and a quota ceiling per wave (impact 8, cost 1)
**Owner:** technology-production (amends P15 PLAN.md) and the director.
**Needs:** P15; AD-30.
**Already covered:** P15 plan; "no feature work after week 30"; v1 has 6 of 36 weeks for polish (17 %).
**Deliverables:** dates for feature freeze, content lock, **text lock** (before voice and captions), art lock per
zone; polish moved to 25–35 % of the schedule; a rule that a tool or document package after the freeze needs
the director's signature and a cut to pay for it. A quota estimate per wave (known figure: ≈ 2.5 M tokens for a
10-agent, 75-minute workflow), a ceiling per wave, and a standing share: at most a fixed part of each wave on
tools and documents, the rest on things the owner can play or hear.
**Done means:** PLAN.md carries the dates and the per-wave ceiling; the next wave is planned against it.
**Owner will no longer say:** "Kullanım hakkım bitti ve hâlâ hiçbir şey oynamadım."

---

## Order (one workflow at a time, as CLAUDE.md asks)

1. Tonight, cheap and unblocking: **AD-29** (one game only), **AD-32** (archive before pruning), **AD-27**
   ledger seed, **AD-10** decision memo, **AD-30** count decision, **AD-33** dates.
2. Next wave, the fun path: **AD-01** metrics + first greybox street → **AD-03** panel → **AD-02** owner plays.
3. In parallel on paper: **AD-04**, **AD-05**, **AD-06**, **AD-07** (content books; they need the household count).
4. With the dressed slice: AD-11, AD-12 (KF2), AD-17, AD-20, AD-08, AD-15, AD-14, AD-13, AD-19, AD-21, AD-22.
5. Before M4: AD-25, AD-26, AD-28, AD-24, AD-09, AD-16, AD-18, AD-23, AD-31 standing.

## What I could not check

Nothing in the real engine (shadow cost, Lumen lag, DLSS/FSR plugin availability for 5.8 are all to be verified by
the PC helper). I did not open the KF1 passes, the UI contact sheet or any audio myself in this task; I relied on the
audits' reading of them. The Saatli design is still a contest entry (entry A), so counts taken from it (13 doors,
≈ 395 m, ≈ 24 frames) are provisional until the signed documents exist. The "> 40 PC rounds" and "≈ 570 cost
points" figures are the critic's estimates, not recounted here.
