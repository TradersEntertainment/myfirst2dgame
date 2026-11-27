# Kalite çıtası — ek paketler, 2. tur (eksiksizlik eleştirmenlerinin yeni bulduğu boşluklar)
# Quality bar — addendum, round 2 (new gaps found by the completeness critics)

Written 2026-11-27 by the director's chief of staff. Source: the same three critics (owner's proxy, launch
reviewer, small-team realist) read the ten audits and `addendum_round1.md` again and named 33 further gaps. Each
was checked against the audits, the round-1 addendum and the project files before it was kept. Same package form
as the audits and round 1. Ids continue from round 1: `AD-34` to `AD-63`.

## Sahip için özet (Türkçe)

Eleştirmenlerin yeni bulduğu 33 boşluğun hiçbiri hayalî değil; birkaçı bir denetimde kısmen karşılanmıştı (her
pakette "zaten karşılanan" satırı var). Aynı iş olan üç çifti birleştirdim: **30 paket**. En önemlileri:
(1) **Altın dilim**: 90–120 saniyelik tek bir akşam anı, her disiplinde bitmiş, senin bilgisayarında paketlenmiş;
bundan sonra her şey onunla yan yana kıyaslanacak (AD-53). (2) **Sınırlı iş listesi**: aynı anda en çok sekiz paket
açık; listenin altı yazılı olarak "bu sürümde yok" (AD-54). (3) **Haftada en çok üç karar**: sana tek bir Türkçe
kart; cevap vermezsen önerilen varsayılan uygulanır (AD-57). (4) **Saatli'nin gerçek takvimi**: 28 Ekim gecesi fener
alayı (kahramanımız fenerci!), 10 Kasım 09:05'te bütün kasabanın durması, Kadir gecesi, zeytin hasadı (AD-34).
(5) **Elektrik kesintisi gecesi**: kasabada yalnız mumlar kalır, oyunun kuralı çıplak görünür (AD-35).
(6) **Final oyuncunun elinde**: feneri söndürmek ve saati kurmak senin basılı tuttuğun girdiler, sahne değil; ve
final en sona değil, dilimden hemen sonra yapılır (AD-38). (7) **Arkadaşına gönderilen oyun açılsın**: Windows'un
"bilgisayarınız korundu" ekranı, antivirüs, imza, teslim kanalı (AD-61). (8) **Karanlık odada göz kamaşmasın**:
defter gece açılınca beyaz sayfa olmasın, sabaha geçiş flaş gibi patlamasın (AD-47). Hepsi bu gece başlayabilecek
biçimde yazıldı; sıra en sonda. Önce yalnızca **AD-53, AD-54, AD-57, AD-55** (birkaç saatlik masa işi) başlar.

## How the 33 gaps were treated

- **Real, owned by nobody:** most. Word counts over the ten audits and round 1 (case-insensitive): `siren`,
  `torch`, `Kadir`, `10 Kas`, `SmartScreen`, `antivirus`, `Defender`, `adaptive trigger`, `light bar`,
  `Content ID`, `streamer`, `eye contact`, `song`, `singer`, `thunder`, `lightning`, `gallery`, `rewatch`,
  `local time`, `clue`, `juice`, `leak`, `banding`, `YouTube`, `refund`, `golden slice`, `auto-update`,
  `datamin` all 0. `harvest` 1 (audio P6 sound only), `dither` 1 (AD-20 occluder fade only).
- **Partly covered (kept, narrowed to the residue; the package says where):** civic calendar (audio P6 has olive
  beating; art WP15 has Ramadan, 31 Oct, Bayram, not the civic dates); dark-room comfort (camera C19 exposure
  rule and P9 brightness screen exist, no luminance-rise ceiling); interiors (art A19 records the research's
  "12 shallow cutaways from a kit" and defers it; camera C16 gives an interior framing rule); finale (narrative
  N6 sets "the last input is hers" as a bar; nobody designs it as play); engine pinning (tech §7 freezes UE 5.8.4;
  the launcher, MSVC, Blender, Tripo and ElevenLabs are not pinned); demo (ID-16 sets the cut and a save
  carry-over rule; stripping, app id and the test are absent); menu (ID-9 uses "the hour of the save"; first
  launch has a fixed 05:17).
- **Not real:** none.
- **Merged:** SmartScreen/unsigned exe (owners-proxy + realist) → AD-61; Content ID and streamers (owners-proxy +
  realist) → AD-52; finale as play (launch reviewer) + build the ending second (realist) → AD-38.
- **Not recounted:** the realist's "about 190 packages / about 670 cost points". My count: the ten audits hold
  151 packages and round 1 holds 33, so 184 before this file and 214 after it. AD-54 makes that number matter.

---

## A. The town's story, made visible and playable

