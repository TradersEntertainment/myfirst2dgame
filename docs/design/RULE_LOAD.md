# Kural Yükü · Rule Load, and the Grain of the Right Hour

*Package `play-content-books` (gap plan Q13; absorbs AD-10), 2026-11-28. Stands on `MECHANIC.md` (rules and the
marks of 2026-11-27), `SAATLI.md` R12, R16–R21, `ACTION.md` A11–A14, `QUALITY_BAR.md` G-7, §0b, §0c, and
`pipeline/_explore/hour_light/BLIND_ROUND1.md`. Data: `pipeline/design/data/books.json` (`rules`, `timeline_six`);
generator: `pipeline/design/rule_load.py` → `previews/design/rule_load.png`, `rule_load.csv`, `rule_load_check.txt`.*

> **Sahibi için yarım sayfa.** Oyuncunun aklında tuttuğu her kuralı, öğretildiği dakikayı ve (o hane bütünleşince)
> bıraktığı dakikayı saydım. İlk oyunun eğrisi çizildi: en yüksek noktada aynı anda **29 kural** (4.15 civarında,
> Ramazan'da); sonunda 26. Beşinci saatten sonra yeni kural yok; tek istisna finalin saati kurma hareketi, o da
> imzalı. Karaltıların fiilleri (açlık, sarılma, devriye, örtü, hız) o hane iyileşince emekliye ayrılır; yük bu yüzden
> Ramazan'dan sonra düşer. Kesilecekler listesi: yanlış saatin karaltının erişimini büyütmesi (imzalı A11.8 ile
> çelişiyor), "sessiz havuz"un hiçbir bulmacada istenmemesi (gösterilir, istenmez). **Asıl karar:** karaltıyı
> kaldıran doğru saat bir **renk bandı** mı (yedi renk) yoksa bir **rakam** mı (on iki)? Önerim **rakam** (SAATLI'de
> imzalı olan hücre): bantla on iki haneden yedisinin cevabı aynı renk ("beyaz-altın") çıkıyor; tahmin, eleme ve
> "yedi rengi tek tek denedim" şikâyeti oradan doğuyor. Rakam ekranda renkle gösterilemez; bu yüzden üç yerde
> gösterilir: kapı fenerinin tacı numarayı duvara düşürür, usturlabın kenarındaki pirinç çivilerde taşınan ateşin
> işareti kendi saatinin çivisinde durur (yalnız gök kaldırılınca, hareket hâlinde yalnız renk), ve doğru renk yanlış
> rakamda "kıl payı" kıpırtısı verir. Yabancılara on iki resimle iki seçenek sınandı: **ikisi de beşte beş,
> on ikide on iki** geçti; yani sınav ikisini ayıramadı, karar kuralı ("ikisi de geçerse rakam") rakamı veriyor ama
> gerekçe sınav değil, bu yazının sayıları. Yabancıların ölçtüğü şey: rakam okuması daha zor (emin olma 3–4'e karşı 5),
> çünkü kadran küçük, çentiklerde sayı yok ve işaret çivinin üstünü örtüyor: bu üç düzeltme hour-band-access paketine
> gidiyor. **Aynı anda tutulan kural tavanı** da kondu: elin hareketleri hariç, oyuncunun "tek kural" diye söyleyeceği
> çiftler bir sayılınca en çok **20** (Ramazan'da tam sınırda).

---

## 1. Every rule the player holds

Taught minutes are on the six-household timeline [P] (P 0–25, Rahmi 25–100, Cevdet 100–160, Hayri 160–205,
Ramazan 205–265, the clock-change night 265–295, the outage 295–310, day 39 310–335, day 40 335–345). *Retires* is
when no later content asks for it. Kinds: **core** (held to the end), **verb** (one figure's; retires when the
household is whole), **mode** (a household's special case), **finale**, **shown** (seen, never required), **feel**.

| id | Rule (as the player would say it) | Taught (min, where) | Retires | Kind |
|---|---|---|---|---|
| R01 | a match strikes a flame at the sky's hour | 3, P1 | — | core |
| R02 | a pool lays its hour on the things of the place | 5, P2 the cat's supper | — | core |
| R37 | the lantern's breath: hold, then let go (gesture taught, used on day 39) | 6, P2 | — | core |
| R04 | Lokum: settled = big pool, walking = small, carried = none | 8, P1–P2 | — | core |
| R03 | the younger flame gives | 10, P3 | — | core |
| R05 | the pole: sweep to take or give, cap to put out | 14, P bench | — | core |
| R06 | iron: plant, vault, socket, one breath; the lower line always goes on | 18, Son Tur | — | core |
| R08 | the sky turns only when she is still; the survey ghost | 30, the plane tree | — | core |
| R09 | the tooth: the sky cannot cross sunrise | 31, the plane tree | 343 (the clock runs) | core |
| R07 | the glass colour is the hour's family; two sides of the day | 33, first dusk | — | core |
| R36 | a flame near the sky's own hour does nothing (quiet) | 33, the lantern vanishes at 18:44 | — | **shown** (never required) |
| R10 | evening fire on the pole is what they reach for; the hood shuts | 45, bakery roof | — | core |
| R11 | hunger: a roof line goes dark in one gulp | 45 | 100 | verb |
| R19 | morning light is a wall to them | 47 | — | core |
| R12 | **the right hour is the hand on their numeral (the cell)** | 48, the stud of 4 | — | core (grain) |
| R39 | a wrong hour fills its cloth (no harm) | 50 | — | **feel** |
| R13 | the lift; it stands unveiled four seconds | 52, chimney ring | — | core |
| R14 | calmed in a pool of its hour or a held socket | 53 | — | core |
| R15 | rooms stop hour-light | 62, kneading room | — | core |
| R16 | kept light holds still the things that count time | 63, Ekşi Maya | 100 | mode |
| R17 | the nearer flame wins (two hours in one room) | 66 | — | core |
| R18 | a calmed figure follows a moving flame of its hour | 80, outside stair | — | core |
| R20 | the seam, the reunion, the hands' act | 88 | — | core |
| R21 | the turning windows (tan, gurup) | 90 | — | core |
| R22 | öbür yarı: the same numeral on the other lap | 104, the VIII lamp | — | core |
| R23 | wrap | 110 | 160 | verb |
| R24 | the sleepwalker (midnight) | 122 | 160 (Saniye's at eight) | mode |
| R25 | drape | 124 | 265 | verb |
| R26 | lamps keep burning overnight: plan a day ahead | 140 | — | core |
| R27 | **the near miss: right colour, wrong hour** | 150, the ambush at 07:00 | — | core (grain) |
| R28 | patrol caps the pole within 3 m | 170 | 205 | verb |
| R29 | noon: an evening pool lets a sleeper's shadow walk inside it; a carried lantern counts only on the ground | 185 | 205 | mode |
| R30 | whole houses' lamps let the night pass, and pin it | 198, the longest lead | — | core |
| R31 | a quarter metre decides which flame is nearer (the margin as a lock) | 212, Beyaz | — | core |
| R32 | routines, not light, wall people: change a neighbour's hour to shut a way | 240, Dolambaç | 295 | mode |
| R33 | speed | 248 | 265 | verb |
| R34 | forks: a calmed figure takes its own way unless morning light walls it | 250 | 265 | mode |
| R35 | some figures cannot be lifted by any flame | 285, the bus stop at 05:17 | — | core |
| R40 | electric light carries no hour | 296, the outage, as the lights die | — | **shown** (true all game; never counted in the load) |
| R38 | the winding drives the dawn | 337, the clock room | — | finale (**signed exception**) |

## 2. The curve and its checks (`rule_load.py`, 2026-11-28)

![rule load](../../previews/design/rule_load.png)

- **Peak: 29 active rules at 4:15** (Ramazan, both of its verbs live); **26 at the end**. Hour by hour, new rules:
  16, 8, 5, 3, 4, 1. The only rule after hour five is R38 (the winding), signed with the finale (DIRECTOR_NOTES 14.3).
- **A cap on rules held at once (closing pass; the launch reviewer's complaint was load at once, not new rules):**
  **≤ 20 reasoning rules** active at any minute, counting kinds core, verb and mode, **leaving out the hand's verbs**
  (R05 the pole, R06 the iron, R37 the breath: learned by doing) and **counting once** the pairs a player says as one
  rule, which the game must then teach and name as one: **F_LIFT** R13 + R14 + R18 (the right hour lifts it, its pool
  calms it, its moving flame leads it), **F_CELL** R12 + R27 (the hand on their numeral; one hour off, it almost lifts),
  **F_LAPS** R07 + R22 (the glass says which half; the same numeral waits on the other lap), **F_WANT** R10 + R19 (they
  reach for evening fire and stop at morning light), **F_NEAREST** R17 + R31 (the nearer flame wins, by a quarter metre
  if need be). The green step line on the curve: **peak 20 at 4:15, exactly at the cap**, in the worst Ramazan order
  (both households' verbs live); 16–18 elsewhere. `rule_load.py` fails above 20 (planted case caught). **What this
  does not do:** merging changes what is held, not what is taught; only one real rule is cut (below). Whether players do
  hold each pair as one is a slice-playtest question (the launch reviewer's "seven colours, two laps…").
- **Hour one teaches 16 (warned):** most are the hands' verbs (match, sweep, plant, vault) learned by doing in P and Son
  Tur, which D38 ("one new idea per teaching space") already spaces out; the *reasoning* rules in hour one are six
  (R02, R03, R07, R12, R19, R10). The slice playtest measures whether hour one is too dense (the owner's "again?").
- **Load falls after Ramazan on purpose:** verbs retire as households heal, so the last hour holds core rules only,
  and the finale asks for one held input. This is the shape the critic asked for ("which of them mattered").
- A cap that holds by validator: no rule may be taught after minute 300 without a `signed_exception` field (the
  planted case is caught by `run_all.py --self-test`). R40 (shown, never counted) is now taught at 296, as the lights
  die, not on the edge.

**Cut list (rules that do not pay for their load):**
1. **R18.3's "+1.0 m reach until the sky turns"**: cut (proposal P-E3, EVENINGS §5). It contradicts A11.8 (kept by
   DIRECTOR_NOTES 14.5) and adds a timer-like state to hold. The wrong hour **fills the cloth**, nothing else (R39, feel).
2. **R36 quiet pools**: keep in the engine, never require in a solve (ledger check: no morning lists it). It is seen
   once (the lantern vanishing at 18:44) and works silently as Nebahat's hidden gate.
3. **R29 the noon shadow** pays once at six (Hayri). AD-39 decides; if one of noon/midnight must go, cut **noon**
   (it also carries SAATLI 4.6's "day needs shade" risk) and keep the sleepwalker (Cevdet, and Saniye at eight).
   Hayri's morning then keeps the kiosk at midnight and replaces the escort with his shadow seen *standing* in the
   kiosk's kept midnight (no walk). Not recommended unless AD-39's engine test fails.
4. **R32 / R34** (İsmail only): kept; they retire with him and are the Ramazan act's distinct thinking.

## 3. The grain memo: is a figure's right hour a band or a numeral?

**The question (AD-10).** ACTION A11.1 (signed) said *band*; entry A and SAATLI R16.3 (signed, with "fallback if risk
test 2 fails: band") say *the numeral cell* [M(N), M(N)+45 min). This memo recommends, the blind round tests, the
director decides, and the decision goes to the hour-band-access package (gap plan row 25, DX3).

**Recommendation: the numeral cell (keep SAATLI R16.3).** Reasons, with numbers:
1. **Under the band, seven of twelve households have the same answer.** Morning hours fall in three bands only:
   lavender (4 and Lale's 5), rose (6, 7, 8), white-gold (9, 10, 11, 12, 1, 2, 3). Among the core five figures, Hayri,
   Meliha and İsmail all need "white-gold". The evening question *which hour do I carry?* collapses to a three-way
   guess, and the reviewer's "I set the right lamp by elimination" is the predictable result.
2. **Deduction needs an answer worth deducing** (G-6, AD-37). The clues in DEDUCTION.md point at an hour; under the
   band any morning sighting would do.
3. **The stake survives** (EVENINGS §5): only a flame of that cell relights the right hour, so losing the fire costs a
   real walk; under the band, any lamp of the same colour would do from Act II on.
4. **BLIND_ROUND1 forbids reading same-half hours by light colour (0/5).** The numeral is never read from light: it is
   read from **a position on a dial** and from **a number of light on a wall**. The band (colour) keeps one job, the one
   strangers could do: telling the two sides of the day apart (5/5 night in day).
The cost: +2 rules (R12 cell, R27 near miss; R22 öbür yarı is a convenience) and a readout that must work.

**The judge kit's numbers on the glass colours** (`python -m judge ux bands`, run 2026-11-28): the three morning
bands are far apart as colours (ΔE00 lavender–rose 24.3, lavender–white-gold 49.5, rose–white-gold 38.7 for normal
vision; the closest, rose–white-gold, is 16.2 for deutan), so the band grain's weakness is **not** legibility but the
answer collapsing to three. The kit **fails U-5 on the side of the day**: the closest cross-side pair is lavender
(before dawn) against blue (blue hour), ΔE00 12.8 normal, **4.5 protan**, 7.2 deutan (threshold 15 [P]). Under the
numeral grain the glass colour carries exactly that job (which lap), so this failure is the hour-band-access
package's first fix, before or with the grain decision; the rim glyph's position does not depend on it.

**What the picture and the carried-hour readout must then show (the spec handed to hour-band-access):**
- **At the door, diegetic:** after civil dusk Sabri's door lamp crown throws its numeral (Roman, in spots of light a
  metre across) on the wall above the door (R16.1). By day the pierced crown is readable within 2 m.
- **On the pole, in motion:** only the glass colour (the band): side of the day at a glance. No number while running
  (QUALITY_BAR §0b: no HUD unless opted in).
- **At rest (astrolabe raised, A13):** twelve brass studs on the rim, no digits; the glyph of the flame the pole carries
  sits **by its stud**, in its glass colour; the soft detent five minutes past each stud (R16.3). That is the
  carried-hour readout: a hand position, not a numeral.
- **On a wrong try:** right band, wrong cell = the near miss (cloth to the shoulders, head to the pole, falls back);
  wrong band = the cloth fills (R39). Two different answers, so the player learns which half of the reading was wrong.
- **Accessibility (DX3, opt-in):** a numeral ring on the astrolabe; hour marks on every glass (row 25's own scope); the
  colour-blind palette must keep the two sides apart first (`judge ux bands` already measures ΔE00 between bands).
- **If the blind round fails the numeral** and passes the band: the band becomes the rule (SAATLI's own fallback),
  R12 and R27 leave the list, DEDUCTION's clues are re-pointed to bands, and EVENINGS §5's stake needs authored
  pressure in every act.

**The blind test (round `grain`, `/tmp/q7_qbfavg`):** twelve plain pictures of a door at night and a carried pole
lantern (no names, no game look). 1–6: the door's need shown as a coloured sign, the carried light by its glass
(band grain; three of six mismatches are same-half colour pairs). 7–12: the door's need as a Roman numeral of light,
the carried light by its glass plus a brass ring with the glyph at its hour (numeral grain; mismatches are one hour
off in the same band, an hour on the other lap, and the right numeral on the wrong lap). The answer key is in
`previews/design/blind/grain_KEY.json`, never in the viewers' folder. **Pass rule, before any answer:** a grain passes
when ≥ 4 of 5 viewers judge ≥ 5 of its 6 pictures right. **Decision rule:** numeral passes → numeral (as signed);
only band passes → band (fallback); both pass → numeral (reasons 1–3); neither → numeral stays, the readout is made
larger and re-tested before the slice. The order (band first) favours the numeral set slightly (practice); reported.

**Result (answers verbatim in `previews/design/blind/round1/grain.json`, scored by script in `SCORES.md`):** **band
5/5, numeral 5/5, every viewer 12 of 12.** The decision rule gives **numeral**, but **the test did not discriminate**:
it showed both readings are possible, not that one is better. The band half was also easier than the game would make
it (a saturated sign against the glass, not BLIND_ROUND1's failure of reading an hour off light in a lit scene). So the
recommendation rests on reasons 1–4, not on this round. What it did measure, all five viewers in their own words:
the numeral costs confidence (3–4 against 5), and the one-hour-off pictures (8, 10) were the hard ones because "the
dial has no numbers, only dots, so the hours must be counted from 12", it is small (~140 px at 960×540), and "the
lantern icon covers the tip of the hand". **A test where the grains differ** (one morning shown twice, a band answer
and a cell answer, strangers pick the lamp from the morning alone) is possible on paper; I recommend it only if the
director wants the decision to rest on a test (requests.md D-1).

## 4. For the hour-band-access package (DX3), once the director signs

1. The rim's twelve studs and the glyph-by-its-stud are the carried-hour readout; nothing numeric on screen by default.
2. Hour marks on the glass must not contradict the stud (a mark is a band mark, never an hour number).
3. The opt-in numeral ring writes Roman numerals, matching the crowns.
4. Test: `judge ux bands` (the band matrix) plus this memo's twelve pictures re-run with the real astrolabe art.
5. **Measured in the grain round (requests.md RQ-16):** the glyph sits **beside** its stud, never over it; one long mark
   at XII so hours are counted from a fixed top; a minimum dial size at 1080p, set by `judge ux`; a cleaner X in the
   crown's dotted numerals (3/5 "blobby"); add amber against pale gold to `ux bands` (4/5 flagged it close).
