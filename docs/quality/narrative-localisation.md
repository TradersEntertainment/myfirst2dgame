# Anlatı ve yerelleştirme — çıta, denetim, iş paketleri / Narrative & localisation — bar, audit, packages

*Narrative director's audit, 2026-11-27 (night). Scope: the telling — structure, beats, cost, ending; the notebook
as the only voice; environmental storytelling as a system; names, region and year; death, mourning, faith and
the call to prayer; sensitivity; onboarding without exposition; titles and cards; both languages everywhere and
Turkish typography; glossary, style guide, credits, content notes; how story is tested before it is built.*
Written for the synthesis of `docs/QUALITY_BAR.md` / `docs/quality/GAP_PLAN.md`. Marks: **[S]** sourced (§5),
**[D]** my deduction, **[P]** a starting number to test.

> **Sahibi için (Türkçe özet).** Hikâyenin kemiği güçlü: defterin sesi (kuru, kesin, "…, dedim."), on iki hane,
> kırk günlük yas takvimi, gerçek 2004 Saatli'si. Eksik olan, hikâyeyi *bitmiş bir oyun* yapan sistemler:
> (1) tek bir **süreklilik kanunu** yok — tarih, saat, yaş, bilet saati belgeler arasında çelişiyor (KF1'in göğü
> 2026 yılının göğü, oyun 2004'te geçiyor); (2) Saatli için on iki "ürperti" yazılmış, ama yönerge bölüm başına
> bir tane diyor — aynı kalıp dokuz kez tekrarlanırsa üçüncüsünde oyuncu kalıbı görür; (3) **sırlar** 190 piksellik
> bir kahramanın kamerasından okunamayacak kadar küçük ve onlara "bakma" yolu yok; (4) altyazı dışında **ses
> altyazısı** yok — işitme engelli bir oyuncu bütün ürpertileri kaçırır, İngilizce oyuncu dedenin adını hiç duymaz;
> (5) sözlük, üslup kılavuzu, ezan ve cenaze için saygı kuralları, duyarlılık okuması, içerik notları, jenerik,
> mağaza metni ve hikâyeyi inşa etmeden önce okurlara deneme yöntemi **hiç yok**. Aşağıda her biri, bu gece
> başlayabilecek bir iş paketi olarak yazıldı. Sizin kararınız gereken tek şeyler: ses oyuncusu (insan mı,
> yapay zekâ mı — para) ve Saatli'nin "tek kasaba" olması (zaten önerildi).

---

## 0. What I read and looked at; what I could not check

Read: `HANDOFF.md` (§2b–2d), `DIRECTION_V2.md`, `DIRECTOR_NOTES.md` §1–12, `PREMISE_V3.md`, `NOTEBOOK.md`,
`chapters/P_saatli.md` (opening, title, murmurs), `saatli/entry_A-dial.md` (the only Saatli design on disk tonight,
474 lines, still being written: §1–3 and the thirteenth door; no §4–§5 ending text yet), `saatli/research_the-real-
town.md` (calendar, funeral, faith, "never do" list, neighbours), `story2__editor.md`, `character/LALE.md` (props),
`core2__m4-ui-loc-save.md`, `Data/loc/tr.json` + `en.json`, `Data/audio.json`, `previz/kf1/PASSES.md`,
`LOOK_FRAME_BRIEF.md` (secrets row), and the sibling audits `docs/quality/audio.md`, `art-environment.md`,
`camera-cinematics.md` (to avoid double packages; where they own a thing I point to them).
Looked at: `previews/ui/_contact_sheet.jpg` (35 UI scenarios), `previews/ui/notebook_P_open_tr_voice_en.png`
(full size), `previews/kf1/pass_11_B.jpg` (newest B).
Could not check: the Saatli synthesis (`SAATLI.md`, `HOUSEHOLDS`, `STORY_V3`), which the running workflow
wf_504302fe has not written yet — so the ending, the act structure and the final twelve are judged from entry A
only; any audio (nobody has listened; I cannot); the real engine's text rendering (only previz PNGs); whether
"Saatli" collides with a real place name (not searched, by rule; P1 does it offline); the bekçi-hiring and
muvakkithane-closure dates (flagged to P8, not verified).

## 1. The bar (testable statements)

A reviewer can answer each with pass or fail. "Line" = one voiced notebook line. "Reunion" = one household's seam.

**A. Structure, beats, cost, ending**
- N1. The one-town story has a written **beat board**: every act (the four mourning states *üçü, yedisi, Ramazan,
  kırkı*) lists its households, its one shiver, Lale's beat, and the state of her own split, on one page.
- N2. **Shivers are rationed**: at most one per act plus two in the finale (≤ 6 in the game) [DIRECTION §2b.5];
  every other reunion ends on a *detail*, not a shiver. Counted on the beat board.
- N3. **No two reunions share a cost of the same shape** ("whole, he now knows X" may appear at most twice);
  the cost column of the beat board has ≥ 8 distinct kinds (a thing given up, a thing learned, a relation changed,
  a public act, a loss for Lale, a refusal…).
- N4. **Tonal relief is scheduled**: ≥ 2 reunions are warm or funny in outcome, ≥ 1 is refused or fails and stays
  so, and no act has three bereavement stories in a row. (Twelve griefs in nine hours numb, they do not move.)
- N5. **Lale's right to intervene is questioned on screen at least once** (a household that does not want to be
  whole; her own hesitation) — an adult story does not treat making people face pain as plainly good.
- N6. **The ending is a renunciation she performs**, not a rescue done to her: the last input of the game is hers
  (put out / wind), and the town's help, if any, comes before it, not instead of it.