### AD-34 · `civic-autumn-2004` — the real calendar as set pieces: fener alayı, flags, 10 Kasım 09:05, Kadir, harvest (impact 9, cost 4)
**Owner:** narrative-localisation (meaning, sensitivity) with design (evening content), art (dressing) and audio.
**Needs:** `docs/design/vistas/research_the-real-land.md` §"Civic dates 2004" (lines 207–209) and §olive harvest
(165–177); the signed Saatli calendar (entry A §calendar until signed); AD-04 evening book; N-10 sensitivity.
**Already covered:** audio P6 lists olive beating as ambience; art WP15 covers Ramadan, 31 Oct, Bayram; N-10 and
audio P15 set the ezan policy. The civic dates, the procession and the standstill are nobody's.
**Deliverables:**
- `docs/design/saatli/CIVIC_CALENDAR.md`: one row per date (28 Oct night procession; 29 Oct flags and the start of
  the harvest; 31 Oct clocks back; Kadir night ≈ 9/10 Nov; 10 Nov 09:05) with a decision **in / glimpsed / out**,
  the day of the forty it falls on, and what it costs. The 28 Oct total lunar eclipse at dawn (same research,
  line 18) is listed beside the procession: the same date opens on a red moon and closes on lanterns.
- **Fener alayı** as one authored evening: children carry paper lanterns lit from different flames, so a moving
  procession of hours crosses Lale's pools. The core decides what the hour rule does to it (each lantern a small
  moving pool; karaltılar drawn or calmed as it passes); greybox it in `st_sim` before any art.
- **10 Kasım 09:05** as a morning scene of collective stopped time: sirens, every person and car halted, Lale
  the only one who knows what a stopped town really means; no dialogue, staged by camera P6 as a single held shot.
- Harvest dressing: nets under the hillside olives, poles, ladders, sacks, the press's chimney, with art WP15 and
  audio P6 (the beat of poles across the valley in the morning beds).
- A **national-imagery rule** (flags, portraits, sirens, anthem): shown as the town lives it, never as a statement;
  no speech, no slogan text in frame; reviewed by one Turkish and one non-Turkish sensitivity reader like the ezan.
**Done means:** every date has a signed decision; the procession and the standstill exist as beat strips that pass
N-07 blind reading (≥ 4/5 name "the whole town stopped" / "children carrying flames"); both readers sign the rule.
**Owner will no longer say:** "10 Kasım 09:05'te bütün kasaba durur, Saatli'de zaman zaten durmuş — bunu kimse
görmedi mi? 28 Ekim gecesi fener alayı var, oyunun kahramanı fenerci!"

### AD-35 · `outage-and-storm` — the night the power goes out, and the storm night (impact 8, cost 4)
**Owner:** design-ux-accessibility (evening content) with vfx FX9 `st_weather`, art WP9 light plots, audio P6.
**Needs:** MECHANIC §1 (electric lamps, windows, moon carry no hour); AD-04; FX9; FX13 flash safety.
**Already covered:** the forty-day weather plan (FX9, art WP15) covers poyraz, lodos, rain; `storm` appears twice
(once in "particle storm"), `thunder`/`lightning` never. No outage anywhere.
**Deliverables:**
- An **outage evening** in the evening book: streetlights and windows die mid-run; the town comes out with candles
  and gas lamps, each lit from some hour; Lale's route and the karaltılar change because only flames remain. Core
  data: an `electric_off` world flag with tests that no non-flame light enters any pool computation.
- A **storm night** with a lightning rule: strikes ≤ 1 per 20 s, each ≤ 3 frames bright and below the FX13 flash
  limit (Harding-style luminance check), pools re-read within 0.3 s after a flash, rain hiss and wind in beds.
- Thunder as a layer of the town-clock ambience (distance-delayed after the flash, rolling off the hills).
- One key frame of each to the KF1 standard; the outage frame is offered to ID-15 as a trailer shot.
**Done means:** both evenings exist in greybox and pass the flow meter (AD-01); the flash test passes; blind
viewers of the outage frame say "only the flames are left" (≥ 4/5).
**Owner will no longer say:** "Bir gece elektrikler kesilsin, kasabada yalnız mumlar kalsın — oyunun kuralı bu değil mi?"

### AD-36 · `thinning-ledger` — the fading of households she has not reached yet, without a timer (impact 8, cost 3)
**Owner:** narrative-localisation with art-environment (dressing states) and characters P15 (karaltı states).
**Needs:** PREMISE_V3 §1 (each half fades without the other); entry D §1 (the date advances only when she sleeps,
never a timer); AD-15 `town-comes-back`; animation P9 routines.
**Already covered:** AD-15 changes the *reunited* houses only. Nothing changes in the waiting ones.
**Deliverables:**
- `docs/design/saatli/THINNING.md`: per unreached household, keyed to calendar state (act), not to a clock: the
  morning routine loses one step per act; door paint, plant and window light desaturate one step per act; the
  karaltı drifts from its person's silhouette toward weather (opacity −15 % per act, loop radius +30 %, voice
  −3 dB); one neighbour murmur per act notices it.
- Rules written in: no household can be lost; nothing is triggered by the player being slow; reunion resets the
  house to AD-15's "comes back" state, never to day one.
- A script that renders each unreached lane in act 1 and act 3 and fails if the art meter's difference is below
  threshold.
**Done means:** ledger in data for all households; script green on the slice; blind viewers of act 1 vs act 3
strips say "it is fading" (≥ 4/5) and none says "I'm running out of time".
**Owner will no longer say:** "Oyun 'kasaba soluyor' deyip duruyor. Baktım, solmuyordu."

