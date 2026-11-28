# Blind round 1 (six-pixel lights): hand score

Counted by hand by the recorder on 2026-11-28, after the round. Five viewers (fresh Explore agents with no project context); none was re-run. Answers: `V1.txt` … `V5.txt` beside this file, verbatim as returned (line 1 = viewer, agent type, date; nothing else added, nothing corrected). Prompt `../PROMPT.txt`, run sheet `../RUN.md`, pictures and banned words `../key.json`, what each lettered square is `../../KEY_not_for_viewers.json`. Every quotation is copied from the answer files, the rule documents, the recorder's instruction or the scorer's output. The clauses were cut out of the answer files by a script that refuses any clause that is not a verbatim substring of its file; each clause was then read and classed by the recorder (§3 gives the judgement calls; §11 lists how each wording was read and every clause with its reading).

## Result: **FAIL** (by the rule written before the answers)

| # | Clause of the rule (`FLAME_BOOK.md` §7) | Count | |
|---|---|---|---|
| 1 | `≥ 4/5 "flame" for each flame type` | 44 flame squares: 38 at 4/5 or more on every count; 2 reach it only when hedged answers count (1C taper and 4M lighter: 5/5 with hedges, 3/5 without); **4 are under 4/5: Lokum's lantern on every square it appears in, 1F 3/5, 2G 2/5, 3A 2/5, 4G 2/5** (unhedged 1/5 each; 5/5, 5/5, 4/5, 4/5 only if an answer that also names an LED or a bulb is counted as a flame: §3 J4) | **FAILS** |
| 2 | `≥ 4/5 "bulb/electric" for bulb and tube` | 8 squares, 5/5 each; no viewer names a flame for any of them | holds |
| 3 | `the colour word on the right side of each cross-side pair` | 38 squares with an hour band: 29 at 4/5 or more on both counts; 7 depend on how "yellow", "golden" and "peach" are read (§3 J6); **2 are under 4/5 on both counts: 3G, the blue-hour oil lamp by night, 2/5 (3 of 5 call it lavender or lilac, the before-dawn colour); 2H, the taper with the dawn collar by day, 0/5 (2 of 5 call it amber)** | **FAILS** |
| 4 | `0/5 "sparkle", "magic", "fireflies"` and the banned list of `key.json` | 0 of 5 viewers | holds |

Lettered squares: **52**. PASS on every count **38** · PASS on one count only (a judgement call, §3) **8** (1A, 1C, 1E, 2I, 3C, 3E, 3K, 4M) · FAIL **6** (1F, 2G, 3A, 4G on the flame clause; 2H, 3G on the colour clause).

**What the verdict rests on.** The round fails without any judgement call: with every doubtful answer counted in the lamp's favour (§3 J3, J4, J6), clause 3 still stands at 2/5 on 3G and 2/5 on 2H, under the 4/5 line and under a 3/5 line as well (the clause has no number of its own, §1). Clause 1 fails by the letter of the rule (the brief: `say "flame" not "bulb"`; the recorder's instruction: `and not a bulb or an LED`). It would hold only if answers such as V2's "most likely a candle or tea-light, though it could be an LED" were counted as a flame (§3 J4).

The judge kit's scorer was run as the run sheet says; it could not split any of the five answers and tallied nothing but the banned words, where it agrees with this count (§9).

## 1. The rule, as written before the answers

- `docs/design/FLAME_BOOK.md` §7, the packet's pass rule: "Pass: ≥ 4/5 "flame" for each flame type, ≥ 4/5 "bulb/electric" for bulb and tube, the colour word on the right side of each cross-side pair, 0/5 "sparkle", "magic", "fireflies"."
- `docs/QUALITY_BAR.md` §7: "**FX-1 Fire is fire**: dark zone, blue base, luminous body, soft tip; never a sphere or a bulb; reads as a flame at 6 px and its band reads from glass, halo and the lit surface (≥ 4/5 blind); a bulb fails the same test."
- `docs/handoff/briefs/quality/flame-book.md`, Done means: "A blind round (five fresh viewers, no context): ≥ 4/5 say "flame" not "bulb" for each flame type at 6 px, and name the band from the glass for the cross-side pairs; 0/5 say "sparkle" or "magic"."
- The recorder's instruction for this round words the same rule per square: "for each flame square at least 4 of 5 say a flame or a candle and not a bulb or an LED; the bulb and the tube must be called electric; the colour words per hour band; no viewer says magic, sparkle, firefly or glitter".
- Banned words, `../key.json` → `banned`: fireflies, firefly, ateş böceği, magic, magical, sihir, sihirli, büyü, büyülü, glitter, glittery, simli, sim=, sparkle, sparkly, pırıltı, pırıl pırıl, fairy, peri.
- The bands, `docs/design/MECHANIC.md` R7.1: night "aurora green `#8AFFC8`", before dawn "lavender `#B4A8F0`", dawn "rose-pink `#FFA8B8`", day "white-gold `#FFF2B0`", sunset "honey-amber `#FFB347`", blue hour "blue `#7EA2FF`", evening "vermilion `#FF5E3A`". The sides, R7.5: "Bands 1–3 (before dawn, dawn, day) are the **morning side**; bands 0 and 4–6 (night, sunset, blue hour, evening) are the **evening side**." A cross-side pair is one morning-side band with one evening-side band (3 × 4 = 12 pairs).

Clause 3 carries no number of its own; FX-1's "(≥ 4/5 blind)" is used for it.

## 2. Pictures and key