- N7. Every shiver passes the **"what did it cost?" read**: ≥ 4 of 5 blind readers of its beat strip name the cost
  in their own words without having been told it (P5, P6).
- N8. The first line and the last line are fixed and paid: *"Dedem kasabanın saatini kurardı." / "Bu sabah ben
  kurdum."*, and every setup line of the notebook is paid somewhere (a setup/payoff table with zero orphans).

**B. The notebook — the only voice**
- N9. **Budget** [P]: grandfather's pages ≤ 6 lines each, ≤ 12 words per line (TR); Lale ≤ 1 line per reunion,
  ≤ 10 words; total voiced ≤ 110 lines, ≤ 12 minutes of voice in a 9-hour game. Measured by the meter (P4).
- N10. **One refrain, one break**: every debt page ends on *"…, dedim."* except exactly the pages designed not to,
  and the refrain tracker proves it.
- N11. **No line explains a feeling, names a theme, or states the rule twice.** Lint list (P4): *hüzün, yas, özlem,
  ruh, kayıp, sevgi, keşke* and *grief, loss, soul, love, miss, wish* never in a voiced line unless signed.
- N12. **The English is written, not translated**: a native English literary editor signs each page; it keeps
  the Turkish line count and the refrain, and reads aloud in the time of the Turkish voice ±25 %.
- N13. **His hand is his generation's**: born 1922, schooled after the 1928 alphabet: circumflex where his
  generation wrote it (*hâlâ, kâğıt, lâzım*), time as *18.47*, ledger words of a craftsman; Lale's hand has none of
  these. A style-guide table lists every such marker.
- N14. **Every Turkish line is read aloud by a native Aegean speaker over 60** before recording, and marked
  natural / stiff / wrong (NOTEBOOK's own rule, made a gate).

**C. Environmental storytelling as a system**
- N15. Every household has its **three layers** (passer-by, looker, secret) written by narrative and **placed** in
  the scene ledger (art owns the ledger: `art-environment.md` A25); 100 % of written secrets have a position.
- N16. **Every secret is legible at play scale or has a way to be looked at**: either ≥ 24 px tall at 1080p from
  the default 21 m camera [P], or reachable by the linger insert (P7). A secret nobody can see does not exist.
- N17. **Secrets are never explained** and never rewarded with a counter, sound sting or achievement.
- N18. **Diegetic text is real Turkish of 2004 Aegean signage**, correct to TDK spelling, dotted/undotted i,
  period typefaces; English players get a gloss only for text that carries story (≤ 25 items), never a
  replaced texture.

**D. Names, region, year**
- N19. One **name registry** (people, places, shops, objects) with year of birth, region, and a plausibility note;
  every name in every document matches it; no name of a real living public figure; no two people share a first
  sound in the same act.
- N20. **Ages, dates, sun times, the moon and the calendar agree everywhere** (one canon file; a checker
  recomputes weekdays, Ramadan, the clock change of 31 Oct 2004, sunrise/sunset at 38.45° N, and every character's
  age in every year mentioned). Zero contradictions.

**E. Death, mourning, faith, the call to prayer**
- N21. The funeral customs shown (*sela, cenaze namazı, "helal olsun", taziye chairs, lokma, mevlit, üçü/yedisi/
  kırkı, kabir ziyareti on arife*) are each checked against the research digest and a native reviewer; none is
  shown wrongly or as spectacle.
- N22. **The ezan is a real recording by a real müezzin, licensed and credited, heard from a distance, never
  synthesised, never cut mid-phrase, never pitched, never a gameplay cue or reward, never under a strike combo.**
- N23. **No Qur'anic or Arabic-script text as decoration**; no prayer rug, grave or mosque threshold the player
  can step on, strike or jump from; the mosque is never a platform.
- N24. **Nobody's faith is mocked or explained to the player**; the imam, the müezzin, the women's mevlit are
  people of the town like the baker. Sensitivity readers (P8) sign this.
- N25. Illness, dementia, infant death, abandonment and emigration are each read by someone with lived or
  professional knowledge; the reading and its fixes are recorded.

**F. Onboarding the premise without exposition**
- N26. Without a word of explanation, after the first evening ≥ 4 of 5 first-time players say the karaltı is
  *part of a person* (not a monster, not a ghost); after the first reunion ≥ 4 of 5 say the two halves were *the
  same person*. (P13, tested on strips first, on play later.)
- N27. No tutorial text beyond button glyphs; every rule is shown first, by the town, before the player needs it.

**G. Titles, cards, interface copy**
- N28. Act titles, the title card and every menu string exist in both languages, in the game's register (no
  "Grandpa", no "Awesome", no exclamation marks), and are signed with the glossary.
- N29. **No string of the retired journey frame or toy look survives** in shipped data (journal tabs, lens names,
  sandbox captions) — a CI check lists zero.

**H. Two languages everywhere; Turkish typography**
- N30. **Key parity**: every key exists in `tr.json` and `en.json`; no concatenated sentences; every key has a
  context comment (where shown, max length, who speaks).
- N31. **Turkish typography lint passes**: curly quotes “ ” and ‘ ’, the ellipsis character, apostrophe rules for
  proper names (*Lale'nin*, *Saatli'de*) per TDK [S], İ/ı casing by table (in hand), *05.17* time, decimal comma,
  no straight quotes, no double spaces, no English punctuation habits.
- N32. **Every shipped font covers ÇĞİÖŞÜ çğıöşü âîû and “ ” ‘ ’ …** with designed glyphs (no fallback boxes,
  no fake composed accents), proven by a glyph sheet per font.
- N33. English text fits every panel that Turkish fits (and the reverse), at the largest subtitle size.