### AD-37 · `deduction-trail` — the karaltı's hour is worked out from the morning, not guessed (impact 9, cost 3)
**Owner:** design-ux-accessibility with narrative (murmurs, notebook).
**Needs:** AD-05 morning book; AD-10 band/numeral decision; DX11 town ledger; N-08 notebook.
**Already covered:** DX5 (teach before test) and DX6 (hint ladder) prove a household can be finished; AD-10 counts
rules. None proves the answer can be *deduced*.
**Deliverables:**
- Per household, a table of 2–3 morning clues pointing at the evening hour (an object, a stopped clock, the shadow
  reaching for something, a murmur, a date in the notebook): where the player meets each, at what distance, and how
  the journal records it — as seen, never as the answer.
- A blind test: readers get only the morning strips and name the band (or numeral, per AD-10); pass ≥ 4/5.
- A telemetry rule for DX14: a household where players cycle ≥ 4 bands before success is flagged.
- Failures are fixed with a clue, never with a hint.
**Done means:** every slice household passes the blind test; the table sits in the household data and the
validator fails a household with fewer than two clues.
**Owner will no longer say:** "Doğru saati yedi rengin hepsini tek tek deneyerek, figür sakinleşene kadar buldum."

### AD-38 · `finale-in-her-hands` — the last evening and dawn as play, built second, not last (impact 10, cost 5)
**Owner:** design-ux-accessibility with narrative N-04, camera P6/P10, animation P7, audio P4/P9.
**Needs:** PREMISE_V3 lines 100–107 (her own karaltı; puts the lantern out; winds the clock; "Bu sabah ben kurdum");
DIRECTOR_NOTES (lantern 18:47); ACTION's verbs; AD-53 golden slice (the build to follow).
**Already covered:** narrative N6 sets "the last input is hers" as a bar; AD-23 covers credits and after-the-end;
camera P10 stages the credits; animation P7 lists a crank clip. The finale as play, and when it is built, are nobody's.
**Deliverables:**
- `docs/design/saatli/FINALE.md`, beat by beat: seeding of Lale at eighteen through the game (a girl at a pool's
  edge, at the 05:30 bus gate, reflected in a bus window) so she is recognised, not introduced; a final run with
  no boss (the bestiary ban stands) that uses every mastered verb while carrying the 18:47 through the whole town.
- Two inputs belong to the hand: **putting out the lantern** is a held input the game never auto-completes and
  never offers to skip; **winding the clock** is a slow, physical, rumble-paired input across the dawn. The
  descent from the tower is walked, not cut.
- Built right after the slice (M3/M4) to slice quality with stand-in households: greybox play, staging, the chime
  heard whole (audio P4), the last sound, the end card. Played at every milestone after.
**Done means:** a playable finale exists by M4; blind players asked "who ended it?" answer "I did" (≥ 4/5); the
finale has more playtest sessions logged than any other part by v1.
**Owner will no longer say:** "Dokuz saat bırakmak üzerine bir oyun, ve sonunda benim yerime oyun bırakıyor." /
"Final aceleye gelmiş, oyunun en zayıf yeri sonu."

