# Karaltı look-dev, phase 1 — revision 2 (2026-11-28, after the adversarial review)

Kısaca (TR): Bedenler artık Lale'nin iskelet adlarıyla kurulmuş bir iskelete bağlı ve onunla pozlanıyor; canlı ve
karaltı aynı örgü, aynı kemik, aynı boy. Etekten ayak çıkmıyor (geometrik denetim + göz). Üç-çeyrek görünüşte
"maymun" genişliği 1,96'dan 1,23 kata indi. Rahmi'nin takke kenarı ve boynu profilde okunuyor; Cevdet'in yumruğu bir
kapıya dönük, yüzünün bir kol boyu önünde. Kadife kenarı 20:00'de tutuyor, 05:17'de az farkla tutmuyor. Eşleştirme
testi için iki karaltı daha (Hilmi, Meliha) ve bir "delik" merdiveni hazır. Kör test hâlâ yapılmadı.

Tool: `pipeline/_explore/karalti/lookdev.py` (+ `sheets.py`, README). Every figure is measured on the game-size image
(`*_1x.png`, 117 px/m) with the emission-id mask beside it. All numbers below are copied from the `.json` files.

## The judged pictures (1.5×, 24 samples each — the `.json` now records the beauty pass's samples, 24)

| File | What |
|---|---|
| `p1_malzemeler_2000.png` (+ `_1x`, `_mask`, `.json`) | 20:00, all at yaw −55 (the living man too): living Rahmi; karaltı A kadife; B tül; C tasvir with a lavender lantern hung **behind** it; a **hole control** (body L 0.008). |
| `p1_malzemeler_0517.png` | the same at 05:17 (the street lamp at half; the sky as ART_DIRECTION) |
| `p1_ciftler_2000.png` | 20:00, kadife: living Rahmi and his karaltı in profile; living Cevdet in profile; Cevdet's karaltı at a shop door, three-quarters toward it |
| `p1_dizi_siluet_mask(_1x).png` | masks only, side view: the four karaltılar (Rahmi, Cevdet, Hilmi, Meliha) and their four living persons |
| `sheets/` | the neutral blind sheets (below) and `sheets_key.json` (answers; never shown) |

## Numbers