**I. Subtitles and captions**
- N34. Subtitles on by default; ≥ 46 px at 1080p, size option, optional box at ≥ 4.5:1, ≤ 2 lines of ≤ 42
  characters, speaker named on change [S: XAG 104, Hamilton; `audio.md` V3 sets the same].
- N35. **Story-carrying sounds are captioned as writing** when captions are on (both languages): every shiver
  sound, every overheard line that carries story (Nebahat's *"Sabri Efendi, çayın soğuyor"* first), every
  off-screen event the player must notice. Murmurs stay uncaptioned by default; the option shows them.
- N36. The notebook page in a hand font has a **print-text option** that shows the same page in the book serif.

**J. Glossary, style guide**
- N37. A bilingual **glossary** (≥ 80 terms: honorifics, crafts, mourning words, times of day, mechanic terms,
  objects) with gloss, register, "never say", and a decision on each Turkish word kept in English.
- N38. A **style guide** per language (register, address, numbers, time, quotes, italics policy, names in
  English, what is never said) that a new writer agent can follow and that the lint enforces.

**K. Credits, content notes, store**
- N39. **Content notes** exist, are accurate and calm, in both languages: on the store page and as an opt-in
  screen before the first launch's title (never a pop-up mid-scene).
- N40. **Credits** name every human contributor and consultant with their role (voices, native readers,
  sensitivity readers, the müezzin recording, translators), and state the use of generative tools truthfully as
  store policy requires [S: Steam AI disclosure].
- N41. **Store text** (short, long, capsule tagline, feature list) exists in both languages, in the game's voice,
  says what kind of game it is in the first sentence, and contains no claim the game does not keep.

**L. Story tested before it is built**
- N42. Every reunion is read as a **beat strip** (stills + sound captions + timing) by blind readers before it is
  dressed in 3D; the protocol, the questions and the thresholds are written and the results kept.
- N43. One **table read** of the whole notebook in both languages by humans before recording, minuted.

## 2. Audit (tonight)

| # | Item | State | Evidence | Why it matters |
|---|---|---|---|---|
| 1 | Notebook voice (grandfather) | fine | `NOTEBOOK.md`: flat, exact, numbers before names; refrain "…, dedim." broken once (XII) | The best thing in the story; the bar for everything else |
| 2 | Notebook voice (Lale) | fine | NOTEBOOK: "Çocuğun nabzı yüz yirmiydi…", "Yabancılara akşamlarını vermiş." — a nurse's chart | Adult, unsentimental, hers |
| 3 | Notebook for one town | missing | NOTEBOOK is the journey frame (Kapadokya, Nil, Prag…); entry A re-homes debts to twelve wall clocks with tags but no page text exists | The only voice of the game has no text for the game being built |
| 4 | Line budget / meter | missing | no counts, no reading-time or subtitle-length check anywhere | "How many lines" is unanswerable; overruns found only in the booth |
| 5 | One-town structure | in progress | entry A only (4 entries announced); synthesis `STORY_V3` not on disk | Everything below depends on it |
| 6 | Shiver rationing | weak | entry A gives a shiver to V, VII, VIII, IX, X, XI, XII, I, III (9) vs DIRECTION §2b.5 "one per chapter" | Ninth "hush, then one sound" is a template, not a shiver |
| 7 | Variety of cost | weak | entry A costs: Rahmi "now knows he is afraid", Hüsnü "knows he wanted to leave", Hüseyin "knows he will die here alone", Yusuf "knows he chose to stay" | Same beat four times; the adult reader sees the machine |
| 8 | Tonal relief | weak | of 12 households 10 are bereavement / abandonment / illness; humour only in P's murmurs and "he hangs washing on the rebar" | Grief fatigue by act 2 |
| 9 | Lale's right to intervene | missing | no household refuses; no line or staging of her doubt | An adult audience asks it; the story is stronger for answering |
| 10 | Ending | in progress, under-scoped | PREMISE §6, entry A XIII: "the town does" lift her karaltı; ending text not written | Risk of rescue-ending, against DIRECTION §3 "renunciation, not rescue" |
| 11 | Canon / continuity | weak | P date: entry A 7 Oct 2004 vs KF1 sky rendered for **2026-10-05** (PASSES.md pass 11) vs DIRECTOR_NOTES §11 "late-October"; return bus: NOTEBOOK "Pazar 22.00" vs LALE.md hand "Paz 23.45 / 17"; P ending: P_saatli.md "she gets on the 05:30" vs entry A "the bus leaves without her"; DIRECTION still says Sadabad and İznik (editor fixed both elsewhere) | A game about exact time cannot be wrong about its own date; the moon phase in KF1 is the wrong moon |
| 12 | Calendar of mourning as structure | fine (idea) | entry A §1: üçü / yedisi / Ramazan / kırkı, Bayram on 14 Nov 2004 — checked by me: Ramadan 2004 began 15 Oct, Bayram 14 Nov, Oct 10 2004 a Sunday | Real, unexplained, culturally exact; keep |
| 13 | Environmental storytelling: content | fine (written) | entry A: three layers per household (sugar-free biscuits, "F." on the hem, 1987 calendar…) | Strong; needs placing and seeing |
| 14 | Secrets: legibility | missing | KF1 secret is a pencil "L" at y 1.05 on a jamb (`LOOK_FRAME_BRIEF`); Frame B had to be judged at 3840 because the aperture is ~12 px; no look/inspect verb (`tr.json` controls: move, jump, strike, interact, Lokum, astrolabe) | At 21 m with a 190 px heroine most secrets are sub-pixel |
| 15 | Secrets: system | missing (art owns ledger) | `art-environment.md` A25 "no data format, no checker"; no narrative owner named | Nobody writes, places and verifies them end to end |
| 16 | Onboarding of "İki Ruh" | missing | P teaches the light rule (P_saatli); nothing designs how a player learns that a karaltı is half of a person, without words | The premise fails silently if players read "monsters" |
| 17 | Overheard speech | weak | P_saatli "never subtitled"; Nebahat's line is "the only time his name is spoken" | English and deaf players never hear his name |
| 18 | Captions of story sounds | missing | every shiver is sound-led ("thirty glasses ring", "tissue unfolding", "a moped going away"); `audio.md` V3 notes a caption option, no text | Deaf players lose every shiver |
| 19 | Subtitles (dialogue) | in progress | M4: subtitles, speaker, sizes; `notebook_P_open_tr_voice_en.png` shows one clean line under the page, ~28 px at 1080p | Below 46 px; size option untested |
| 20 | Book in hand fonts | weak | M4 proposes Cedarville Cursive (a modern American school cursive) for a Turkish man born 1922; no print option | Wrong hand for his generation; hard to read for some players |
| 21 | Turkish casing & time | fine | M4: İ/ı by table, "SAATLİ", 05.17 / 05:17 | In hand; keep |
| 22 | Font glyph coverage | in progress | contact sheet renders ğ ş ı in the hand; â î û and “ ” … not shown | One missing glyph on screen reads as unfinished |
| 23 | Loc data | weak | `en.json`: "Grandpa's sketches", "Postcards", "Lenses", "Blue Hour", "The Test Garden"; `tr.json` "Mavi Saat" (decided "Yatsı"), "Kartpostallar", "Mercekler" | Journey and toy-look leftovers; register wrong in English |
| 24 | String context | missing | `tr.json` / `en.json` have no comments, no max lengths | Translators and agents guess |
| 25 | Diegetic text / signs | in progress | P_saatli: "Vefat nedeniyle kapalıdır", vefat ilanı; entry A: "CEVDET TURİZM"; `art-environment.md` plans a sign catalogue | Needs one bilingual list and a gloss policy |
| 26 | Names | fine, unregistered | Sabri Efendi, Nebahat, Rahmi, Selahattin & Gülten, Hüsnü & Saniye, Neriman, Hüseyin & Ayten, Müzeyyen, Yusuf, Fatma, İsmail, Haydar & Naciye, Sevim & Cevdet — true to an Aegean town of 2004 [D] | Good; no registry; "Usta" rule only for Sabri |
| 27 | Faith & funeral research | fine | `research_the-real-town.md`: sela, "Merhumu nasıl bilirdiniz?", lokma, mevlit, a "never do" list | Excellent base; not yet rules, not read by a native reviewer |
| 28 | Ezan policy | in progress | `audio.md` §1: "real recording, never AI"; entry A places öğle ezan at 12:58 (= true noon; the ezan follows noon by a few minutes [D]) | A wrong or synthetic ezan is the most offensive possible error to the home audience |
| 29 | Sensitivity reading | missing | no reader, no protocol; topics on disk: dementia (Saniye), infant death (Müzeyyen), diabetes (Rahmi), abandonment (Sevim), emigration (Hüseyin), women's places (Gülten) | Many women are defined by an absent man; a reader catches the pattern |
| 30 | The Aegean's other past | missing | an old hill town above the Aegean in 2004 almost certainly holds traces of 1923 and of Balkan migrants [D]; no document mentions it | The truest "secret for those who look"; also the easiest to get wrong |
| 31 | Glossary | missing | terms scattered: karaltı, seher, eşik, dikiş, öbür yarı, tek nefes, muvakkit, vakit names | Inconsistent English already ("seam", "threshold", "dusk-shape"?) |
| 32 | Style guide | missing | — | Each new agent writes in a new register |
| 33 | Act / chapter titles, cards | weak | UI previews: "KAPADOKYA", "KUZEY", "SAATLİ · Duran Saat" — journey frame | The one-town game has no titles |
| 34 | Title card | fine (staging) | P_saatli: "GÜNDÖNDÜ · SUNTURN" over the stopped face, letterboxed, no chime | Keep; needs both-language lock-up |
| 35 | Content notes | missing | — | Grief, infant death, dementia; adults choose; stores ask |
| 36 | Credits | missing | — | Consultants and voices must be credited; AI disclosure |
| 37 | Store text | missing | — | The first sentence anyone reads |
| 38 | Voice casting & script | in progress | `audio.md` V1, gap 18: no casting, ElevenLabs header broken; NOTEBOOK has fine direction notes | Without a cast voice the notebook is text on paper |
| 39 | Story testing method | missing | blind tests exist for pictures (`BLIND_ROUND1.md`), none for story | Beats are built in 3D before anyone knows they land |
| 40 | Tools to judge story without motion/sound | missing | strips exist for motion (`previews/character/motion/`), none for beats | Agents cannot hear a shiver; they can read a strip |

## 3. Work packages (ordered; first = start tonight)

### N-01 · `nar-canon` — One canon and a checker (impact 8, cost 2)
**Needs:** nothing. **Deliverables:** `docs/design/CANON.md` (Turkish summary first) and
`docs/design/canon.json` — every dated event (birth years, 1946–52, 1962, 1972, 1987, 1991, 1995, 1998, 2001,
2002, deaths), the days of P and of the four acts, each act's sky date and hour, every character's age, every
ticket and bus time, every sun/moon fact the text asserts; `pipeline/story/canon_check.py` that (a) recomputes
weekdays, Ramadan 2004 and Bayram, Turkey's clock change of 31 Oct 2004, sunrise/sunset and moon phase at
38.45° N with `pipeline/sky/` (or the KF1 `make_sky.py` until that exists), (b) greps every doc under
`docs/design`, `docs/chapters`, `previz/kf1/PASSES.md` and `Data/` for dates, times and ages and reports each that
disagrees with canon.
**Fix list it must surface (known tonight):** KF1 sky rendered for 2026-10-05 (must be the P morning in 2004);
return bus 22.00 vs 23.45; P ending (gets on the bus vs the bus leaves without her); Sadabad and İznik in
DIRECTION_V2; the 12:58 öğle ezan; the date of P vs "late-October".
**Done means:** the checker runs in < 30 s, prints zero contradictions after the fixes are proposed as a
patch list to each owner (the agent writes only its own files and the list); `make`-style exit code for CI.
**Owner would have said:** *"Oyun 2004'te geçiyorsa gök neden 2026'nın göğü?"*

### N-02 · `nar-meter` — The text meter and lint (impact 8, cost 2)
**Needs:** nothing (reads NOTEBOOK.md, loc JSON). **Deliverables:** `pipeline/story/textlint.py` +
`pipeline/story/rules.json` + tests. Measures per page and per act: lines, words/line, syllables (Turkish
syllable counter; vowels), estimated voice seconds (calibrated 2.6 syll/s for the old man [P], 3.4 for Lale),
subtitle split into ≤ 2 × 42 characters, refrain tracker ("…, dedim." where expected / absent where designed),
setup→payoff table (lines tagged in the source), banned words (N11) in both languages, glossary consistency
(after N-03), Turkish typography (N31: quotes, ellipsis, apostrophes for proper names, circumflex list, straight
quotes, double spaces, "05:17" in TR), loc key parity and missing context comments, retired-frame strings
(Kapadokya, Mercek, Kartpostal, Grandpa, Test Garden, Mavi Saat…).
Output: a one-page sheet `previews/story/meter_<date>.txt` and a PNG bar chart of voice minutes per act.
**Done means:** runs on tonight's files and reports at least the 9 loc leftovers named in audit #23; a mutation
self-test (insert a straight quote, a banned word, a missing key) catches 100 %.
**Owner would have said:** *"Kaç satır var, kaç dakika sürüyor, kim baktı?"*

### N-03 · `nar-glossary-style` — Glossary, style guide, name registry (impact 8, cost 3)
**Needs:** N-01 canon (names, years). **Deliverables:** `docs/design/GLOSSARY.md` (+ `glossary.json` for the lint):
≥ 80 terms — honorifics (*Efendi, Hanım, Bey, Usta, Öğretmen, Hoca*), crafts, the vakit names, mourning words,
mechanic words (karaltı, sabah ruhu, eşik, dikiş, seher, öbür yarı, tek nefes, söndürmek) with: Turkish, English
decision (kept / rendered / never shown), register, "never say". Decide the open words: is *karaltı* ever on
screen? (default: never in game text; only in store and credits); English for it (default: kept as *karaltı*
in store text, no italics). `docs/design/STYLE_GUIDE.md` in two halves (TR first): grandfather's hand (N13
markers: circumflex list, *18.47*, ledger verbs, no adjectives of feeling), Lale's hand (chart register, times,
no circumflex), UI copy (imperative, no exclamation, no "!"), English (written from meaning; honorifics kept;
Turkish words not italicised and never glossed in-line; British or American — pick one: default British, as
the bar documents are), numbers, quotes, what is never said (N11). `docs/design/NAMES.md`: every person, place,
shop, sign name with birth year, origin, a plausibility note; first-sound collisions per act listed.
**Done means:** N-02 lint loads `glossary.json` and passes on NOTEBOOK and loc; a fresh agent given only the
style guide rewrites two lines of a page and a native reviewer cannot tell which are new (2 of 2).
**Owner would have said:** *"Bir ajan 'Grandpa' yazmış, öbürü 'Grandfather'. Kim karar veriyor?"*

