# Saatli'nin manzaraları — VISTA BIBLE, first draft (taslak 1)

Environment art direction, `sunturn-vistas` round, 2026-11-27 (night). Serves `DIRECTION_V2.md` §4.6d ("the backdrop
is a painting, and the land is the largest clock") and `DIRECTOR_NOTES.md` §11–12. Built on the three scout digests in
this folder (`research_depth-in-games.md`, `research_painters-craft.md`, `research_the-real-land.md`), on
`ART_DIRECTION.md` (palette, ceiling, light, camera), `TECH_SPEC.md` §3/§7/§8, `PREMISE_V3.md` (the four faces of the
day), `LOOK_FRAME_BRIEF.md` and KF1 passes 9–11, and `BLIND_ROUND1.md`. Becomes `docs/design/VISTAS.md` after the
look-dev and three critics. Marks: **[C]** computed tonight (low-precision formulas, ±1 min / ±0.5°; to be re-checked
by `pipeline/sky/` when it exists), **[P]** proposal to be proven by the look-dev, **[D]** decision of this draft
(each open to the director's veto; listed in §8).

## Sahip için (Türkçe özet)
- Saatli artık **gerçek bir yer**: batıya bakan bir yamacın ortasında, içinden doğu–batı uzanan küçük bir derenin
  (Değirmen Deresi) yarıp geçtiği kasaba; 3 km batıda ova ve deniz, denizde 20 km uzakta bir ada; doğuda 3,8 km'de
  850–1 050 m'lik çıplak sırt. Meydan 160 m'de; mezarlık kuzeydoğu omuzdaki tepecikte (servilerle); cami derenin
  kuzey kıyısının batı ucunda, avlusu batıya, denize açılan bir teras.
- Kamera sokaklarda hep **kuzeye** bakar (deniz solda, sırt sağda). Bu yüzden güneş diski sokak karelerine hiç girmez;
  manzara güneşi değil, **güneşin dokunduğu toprağı** gösterir. Tek istisna: caminin avlusundaki **Gurup Sekisi** —
  dedenin (muvakkitin) güneş batışını izleyip saatleri kurduğu yer; orada kamera batıya döner. Gün batımı oyunun
  ödülüdür ve yalnız orada görünür.
- Kasabanın dört-beş ayrı manzarası var: **A Karşı Duvar** (dere içindeki sokaklar: karşı yamaçta üst üste evler,
  samimi, sabahın), **B Kule ve Mahalle** (meydan: kule, yükselen mahalle, solda denize açılan ince bir yarık; 05:17'nin
  manzarası), **C Üst Yokuş** (tepedeki sokak: ova, deniz, hasat; öğlenin ve şafağın), **D Gurup Sekisi** (batıya,
  denize, adaya; akşamın ve dikişin), **E Ova Kapısı** (kasabanın eteği: düz ova, gece fabrikanın ışığı, denizde lamba
  tekneleri; gece yarısının).
- **Toprak saattir**: sabah sırtın gölgesi ovadan kasabaya doğru çekilir (adada 07:45, denizde 07:56, ovada 08:19,
  kulede 08:28, dere içinde 08:47 — 29 Ekim); akşam adanın gölgesi denizi geçer, kasaba 18:08'de gölgeye girer, sırt
  18:17'ye kadar pembe kalır; pencereler hanelerin saatine göre tek tek yanar.
- **Kırk gün**: hasat, ilk lodos ve yağmur, çınarların dökülmesi, ovada sis, ilk kırağı, Bayram hilali (14 Kasım),
  dolunay (26 Kasım) ve **kırkıncı gün (5 Aralık)** güneşin adanın burnundan ilk kez açık denize batması.
- Üç çalışma isteniyor: (a) 05:17, 29 Ekim — ay batıda, neredeyse dolunay; (b) Gurup — Bayram akşamı, hilal;
  (c) üçüncü haftanın berrak sabahı — ovada sis, uzakta hasat, gölgede kırağı.
- **Takvim uyarısı**: dedenin feneri 18:47'yi taşıyor. Ekim sonunda 18:47 gün batımı değil, **akşam alacakaranlığının
  bitişi** (27 Ekim: güneş 18:19'da batar, alacakaranlık 18:46'da biter). Yani dede feneri "güneş batarken" değil,
  "lambalar yakılırken" yakmış olmalı. 29 Ekim sabahı gökte ince yaşlı ay değil, **dolunaydan bir gün sonraki ay**
  var; ve bir gün önce, cenaze sabahı, **tam ay tutulması** oldu. Yönetmen karar verecek (§8).

---

## 1. Principles (each one passes or fails on a picture)

Measured on the displayed frame in OKLab/OKLCh unless said otherwise. "Vista" = everything at z > 8 m plus the sky.
"Day" = sun > +6°; "seam" = sun between +6° and −12°; "night" = sun < −12°.

**Value**
- **P1 Thumbnail plan.** Shrunk to 96 × 54 px (Gaussian σ 1 px), the frame resolves into 4–5 value masses plus sky.
  Adjacent vista layers differ in mean L by ≥ 0.05 by day and ≥ 0.03 at night (where every step goes toward the sky's
  value); the L spread (std) inside one layer is under half its step to the next.
- **P2 Order of planes by day.** Mean L: sky > flat ground and far sea > slopes > uprights (cypress, tower, pine).
  Named exceptions only: lime-wash in sun, the sea at a grazing angle, a ridge in the last sun (N9).
- **P3 Inversion at the seams and at night.** From sun −1° in the evening (and until +1° in the morning), the horizon
  sky beats every land layer's mean L by ≥ 0.15. At night the brightest pixels in the frame are practicals or
  hour-light; the moon disc is the only sky exception. No land pixel below L 0.06; night land mean ≥ 0.14.

**Air**
- **P4 The air law.** Each far layer keeps contrast t = exp(−3.912 d / V) of its own, within ±25 % (contrast = L std
  of the layer relative to the near layer's). V is set per atmosphere and written in the scene file: **poyraz 60 km,
  clear 30 km, pastırma / chimney smoke 15 km, lodos 8 km, valley fog 0.3 km inside the fog**.
- **P5 Colour from the sky behind.** A far layer's mean colour lies on the OKLab line from its own lit colour to the
  sky colour directly above its skyline, at fraction (1 − t) ± 0.1. There is no fixed "distance blue": toward a low
  sun the far land goes warm and light, away from it cool and dark.
- **P6 Chroma ceiling per layer and hour (OKLCh C, 95th percentile of the layer).**

  | layer (z) | day | golden hour (+8° … −1°), lit faces | seam / blue hour | night |
  |---|---|---|---|---|
  | play + near (< 8 m) | `ART_DIRECTION` §4.1–4.2 | same | same | same |
  | mid (8–60 m) | 0.060 | 0.065 | 0.045 | 0.040 |
  | far-near (60–250 m) | 0.050 | 0.060 | 0.040 | 0.035 |
  | far (> 250 m, land and island) | **0.040** | 0.050 | 0.040 | 0.035 |
  | sea | 0.050 | 0.070 under the glitter only | 0.045 | 0.030 |
  | sky away from the sun | 0.090 (zenith) | 0.075 | 0.065 | 0.045 |
  | sky band toward the sun / Belt of Venus | — | 0.120 | 0.090 | — |

  Emitters (windows, lamps, the press, boats) and the sun's glow are exempt. Pixels with C > 0.08 cover < 15 % of a
  play frame and < 8 % of a backdrop-only render, except in the seam keys of vista D.

**Skyline and sky**
- **P7 Sky share by type, computed.** At the zone's default camera: *closed* sky ≤ 15 % (A); *semi-closed* 15–35 % (B);
  *open* ≥ 40 % (C, D, E). The skyline is ray-cast from the relief (§2.3) at the zone camera, never guessed; the sea
  horizon sits outside 45–55 % of frame height.
- **P8 A drawn skyline.** One designed polyline per vista; no three consecutive intervals between accents within 15 %
  of each other; no straight segment longer than 5 % of frame width **except the sea horizon**, which is the one true
  straight line of the game and is always interrupted somewhere (a cape, a boat, the island, a mast). In B the tower is
  the highest point within one screen-width and has a lighter value behind it on both sides (ΔL ≥ 0.10).
- **P9 The true sky.** Sun, moon, planets and stars come from `pipeline/sky/` for the date, minute and 38.5° N,
  26.9° E. Moon disc = 0.52° / vertical FOV × frame height (2.1 % at 24.7°; 23 px at 1080p); lit limb toward the sun;
  earthshine on crescents under 15 %. Stars down to limiting magnitude **4.5** (moonless, from the town), **3.5** (moon
  above 50 % and up), **2.5** at nautical twilight, **1.0** at civil; colour only on stars brighter than mag 1.5;
  no Milky Way above lit streets; star sprites on a no-DOF layer; every sky gradient dithered (TPDF ≈ 2 LSB).
- **P10 Clouds with a wind.** One wind per frame for cloud, smoke, laundry and leaves; clouds smaller, flatter, closer
  and lower in contrast toward the horizon; lowest clouds lose sunset colour first; a red sky only with a stated cause
  (smoke of pruning fires, dust on a lodos), written in the scene file.

**Detail**
- **P11 Fall-off by pixels.** Nothing in the vista is drawn smaller than 2 px at 1080p (no shimmer when the camera
  moves). Beyond 1 km nothing under 3 m is drawn on its own (a person is not; a net under a tree is); beyond 5 km only
  masses and lines. The high-frequency energy of each far layer (Laplacian, mean absolute) is ≤ 50 % of the layer in
  front of it.
- **P12 Edges.** Skyline, tower and roof-line edges stay crisp at every hour. At night interior texture of far masses
  drops by ≥ 50 % against day (removed, not blurred across the edge).

**What the vista owes the play**
- **P13 The land tells the sky's hour.** Every key in §4 names one landscape-scale time cue (hill shadow on the plain,
  last light on the ridge, Belt of Venus, the sea's value, the island's shadow, windows in their order). Shown the
  backdrop alone at 96 px, a stranger names the half of the day (morning / noon / evening / night) 4 times in 5.
- **P14 Calm and opposite behind the meaning.** (a) In the band where Lale and the flames are (frame rows 45–85 % from
  the top), the vista's local contrast (L std in 32-px windows) is ≤ 60 % of the play's. (b) Behind every flame's
  pool and behind Lale, the vista's mean L differs from them by ≥ 0.12 **in the opposite direction** (dark land
  behind a lit pool; light sky or sea behind a dark figure). (c) The vista's brightest patch is ≥ 10 % of frame width
  from any pool and never at the frame edge. (d) A vista at a seam never stands directly behind a pool of the same
  half of the day: a kept evening is staged against morning land, a kept morning against evening land
  (`BLIND_ROUND1` lesson 2). (e) No vista colour with C > 0.05 lies within ΔE_OK 0.10 of an hour-band colour
  (`ART_DIRECTION` §9.1) — except the sky of D at W3–W6, where no pool is ever staged.
- **P15 Something always moves, with one wind.** At least three far movers in every vista (smoke, olive leaves turning
  silver, cypress sway, birds, cloud shadow, sea glitter, a vehicle's lights); no visible loop shorter than 90 s.

**Truth**
- **P16 One light for land and sky.** Land takes its light from the same sun, moon and sky model as the dome. Far
  shadows move continuously with the hour (sun-time maps, §6); no cross-faded double shadows.
- **P17 The night's lights are few and drawn.** ≥ 80 % of far land is dark after yatsı. Lights come in named groups
  with their households' hours (§4.4); three light colours, never mixed up: tungsten windows `#FFD1A0`, sodium road
  strings `#FFB25E` (far only), cold white lamp boats `#E6EEF2`. The press is the brightest man-made light on the plain.
- **P18 One far secret per vista,** with a story, placed on purpose, never lit or animated to call attention, readable
  under the 2-px rule, written in the scene file. Each vista also has at least one small one.
- **P19 The place, not a postcard.** Bands keep their order with height (sea / plain < olives < maquis < red pine <
  bare ridge); olives never in rows (spacing irregular ±30 %); yellow only on planes, poplars and garden fruit trees;
  cypresses only at the cemetery, the mosque and two old houses; hipped clay-tile roofs (curved and Marseille), solar
  tanks, aerials; none of the clichés in `research_the-real-land.md` §9.
- **P20 True depth.** Every card sits at its true distance (card z = land position); no hand-set parallax factor.
- **P21 The backdrop stands alone.** A `backdrop_study` render without the play plane passes P1, P4, P8 and P13.

---

## 2. The land of Saatli

### 2.1 Frame and orientation
World frame **W**: metres, **x east, y north, h above sea level**, origin at the foot of the clock tower (38.5° N,
26.9° E; a fictional place in the manner of the hills between the İzmir gulf and the Karaburun peninsula — never named
as a real town). In street scenes the camera looks **north** (+Z = +y), so screen right is east, screen left is west
(the sea), as in `LOOK_FRAME_BRIEF.md`. Scene space S of the square: **W.x = S.x − 102.6, W.y = S.z − 9.6,
h = S.y + 160** (the tower of KF1 stands on W 0,0).

**Sun and moon seen from the town [C]** (local clock time; UTC+3 until 31 Oct 04:00, UTC+2 after):

| date 2004 | first light −18° | civil dawn | sunrise (az) | sun clears the ridge* | noon alt | sunset (az) | civil dusk | night −18° |
|---|---|---|---|---|---|---|---|---|
| 27 Oct (his last evening) | 06:05 | 07:07 | 07:34 (106°) | 08:28 | 38.5° | 18:19 (254°) | **18:46** | 19:48 |
| 29 Oct (P, arrival) | 06:07 | 07:09 | 07:36 (107°) | 08:31 | 37.9° | 18:16 (253°) | 18:44 | 19:46 |
| 1 Nov (clocks back) | 05:10 | 06:12 | 06:40 (108°) | 07:35 | 36.9° | 17:13 (252°) | 17:40 | 18:43 |
| 14 Nov (Bayram) | 05:22 | 06:25 | 06:54 (113°) | 07:53 | 33.1° | 17:01 (247°) | 17:29 | 18:32 |
| 20 Nov (third week) | 05:27 | 06:31 | 06:59 (115°) | 07:57 | 31.8° | 16:57 (245°) | 17:25 | 18:29 |
| 5 Dec (40th day) | 05:41 | 06:46 | 07:15 (118°) | 08:14 | 29.1° | 16:52 (242°) | 17:21 | 18:26 |

*on the square (h 160): the sun must stand ~10.7° high to clear the 850–950 m ridge 3.8 km east, so **the town lives
in its own hill's shadow for about an hour after sunrise**. Moon [C]: 28 Oct total eclipse, totality 05:24–06:44, the
copper moon 27° → 15° high due west over the sea; **29 Oct 05:17 the moon is 99 % lit, waning, 40° high at az 262°**;
9–11 Nov old crescent low in the ESE before dawn; 12 Nov new; **14 Nov 17:12 crescent 5 %, 7.5° high at az 226°**;
19 Nov first quarter; **26 Nov full, rising at az 63° at sunset**; 5 Dec 43 % waning, rising near midnight.

### 2.2 The relief (spot heights are binding for the level design; the formula is the far-layer proxy)

| place | W (x, y) m | h m | what it is |
|---|---|---|---|
| tower foot / Meydan (square) | 0, 0 | **160** | a levelled terrace on the south bank of the ravine; retaining wall on its north side |
| Değirmen Deresi (the ravine) | y ≈ +90, x −900 … +1 200 | 125 at x 0 → 40 at x −900 | stream with plane trees, the fountain, the Arasta and the Street of Four Hours on its floor and south side |
| old quarter (Yukarı Mahalle) | north bank, y +120 … +330 | 140–200 | houses stepped up the bank, roofs as overlapping scales |
| Üst Yokuş, his house, the bus stop | 100, 330 | 195 | top lane of the quarter |
| mosque and its yard (Gurup Sekisi) | −160, 170 | 141 | one minaret (24 m), plane tree, two cypresses, the old *muvakkithane*; the yard's parapet faces WSW over the drop |
| cemetery knoll (Servili Tepe) | 260, 560 | 260 | 25 cypresses 10–18 m, white marble and concrete graves, a tap |
| lower gate, otogar, petrol pump | −1 150, 120 | 32 | where the town frays into the plain; the bus garage |
| olive press (*fabrika*) | −1 350, 150 | 25 | lit shed and chimney on the stream at the hill's foot |
| plain road (*ova yolu*) | x ≈ −1 350, north–south | 20–30 | eucalyptus and poplar rows; the bus road north |
| coast and jetty (*iskele*) | x −3 000 (y < 5 km); swings west to −6 500 north of y 5 km | 0 | reed beds, the stream's mouth |
| the cape (Burun) | −5 200, 9 500 | 300 | low hills closing the view north-west |
| olive flank | east of the town to x ≈ +1 500 | 200–450 | terraces with dry-stone walls, field huts |
| maquis, red pine | x +1 500 … +3 300 | 450–800 | burn scars of three ages on the pine |
| the ridge (Sırt) | x ≈ +3 800 | 850–950; summit **Kel Tepe 1 050** at (3 800, 2 600) | bare limestone, a fire lookout hut (dark in November), a radio mast |
| the island (Ada) | 18–26 km WSW–W; south cape at (−19 000, −10 500) | 0 → **1 050** | long ridge; from the mosque yard its south cape is at az 241.9°, its summit at ~260° |

Proxy relief for far layers (W metres; `s = clamp((x+1300)/5100, 0, 1)`; sea where x < coast(y)):
```
flank  = 25 + 835·s^1.35                     (x > −1300)   plain = 3 + 22·clamp((x+3000)/1700, 0, 1)
rib    = 25·cos(2π(y−300)/900)               ravine = −35·exp(−((y−90)/70)²)        knoll = 75·exp(−|p−(260,560)|²/110²)
ridge  = (60·sin(y/1300) + 140·exp(−((y−2600)/700)²))·exp(−((x−3800)/500)²)
island = 1050 at 40 % of the segment (−19000,−10500)→(−23000,8400), falling to 400 at its north end, half-width 2.5 km
```
Every skyline number below was ray-cast over this relief with the earth's curvature and standard refraction.

### 2.3 Plan (north up; 1 column ≈ 0.5 km, 1 row ≈ 1 km) and the town (1 column = 25 m, 1 row = 75 m)
```
 y km                                                                          N
 +10 ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^^^Burun^^ . . . . . . . . . . . . . ↑ . . . . ^^^^^
  +8 ~~~~~~~/AAA~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~^^^^ . : . . . olives . . maquis . pine  ^^^^^^
  +6 ~~~~~~/AAAA~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~| : . . . . . . . . . . . . . . . .^^RIDGE^
  +4 ~~~~~/AAAAAA~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~|road. . . . . . . . . . . . . . . ^^^^^^^
  +2 ~~~~/AAAAAAA~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~|: . . . . . +K . . . . . . . . . ^^Kel^^^
   0 ~~~/AAAAA^A~~~~~~~ (sea) ~~~~~~~~~~~~~~~~~~~~ |P=G==SAATLI=T~~~ravine~~~~ . . . . ^^^^^^^
  −2 ~~~/AAAAAA~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~|: plain . . . . . . . . . . . . . ^^^^^^^
  −6 ~~/AAAA~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~| . . . . . . . . . . . . . . . . ^^^^^^^
 −10 ~~/A~ (south cape of the island)~~~~~~~~~~~~~|road south . . . . . . . . . . . . ^^^^^^^
     x −24 km        −16           −8          −3 −1.3  0           +2           +3.8 km
     A island (1 050 m) · ~ sea · | plain road · P press · G lower gate · T tower · K cemetery knoll · ^ ridge
```
```
 y m    x −1300                  −700                    −160      0        +260   +400
 +900  road|. . . . . . olives . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .
 +600  road|. . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . K+++ . . .
 +450  road|. . . . . . . . . . . . . . . . . . . . . . . . . . . . . terraces . +++ . . .
 +330  road|. . . . . . . . . . . . . . . . . . . . . . . ==Üst Yokuş==H======= bus stop
 +250  road|. . . . . . . . . . . . . . . . . . . .  roofs  old quarter roofs  roofs . .
 +170  road|. . . . . . . . . . . . . . . . . . . . . M(yard terrace ↙WSW) roofs roofs . .
  +90  road|P~~~~~~~stream~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~=Arasta=Ç=4 Saatli Sokak~~~~
   0   road|G otogar \___ Basamaklı sokak (stepped lane) __________/[MEYDAN T]  lower town
 −100  road|. . . . . . . . lower town gardens . . . . . . . . . . . . . . . . . . . . . . .
       M mosque · H his house · Ç fountain · T tower · K cemetery knoll · G lower gate · P press
```

### 2.4 Elevation (west–east section through the tower, seen from the south; horizontal not to scale)
```
 h m
 1050  A                                                                              Kel Tepe ▲ (1 050)
  900 /█\                                                                          ___/▓▓▓▓▓\__ ridge 850–950
  600 /██\                                                                    __/▓▓▓▓ pine ▓▓▓
  400 /███\_                                                         ___/░░░ maquis ░░
  260 /████\                                       cemetery knoll ┼┼┼/░ olives ░
  200 /█████\                              old quarter ⌂⌂⌂⌂ H(195)
  160 /██████\                          ┃T(160) M(141)⌂
   32 /███████\_______________________/G(32) P
    0 ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~|____plain______|
      island 18–26 km  ⟵ sea 3–18 km ⟶  coast −3 km   −1.3  0   +0.3        +1.5          +3.8 km
```

### 2.5 How the streets face, and the four kinds of view
The town is a west-facing flank cut by an east–west ravine. In a side-on game a space is seen from one side, so the
kind of street decides the backdrop:
- **Ravine streets** (along the ravine, rising gently east; the camera looks north *across* it): the far bank stands up
  as a wall of houses 30–160 m away — **closed** (vista A). Intimate; belongs to the morning.
- **Spine streets** (on terraces of the main flank, looking north *along* the hill's contour): the hill is seen in
  profile — falling to the plain and the sea on the left, rising to the ridge on the right — **semi-closed** low on the
  south bank (B), **open** high (C) and at the foot (E).
- **The street that climbs** (Basamaklı sokak, from the square down to the gate): its backdrop changes under the
  player's feet — the old quarter rises on the right while the left opens to the plain as she descends (B → E).
- **Looking out to sea** needs the camera turned west: only in the mosque yard (D), the one exception to "west is left".

| space (from `saatli/research_hub-design.md`; final list from `SAATLI.md`) | vista | zone camera | use with intent |
|---|---|---|---|
| Üst Yokuş — bus stop, his house | **C** | 21 m, pitch +2° | arrival before dawn; noon; the harvest |
| Çeşme — the fountain | **A** | default | morning |
| Meydan — square, tower, workshop | **B** | default; poster B tilt +8° | the prologue at 05:17; the hub at every hour |
| Dört Saatli Sokak | **A** | default | morning puzzles |
| Arasta — covered market | **A** (through awning gaps) | default | noon shadows |
| Basamaklı sokak — stepped lane | **B → E** | default, height follows the steps | evening run ("Son Tur") |
| Ova Kapısı — gate, otogar, sailor's house | **E** | 21 m, pitch +2° | midnight; the first bus |
| Damlar — roofs above 4 and 5 | **A′** (A seen from +8 m, by night) | raised +8 m, pitch −4° | evening route; the window constellation |
| Kule — clock room (cutaway) | **B′** (B from 13 m up) | raised | midnight; the star clock |
| *proposed:* Cami avlusu — Gurup Sekisi | **D** | 21 m, yaw 242°, pitch +3° | only at the evening seam: the reward |

---

## 3. The five vistas

Distances are from the zone camera; "el" = elevation angle of the skyline from the camera; frame rows are counted
from the top at the zone pitch (default pitch −1.9°: frame top +10.45°, sea horizon at ≈ 43 %).

### Vista A — Karşı Duvar (the wall opposite) — closed — morning
Spaces: Çeşme, Dört Saatli Sokak, Arasta; A′ is the same wall seen by night from the roofs. Camera on the ravine floor
(W −60, 49; eye h 131).

| layer | distance | height / el | contents |
|---|---|---|---|
| L1 near | 8–30 m | — | the stream in its stone channel, two plane trunks, the fountain's trough, a wire with a bulb across the ravine |
| L2 the far bank, lower | 30–80 m | to el 6° | rubble retaining walls, garden doors, a fig, a pomegranate (red globes to mid-Nov), a vine pergola, outside stairs |
| L3 the far bank, upper | 80–170 m | to **el 9–14.5°** | houses stepped up, hipped roofs overlapping, *cumba* bays, chimneys, solar tanks, aerials, a pigeon loft |
| sky | — | only above el 9.3° at the far left | ≤ 5 % of frame: a corner, never more |
```
 frame top ─────────────────────────────────────────────────────────────────────────────
  sky ▒▒▒▒/⌂⌂  ⌂⌂⌂_  ⌂⌂⌂⌂ ⌂T⌂⌂  ⌂⌂⌂  pigeon loft ▫  ⌂⌂⌂⌂  ⌂⌂ (roofs to the top edge) ⌂⌂⌂⌂⌂⌂⌂⌂
   ▒▒/⌂⌂⌂  ⌂⌂⌂ ⌂⌂  ⌂⌂⌂⌂   ⌂⌂  ⌂⌂⌂⌂⌂   ⌂⌂⌂ ⌂⌂⌂  ⌂⌂⌂⌂     ⌂⌂⌂     ⌂⌂⌂  solar tank ▭   ⌂⌂⌂
   ⌂⌂⌂ ⌂⌂   ⌂⌂⌂⌂   ⌂⌂  fig  ⌂⌂⌂  stair ⌂⌂   pergola   ⌂⌂⌂   ⌂⌂⌂⌂   pomegranate  ⌂⌂⌂⌂
 ─── retaining walls ───── garden doors ───── plane trunk ┃ ─── the stream ~~~~ ─────────────
```
- **Composition.** The eye enters at the only sky (top left), runs down the outside stair diagonal to the lane's play
  band; the roofs are a texture of scales with one rest (the pergola's dark mass right of centre). No horizon: the
  wall is the subject; it must not compete with the street (P14a), so the far bank is one value lighter than the street
  by morning, one darker by evening.
- **Light.** Morning: the bank faces south-west, the sun comes from behind-right; the upper houses are lit at ~08:30
  (late Oct), the ravine floor only at 08:47 — the wall lights from the top down while the street is still blue (the
  morning cue of A). Afternoon: full front light, flat; it is the least interesting hour here, and no puzzle is staged
  at noon in A.
- **Far secret.** On the third roof terrace up, a woman spreads red peppers and tarhana on a sheet every sunny
  morning at 09:00 and takes them in about twenty minutes before every rain (she is the ravine's barometer: on 3 Nov
  she takes them in under a clear sky). Small one: the pigeon loft's flock circles the ravine twice at 08:10 and 15:30.
- **Movers.** Pigeons; chimney smoke from 16:30 (bent by the one wind); washing; the vine's last leaves; a cat on a wall.
- **A′ by night (Damlar).** From 8 m up the wall becomes the **window constellation** at close range (§4.4): kitchens
  in the order of their households, a TV's cool flicker until 23:00, the reunited households' door lamps as flames.

### Vista B — Kule ve Mahalle (the tower and the quarter) — semi-closed — the prologue; every hour
Space: Meydan. Camera W (0, −31), eye h 163; poster Frame B (`LOOK_FRAME_BRIEF` §5, tilt +8°) shows its sky.

| layer | distance | el (game camera) | contents |
|---|---|---|---|
| mid | 8–60 m | — | **the tower** (real geometry, 20.5 m, face at 13 m, dead at 5:17); the square's far side; the retaining wall |
| L4 the quarter across the ravine | 150–400 m | 4.9° (left) → 10.4° (right) | roofs climbing right; the minaret at the left third; one big plane crown on the skyline |
| L4b the mosque yard terrace | 380–420 m, at the left | −3.3° | low wall, two cypresses, the minaret's foot: the **gap** |
| L5 through the gap | 1.3–4 km | −0.4 … −1.0° | the plain: poplar lines, the road, the press chimney |
| L6 the sea band and the cape | 3–12 km | −0.35° | a thin pewter band, lamp boats at night, the cape at the far left |
| knoll (right edge) | 600 m | 10.1° | the cemetery's cypress group, at the edge of the game frame, inside the poster frame |
| sky | — | above 4.9–12° | game camera 0–20 %; poster frame ≈ 45 % |
```
 poster frame (tilt +8°)                                                       ┼┼┼ cemetery knoll
  ·        ·                ▐█▌ tower 5:17                                    ┼┼┼┼┼
            ▲ minaret       ▐◷▌                         ⌂⌂⌂_plane crown_⌂⌂⌂⌂⌂/┼┼┼┼┼┼
  ~~~~~~___▐█▌____          ▐█▌        ⌂⌂⌂⌂⌂⌂ ⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂(  )⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂
  sea band ‾‾‾‾ \ yard ┼┼  ⌂⌂▐█▌⌂⌂  ⌂⌂⌂⌂⌂⌂  ⌂⌂⌂⌂  ⌂⌂⌂⌂   ⌂⌂⌂⌂⌂  ⌂⌂⌂⌂⌂  ⌂⌂⌂⌂⌂  ⌂⌂⌂⌂  ⌂⌂⌂
  plain lights · ·  \___⌂⌂⌂⌂⌂▐█▌⌂⌂⌂⌂⌂  the ravine (dark, smoke layer) ⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂⌂
  ════ the square, the workshop, the lantern ═══════════════════════════════════════════════════
```
- **Composition (steelyard).** The tower is the dominant upright a third from the left; the minaret echoes it smaller
  and further; the quarter is the long mass rising to the right toward the cemetery knoll. The eye enters at the sea
  gap (left, the frame's only distance), climbs the minaret, crosses to the tower's dead face, falls down the shaft to
  the shop clock and rests in the lantern's pool. The pool is the highest contrast; the dial is second.
- **Light.** Night: the quarter is one dark mass with a drawn constellation; the gap holds the plain's few lights and
  the sea band a step lighter than the land. Morning: the quarter is front-lit from behind-right at 08:28 while the
  square below waits three more minutes. Dusk: the knoll's cypresses are the last lit thing (18:08), then the Belt of
  Venus stands over the right half of the quarter.
- **Far secret.** The fresh grave on the knoll: dark turned earth and a temporary wooden marker among the white
  stones (10 px at 1080p in the poster frame). Every dawn of the first week one far figure stands there at 07:00; who
  it is the player learns later from a household's routine; nothing says so. Small ones: the minaret's balcony ring
  lit through Ramadan (until 13 Nov) and dark after; the households made whole appear as **door-lamp flames** in the
  quarter, one more after each reunion — the vista is the town's progress, read without a UI.
- **Movers.** Smoke from the quarter's chimneys; the plane crown; swallows (gone by mid-Nov), then jackdaws round the
  minaret; at night a car's lights crossing the plain in the gap; the lamp boats' slow drift.
- **B′ from the clock room (13 m up).** The quarter drops below eye level, the sea gap widens, sky ≈ 50 %; at night the
  **star clock** — Kochab and Pherkad wheeling round the Pole, the instrument a timekeeper read before clocks — stands
  above the knoll (at 05:17 on 29 Oct they are 25–29° up at az 15°).

### Vista C — Üst Yokuş (the upper lane) — open — noon, the harvest, the first light
Space: bus stop and his house. Camera W (100, 330), eye h 198, pitch +2°.

| layer | distance | el | contents |
|---|---|---|---|
| near/mid | 8–60 m | — | his garden wall, a persimmon (orange fruit on bare branches from late Nov), the bus-stop shelter, a pole with sagging wires |
| L4 the town below-left | 60–400 m | −3 … −9° | the roofs falling to the west; the minaret's top below eye level; chimney smoke from above |
| L5 the plain | 1.2–4 km | −1 … −3° | fields (ploughed, cotton stubble, winter wheat greening), the road and its poplar and eucalyptus rows, the press, the stream to the sea |
| L5b the olive flank, right | 0.4–4 km | +0.9 … +3.3° | irregular terraces with dry-stone walls, field huts, nets under trees in harvest weeks |
| L6 the sea and the cape | 3–40 km | −0.44° (horizon) | the sea band widening to the left, the cape's low hills at the far left |
| L6b the ridge | 9–13 km at the right edge | +4° | bare limestone, the fire lookout hut, the radio mast |
| sky | — | — | 40–58 % (larger on the left) |
```
                                                                               ridge ___/‾‾\__/‾
                                                                 olive flank _/‾‾‾‾‾      ‾‾‾‾
  cape ‾‾‾\___ ______ ‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾/‾‾  terraces ≡≡≡≡≡≡
  ~~~~~ sea ~~~~~~~~~~~~~~ ‾‾‾ coast ‾‾ reeds   plain ═ road ═ poplars ║║║  ║║   ≡≡≡≡ nets ▪ ▪ ≡≡≡
  ⌂⌂ ⌂ roofs below ⌂⌂⌂ ▲minaret top ⌂⌂⌂  smoke ~ ~      press ▮        ≡≡≡≡≡≡≡≡≡≡≡≡≡≡≡≡≡≡≡≡≡≡≡≡≡
  ══ the upper lane, his garden wall, the persimmon, the bus shelter ══════════════════════════════
```
- **Composition.** Two big shapes: the sky over the open left and the rising land on the right; the skyline is a long
  diagonal from the sea horizon (left third) up to the ridge (right edge). The eye enters at the brightest band of the
  sea, travels the road's straight line north (the one man-made line on the plain), and is stopped by the cape.
- **Light.** The land's clock is largest here: at sunrise everything is in the ridge's shadow; the sunlight crosses the
  sea (07:56) to the coast (08:11), the road (08:19) and climbs to the lane (08:27); the shadows on the flank point
  away-left in the morning, straight away at noon (short in Oct, long by Dec), away-right in the afternoon.
- **Far secret.** The **05:30 bus**: before first light (from 1 Nov) its two headlights leave the otogar below, cross
  the plain north in about two minutes and vanish at the cape's foot — the bus she left on at eighteen; it runs every
  morning of the game, and nobody mentions it. Small one: from mid-November a dark tongue of *karasu* (press water) in
  the pale sea at the stream's mouth.
- **Movers.** The road's traffic; tractors with sacks; pruning-fire smoke; the olive slope turning silver when the wind
  lifts the leaves; cloud shadows crossing the plain; starlings over the plain in the last half hour before sunset.

### Vista D — Gurup Sekisi (the sunset terrace) — open, west — the evening seam; the reward
Proposed space: the mosque yard's terrace with the old *muvakkithane*, the room where his trade began. Camera W (−160,
170), eye h 144, **yaw 242° (WSW)**, pitch +3°: the frame spans az 221–263° and holds every sunset of the forty days.

| layer | distance | el | contents |
|---|---|---|---|
| near | 1.5–8 m | — | the parapet (Lale can sit on it), a cypress at the right edge, the plane's lowest branch as a framer |
| L4 roofs below | 20–400 m | −9 … −17° | the lower town's roofs falling west, smoke, the stepped lane |
| L5 the plain and coast | 1–3 km | −2 … −5° | fields, the road, the press, the stream's last bend, the jetty, the reeds |
| L6 the sea | 3–20 km | to −0.36° | the open sea: glitter road under the sun, wind lanes, lamp boats at night |
| L6b the island | 18–26 km | 0 … +2.3° | south cape at az 241.9° rising to the summit at the right edge |
| sky | — | — | ≈ 62 %: the great sky of the game |
```
  ·                                                              ☾ (14 Nov: 5 %, 7.5°, az 226°)
             sun path, 27 Oct → 5 Dec, sliding left along the island  ○ ○ ○ ○ ○
  ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ ._____/‾‾‾‾‾‾‾\___
  ~ ~ ~ ~ ~ ~ ~ ~ ~ ~ glitter road ≈≈≈≈≈ ~ ~ ~ ~ ~ ~ ~ lamp boats · · · · ·  ^cape   island
  ═ coast, reeds, jetty ═══ plain ═ road ═ press ▮ ═══ stream ~~ ═════════════════════════════
  ⌂⌂ ⌂⌂⌂ roofs below, smoke ⌂⌂ ⌂⌂⌂ ⌂⌂ ⌂⌂⌂⌂ ⌂⌂⌂ ⌂⌂ ⌂⌂  ⌂⌂⌂⌂  ⌂⌂⌂⌂⌂ ⌂⌂  ⌂⌂⌂    ┃cypress
  ════ the parapet ═══════════════════════════════════════════════════════════════════════
```
- **Composition.** A low horizon (≈ 62 % from the top), one long island at the right as the steelyard's mass, the sun
  the accent. The eye enters at the sun, falls along the glitter road to the coast, comes up the stepped lane's roofs to
  Lale on the parapet. Colour lives only in a band of sky over the sun and in the glitter; the land below is two flat
  values (P6, P14e).
- **Light.** Against the light: layers as flat silhouettes lightening toward the sea; the island one step off the sky
  (t ≈ 0.07). The island's shadow crosses the sea toward the coast in the last half hour (the sea 10 km out loses the
  sun at 17:48 on 29 Oct, the shore at 18:02, the town at 18:08).
- **Far secret.** The sun walks along the island: on his last evening it set at 254° behind the island's high shoulder;
  each evening it sets about 0.3° further left, down the island's slope; on the **fortieth day (5 Dec, 241.6°) it sets
  clear of the cape's tip for the first time, the whole disc into the open sea**, as it will until early January. Along the parapet's coping, a row of small
  chisel marks — his sight-marks, read from a brass pin in the *muvakkithane*'s wall — the leftmost without a date. Small
  one: the **Bayram crescent** (14 Nov) with earthshine, 4.6° inside the left edge.
- **Movers.** Sea glitter; the lamp boats leaving at dusk in a line; gulls; smoke from the roofs below; the cypress.
- **Rule.** No hour-light pool is ever staged in D during W3–W6 (P14d–e). D is visited at the evening seam only.

### Vista E — Ova Kapısı (the lower gate) — open, low — midnight
Space: the gate, the otogar, the sailor's house. Camera W (−1 150, 120), eye h 35, pitch +2°.

| layer | distance | el | contents |
|---|---|---|---|
| near/mid | 8–60 m | — | the otogar's shed, a petrol pump under one bulb, a eucalyptus, chicken wire, half-built concrete with rebar |
| L5 the plain, level | 0.2–4 km | −0.2 … −2.4° | the road north with its sodium string, fields, the stream's reeds, the press 200 m away |
| L5b the hill's foot, right | 0.4–4 km | +0.9 … +2.9° | the olive flank rising, a farm light, the next village's cluster |
| L6 the sea and the cape | 3–12 km | −0.18° | the sea band on the left, the lamp boats, the cape's dark hills |
| L6b the ridge | 8–13 km, right edge | +3.4° | dark; the İzmir dome's northern skirt warms the sky above it |
| sky | — | — | ≈ 55 % |
```
                                                                         İzmir glow ░░░
                                                                    ridge ___/‾‾‾‾‾‾‾\___
  cape __/‾‾\__ ‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾/‾‾‾ olive foot, a farm light ·
  ~ · · · · · lamp boats ~~~~~ ·  ·  ·  ·  · sodium string ·  ·  ·  ·  · village ⁘
  ═══ plain (one dark band) ═════ press ▓▓▓ (lit shed, steam) ═══ reeds ═══════════════════
  ══ otogar, the pump's bulb, eucalyptus, rebar ════════════════════════════════════════════
```
- **Composition.** A flat, low world: the horizon near the middle-low line, a sky of 55 %, everything on the plain a
  line of points. The eye enters at the press (the brightest light on the plain), runs along the sodium string to the
  boats and rests in the dark between. Lale is staged against the sky band, never against the dark plain (P14b).
- **Light.** At night ≥ 85 % of the plain is dark. By day the plain is a flat ochre floor with the hill's shadow on
  it in the morning; E is the only vista where the fog lake (dawn, still days) lies at eye level, above the play.
- **Far secret.** The press runs all night through the harvest; on the morning after the first rain its smoke lies
  flat and the stream below it runs black. Small one: on still nights seven lamp boats lie in a row; one comes in last
  each dawn and its lamp is the last to go out at the jetty, at about 06:10 (before 31 Oct) / 05:10 (after); on the
  nights of the lodos (3–5 Nov) the row is not there.
- **Movers.** Headlights on the road (and the 05:30 bus leaving from right here); the press's steam; the boats; a
  dog crossing the light of the pump; the eucalyptus.

---

## 4. The hours

### 4.1 How the script works
Keys are fixed by **sun altitude and the half of the day**, not by clock time, so that the same table serves every
date of the forty days (the date only maps clock → altitude through `pipeline/sky/`). Between keys the program
interpolates in OKLab with monotone cubic splines over sun altitude; the moon adds a separate term (N1 is the moonlit
variant of N0, blended by the moon's altitude × illuminated fraction). Each cell below is
`` `#hex` L C h `` (OKLCh; the hex is the displayed sRGB target). "(HDR)" marks display-clipped glow: the engine value
is brighter. Columns of the **north table** (vistas A, B, C, E): `zen` sky at the frame top (≈ +10° … +20°), `hN`
horizon straight ahead, `hW` horizon at the left edge (over the sea), `hE` horizon at the right edge (over the
ridge), `sea` far sea, `isl` cape / far hills, `ridge`, `plain`, `flank` (olive flank 1–4 km), `terr` (terraces and
knoll 250–1 000 m), `qtr` (the quarter / town masses 60–400 m, mean including roofs and shadows).

### 4.2 North table — vistas A, B, C, E
| key | sun | zen | hN | hW | hE | sea | isl | ridge | plain | flank | terr | qtr |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| N0 gece, no moon | −50° | `#0C1422` 0.19 0.032 262 | `#1D2734` 0.27 0.028 255 | `#37281C` 0.29 0.030 60 | `#3C2D1F` 0.31 0.032 62 | `#0C151D` 0.19 0.022 250 | `#141B24` 0.22 0.020 255 | `#0C121A` 0.18 0.020 258 | `#080E15` 0.16 0.018 255 | `#060C13` 0.15 0.018 255 | `#050910` 0.14 0.016 255 | `#080E14` 0.16 0.016 250 |
| N1 gece, moon high (29 Oct 05:17) | −28°, moon +40° W | `#17273C` 0.27 0.045 256 | `#2F3F50` 0.36 0.036 250 | `#344454` 0.38 0.035 248 | `#2A394A` 0.34 0.036 252 | `#21303C` 0.30 0.030 245 | `#2D3640` 0.33 0.022 250 | `#1E2732` 0.27 0.025 252 | `#16202A` 0.24 0.024 248 | `#141E28` 0.23 0.024 248 | `#0D171F` 0.20 0.022 245 | `#172128` 0.24 0.020 240 |
| N2 tan (first light) | −12° am | `#27354F` 0.33 0.050 262 | `#495366` 0.44 0.035 265 | `#3E4859` 0.40 0.032 262 | `#907461` 0.58 0.045 55 | `#2E3946` 0.34 0.028 255 | `#39404C` 0.37 0.022 258 | `#1A1F2B` 0.24 0.024 265 | `#161B24` 0.22 0.020 262 | `#131822` 0.21 0.020 262 | `#0F141C` 0.19 0.018 260 | `#11161E` 0.20 0.018 255 |
| N3 şafak dikişi (dawn seam) | −3° am | `#5D7698` 0.56 0.060 255 | `#958EA2` 0.66 0.030 300 | `#A07A82` 0.62 0.048 5 | `#E8BA92` 0.82 0.075 62 | `#7C6B7A` 0.55 0.030 330 | `#876F7C` 0.57 0.035 345 | `#373D4D` 0.36 0.030 270 | `#3A3C4B` 0.36 0.026 280 | `#2F3543` 0.33 0.026 265 | `#272E3A` 0.30 0.024 262 | `#2E3641` 0.33 0.022 255 |
| N4 sabah (hill shadow on the plain) | +6° am | `#688AAC` 0.62 0.065 250 | `#CEC3B0` 0.82 0.028 80 | `#A1B4C3` 0.76 0.030 240 | `#EDD3B0` 0.88 0.055 75 | `#98AEBF` 0.74 0.035 240 | `#BFAE9C` 0.76 0.032 70 | `#545E6F` 0.48 0.030 262 | `#9D896E` 0.64 0.045 75 | `#434E5C` 0.42 0.028 255 | `#384450` 0.38 0.026 250 | `#3E4954` 0.40 0.024 250 |
| N5 kuşluk (mid-morning) | +18° am | `#5E8AB4` 0.62 0.080 248 | `#C6D3DD` 0.86 0.020 240 | `#BDCDD7` 0.84 0.022 235 | `#E0D6C6` 0.88 0.025 80 | `#A4BFD2` 0.79 0.040 238 | `#B9C2CB` 0.81 0.016 250 | `#96A3B1` 0.71 0.025 250 | `#9F9884` 0.68 0.030 90 | `#878872` 0.62 0.032 110 | `#7B755D` 0.56 0.035 95 | `#8C7D6D` 0.60 0.030 70 |
| N6 öğle (noon) | +39° → +28° | `#5F91BD` 0.64 0.085 246 | `#C9D6DF` 0.87 0.018 235 | `#C5D4DC` 0.86 0.020 232 | `#C6D3DD` 0.86 0.020 240 | `#A3C3D7` 0.80 0.045 236 | `#BEC5CD` 0.82 0.014 250 | `#9CAAB6` 0.73 0.024 245 | `#A49A87` 0.69 0.030 85 | `#8A8B74` 0.63 0.033 110 | `#80775F` 0.57 0.036 90 | `#938374` 0.62 0.030 65 |
| N7 ikindi (afternoon) | +15° pm | `#608AB5` 0.62 0.080 250 | `#D7CCBF` 0.85 0.022 70 | `#E7D4BB` 0.88 0.040 75 | `#BBC5D1` 0.82 0.020 250 | `#D2BDA6` 0.81 0.040 70 | `#D4C4B3` 0.83 0.030 70 | `#AFA390` 0.72 0.030 80 | `#A1937D` 0.67 0.035 80 | `#8D826B` 0.61 0.036 85 | `#7F6F59` 0.55 0.038 75 | `#8F7C6B` 0.60 0.034 65 |
| N8 akşamüstü (low gold) | +4° pm | `#607CA4` 0.58 0.070 258 | `#CFBAA3` 0.80 0.040 70 | `#F2C89C` 0.86 0.075 68 | `#B09EAE` 0.72 0.030 330 | `#D2B599` 0.79 0.050 65 | `#B69B8A` 0.71 0.040 55 | `#AC8F78` 0.67 0.048 60 | `#A2866F` 0.64 0.048 62 | `#8F745F` 0.58 0.046 60 | `#7E6250` 0.52 0.046 55 | `#8A6E5B` 0.56 0.046 55 |
| N9 gün batımı (town in shadow, ridge lit) | −0.5° pm | `#5E759B` 0.56 0.065 260 | `#BFA49B` 0.74 0.035 40 | `#F3BF91` 0.84 0.085 62 | `#A08390` 0.64 0.040 350 | `#B99683` 0.70 0.050 50 | `#6B5E6E` 0.50 0.030 320 | `#B28774` 0.66 0.060 45 | `#4F4A5B` 0.42 0.030 300 | `#474557` 0.40 0.030 290 | `#3A3C4C` 0.36 0.028 280 | `#3E4151` 0.38 0.026 275 |
| N10 gurup dikişi (dusk seam, Belt of Venus E) | −4° pm | `#506386` 0.50 0.060 262 | `#887B8C` 0.60 0.030 320 | `#DFAB7F` 0.78 0.085 62 | `#8F696F` 0.56 0.050 8 | `#91726C` 0.58 0.040 30 | `#494556` 0.40 0.030 295 | `#574757` 0.42 0.034 325 | `#313141` 0.32 0.028 285 | `#2D2F3E` 0.31 0.028 280 | `#272A38` 0.29 0.026 275 | `#2B303D` 0.31 0.025 270 |
| N11 mavi saat (blue hour) | −9° pm | `#2C3D5D` 0.36 0.060 262 | `#4C586F` 0.46 0.040 262 | `#8E6C55` 0.56 0.055 55 | `#3C4760` 0.40 0.045 265 | `#39495A` 0.40 0.035 250 | `#282D3C` 0.30 0.028 268 | `#1E2433` 0.26 0.030 268 | `#171D29` 0.23 0.025 265 | `#151A26` 0.22 0.025 265 | `#101621` 0.20 0.023 262 | `#141B25` 0.22 0.022 258 |
| N12 yatsı (last glow) | −16° pm | `#121D30` 0.23 0.040 262 | `#263142` 0.31 0.034 258 | `#4A352B` 0.35 0.035 45 | `#402F21` 0.32 0.034 60 | `#121B26` 0.22 0.026 252 | `#18202B` 0.24 0.024 258 | `#101620` 0.20 0.022 260 | `#0C121A` 0.18 0.020 258 | `#0A1018` 0.17 0.020 258 | `#080E15` 0.16 0.018 256 | `#0A1017` 0.17 0.018 252 |

Notes: the morning keys mirror the evening ones only in the sky (the Belt of Venus is on the **left** at dawn, over the
sea, and on the **right** at dusk, over the ridge); the land does not mirror (the ridge is backlit in the morning and
lit last in the evening). The warm `hW`/`hE` at night is the skyglow of the coastal towns (left) and the İzmir dome's
skirt (right), kept at C ≤ 0.035. A lodos day lowers every far L-step to the sky by half (V 8 km); a poyraz day doubles
the far contrast (V 60 km) and cools `hN` by 8° of hue.

### 4.3 West table — vista D (yaw 242°)
Columns: `zen` frame top, `hSun` horizon below the sun, `hL` / `hR` horizon at the left (S) / right (NW) edges, `glow`
the sky within 5° of the sun, `glit` the glitter road, `seaF` / `seaN` far / near sea, `isl` island, `coast` plain and
coast, `roofs` lower town.

| key | sun | zen | hSun | hL | hR | glow | glit | seaF | seaN | isl | coast | roofs |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| W1 öğle | +33° (S, 55° left of view) | `#5C8EBA` 0.63 0.085 246 | `#DFD6C8` 0.88 0.022 80 | `#E1DACB` 0.89 0.022 85 | `#C6D3DB` 0.86 0.018 235 | `#E6DDCC` 0.90 0.025 85 | `#E4DDCF` 0.90 0.020 85 | `#A3C3D7` 0.80 0.045 236 | `#648CA2` 0.62 0.055 232 | `#B3BCC5` 0.79 0.016 250 | `#9A927C` 0.66 0.032 90 | `#8B7567` 0.58 0.034 55 |
| W2 ikindi | +15°, az 225 | `#5C83AF` 0.60 0.080 252 | `#F4E3BF` 0.92 0.050 85 | `#ECDCC1` 0.90 0.040 80 | `#BECDD8` 0.84 0.022 240 | `#FFECC1` 0.95 0.060 85 (HDR) | `#FEF0D4` 0.96 0.040 85 | `#D7C9B2` 0.84 0.035 80 | `#6B8496` 0.60 0.040 240 | `#AAB2BE` 0.76 0.020 260 | `#7E7361` 0.56 0.030 80 | `#776557` 0.52 0.032 60 |
| W3 akşamüstü | +4°, az 248 | `#647BA1` 0.58 0.065 260 | `#FFD39D` 0.90 0.090 68 (HDR) | `#DCBEA4` 0.82 0.050 62 | `#D0B8AF` 0.80 0.030 40 | `#FFE3A4` 0.95 0.100 70 (HDR) | `#FFEDBA` 0.97 0.080 72 (HDR) | `#DBB597` 0.80 0.060 60 | `#5A6B7D` 0.52 0.035 250 | `#837C90` 0.60 0.030 300 | `#665349` 0.46 0.030 50 | `#5C483F` 0.42 0.032 45 |
| W4 gurup (sun on the line) | 0° | `#5C6F92` 0.54 0.060 262 | `#FFBF88` 0.86 0.110 58 (HDR) | `#CD9F8F` 0.74 0.060 40 | `#BD9B9A` 0.72 0.040 20 | `#FFD692` 0.93 0.120 62 (HDR) | `#FFD5A1` 0.92 0.100 60 (HDR) | `#D09E83` 0.74 0.070 50 | `#4E5969` 0.46 0.030 260 | `#6F6478` 0.52 0.035 310 | `#45332D` 0.34 0.028 40 | `#3F2E2B` 0.32 0.026 30 |
| W5 dikiş (green and gold) | −3° | `#4B5E80` 0.48 0.060 262 | `#E8B181` 0.80 0.090 62 | `#AF8783` 0.66 0.050 25 | `#A38386` 0.64 0.040 10 | `#DFC98E` 0.84 0.080 90 | `#B89781` 0.70 0.050 55 | `#B08877` 0.66 0.055 45 | `#404858` 0.40 0.030 265 | `#4A4458` 0.40 0.035 300 | `#262432` 0.27 0.025 290 | `#252532` 0.27 0.024 285 |
| W6 mor ışık (purple light) | −6° | `#3C4D6E` 0.42 0.060 264 | `#BF8B6E` 0.68 0.075 50 | `#806579` 0.54 0.045 335 | `#736278` 0.52 0.040 320 | `#9D7A8D` 0.62 0.050 345 | `#8B6C67` 0.56 0.040 30 | `#8D6B65` 0.56 0.045 30 | `#303848` 0.34 0.030 265 | `#323042` 0.32 0.032 290 | `#181A25` 0.22 0.022 280 | `#171A25` 0.22 0.022 275 |
| W7 mavi saat | −9° | `#2C3D5D` 0.36 0.060 262 | `#8A6554` 0.54 0.055 45 | `#4A5269` 0.44 0.040 270 | `#424D63` 0.42 0.040 265 | `#795C4C` 0.50 0.045 50 | `#695347` 0.46 0.035 50 | `#614E3F` 0.44 0.035 60 | `#262E3D` 0.30 0.030 262 | `#202332` 0.26 0.028 275 | `#10131D` 0.19 0.020 270 | `#12161F` 0.20 0.020 265 |
| W8 yatsı (the crescent setting) | −16° | `#101A2D` 0.22 0.040 262 | `#483229` 0.34 0.035 45 | `#242E3E` 0.30 0.032 258 | `#212C3B` 0.29 0.032 258 | `#4A392F` 0.36 0.030 50 | `#1F2A35` 0.28 0.026 250 | `#18232E` 0.25 0.026 252 | `#0B121B` 0.18 0.022 255 | `#101621` 0.20 0.024 262 | `#0B1017` 0.17 0.018 258 | `#0A1017` 0.17 0.018 252 |

The sun disc at W3–W4: pale yellow-white `#FFF1D0` (clean air), flattened by refraction near the line; deeper orange
only on a smoke or lodos-dust evening named in the scene file. The thin yellow-green band between the warm horizon and
the blue (W5) is ≤ 1.5° tall and C ≤ 0.06. Night keys of D follow N0/N1 with the sea a step below the sky.

### 4.4 How the land tells the hour (the cues, in order) [C for times; late Oct UTC+3 / 20 Nov UTC+2]
- **Night (N0/N1).** The constellation (below); the press; the lamp boats' row; a car every few minutes on the plain
  road; under a moon, lime-wash and the ridge's limestone are the only light land.
- **First light (N2), 06:07 / 05:27.** The sky over the ridge (right) goes colourless-pale first; the ridge becomes a
  sharp dark line; the left over the sea stays night. In Ramadan (to 13 Nov) the sahur kitchens go dark after the
  morning call (*imsak*, ≈ 06:00 / 05:00); the bakery stays lit.
- **Dawn seam (N3), sun −6° → 0°, 28 min.** Earth's shadow and the pink Belt of Venus low in the **west** over the sea
  (left edge of north frames; full in D); the cape and the island turn pink-grey before anything else; the street is
  still blue.
- **The hill's shadow withdraws (N4), sunrise → +11°.** First sun on the ridge's rim (07:33 / 06:57, a backlit edge),
  the island's east faces (≈ 07:45), the open sea (07:56 / 07:20), the coast (08:11 / 07:36), the plain road (08:19 /
  07:43), the gate and the press (08:23 / 07:46), the cemetery knoll and the tower's top (08:28 / 07:50), the square
  (08:31 / 07:57), the ravine floor (08:47 / 08:21). **This is the morning clock of Saatli: a line of light crossing
  the sea and the plain toward the town.** "First light on the ridge" is false here at dawn (the sun rises behind it);
  it is true at dusk.
- **Mid-morning to noon (N5, N6).** Far shadows point away-left, then straight away; terrace walls draw contour lines
  in raking light until ≈ 10:00; the sea turns from pewter to the pale blue of N6; harvest figures from 08:30.
- **Afternoon (N7).** Shadows swing away-right; chimney smoke from 16:30, in still air a flat layer at roof height.
- **Low gold (N8) and sunset (N9).** The island's shadow crosses the sea toward the coast from ≈ 17:30 (29 Oct); the
  shore goes into shadow at 18:02, the plain 18:04, the town 18:08; **the ridge and the knoll's cypresses hold the
  last sun until 18:17** — lit land above dark land.
- **Dusk seam (N10), 28 min.** Earth's shadow rises on the **right** (east) with the Belt of Venus above; the left keeps
  the warm band; the street lamps come on all at once (photocell, sun ≈ −2°), the plain road's sodium string with them.
- **Blue hour (N11) and yatsı (N12).** Windows come on in their drawn order; lamp boats switch on at sea; the first stars
  in the north-east; the smoke layer turns from grey to blue.

**The window constellation (B, A′, C, E).** Every far window has an ID tied to a household or a named minor house,
with on/off hours and a light kind (bulb hums, flame flickers). Order on an ordinary evening: (1) the press, 16:30;
(2) street lamps and the road string, sun −2°; (3) old people's kitchens, −4° to −8°; (4) the coffeehouse; (5) family
kitchens, −8° to −12°; (6) the TV rooms' cool flicker (2004), 19:30–23:00; (7) off: most by 23:00, the last at 00:30.
Before dawn: the bakery at 03:30; in Ramadan the **sahur constellation** 03:45–06:00 (about a third of the houses,
kitchens at the back show as yard glow, not as windows); then the early risers after the call. Never more than 12 %
of far windows lit at once outside sahur. **A household made whole adds a flame-lit door lamp to the constellation
at dusk, from then on.**

---

## 5. The forty days (calendar for the level designers)

Mourning day 1 = 27 Oct (death); kırkı = **5 Dec**. Weather is designed (true to the season, not to the 2004 record).

| date 2004 (day) | sun / moon | air (V) | the land | what changes in the vistas |
|---|---|---|---|---|
| Wed 27 Oct (1) | sunset 18:19, dusk ends **18:46**; full moon rising E at 18:47 | still, 30 km | burnt-gold grass, poplars yellow | his last lighting at 18:47; the lantern's hour |
| Thu 28 Oct (2) | **eclipse 05:24–06:44**, copper moon low W | still | — | the funeral after the noon prayer; condolence chairs out |
| Fri 29 Oct (3) | moon 99 %, 40° W at 05:17 | pastırma, 15 km, gold haze | flags on balconies (Republic Day) | **P: arrival 05:17 (B, moonlit, sahur lights)**; flags as far points (≤ C 0.11 at the near edge) |
| Sun 31 Oct (5) | clocks back 04:00 → 03:00 | pastırma | — | every clock in town moves except the tower's |
| Mon 1 Nov (6) | sunset 17:13 | 15 km | **harvest begins**: nets under trees, families, the press on all night | C, E: nets as colour patches (12 px at 1 km), tractors; E: press lit all night from today |
| Wed 3 Nov (8) | cirrus from SW, a 22° halo round the sun | 20 km | — | the peppers come in (A's secret); far islands soften |
| Thu–Fri 4–5 Nov (9–10) | **first lodos and the first rain**; Venus and Jupiter < 1° apart before dawn (E, out of frame) | **8 km**, low brown-grey cloud | stone and tiles darken one to two stops; roofs mirror the sky | island gone in D; whitecaps; smoke torn NE; no lamp boats |
| Sat–Mon 6–8 Nov (11–13) | poyraz clearing; last quarter 5 Nov | **60 km** | washed air, hard shadows | the island's ridge shows texture; the press's steam flat on the morning of the 6th; stream black below it |
| Tue–Wed 9–10 Nov (14–15) | Kadir night (9/10 Nov, to check); old crescent ESE at dawn | 30 km | — | the minaret's ring lit and the mosque yard full (B, D at night); **10 Nov 09:05 sirens: tractors and cars stop on the plain for a minute** |
| Fri 12 Nov (17) | **new moon**: darkest nights | 30 km | grass sprouting green | the most stars of the game (from C and E only; never over lit streets) |
| Sat 13 Nov (18) | arife; last sahur | 30 km | — | **many far figures in the cemetery** (B's knoll) in the morning |
| Sun–Tue 14–16 Nov (19–21) | **Bayram; 14 Nov crescent 5 %, 7.5° at az 226°, 17:12** | 30 km | planes rust-yellow, dropping | D: the crescent; the minaret's ring dark from the 14th; visitors on every lane |
| Wed–Mon 17–22 Nov (22–27) | high pressure, still clear nights; first quarter 19 Nov | 30 km by day | **valley fog on the plain at dawn (18–21 Nov)**, burning off by 09:30; **first hoarfrost 21 Nov** on the plain's fields and in the town's shade | C, E: the fog lake; A, C: frost where the sun has not yet come; poplars bare by the 20th |
| Tue–Thu 23–25 Nov (28–30) | second lodos front, rain | 8 km | ground green, puddles | as 4–5 Nov; plane leaves stripped by the wind |
| Fri–Sun 26–28 Nov (31–33) | **full moon 26 Nov**, rising ENE at sunset; karayel | 60 km | persimmons orange on bare branches | moonlit nights (N1): silver land, few stars; the island sharp at dawn |
| Mon–Sat 29 Nov–4 Dec (34–39) | short days (sunset 16:52); waning moon | 15 km, grey, drizzle | planes bare by 3 Dec; harvest ending; pruning fires | low cloud on the ridge; smoke layers; the constellation earlier (16:50) |
| **Sun 5 Dec (40)** | sunset **16:52 at 241.6°**; moon 43 % rises near midnight | still, cold, 30 km | kırk mevlidi at the mosque | **D: the sun sets beside the cape's tip into the open sea**; the whole town's door lamps |

Shorter days in numbers: sunset moves from 18:19 (27 Oct) to 17:13 (1 Nov, clock change) and 16:52 (5 Dec); the
morning call from ≈ 06:05 to 05:40 local; the evening constellation starts 90 min earlier by the clock over the game.

---

## 6. The layer contract (pipeline ↔ engine) [P unless marked]

### 6.1 The stack
| # | layer | z (m) | built as | in Blender previz | in Unreal | moves |
|---|---|---|---|---|---|---|
| 0 | framers | −7 … −1.5 | geometry | same | same, defocused 9–29 px | leaves, wire, laundry |
| 1 | play | −1.5 … 1.5 | geometry | same | same | everything |
| 2 | near | 1.5 … 8 | geometry (façades) | same | same | shutters, smoke |
| 3 | mid | 8 … 60 | geometry; the tower here or at the far-near edge, always real | same | same, Lumen, real window lights | smoke, people at windows |
| 4 | far-near | 60 … 400 | **relightable plate on relief** (decimated terrain + house boxes, 2–5 k tris) | plate + Cycles bake | opaque material on the relief mesh | cypress sway (vertex), smoke cards |
| 5 | far | 400 … 4 000 | relightable plate on relief | same | same | cloud shadows (shared), vehicle lights (W channel) |
| 6 | sea / island / ridge strip | 4 … 40 km | plate strip + live sea glitter | same | same, BC6H | glitter, boats |
| 7 | clouds | 2 … 8 km | painted cloud cards with normal + thickness, lit live | same | same; volumetric only for set pieces after profiling | drift with the one wind |
| 8 | sky | ∞ | live atmosphere + true stars, moon, planets (no DOF) | `pipeline/sky` render | Sky Atmosphere + custom star layer | rotates with the hour only |

Relightable plate channels (one set per layer per vista, baked once): **A** albedo with AO (BC7, may be over-painted),
**N** normal in camera space (BC5), **T** sun-time (BC5: the minute the sun arrives and leaves, per pixel, for the
date range, from ray-marching the relief along the true solar path — §4.4's numbers are this map at single points),
**W** window/lamp IDs (R8 → a household table with on/off hours and light kind), **Z** linear depth (R16) for in-layer
haze. Material: `L = A·(sky_fill·AO + sun·max(N·S,0)·vis(T,hour) + moon·…) + W·emission(hour)`, then atmosphere by
the engine (plates are baked **without** atmosphere; the previz applies the same formula on Z). On top, the **art keys
of §4** as per-layer grades (lift, tint, haze density, a painted glint/cloud-shadow overlay), interpolated by sun
altitude. **Frost** in study (c) is `T` used as a mask: rime exists where the sun has not yet arrived today.

### 6.2 Sizes, counts, budgets
- Card width = visible width at its depth + the zone's camera travel, × 1.2; density 2160p px/m at that depth. Typical:
  layer 4 at 150–400 m: 8192 × 4096; layer 5: 8192 × 2048; layer 6 strip: 8192 × 1024 (BC6H). Streaming virtual
  textures for anything over 4K; at most two art keys resident per layer.
- Plate sets per vista: A 1 (L4), B 3 (quarter, gap/plain, sea strip), C 3, D 3, E 2 → **12 plate sets for the town**
  (vistas are shared between spaces, not made per space). ≈ 150 MB each with mips before streaming; resident per frame
  ≤ 400 MB for far layers; GPU cost of the plate materials ≤ 0.6 ms at 1440p on the target card (to be profiled).
- Fallback if relighting is too heavy: beauty plates every 60 min by day and every 15 min within 90 min of sunrise
  and sunset (≈ 26 per layer per day), cross-faded — accepted only for layers whose shadows are short (6, 7).

### 6.3 Parallax at the game camera, and what must never happen
Screen shift for a 30 m camera move along a street at 1080p (117 px/m at the play plane; speed 21/(21+z)):

| z | play 0 | 8 m | 60 m | 150 m | 400 m | 2 km | 10 km | island 22 km | stars |
|---|---|---|---|---|---|---|---|---|---|
| shift (px) | 3 510 | 2 540 | 910 | 431 | 175 | 36 | 7 | 3 | **0** |

Never, while the camera moves 30 m: a layer moving at a speed that does not match its land position (a far light
sliding against its hill); a card's edge or a seam where two layers meet on open ground coming into frame at the
zone's extremes (check both ends and the jump apex); stars or the moon translating with the camera (they turn only
with the hour); a landmark (tower, minaret, knoll) existing in two layers; detail under 2 px shimmering; a shadow
jumping between keys; plate atmosphere doubling the engine's; any pop when the astrolabe turns the hour (bindings
smooth over 0.6 s; the keys interpolate continuously by sun altitude).

### 6.4 A vista as data
One file per vista, `Sunturn/SourceAssets/vistas/<id>.vista.json` (format to be added to `DATA_FORMATS.md`), written by
the artists' tool (`pipeline/vista/`, to be built), read by the Blender previz and by the engine import:
```
{ "id": "saatli_B", "type": "semi_closed", "frame": {"origin_W": [0,0,160], "yaw_deg": 0},
  "zones": [{"space": "meydan", "camera": {"dist": 21, "height": 2.6, "pitch": -1.9, "vfov": 24.7}}],
  "atmospheres": {"clear": 30000, "poyraz": 60000, "pastirma": 15000, "lodos": 8000},
  "layers": [{"id": "L4_quarter", "z": [150, 420], "kind": "plate_relief", "relief": "saatli_B_L4.glb",
              "channels": {"A": "…", "N": "…", "T": "…", "W": "…", "Z": "…"}, "px": [8192, 4096]}, … ],
  "skyline": {"computed_from": "relief", "polyline_el_deg": […]},
  "keys": "north", "windows": [{"id": 17, "household": "H05", "on": "sun<-6 pm", "off": "23:10", "kind": "bulb"}],
  "far_secret": {"what": "fresh grave, temporary marker", "where_W": [262, 566, 261], "from_day": 1, "until_day": 40},
  "movers": ["smoke_quarter", "plane_crown", "plain_cars"], "wind": "shared" }
```

---

## 7. What the look-dev builds next — three studies

Common to all three: Blender 5.3, Cycles CPU, 2 threads, `nice -n 10`, one render at a time; working size 960 × 540
(16:9) or 960 × 402 (2.39:1), 32–64 samples; finals 1920 wide only for the chosen frame. Relief from §2.2 (proxy for
layers ≥ 400 m), the town's near and mid from the KF1 kit. Sky from `pipeline/sky/` if it exists, otherwise from the
positions in this draft (marked [C]) and the KF1 Hipparcos tool. Every study delivers: the frame, the same frame
without the play plane (`backdrop_study`), a 96-px thumbnail, a greyscale, and a `measure.py` sheet against P1, P3/P2,
P4, P6, P7, P8, P13, P14.

### (a) "05:17, iki saatin gecesi" — the night of the two clocks (vista B; the first frame of the game)
- **Cameras.** KF1 Frame B (`LOOK_FRAME_BRIEF` §5: S (104.8, 1.2, −34.0) → (104.8, 6.0, 0), tilt 8°, 2.39:1) and the
  game camera (Frame A); plus one still from **B′**, a crane top at 30 m above the square for the star clock.
- **Date and sky.** **2004-10-29 05:17 UTC+3** (02:17 UT): sun −27.7° (full night, no seam); moon **99 % waning, 40°
  high at az 262°** — outside the frame, 98° to the left — so the scene is **moonlit from behind-left**: lime-wash
  and the ridge's limestone pale, the quarter's west faces lit, every far shadow pointing away-right. Key N1. Limiting
  magnitude ≈ 3.5: the north sky below 20° holds only a handful of faint stars (none brighter than mag 2.2 — Deneb at
  −1.6° and Eltanin at 0.4° are behind the land); Kochab, Pherkad and Thuban stand at 25–29° (B′ only).
- **Layers.** Mid: tower, square edge, the retaining wall; L4 the quarter (houses, plane crown, the minaret, sahur
  windows), L4b the mosque yard gap, L5 plain lights through the gap (press dark before 1 Nov; three farm lights; a
  sodium string), L6 the sea band with seven lamp boats and the cape, knoll with the fresh grave at the right edge;
  sky N1 with thin cirrus lit on the moon's side.
- **What it must prove.** (1) A moonlit night that is night, not day-for-night: frame mean 0.20–0.26, land C ≤ 0.035,
  chromaticity of night areas near x,y (0.29, 0.28). (2) The backdrop separates into five masses at 96 px with the
  tower lighter-backed (ΔL ≥ 0.10). (3) The sahur constellation is drawn (groups and gaps, ≤ a third of windows), not
  scattered, and nothing in it outshines the lantern. (4) The sky is sparse and true — the even field of dots of pass
  09 is false twice (moon up; north sky). (5) Through the gap the sea is a step lighter than the land and darker than
  the horizon sky. (6) P14: the vista behind the pool is ≥ 0.12 darker than the pool's wall.

### (b) "Gurup" — the seam of the day (vista D; the most important sky of the game)
- **Camera.** W (−160, 170), eye h 144 (the parapet's play plane 21 m in front), **yaw 242°, pitch +3°**, vertical FOV
  24.7°, 16:9; Lale seated on the parapet, right third, as a silhouette.
- **Date and hours.** **2004-11-14 (Bayram)**: a strip of seven frames at sun +4° (16:35), +1°, 0° (17:01, az 247°,
  setting onto the island's low south slope), −3° (17:12: crescent 5 %, 7.5° high at az 226°, 4.6° inside the left
  edge, with earthshine), −6° (17:27), −9° (17:42), −12°. Keys W3 → W8. One extra frame: 5 Dec 16:52, the sun clearing the
  cape's tip.
- **Layers.** Near parapet, cypress, plane framer; L4 roofs below with smoke; L5 plain and coast, the press, the
  jetty; L6 the sea with a live glitter road and the boats leaving in a line at −6°; L6b the island at V 30 km
  (t ≈ 0.07); clouds: a few high cirrus strands in the west catching colour last, low cumulus remnants losing it first.
- **What it must prove.** (1) Clean-air colour, not orange soup: colour only in a band over the sun and in the glitter
  (pixels C > 0.08 ≤ 25 % of the frame at W4, ≤ 15 % at W6); the land two flat values. (2) The far sea within ±0.08
  of the horizon sky above it; the island one flat step off the sky. (3) The minute is legible: the sequence reads as
  sunset → green-and-gold → purple light → blue hour in a strip of thumbnails. (4) The crescent at true size (23 px at
  1080p), lit limb down-right toward the sun. (5) Interpolation: 60 frames at 30 s steps from +4° to −9° at 240 × 135
  show no pop and no double shadow. (6) Lale reads against the sky at every key (ΔL ≥ 0.12).

### (c) "Üçüncü hafta, berrak sabah" — a clear morning in the third week (vista C)
- **Camera.** W (100, 330), eye h 198, yaw 0°, pitch +2°, vertical FOV 24.7°, 16:9.
- **Date and hour.** **2004-11-20 (Saturday; families in the groves), 08:05 UTC+2**: sun ≈ +9.5° at az ≈ 125°
  (behind-right); the lane has had sun since 07:50, the ravine below not yet. After a still clear night: V 60 km above
  the fog.
- **Layers.** Near: his garden wall, frost in its shadow on the grass and the cobbles (T-channel mask), the persimmon's
  last fruit; L4 the roofs below with smoke rising straight then flattening at the inversion; L5 the plain under a
  **flat fog lake** (top ≈ 60 m, lit gold-white from the right, the poplar tops, the eucalyptus and the press chimney
  piercing it); L5b the olive flank on the right with the harvest — coloured nets, ladders, groups of figures 300–700 m
  away (3–6 px tall), a tractor; L6 the sea beyond the fog, the cape sharp; L6b the ridge with long shadows pointing
  away-left.
- **What it must prove.** (1) The sun-time map: frost, wall shadows and the fog's lit top all agree with one sun at
  08:05, and a second frame at 09:30 shows the frost gone from where the sun has reached and the fog thinning.
  (2) Morning reads as morning to a stranger at 96 px (cool shadows, warm lit tops, low long shadows pointing
  away-left), distinct from N8 evening (P13). (3) The harvest reads as people at work without any figure under 2 px.
  (4) The fog is a lake with a level top below the town, never over it. (5) Far layers ≤ C 0.04 while the nets reach
  0.06–0.08 as tiny accents (< 1 % of frame).

---

## 8. Decisions taken here, and what I am least sure of
1. **The calendar** [D]. Death 27 Oct, funeral 28 Oct (the eclipse morning), arrival 29 Oct 05:17, kırkı 5 Dec. Then
   the lantern's **18:47 is the end of civil dusk on 27 Oct, not sunset** (18:19): grandfather lit it "when lamps are
   lit". The shop clock's aperture should show the sun just below the sea, not touching it. `LOOK_FRAME_BRIEF` (early
   October, "no moon but an old crescent in the east") and KF1's sky (built for 2026-10-05) are out of date against this
   calendar; the old crescent in the east is true only on 9–11 Nov, and it lies outside every north frame.
2. **Sahur at 05:17** [D]. The arrival falls in Ramadan: a third of the town is awake and eating at that minute. It is
   true and it gives the night its constellation; it changes the brief's "the town is asleep".
3. **The geography** [D]: a west-facing flank cut by an E–W ravine, so that one camera direction (north) yields closed,
   semi-closed and open vistas; the mosque yard as the only west frame; the island's south cape placed so the 40th
   day's sun meets the open sea. All are design, not survey; `SAATLI.md` (in progress) may move places — the vistas then
   move with them, not the principles.
4. **Least sure:** the computed times (my own low-precision sun and moon formulas, eclipse checked to 0.4°; the
   proxy relief decides the shadow times — they are right in order and to ±5 min, not to the minute); whether
   relightable plates (§6.1) give painterly results or need heavier over-painting per key (the look-dev decides); the
   swatch values, which are designed in OKLab on paper and not yet seen in a render — they will move; the limiting
   magnitudes under a moon and the visibility numbers per atmosphere; and whether players accept a vista (D) that is
   only ever visited at one hour.
