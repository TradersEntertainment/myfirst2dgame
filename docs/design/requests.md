# İstekler · Requests to the core team and the director (from the play content books)

*Package `play-content-books`, 2026-11-28. Answers the items `core2__integration-fix.md` ("For the designers of the
town") and DIRECTOR_NOTES §13 left to this package: the fields `day` and `side`, per-side initial states, the town's
persistence between days, P2 under the kindness rules, the F1 lamp reach, the unit of play. Each item is the
**smallest format addition**; none edits core files here. They become a core milestone after the director signs.*

> **Türkçe özet.** Çekirdeğin sorduğu altı soruya cevap: (1) **Oyunun birimi bir tarihli gündür**: bir oturum = bir
> gün (sabah ve akşam aynı sokakta), karyolada kaydedilir; altı hanede yaklaşık on beş oturum, her biri 10–45 dakika.
> (2) `day` ve `side` yerleşik değişkenler olsun; durumlar `by_side` ile iki yan için ayrı yazılsın. (3) Kasabanın
> kalıcılığı SAATLI R21 tablosunun veri hâlidir (`town` kaydı). (4) P2 ("Kedinin Akşam Yemeği") için önerilen
> `availability` kapısı **kabul edilsin ve genelleştirilsin**: Saatli'nin bütün sabah mandalları bir insanın yerel
> saatini okur; kapısız hiçbiri geçmez. (5) F1 (Feride'nin fenerleri) elle değil sırıkla, 2,2 m'deki ağızdan yakılır;
> el için 2,6 m sınırı kalır. (6) Ek olarak: eşik noktası göğüs yüksekliğinde sınansın; İsmail'in dikişi imzalı
> ölçülerle oluşmuyor (düzeltme önerisi SEAMS.md'de); kişinin "bölüm başına çapa" kuralına öncelik yazılsın.

## RQ-1 · The unit of play is one dated day (director: decide; core: `day`)

- **Decision proposed (D-0):** one sitting = one played date: its morning and its evening on the same street, ending
  on the cot (K12). The game saves only at the cot and at the start of a date. P (7 Oct, 05:17) and the finale (14 Nov)
  are their own sittings. At six households: ≈ 15 sittings of 10–45 minutes (7, 8, 9, 10, 12, 13, 14 Oct; two Ramazan
  dates or more; the clock-change night; 31 Oct; 4 Nov; 13 Nov; 14 Nov). Dates holding nothing pass in one sleep.
- **Core:** a built-in `day` (the canon's day number) with `t = day·24 + hour` in loop mode; it advances only by a
  `sleep` action at the cot when the date's story latch is set (K12), never by turning the sky (the sky ring stays 24 h,
  R19). Turning back never lowers it. (The core review's proposal "advances when the sky is turned forward past
  `time.day_boundary`" is **declined**: in Saatli the date moves only by sleep.)

## RQ-2 · `side`, and per-side initial states

- A built-in `side`: 0 when the sky is in bands 1–3, 1 in bands 0 and 4–6 (MECHANIC R7.5), with trigger conditions
  `entered(side, 0|1)` (dawn change and dusk change: `LALE.md` §2.23).
- `"initial": {"by_side": {"0": …, "1": …}}` per prop, flame and var (IX2): the iron "dressed shut" by morning, open by
  evening (SAATLI §1).
- `"reset_on": "morning_side" | "evening_side" | "sleep"` on vars and on tactical state: **drape cloths reset on
  `morning_side`** (R18.1); feeding state (if P-E3 is not signed) resets on any turn.

## RQ-3 · The town's persistence (R21 as data)

A `town` id on chapters and a save block `town` restored into any chapter of that id:
`flames: {id: {hour, serial, lit}}` · `latches` · `doors: {id: {state, by: routine|tactical}}` (routine-opened doors
persist; tactical doors persist except one authored trace per uncalmed figure, fenced by V32) · `items: {id: place}` ·
`calmed: {figure: {x, y, facing}}` (a calmed figure stays where she left it, A14.4) · `whole: [household]` · `on_wake`
actions run at `sleep` (an unwhole household pinches its own door lamp; whole households relight at their hours).
Never stored: a count of anything shown to the player.

## RQ-4 · P2 and every routine latch: accept the `availability` gate, generalised (director + core)

The core review found P2 (*the cat's supper*: the cat leaves the key when an evening pool sends her to supper) not
expressible because V2/V11 forbid progress that reads a `clock:here` state. **Every Saatli morning latch is the same
shape**: `rahmi_morning` needs Rahmi at the trough by his local hour; `cevdet_morning` needs his sleepwalker at the
counter; `ismail_morning` needs his descent to choose the street. So P2 is not an exception to redesign away; it is the
pattern. **Proposed:** an interactable or trigger key `"gate": "availability"` whose condition may read a
`clock:here` state of an actor **after its 0.5 s dwell (R6.5)**; it latches at once (R6.8); V2/V11 exempt it; it may
set no var except through a latched solution trigger; and the chapter's `.sol` must reach it (the proof replaces V2's
static guarantee). Trace integrator `rate`, `in_zone`, `at`, `dist`, `pos_x/y` of `clock:here` actors as local-hour
reads unless under such a gate (the core's V2-leak item).

## RQ-5 · The F1 lamp reach

F1 in Saatli is Feride's five lamps (SAATLI §3, HOUSEHOLDS §7). They hang at his five brackets round the square with
ports at **2.2 m** (the street-lamp convention) and are lit by the **pole's sweep** at the port, never by hand: the
hand's 2.6 m cap stays. Data: `flame.lit_by: ["pole"]` on those lamps, so the focus rule offers no hand interaction;
the old F1 entry can leave "UNDER REDESIGN".

## RQ-6 · Two conventions the reunion needs written (lead designer; core)

(a) **The threshold anchor is tested at chest height** (ground + 1.2 m, as R3.4 says of people). With it every core
seam holds; at the ground, the fixed İsmail seam misses by 2 cm (SEAMS §2).
(b) **Per-entry anchors need a precedence.** Hayri at tan: the entry read at the tower bench (Lokum's kept 12:00 →
*asleep upright*) and the entry read at the kiosk (the sky's 07:00 → *sweep*) are both valid. Proposed: an entry whose
anchor is held by a non-quiet pool beats an entry read from the sky; ties by authored order.

## RQ-7 · İsmail's seam (lead designer, HOUSEHOLDS data; director D-7)

As signed the two pools miss by 0.23 m (5.23 m apart, reaches 2.5 + 2.5) and a vertical seam can never lie within
1.0 m of a top-landing threshold. Fix (passes `seam_check.py`): landing-lamp port (44.4, 6.9); threshold anchor at
the half-landing (44.0, 3.4); his crate-mending two steps above it.

## RQ-8 · Ledger, clue and seam blocks in chapter data (core: loader ignores them; pipeline reads them)

Top-level optional lists in a chapter: `ledger` (rows with the fields of `previews/design/puzzle_ledger.json`),
`clues` (`{household, cell, items:[{id, kind, what, met, distance_m, journal_tr, journal_en}]}`), `seam_table` (the
SEAMS row). `pipeline/design/ledger.py` already prefers chapter `ledger` rows over the design file.

## RQ-9 · st_sim parity for the town (core, M3b and after)

The solves this package cannot run: karaltı (R12.4, R16.5, R17, R18), seams and reunions (R20), `day`/`side`, the
tooth (R19). Per reunion one `.sol` (rahmi, cevdet, hayri, meliha, ismail, nebahat, the finale), per morning one
(`rahmi_morning` … `feride_lamps`, `four_hours`), each ending with `expect whole(<id>)` and a comment naming its SEAMS
row. New tokens: `lift <figure>`, `lead_to <threshold>`, `turn_to_tooth`, `turn_back_to <hh:mm>`, `act`, `sleep`.
And `--deadtime` (AD-07): seconds by category per household.

## RQ-10 · Validator: the deduction rule

ERROR when a household's figure (or seam) has fewer than two `clues`, or only `crown_numeral` clues, or a clue whose
notebook entry is not reachable before the household's first evening.

## RQ-11 · Telemetry (DX14)

Per household: distinct cells (bands under the fallback) swept over its figure before the calming; flag at ≥ 4.

## RQ-12 · Dark figures walk from 31 Oct (director P-E1; karaltı team; core data)

`walks_from: "2004-10-31"` on the dark households' figures; `lift_response: "near_miss"` (no calming: nothing of their
morning is learned). Shared rig, base reach (A11.5), no verb.

## RQ-13 · The outage evening (director; AD-35's owners)

`electric_off` on 4 Nov (day 30) from ≈ 17:40 (timed between the akşam and yatsı ezans by the ezan-calendar package,
V33); a test that no non-flame light enters any pool computation (AD-35's own deliverable).

## RQ-14 · Small corrections found on the way (lead designer)

- HOUSEHOLDS §4 Rahmi: "taught after sunset (≈ 18:40–18:55 …)": 18:40 is **before** the 18:44 sunset of 7 Oct; the
  first lift must start at ≥ 18:45 (V34). `evenings_check.py` checks 18:45.
- STORY_V3 3.4 places the hunger's first gulp "≈ 18:40": same fix.

## Decisions for the director (each with the recommendation)

| # | Decision | Recommendation |
|---|---|---|
| D-0 | the unit of play (RQ-1) | one dated day per sitting |
| D-1 | the grain of the right hour | numeral cell (RULE_LOAD §3), pending the blind round |
| D-2 | P-E1 dark households walk from 31 Oct | yes (the last third's play at six) |
| D-3 | E12 the outage evening on 4 Nov | yes |
| D-4 | P-E2 the girl can be held by morning light, fenced on 14 Nov | yes, unannounced |
| D-5 | P-E3 cut the wrong hour's +1.0 m reach | yes (A11.8 stands) |
| D-6 | AD-39: keep both noon and midnight at six | yes; if one must go, noon |
| D-7 | İsmail's seam fix (RQ-7) | yes |
| D-8 | RQ-4 the generalised availability gate | yes (no Saatli morning latches without it) |