### N-04 · `nar-structure` — The one-town story read as a story (impact 10, cost 4)
**Needs:** the Saatli synthesis (`STORY_V3`, `HOUSEHOLDS`) from wf_504302fe; until then, entry A.
**Deliverables:** `docs/design/saatli/STORY_REVIEW.md`: a beat board (one table: act, household, tier, seam,
shiver or detail, cost kind, Lale's beat, her split's state, tone); the rationing proposal (≤ 6 shivers, N2) —
which reunions keep a shiver and which end on a detail; a cost map with ≥ 8 kinds (N3); the relief plan (N4: ≥ 2
warm or funny reunions, e.g. a reunion that ends a feud over a cuckoo clock in laughter; ≥ 1 refusal that stays
refused — default candidate: a household that sends Lale away and lights its lamp itself in act 4); Lale's
doubt staged once (N5) without a word; the ending checked against N6 with the exact last ten inputs listed;
the "setup / payoff" table for the notebook. Each proposal names the document and paragraph it would change.
**Done means:** the beat board fits on one A3 page (render `previews/story/beat_board.png`); counts meet
N2–N4; the director signs or rejects each proposal in the file; the synthesis owners fold accepted ones in.
**Owner would have said:** *"Dokuzuncu kavuşmada artık hiçbir şey hissetmiyorum."*