### AD-39 · `noon-and-midnight` — the noon shadow and the midnight sleepwalker as pictures and engine features (impact 8, cost 6)
**Owner:** characters-creatures with vfx and technology-production; design decides the cut.
**Needs:** PREMISE §2 (noon's karaltı is a shadow attached at the feet, acting on its own; midnight's fragile
sleepwalkers); AD-10 rule-load; art WP9 (gives both a light language only); tech P05/P10.
**Already covered:** light keys (art lines 223, 344) and a sound bed (audio line 79) only.
**Deliverables:**
- **A decision first** (one page, director signs): which of the two v1 keeps; the other is cut honestly.
- For the kept one: look-dev on cobbles, stairs and walls in hard noon sun (or in midnight's dark); a shadow-only
  proxy mesh driven by its own animation, hidden from camera and casting shadow, tested on the PC against Lumen
  and virtual shadow maps (contact, softening, the shadow reading while the owner moves); its own motion clips;
  one key frame to KF1 standard.
- For the sleepwalker, if kept: visual state, gait, the fragility cue.
**Done means:** the decision is signed; the engine test capture shows the proxy shadow attached at the feet with
no float at 3 camera angles; blind viewers say "his shadow is doing something else" (≥ 4/5), not "a decal".
**Owner will no longer say:** "Fragmandaki öğle gölgeleri oyunda iki kere çıkıyor, onlar da çıkartma gibi."

### AD-40 · `household-interiors` — the rooms where the losses live, and the cutaway rule (impact 8, cost 5)
**Owner:** art-environment with camera-cinematics.
**Needs:** the signed household list; art WP11 (workshop method), WP3, WP5, WP9; camera C16 interior framing.
**Already covered:** art A19 notes the research proposal of 12 shallow cutaways from a kit and defers it ("not a
package here"); camera C16 sets interior framing (14.5 m, no bare section edge). Nobody decides or budgets them.
**Deliverables:**
- A rule per house type: cut to an interior set, or the façade fades away as a cutaway; how light crosses
  (pools through windows and doors, MECHANIC's rooms that stop light) and how sound changes (street muffled).
- A budget: which households get a real interior, which share a dressed kit of rooms, which loss is shown at the
  threshold; each real interior gets matlib, wear-kit, a light plot and one key frame.
- The interior kit (A19) as a package with its asset count added to AD-30's content budget.
**Done means:** rule and budget signed; one household interior key frame passes art WP13 scene-gate; the
household count in AD-30 includes interior cost.
**Owner will no longer say:** "On iki aile, on iki acı, ve hiçbirinin mutfağında gerçekten durmadım."

### AD-41 · `quiet-verbs` — things to do in Saatli that are not goals, and the missing look verb (impact 7, cost 3)
**Owner:** design-ux-accessibility with animation P7, audio, camera.
**Needs:** animation P7 (lists "sit on the step" as a clip); AD-21 stillness ladder; AD-07 dead-time meter;
narrative row 14 (no look/inspect verb in the controls).
**Already covered:** clips exist as names; nobody designs them.
**Deliverables:**
- 8–12 goal-free interactions, one or two per zone, each with context, clip, sound and camera behaviour: sit on a
  step or bench (the camera breathes wider, the music thins); drink at the çeşme; accept tea from a reunited
  household (glass, saucer, the murmur shifts); touch Lokum's shell; read a gravestone or the taziye notice; rest a
  hand on the stopped clock. Never counted, never rewarded, all working in both halves of the day.
- A **look** verb in DX2's controls (hold to look: the camera leans, the notebook may sketch what she sees).
- The dead-time meter treats a quiet verb as authored time.
**Done means:** the list signed; three of them playable in the slice; a blind player uses at least one unprompted.
**Owner will no longer say:** "İçinden geçmeme izin verilen ama içinde yaşamama izin verilmeyen güzel bir maket."

### AD-42 · `see-it-again` — replay a reunion from the town ledger (impact 7, cost 2)
**Owner:** design-ux-accessibility (DX11 town ledger) with camera-cinematics (P6/P7 directed scenes).
**Needs:** DX11; camera P6 scene data; the existing replay files.
**Already covered:** D24 free return; DX11 forbids counts and empty slots (kept). No way to rewatch.
**Deliverables:** each household page gains a "yeniden izle / watch again" action once its seam is done, playing the
directed scene from data with the save's dressing; an end-of-game page that holds all reunions in story order; no
counter, no locked placeholders; captions and skip work as in play.
**Done means:** previews of the ledger page TR/EN; the slice's reunion replays in the engine from the ledger.
**Owner will no longer say:** "Arkadaşıma o kahvehane kavuşmasını göstermek istedim, yeniden izleyemiyorum."

---

## B. Feel, body and hands

### AD-43 · `tonal-gain-table` — action feedback scaled by the story state of the scene (impact 8, cost 3)
**Owner:** design-ux-accessibility with audio P9, vfx FX7, animation P11.
**Needs:** ACTION §6–§7 (single values today); AD-13 (Lale's body by act); the calendar of üçü, yedisi, kırkı.
**Already covered:** AD-13 tunes locomotion and iron density, not the reward layer.
**Deliverables:**
- `Content/Sunturn/Data/feedback_gain.json`, read by the core: rows by story state scaling perfect-grade chime level
  and brightness, rumble amplitude, haptic energy per minute, spark count, hit-stop length, ribbon intensity,
  stingers. Rows: first evening after a costly reunion opens at ≈ 50 % and rises over its lamp line; within 20 s
  of a shiver, no chime above ambience and no rumble flourish; üçü evenings reduced sparks; kırkı the reserved peak.
- A rumble-fatigue cap for long sessions; native tests of each row.
**Done means:** a blind strip-and-audio sketch: listeners rate the evening right after reunion 3 "subdued", not
"triumphant" (≥ 4/5); the table is guarded by AD-55 against "more juice everywhere".
**Owner will no longer say:** "Adam boğulan oğlunu hatırladıktan on saniye sonra oyun mükemmel atlayışımı pırıltılı bir 'ding' ile ödüllendiriyor."

### AD-44 · `pad-beyond-rumble` — light bar, adaptive triggers, controller speaker, impulse triggers (impact 6, cost 2)
**Owner:** design-ux-accessibility (DX2 controls contract) with audio P9 and technology-production P08.
**Needs:** ACTION §6 rumble map; tech B18 (DualSense works at least as plain rumble); DX3 carried hour.
**Already covered:** rumble only. `light bar`, `adaptive trigger`, `impulse` 0 hits; `speaker` hits are monitors.
**Deliverables:** a one-page yes/no per feature with the Unreal 5.8 path (to be verified by the PC helper), the
wired/Bluetooth limits on PC and the Steam Input route. Proposal to judge: light bar carries the carried hour's
band and goes out when the pole's fire is lost (helps DX3); a trigger that stiffens during a karaltı lift ("lifted,
never struck" felt in the finger); the controller speaker carries the astrolabe's faint tick; Xbox impulse triggers
no. If yes: a spec written into the rumble map, each with an off switch in DX8.
**Done means:** decisions signed; if any is yes, the PC helper confirms it on a DualSense over USB.
**Owner will no longer say:** "Kolun ışığı taşıdığım saati gösterse, karaltıyı kaldırırken tetik direnç gösterse... bunu da mı ben söyleyeceğim?"

### AD-45 · `eye-contact` — nothing looks into the lens, except once (impact 6, cost 1)
**Owner:** animation-acting (P1 anim bible) with camera-cinematics.
**Needs:** animation P1, P9, P10 (look-at targets for people and Lokum).
**Already covered:** look-at exists; no rule about the camera.
**Deliverables:** a rule in the anim bible and staging sheets: in play nothing looks into the lens; one authored
exception for Lokum (on the untouched menu or at the very end; director picks one); a reunited person may glance
once at the end of their seam. A lint in the look-at system rejecting any target within 10° of the camera axis
unless the clip is tagged `authored_glance`.
**Done means:** rule written; lint test green; the chosen Lokum glance exists as a strip.
**Owner will no longer say:** "Kaplumbağa bana hiç bakıyor mu? Baksın — ama bir kere, doğru anda."

### AD-46 · `false-affordances` — what looks playable but isn't (impact 8, cost 3)
**Owner:** art-environment with design-ux (AD-01 metrics). Amends AD-12.
**Needs:** AD-12 `AFFORDANCES.md`; art WP3 matlib; WP12 dressing ledger.
**Already covered:** AD-12 makes playable iron read as polished brass; that is what makes decorative brass lie.
**Deliverables:** every mesh inside the play depth band tagged `playable` or `decor`; decor metal within a jump arc
uses an unpolished variant (matlib rows "dead brass", "painted iron"); decor ledges at jump height either become
real or are broken in silhouette; background layers carry no ledge-like shapes at play-plane scale; a script that
lists decor within reach of the AD-01 jump envelope with a polished material.
**Done means:** script green on the slice; blind test on 10 evening frames: decor picked as "I'd jump there" by
2 or more of 5 counts as a failure, none remain.
**Owner will no longer say:** "Saatli'deki parlak demirlerin yarısı süsmüş; düşerek öğrendim."

---

## C. The picture in a dark room and on a phone

### AD-47 · `dark-room-comfort` — no luminance jumps from night to morning, menu or notebook (impact 8, cost 3)
**Owner:** camera-cinematics (P2 image stack) with design-ux and identity-presentation (ID-10 journal objects).
**Needs:** camera C19 (manual exposure; 0.8 s adaptation at portals); P9 brightness screen; ID-10, ID-11.
**Already covered:** exposure does not breathe in play; nothing caps how fast mean frame luminance may rise.
**Deliverables:**
- A meter: mean and 95th-percentile luminance per frame over the beat chart and every UI flow (dusk and dawn turns,
  waking at morning, notebook opened at night, loading, first run, the calibration screen), with a maximum rise per
  second (starting value: mean +0.15 L/s, never a one-frame jump above +0.08 L).
- A **night paper** state for the notebook opened at night: the page lit by her flame, not a cream panel.
- The dawn turn ramped like eye adaptation (seconds, not frames); no white loading or first-run screen.
- A pass mark tested by a person in a dark room on an OLED and an IPS panel.
**Done means:** the meter runs in CI on previews and on engine captures; all flows pass; the dark-room test logged.
**Owner will no longer say:** "Gece yarım saat karanlıkta oynadım, defteri açınca gözüm kamaştı; sabaha geçerken flaş patlamış gibi."

### AD-48 · `no-banding-survives-video` — dark gradients without steps, and night footage that survives compression (impact 7, cost 3)
**Owner:** camera-cinematics (P2, P13 capture) with identity-presentation (ID-14, ID-15).
**Needs:** P2 grade and grain (C21 defines grain as a look); P13 capture; ID-15 export (1080p H.264 master).
**Already covered:** nothing on banding; `dither` appears only in AD-20's occluder fade.
**Deliverables:** a banding meter (step detection in smooth regions of 8-bit captures: fog, halos, sky, vignette) as
a gate; grain or blue-noise dither tuned to remove banding and kept on at every preset; an encoding test running
trailer and capture clips through H.264 and VP9 at platform bitrates (YouTube 1080p, Steam, Discord, a phone screen
recording) and checking that pool edges and karaltı silhouettes survive (contrast and edge metric before/after);
a private 2-minute upload test before any public trailer; a brighter "video grade" for marketing capture only if
the gate fails.
**Done means:** meter and encoding test green on one KF1 engine capture and one evening capture.
**Owner will no longer say:** "Videoyu YouTube'a koydum, sis merdiven merdiven oldu, karaltılar kayboldu."

### AD-49 · `solid-sets` — 2.5D sets built for Lumen: no light leaks, no paper façades (impact 8, cost 3)
**Owner:** technology-production with art-environment.
**Needs:** tech P06 (zones in the engine), P13 nightly; art WP13 scene-gate; AD-11 (pool equals rule).
**Already covered:** AD-11 compares pools with the core's masks, not set geometry. `leak` 0 hits.
**Deliverables:** a construction standard: façades as closed volumes, walls ≥ 15–20 cm wherever a flame can come
within 3 m, backs to the depth Lumen's surface cache and reflections can see, closed corners; a geometry lint in
the cozykit export; two engine checks added to the nightly: a leak sweep (a lantern carried along each lane,
luminance behind each wall compared to an occluded reference) and a ±5° reveal camera for missing backs in
reflections and puddles.
**Done means:** the KF1 engine street passes both checks; the lint rejects a single-sided façade in a test.
**Owner will no longer say:** "Feneri hangi sokağa götürsem ışık duvarlardan kâğıt gibi geçiyor."

### AD-50 · `menu-knows-the-hour` — the title scene takes its light from the player's clock (impact 5, cost 1)
**Owner:** identity-presentation (ID-9 main menu scene).
**Needs:** ID-9; the core sky and light data.
**Already covered:** ID-9 uses the hour of the save and a fixed 05:17 at first launch.
**Deliverables:** on first launch and on the end state, the menu scene's hour comes from the PC's local time (one
input into the existing sky data; 03:00 is night, 05:17 the blue before dawn, 19:00 dusk's honey); the end state
keeps the hour at which the player finished; an option for a fixed scene; native test with injected clock values.
**Done means:** previz of the menu at four local hours; the option exists in DX8.
**Owner will no longer say:** "Gece üçte açtım, menüde öğlen güneşi vardı. Bu oyun saat hakkında değil mi?"

---

## D. Sound

### AD-51 · `one-voice-sings` — decide whether a human voice sings, and where (impact 7, cost 3)
**Owner:** audio (P5 score plan) with narrative (lyrics).
**Needs:** audio P4 theme chime, P5; AD-23 credits music; N-14 casting pack.
**Already covered:** credits music exists as a slot (AD-23); no decision about song.
**Deliverables:** a decision memo: one original Turkish piece, ağıt-like or ninni-like, sung by a reunited
townswoman in the last third and returning under the credits, or explicitly none. If yes: lyrics written in
house (Turkish, with an English caption translation), the theme chime's intervals inside the melody, a human
singer (no AI voice: licensing and authenticity), recording spec, rights recorded in the legal ledger (P02).
**Done means:** decision signed; if yes, a demo sung by a human and the lyric sheet TR/EN.
**Owner will no longer say:** "Sonda bir türkü, bir insan sesi olmayacak mı? Jenerikte ağlamak istiyorum."

### AD-52 · `streamer-safe` — Content ID, recorded ezan and radio, and a streamer note (impact 7, cost 2)
**Owner:** audio with technology-production (P02 legal ledger) and identity-presentation (ID-16 press kit).
**Needs:** P02 (licences for making the music); audio P15 ezan policy.
**Already covered:** P02 covers our right to use; nothing covers claims against players.
**Deliverables:** a rule that the soundtrack is never registered with a Content ID service, and a check that no
generator or distributor claims it on our behalf; a provenance file per cue (stems, prompts, model, date); a
source and rights check for any recorded ezan or radio clip (also a respect issue); a "streamer mode" option that
swaps any cue of uncertain provenance for a synthesised one; a streamer-safe statement and spoiler guidance for
the reunions in the press kit; a private YouTube upload test of a 2-minute capture before any trailer.
**Done means:** the upload test shows no claim; every cue has a provenance row; the press-kit line exists TR/EN.
**Owner will no longer say:** "Bir yayıncı oynadı, videosuna oyunun müziği yüzünden telif geldi."

---

## E. Production: finish, focus, and the road to a stranger's PC

### AD-53 · `golden-slice` — 90–120 s finished in every discipline, frozen as the reference (impact 10, cost 6)
**Owner:** the director; technology-production builds; every discipline delivers its layer.
**Needs:** AD-01 first street; feel lab phases 0+A; camera P2 (first pass), P4; KF1 set; Lale's round-2 model;
audio P8/P9 first pass; one karaltı stand-in from characters P1.
**Already covered:** AD-02 is greybox-only; tech M3 is the whole slice at weeks 7–11; KF1 is a still.
**Deliverables:** one evening lane in the KF1 street, packaged on the owner's PC, at ship quality all at once:
exposure and grade, Lale's run, jump and strike with springs, the flame on the pole, follow-camera-v2, ambience,
foley and iron with rumble, one karaltı lift with its sound and effect, a menu fade in and out, no debug visible.
Captured as video and stills into `previews/golden/` and declared the bar. Every meter (art, camera, audio,
motion, AD-47, AD-48) records its values on it as calibration; every later scene review shows it side by side.
**Done means:** the owner and two strangers watch it and nobody says "unfinished"; the captured values are written
as pass marks in each meter's config.
**Owner will no longer say:** "Bitmiş tek bir an göster bana; her şey hep yarım."

### AD-54 · `one-ranked-backlog` — a ranked list with a work-in-progress ceiling (impact 9, cost 2)
**Owner:** technology-production (amends P15 PLAN.md); the director ranks.
**Needs:** the ten audits, round 1, this file; AD-30 count; AD-33 quota ceiling.
**Already covered:** P15 has dates and milestones, AD-33 a quota ceiling; no ceiling on open packages.
**Deliverables:** `docs/BACKLOG.md`: all 214 packages in one ranked list with cost; at most 8 in progress at once,
none starting until one finishes; each wave names the golden-slice or milestone exit line it moves; a capacity
line from AD-30/AD-33, and everything below it marked "bu sürümde yok / not this version" in writing; agents are
told that only packages above the line and marked "açık" are live. Re-ranked at each milestone.
**Done means:** the file exists, signed; HANDOFF points to it; the next workflow is chosen from it.
**Owner will no longer say:** "Yüzlerce iş başlamış, hiçbiri bitmemiş."

### AD-55 · `do-not-fix` — guard the praised things from tonight's own fixes (impact 8, cost 1)
**Owner:** the director (belongs with P15's risk register and the cut list).
**Needs:** every audit's "What to refuse" section; this file and round 1.
**Already covered:** each audit refuses things in its own field; nobody guards against fixes from other packages.
**Deliverables:** `docs/design/DO_NOT_FIX.md`, signed, checked by every package before it closes. Each entry names
the praised quality, the package that threatens it, and the narrow form the fix must take. First entries: Lokum's
slowness vs any "carry or call" chore fix (he catches up off screen, never carried); authored walk-and-look beats
vs a 30 s transit cap; noon/midnight vs the rule-load cut (AD-39 decides, not a count); uncaptioned murmurs vs the
captions push (N-11 captions meaning, not every murmur); a HUD-free screen vs wayfinding and accessibility markers
(opt-in only); one warm pool vs added hue for hour bands (DX3 shape before hue); restraint vs fun-first juice (AD-43).
**Done means:** the register exists; the backlog template (AD-54) has a "checked against DO_NOT_FIX" line.
**Owner will no longer say:** "Bir yerde daha kullanışlı yaptılar, ve bunu yaparken onu tuhaf yapan şeyi zımparaladılar."

### AD-56 · `standing-cut-review` — the weakest scene goes every milestone (impact 8, cost 1)
**Owner:** technology-production (P15) with the director and DX14.
**Needs:** blind strips (N-07, art and camera meters); DX14 session logs; AD-30 count.
**Already covered:** tech §5 cuts only "if M3 slips"; AD-30 decides the count once.
**Deliverables:** at each milestone every scene, household, puzzle and set piece is ranked on blind strips and
session-log engagement; the bottom 10 % is cut or reworked whether or not the schedule slipped; each cut logged in
`docs/CUTS.md` with the reason; AD-55 is checked before any cut.
**Done means:** the first review runs at M3 and its log exists.
**Owner will no longer say:** "Bu bölüm sıkıcıydı, neden oyunda?"

### AD-57 · `decision-card` — at most three owner decisions a week, on one card (impact 9, cost 1)
**Owner:** the director.
**Needs:** tech §6 (the owner's hands per milestone); every "owner decides" line in the audits.
**Already covered:** tech §6 lists the owner's tasks; no ceiling, no defaults.
**Deliverables:** `docs/handoff/KARAR_KARTI.md`, weekly, Turkish first: at most 3 questions, each with a recommended
default and the date it takes effect if he does not answer; reports never sent to him as raw files; a sweep of the
audits listing every pending "owner decides" item with the director's default, so most never reach the card.
**Done means:** the first card exists; HANDOFF tells every session to route owner questions through it.
**Owner will no longer say:** "Bana bu kadar şey sorma, sen karar ver."

### AD-58 · `replays-survive-tuning` — versioned input replays plus state checkpoints (impact 7, cost 3)
**Owner:** technology-production (amends P13 and AD-03).
**Needs:** the round-8 replay harness; P13 nightly; AD-03 live tuning panel; `st_sim --solve`.
**Already covered:** P13 makes replay regression never-cut; AD-03 records replays; nothing handles invalidation.
**Deliverables:** every replay stores build id, `feel.json` hash and content hash; state checkpoints every N seconds
so a replay can resume from saved state; `tools/replay/rerecord.py` re-records golden replays from `st_sim --solve`
after any tuning change; the nightly marks a replay **stale** (yellow) when its hashes differ, instead of failing.
**Done means:** a deliberate jump-gravity change produces stale, not red, and a re-record turns it green.
**Owner will no longer say:** "Gece testi yine kırmızı; biri kapatmış."

### AD-59 · `pinned-toolchain` — engine and tools frozen for the whole project (impact 7, cost 1)
**Owner:** technology-production.
**Needs:** tech §7 (UE 5.8.4 frozen until v1; tech line 543).
**Already covered:** the engine version is frozen on paper; the launcher can still update it and nothing else is pinned.
**Deliverables:** `docs/TOOLCHAIN.md` manifest: UE 5.8.4, MSVC 14.44, Blender and bpy, the Tripo model family,
the ElevenLabs model ids, Python packages; a check in P01 that reads the versions the PC helper reports each round;
a Turkish "güncelle'ye basma" card for the owner with how to turn off the launcher's auto-update; any upgrade
becomes a costed package with a rollback plan.
**Done means:** manifest exists; the PC helper confirms auto-update off; a mismatched version fails the check.
**Owner will no longer say:** "Unreal güncellendi, artık derlenmiyor."

### AD-60 · `no-single-point` — a second copy of everything not in git, and a new-PC rehearsal (impact 8, cost 2)
**Owner:** technology-production.
**Needs:** AD-32 (paid generations archived); P09 (save backups).
**Already covered:** AD-32 covers paid generations at pruning time; P09 covers save files.
**Deliverables:** a weekly automated copy to the owner's cloud drive of the PSO cache, captured goldens, PC round
zips, Tripo and ElevenLabs originals, the UE project's Saved/Config and the helper's notes; a written "new PC from
zero" rehearsal in Turkish (time until Oyna.bat runs again), run once on a clean Windows account.
**Done means:** the first weekly copy exists; the rehearsal log records the time.
**Owner will no longer say:** "Bilgisayar gitti, her şey yeniden mi?"

### AD-61 · `reaches-a-friend` — SmartScreen, antivirus, signing and the delivery channel (impact 9, cost 2)
**Owner:** technology-production (amends P12).
**Needs:** P12 double-click build; ID-16 strangers' checklist (non-ASCII path, cold cache).
**Already covered:** P12 builds for the owner's PC; ID-16 checks paths and cache; nothing on the recipient's Windows.
**Deliverables:** a test on a clean Windows account with a Turkish username: the SmartScreen "Windows protected your
PC" screen, Defender and two common antivirus tools on an unsigned UE Shipping exe and on `Oyna.bat`, the zip's
Mark-of-the-Web blocking files, paths over 260 characters when unzipped into Downloads; a Turkish-first one-line
instruction per case; a decision memo on the channel (Steam Playtest or beta keys once a store page exists, which
also solves updates; otherwise a signed zip) with the cost and process of a code-signing certificate; a zip size
ceiling a friend will download.
**Done means:** the M3 friend test is run through the chosen channel and the friend reaches the first frame unaided.
**Owner will no longer say:** "Arkadaşıma gönderdim, Windows 'bilgisayarınız korundu' dedi, antivirüs sildi."

### AD-62 · `demo-hygiene` — the demo carries no spoilers, and its save is handled (impact 7, cost 2)
**Owner:** technology-production with identity-presentation (amends ID-16 and P12).
**Needs:** ID-16 (demo cut, carry-over rule); P12 packaging.
**Already covered:** ID-16 decides the cut and a carry-over rule; nothing strips content or tests carry-over.
**Deliverables:** a demo cook profile that includes only demo zones, households and strings (no ending, no notebook
text beyond the demo, no unused households in the paks); a script that greps the demo's paks for finale ids and
fails; the carry-over tested both ways (demo save loads into the full game, or is refused cleanly); its own app id,
depot and version string.
**Done means:** the grep finds no spoiler id; both carry-over cases pass on the owner's PC.
**Owner will no longer say:** "Demoda oyunun sonu dosyalarda duruyordu."

### AD-63 · `refund-and-price` — price and the two-hour mark, set against a short game (impact 7, cost 1)
**Owner:** identity-presentation with design-ux (DX12 beat chart); the director decides.
**Needs:** AD-30 count and measured length; DX12; ID-16.
**Already covered:** nothing (`refund` 0 hits; `price` only as old-lira price boards in art).
**Deliverables:** a price band decided now against measured length and comparable atmospheric games (no titles in any
outside search); the Steam 2-hour refund mark placed on the beat chart: what the player has seen at 1:45 must make
them want hour three, and the first two hours must not feel complete; revisited at M4 with real session lengths.
**Done means:** the price band and the 1:45 beat are in PLAN.md and DX12.
**Owner will no longer say:** "İki saatte bitti, iade ettim."

---

## Order (one workflow at a time, as CLAUDE.md asks)

1. Tonight, desk work of an hour or two each: **AD-54** backlog and ceiling, **AD-57** decision card, **AD-55**
   do-not-fix, **AD-59** toolchain pins. They decide what the rest of this file (and the 184 before it) may start.
2. Then the bar: **AD-53** golden slice (it follows AD-02's greybox lane); **AD-47** and **AD-48** meters are
   calibrated on it.
3. On paper beside the content books (AD-04/AD-05): AD-34, AD-35, AD-36, AD-37, AD-38 (design now, build after
   the slice), AD-39 decision, AD-40 rule and budget, AD-41, AD-43, AD-45.
4. With the dressed slice: AD-46, AD-49, AD-42, AD-44, AD-50, AD-58, AD-56 (first review at M3).
5. Before the first stranger build (M3): AD-61, AD-60, AD-52. Before M4 or the demo: AD-62, AD-63, AD-51.

## What I could not check

Nothing in the real engine: DualSense trigger and light-bar support in 5.8 without plugins, the proxy-shadow method
under Lumen and virtual shadow maps, and Lumen leak behaviour at the proposed wall thickness are for the PC helper.
I did not open the KF1 passes, the contact sheets or any sound in this task; I relied on the audits' reading. The
Saatli design is still a contest entry, so dates of the forty days and household counts are provisional. The
civic dates are from the vistas research file (marked [S/K] there), not re-verified. The 2-hour refund rule and
platform video bitrates are stated from general knowledge and must be confirmed against current platform pages.
The luminance-rise starting values in AD-47 are proposals to test, not measured.