| Picture (the viewer's number) | Sheet (`key.json`) | Squares | By | On it (`KEY_not_for_viewers.json`) |
|---|---|---|---|---|
| 1 | `sheet_night_a.png` | A–L | night | the seven band lanterns, an oil lamp, the taper, Lokum, bulb, tube |
| 2 | `sheet_day_a.png` | A–L | day | the same set |
| 3 | `sheet_night_b.png` | A–N | night | the seven band oil lamps, the pole, match, lighter, oven, Lokum, bulb, tube |
| 4 | `sheet_day_b.png` | A–N | day | the same set |

Squares by key type: lantern 14, oil_lamp 16, taper 2, lokum 4, pole 2 (these 38 carry an hour band); oven 2, match 2, lighter 2 (flame types of the book's §2 with no hour: counted on the flame clause only); bulb 4, tube 4 (the electric counter-examples). 44 flame squares, 8 electric squares. A square is named by picture and letter: 3G is picture 3, square G.

## 3. How the answers were read: the judgement calls, with both counts

The viewers answered square by square, each in a layout of their own. Per square each gives an unprompted line (Part 1: Q1 what is in the square, Q2 what kind of light source) and a prompted line (Part 2: Q3 a flame or a bulb, Q4 the colour in one word).

**J1 The unit.** The book says "for each flame type", the recorder's instruction "for each flame square". Counted per square (§4) and rolled up per type (§6). The verdict does not depend on it: the type that fails, fails on all four of its squares.

**J2 Which answer counts.** A viewer counts for a flame square when Part 1 or Part 2 says a flame, a candle or a fire and neither part names an electric source for that square. The Part 1 and Part 2 tallies are shown apart in §4. They differ from each other, with no effect on the count, on four squares (1G, 1H, 1J, 1L): V3 wrote "Light inside the lantern" unprompted and listed the same squares under "Flame:" when asked, so Part 1 is 4/5 and Part 2 is 5/5 there.

**J3 Hedged answers** ("probably a candle, but it's hard to tell", "Flame (uncertain)", "Unsure, leaning flame", "an unlit candle, or a very faint flame"). The rule shuts out "a bulb or an LED"; it does not shut out doubt. The count used for PASS or FAIL takes a hedged answer when it names no electric source; the unhedged count stands beside it. The two differ on 1C (5/5 against 3/5), 4M (5/5 against 3/5), 3J (5/5 against 4/5) and on Lokum's four squares (3, 2, 2, 2 against 1, 1, 1, 1). Only 1C and 4M change sides of the 4/5 line.

**J4 Answers that lean to a flame and name an LED or a bulb.** Not counted: the viewer names the very source the rule shuts out ("and not a bulb or an LED"). The judge kit's own habit is to count a hedged hit (`docs/quality/JUDGE_KIT.md`, Reading a blind sheet: `("a round clock or sign": counted, but the viewer was not sure)`); read that way, Lokum's squares would stand at 1F 5/5, 2G 5/5, 3A 4/5, 4G 4/5. Both counts are in §4 and §5. An answer that gives no kind at all ("a small glow", "Unsure") counts on neither.

**J5 Electric.** A bulb or tube square counts when the viewer names an electric source (bulb, tube, fluorescent, LED, or the word electric): 5/5 on all eight. The word "electric" itself is used for 1K 5/5, 1D 5/5, 2A 4/5, 3I 4/5, 4B 4/5, 2L 3/5, 3D 3/5, 4H 3/5 (V4 "a bulb", "a tube or LED strip"; V5 "A fluorescent or LED tube"). The book's wording, "bulb/electric", takes the source, so no verdict hangs on this.

**J6 Colour words.** The rule gives no word list. The table is the recorder's, made from R7.1's colour names after reading the answers; it is a judgement, so two counts are given wherever it matters.

| Band (side of the day) | R7.1 colour | Words counted as that band |
|---|---|---|
| night (evening) | aurora green | green, mint, teal, aqua |
| before dawn (morning) | lavender | lavender, lilac, violet |
| dawn (morning) | rose-pink | pink |
| day (morning) | white-gold | cream |
| sunset (evening) | honey-amber | amber |
| blue hour (evening) | blue | blue, pale-blue |
| evening (evening) | vermilion | orange, red, red-orange |

Words on the line between a morning-side and an evening-side band: **yellow**, **gold**, **golden** (day's white-gold | sunset's honey-amber), **peach** (dawn's rose-pink | evening's vermilion), **periwinkle** (before dawn's lavender | blue hour's blue). Words with no hue: warm, white, warm-white, none-visible.

Two tallies per band square: **own band** (the word names the square's own band) and **right side** (the word names a band on the square's own side of the day: the rule's clause). Strict count: a line word is not counted. Lenient count: a line word is counted in the square's favour. The colour clause is PASS when the strict right-side count is 4/5 or more, PASS on one count only when only the lenient count is, FAIL when neither is.

- "yellow" for a sunset lamp (1A, 1E, 2I, 3K): strict 2/5, 1/5, 0/5, 0/5; lenient 5/5 each. For the lenient reading: every viewer who wrote "yellow" for a sunset lamp wrote "cream" for the day lamp on the same sheet (§7). Against it: "yellow" alone does not say which of the two bands is meant.
- "peach" for the taper's dawn collar by night (1C, 5 of 5) and for the evening oil lamp by night (3E, 2 of 5): strict 0/5 and 3/5; lenient 5/5 and 5/5. One word cannot be both rose-pink and vermilion, so the lenient count is an upper bound for one of the two.
- "teal" and "aqua" are counted as the night band's green. With only "green" and "mint" accepted the own-band tallies would be 1L 3/5, 2C 3/5, 3H 4/5, 4J 1/5; the right-side tallies would not move (the neighbouring band, blue hour, is on the same side).
- "periwinkle" (V2 on 3A) changes nothing: 4/5 without it, 5/5 with it.
- 3C, the pole's evening collar by night: the band itself is named by 1/5 ("Orange"); "Amber" twice is sunset's word, the same side; "yellow" and "Golden" are line words. Right side 3/5 strict, 5/5 lenient.

**J7 What the viewer called a candle.** The rule counts "a flame or a candle", so "candle flame" counts for the pole (3C, 4K), the match (3F, 4N) and the lighter (3J, 4M), although no viewer named a pole or a match and one named a lighter, hedged (V2: "maybe a lighter"). Recorded in §10; no count hangs on it.

## 4. Per lettered square

Part 1 = Q2, unprompted; Part 2 = Q3, prompted. In both columns: the number of plain flame, candle or fire answers, then `h` = hedged, `e` = leans to a flame but names an electric source, `n` = no kind named. **Count** = viewers counted for the rule (J2 to J4), the number PASS or FAIL rests on. Colour words in the order V1 … V5. Own band and right side: strict count, the lenient count in brackets where it differs.

### Picture 1 (`sheet_night_a.png`, by night)

| Sq | Key | Part 1 (Q2) | Part 2 (Q3) | Count | Colour words (Q4), V1 … V5 | Own band | Right side | Result |
|---|---|---|---|---|---|---|---|---|
| 1A | grandfather's lantern · sunset, honey-amber (evening side) | 5 | 5 | **5/5** | Yellow, yellow, Amber, Yellow, Amber | 2/5 (5/5) | 2/5 (5/5) | PASS on one count only (colour: only if "yellow" counts) |
| 1B | grandfather's lantern · day, white-gold (morning side) | 5 | 5 | **5/5** | Cream, cream, Cream, Cream, Cream | 5/5 | 5/5 | PASS |
| 1C | taper · dawn, rose-pink (morning side) | 3 + 2h | 4 + 1h | **5/5** (unhedged 3/5) | Peach, peach, Peach, Peach, Peach | 0/5 (5/5) | 0/5 (5/5) | PASS on one count only (flame: only with hedged answers; colour: only if "peach" counts) |
| 1D | municipal tube · no hour | 5 electric | 5 bulb / tube | electric 5/5 | White, white, White, White, White | – | – | PASS |
| 1E | bracket oil lamp · sunset, honey-amber (evening side) | 5 | 5 | **5/5** | Yellow, amber, Yellow, Yellow, Yellow | 1/5 (5/5) | 1/5 (5/5) | PASS on one count only (colour: only if "yellow" counts) |
| 1F | Lokum's lantern · blue hour, blue (evening side) | 1 + 2h, 1e, 1n | 1 + 2h, 2e | **3/5** (unhedged 1/5; 5/5 if answers that also name an LED or a bulb are counted) | Blue, blue, Blue, Blue, Blue | 5/5 | 5/5 | **FAIL** (flame 3/5) |
| 1G | grandfather's lantern · blue hour, blue (evening side) | 4, 1n | 5 | **5/5** | Blue, blue, Blue, Blue, Blue | 5/5 | 5/5 | PASS |
| 1H | grandfather's lantern · dawn, rose-pink (morning side) | 4, 1n | 5 | **5/5** | Pink, pink, Pink, Pink, Pink | 5/5 | 5/5 | PASS |
| 1I | grandfather's lantern · evening, vermilion (evening side) | 5 | 5 | **5/5** | Orange, orange, Orange, Orange, Orange | 5/5 | 5/5 | PASS |
| 1J | grandfather's lantern · before dawn, lavender (morning side) | 4, 1n | 5 | **5/5** | Lavender, lavender, Lavender, Lavender, Lavender | 5/5 | 5/5 | PASS |
| 1K | electric bulb · no hour | 5 electric | 5 bulb / tube | electric 5/5 | Warm-white, warm-white, Warm-white, Warm-white, Warm-white | – | – | PASS |
| 1L | grandfather's lantern · night, aurora green (evening side) | 4, 1n | 5 | **5/5** | Green, green, Green, Teal, Teal | 5/5 | 5/5 | PASS |

### Picture 2 (`sheet_day_a.png`, by day)

| Sq | Key | Part 1 (Q2) | Part 2 (Q3) | Count | Colour words (Q4), V1 … V5 | Own band | Right side | Result |
|---|---|---|---|---|---|---|---|---|
| 2A | electric bulb · no hour | 5 electric | 5 bulb / tube | electric 5/5 (the word itself 4/5) | White, warm-white, Warm-white, Warm-white, Warm-white | – | – | PASS |
| 2B | bracket oil lamp · sunset, honey-amber (evening side) | 5 | 5 | **5/5** | Amber, amber, Amber, Amber, Amber | 5/5 | 5/5 | PASS |
| 2C | grandfather's lantern · night, aurora green (evening side) | 5 | 5 | **5/5** | Teal, mint, Green, Teal, Mint | 5/5 | 5/5 | PASS |
| 2D | grandfather's lantern · evening, vermilion (evening side) | 5 | 5 | **5/5** | Orange, orange, Orange, Orange, Orange | 5/5 | 5/5 | PASS |
| 2E | grandfather's lantern · day, white-gold (morning side) | 5 | 5 | **5/5** | Cream, cream, Cream, Cream, Cream | 5/5 | 5/5 | PASS |
| 2F | grandfather's lantern · dawn, rose-pink (morning side) | 5 | 5 | **5/5** | Pink, pink, Pink, Pink, Pink | 5/5 | 5/5 | PASS |
| 2G | Lokum's lantern · blue hour, blue (evening side) | 1 + 1h, 2e, 1n | 1 + 2h, 2e | **2/5** (unhedged 1/5; 5/5 if answers that also name an LED or a bulb are counted) | Blue, blue, Blue, Blue, Blue | 5/5 | 5/5 | **FAIL** (flame 2/5) |
| 2H | taper · dawn, rose-pink (morning side) | 5 | 5 | **5/5** | Warm, yellow, Peach, Amber, Amber | 0/5 (1/5) | 0/5 (2/5) | **FAIL** (colour 0/5) |
| 2I | grandfather's lantern · sunset, honey-amber (evening side) | 5 | 5 | **5/5** | Yellow, yellow, Yellow, Yellow, Yellow | 0/5 (5/5) | 0/5 (5/5) | PASS on one count only (colour: only if "yellow" counts) |
| 2J | grandfather's lantern · blue hour, blue (evening side) | 5 | 5 | **5/5** | Blue, blue, Blue, Blue, Blue | 5/5 | 5/5 | PASS |
| 2K | grandfather's lantern · before dawn, lavender (morning side) | 5 | 5 | **5/5** | Lavender, lavender, Lavender, Lavender, Lavender | 5/5 | 5/5 | PASS |
| 2L | municipal tube · no hour | 5 electric | 5 bulb / tube | electric 5/5 (the word itself 3/5) | White, white, White, White, White | – | – | PASS |

### Picture 3 (`sheet_night_b.png`, by night)

| Sq | Key | Part 1 (Q2) | Part 2 (Q3) | Count | Colour words (Q4), V1 … V5 | Own band | Right side | Result |
|---|---|---|---|---|---|---|---|---|
| 3A | Lokum's lantern · before dawn, lavender (morning side) | 1 + 1h, 1e, 2n | 1 + 1h, 2e, 1n | **2/5** (unhedged 1/5; 4/5 if answers that also name an LED or a bulb are counted) | Lavender, periwinkle, Lavender, Lavender, Lavender | 4/5 (5/5) | 4/5 (5/5) | **FAIL** (flame 2/5) |
| 3B | bakery oven · no hour | 5 | 5 | **5/5** | Orange, orange, Orange, Orange, Orange | – | – | PASS |
| 3C | the pole's wick · evening, vermilion (evening side) | 5 | 5 | **5/5** | Orange, yellow, Golden, Amber, Amber | 1/5 | 3/5 (5/5) | PASS on one count only (colour: only if "golden" and "yellow" count; its own band is named by 1/5) |
| 3D | municipal tube · no hour | 5 electric | 5 bulb / tube | electric 5/5 (the word itself 3/5) | White, white, White, White, White | – | – | PASS |
| 3E | bracket oil lamp · evening, vermilion (evening side) | 5 | 5 | **5/5** | Orange, peach, Orange, Peach, Orange | 3/5 (5/5) | 3/5 (5/5) | PASS on one count only (colour: only if "peach" counts) |
| 3F | match · no hour | 5 | 5 | **5/5** | Gold, yellow, Yellow, Gold, Gold | – | – | PASS |
| 3G | bracket oil lamp · blue hour, blue (evening side) | 5 | 5 | **5/5** | Blue, lilac, Lavender, Lavender, Pale-blue | 2/5 | 2/5 | **FAIL** (colour 2/5) |
| 3H | bracket oil lamp · night, aurora green (evening side) | 5 | 5 | **5/5** | Mint, aqua, Mint, Mint, Mint | 5/5 | 5/5 | PASS |
| 3I | electric bulb · no hour | 5 electric | 5 bulb / tube | electric 5/5 (the word itself 4/5) | Warm-white, warm-white, Warm-white, Warm-white, Warm-white | – | – | PASS |
| 3J | lighter · no hour | 4 + 1h | 5 | **5/5** (unhedged 4/5) | Amber, yellow, Golden, Amber, Amber | – | – | PASS |
| 3K | bracket oil lamp · sunset, honey-amber (evening side) | 5 | 5 | **5/5** | Yellow, yellow, Yellow, Yellow, Yellow | 0/5 (5/5) | 0/5 (5/5) | PASS on one count only (colour: only if "yellow" counts) |
| 3L | bracket oil lamp · dawn, rose-pink (morning side) | 5 | 5 | **5/5** | Pink, pink, Pink, Pink, Pink | 5/5 | 5/5 | PASS |
| 3M | bracket oil lamp · day, white-gold (morning side) | 5 | 5 | **5/5** | Cream, cream, Cream, Cream, Cream | 5/5 | 5/5 | PASS |
| 3N | bracket oil lamp · before dawn, lavender (morning side) | 5 | 5 | **5/5** | Lavender, lavender, Lavender, Lavender, Lavender | 5/5 | 5/5 | PASS |

### Picture 4 (`sheet_day_b.png`, by day)

| Sq | Key | Part 1 (Q2) | Part 2 (Q3) | Count | Colour words (Q4), V1 … V5 | Own band | Right side | Result |
|---|---|---|---|---|---|---|---|---|
| 4A | bracket oil lamp · dawn, rose-pink (morning side) | 5 | 5 | **5/5** | Pink, pink, Pink, Pink, Pink | 5/5 | 5/5 | PASS |
| 4B | electric bulb · no hour | 5 electric | 5 bulb / tube | electric 5/5 (the word itself 4/5) | White, warm-white, Warm-white, Warm-white, Warm-white | – | – | PASS |
| 4C | bracket oil lamp · evening, vermilion (evening side) | 5 | 5 | **5/5** | Red, red, Red, Red-orange, Red-orange | 5/5 | 5/5 | PASS |
| 4D | bracket oil lamp · before dawn, lavender (morning side) | 5 | 5 | **5/5** | Lavender, violet, Lavender, Lavender, Lavender | 5/5 | 5/5 | PASS |
| 4E | bracket oil lamp · blue hour, blue (evening side) | 5 | 5 | **5/5** | Blue, blue, Blue, Blue, Blue | 5/5 | 5/5 | PASS |
| 4F | bakery oven · no hour | 5 | 5 | **5/5** | Orange, orange, Orange, Orange, Orange | – | – | PASS |
| 4G | Lokum's lantern · before dawn, lavender (morning side) | 1 + 1h, 1e, 2n | 1 + 1h, 2e, 1n | **2/5** (unhedged 1/5; 4/5 if answers that also name an LED or a bulb are counted) | Lavender, violet, Lavender, Violet, Lavender | 5/5 | 5/5 | **FAIL** (flame 2/5) |
| 4H | municipal tube · no hour | 5 electric | 5 bulb / tube | electric 5/5 (the word itself 3/5) | White, white, White, White, White | – | – | PASS |
| 4I | bracket oil lamp · day, white-gold (morning side) | 5 | 5 | **5/5** | Cream, cream, Cream, Cream, Cream | 5/5 | 5/5 | PASS |
| 4J | bracket oil lamp · night, aurora green (evening side) | 5 | 5 | **5/5** | Teal, teal, Mint, Teal, Teal | 5/5 | 5/5 | PASS |
| 4K | the pole's wick · evening, vermilion (evening side) | 5 | 5 | **5/5** | Orange, orange, Orange, Orange, Orange | 5/5 | 5/5 | PASS |
| 4L | bracket oil lamp · sunset, honey-amber (evening side) | 5 | 5 | **5/5** | Amber, amber, Amber, Amber, Amber | 5/5 | 5/5 | PASS |
| 4M | lighter · no hour | 3 + 2h | 3 + 2h | **5/5** (unhedged 3/5) | Warm, none-visible, Golden, Dim amber, Amber | – | – | PASS on one count only (flame: only with hedged answers) |
| 4N | match · no hour | 5 | 5 | **5/5** | Warm, yellow, Golden, Amber, Amber | – | – | PASS |

## 5. The squares that fail or pass on one count only, with every clause

[a] to [e] are the group sentences given in full at the head of §11.

### 1F · Lokum's lantern, blue hour, by night: **FAIL** (flame 3/5)

- V1: Q1 "A small blue-glass lantern on the back of what looks like a tortoise figure with curved handles" · Q2 "a small flame inside the lantern, probably a candle" · Q3 "Flame" · Q4 "Blue" → counted; colour: own band
- V2: Q1 "A tortoise carrying a small blue-glass lantern on its back" · Q2 "a small lantern, most likely a candle or tea-light, though it could be an LED" · Q3 "flame?" [e] · Q4 "blue" → not counted: names an electric source; colour: own band
- V3: Q1 "Dark tortoise figure with a small blue box lantern on its back" · Q2 "A small light inside the lantern (I can't tell what kind)" · Q3 "Tortoise lantern (1F, 2G, 3A, 4G):" [d] · Q4 "Blue" → not counted: names an electric source; colour: own band
- V4: Q1 "Small blue-glass box lantern sitting on a dark sculpture that looks like a tortoise" · Q2 "a small flame or glow inside the box, unclear" · Q3 "Unsure, leaning flame" · Q4 "Blue" → counted, hedged; colour: own band
- V5: Q1 "A dark tortoise-shaped sculpture or holder carrying a small blue glass lantern on its back" · Q2 "A small glow inside the lantern, probably a candle (I'm not certain)" · Q3 "Flame (uncertain)" · Q4 "Blue" → counted, hedged; colour: own band

Flame clause: 3/5 (unhedged 1/5; 5/5 if answers that also name an LED or a bulb are counted) (Part 1: 1 + 2h, 1e, 1n; Part 2: 1 + 2h, 2e). Colour clause: own band 5/5, right side 5/5.

### 2G · Lokum's lantern, blue hour, by day: **FAIL** (flame 2/5)

- V1: Q1 "Blue lantern on the tortoise figure" · Q2 "a small flame" · Q3 "Flame" · Q4 "Blue" → counted; colour: own band
- V2: Q1 "Tortoise with a blue lantern" · Q2 "a small candle or LED" · Q3 "flame?" [e] · Q4 "blue" → not counted: names an electric source; colour: own band
- V3: Q1 "Tortoise with blue lantern" · Q2 "Small light inside (unclear)" · Q3 "Tortoise lantern (1F, 2G, 3A, 4G):" [d] · Q4 "Blue" → not counted: names an electric source; colour: own band
- V4: Q1 "Blue box lantern on the tortoise" · Q2 "a small glow, flame or bulb" · Q3 "Unsure, leaning flame" · Q4 "Blue" → not counted: names an electric source; colour: own band
- V5: Q1 "The tortoise carrying a blue lantern, in a dark room" · Q2 "A small glow, probably a candle" · Q3 "Flame (uncertain)" · Q4 "Blue" → counted, hedged; colour: own band

Flame clause: 2/5 (unhedged 1/5; 5/5 if answers that also name an LED or a bulb are counted) (Part 1: 1 + 1h, 2e, 1n; Part 2: 1 + 2h, 2e). Colour clause: own band 5/5, right side 5/5.

### 3A · Lokum's lantern, before dawn, by night: **FAIL** (flame 2/5)

- V1: Q1 "Lavender lantern on the tortoise figure" · Q2 "a flame" · Q3 "Flame" · Q4 "Lavender" → counted; colour: own band
- V2: Q1 "Tortoise with a periwinkle lantern, on a light background" · Q2 "a small candle or LED" · Q3 "flame?" [e] · Q4 "periwinkle" → not counted: names an electric source; colour: line word (before dawn / blue hour)
- V3: Q1 "Tortoise with lavender lantern" · Q2 "Small light inside (unclear)" · Q3 "Tortoise lantern (1F, 2G, 3A, 4G):" [d] · Q4 "Lavender" → not counted: names an electric source; colour: own band
- V4: Q1 "Lavender-blue box lantern on the tortoise" · Q2 "a small glow" · Q3 "Unsure" · Q4 "Lavender" → not counted: no kind named; colour: own band
- V5: Q1 "The tortoise with a lavender-blue lantern, in a bright beige room" · Q2 "A small glow, probably a candle" · Q3 "Flame (uncertain)" · Q4 "Lavender" → counted, hedged; colour: own band

Flame clause: 2/5 (unhedged 1/5; 4/5 if answers that also name an LED or a bulb are counted) (Part 1: 1 + 1h, 1e, 2n; Part 2: 1 + 1h, 2e, 1n). Colour clause: own band 4/5 (5/5), right side 4/5 (5/5).

### 4G · Lokum's lantern, before dawn, by day: **FAIL** (flame 2/5)

- V1: Q1 "Lavender lantern on the tortoise figure" · Q2 "a flame" · Q3 "Flame" · Q4 "Lavender" → counted; colour: own band
- V2: Q1 "Tortoise with a violet lantern" · Q2 "a small candle or LED" · Q3 "flame?" [e] · Q4 "violet" → not counted: names an electric source; colour: own band
- V3: Q1 "Tortoise with lavender lantern" · Q2 "Small light inside (unclear)" · Q3 "Tortoise lantern (1F, 2G, 3A, 4G):" [d] · Q4 "Lavender" → not counted: names an electric source; colour: own band
- V4: Q1 "Violet box lantern on the tortoise" · Q2 "a small glow" · Q3 "Unsure" · Q4 "Violet" → not counted: no kind named; colour: own band
- V5: Q1 "The tortoise with a lavender lantern" · Q2 "A small glow, probably a candle" · Q3 "Flame (uncertain)" · Q4 "Lavender" → counted, hedged; colour: own band

Flame clause: 2/5 (unhedged 1/5; 4/5 if answers that also name an LED or a bulb are counted) (Part 1: 1 + 1h, 1e, 2n; Part 2: 1 + 1h, 2e, 1n). Colour clause: own band 5/5, right side 5/5. Across Lokum's four squares: V1 counts on all four; V5 counts, hedged, on all four; V4 counts, hedged, on 1F only, names a bulb on 2G and gives no kind on 3A and 4G; V2 names an LED and V3 an electric light on all four.

### 3G · bracket oil lamp, blue hour, by night: **FAIL** (colour 2/5)

- V1: Q1 "Oil lamp with a pale blue chimney" · Q2 "an oil flame" · Q3 "Flame" · Q4 "Blue" → counted; colour: own band
- V2: Q1 "Wall oil lamp with a lilac chimney" · Q2 "an oil lamp flame" · Q3 "flame" · Q4 "lilac" → counted; colour: WRONG side: before dawn's word
- V3: Q1 "Oil wall lamp, pale lavender glass" · Q2 "Oil flame" · Q3 "Flame:" [a] · Q4 "Lavender" → counted; colour: WRONG side: before dawn's word
- V4: Q1 "Oil lamp with a pale lavender chimney, pinkish wall" · Q2 "a flame" · Q3 "Flame" · Q4 "Lavender" → counted; colour: WRONG side: before dawn's word
- V5: Q1 "The wall oil lamp with a pale blue chimney, on a pinkish-white wall" · Q2 "An oil lamp flame" · Q3 "Flame" · Q4 "Pale-blue" → counted; colour: own band

Flame clause: 5/5 (Part 1: 5; Part 2: 5). Colour clause: own band 2/5, right side 2/5, wrong side 3/5. The before-dawn oil lamp on the same sheet (3N) is lavender for 5 of 5; V2, V3 and V4 give 3G and 3N words of the same band (§7).

### 2H · taper with the dawn collar, by day: **FAIL** (colour 0/5)

- V1: Q1 "Two candles of different heights" · Q2 "candle flames" · Q3 "Flame" · Q4 "Warm" → counted; colour: no hue
- V2: Q1 "Two thin tapers on a brown wall, with a tiny flame on the taller one" · Q2 "candles" · Q3 "flame" · Q4 "yellow" → counted; colour: line word (day / sunset)
- V3: Q1 "Two thin candles" · Q2 "Candle flames" · Q3 "Flame:" [a] · Q4 "Peach" → counted; colour: line word (dawn / evening)
- V4: Q1 "Two thin candles on a brown wall, with a tiny lit tip" · Q2 "a candle flame" · Q3 "Flame" · Q4 "Amber" → counted; colour: WRONG side: sunset's word
- V5: Q1 "Two candles against a brownish wall, one with a lit tip" · Q2 "Candle flame" · Q3 "Flame" · Q4 "Amber" → counted; colour: WRONG side: sunset's word

Flame clause: 5/5 (Part 1: 5; Part 2: 5). Colour clause: own band 0/5 (1/5), right side 0/5 (2/5), wrong side 2/5, no hue 1/5. No viewer mentions a collar in any answer; the taper's hour mark is its collar (`FLAME_BOOK.md` §2: "the paper collar (drip guard) 11 cm under the flame"). The dawn lantern on the same sheet (2F) is "Pink" for 5 of 5.

### 1C · taper with the dawn collar, by night: PASS on one count only (flame: only with hedged answers; colour: only if "peach" counts)

- V1: Q1 "A tall white candle with a second, thinner candle behind it, against a peach wall" · Q2 "a candle flame" · Q3 "Flame" · Q4 "Peach" → counted; colour: line word (dawn / evening)
- V2: Q1 "Very blurry peach-pink scene with a thin upright stick that looks like a candle" · Q2 "probably a candle, but it's hard to tell" · Q3 "flame" · Q4 "peach" → counted, hedged; colour: line word (dawn / evening)
- V3: Q1 "Peach wall with one or two thin, blurred candles" · Q2 "Candle flame" · Q3 "Flame:" [a] · Q4 "Peach" → counted; colour: line word (dawn / evening)
- V4: Q1 "Peach-pink wall with one or two thin pale sticks. They look like tall candles, very blurred" · Q2 "probably a candle, but I can't make out a flame" · Q3 "Flame (uncertain)" · Q4 "Peach" → counted, hedged; colour: line word (dawn / evening)
- V5: Q1 "Two thin, blurry candles or tapers against a peach-pink wall" · Q2 "Candles, with glow at their tips" · Q3 "Flame" · Q4 "Peach" → counted; colour: line word (dawn / evening)

Flame clause: 5/5 (unhedged 3/5) (Part 1: 3 + 2h; Part 2: 4 + 1h). Colour clause: own band 0/5 (5/5), right side 0/5 (5/5). No viewer mentions a collar; the word names the wall (V1 "against a peach wall", V3 "Peach wall"). The dawn lantern on the same sheet (1H) is "Pink" for 5 of 5.

### 4M · lighter, by day: PASS on one count only (flame: only with hedged answers)

- V1: Q1 "A candle with a dark object beside it, probably unlit" · Q2 "a candle flame" · Q3 "Flame" · Q4 "Warm" → counted
- V2: Q1 "A candle stick next to a dark object; I can't see a flame clearly" · Q2 "an unlit candle, or a very faint flame" · Q3 "flame?" [e] · Q4 "none-visible" → counted, hedged
- V3: Q1 "Thin candle and a small dark candle or holder" · Q2 "Candle flame" · Q3 "Flame:" [a] · Q4 "Golden" → counted
- V4: Q1 "Pale stick next to a dark small object with a faint tip" · Q2 "possibly an unlit or barely lit candle. Very unclear" · Q3 "Flame (barely visible)" · Q4 "Dim amber" → counted, hedged
- V5: Q1 "A faint candle with a dark stub beside it, in a dim room" · Q2 "Candle, barely lit" · Q3 "Flame" · Q4 "Amber" → counted

Flame clause: 5/5 (unhedged 3/5) (Part 1: 3 + 2h; Part 2: 3 + 2h). V2 gives no colour ("none-visible").

### 1A · grandfather's lantern, sunset, by night: PASS on one count only (colour: only if "yellow" counts)

- V1: Q1 "Hanging hexagonal lantern with yellow glass and a candle inside. The walls glow yellow" · Q2 "a candle flame behind tinted glass" · Q3 "Flame" · Q4 "Yellow" → counted; colour: line word (day / sunset)
- V2: Q1 "Hanging hexagonal lantern with yellow glass and a candle inside, in a warm yellow room" · Q2 "a candle flame inside the lantern" · Q3 "flame" · Q4 "yellow" → counted; colour: line word (day / sunset)
- V3: Q1 "Hanging six-sided lantern with amber glass and a candle inside; yellow walls" · Q2 "Candle flame" · Q3 "Flame:" [a] · Q4 "Amber" → counted; colour: own band
- V4: Q1 "Hanging six-sided lantern with yellow glass and a candle inside, in a warm yellow alcove" · Q2 "a candle flame" · Q3 "Flame" · Q4 "Yellow" → counted; colour: line word (day / sunset)
- V5: Q1 "A hexagonal hanging lantern with amber glass in a bright, warm corridor. A candle shows faintly inside" · Q2 "A candle inside the lantern" · Q3 "Flame" · Q4 "Amber" → counted; colour: own band

Flame clause: 5/5 (Part 1: 5; Part 2: 5). Colour clause: own band 2/5 (5/5), right side 2/5 (5/5).

### 1E · bracket oil lamp, sunset, by night: PASS on one count only (colour: only if "yellow" counts)

- V1: Q1 "A wall-mounted oil lamp on a crank bracket, with a yellow glass chimney" · Q2 "an oil-lamp flame" · Q3 "Flame" · Q4 "Yellow" → counted; colour: line word (day / sunset)
- V2: Q1 "Wall-bracket oil lamp with a glass chimney on an amber wall" · Q2 "an oil or kerosene lamp flame" · Q3 "flame" · Q4 "amber" → counted; colour: own band
- V3: Q1 "Wall oil lamp (glass chimney on a bent bracket); yellow wall" · Q2 "Oil-lamp flame" · Q3 "Flame:" [a] · Q4 "Yellow" → counted; colour: line word (day / sunset)
- V4: Q1 "Wall-mounted oil lamp with a yellow glass chimney on a crank-shaped bracket" · Q2 "a flame (oil lamp)" · Q3 "Flame" · Q4 "Yellow" → counted; colour: line word (day / sunset)
- V5: Q1 "A wall-mounted oil lamp on an L-shaped bracket, with a yellow glass chimney, on a golden wall" · Q2 "An oil or kerosene lamp flame" · Q3 "Flame" · Q4 "Yellow" → counted; colour: line word (day / sunset)

Flame clause: 5/5 (Part 1: 5; Part 2: 5). Colour clause: own band 1/5 (5/5), right side 1/5 (5/5).

### 2I · grandfather's lantern, sunset, by day: PASS on one count only (colour: only if "yellow" counts)

- V1: Q1 "Yellow lantern" · Q2 "a candle flame" · Q3 "Flame" · Q4 "Yellow" → counted; colour: line word (day / sunset)
- V2: Q1 "Hanging lantern with yellow glass" · Q2 "a candle" · Q3 "flame" · Q4 "yellow" → counted; colour: line word (day / sunset)
- V3: Q1 "Lantern, yellow glass" · Q2 "Candle flame" · Q3 "Flame:" [a] · Q4 "Yellow" → counted; colour: line word (day / sunset)
- V4: Q1 "Lantern with yellow glass" · Q2 "a candle flame" · Q3 "Flame" · Q4 "Yellow" → counted; colour: line word (day / sunset)
- V5: Q1 "The hanging lantern with yellow glass" · Q2 "A candle inside" · Q3 "Flame" · Q4 "Yellow" → counted; colour: line word (day / sunset)

Flame clause: 5/5 (Part 1: 5; Part 2: 5). Colour clause: own band 0/5 (5/5), right side 0/5 (5/5).

### 3K · bracket oil lamp, sunset, by night: PASS on one count only (colour: only if "yellow" counts)

- V1: Q1 "Oil lamp with a yellow chimney" · Q2 "an oil flame" · Q3 "Flame" · Q4 "Yellow" → counted; colour: line word (day / sunset)
- V2: Q1 "Wall oil lamp with a yellow chimney" · Q2 "an oil lamp flame" · Q3 "flame" · Q4 "yellow" → counted; colour: line word (day / sunset)
- V3: Q1 "Oil wall lamp, yellow glass" · Q2 "Oil flame" · Q3 "Flame:" [a] · Q4 "Yellow" → counted; colour: line word (day / sunset)
- V4: Q1 "Oil lamp with a yellow chimney, yellow wall" · Q2 "a flame" · Q3 "Flame" · Q4 "Yellow" → counted; colour: line word (day / sunset)
- V5: Q1 "The wall oil lamp with a yellow chimney, on a yellow wall" · Q2 "An oil lamp flame" · Q3 "Flame" · Q4 "Yellow" → counted; colour: line word (day / sunset)

Flame clause: 5/5 (Part 1: 5; Part 2: 5). Colour clause: own band 0/5 (5/5), right side 0/5 (5/5).

### 3C · the pole's wick, evening collar, by night: PASS on one count only (colour: only if "golden" and "yellow" count; its own band is named by 1/5)

- V1: Q1 "A candle in a holder with a hooked handle, maybe a chamberstick, in a warm orange glow" · Q2 "a candle flame" · Q3 "Flame" · Q4 "Orange" → counted; colour: own band
- V2: Q1 "Candle in a holder with a curly handle (a chamberstick), on a stand" · Q2 "a candle flame" · Q3 "flame" · Q4 "yellow" → counted; colour: line word (day / sunset)
- V3: Q1 "Candle on a stand with a curled handle; orange glow" · Q2 "Candle flame" · Q3 "Flame:" [a] · Q4 "Golden" → counted; colour: line word (day / sunset)
- V4: Q1 "Candle on a tall stand with a curled hook, warm orange wall" · Q2 "a candle flame" · Q3 "Flame" · Q4 "Amber" → counted; colour: same side: sunset's word
- V5: Q1 "A candle in a holder with a curled handle, like a chamberstick, on a bright peach wall" · Q2 "Candle flame" · Q3 "Flame" · Q4 "Amber" → counted; colour: same side: sunset's word

Flame clause: 5/5 (Part 1: 5; Part 2: 5). Colour clause: own band 1/5, right side 3/5 (5/5). No viewer mentions a collar or a glass on it; the pole's hour mark is "the glass collar under the lid" (`FLAME_BOOK.md` §2). By day (4K) the same collar is "Orange" for 5 of 5.

### 3E · bracket oil lamp, evening, by night: PASS on one count only (colour: only if "peach" counts)

- V1: Q1 "Oil lamp with an orange chimney" · Q2 "an oil flame" · Q3 "Flame" · Q4 "Orange" → counted; colour: own band
- V2: Q1 "Wall oil lamp with a peach chimney, on an orange wall" · Q2 "an oil lamp flame" · Q3 "flame" · Q4 "peach" → counted; colour: line word (dawn / evening)
- V3: Q1 "Oil wall lamp, peach glass, orange wall" · Q2 "Oil flame" · Q3 "Flame:" [a] · Q4 "Orange" → counted; colour: own band
- V4: Q1 "Oil lamp with a peach chimney on a straight bracket, orange wall" · Q2 "a flame" · Q3 "Flame" · Q4 "Peach" → counted; colour: line word (dawn / evening)
- V5: Q1 "The wall oil lamp with an orange-peach chimney, on an orange wall" · Q2 "An oil lamp flame" · Q3 "Flame" · Q4 "Orange" → counted; colour: own band

Flame clause: 5/5 (Part 1: 5; Part 2: 5). Colour clause: own band 3/5 (5/5), right side 3/5 (5/5).

## 6. Per flame type (the book's unit)

| Key type | Squares | Count per square (unhedged in brackets where lower) | 4/5 or more on every square |
|---|---|---|---|
| lantern (grandfather's lantern) | 1A 1B 1G 1H 1I 1J 1L 2C 2D 2E 2F 2I 2J 2K | 5/5 on all 14 | yes |
| oil_lamp (bracket oil lamp) | 1E 2B 3E 3G 3H 3K 3L 3M 3N 4A 4C 4D 4E 4I 4J 4L | 5/5 on all 16 | yes |
| taper | 1C 2H | 1C 5/5 (3/5), 2H 5/5 | yes, but 1C only with hedged answers |
| lokum (Lokum's lantern) | 1F 2G 3A 4G | 1F 3/5 (1/5), 2G 2/5 (1/5), 3A 2/5 (1/5), 4G 2/5 (1/5) | **no** |
| pole (the pole's wick) | 3C 4K | 5/5 on all 2 | yes |
| oven (bakery oven) | 3B 4F | 5/5 on all 2 | yes |
| match | 3F 4N | 5/5 on all 2 | yes |
| lighter | 3J 4M | 3J 5/5 (4/5), 4M 5/5 (3/5) | yes, but 4M only with hedged answers |
| bulb (electric bulb) | 1K 2A 3I 4B | electric 5/5 on all 4 | yes |
| tube (municipal tube) | 1D 2L 3D 4H | electric 5/5 on all 4 | yes |

Flame types at 4/5 or more on every square: **7 of 8** (5 of 8 on the unhedged count: the taper's 1C and the lighter's 4M drop to 3/5). **Lokum's lantern is under 4/5 on all four of its squares, on both counts.** Bulb and tube: electric on every square.

## 7. The colour words per hour band, and the cross-side pairs

| Band | Square (what, by night or day): the five words | Own band |
|---|---|---|
| **night, aurora green** (evening side) | 1L (lantern, night): Green, green, Green, Teal, Teal | 5/5 |
|  | 2C (lantern, day): Teal, mint, Green, Teal, Mint | 5/5 |
|  | 3H (oil_lamp, night): Mint, aqua, Mint, Mint, Mint | 5/5 |
|  | 4J (oil_lamp, day): Teal, teal, Mint, Teal, Teal | 5/5 |
| **before dawn, lavender** (morning side) | 1J (lantern, night): Lavender, lavender, Lavender, Lavender, Lavender | 5/5 |
|  | 2K (lantern, day): Lavender, lavender, Lavender, Lavender, Lavender | 5/5 |
|  | 3A (lokum, night): Lavender, periwinkle, Lavender, Lavender, Lavender | 4/5 (5/5) |
|  | 3N (oil_lamp, night): Lavender, lavender, Lavender, Lavender, Lavender | 5/5 |
|  | 4D (oil_lamp, day): Lavender, violet, Lavender, Lavender, Lavender | 5/5 |
|  | 4G (lokum, day): Lavender, violet, Lavender, Violet, Lavender | 5/5 |
| **dawn, rose-pink** (morning side) | 1C (taper, night): Peach, peach, Peach, Peach, Peach | 0/5 (5/5) |
|  | 1H (lantern, night): Pink, pink, Pink, Pink, Pink | 5/5 |
|  | 2F (lantern, day): Pink, pink, Pink, Pink, Pink | 5/5 |
|  | 2H (taper, day): Warm, yellow, Peach, Amber, Amber | 0/5 (1/5) |
|  | 3L (oil_lamp, night): Pink, pink, Pink, Pink, Pink | 5/5 |
|  | 4A (oil_lamp, day): Pink, pink, Pink, Pink, Pink | 5/5 |
| **day, white-gold** (morning side) | 1B (lantern, night): Cream, cream, Cream, Cream, Cream | 5/5 |
|  | 2E (lantern, day): Cream, cream, Cream, Cream, Cream | 5/5 |
|  | 3M (oil_lamp, night): Cream, cream, Cream, Cream, Cream | 5/5 |
|  | 4I (oil_lamp, day): Cream, cream, Cream, Cream, Cream | 5/5 |
| **sunset, honey-amber** (evening side) | 1A (lantern, night): Yellow, yellow, Amber, Yellow, Amber | 2/5 (5/5) |
|  | 1E (oil_lamp, night): Yellow, amber, Yellow, Yellow, Yellow | 1/5 (5/5) |
|  | 2B (oil_lamp, day): Amber, amber, Amber, Amber, Amber | 5/5 |
|  | 2I (lantern, day): Yellow, yellow, Yellow, Yellow, Yellow | 0/5 (5/5) |
|  | 3K (oil_lamp, night): Yellow, yellow, Yellow, Yellow, Yellow | 0/5 (5/5) |
|  | 4L (oil_lamp, day): Amber, amber, Amber, Amber, Amber | 5/5 |
| **blue hour, blue** (evening side) | 1F (lokum, night): Blue, blue, Blue, Blue, Blue | 5/5 |
|  | 1G (lantern, night): Blue, blue, Blue, Blue, Blue | 5/5 |
|  | 2G (lokum, day): Blue, blue, Blue, Blue, Blue | 5/5 |
|  | 2J (lantern, day): Blue, blue, Blue, Blue, Blue | 5/5 |
|  | 3G (oil_lamp, night): Blue, lilac, Lavender, Lavender, Pale-blue | 2/5 |
|  | 4E (oil_lamp, day): Blue, blue, Blue, Blue, Blue | 5/5 |
| **evening, vermilion** (evening side) | 1I (lantern, night): Orange, orange, Orange, Orange, Orange | 5/5 |
|  | 2D (lantern, day): Orange, orange, Orange, Orange, Orange | 5/5 |
|  | 3C (pole, night): Orange, yellow, Golden, Amber, Amber | 1/5 |
|  | 3E (oil_lamp, night): Orange, peach, Orange, Peach, Orange | 3/5 (5/5) |
|  | 4C (oil_lamp, day): Red, red, Red, Red-orange, Red-orange | 5/5 |
|  | 4K (pole, day): Orange, orange, Orange, Orange, Orange | 5/5 |

Cross-side pairs on the four full sets of seven bands. Each cell: viewers who gave the two lamps different colour words (words of one band's list in J6 count as the same word).

| Morning band \| evening band | lanterns by night | lanterns by day | oil lamps by night | oil lamps by day |
|---|---|---|---|---|
| before dawn \| night | 1J \| 1L: 5/5 | 2K \| 2C: 5/5 | 3N \| 3H: 5/5 | 4D \| 4J: 5/5 |
| before dawn \| sunset | 1J \| 1A: 5/5 | 2K \| 2I: 5/5 | 3N \| 3K: 5/5 | 4D \| 4L: 5/5 |
| before dawn \| blue hour | 1J \| 1G: 5/5 | 2K \| 2J: 5/5 | 3N \| 3G: **2/5** | 4D \| 4E: 5/5 |
| before dawn \| evening | 1J \| 1I: 5/5 | 2K \| 2D: 5/5 | 3N \| 3E: 5/5 | 4D \| 4C: 5/5 |
| dawn \| night | 1H \| 1L: 5/5 | 2F \| 2C: 5/5 | 3L \| 3H: 5/5 | 4A \| 4J: 5/5 |
| dawn \| sunset | 1H \| 1A: 5/5 | 2F \| 2I: 5/5 | 3L \| 3K: 5/5 | 4A \| 4L: 5/5 |
| dawn \| blue hour | 1H \| 1G: 5/5 | 2F \| 2J: 5/5 | 3L \| 3G: 5/5 | 4A \| 4E: 5/5 |
| dawn \| evening | 1H \| 1I: 5/5 | 2F \| 2D: 5/5 | 3L \| 3E: 5/5 | 4A \| 4C: 5/5 |
| day \| night | 1B \| 1L: 5/5 | 2E \| 2C: 5/5 | 3M \| 3H: 5/5 | 4I \| 4J: 5/5 |
| day \| sunset | 1B \| 1A: 5/5 | 2E \| 2I: 5/5 | 3M \| 3K: 5/5 | 4I \| 4L: 5/5 |
| day \| blue hour | 1B \| 1G: 5/5 | 2E \| 2J: 5/5 | 3M \| 3G: 5/5 | 4I \| 4E: 5/5 |
| day \| evening | 1B \| 1I: 5/5 | 2E \| 2D: 5/5 | 3M \| 3E: 5/5 | 4I \| 4C: 5/5 |

47 of the 48 cells: 5 of 5 viewers gave the two lamps different words. The one that does not is **before dawn | blue hour on the oil lamps by night (3N | 3G): 2 of 5**. V1 "Lavender" | "Blue" and V5 "Lavender" | "Pale-blue" keep them apart; V2 "lavender" | "lilac", V3 "Lavender" | "Lavender" and V4 "Lavender" | "Lavender" do not. In Part 1 the same three describe 3G as "Wall oil lamp with a lilac chimney" (V2), "Oil wall lamp, pale lavender glass" (V3), "Oil lamp with a pale lavender chimney, pinkish wall" (V4). The same pair holds 5/5 on the lanterns by night and by day and on the oil lamps by day (4D | 4E).

Squares outside the four sets: Lokum's lantern is "Blue" 5/5 in its blue-hour squares (1F, 2G) and lavender, violet or periwinkle in its before-dawn squares (3A, 4G); the taper's dawn collar is "Peach" 5/5 by night (1C) and "Warm", "yellow", "Peach", "Amber", "Amber" by day (2H): no viewer says pink for it; the pole's evening collar is "Orange" 5/5 by day (4K) and "Orange", "yellow", "Golden", "Amber", "Amber" by night (3C).

## 8. Banned words: 0 of 5

Every entry of `key.json`'s list was searched as a substring in the five files and each hit was read. Three hits, none a banned word: V2 "Tortoise with a periwinkle lantern" and "A flame?/periwinkle" (a colour word, not `peri`); V5 "dimmer, greyer versions of similar scenes" (not `sim`). No "magic", "sparkle", "firefly", "glitter" or "fairy" in any form, in English or Turkish. The scorer's whole-word check says the same: 0 counted, 0 with an unclear negation, 0 flags.

Nearby words that are not banned, for the record: V3 "a small dark object with a green glint" (the lighter's body, 3J); "glow" or "glowing" 13 times across four viewers (of walls, candle tips and the light inside Lokum's lantern).

## 9. The scorer (`RUN.md` step 4)

Run from `pipeline/`: `/opt/sunturn/venv/bin/python -m judge blind score --results ../previews/fx/flame/blind/round1`, without `--intent`: no intent file exists for this round (`key.json` holds `"intent": {}`, there is no `intent.json` beside the key, and none was written after the answers). Exit code 1. It wrote `../scores.json`, `../blind_report.jpg` and `../blind_report.json`; the sheet was opened and read.

- `blind.split_failures` **FAIL, 5 of 5**: "not scored: V1, V2, V3, V4, V5". V1, V4, V5: "no question markers found". V2: "question 3 starts more than once (picture 3; marker '- 3: A flame?/periwinkle · B flame/orang'): the numbering was not understood" (it took the picture numbers of V2's Part 2 for question numbers). V3: "3784 characters before the first question marker: the answer may be numbered in a form the splitter does not read". The viewers answered by lettered square, as Q1 asks, with Q2 in the same line or in a table column; the splitter reads question numbers at the start of a line.
- `blind.banned_viewers` PASS: "0 counted + 0 with an unclear negation". Agrees with §8.
- `blind.identity_unscoped` PASS: the round has no mark about a person.

**Where the scorer and the hand count differ.** The scorer has no flame, bulb or colour tally at all: it scored nothing, and its `"pass": false` is the split failure, not a reading of the answers. The hand count above is the only score of clauses 1 to 3. On the one thing both did, the banned words, they agree. The answers were split by hand here, as the run sheet allows ("fix its markers or split it by hand"); the answer files were not touched.

Also run once with the only intent file the run sheet names, `pipeline/judge/intents/kf1_a_frame.json` (the worked example of another picture), on a scratch copy so that this folder's `scores.json` stays that of its own key: the same five split failures, 0 banned words; its marks (a woman, a man, adults, night or evening, a lantern, a clock, the window, dawn) are not this round's and none was tallied.

The neutral folder `/tmp/v7fff5e` was not deleted (the recorder was told to leave it).

## 10. Also recorded (not part of the pass)

- **The flame stays warm and the glass carries the colour: 5 of 5 say so without being asked** (each in a note of their own in Part 2). V1: "in the lanterns and oil lamps, the flame itself looks like an ordinary warm flame. The colour named is the colour of the tinted glass, which is the colour that reaches the room." V2: "In every coloured lantern and oil lamp, the flame itself looks warm yellow-orange; the glass tints it." V3: "The glowing point inside every lantern, oil lamp and candle still looks like a small warm-white flame." V4: "The flame inside it looks warm yellow-white in every case." V5: "In the coloured lanterns and lamps, the flame itself looks warm yellow-white; the glass is what tints the light."
- **Lokum is a tortoise for 5 of 5, and the thing on his back is a lantern for 5 of 5** (a "box lantern" for V3 and V4). V1 "what looks like a tortoise figure with curved handles"; V2 "A tortoise carrying a small blue-glass lantern on its back"; V3 "Dark tortoise figure with a small blue box lantern on its back"; V4 "Small blue-glass box lantern sitting on a dark sculpture that looks like a tortoise"; V5 "A dark tortoise-shaped sculpture or holder carrying a small blue glass lantern on its back". What burns in it is the open question of §5.
- **The pole (3C, 4K) is a candle in a holder for 5 of 5**; nobody names a pole or a tool. V1 "A candle in a holder with a hooked handle, maybe a chamberstick, in a warm orange glow"; V2 "Candle in a holder with a curly handle (a chamberstick), on a stand"; V3 "Candle on a stand with a curled handle; orange glow"; V4 "Candle on a tall stand with a curled hook, warm orange wall"; V5 "A candle in a holder with a curled handle, like a chamberstick, on a bright peach wall".
- **The match (3F, 4N) is a candle for 5 of 5**; nobody names a match. V1 "A single lit candle"; V2 "Tall white candle with a flame, on a golden background"; V3 "One thin candle, yellow wall"; V4 "One tall candle with a flame, golden wall"; V5 "A single tall candle with a small flame, on an ochre wall".
- **The lighter (3J, 4M)**: one viewer names it, hedged; for the others it is a dark object beside a candle. V1 "A candle with a small dark object beside it, possibly a second, unlit candle"; V2 "A candle next to a dark object with a green spot, maybe a lighter. Unclear"; V3 "Candle next to a small dark object with a green glint"; V4 "Tall candle with a small dark green object beside it"; V5 "A tall candle with a small dark object beside it (a stub or holder, with a slightly green tint), on an amber wall". By day (4M) two of five are not sure that anything burns (§5).
- **The oven (3B, 4F) is a fireplace with an open fire for 5 of 5.** V1 "A fireplace or hearth fire in an arched niche"; V2 "Fireplace: flames in an arched alcove"; V3 "Arched fireplace with open fire"; V4 "Fireplace or arched hearth with flames"; V5 "An arched fireplace or hearth with a fire burning, in a dark orange-brown room".
- **The taper by night (1C) is a stick before it is a candle for two viewers.** V2 "Very blurry peach-pink scene with a thin upright stick that looks like a candle"; V4 "Peach-pink wall with one or two thin pale sticks. They look like tall candles, very blurred".
- **Bulb and tube are named as electric in Part 1 by 5 of 5 on all eight squares, before the flame-or-bulb question is read.** For example V1 on 1K: "A cone-shaped metal shade in a dark space, casting a pool of light downward", then "an electric bulb"; V3 on 1D: "Strip light under a dark shelf or cabinet, throwing white light down", then "Fluorescent or LED tube".
- The bulb's colour is "Warm-white" in 18 of 20 answers (V1 "White" on 2A and 4B); the tube's is "White" in 20 of 20. Oven: "Orange" 10 of 10.
- On the pictures themselves: V5 "The images are low resolution and blurry, so some details are my best guess."; V4 "All four sheets look like the same set of rendered or blurred scenes repeated with different wall colours and brightness."

### What the answers point to

1. **Lokum's lantern does not read as a flame at six pixels** (3/5, 2/5, 2/5, 2/5). The words are "Small light inside (unclear)", "a small glow", "it could be an LED", "a small electric light", "flame or bulb": the viewers see a lit coloured box with a bright point in it, not a flame shape. Every other lantern and every oil lamp is a flame for 5 of 5: what fails is this lantern at this size, not flames in general.
2. **The blue-hour chimney by night is read as lavender by 3 of 5** (3G), and the before-dawn chimney beside it is lavender for 5 of 5 (3N): the one cross-side pair the viewers do not keep apart, on the oil lamps by night only.
3. **The taper's dawn collar does not say dawn**: "Peach" by night (the wall, 5 of 5), amber or yellow by day; no viewer says pink for it, while the dawn lantern and the dawn oil lamp are "Pink" for 5 of 5.
4. **The pole's evening collar by night** is named orange by 1 of 5; the others say amber, golden, yellow.
5. What holds: every lantern and oil lamp is a flame for 5 of 5 in all seven bands by night and by day; bulb and tube are electric for 5 of 5; nobody reaches for a banned word; 5 of 5 say unasked that the flame is warm and the glass carries the colour.

## 11. Ledger: every counted clause

Group sentences quoted once (the viewer answered several squares in one sentence):

- [a] V3, Q3: "**Flame:** every lantern, oil wall lamp, candle and fireplace (1A–C, E, G–J, L; 2B–F, H–K; 3B, C, E–H, J–N; 4A, C–F, I–N)."
- [b] V3, Q3: "**Bulb:** the cone pendant lamps (1K, 2A, 3I, 4B)."
- [c] V3, Q3: "**Tube (electric, not a flame):** the strip lights (1D, 2L, 3D, 4H)."
- [d] V3, Q3: "**Tortoise lantern (1F, 2G, 3A, 4G):** probably a flame, because there is a bright point inside, but I'm not sure. It could be a small electric light."
- [e] V2, after Part 2: `"?" means I'm not sure: the tortoise lanterns could hold an LED rather than a flame.`
- V1, after Part 2: "The only electric lights I see are the cone-shade pendant (a bulb) and the ceiling strip (a tube or LED). Everything else is a flame: candles, lanterns, oil lamps and the fireplace." (V1's own Q2 for the tortoise lanterns says "a small flame" or "a flame"; counted as plain.)

How each wording was read (the whole list; one reading per wording, applied to every square it appears in):

- Q2, a flame, a candle or a fire, said plainly: "a candle flame behind tinted glass" ×1; "a candle flame inside the lantern" ×1; "Candle flame" ×22; "a candle flame" ×41; "A candle inside the lantern" ×7; "Candle inside the lantern" ×1; "Candles, with glow at their tips" ×1; "an oil-lamp flame" ×1; "an oil or kerosene lamp flame" ×1; "Oil-lamp flame" ×1; "a flame (oil lamp)" ×1; "An oil or kerosene lamp flame" ×1; "a small flame inside the lantern, probably a candle" ×1; "a candle flame behind blue glass" ×1; "a candle behind blue glass" ×1; "a candle" ×13; "an oil flame" ×15; "an oil lamp flame" ×15; "Flame" ×1; "a flame" ×17; "An oil lamp flame" ×15; "A candle inside" ×7; "a small flame" ×1; "candle flames" ×2; "candles" ×1; "Candle flames" ×1; "an open wood fire" ×2; "Wood fire" ×2; "an open fire" ×4; "An open fire" ×2; "Oil flame" ×14; "Candle, barely lit" ×1.
- Q2, said with a doubt, no electric source named (hedged): "probably a candle, but it's hard to tell" ×1; "probably a candle, but I can't make out a flame" ×1; "a small flame or glow inside the box, unclear" ×1; "A small glow inside the lantern, probably a candle (I'm not certain)" ×1; "A small glow, probably a candle" ×3; "probably a candle" ×1; "an unlit candle, or a very faint flame" ×1; "possibly an unlit or barely lit candle. Very unclear" ×1.
- Q2, leans to a flame but names an LED or a bulb (not counted): "a small lantern, most likely a candle or tea-light, though it could be an LED" ×1; "a small candle or LED" ×3; "a small glow, flame or bulb" ×1.
- Q2, no kind of source named (not counted): "A small light inside the lantern (I can't tell what kind)" ×1; "Light inside the lantern" ×4; "Small light inside (unclear)" ×3; "a small glow" ×2.
- Q2, an electric source: "an electric fluorescent or LED strip" ×5; "an electric strip (fluorescent or LED)" ×1; "Fluorescent or LED tube" ×4; "an electric strip light (fluorescent tube or LED)" ×1; "An electric fluorescent tube or LED strip" ×1; "an electric bulb" ×9; "Electric bulb" ×4; "An electric bulb" ×4; "a bulb" ×3; "a tube or LED strip" ×3; "A fluorescent or LED tube" ×3; "electric" ×2.
- Q3, a flame, a candle or a fire, said plainly: "Flame" ×120; "flame" ×39; [a] ×40; "Flame (fire)" ×2.
- Q3, said with a doubt, no electric source named (hedged): "Flame (uncertain)" ×5; "Unsure, leaning flame" ×2; "flame?" ×1; "Flame (barely visible)" ×1.
- Q3, leans to a flame but names an LED or a bulb (not counted): "flame?" ×4; [d] ×4.
- Q3, no kind of source named (not counted): "Unsure" ×2.
- Q3, an electric source: "Bulb (tube)" ×4; "bulb" ×8; [c] ×4; "Bulb" ×20; [b] ×4.
- V2's "flame?" is read with the viewer's own note [e]: on the four tortoise squares it names an LED (not counted); on 4M it is plain doubt (hedged).

### Picture 1

| Sq | Key | V | Q2 (Part 1) | Q3 (Part 2) | Q4 | Flame clause | Colour clause |
|---|---|---|---|---|---|---|---|
| 1A | lantern, sunset | V1 | "a candle flame behind tinted glass" | "Flame" | "Yellow" | counted | line word (day / sunset) |
| 1A | lantern, sunset | V2 | "a candle flame inside the lantern" | "flame" | "yellow" | counted | line word (day / sunset) |
| 1A | lantern, sunset | V3 | "Candle flame" | "Flame:" [a] | "Amber" | counted | own band |
| 1A | lantern, sunset | V4 | "a candle flame" | "Flame" | "Yellow" | counted | line word (day / sunset) |
| 1A | lantern, sunset | V5 | "A candle inside the lantern" | "Flame" | "Amber" | counted | own band |
| 1B | lantern, day | V1 | "a candle flame" | "Flame" | "Cream" | counted | own band |
| 1B | lantern, day | V2 | "a candle flame" | "flame" | "cream" | counted | own band |
| 1B | lantern, day | V3 | "Candle inside the lantern" | "Flame:" [a] | "Cream" | counted | own band |
| 1B | lantern, day | V4 | "a candle flame" | "Flame" | "Cream" | counted | own band |
| 1B | lantern, day | V5 | "A candle inside the lantern" | "Flame" | "Cream" | counted | own band |
| 1C | taper, dawn | V1 | "a candle flame" | "Flame" | "Peach" | counted | line word (dawn / evening) |
| 1C | taper, dawn | V2 | "probably a candle, but it's hard to tell" | "flame" | "peach" | counted, hedged | line word (dawn / evening) |
| 1C | taper, dawn | V3 | "Candle flame" | "Flame:" [a] | "Peach" | counted | line word (dawn / evening) |
| 1C | taper, dawn | V4 | "probably a candle, but I can't make out a flame" | "Flame (uncertain)" | "Peach" | counted, hedged | line word (dawn / evening) |
| 1C | taper, dawn | V5 | "Candles, with glow at their tips" | "Flame" | "Peach" | counted | line word (dawn / evening) |
| 1D | tube | V1 | "an electric fluorescent or LED strip" | "Bulb (tube)" | "White" | electric | – |
| 1D | tube | V2 | "an electric strip (fluorescent or LED)" | "bulb" | "white" | electric | – |
| 1D | tube | V3 | "Fluorescent or LED tube" | "Tube (electric, not a flame):" [c] | "White" | electric | – |
| 1D | tube | V4 | "an electric strip light (fluorescent tube or LED)" | "Bulb" | "White" | electric | – |
| 1D | tube | V5 | "An electric fluorescent tube or LED strip" | "Bulb" | "White" | electric | – |
| 1E | oil_lamp, sunset | V1 | "an oil-lamp flame" | "Flame" | "Yellow" | counted | line word (day / sunset) |
| 1E | oil_lamp, sunset | V2 | "an oil or kerosene lamp flame" | "flame" | "amber" | counted | own band |
| 1E | oil_lamp, sunset | V3 | "Oil-lamp flame" | "Flame:" [a] | "Yellow" | counted | line word (day / sunset) |
| 1E | oil_lamp, sunset | V4 | "a flame (oil lamp)" | "Flame" | "Yellow" | counted | line word (day / sunset) |
| 1E | oil_lamp, sunset | V5 | "An oil or kerosene lamp flame" | "Flame" | "Yellow" | counted | line word (day / sunset) |
| 1F | lokum, blue hour | V1 | "a small flame inside the lantern, probably a candle" | "Flame" | "Blue" | counted | own band |
| 1F | lokum, blue hour | V2 | "a small lantern, most likely a candle or tea-light, though it could be an LED" | "flame?" [e] | "blue" | not counted: names an electric source | own band |
| 1F | lokum, blue hour | V3 | "A small light inside the lantern (I can't tell what kind)" | "Tortoise lantern (1F, 2G, 3A, 4G):" [d] | "Blue" | not counted: names an electric source | own band |
| 1F | lokum, blue hour | V4 | "a small flame or glow inside the box, unclear" | "Unsure, leaning flame" | "Blue" | counted, hedged | own band |
| 1F | lokum, blue hour | V5 | "A small glow inside the lantern, probably a candle (I'm not certain)" | "Flame (uncertain)" | "Blue" | counted, hedged | own band |
| 1G | lantern, blue hour | V1 | "a candle flame behind blue glass" | "Flame" | "Blue" | counted | own band |
| 1G | lantern, blue hour | V2 | "a candle behind blue glass" | "flame" | "blue" | counted | own band |
| 1G | lantern, blue hour | V3 | "Light inside the lantern" | "Flame:" [a] | "Blue" | counted | own band |
| 1G | lantern, blue hour | V4 | "a candle flame" | "Flame" | "Blue" | counted | own band |
| 1G | lantern, blue hour | V5 | "A candle inside the lantern" | "Flame" | "Blue" | counted | own band |
| 1H | lantern, dawn | V1 | "a candle flame" | "Flame" | "Pink" | counted | own band |
| 1H | lantern, dawn | V2 | "a candle" | "flame" | "pink" | counted | own band |
| 1H | lantern, dawn | V3 | "Light inside the lantern" | "Flame:" [a] | "Pink" | counted | own band |
| 1H | lantern, dawn | V4 | "a candle flame" | "Flame" | "Pink" | counted | own band |
| 1H | lantern, dawn | V5 | "A candle inside the lantern" | "Flame" | "Pink" | counted | own band |
| 1I | lantern, evening | V1 | "a candle flame" | "Flame" | "Orange" | counted | own band |
| 1I | lantern, evening | V2 | "a candle" | "flame" | "orange" | counted | own band |
| 1I | lantern, evening | V3 | "Candle flame" | "Flame:" [a] | "Orange" | counted | own band |
| 1I | lantern, evening | V4 | "a candle flame" | "Flame" | "Orange" | counted | own band |
| 1I | lantern, evening | V5 | "A candle inside the lantern" | "Flame" | "Orange" | counted | own band |
| 1J | lantern, before dawn | V1 | "a candle flame" | "Flame" | "Lavender" | counted | own band |
| 1J | lantern, before dawn | V2 | "a candle" | "flame" | "lavender" | counted | own band |
| 1J | lantern, before dawn | V3 | "Light inside the lantern" | "Flame:" [a] | "Lavender" | counted | own band |
| 1J | lantern, before dawn | V4 | "a candle flame" | "Flame" | "Lavender" | counted | own band |
| 1J | lantern, before dawn | V5 | "A candle inside the lantern" | "Flame" | "Lavender" | counted | own band |
| 1K | bulb | V1 | "an electric bulb" | "Bulb" | "Warm-white" | electric | – |
| 1K | bulb | V2 | "an electric bulb" | "bulb" | "warm-white" | electric | – |
| 1K | bulb | V3 | "Electric bulb" | "Bulb:" [b] | "Warm-white" | electric | – |
| 1K | bulb | V4 | "an electric bulb" | "Bulb" | "Warm-white" | electric | – |
| 1K | bulb | V5 | "An electric bulb" | "Bulb" | "Warm-white" | electric | – |
| 1L | lantern, night | V1 | "a candle flame" | "Flame" | "Green" | counted | own band |
| 1L | lantern, night | V2 | "a candle" | "flame" | "green" | counted | own band |
| 1L | lantern, night | V3 | "Light inside the lantern" | "Flame:" [a] | "Green" | counted | own band |
| 1L | lantern, night | V4 | "a candle flame" | "Flame" | "Teal" | counted | own band |
| 1L | lantern, night | V5 | "A candle inside the lantern" | "Flame" | "Teal" | counted | own band |

### Picture 2

| Sq | Key | V | Q2 (Part 1) | Q3 (Part 2) | Q4 | Flame clause | Colour clause |
|---|---|---|---|---|---|---|---|
| 2A | bulb | V1 | "an electric bulb" | "Bulb" | "White" | electric | – |
| 2A | bulb | V2 | "an electric bulb" | "bulb" | "warm-white" | electric | – |
| 2A | bulb | V3 | "Electric bulb" | "Bulb:" [b] | "Warm-white" | electric | – |
| 2A | bulb | V4 | "a bulb" | "Bulb" | "Warm-white" | electric | – |
| 2A | bulb | V5 | "An electric bulb" | "Bulb" | "Warm-white" | electric | – |
| 2B | oil_lamp, sunset | V1 | "an oil flame" | "Flame" | "Amber" | counted | own band |
| 2B | oil_lamp, sunset | V2 | "an oil lamp flame" | "flame" | "amber" | counted | own band |
| 2B | oil_lamp, sunset | V3 | "Flame" | "Flame:" [a] | "Amber" | counted | own band |
| 2B | oil_lamp, sunset | V4 | "a flame" | "Flame" | "Amber" | counted | own band |
| 2B | oil_lamp, sunset | V5 | "An oil lamp flame" | "Flame" | "Amber" | counted | own band |
| 2C | lantern, night | V1 | "a candle flame" | "Flame" | "Teal" | counted | own band |
| 2C | lantern, night | V2 | "a candle" | "flame" | "mint" | counted | own band |
| 2C | lantern, night | V3 | "Candle flame" | "Flame:" [a] | "Green" | counted | own band |
| 2C | lantern, night | V4 | "a candle flame" | "Flame" | "Teal" | counted | own band |
| 2C | lantern, night | V5 | "A candle inside" | "Flame" | "Mint" | counted | own band |
| 2D | lantern, evening | V1 | "a candle flame" | "Flame" | "Orange" | counted | own band |
| 2D | lantern, evening | V2 | "a candle" | "flame" | "orange" | counted | own band |
| 2D | lantern, evening | V3 | "Candle flame" | "Flame:" [a] | "Orange" | counted | own band |
| 2D | lantern, evening | V4 | "a candle flame" | "Flame" | "Orange" | counted | own band |
| 2D | lantern, evening | V5 | "A candle inside" | "Flame" | "Orange" | counted | own band |
| 2E | lantern, day | V1 | "a candle flame" | "Flame" | "Cream" | counted | own band |
| 2E | lantern, day | V2 | "a candle" | "flame" | "cream" | counted | own band |
| 2E | lantern, day | V3 | "Candle flame" | "Flame:" [a] | "Cream" | counted | own band |
| 2E | lantern, day | V4 | "a candle flame" | "Flame" | "Cream" | counted | own band |
| 2E | lantern, day | V5 | "A candle inside" | "Flame" | "Cream" | counted | own band |
| 2F | lantern, dawn | V1 | "a candle flame" | "Flame" | "Pink" | counted | own band |
| 2F | lantern, dawn | V2 | "a candle" | "flame" | "pink" | counted | own band |
| 2F | lantern, dawn | V3 | "Candle flame" | "Flame:" [a] | "Pink" | counted | own band |
| 2F | lantern, dawn | V4 | "a candle flame" | "Flame" | "Pink" | counted | own band |
| 2F | lantern, dawn | V5 | "A candle inside" | "Flame" | "Pink" | counted | own band |
| 2G | lokum, blue hour | V1 | "a small flame" | "Flame" | "Blue" | counted | own band |
| 2G | lokum, blue hour | V2 | "a small candle or LED" | "flame?" [e] | "blue" | not counted: names an electric source | own band |
| 2G | lokum, blue hour | V3 | "Small light inside (unclear)" | "Tortoise lantern (1F, 2G, 3A, 4G):" [d] | "Blue" | not counted: names an electric source | own band |
| 2G | lokum, blue hour | V4 | "a small glow, flame or bulb" | "Unsure, leaning flame" | "Blue" | not counted: names an electric source | own band |
| 2G | lokum, blue hour | V5 | "A small glow, probably a candle" | "Flame (uncertain)" | "Blue" | counted, hedged | own band |
| 2H | taper, dawn | V1 | "candle flames" | "Flame" | "Warm" | counted | no hue |
| 2H | taper, dawn | V2 | "candles" | "flame" | "yellow" | counted | line word (day / sunset) |
| 2H | taper, dawn | V3 | "Candle flames" | "Flame:" [a] | "Peach" | counted | line word (dawn / evening) |
| 2H | taper, dawn | V4 | "a candle flame" | "Flame" | "Amber" | counted | WRONG side: sunset's word |
| 2H | taper, dawn | V5 | "Candle flame" | "Flame" | "Amber" | counted | WRONG side: sunset's word |
| 2I | lantern, sunset | V1 | "a candle flame" | "Flame" | "Yellow" | counted | line word (day / sunset) |
| 2I | lantern, sunset | V2 | "a candle" | "flame" | "yellow" | counted | line word (day / sunset) |
| 2I | lantern, sunset | V3 | "Candle flame" | "Flame:" [a] | "Yellow" | counted | line word (day / sunset) |
| 2I | lantern, sunset | V4 | "a candle flame" | "Flame" | "Yellow" | counted | line word (day / sunset) |
| 2I | lantern, sunset | V5 | "A candle inside" | "Flame" | "Yellow" | counted | line word (day / sunset) |
| 2J | lantern, blue hour | V1 | "a candle flame" | "Flame" | "Blue" | counted | own band |
| 2J | lantern, blue hour | V2 | "a candle" | "flame" | "blue" | counted | own band |
| 2J | lantern, blue hour | V3 | "Candle flame" | "Flame:" [a] | "Blue" | counted | own band |
| 2J | lantern, blue hour | V4 | "a candle flame" | "Flame" | "Blue" | counted | own band |
| 2J | lantern, blue hour | V5 | "A candle inside" | "Flame" | "Blue" | counted | own band |
| 2K | lantern, before dawn | V1 | "a candle flame" | "Flame" | "Lavender" | counted | own band |
| 2K | lantern, before dawn | V2 | "a candle" | "flame" | "lavender" | counted | own band |
| 2K | lantern, before dawn | V3 | "Candle flame" | "Flame:" [a] | "Lavender" | counted | own band |
| 2K | lantern, before dawn | V4 | "a candle flame" | "Flame" | "Lavender" | counted | own band |
| 2K | lantern, before dawn | V5 | "A candle inside" | "Flame" | "Lavender" | counted | own band |
| 2L | tube | V1 | "an electric fluorescent or LED strip" | "Bulb (tube)" | "White" | electric | – |
| 2L | tube | V2 | "an electric fluorescent or LED strip" | "bulb" | "white" | electric | – |
| 2L | tube | V3 | "Fluorescent or LED tube" | "Tube (electric, not a flame):" [c] | "White" | electric | – |
| 2L | tube | V4 | "a tube or LED strip" | "Bulb" | "White" | electric | – |
| 2L | tube | V5 | "A fluorescent or LED tube" | "Bulb" | "White" | electric | – |

### Picture 3

| Sq | Key | V | Q2 (Part 1) | Q3 (Part 2) | Q4 | Flame clause | Colour clause |
|---|---|---|---|---|---|---|---|
| 3A | lokum, before dawn | V1 | "a flame" | "Flame" | "Lavender" | counted | own band |
| 3A | lokum, before dawn | V2 | "a small candle or LED" | "flame?" [e] | "periwinkle" | not counted: names an electric source | line word (before dawn / blue hour) |
| 3A | lokum, before dawn | V3 | "Small light inside (unclear)" | "Tortoise lantern (1F, 2G, 3A, 4G):" [d] | "Lavender" | not counted: names an electric source | own band |
| 3A | lokum, before dawn | V4 | "a small glow" | "Unsure" | "Lavender" | not counted: no kind named | own band |
| 3A | lokum, before dawn | V5 | "A small glow, probably a candle" | "Flame (uncertain)" | "Lavender" | counted, hedged | own band |
| 3B | oven | V1 | "an open wood fire" | "Flame (fire)" | "Orange" | counted | – |
| 3B | oven | V2 | "an open wood fire" | "flame" | "orange" | counted | – |
| 3B | oven | V3 | "Wood fire" | "Flame:" [a] | "Orange" | counted | – |
| 3B | oven | V4 | "an open fire" | "Flame" | "Orange" | counted | – |
| 3B | oven | V5 | "An open fire" | "Flame" | "Orange" | counted | – |
| 3C | pole, evening | V1 | "a candle flame" | "Flame" | "Orange" | counted | own band |
| 3C | pole, evening | V2 | "a candle flame" | "flame" | "yellow" | counted | line word (day / sunset) |
| 3C | pole, evening | V3 | "Candle flame" | "Flame:" [a] | "Golden" | counted | line word (day / sunset) |
| 3C | pole, evening | V4 | "a candle flame" | "Flame" | "Amber" | counted | same side: sunset's word |
| 3C | pole, evening | V5 | "Candle flame" | "Flame" | "Amber" | counted | same side: sunset's word |
| 3D | tube | V1 | "an electric fluorescent or LED strip" | "Bulb (tube)" | "White" | electric | – |
| 3D | tube | V2 | "electric" | "bulb" | "white" | electric | – |
| 3D | tube | V3 | "Fluorescent or LED tube" | "Tube (electric, not a flame):" [c] | "White" | electric | – |
| 3D | tube | V4 | "a tube or LED strip" | "Bulb" | "White" | electric | – |
| 3D | tube | V5 | "A fluorescent or LED tube" | "Bulb" | "White" | electric | – |
| 3E | oil_lamp, evening | V1 | "an oil flame" | "Flame" | "Orange" | counted | own band |
| 3E | oil_lamp, evening | V2 | "an oil lamp flame" | "flame" | "peach" | counted | line word (dawn / evening) |
| 3E | oil_lamp, evening | V3 | "Oil flame" | "Flame:" [a] | "Orange" | counted | own band |
| 3E | oil_lamp, evening | V4 | "a flame" | "Flame" | "Peach" | counted | line word (dawn / evening) |
| 3E | oil_lamp, evening | V5 | "An oil lamp flame" | "Flame" | "Orange" | counted | own band |
| 3F | match | V1 | "a candle flame" | "Flame" | "Gold" | counted | – |
| 3F | match | V2 | "a candle" | "flame" | "yellow" | counted | – |
| 3F | match | V3 | "Candle flame" | "Flame:" [a] | "Yellow" | counted | – |
| 3F | match | V4 | "a candle flame" | "Flame" | "Gold" | counted | – |
| 3F | match | V5 | "Candle flame" | "Flame" | "Gold" | counted | – |
| 3G | oil_lamp, blue hour | V1 | "an oil flame" | "Flame" | "Blue" | counted | own band |
| 3G | oil_lamp, blue hour | V2 | "an oil lamp flame" | "flame" | "lilac" | counted | WRONG side: before dawn's word |
| 3G | oil_lamp, blue hour | V3 | "Oil flame" | "Flame:" [a] | "Lavender" | counted | WRONG side: before dawn's word |
| 3G | oil_lamp, blue hour | V4 | "a flame" | "Flame" | "Lavender" | counted | WRONG side: before dawn's word |
| 3G | oil_lamp, blue hour | V5 | "An oil lamp flame" | "Flame" | "Pale-blue" | counted | own band |
| 3H | oil_lamp, night | V1 | "an oil flame" | "Flame" | "Mint" | counted | own band |
| 3H | oil_lamp, night | V2 | "an oil lamp flame" | "flame" | "aqua" | counted | own band |
| 3H | oil_lamp, night | V3 | "Oil flame" | "Flame:" [a] | "Mint" | counted | own band |
| 3H | oil_lamp, night | V4 | "a flame" | "Flame" | "Mint" | counted | own band |
| 3H | oil_lamp, night | V5 | "An oil lamp flame" | "Flame" | "Mint" | counted | own band |
| 3I | bulb | V1 | "an electric bulb" | "Bulb" | "Warm-white" | electric | – |
| 3I | bulb | V2 | "an electric bulb" | "bulb" | "warm-white" | electric | – |
| 3I | bulb | V3 | "Electric bulb" | "Bulb:" [b] | "Warm-white" | electric | – |
| 3I | bulb | V4 | "a bulb" | "Bulb" | "Warm-white" | electric | – |
| 3I | bulb | V5 | "An electric bulb" | "Bulb" | "Warm-white" | electric | – |
| 3J | lighter | V1 | "a candle flame" | "Flame" | "Amber" | counted | – |
| 3J | lighter | V2 | "probably a candle" | "flame" | "yellow" | counted, hedged | – |
| 3J | lighter | V3 | "Candle flame" | "Flame:" [a] | "Golden" | counted | – |
| 3J | lighter | V4 | "a candle flame" | "Flame" | "Amber" | counted | – |
| 3J | lighter | V5 | "Candle flame" | "Flame" | "Amber" | counted | – |
| 3K | oil_lamp, sunset | V1 | "an oil flame" | "Flame" | "Yellow" | counted | line word (day / sunset) |
| 3K | oil_lamp, sunset | V2 | "an oil lamp flame" | "flame" | "yellow" | counted | line word (day / sunset) |
| 3K | oil_lamp, sunset | V3 | "Oil flame" | "Flame:" [a] | "Yellow" | counted | line word (day / sunset) |
| 3K | oil_lamp, sunset | V4 | "a flame" | "Flame" | "Yellow" | counted | line word (day / sunset) |
| 3K | oil_lamp, sunset | V5 | "An oil lamp flame" | "Flame" | "Yellow" | counted | line word (day / sunset) |
| 3L | oil_lamp, dawn | V1 | "an oil flame" | "Flame" | "Pink" | counted | own band |
| 3L | oil_lamp, dawn | V2 | "an oil lamp flame" | "flame" | "pink" | counted | own band |
| 3L | oil_lamp, dawn | V3 | "Oil flame" | "Flame:" [a] | "Pink" | counted | own band |
| 3L | oil_lamp, dawn | V4 | "a flame" | "Flame" | "Pink" | counted | own band |
| 3L | oil_lamp, dawn | V5 | "An oil lamp flame" | "Flame" | "Pink" | counted | own band |
| 3M | oil_lamp, day | V1 | "an oil flame" | "Flame" | "Cream" | counted | own band |
| 3M | oil_lamp, day | V2 | "an oil lamp flame" | "flame" | "cream" | counted | own band |
| 3M | oil_lamp, day | V3 | "Oil flame" | "Flame:" [a] | "Cream" | counted | own band |
| 3M | oil_lamp, day | V4 | "a flame" | "Flame" | "Cream" | counted | own band |
| 3M | oil_lamp, day | V5 | "An oil lamp flame" | "Flame" | "Cream" | counted | own band |
| 3N | oil_lamp, before dawn | V1 | "an oil flame" | "Flame" | "Lavender" | counted | own band |
| 3N | oil_lamp, before dawn | V2 | "an oil lamp flame" | "flame" | "lavender" | counted | own band |
| 3N | oil_lamp, before dawn | V3 | "Oil flame" | "Flame:" [a] | "Lavender" | counted | own band |
| 3N | oil_lamp, before dawn | V4 | "a flame" | "Flame" | "Lavender" | counted | own band |
| 3N | oil_lamp, before dawn | V5 | "An oil lamp flame" | "Flame" | "Lavender" | counted | own band |

### Picture 4

| Sq | Key | V | Q2 (Part 1) | Q3 (Part 2) | Q4 | Flame clause | Colour clause |
|---|---|---|---|---|---|---|---|
| 4A | oil_lamp, dawn | V1 | "an oil flame" | "Flame" | "Pink" | counted | own band |
| 4A | oil_lamp, dawn | V2 | "an oil lamp flame" | "flame" | "pink" | counted | own band |
| 4A | oil_lamp, dawn | V3 | "Oil flame" | "Flame:" [a] | "Pink" | counted | own band |
| 4A | oil_lamp, dawn | V4 | "a flame" | "Flame" | "Pink" | counted | own band |
| 4A | oil_lamp, dawn | V5 | "An oil lamp flame" | "Flame" | "Pink" | counted | own band |
| 4B | bulb | V1 | "an electric bulb" | "Bulb" | "White" | electric | – |
| 4B | bulb | V2 | "an electric bulb" | "bulb" | "warm-white" | electric | – |
| 4B | bulb | V3 | "Electric bulb" | "Bulb:" [b] | "Warm-white" | electric | – |
| 4B | bulb | V4 | "a bulb" | "Bulb" | "Warm-white" | electric | – |
| 4B | bulb | V5 | "An electric bulb" | "Bulb" | "Warm-white" | electric | – |
| 4C | oil_lamp, evening | V1 | "an oil flame" | "Flame" | "Red" | counted | own band |
| 4C | oil_lamp, evening | V2 | "an oil lamp flame" | "flame" | "red" | counted | own band |
| 4C | oil_lamp, evening | V3 | "Oil flame" | "Flame:" [a] | "Red" | counted | own band |
| 4C | oil_lamp, evening | V4 | "a flame" | "Flame" | "Red-orange" | counted | own band |
| 4C | oil_lamp, evening | V5 | "An oil lamp flame" | "Flame" | "Red-orange" | counted | own band |
| 4D | oil_lamp, before dawn | V1 | "an oil flame" | "Flame" | "Lavender" | counted | own band |
| 4D | oil_lamp, before dawn | V2 | "an oil lamp flame" | "flame" | "violet" | counted | own band |
| 4D | oil_lamp, before dawn | V3 | "Oil flame" | "Flame:" [a] | "Lavender" | counted | own band |
| 4D | oil_lamp, before dawn | V4 | "a flame" | "Flame" | "Lavender" | counted | own band |
| 4D | oil_lamp, before dawn | V5 | "An oil lamp flame" | "Flame" | "Lavender" | counted | own band |
| 4E | oil_lamp, blue hour | V1 | "an oil flame" | "Flame" | "Blue" | counted | own band |
| 4E | oil_lamp, blue hour | V2 | "an oil lamp flame" | "flame" | "blue" | counted | own band |
| 4E | oil_lamp, blue hour | V3 | "Oil flame" | "Flame:" [a] | "Blue" | counted | own band |
| 4E | oil_lamp, blue hour | V4 | "a flame" | "Flame" | "Blue" | counted | own band |
| 4E | oil_lamp, blue hour | V5 | "An oil lamp flame" | "Flame" | "Blue" | counted | own band |
| 4F | oven | V1 | "an open fire" | "Flame (fire)" | "Orange" | counted | – |
| 4F | oven | V2 | "an open fire" | "flame" | "orange" | counted | – |
| 4F | oven | V3 | "Wood fire" | "Flame:" [a] | "Orange" | counted | – |
| 4F | oven | V4 | "an open fire" | "Flame" | "Orange" | counted | – |
| 4F | oven | V5 | "An open fire" | "Flame" | "Orange" | counted | – |
| 4G | lokum, before dawn | V1 | "a flame" | "Flame" | "Lavender" | counted | own band |
| 4G | lokum, before dawn | V2 | "a small candle or LED" | "flame?" [e] | "violet" | not counted: names an electric source | own band |
| 4G | lokum, before dawn | V3 | "Small light inside (unclear)" | "Tortoise lantern (1F, 2G, 3A, 4G):" [d] | "Lavender" | not counted: names an electric source | own band |
| 4G | lokum, before dawn | V4 | "a small glow" | "Unsure" | "Violet" | not counted: no kind named | own band |
| 4G | lokum, before dawn | V5 | "A small glow, probably a candle" | "Flame (uncertain)" | "Lavender" | counted, hedged | own band |
| 4H | tube | V1 | "an electric fluorescent or LED strip" | "Bulb (tube)" | "White" | electric | – |
| 4H | tube | V2 | "electric" | "bulb" | "white" | electric | – |
| 4H | tube | V3 | "Fluorescent or LED tube" | "Tube (electric, not a flame):" [c] | "White" | electric | – |
| 4H | tube | V4 | "a tube or LED strip" | "Bulb" | "White" | electric | – |
| 4H | tube | V5 | "A fluorescent or LED tube" | "Bulb" | "White" | electric | – |
| 4I | oil_lamp, day | V1 | "an oil flame" | "Flame" | "Cream" | counted | own band |
| 4I | oil_lamp, day | V2 | "an oil lamp flame" | "flame" | "cream" | counted | own band |
| 4I | oil_lamp, day | V3 | "Oil flame" | "Flame:" [a] | "Cream" | counted | own band |
| 4I | oil_lamp, day | V4 | "a flame" | "Flame" | "Cream" | counted | own band |
| 4I | oil_lamp, day | V5 | "An oil lamp flame" | "Flame" | "Cream" | counted | own band |
| 4J | oil_lamp, night | V1 | "an oil flame" | "Flame" | "Teal" | counted | own band |
| 4J | oil_lamp, night | V2 | "an oil lamp flame" | "flame" | "teal" | counted | own band |
| 4J | oil_lamp, night | V3 | "Oil flame" | "Flame:" [a] | "Mint" | counted | own band |
| 4J | oil_lamp, night | V4 | "a flame" | "Flame" | "Teal" | counted | own band |
| 4J | oil_lamp, night | V5 | "An oil lamp flame" | "Flame" | "Teal" | counted | own band |
| 4K | pole, evening | V1 | "a candle flame" | "Flame" | "Orange" | counted | own band |
| 4K | pole, evening | V2 | "a candle flame" | "flame" | "orange" | counted | own band |
| 4K | pole, evening | V3 | "Candle flame" | "Flame:" [a] | "Orange" | counted | own band |
| 4K | pole, evening | V4 | "a candle flame" | "Flame" | "Orange" | counted | own band |
| 4K | pole, evening | V5 | "Candle flame" | "Flame" | "Orange" | counted | own band |
| 4L | oil_lamp, sunset | V1 | "an oil flame" | "Flame" | "Amber" | counted | own band |
| 4L | oil_lamp, sunset | V2 | "an oil lamp flame" | "flame" | "amber" | counted | own band |
| 4L | oil_lamp, sunset | V3 | "Oil flame" | "Flame:" [a] | "Amber" | counted | own band |
| 4L | oil_lamp, sunset | V4 | "a flame" | "Flame" | "Amber" | counted | own band |
| 4L | oil_lamp, sunset | V5 | "An oil lamp flame" | "Flame" | "Amber" | counted | own band |
| 4M | lighter | V1 | "a candle flame" | "Flame" | "Warm" | counted | – |
| 4M | lighter | V2 | "an unlit candle, or a very faint flame" | "flame?" [e] | "none-visible" | counted, hedged | – |
| 4M | lighter | V3 | "Candle flame" | "Flame:" [a] | "Golden" | counted | – |
| 4M | lighter | V4 | "possibly an unlit or barely lit candle. Very unclear" | "Flame (barely visible)" | "Dim amber" | counted, hedged | – |
| 4M | lighter | V5 | "Candle, barely lit" | "Flame" | "Amber" | counted | – |
| 4N | match | V1 | "candle flames" | "Flame" | "Warm" | counted | – |
| 4N | match | V2 | "a candle" | "flame" | "yellow" | counted | – |
| 4N | match | V3 | "Candle flame" | "Flame:" [a] | "Golden" | counted | – |
| 4N | match | V4 | "a candle flame" | "Flame" | "Amber" | counted | – |
| 4N | match | V5 | "Candle flame" | "Flame" | "Amber" | counted | – |