### N-05 · `nar-onboarding` — Teaching "İki Ruh" without a word (impact 9, cost 3)
**Needs:** N-04 draft; ACTION.md (signed); P_saatli. **Deliverables:** `docs/design/saatli/ONBOARDING.md`: the
first 45 minutes beat by beat, each with what the player must understand after it, how the town shows it (never
says it), and the fallback if they do not. Three comprehension targets: the light rule (P, exists); *a karaltı is
half of a person* (first evening: it walks its owner's route, wears its owner's cap, stops at its owner's window;
the lift shows the face; the morning soul is seen doing the same gesture first); *the two are one person* (the
first reunion, V: the cat, the step). One rule: the morning half is always met before its karaltı. Questions for
N-06 testing written as open prompts ("What was the figure?", never "Was it the baker's evening soul?").
**Done means:** a strip set of the first evening (N-07 format) passes N26 with AI readers (≥ 4/5), then with
5 humans before the slice is dressed; the document lists every word on screen in the first 45 minutes (target:
only button glyphs, the book's lines, signs).
**Owner would have said:** *"Oyuncular bunları canavar sanıyor."*

### N-06 · `nar-readers` — How story is tested before it is built (impact 9, cost 3)
**Needs:** N-02 (sheets), N-07 (strips). **Deliverables:** `docs/design/STORY_TESTS.md` (Turkish first): the
protocol in three rings — (1) **AI blind readers**: fresh agents given only a strip or a page, never the design,
asked open questions (what happened, to whom, what did it cost, what did you feel, what confused you), five per
item, answers stored verbatim in `previews/story/tests/<item>/`; (2) **human cold reads**: 5 Turkish (≥ 2 from the
Aegean, ≥ 2 over 60), 5 English native readers, recruited by the owner, paid, credited; (3) a **table read** of
the whole notebook in both languages (N43). Thresholds per question (N7, N26). A results template and a
"what we changed" log. Rules: readers never see the design text; a failed item goes back to design, not to
"explain it better".
**Done means:** the protocol has run once on the existing P strip and on the V reunion strip with ring 1, results
filed, and the owner has a one-paragraph Turkish request for ring 2 ready to send.
**Owner would have said:** *"Bunu yapmadan önce birine okuttunuz mu?"*

### N-07 · `nar-beatstrips` — Beat strips: judging a shiver without motion or sound (impact 8, cost 4)
**Needs:** the previz renderer (`pipeline/previz/`), the beat board (N-04). **Deliverables:**
`pipeline/story/beat_strip.py`: from a small JSON (shots: camera, hour, positions of people and lights, held time
in seconds, sound caption text, notebook line) renders 6–10 frames at game camera plus one close insert, lays them
on one sheet with a timeline bar (seconds), the sound line as captions ("[sessizlik 2 sn]", "[otuz bardak bir
kez çınlar]"), and the voiced line in both languages; greybox people allowed but labelled "kroki" in the corner,
never shown to the owner as the look. Sheets for P2 (second glass), V, IX, VII and the finale.
**Done means:** five sheets in `previews/story/strips/`, each readable at 1920 wide; a reader who has not read
the design can tell the order of events (N-06 ring 1 ≥ 4/5).
**Owner would have said:** *"Ürperti var diyorsunuz; nerede, göster."*

### N-08 · `nar-notebook-v3` — The book for one town (impact 10, cost 4)
**Needs:** N-03, N-04, N-01; the synthesis' final twelve. **Deliverables:** `docs/design/NOTEBOOK.md` rewritten for
Saatli (the journey version archived beside it): *Kule Saati* (kept), twelve household pages (Yer · Saat · Kim
heading; ≤ 6 lines; ledger foot *Aldığım · Söz · Arıza* as entry A proposes), *Akşamlar* (kept), Lale's line per
reunion, the thirteenth door's page (or its blank), the opening and closing lines; each page tagged for the
meter (setup/payoff ids). Keep what is the best writing of the project: the refrain, the XII break (re-homed or
kept as the northern page), *Akşamlar*. English written by a separate agent from the Turkish meaning, then
compared.
**Done means:** N-02 meter passes N9–N11, N13; N-06 ring 1 on every page; the native Aegean reader pass (N14)
is requested; the loc keys exist in `tr.json`/`en.json` with context comments; voice minutes ≤ 12.
**Owner would have said:** *"Defter hâlâ Kapadokya'dan bahsediyor."*

### N-09 · `nar-secrets` — Secrets that can be seen (impact 9, cost 4)
**Needs:** art's scene ledger (`art-environment.md` A25), camera's insert rules (`camera-cinematics.md`).
**Deliverables:** (1) the narrative half of the ledger: per household and per screen-width, the secret's text
("what it says", never shown), its object, its minimum legible size; (2) the **legibility rule** N16 with a
measuring script `pipeline/story/secret_px.py` (projects each secret's bounds through the game camera at 1080p
and reports its pixel height); (3) a design proposal, with camera and design owners, for the **linger insert**:
standing still within 1.5 m of an anchored secret for 1.5 s [P] brings a 2-second object insert with no text, no
sound sting (P already has one such insert at the lantern); budget ≤ 1 per screen-width; (4) a render of every
secret at play scale in `previews/story/secrets/` with pass/fail.
**Done means:** 100 % of written secrets have a position and pass N16 by size or by insert; KF1's two secrets
are measured and fixed in the brief; no secret is announced.
**Owner would have said:** *"Ayrıntılar varmış ama ben hiçbirini göremedim."*

### N-10 · `nar-faith-culture` — Mourning, faith, the ezan; sensitivity reading (impact 9, cost 3)
**Needs:** `research_the-real-town.md`, N-04. **Deliverables:** `docs/design/CULTURE_RULES.md` (TR first): binding
rules from the research's "never do" list made checkable (N21–N24): the ezan (real licensed recording, distance,
never cut, never synthesised, timing from the Diyanet method for 2004 with temkin, never under combat — no
evening set piece is scheduled across the akşam or yatsı ezan); sela; funeral prayer (women's place as it was,
shown without comment); mevlit; lokma; kabir ziyareti on arife; Ramadan (sahur drum, iftar quiet, nobody eats in
the street by day); no Arabic script as ornament; the mosque never a platform (list its collision volumes as
no-plant, no-strike). **The 1923 / Balkan layer**: one or two traces (a lintel inscription, a church turned
depot, a muhacir grandmother's word) proposed with a historian reader, without politics. **Sensitivity
reading**: a brief for paid readers (dementia caregiving, infant death, diabetes, abandonment, emigration,
women's roles across the twelve), questions, and a log of fixes. Fact checks: bekçi hiring after 1990s,
muvakkithane closure dates, tobacco law 2002, Kars–Aegean sunrise difference (≈ 64 min, consistent).
**Done means:** every rule has a test (a lint, a level check or a reviewer question); the reader brief is ready
for the owner to send; two native reviewers (one devout, one not) have read the rules, answers filed.
**Owner would have said:** *"Ezanı yapay zekâya mı okuttunuz?"* — the one sentence that must never be said.

### N-11 · `nar-captions` — Captions for the sounds that tell the story (impact 8, cost 2)
**Needs:** N-04 (which sounds lead each shiver), `audio.md` V3. **Deliverables:** `docs/design/CAPTIONS.md` and loc
keys: a caption policy (off by default; on: story sounds and overheard story lines only; bracketed, lower-case,
present tense, no adjectives of feeling: "[otuz bardak bir kez çınlıyor]" / "[thirty glasses ring once]");
the full caption list for P and the slice households; the **murmurs option** (Kapalı / Yalnız önemli olanlar /
Hepsi) with Nebahat's line as the first "important" one, English "Sabri Efendi, your tea's going cold."; the
data format addition for `st_audio` events to carry a caption key (a one-paragraph request to the core owner).
**Done means:** every sound named in a shiver has a caption key in both languages; the meter checks length;
a deaf-player blind read of one strip with captions only passes N7.
**Owner would have said:** *"İşitme engelli biri bu sahneden ne anlar?"*

### N-12 · `nar-loc-ui` — Both languages everywhere (impact 7, cost 3)
**Needs:** N-03. **Deliverables:** cleaned `tr.json`/`en.json` proposal (journey and toy strings removed or renamed:
"Grandpa's sketches" → "Grandfather's drawings", "Mavi Saat" → "Yatsı", journal tabs re-planned for one town),
a context-comment sidecar `loc/context.json` (where shown, max px, speaker, notes); a **glyph sheet** per font
(`previews/story/glyphs_<font>.png`: ÇĞİÖŞÜ çğıöşü âîû “ ” ‘ ’ … – — and the numerals) and a recommendation for
grandfather's hand (a script closer to the Turkish *eğik yazı* of the 1930s than an American school cursive;
OFL only); the **print-text** option for the book (N36) as a UI request; the diegetic text list (signs, notices,
labels, the vefat ilanı, tickets, the glucometer's number) with exact Turkish, typeface era and an English gloss
only for story-carrying items (N18), merged with art's sign catalogue; an overflow render of every UI panel in
both languages at the largest subtitle size.
**Done means:** N-02 reports zero parity, typography and retired-frame errors; glyph sheets show no fallback; the
overflow renders show no clipping (contact sheet in `previews/story/loc_overflow.jpg`).
**Owner would have said:** *"İngilizcesi neden 'Grandpa' diyor? Bu çocuk oyunu değil."*

### N-13 · `nar-titles` — Titles, cards and the words around the game (impact 6, cost 1)
**Needs:** N-04. **Deliverables:** act titles in both languages, proposed default from the mourning calendar:
*Üçü / The Third Day · Yedisi / The Seventh Day · Ramazan / Ramadan · Kırkı / The Fortieth Day*, each card with
the hour and nothing else; the title lock-up *GÜNDÖNDÜ · SUNTURN*; save-slot names (act + the hour of the sky, never
a percentage); pause, quit and language copy reviewed in register; the end card (no "THE END"; the clock's
chime and the date never shown). Rendered on the existing UI previewer, both languages.
**Done means:** a card sheet in `previews/story/cards.jpg`; glossary and meter pass; the director signs.
**Owner would have said:** *"Bölüm adları hâlâ ülke isimleri."*

### N-14 · `nar-voice-pack` — Recording script and casting pack (impact 8, cost 2)
**Needs:** N-08; the owner's decision on a human voice or a generated one (money). **Deliverables:**
`docs/design/VOICE_PACK.md`: the script in recording order with line ids, the pronunciation guide (names; the
northern names "nearly right" as NOTEBOOK asks), direction per page (NOTEBOOK's notes kept), three casting sides
(one page each, both voices), the take sheet, the timing table from N-02; a Turkish one-page note for the owner
with the two options and their costs. If generated voices are chosen: a blind panel of 5 native listeners must
prefer each line or judge it "natural" (≥ 4/5), or the line is re-recorded by a person.
**Done means:** a director could hold the session with this file alone; the owner's decision is the only open item.
**Owner would have said:** *"Dedenin sesi kim olacak?"*

### N-15 · `nar-shipping-words` — Content notes, credits, store text (impact 6, cost 2)
**Needs:** N-04, N-10. **Deliverables:** `docs/design/SHIPPING_TEXT.md` (TR first): content notes (death of a
grandparent; mourning customs; infant death in the past; dementia; serious illness; abandonment; no gore, no
killing) in a calm sentence each, placed on the store page and as an opt-in screen before the first title; a
credits structure (roles, consultants, readers, voices, the ezan recording's credit, fonts' licences, a truthful
statement of generative tools used, as store policy asks); store text: tagline, short and long description,
feature list — first sentence says what the game is; a draft of answers to the age-rating questionnaire for the
identity director. No claim not kept by the build.
**Done means:** meter and glossary pass; a launch-reviewer agent reading only the store text predicts the game's
genre, tone and length correctly (≥ 4/5).
**Owner would have said:** *"Mağaza sayfasında ne yazacak, jenerikte kimler var?"*

**Order and waves.** Tonight: N-01, N-02 (cheap, unblock everything). Wave 1: N-03, N-04 (as soon as the
synthesis lands), N-10. Wave 2: N-05, N-07, N-06, N-08. Wave 3: N-09, N-11, N-12, N-13. Before recording /
release: N-14, N-15. Judgment tools in this plan: the meter and lint (N-02), canon checker (N-01), beat strips
(N-07), blind-reader protocol (N-06), secret pixel meter (N-09), glyph and overflow sheets (N-12).

## 4. What to refuse

- **Dialogue trees, quest logs, codex entries, lore collectibles, "memory fragments" with text.** The notebook is
  the only voice; a codex would explain every secret.
- **A narrator who explains**, voiced or written; any line that names a feeling or a theme (N11).
- **Twelve shivers.** Rationing is the craft; a "middle" reunion ends on a detail.
- **A happy restoration for everyone.** Some stay unreconciled; that is what makes the others land.
- **Barks for karaltılar, words for Lokum,** and any subtitled "monster" sound. They are people and an animal.
- **Synthesised ezan, Qur'anic text as ornament, the mosque as a platform, a funeral as spectacle** (N22–N23).
- **Exoticism in English**: italics on Turkish words, in-line glosses ("çay, the Turkish tea"), a glossary pop-up.
- **Machine translation as the English**, and English written first and translated back to Turkish.
- **Mid-scene content warnings, achievement pop-ups, "Secret found!"** — and any counter of secrets.
- **Celebrity or real-person likeness, real business names** on signs without a check (N-01 / N-12).
- **A lore bible bigger than the game.** Every document past the beat board and the twelve pages must serve a
  scene that is being built; the world journey stays archived, not extended.
- **Localising into more languages before Turkish and English are finished to this bar.**

## 5. Sources

- Harvey Smith & Matthias Worch, "What Happened Here? Environmental Storytelling", GDC 2010 —
  https://www.gdcvault.com/play/1012647 ; Smith interview, Nieman Storyboard —
  https://niemanstoryboard.org/2011/01/14/harvey-smith-on-environmental-storytelling-and-embedding-narrative/
- Ian Dallas, "Weaving 13 Prototypes into 1 Game: Lessons from Edith Finch", GDC 2018 —
  https://gamedeveloper.com/design/video-weaving-13-prototypes-into-1-game-for-i-what-remains-of-edith-finch-i- ;
  GDC Game Narrative Review on Edith Finch — https://media.gdcvault.com/gdc2019/GameNarrativeReview/Kate%20Olguin-Paper.pdf
  (every vignette a different form: the model for varied reunions, N3).
- Xbox Accessibility Guideline 104 (subtitles and captions) —
  https://devdocs.xbox.com/gaming/accessibility/xbox-accessibility-guidelines/104 ; Game Accessibility Guidelines,
  subtitles — https://gameaccessibilityguidelines.com/if-any-subtitles-captions-are-used-present-them-in-a-clear-easy-to-read-way/ ;
  "10 golden rules on subtitles for games" (Ian Hamilton, 46 px at 1080p) — https://80.lv/articles/10-golden-rules-on-subtitles-for-games ;
  CMF, subtitles best practices (38 chars, 2 lines) — https://cmf-fmc.ca/now-next/articles/subtitles-in-video-games-the-best-practices/
- IGDA Localization SIG best practices (context, glossary, style guide, no concatenation) —
  https://igda.org/news-archive/high-quality-localization-help-loc-help-you/ ;
  https://www.academia.edu/28116808/Best_Practices_for_Game_Localization ;
  https://www.gamedeveloper.com/business/a-step-by-step-guide-to-game-localization
- TDK punctuation and apostrophe rules (summaries; check against TDK's own page) —
  https://bianet.org/haber/tdk-kurum-isimlerinde-kesme-isareti-kullanimini-kaldirdi-179087 ;
  https://www.milliyet.com.tr/egitim/tirnak-isareti-nedir-nerelerde-kullanilir-orneklerle-tirnak-isaretinin-gorevleri-ve-kullanim-alanlari-7461100
- Never Alone: cultural ambassadors, embedded writer, how to portray death in line with a community's values —
  https://gamedeveloper.com/design/alaska-natives-share-their-stories-culture-through-commercial-games ;
  https://www.npr.org/sections/codeswitch/2014/11/21/365791351/updating-centuries-old-folklore-with-puzzles-and-power-ups
- Venba: language as story, real kitchen sounds, the pressure to represent a culture whole —
  https://news.xbox.com/en-us/2023/07/19/venba-interview/ ; https://gamegrin.com/articles/developer-interview-venba
- Spiritfarer: grief in the mechanic; critics on thin characters among many —
  https://www.fandom.com/articles/spiritfarer-and-the-gamification-of-grief ;
  https://gamespot.com/articles/spiritfarer-creative-director-when-creating-art-you-have-to-be-vulnerable/1100-6494493/ ;
  https://www.pressreader.com/usa/northwest-arkansas-democrat-gazette/20200914/282797833792250
- Content warnings as accessibility (Kelli Dunlap, ACM Games 2024) — https://games.acm.org/youve-not-been-warned
- Inside / Limbo: teaching without words —
  https://www.gameinformer.com/b/features/archive/2017/01/15/how-developers-are-creatively-building-silent-interactive-stories ;
  https://gamingbolt.com/wordless-games-communicating-gameplay-without-words
- Project documents named in §0; calendar facts verified by computation in this audit (weekday of 10 Oct 2004,
  Ramadan/Bayram 2004) and to be re-verified by N-01's checker.