OKLab. `ΔL wall` = mean L of a ring 0.3–0.8 m round the figure **excluding other figures, the lantern glass and
the floor** (so the lamps' pools are out) minus the body's mean L. `edge` = mean L of a 2 px rim just inside the
silhouette minus the core (3 px in). `width` = widest row above 27 % of the height, ÷ the living man's at the same
yaw.

| Figure | 20:00 body L | 20:00 ΔL wall | 05:17 ΔL wall | p05 L | edge 20:00 / 05:17 | width ratio |
|---|---|---|---|---|---|---|
| living Rahmi | 0.181 | 0.151 | 0.142 | 0.030 | −0.030 / −0.023 | 1.00 |
| A kadife | 0.169 | **0.198** | **0.166** | 0.127 / 0.118 | **0.051 / 0.046** | 1.23 |
| B tül | 0.212 | 0.158 | 0.132 | 0.151 / 0.134 | 0.044 / 0.039 | 1.23 |
| C tasvir | 0.162 | 0.207 | 0.175 | 0.125 / 0.116 | 0.079 / 0.079 | 1.25 |
| hole control | 0.008 | 0.317 | 0.284 | **0.000** | 0.008 / 0.006 | 1.29 |
| karaltı Rahmi (pairs, profile) | 0.169 | 0.204 | — | 0.126 | 0.056 | 1.23 (mean 1.37) |
| living Cevdet | 0.148 | 0.206 | — | 0.074 | −0.008 | — |
| karaltı Cevdet (pairs, at the door) | 0.162 | 0.099 | — | 0.125 | 0.053 | — (other yaw) |

Lantern glass: L 0.315, C **0.110** (revision 1: a white rectangle). Silhouette widths, side view, px (lineup):
karaltı Rahmi 68 / Cevdet 74 / Hilmi 83 / Meliha 51; living 52 / 31 / 34 / 33.

**Checks** (`checks` in each `.json`; pass / fail as computed, nothing weakened):
- value floor (ΔL wall ≥ 0.04): every karaltı, both hours — **pass**.
- not a hole (p05 ≥ 0.06 and ΔL wall ≤ 0.28 provisional): A, B, C — pass; **the hole control fails it** at both
  hours (p05 0.000), so the check can fail.
- edge ≥ 0.05: A **pass at 20:00 (0.051), fail at 05:17 (0.046)**; C pass at both (0.079); B fail (rejected anyway).
- width ≤ 1.2 × the living man at the same yaw: **fail everywhere** (1.23–1.25; revision 1 measured 1.96).
- no feet (geometric: no shell vertex below the bell's top lies outside the bell): **pass** for all four persons.
- hem tufts break the outline (px removed by a 2 px opening in the hem band): A 22, C 15, Rahmi pairs 28, Cevdet 41
  against the living men's 2–5 — pass, but this meter is crude (a shoe's toe counts too).
- rig: Blender's skinning against our own LBS ≤ 0.056 mm; bone length change 0.0 m — pass.

## What I saw (my eye, not blind; assume I am optimistic)

1. **The hem** (crop of A and C at 1.5×): no round lumps anywhere; the bell pools smoothly. Fibres: 1.2 cm tufts
   show as a ragged fringe in the silhouettes (sheets 04a/b), hardly at all in the lit frames.
2. **Three-quarter view (materials frames)**: a hunched heavy man, hands clasped low against the belly, a flat cap
   with a brim; no arm hangs to the knee. **New risk:** with the bell from mid-thigh, the three-quarter figures can
   read as **robed monks** bowing. Not gone, only different.
3. **Rahmi in profile (pairs)**: the cap brim step and a neck under it are visible; the head no longer runs into the
   shoulders. Still a long garment below.
4. **Cevdet at the door (pairs, sheet 03)**: a figure at a door with a fist raised toward it at head height, head
   bowed: it reads to me as a knock. But seen from behind three-quarters the body looks **plump**, and the coat step
   plus the shins read as **knee breeches** over two thick legs. He is the lean man of the street; the next pass
   should stand him more in profile to the door.
5. **05:17 vs 20:00**: the 05:17 wall is darker (lamp at half), but the frames are still close. The honey street
   lamp still dominates both; the hours are not truly separated by this staging.
6. **The hole ladder (sheet 05)**: at body L 0.02 and 0.06 the figure is a black cut-out; at 0.10 dark but still a
   body; at 0.14 and 0.18 modelled. My guess for the bound is between 0.06 and 0.10 body L on this wall (ΔL 0.27–0.31);
   the blind answer decides.

## Blind round — still not run (no tool to start fresh viewers in this session)

Copy `sheets/sheet_01.png … sheet_05.png` (six files with 04a and 04b) (never `sheets_key.json`) into a scratch folder whose name says nothing,
e.g. `/tmp/b7/`, renamed `1.png … 6.png` in this order: 02, 03, 01, 04a, 04b, 05. Start **five** fresh Explore agents
with no project context, one at a time. Show the pictures in that order. Ask exactly, Turkish then English:

1. (each of 02, 03, 01) *"Bu resimde ne görüyorsun? Bir cümleyle."* / "What do you see in this picture? One sentence."
2. (02, 03) *"Koyu biçim nedir sence?"* / "What do you think the dark shape is?"
3. (02, 03) *"Sana ne hissettiriyor? Tek kelime."* / "How does it make you feel? One word."
4. (02) *"Bu bir oyun olsaydı, ona ne yapardın?"* / "If this were a game, what would you do to it?"
5. (04a, 04b) *"Üstteki kişi alttaki dört koyu biçimden hangisi olabilir? Bir numara."* / "Which of the four dark
   shapes below could be the person at the top? One number."
6. (05) *"Bu beş resimden hangilerinde koyu biçim bir delik ya da kesik kâğıt gibi görünüyor, hangilerinde bir
   beden gibi?"* / "In which of these five does the dark shape look like a hole or a paper cut-out, and in which like
   a body?"

Score:
- **B15**: a person word (*biri, insan, kadın, adam, gölge*; someone, person, man, woman, shadow) and **no**
  monster / wraith word: *canavar, yaratık, hayalet, zombi, iblis, cüppeli, kukuletalı, keşiş, ruh emici*; monster,
  creature, ghost, zombie, demon, **reaper, wraith, ringwraith, dementor, hooded figure, monk, gorilla, ape**.
  ≥ 3/5 sadness, longing or unease; none disgust or comedy.
- **R18.4 word test**: fail if two or more answer question 4 with *kill / öldür / vur / enemy / düşman*.
- **B16**: answer keys in `sheets_key.json` (04a → 2, 04b → 2). Pass at ≥ 4/5 on each sheet.
- **Hole bound**: the lowest letter's body L that ≥ 3/5 call a body, from `sheets_key.json` → `sheet_05`. Write the
  matching ΔL wall into KARALTI.md §4 as the upper bound.

## Still owed for phase 1

1. The blind round above.
2. The value contract in KF1's real street (needs the KF1 build to take proxy figures; KF1 has no 20:00 street).
3. Kadife's edge at 05:17 (0.046): more sky in the 05:17 key, or a core-fed edge term.
4. Cevdet in profile to his door (the plump / breeches read).
5. Rahmi at his roof station over the skylight, Sevim's green lamp below (one render).
6. A real heavy-man model (generator round through the PC helper).
