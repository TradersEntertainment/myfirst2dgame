# The rework's content, stage 2a — chapters II (Kapadokya) and III (Kyoto) and their memory dungeons

**Sahip için:**

*Bölüm II — Kapadokya (Balonların Vadisi, şafak):*
1. Vadide şafakta başlıyorsun: güvercinlik meydanında yanan fenere üşüşen üç güveyi, tüf tünelinde yaşlı bir zırhlı böceği (Lokum'un kabuğuyla ters çevirip ya da Kor Atılması'yla arkasına geçip) yeniyor, Lokum'u levhaya yollayıp yuvarlanan taş kapıyı açtırıyor, kayaya oyulmuş basamaklardan mağara evlerinin balkonlarına çıkıyorsun.
2. Vadideki sıcak hava sütunu seni ilk peri bacasının tepesine kaldırıyor (sütunun tepesine kadar binersen gizli çıkıntıdaki nişte Ayna Dişlisi var); baca tepelerinde bir karga ile yaşlı bir karga boşlukların üstünden dalıyor; Hıdır'ın meydanında demirhane var; Hıdır'ın Balon Odası'nın anı zindanında dönen dişlilere binip muhafızı yeniyorsun, Anı Çanı sana Güneş Çakılması'nı veriyor.
3. Zaman Köprüsü'nden sonra yolu çok yüksek bir kaya kesiyor: önündeki çatlak taşı Güneş Çakılması'yla kırıp yeraltı geçidine düşüyor, sıcak buhar deliklerini Kor Atılması'yla geçiyor, kayaya oyulmuş kilisede sıcak sütunlarla yükselen Kızıl Rüzgâr'ı yenip en yüksek peri bacasının tepesindeki feneri yakıyorsun (bot 2,7 dakikada, Kızıl Rüzgâr'a bir kez yenilerek bitirdi).

*Bölüm III — Kyoto (Bin Kapı, dolunay akşamı):*
1. Dolunay akşamında tapınak yolunun dibinde başlıyorsun: kırmızı kapılar koridorunun alçak tavanı altında iki zırhlı böcek, fener avlusunda yanan taş fenere üşüşen iki güve ve yaşlı bir güve var; Lokum tapınağın sürgülü kapısını levhada tutuyor, taş merdivenden tapınağın verandalarına çıkıyorsun.
2. Göletin üstündeki tapınak çatılarında bir karga ve yaşlı bir karga boşluklarda saldırıyor (gizli çıkıntıdaki nişte Ağır Çekiç Çarkı); Shokei'nin avlusunda demirhane; depo avlusunun çatlak taşını Güneş Çakılması'yla kırıp mahzendeki nişi buluyorsun; Shokei'nin Çan Odası'nın anı zindanında dönen dişliler, yaşlı bir böcek, muhafız var ve Anı Çanı sana Yankı Kesmesi'ni veriyor.
3. Şelalenin üstündeki Zaman Köprüsü'nden sonra tavanı alçak, uzun bir galeride güveler üstüne geliyor; seri vuruşun bitişi yankıyı önüne yolluyor, galerinin sonundaki kapı ancak Yankı Kesmesi senin olunca açılıyor; çan avlusunda Çan Gölgesi'ni yenip pagodanın tepesindeki feneri yakıyorsun (bot 2,3 dakikada ölmeden bitirdi).

Working copy `/home/user/wt/content` (base `b9d5611`). Log: `content__PROGRESS.md` (the stage 2a section). Nothing committed by
me (the director's snapshot `f71cc58` landed in the copy while I worked).

## What was built

| file | what |
|---|---|
| `tools/levels/chapters/2.json`, `3.json` | the two chapters' descriptions (modules, their parameters, the chapter's vocabulary and tints for the stand-ins, the abilities it assumes, the gear its record starts with, the "shut" proofs) |
| `Sunturn/Content/Sunturn/Data/probe_chapter2.json`, `probe_chapter3.json` | the chapters, written by the builder (69004 and 66573 bytes): combat chapters with their dungeon regions, bells, seams, townsperson, teach rows; II with its retuned warm column |
| `Sunturn/Content/Sunturn/Data/probe_feel.json` | chapter I: its `combat.teach` rows only (the parry in the moth square, under the crow and in the keeper's hall; the dash at the beetle's alley and the dash gap) |
| `tools/levels/modules.py`, `geom.py`, `build.py`, `reach.py`, `draft.py` | the builder's new parts (below); chapter I's file is byte for byte what it was but for its teach rows |
| `tools/levels/tests/test_stage2a.py` | 27 tests: the new modules, the model's new parts in small worlds, the two chapters (what their descriptions build, length, storeys, economy, lamps, foes, houses, bell, charms, cards, scenery ids; reach.py passes) |
| `native/demo/chapter_bot.cpp` | the bot generalized: the gear and abilities from the route's header, the bell's gift from the region, rides on the warm column, the slam, boarding and riding turning gears, walking foes on another storey left alone; it still plays chapter I to its pinned record byte for byte |
| `native/demo/test_chapters.cpp` | chapters II and III read as the shell reads them, II's column measured, III's gate, the two records |
| `native/demo/chapter2_route.txt`, `chapter2_record.txt`, `chapter3_route.txt`, `chapter3_record.txt` | the routes and the records |
| `native/demo/Makefile` | the chapters' targets only (below) |
| `native/demo/test_play.cpp` | two checks that pinned chapters II and III's old data (below) |
| `previews/levels/ch2_*`, `ch3_*` | 4 schematics, 12 frames, 2 contact sheets |

## What the builder gained (chapter I unchanged)

- **`vocab` and `tints`**: each country names the generated piece a stand-in needs and colours its stand-ins (tuff for
  Kapadokya; wood, vermilion and dark tile for Kyoto): a stand-in is what the engine shows until the piece is generated.
- **The far scenery layer** (`scenery.far`: trees, groves at their depth) and a module's **`props`** (a landmark placed
  by hand: Kyoto's torii corridor, its pavilion, its waterfall) and **`foes`** (extra foes, pairs by label): the chapters'
  own scenery ids only, placed again along the new length.
- **`updrafts` owned** (written when a chapter has a column), **`combat.teach`** rows, the street's framed height down to
  a passage under it.
- **Modules**: the roof run from a lip with a warm column, several crows (an elder), extra moths and a **backing wall**
  under the roofs (the lower half of the frame is never empty air); **turning gears** (`gear_turn`: circle and arc, in
  the dungeon's hall and gallery); the keeper's arena with its **columns**; **cracked floors**; a **street cellar** under a
  cracked slab; **`slam_descent`** (II act 3) and **`echo_gallery`** (III act 3).
- **reach.py**: the warm column as a lift (flights through it from their real start, ride strategies); turning platforms
  (sampled places joined by ride edges); cracked floors (a floor until broken; the slam's drop and the way back out);
  doors that open with an ability; the abilities a chapter starts with and its bell's gift; the mantle in the optimistic
  model (+0.3 m: the "shut" proofs are harder to pass); ceilings are never landed on; **"needs it" proofs** from the
  description: an optimistic world without the column, without the slam, without the echo.

## Chapter II as built — Kapadokya, the valley of balloons at dawn

Street x 0 - 177 (177 m), three storeys: the valley path (y 0), the cave houses' balconies and the fairy chimneys' tops
(3 - 5.6 m), the hidden ledge over the warm column (8.8 m) and the chimney's summit (12 m); act 3 also goes under the
street (the passage at -3.3 m). The dungeon: x 300 - 362 (62 m), 14.5 m high. She starts owning **Kor Atılması**; her
foes carry **04:30** (the dark before the dawn they waited three mornings for), the lit lamps **05:46**, the night lamp
takes 04:00 - 05:00 (a foe's hour on a capped staff lights it). Lokum's candle keeps grandfather's 18:30.

| act | module | x | what she meets |
|---|---|---|---|
| 1 | start (street run) | 0 - 9 | Lokum, the start lamp (lit 05:46), a cave house's balcony with a crate |
| 1 | square (moth lamp square) | 9 - 25 | the dovecote square: its lit lamp hunted by **three moths** (a pair and one), the night lamp, lamp_1, two pogo bulbs, a balcony, a bell, signs |
| 1 | tunnel (beetle gate) | 25 - 34 | the tuff tunnel (ceiling 2.2 m): **an elder beetle** (Lokum's shell flips it; Kor Atılması passes through it to its back), a moth at the mouth |
| 1 | stonedoor (Lokum plate door) | 34 - 43 | the rolling stone door Lokum holds on its plate (Q) |
| 1 | steps (stair up) | 43 - 53 | steps cut up the cliff to a 3 m terrace, lamp_2 |
| 2 | caves (balcony run) | 53 - 66 | three carved balconies (4.4 - 4.6 m) over the lane, a moth pair, the storey-2 niche (22); in the lane the Wind Cave (seam_2: the small memory room) |
| 2 | chimneys (roof run from a lip) | 66 - 98 | the gully's lip (lamp_gully); **the warm column** (71.3 - 74.5) lifts her to the first chimney (5.6 m) — and, ridden to its top, to the hidden ledge (8.8 m) and its niche: **Ayna Dişlisi** (storey 3, 25 sparks); four chimney tops (gaps 2.4, 3.6, 4.6 m), lamp_chimney on the second, **a crow and an elder crow** over the gaps, a moth; the gully's far wall behind |
| 2 | forge (forge square) | 98 - 112 | lamp_3, **Hıdır** (the townsperson, the forge), door lamps, two pogo bulbs, a pigeon, a balcony |
| 2 | seam (seam house) | 112 - 129.5 | **Hıdır's Balloon Room** (seam_1: E opens the dungeon), the storey-1 niche (22), the chasm (8.5 m) the Time Bridge spans |
| 3 | rock (slam descent) | 129.5 - 149.5 | lamp_4; a tuff citadel 12 m high across the way; **the cracked slab** before it: **Güneş Çakılması** breaks it and she drops into the underground passage (a beetle and a moth pair); the low passage under the rock's foot with **a hot vent** (Kor Atılması); the old stair up |
| 3 | church (keeper's arena) | 149.5 - 168 | lamp_5, the rock-cut church: **Kızıl Rüzgâr** between gates 151.7 - 166.9 (15.2 m: the 21 m camera), **two warm columns** in its floor (5.0 m/s, to 5 m) while the fight is on |
| 3 | chimney (tower climb) | 168 - 177 | ledges up the tallest fairy chimney, two pogo bulbs, the summit (12 m): **the summit lamp** (the chapter's end) and the gate |

**Lamps:** 11 on the street (+ 2 ground lamps in the dungeon); the largest gap on the street 29.3 m (lamp_3 to lamp_4).
**Camera clamps:** street 7.3 - 169.7, dungeon 307.3 - 354.7. **The gate:** (176.4, 12). **Backdrop:** II's own four
cards (far ×1.66, near ×2.04) cover 19, 21, 22 m at 16:9 and 21:9 with the 10 % margin, the frame from -3.7 m (the
passage) to 13.7 m; the dungeon's view stays clear of them. **Teach rows:** Lokum (Q) at the elder beetle's tunnel
(25 - 34), the parry under the crows (80 - 98), focus in Hıdır's square (98 - 112).

**The warm column (the brief's item 2): the numbers.** Integration A measured v1.0's column (1.7 m/s at 30 m/s², top
2.9 m over v1.0's floor) only slowing her under the rework's 107 m/s² fall: a jump in it peaked at 2.443 m against
2.400 m. **Retuned: `up_speed` 5.0 m/s, `accel` 180 m/s², `top_y` 9.4 m, x 71.3 - 74.5 (3.2 m wide)**, rising out of the
gully at its lip. Why these: 180 m/s² beats the fall (107) and the release cut's gravity (about 140 m/s², a jump let go
while rising) so she rises whether she holds the jump or not; 5.0 m/s is a ride you see (about 2 s from the lip to the
top), not a launch; the top at 9.4 m is 0.6 m over the hidden ledge, so riding it to the top reaches the secret while
drifting off at 5.6 m reaches the path. **Measured in the lab** (`test_chapters.cpp chapter2_column`, every
configuration): a jump from the lip into it, the stick let go while it lifts her, **peaks at 9.438 m and, the stick on
again, lands on the first chimney (x 74.5 - 77.8); the same jump with the column taken away peaks at 2.400 m.**
**The crossing needs it:** reach.py's "needs it" row — the optimistic model (jump 2.8, double 2.0 with the mantle, the
springboard, the dash) gets from the lip to the first chimney (5.6 m up, 3.5 m across) only on the column; no foe is
within 9 m of it (a pogo off a foe could otherwise lift her). The bot crossed it on the column (2610 → 3012 steps).
**The keeper's arena** has its own two columns (`arena.updrafts`, the same 5.0 m/s and 180 m/s², to 5 m: Kızıl Rüzgâr
floats 3.5 m over its floor; ruling 28).

**The memory dungeon — Hıdır's Balloon Room** (dark gold, x 300 - 362; entry 303, checkpoint at the entry):
storey A (y 0, 300 - 325): dg_lamp_1, Lokum's plate and the door it holds, the first fight (a beetle and a moth pair),
a fixed gear step (1 m) and **a turning gear (a circle about (321.4, 3.6), r 1.8 m, 540 steps a turn)** up to storey B;
storey B (y 5): the gallery by the gear, the drop over storey A with **a pogo chain of four bulbs**, the west gallery,
**a turning gear (an arc of 180° on the west, r 2.55 m, 600 steps there and back)** up to the crown; storey C (the crown,
y 10, over the burner's machine block): the second fight (**an elder moth**, marked: a fragment, and a moth),
dg_lamp_2, the guardian **muhafiz_kapadokya**'s arena (326 - 344), **the Memory Bell (Güneş Çakılması, one core, the
Time Bridge)** at 348, the exit door at 354, the dungeon's niche (20). Its bell: `{"point": "memory_bell", "ability":
"sun_slam", "cores": 1, "bridge": "time_bridge", "reach": 1.5, "reach_up": 3}`.

## Chapter III as built — Kyoto, a thousand gates, the evening of the full moon

Street x 0 - 177 (177 m), three storeys: the approach and the courts (y 0), the verandas and the temple roofs (3 -
5.6 m), the hidden ledge (8.8 m) and the pagoda's top (12 m); a cellar under the store court (-2.8 m). The dungeon:
x 300 - 360 (60 m), 14.5 m high. She starts owning **Kor Atılması and Güneş Çakılması**; her foes carry **17:55** (the
evening bell rings five minutes early); the lit lamps 18:00; the early lamp takes 17:50 - 18:00.

| act | module | x | what she meets |
|---|---|---|---|
| 1 | start (street run) | 0 - 10 | Lokum, the start lamp (lit 18:00), a temple house's veranda, a torii gate |
| 1 | torii (beetle gate) | 10 - 22 | the corridor of vermilion gates (ceiling 2.2 m): **two beetles** in its narrow way (Kor Atılması through them, the wave pierces their armour), a moth at its mouth |
| 1 | court (moth lamp square) | 22 - 38 | the lantern court: its lit lamp hunted by **a moth pair and an elder moth**, the early lamp, lamp_1, two pogo bulbs, a veranda, a bell, signs, a torii |
| 1 | gate (Lokum plate door) | 38 - 47 | the temple's sliding gate Lokum holds on its plate |
| 1 | stair (stair up) | 47 - 57 | the stone stair up the hill, lamp_2 |
| 2 | verandas (balcony run) | 57 - 70 | three verandas over the lower path, a moth pair, the storey-2 niche (22); in the path the Incense Temple (seam_1: the small memory room) |
| 2 | roofs (roof run) | 70 - 96 | four temple roofs over the pond (gaps 2.4, 3.6, 5.0 m), lamp_roofs, **a crow and an elder crow** over the gaps, a moth, the hidden ledge (8.8 m) and its niche: **Ağır Çekiç Çarkı** (storey 3); the pond's far bank behind |
| 2 | court2 (forge square) | 96 - 110 | lamp_3, **Shokei** (the townsperson, the forge), the temple pavilion behind, door lamps, two pogo bulbs, a pigeon |
| 2 | store (street run with a cellar) | 110 - 116 | the court's cracked paving: **Güneş Çakılması** opens it, the cellar below holds the storey-1 niche (22); she jumps out through the hole |
| 2 | bellroom (seam house) | 116 - 133.5 | **Shokei's Bell Room** (seam_2: E opens the dungeon), the ravine of the falls (8.5 m) the Time Bridge spans, the waterfall behind |
| 3 | gallery (echo gallery) | 133.5 - 149.5 | lamp_4; a long roofed gallery (ceiling 1.9 m: no jump) where **a moth pair and an elder moth** come at her — the finisher's echo (Yankı Kesmesi) reaches 8 m ahead; at its end **the gate that stands until Yankı Kesmesi is hers** |
| 3 | bellcourt (keeper's arena) | 149.5 - 168 | lamp_5, the bell court: **Çan Gölgesi** between gates 151.7 - 166.9 (15.2 m) |
| 3 | pagoda (tower climb) | 168 - 177 | ledges up the pagoda, two pogo bulbs, the summit (12 m): **the summit lamp** and the gate |

**Lamps:** 10 on the street (+ 2 ground lamps); the largest gap 33.3 m (lamp_3 to lamp_4, over the store and the bell
room). **Camera clamps:** street 7.3 - 169.7, dungeon 307.3 - 352.7. **Backdrop:** III's one card (far ×1.41) covers
every view; the dungeon's view clear. **Teach rows:** the wave in the torii corridor (10 - 22), the parry under the
crows (70 - 96), focus in Shokei's court (96 - 110).

**Why the gate is a door by ability.** In the code today the echo hits foes, keepers and breakables only, and walls
stop it: nothing in the world answers it. So act 3's gate is integration B's door with `"ability": "echo_cut"` (it
stands until she owns Yankı Kesmesi, open from then on; reach.py proves nothing gets past it without), and the gallery
in front of it is built so that the echo is the natural tool (low ceiling, foes coming down a narrow way). A request
for an echo-struck gong is below, so the gate can answer the echo itself.

**The memory dungeon — Shokei's Bell Room** (dark gold, x 300 - 360): storey A (y 0, 300 - 324.5): dg_lamp_1, the
plate door, the first fight (**two beetles** and a moth), a fixed gear step and **a turning gear (an arc of 180° up
its east side about (321.2, 3.6), r 1.8 m, 480 steps there and back)** to storey B; storey B (y 5): the gallery by the
gear, **a pogo chain of five bulbs** over the drop, the west gallery, **a turning gear (a circle about (303.5, 7.65),
r 2.45 m, 600 steps a turn)** up to the crown's landing; storey C (y 10): the second fight (**an elder beetle**, marked,
and a moth), dg_lamp_2, the guardian **muhafiz_kyoto**'s arena (325 - 343), **the Memory Bell (Yankı Kesmesi)** at 347,
the exit at 352.5, the niche (20).

**Why seam_2 opens III's dungeon** (house 1, where I and II use house 0): Shokei's Bell Room holds "the early bronze
bell" grandfather never fixed: its clockwork is the dungeon, its Memory Bell is that bell, and the keeper of act 3 is
the bell's shadow. The Incense Temple keeps its small memory room. The finale's meeting stays at chapter I's house 0;
`test_chapters.cpp` checks each chapter's house and `test_play.cpp` that exactly one house opens a dungeon. **The shell
must take the house from `seams[].dungeon`, never assume house 0** (engineer C).

## The economy (§8.1: 350 - 450 sparks a chapter; `build.py N --report`)

| source | II Kapadokya | III Kyoto |
|---|---:|---:|
| moths | ×12: 36 | ×10: 30 |
| beetles | ×2: 10 | ×4: 20 |
| crows | ×1: 4 | ×1: 4 |
| elders (12 each) | ×3: 36 (beetle, crow, moth) | ×4: 48 (moth, crow, moth, beetle) |
| crates | ×31: 118 | ×32: 121 |
| niches | ×4: 89 (22 + 25 + 22 + 20) | ×4: 89 (22 + 25 + 22 + 20) |
| pogo bulbs (first bounce) | ×10: 50 | ×11: 55 |
| the guardian | 25 | 25 |
| the keeper | 40 | 40 |
| **total** | **408** | **432** |

Found charms (§8.3, integration B's `breakables[].charm`, checked by the builder against gear.json): **II Ayna Dişlisi**
in the storey-3 niche on the column's hidden ledge; **III Ağır Çekiç Çarkı** in the storey-3 niche over the temple
roofs. One hidden niche a storey on each street (1, 2, 3) and one in each dungeon.

## Reachability (reach.py 2, reach.py 3)

The model of stage 1 (conservative: "can she?"; optimistic: "can she not?") with the new parts above. **Chapter II: 157 checks, 157 ok, 0 failed** (about 65 s); **chapter III: 151 checks, 151 ok, 0 failed** (about 30 s). The flights that reach.py labels "jump" onto a turning gear's place assume she times it (the gear comes round): the bot rides them for real. The full tables:

### Chapter II

```

== critical path ==
  ok    start                                            x    2.80 y   0.00  the start
  ok    lamp lamp_start                                  x    3.50 y   0.00  walk
  ok    lamp lamp_1                                      x   22.70 y   0.00  walk
  ok    send the shell (Q) at the plate                  x   36.00 y   0.00  walk

== Lokum's plates ==
  ok    stonedoor_plate                                  x   36.00 y   0.00  the shell slides 2.9 m onto it

== critical path ==
  ok    through the door                                 x   42.80 y   0.00  walk
  ok    lamp lamp_2                                      x   49.70 y   3.00  walk
  ok    the last balcony                                 x   62.80 y   4.60  dash, jump (2 flights)
  ok    lamp lamp_gully                                  x   67.10 y   0.00  dash, walk off, jump (2 flights)
  ok    roof 1 (on the warm column)                      x   76.15 y   5.60  jump, the warm column (1 flights)
  ok    roof 2                                           x   81.70 y   5.20  jump (1 flights)
  ok    lamp lamp_chimney                                x   80.50 y   5.20  walk
  ok    roof 3                                           x   88.30 y   5.60  dash, jump (1 flights)
  ok    roof 4                                           x   96.00 y   5.20  dash, jump (1 flights)
  ok    down by the awning 1                             x   99.70 y   2.60  walk off (1 flights)
  ok    lamp lamp_3 (the forge)                          x  100.50 y   0.00  walk off (1 flights)
  ok    the townsperson                                  x  105.00 y   0.00  walk
  ok    the seam house (E: the memory dungeon)           x  116.20 y   0.00  walk
  ok    the dungeon's entry                              x  303.00 y   0.00  E at the seam house: the loop places her at the entry
  ok    lamp dg_lamp_1 (the dungeon's entry lamp)        x  304.00 y   0.00  walk
  ok    send the shell (Q) at the plate                  x  305.20 y   0.00  walk

== Lokum's plates ==
  ok    hall_a_plate                                     x  305.20 y   0.00  the shell slides 2.3 m onto it

== critical path ==
  ok    through the door                                 x  311.00 y   0.00  walk
  ok    the first fight                                  x  314.50 y   0.00  walk
  ok    up the gears                                     x  318.00 y   5.00  double jump, jump (2 flights)
  ok    over the bulbs                                   x  307.00 y   5.00  dash, pogo, jump (3 flights)
  ok    on the turning gear                              x  301.40 y  10.00  double jump, jump (2 flights)
  ok    the second fight (an elder)                      x  310.00 y  10.00  walk
  ok    lamp dg_lamp_2 (before the guardian)             x  320.50 y  10.00  walk
  ok    the guardian beaten                              x  335.00 y  10.00  walk
  ok    the Memory Bell (rung)                           x  347.00 y  10.00  walk

== the Memory Bell ==
  ok    the Time Bridge row in the file                  x  347.00 y  10.00  there (it wakes with the bell)
  ok    its gift: sun_slam                               x  347.00 y  10.00  owned from the ring on

== critical path ==
  ok    the exit door (E: back to the house)             x  354.00 y  10.00  walk
  ok    over the Time Bridge                             x  129.90 y   0.00  walk
  ok    lamp lamp_4                                      x  129.80 y   0.00  walk
  ok    slam through the cracked slab (Gunes Cakilmasi)  x  134.20 y   0.00  walk

== the slam ==
  ok    rock_slab                                        x  134.20 y   0.00  she lands on it and the slam (owned) breaks it

== critical path ==
  ok    the underground passage                          x  139.90 y  -3.30  walk
  ok    across the hot vents (Kor Atilmasi)              x  144.30 y  -3.30  dash, across the teeth (1 flights)
  ok    up the old stair                                 x  149.10 y   0.00  walk
  ok    lamp lamp_5 (before the keeper)                  x  149.40 y   0.00  walk
  ok    the keeper beaten                                x  159.30 y   0.00  walk
  ok    through the east gate                            x  167.90 y   0.00  walk
  ok    tower ledge 1                                    x  169.80 y   2.20  jump (1 flights)
  ok    tower ledge 2                                    x  173.90 y   4.20  jump (1 flights)
  ok    tower ledge 3                                    x  170.00 y   6.20  jump (1 flights)
  ok    tower ledge 4                                    x  173.90 y   8.20  jump (1 flights)
  ok    tower ledge 5                                    x  170.00 y  10.20  jump (1 flights)
  ok    the summit lamp (the end)                        x  174.30 y  12.00  dash, jump (1 flights)

== platforms ==
  ok    start balcony                                    x    7.00 y   3.00  double jump, jump (1 flights)
  ok    start street                                     x    4.50 y   0.00  walk
  ok    square balcony                                   x   22.00 y   3.20  double jump, jump (1 flights)
  ok    square square                                    x   17.00 y   0.00  walk
  ok    tunnel narrow way                                x   29.50 y   0.00  walk
  ok    stonedoor balcony                                x   36.50 y   3.30  double jump, jump (1 flights)
  ok    stonedoor street                                 x   38.50 y   0.00  walk
  ok    steps foot                                       x   43.70 y   0.00  walk
  ok    steps landing                                    x   50.90 y   3.00  walk
  ok    caves lane west                                  x   57.70 y   0.00  walk off (1 flights)
  ok    caves lane east                                  x   65.00 y   0.00  walk off, jump (2 flights)
  ok    caves lane awning 1                              x   59.00 y   2.30  dash, walk off, jump (2 flights)
  ok    caves lane awning 2                              x   65.30 y   2.40  dash, jump (2 flights)
  ok    caves balcony 1                                  x   53.70 y   4.40  jump (1 flights)
  ok    caves balcony 2                                  x   58.30 y   4.40  dash, jump (1 flights)
  ok    caves balcony 3                                  x   62.80 y   4.60  dash, jump (2 flights)
  ok    chimneys lip                                     x   68.50 y   0.00  walk off, jump (2 flights)
  ok    chimneys roof 1                                  x   76.15 y   5.60  walk off, jump, the warm column (3 flights)
  ok    chimneys roof 2                                  x   81.70 y   5.20  walk off, jump, the warm column (4 flights)
  ok    chimneys roof 3                                  x   88.30 y   5.60  dash, walk off, jump, the warm column (5 flights)
  ok    chimneys roof 4                                  x   96.00 y   5.20  dash, walk off, jump, the warm column (6 flights)
  ok    chimneys hidden passage                          x   74.00 y   8.80  walk off, jump, the warm column (3 flights)
  ok    chimneys awning 1                                x   99.70 y   2.60  dash, walk off, jump, the warm column (7 flights)
  ok    forge balcony                                    x  109.00 y   3.40  double jump, dash, pogo, walk off, jump, the warm column (8 flights)
  ok    forge square                                     x  105.00 y   0.00  dash, walk off, jump, the warm column (8 flights)
  ok    seam west                                        x  116.20 y   0.00  dash, walk off, jump, the warm column (8 flights)
  ok    seam east                                        x  129.20 y   0.00  dash, walk off, jump, the warm column (8 flights)
  ok    rock street                                      x  131.30 y   0.00  dash, walk off, jump, the warm column (8 flights)
  ok    rock passage                                     x  138.80 y  -3.30  dash, walk off, jump, the warm column (9 flights); 2 pieces
  ok    rock street east                                 x  148.80 y   0.00  dash, walk off, jump, across the teeth, the warm column (10 flights)
  ok    church hall                                      x  158.75 y   0.00  dash, walk off, jump, across the teeth, the warm column (10 flights)
  ok    chimney ledge 1                                  x  169.80 y   2.20  dash, walk off, jump, across the teeth, the warm column (11 flights)
  ok    chimney ledge 2                                  x  173.90 y   4.20  double jump, dash, Lokum's springboard, walk off, jump, across the teeth, the warm column (11 flights)
  ok    chimney ledge 3                                  x  170.00 y   6.20  double jump, dash, Lokum's springboard, walk off, jump, across the teeth, the warm column (12 flights)
  ok    chimney ledge 4                                  x  173.90 y   8.20  double jump, dash, Lokum's springboard, walk off, jump, across the teeth, the warm column (12 flights)
  ok    chimney ledge 5                                  x  170.00 y  10.20  double jump, dash, Lokum's springboard, walk off, jump, across the teeth, the warm column (13 flights)
  ok    chimney summit                                   x  174.60 y  12.00  double jump, dash, Lokum's springboard, walk off, jump, across the teeth, the warm column (14 flights)
  ok    chimney tower floor                              x  172.50 y   0.00  dash, walk off, jump, across the teeth, the warm column (10 flights)
  ok    hall_a floor                                     x  312.50 y   0.00  walk
  ok    hall_a fixed gear                                x  317.30 y   1.00  jump (1 flights)
  ok    gear platform hall_a_gear                        x  321.40 y   1.80  jump (1 flights)
  ok    gallery_b gallery by the gear                    x  318.00 y   5.00  double jump, jump (2 flights)
  ok    gallery_b west gallery                           x  304.00 y   5.00  double jump, dash, pogo, Lokum's springboard, jump (4 flights)
  ok    gear platform gallery_b_gear                     x  303.60 y   5.20  double jump, dash, pogo, Lokum's springboard, jump (4 flights)
  ok    crown_c crown gallery                            x  333.07 y  10.00  double jump, dash, pogo, Lokum's springboard, jump (6 flights)
  ok    crown_c landing                                  x  302.07 y  10.00  double jump, dash, pogo, Lokum's springboard, jump (6 flights)

== niches ==
  ok    caves_niche (storey 2)                           x   58.40 y   4.40  from the floor at y 4.40 (x 58.4)
  ok    chimneys_niche (storey 3)                        x   76.00 y   8.80  from the floor at y 8.80 (x 76.0)
  ok    seam_niche (storey 1)                            x  113.20 y   0.00  from the floor at y 0.00 (x 111.9)
  ok    crown_c_niche (storey 3)                         x  359.00 y  10.00  from the floor at y 10.00 (x 359.0)

== lamps ==
  ok    lamp_start                                       x    4.60 y   2.20  from the floor at y 0.00 (x 4.6)
  ok    lamp_square                                      x   12.80 y   2.20  from the floor at y 0.00 (x 12.8)
  ok    lamp_1                                           x   23.80 y   2.20  from the floor at y 0.00 (x 23.8)
  ok    lamp_night                                       x   18.60 y   2.20  from the floor at y 0.00 (x 18.6)
  ok    lamp_2                                           x   50.80 y   5.20  from the floor at y 3.00 (x 50.8)
  ok    lamp_chimney                                     x   81.60 y   7.40  from the floor at y 5.20 (x 81.6)
  ok    lamp_gully                                       x   68.20 y   2.20  from the floor at y 0.00 (x 68.2)
  ok    lamp_3                                           x  101.60 y   2.20  from the floor at y 0.00 (x 101.6)
  ok    lamp_4                                           x  130.90 y   2.20  from the floor at y 0.00 (x 129.4)
  ok    lamp_5                                           x  150.50 y   2.20  from the floor at y 0.00 (x 149.4)
  ok    lamp_tower                                       x  175.40 y  14.20  from the floor at y 12.00 (x 175.4)
  ok    dg_lamp_1 (ground lamp)                          x  305.00 y   0.00  from the floor at y 0.00 (x 305.0)
  ok    dg_lamp_2 (ground lamp)                          x  321.50 y  10.00  from the floor at y 10.00 (x 321.5)

== crates ==
  ok    start_crate_1                                    x    7.60 y   0.00  from the floor at y 0.00 (x 7.6)
  ok    start_crate_2                                    x    8.40 y   0.00  from the floor at y 0.00 (x 8.4)
  ok    start_balcony_crate                              x    7.00 y   3.00  from the floor at y 3.00 (x 7.0)
  ok    square_crate_1                                   x   24.40 y   0.00  from the floor at y 0.00 (x 24.4)
  ok    square_balcony_crate                             x   22.00 y   3.20  from the floor at y 3.20 (x 22.0)
  ok    tunnel_crate_1                                   x   25.50 y   0.00  from the floor at y 0.00 (x 24.9)
  ok    stonedoor_balcony_crate                          x   36.60 y   3.30  from the floor at y 3.30 (x 36.6)
  ok    steps_crate_1                                    x   52.20 y   3.00  from the floor at y 3.00 (x 52.2)
  ok    caves_lane_crate_1                               x   54.40 y   0.00  from the floor at y 0.00 (x 54.4)
  ok    caves_lane_crate_2                               x   57.60 y   0.00  from the floor at y 0.00 (x 57.6)
  ok    caves_crate_1                                    x   63.60 y   4.60  from the floor at y 4.60 (x 63.6)
  ok    chimneys_crate_1                                 x   82.60 y   5.20  from the floor at y 5.20 (x 82.6)
  ok    chimneys_crate_2                                 x   97.00 y   5.20  from the floor at y 5.20 (x 97.0)
  ok    forge_crate_1                                    x  102.40 y   0.00  from the floor at y 0.00 (x 102.4)
  ok    forge_crate_2                                    x  110.60 y   0.00  from the floor at y 0.00 (x 110.6)
  ok    forge_crate_3                                    x  111.40 y   0.00  from the floor at y 0.00 (x 111.4)
  ok    forge_balcony_crate                              x  109.00 y   3.40  from the floor at y 3.40 (x 109.0)
  ok    seam_crate_1                                     x  114.80 y   0.00  from the floor at y 0.00 (x 114.8)
  ok    seam_crate_2                                     x  119.40 y   0.00  from the floor at y 0.00 (x 119.4)
  ok    rock_crate_1                                     x  130.50 y   0.00  from the floor at y 0.00 (x 129.4)
  ok    rock_crate_2                                     x  139.90 y  -3.30  from the floor at y -3.30 (x 139.9)
  ok    rock_crate_3                                     x  148.90 y   0.00  from the floor at y 0.00 (x 148.9)
  ok    chimney_crate_1                                  x  170.00 y   6.20  from the floor at y 6.20 (x 170.0)
  ok    chimney_crate_2                                  x  173.80 y   4.20  from the floor at y 4.20 (x 173.8)
  ok    hall_a_crate_1                                   x  311.60 y   0.00  from the floor at y 0.00 (x 311.6)
  ok    hall_a_crate_2                                   x  323.60 y   0.00  from the floor at y 0.00 (x 323.6)
  ok    hall_a_crate_3                                   x  316.80 y   0.00  from the floor at y 0.00 (x 316.8)
  ok    gallery_b_crate_1                                x  306.40 y   5.00  from the floor at y 5.00 (x 306.4)
  ok    crown_c_crate_1                                  x  350.50 y  10.00  from the floor at y 10.00 (x 350.5)
  ok    crown_c_crate_2                                  x  356.00 y  10.00  from the floor at y 10.00 (x 356.0)
  ok    crown_c_crate_3                                  x  319.00 y  10.00  from the floor at y 10.00 (x 319.0)

== pogo bulbs ==
  ok    square_bulb_1                                    x   17.40 y   3.30  bounced on
  ok    square_bulb_2                                    x   19.80 y   3.30  bounced on
  ok    forge_bulb_1                                     x  102.80 y   3.60  bounced on
  ok    forge_bulb_2                                     x  105.00 y   3.60  bounced on
  ok    chimney_bulb_1                                   x  171.90 y   7.40  bounced on
  ok    chimney_bulb_2                                   x  171.90 y  11.40  bounced on
  ok    gallery_b_bulb_1                                 x  309.80 y   6.40  bounced on
  ok    gallery_b_bulb_2                                 x  311.60 y   6.40  bounced on
  ok    gallery_b_bulb_3                                 x  313.40 y   6.40  bounced on
  ok    gallery_b_bulb_4                                 x  315.20 y   6.40  bounced on

== shut before the bell ==
  ok    the chasm of the Time Bridge (x 120.4 - 128.9)   x  124.65 y   0.00  nothing crosses it (optimistic: 6.0 m/s, jump 2.80, double 2.00, dash 2.41 m, coyote 0.65 m)

== needs it ==
  ok    the first fairy chimney without the warm column  x   76.00 y   5.60  nothing gets there (optimistic: jump 2.80, double 2.00 incl. the mantle, dash 2.41 m, the springboard; no warm column, no Time Bridge; owned: ember_dash)
  ok    past the rock without Gunes Cakilmasi            x  149.00 y   0.00  nothing gets there (optimistic: jump 2.80, double 2.00 incl. the mantle, dash 2.41 m, the springboard; the world after the bell; owned: ember_dash)

reach.py: 157 checks, 157 ok, 0 failed
```

### Chapter III

```

== critical path ==
  ok    start                                            x    2.80 y   0.00  the start
  ok    lamp lamp_start                                  x    3.50 y   0.00  walk
  ok    lamp lamp_1                                      x   35.50 y   0.00  walk
  ok    send the shell (Q) at the plate                  x   40.00 y   0.00  walk

== Lokum's plates ==
  ok    gate_plate                                       x   40.00 y   0.00  the shell slides 2.9 m onto it

== critical path ==
  ok    through the door                                 x   46.80 y   0.00  walk
  ok    lamp lamp_2                                      x   53.70 y   3.00  walk
  ok    the last balcony                                 x   66.80 y   4.60  dash, jump (2 flights)
  ok    roof 1                                           x   72.60 y   5.20  jump (1 flights)
  ok    roof 2                                           x   78.80 y   5.60  jump (1 flights)
  ok    lamp lamp_roofs                                  x   77.90 y   5.60  walk
  ok    roof 3                                           x   86.00 y   5.20  dash, jump (1 flights)
  ok    roof 4                                           x   94.40 y   5.20  double jump, dash, jump (1 flights)
  ok    down by the awning 1                             x   97.70 y   2.60  walk off (1 flights)
  ok    lamp lamp_3 (the forge)                          x   99.90 y   0.00  walk off (1 flights)
  ok    the townsperson                                  x  103.60 y   0.00  walk
  ok    the seam house (E: the memory dungeon)           x  120.20 y   0.00  walk
  ok    the dungeon's entry                              x  303.00 y   0.00  E at the seam house: the loop places her at the entry
  ok    lamp dg_lamp_1 (the dungeon's entry lamp)        x  304.00 y   0.00  walk
  ok    send the shell (Q) at the plate                  x  305.20 y   0.00  walk

== Lokum's plates ==
  ok    hall_a_plate                                     x  305.20 y   0.00  the shell slides 2.3 m onto it

== critical path ==
  ok    through the door                                 x  311.00 y   0.00  walk
  ok    the first fight                                  x  313.00 y   0.00  walk
  ok    up the gears                                     x  318.00 y   5.00  double jump, jump (2 flights)
  ok    over the bulbs                                   x  306.00 y   5.00  dash, pogo, jump (3 flights)
  ok    on the turning gear                              x  301.40 y  10.00  double jump, jump (2 flights)
  ok    the second fight (an elder)                      x  312.00 y  10.00  walk
  ok    lamp dg_lamp_2 (before the guardian)             x  320.50 y  10.00  walk
  ok    the guardian beaten                              x  334.00 y  10.00  walk
  ok    the Memory Bell (rung)                           x  346.00 y  10.00  walk

== the Memory Bell ==
  ok    the Time Bridge row in the file                  x  346.00 y  10.00  there (it wakes with the bell)
  ok    its gift: echo_cut                               x  346.00 y  10.00  owned from the ring on

== critical path ==
  ok    the exit door (E: back to the house)             x  352.50 y  10.00  walk
  ok    over the Time Bridge                             x  133.90 y   0.00  walk
  ok    lamp lamp_4                                      x  133.20 y   0.00  walk
  ok    down the gallery                                 x  142.00 y   0.00  walk
  ok    through the gate (it answers Yanki Kesmesi)      x  147.90 y   0.00  walk
  ok    lamp lamp_5 (before the keeper)                  x  149.40 y   0.00  walk
  ok    the keeper beaten                                x  159.30 y   0.00  walk
  ok    through the east gate                            x  167.90 y   0.00  walk
  ok    tower ledge 1                                    x  169.80 y   2.20  jump (1 flights)
  ok    tower ledge 2                                    x  173.90 y   4.20  jump (1 flights)
  ok    tower ledge 3                                    x  170.00 y   6.20  jump (1 flights)
  ok    tower ledge 4                                    x  173.90 y   8.20  jump (1 flights)
  ok    tower ledge 5                                    x  170.00 y  10.20  jump (1 flights)
  ok    the summit lamp (the end)                        x  174.30 y  12.00  dash, jump (1 flights)

== platforms ==
  ok    start balcony                                    x    7.20 y   3.00  double jump, jump (1 flights)
  ok    start street                                     x    5.00 y   0.00  walk
  ok    torii narrow way                                 x   16.00 y   0.00  walk
  ok    court balcony                                    x   34.80 y   3.20  double jump, jump (1 flights)
  ok    court square                                     x   30.00 y   0.00  walk
  ok    gate balcony                                     x   40.50 y   3.30  double jump, jump (1 flights)
  ok    gate street                                      x   42.50 y   0.00  walk
  ok    stair foot                                       x   47.70 y   0.00  walk
  ok    stair landing                                    x   54.90 y   3.00  walk
  ok    verandas lane west                               x   61.70 y   0.00  walk off (1 flights)
  ok    verandas lane east                               x   69.00 y   0.00  walk off, jump (2 flights)
  ok    verandas lane awning 1                           x   63.00 y   2.30  dash, walk off, jump (2 flights)
  ok    verandas balcony 1                               x   57.70 y   4.40  jump (1 flights)
  ok    verandas balcony 2                               x   62.30 y   4.40  dash, jump (1 flights)
  ok    verandas balcony 3                               x   66.80 y   4.60  dash, jump (2 flights)
  ok    roofs roof 1                                     x   72.60 y   5.20  dash, jump (3 flights)
  ok    roofs roof 2                                     x   78.80 y   5.60  dash, jump (4 flights)
  ok    roofs roof 3                                     x   86.00 y   5.20  dash, jump (5 flights)
  ok    roofs roof 4                                     x   94.40 y   5.20  double jump, dash, jump (6 flights)
  ok    roofs hidden passage                             x   80.50 y   8.80  double jump, dash, Lokum's springboard, jump (4 flights)
  ok    roofs awning 1                                   x   97.70 y   2.60  double jump, dash, walk off, jump (7 flights)
  ok    court2 balcony                                   x  107.30 y   3.40  double jump, dash, pogo, jump (8 flights)
  ok    court2 square                                    x  103.00 y   0.00  double jump, dash, walk off, jump (8 flights)
  ok    store cellar                                     x  113.10 y  -2.80  double jump, dash, walk off, jump, across the teeth, the slam (9 flights)
  ok    store street                                     x  113.00 y   0.00  double jump, dash, walk off, jump (8 flights)
  ok    bellroom west                                    x  120.20 y   0.00  double jump, dash, walk off, jump (8 flights)
  ok    bellroom east                                    x  133.20 y   0.00  double jump, dash, walk off, jump (8 flights)
  ok    gallery gallery                                  x  141.50 y   0.00  double jump, dash, walk off, jump (8 flights)
  ok    bellcourt hall                                   x  158.75 y   0.00  double jump, dash, walk off, jump (8 flights)
  ok    pagoda ledge 1                                   x  169.80 y   2.20  double jump, dash, walk off, jump (9 flights)
  ok    pagoda ledge 2                                   x  173.90 y   4.20  double jump, dash, Lokum's springboard, walk off, jump (9 flights)
  ok    pagoda ledge 3                                   x  170.00 y   6.20  double jump, dash, Lokum's springboard, walk off, jump (10 flights)
  ok    pagoda ledge 4                                   x  173.90 y   8.20  double jump, dash, Lokum's springboard, walk off, jump (10 flights)
  ok    pagoda ledge 5                                   x  170.00 y  10.20  double jump, dash, Lokum's springboard, walk off, jump (11 flights)
  ok    pagoda summit                                    x  174.60 y  12.00  double jump, dash, Lokum's springboard, walk off, jump (12 flights)
  ok    pagoda tower floor                               x  172.50 y   0.00  double jump, dash, walk off, jump (8 flights)
  ok    hall_a floor                                     x  312.25 y   0.00  walk
  ok    hall_a fixed gear                                x  317.30 y   1.00  jump (1 flights)
  ok    gear platform hall_a_gear                        x  321.20 y   1.80  jump (1 flights)
  ok    gallery_b gallery by the gear                    x  318.00 y   5.00  double jump, jump (2 flights)
  ok    gallery_b west gallery                           x  303.50 y   5.00  double jump, dash, pogo, jump (5 flights)
  ok    gear platform gallery_b_gear                     x  303.50 y   5.20  double jump, dash, pogo, jump (5 flights)
  ok    crown_c crown gallery                            x  333.50 y  10.00  double jump, dash, pogo, jump (6 flights)
  ok    crown_c landing                                  x  303.50 y  10.00  double jump, dash, pogo, jump (6 flights)

== niches ==
  ok    verandas_niche (storey 2)                        x   62.40 y   4.40  from the floor at y 4.40 (x 62.4)
  ok    roofs_niche (storey 3)                           x   82.40 y   8.80  from the floor at y 8.80 (x 82.4)
  ok    store_niche (storey 1)                           x  111.60 y  -2.80  from the floor at y -2.80 (x 111.6)
  ok    crown_c_niche (storey 3)                         x  357.50 y  10.00  from the floor at y 10.00 (x 357.5)

== lamps ==
  ok    lamp_start                                       x    4.60 y   2.20  from the floor at y 0.00 (x 4.6)
  ok    lamp_court                                       x   25.60 y   2.20  from the floor at y 0.00 (x 25.6)
  ok    lamp_1                                           x   36.60 y   2.20  from the floor at y 0.00 (x 36.6)
  ok    lamp_early                                       x   31.40 y   2.20  from the floor at y 0.00 (x 31.4)
  ok    lamp_2                                           x   54.80 y   5.20  from the floor at y 3.00 (x 54.8)
  ok    lamp_roofs                                       x   79.00 y   7.80  from the floor at y 5.60 (x 79.0)
  ok    lamp_3                                           x  101.00 y   2.20  from the floor at y 0.00 (x 101.0)
  ok    lamp_4                                           x  134.30 y   2.20  from the floor at y 0.00 (x 133.4)
  ok    lamp_5                                           x  150.50 y   2.20  from the floor at y 0.00 (x 149.4)
  ok    lamp_tower                                       x  175.40 y  14.20  from the floor at y 12.00 (x 175.4)
  ok    dg_lamp_1 (ground lamp)                          x  305.00 y   0.00  from the floor at y 0.00 (x 305.0)
  ok    dg_lamp_2 (ground lamp)                          x  321.50 y  10.00  from the floor at y 10.00 (x 321.5)

== crates ==
  ok    start_crate_1                                    x    7.60 y   0.00  from the floor at y 0.00 (x 7.6)
  ok    start_crate_2                                    x    8.60 y   0.00  from the floor at y 0.00 (x 8.6)
  ok    start_balcony_crate                              x    7.20 y   3.00  from the floor at y 3.00 (x 7.2)
  ok    torii_crate_1                                    x   10.50 y   0.00  from the floor at y 0.00 (x 9.9)
  ok    court_crate_1                                    x   37.40 y   0.00  from the floor at y 0.00 (x 37.4)
  ok    court_balcony_crate                              x   34.80 y   3.20  from the floor at y 3.20 (x 34.8)
  ok    gate_balcony_crate                               x   40.60 y   3.30  from the floor at y 3.30 (x 40.6)
  ok    stair_crate_1                                    x   56.20 y   3.00  from the floor at y 3.00 (x 56.2)
  ok    verandas_lane_crate_1                            x   58.40 y   0.00  from the floor at y 0.00 (x 58.4)
  ok    verandas_lane_crate_2                            x   61.60 y   0.00  from the floor at y 0.00 (x 61.6)
  ok    verandas_crate_1                                 x   67.60 y   4.60  from the floor at y 4.60 (x 67.6)
  ok    roofs_crate_1                                    x   72.60 y   5.20  from the floor at y 5.20 (x 72.6)
  ok    roofs_crate_2                                    x   95.00 y   5.20  from the floor at y 5.20 (x 95.0)
  ok    court2_crate_1                                   x   99.40 y   0.00  from the floor at y 0.00 (x 99.4)
  ok    court2_crate_2                                   x  108.60 y   0.00  from the floor at y 0.00 (x 108.6)
  ok    court2_crate_3                                   x  109.40 y   0.00  from the floor at y 0.00 (x 109.4)
  ok    court2_balcony_crate                             x  107.20 y   3.40  from the floor at y 3.40 (x 107.2)
  ok    store_crate_1                                    x  110.40 y   0.00  from the floor at y 0.00 (x 109.9)
  ok    store_crate_2                                    x  115.60 y   0.00  from the floor at y 0.00 (x 115.6)
  ok    bellroom_crate_1                                 x  118.80 y   0.00  from the floor at y 0.00 (x 118.8)
  ok    bellroom_crate_2                                 x  123.40 y   0.00  from the floor at y 0.00 (x 123.4)
  ok    gallery_crate_1                                  x  135.70 y   0.00  from the floor at y 0.00 (x 135.7)
  ok    gallery_crate_2                                  x  148.50 y   0.00  from the floor at y 0.00 (x 148.5)
  ok    pagoda_crate_1                                   x  170.00 y   6.20  from the floor at y 6.20 (x 170.0)
  ok    pagoda_crate_2                                   x  173.80 y   4.20  from the floor at y 4.20 (x 173.8)
  ok    hall_a_crate_1                                   x  311.60 y   0.00  from the floor at y 0.00 (x 311.6)
  ok    hall_a_crate_2                                   x  323.40 y   0.00  from the floor at y 0.00 (x 323.4)
  ok    hall_a_crate_3                                   x  319.60 y   0.00  from the floor at y 0.00 (x 319.6)
  ok    gallery_b_crate_1                                x  305.60 y   5.00  from the floor at y 5.00 (x 305.6)
  ok    crown_c_crate_1                                  x  349.50 y  10.00  from the floor at y 10.00 (x 349.5)
  ok    crown_c_crate_2                                  x  355.00 y  10.00  from the floor at y 10.00 (x 355.0)
  ok    crown_c_crate_3                                  x  319.00 y  10.00  from the floor at y 10.00 (x 319.0)

== pogo bulbs ==
  ok    court_bulb_1                                     x   30.20 y   3.30  bounced on
  ok    court_bulb_2                                     x   32.60 y   3.30  bounced on
  ok    court2_bulb_1                                    x  100.40 y   3.60  bounced on
  ok    court2_bulb_2                                    x  103.40 y   3.60  bounced on
  ok    pagoda_bulb_1                                    x  171.90 y   7.40  bounced on
  ok    pagoda_bulb_2                                    x  171.90 y  11.40  bounced on
  ok    gallery_b_bulb_1                                 x  308.67 y   6.40  bounced on
  ok    gallery_b_bulb_2                                 x  310.33 y   6.40  bounced on
  ok    gallery_b_bulb_3                                 x  312.00 y   6.40  bounced on
  ok    gallery_b_bulb_4                                 x  313.67 y   6.40  bounced on
  ok    gallery_b_bulb_5                                 x  315.33 y   6.40  bounced on

== shut before the bell ==
  ok    the chasm of the Time Bridge (x 124.4 - 132.9)   x  128.65 y   0.00  nothing crosses it (optimistic: 6.0 m/s, jump 2.80, double 2.00, dash 2.41 m, coyote 0.65 m)

== needs it ==
  ok    past the gallery's gate without Yanki Kesmesi    x  149.00 y   0.00  nothing gets there (optimistic: jump 2.80, double 2.00 incl. the mantle, dash 2.41 m, the springboard; the world after the bell; owned: ember_dash, sun_slam)

reach.py: 151 checks, 151 ok, 0 failed
```

## The bot records (record format 5, the gear each chapter assumes)

`native/demo/chapter_bot.cpp` plays the critical path the builder writes (`chapterN_route.txt`) through the real lab,
as at stage 1 (plans tried on copies of the lab, the best one played; deterministic). New for stage 2a: the route's
header names the gear and the abilities the chapter assumes and the bot starts with them (set as a replay sets a
record's: the gear, then a restart at the start), so the record's header names them; the bell's gift is read from the
region (`regions[].bell.ability`); it rides the warm column (in, the stick let go while it lifts, on), slams through a
cracked floor (a jump, then S + Space at its top), boards turning gears (it waits on the floor beside the path's lowest
point and tries a short jump each few steps of the gear's period on copies), rides them and steps off when a short
plan lands her at the target; a beetle on another storey is no longer chased (III's crown puts one over the pogo chain).
The generalized bot still plays chapter I to its pinned record byte for byte (`6b356f0139d8d0dc`).

| | chapter II (`chapter2_record.txt`) | chapter III (`chapter3_record.txt`) |
|---|---|---|
| probe | `probe_chapter2` (`fb29a453fba93cb0`) | `probe_chapter3` (`a44c0681d2239b8a`) |
| gear at the start | staff 2, vessel 2 (6 flames), shell 1; Kor Atılması | staff 3, vessel 3 (7 flames), shell 1; Kor Atılması, Güneş Çakılması |
| **digest** | **`3e63f0578093cfd9`** | **`9f9510c9dfcfcf56`** |
| steps (play) | 19253 (160.4 s) | 16247 (135.4 s) |
| deaths | 1 (in Kızıl Rüzgâr's fight: she wakes at lamp_5 and wins the second try) | 0 |
| the column | lamp_gully 2610 → lamp_chimney 3012 (over the column) | — |
| dungeon | in at 3862; gears 5794, 8041; guardian beaten 10420 (16.6 s after dg_lamp_2); the bell (Güneş Çakılması) 10646 | in at 3234; gears 4586, 5437; guardian beaten 8732 (19.3 s); the bell (Yankı Kesmesi) 8952 |
| act 3 | the slam 11841, across the vent 12417, the keeper beaten 18487, the summit lamp 19253 | the gate (open: the ability), the keeper beaten 15567, the summit lamp 16247 |

Pinned in `native/demo/Makefile` (`DIGEST_CHAPTER2`, `DIGEST_CHAPTER3`) and `test_chapters.cpp` (`chapter2_digest`,
`chapter3_digest`); `make -C native/demo chapter_records` re-makes both (and the routes). Chapter I's record was not
re-made: its teach rows are presentation (not in a record's hash) and it replays to `6b356f0139d8d0dc` unchanged.

## Tests

- `make -C native/demo test JOBS=2` (nice): **all five configurations pass** (gcc17, gcc20, clang17, clang20, asan); in
  each: chapters II and III read as the shell reads them, II's column measured (9.438 m with it, 2.400 m without),
  III's gate, the three chapter records replayed by `chapter_tests` and by `feel_tool` byte for byte
  (`6b356f0139d8d0dc`, `3e63f0578093cfd9`, `9f9510c9dfcfcf56`); every older record at its digest (the four lab records,
  the first combat record, the six combat-lab records); `chapters PASS: 9 tests, 116 checks`; `play PASS: 20 tests`.
- `make levels` (part of `test`): `build.py 1/2/3 --check` and **72 Python tests** (45 of stage 1, 27 new), about 130 s
  (reach.py on chapters II and III is in them).
- The lint (`make lint`, part of `test`): clean. My C++ is lab tooling in `native/demo` (`-Werror` in all five).

## Drafts (previews/levels/), looked at

- `ch2_schematic_street.png`, `ch2_schematic_dungeon.png`, `ch3_schematic_street.png`, `ch3_schematic_dungeon.png`:
  collision, ledges, doors, the gate by ability, hazards, voids, cracked floors, warm columns, turning gears' paths,
  lamps, foes, crates, niches (with their charms), bulbs, plates, the critical path, reach.py's verdict on every surface
  (all green). *Read:* the three storeys along each street; II's act 3 goes under the rock and up again; III's cellar
  sits under its cracked paving. *Fixed after looking:* II's dungeon was titled "grandfather's workshop" (now its own
  name); the warm column's labels over each other (left: the labels overlap a little in II's arena, a diagram only).
- `ch2_frame_start.jpg` (19 m): her, Lokum, the lit start lamp, a cave house front with its balcony and crate, crates,
  bollards, amphorae and balustrades, the square's lit lamp. *Reads* as a lane in a village of carved houses.
- `ch2_frame_column.jpg` (19 m, her rising in the column): the column's outline beside the first fairy chimney, the
  lip with its lamp, the gully's floor and its far wall. *Read wrong at first:* the gully was drawn as slate-blue water
  (chapter I's harbour colour) — *fixed:* each chapter's tints (tuff here).
- `ch2_frame_passage.jpg` (19 m, in the passage at -3.3 m): the passage's back wall, the beetle, the moth pair, the vent,
  the rock's foot overhead, the citadel. *Read wrong at first:* under the passage's floor the frame showed the sky card
  (nothing stood there) — *fixed:* the rock under the passage (a stand-in, listed).
- `ch2_frame_dungeon.jpg` (19 m, over the pogo chain): the bulbs on their cords, the wall's gears, the crown above, the
  galleries. *Reads* as the inside of a clock, like chapter I's; the two dungeons differ in their gears (II: a circle up
  from storey A, an arc to the crown) more than in their look until the pieces come.
- `ch2_frame_arena.jpg` (21 m): the church's back wall, the keeper, the walkway. *Reads* open and plain (as I's hall);
  the two warm columns show only as outlines in a draft (the shell draws the shimmer).
- `ch2_frame_summit.jpg` (19 m): her on the chimney's summit by the summit lamp and the gate, a bulb below the lip, the
  church's roof below, the east card above. *Reads* as a top.
- `ch3_frame_start.jpg` (19 m): her, Lokum, the start lamp, a temple house with its veranda, stone lanterns, a torii,
  maples and the corridor of gates beyond. *Reads* as Kyoto; the guessed tree boxes are crude (their meshes live on the PC).
- `ch3_frame_gallery.jpg` (19 m): the gallery's roof over the walkway, the moths and the elder under it, the gate at its
  end, lanterns, maple and bamboo behind, the falls at the left. *Reads* as a low covered way; its posts are part of the
  piece to generate (the stand-in is a block).
- `ch3_frame_cellar.jpg` (19 m, in the cellar): the cellar's room, the niche, the cracked paving above. *Read wrong at
  first:* the cellar hung in the sky card (nothing round it) — *fixed:* the ground the cellar is cut into (stand-ins).
- `ch3_frame_dungeon.jpg`, `ch3_frame_arena.jpg`, `ch3_frame_summit.jpg`: as II's, in Kyoto's colours (the pagoda's dark
  tiles at the summit).
- `ch2_contact_sheet.jpg`, `ch3_contact_sheet.jpg` (a frame every 12 m along the street and through the dungeon): no
  camera-wide stretch of bare ground; **the roof runs' lower half now shows the backing wall** (II the gully's far wall,
  III the pond's far bank) instead of empty air; the upper half is the painted backdrop by design (§4.6d).

## Bare places (no generated piece yet: drawn by code-built stand-ins; `build.py N --bare`)

Every place below is a stand-in until the owner's generation round (DIRECTOR_NOTES §54); the scenery the chapters place again is their own (II: terraces, arch bridges, chimney edges, the ramp, balustrades, amphorae; III: terraces, bridge arches, cliff ends, the low stair, stone lanterns, ferns, fox statues, torii gates, the torii corridor, maples, cedars, bamboo groves, the pavilion, the waterfall).

### Chapter II (Kapadokya)

| needs (a generated piece) | x ranges | storey | modules |
|---|---|---|---|
| a cave house's carved front in the tuff: doors, windows, pigeon holes (generated) | 4.45 - 9.55, 19.65 - 24.35, 34.05 - 38.95, 53.05 - 57.55, 106.25 - 111.75 | 1.5 | caves, forge, square, start, stonedoor |
| a balcony carved in the tuff of a cave house, its brackets cut from the rock (generated) | 5.4 - 8.6, 20.6 - 23.4, 35 - 38, 52 - 55.4, 56.8 - 60, 61.2 - 66, 71.6 - 76.4, 98.6 - 100.8, 107.2 - 110.8, 168.6 - 171.2, 172.6 - 175.2 | 1.5, 2, 3 | caves, chimney, chimneys, forge, square, start, stonedoor |
| a tunnel through the tuff: its mouth and the rock above (generated) | 26 - 32.8 | 1 | tunnel |
| a cave dwelling's rolling stone door and the rock face over it (generated) | 40.2 - 43.4 | 1 | stonedoor |
| steps cut in the tuff up the cliff (generated; the ramp pk_kap_ramp_4m is 0.6 m) | 44.4 - 48.8 | 1.5 | steps |
| a terrace cut in the tuff with its edge (generated) | 48.8 - 53 | 1.5 | steps |
| the gully's floor: tuff boulders and the warm vents (generated) | 71 - 98 | 1 | chimneys |
| the gully's far wall: tuff with carved windows and dovecotes (generated) | 71 - 98 | 1.5 | chimneys |
| a fairy chimney: its tuff column and its cap (generated) | 74.4 - 77.9, 80.1 - 83.3, 86.7 - 89.9, 94.3 - 97.7 | 2 | chimneys |
| the underground passage: carved walls, niches, a millstone door rolled aside (generated) | 132.6 - 148.6 | 0 | rock |
| the rock under the passage: its floor and the ground below (generated) | 132.6 - 148.6 | 0 | rock |
| the tuff over the old shaft and the passage, cut open (generated) | 135.3 - 140.5 | 1 | rock |
| the rock across the way: a tuff citadel too high to climb (generated) | 140.2 - 144.8 | 2 | rock |
| the citadel's foot over the low passage (generated) | 140.9 - 144.1 | 0 | rock |
| a hot vent in the passage's floor (generated; a hazard) | 141.5 - 142.7 | 0 | rock |
| the rock-cut church: its nave's vault and the rock over its doors (generated) | 150.7 - 167.9 | 1 | church |
| the rock-cut church's west door: the rock over the gate (generated) | 150.7 - 152 | 1 | church |
| the rock-cut church's back wall: carved arches, the old frescoes (generated) | 151.7 - 166.9 | 1 | church |
| the rock-cut church's east door: the rock over the gate (generated) | 166.6 - 167.9 | 1 | church |
| the chimney's hollow inside: carved steps and pigeon holes (generated) | 168 - 177 | 3 | chimney |
| the chimney's cap: a dovecote's floor and its parapet at the top (generated) | 172.2 - 177 | 3 | chimney |
| the tallest fairy chimney: its tuff column (generated) | 176.8 - 178.2 | 3 | chimney |
| Hidir's balloon room in memory, in dark gold: the envelope's ribs and patches, sewing tables, the burner's clockwork (generated) | 294 - 368 | 0 | hall_a |
| the room's beams with the balloon's envelope hanging from them (generated) | 299 - 363 | 0 | hall_a |
| the balloon room's end wall (generated) | 299 - 300, 362 - 363 | 0 | hall_a |
| the balloon room's floor boards (generated) | 300 - 325 | 1 | hall_a |
| the balloon room's floor or gallery in dark gold (generated) | 300 - 362 | 1.5, 2, 3 | crown_c, gallery_b, hall_a |
| the burner's and the basket's clockwork on the wall: gear trains, a pressure dial (generated) | 301.2 - 306.4, 307.6 - 318.6, 321.3 - 323.5, 326 - 330, 333.9 - 337.1, 339.8 - 344.2, 347.7 - 350.3, 352.7 - 356.3, 358.6 - 361.4 | 0 | hall_a |
| the balloon room's partition over the plate door (generated) | 309.65 - 310.35 | 1 | hall_a |
| the balloon's great burner and its clockwork under the upper gallery (generated) | 325 - 362 | 0 | hall_a |
| the balloon room's door back to the valley (generated) | 353.3 - 354.7 | 3 | crown_c |

### Chapter III (Kyoto)

| needs (a generated piece) | x ranges | storey | modules |
|---|---|---|---|
| a temple hall's wooden front: lattice doors, eaves (generated) | 4.65 - 9.75, 32.45 - 42.95, 57.05 - 61.55, 104.65 - 109.95 | 1.5 | court, court2, gate, start, verandas |
| a wooden veranda (engawa) of the temple with its posts (generated) | 5.6 - 8.8, 33.4 - 36.2, 39 - 42, 56 - 59.4, 60.8 - 64, 65.2 - 68.4, 78 - 83, 96.6 - 98.8, 105.6 - 109, 168.6 - 171.2, 172.6 - 175.2 | 1.5, 2, 3 | court, court2, gate, pagoda, roofs, start, verandas |
| the corridor of vermilion gates: the gates and the ridge over them (generated; pk_jpn_torii_corridor stands behind) | 11 - 21 | 1 | torii |
| the temple's sliding gate and the wall over it (generated) | 44.2 - 47.4 | 1 | gate |
| a stone stair up the hill (generated; the low stair pk_jpn_stairs_low is 0.6 m) | 48.4 - 52.8 | 1.5 | stair |
| a stone terrace with its retaining wall (generated) | 52.8 - 57 | 1.5 | stair |
| the temple pond's water and its stone banks (generated) | 70 - 96 | 1 | roofs |
| the pond's far bank: a stone wall, a lower walkway, maples (generated) | 70 - 96 | 1.5 | roofs |
| a temple roof over the pond: its tiles, its eaves, the hall under it (generated) | 70.5 - 74.7, 76.9 - 80.7, 84.1 - 87.9, 92.7 - 96.1 | 2 | roofs |
| the ground the cellar is cut into: its walls and floor in section (generated) | 110.2 - 116 | 0 | store |
| the court's paving over the cellar, cracked (generated) | 110.4 - 115.8 | 1 | store |
| the storehouse's cellar under the court: its walls, shelves and jars (generated) | 110.8 - 115.4 | 0 | store |
| a long roofed gallery along the cliff: its posts, eaves and roof (generated) | 136.5 - 147.5 | 1 | gallery |
| the gate of the bell's echo: bronze leaves that open to Yanki Kesmesi (generated) | 146.4 - 147.4 | 1 | gallery |
| the bell court's great roof and the walls over its gates (generated) | 150.7 - 167.9 | 1 | bellcourt |
| the bell court's west gate: the wall over it (generated) | 150.7 - 152 | 1 | bellcourt |
| the bell court's back wall: the bell tower's frame behind it (generated) | 151.7 - 166.9 | 1 | bellcourt |
| the bell court's east gate: the wall over it (generated) | 166.6 - 167.9 | 1 | bellcourt |
| the pagoda's inner stair and its beams (generated) | 168 - 177 | 3 | pagoda |
| the pagoda's top floor and its railing under the finial (generated) | 172.2 - 177 | 3 | pagoda |
| the pagoda: its five roofs and its walls (generated) | 176.8 - 178.2 | 3 | pagoda |
| Shokei's bell room in memory, in dark gold: the great bell's frame, its clockwork striker, ropes and beams (generated) | 294 - 366 | 0 | hall_a |
| the bell room's beams (generated) | 299 - 361 | 0 | hall_a |
| the bell room's end wall (generated) | 299 - 300, 360 - 361 | 0 | hall_a |
| the bell room's floor boards (generated) | 300 - 324.5 | 1 | hall_a |
| the bell room's floor or gallery in dark gold (generated) | 300 - 360 | 1.5, 2, 3 | crown_c, gallery_b, hall_a |
| the striker's clockwork on the wall: gear trains, the escapement that runs five minutes fast (generated) | 300.4 - 305.7, 307.2 - 317.8, 320 - 322, 325.9 - 329.1, 330.6 - 335.4, 339.1 - 341.9, 344 - 348, 350.4 - 353.6, 356.3 - 358.7 | 0 | hall_a |
| the bell room's partition over the plate door (generated) | 309.65 - 310.35 | 1 | hall_a |
| the great bell's clockwork under the upper gallery (generated) | 324.5 - 360 | 0 | hall_a |
| the bell room's door back to the temple (generated) | 351.8 - 353.2 | 3 | crown_c |

Also needed from the props and the view (drawn by the shell from the combat data, not stand-ins of mine): the plates and plate doors, the turning gears (`pk_prop_gear_platform`), the pogo bulbs, the crates, the arena gates, the ground lamps; **the niches and the cracked floors are drawn by nothing** (request 3 below); the Memory Bell's `pk_dio_bell`.

## Edits outside my files

- `native/demo/test_play.cpp`: `chapters_seams_and_townspeople` checked chapters II and III against the shell's old
  tables ("not a combat chapter yet", the houses at x 43 / 92); it now checks what they are as the content pass built
  them (combat on, one house opens its dungeon, the townsperson's asset and texts), as stage 1 did for chapter I; where
  they stand is `test_chapters.cpp`'s. `updraft_is_data` pinned Kapadokya's column at v1.0's numbers (76.3 - 79.1, top
  2.9, 1.7 m/s, 30 m/s²); it now pins the retuned ones (71.3 - 74.5, top 9.4, 5.0 m/s, 180 m/s²). Nothing else in it.
- `native/demo/Makefile`: the chapters' targets only — `DIGEST_CHAPTER2`, `DIGEST_CHAPTER3`, `CH2_RECORD`, `CH3_RECORD`;
  three lines at the end of each configuration's run (the two records replayed by `feel_tool` against their pins; the
  chapter tests' lines for II and III shown); `levels` checks `build.py 2` and `3`; `chapter_records`.
- `chapter_bot.cpp` and `test_chapters.cpp` are the content pass's own files (stage 1), extended.

## Requests to the integration

1. **An echo-struck gong, so Kyoto's gate answers Yankı Kesmesi itself.** Today the echo hits foes, keepers and
   breakables and walls stop it; nothing in the world answers it, so act 3's gate is a door by ability. The field:
   `combat.buttons[].echo: true` — a button (a bronze gong hanging in its box) pressed when her echo's box overlaps its
   box (never by Lokum's shell), and staying pressed; doors already name buttons (`geometry[].button`). With it the
   gallery's gate becomes `{"id": "gallery_gate", "kind": "door", "button": "gallery_gong"}` and the gong hangs under
   the gallery's roof on her side of the gate (walls stop projectiles, so it cannot hang behind the gate): only a
   finisher's echo sounds it. The builder needs one line for it (`echo_gallery`'s gate names the button instead of the
   ability) once the loop reads the field.
2. **The help strip's verbs for the dungeons' abilities**: `PlayVerb` gains `slam` (keys "S + Boşluk (havada)" ·
   "S + Space (in the air)") and `echo` ("sol tık ×3 (bitiriş)" · "left click ×3 (finisher)"), so `combat.teach` can
   teach II's slam (x 129.5 - 140) and III's echo (x 133.5 - 147.5) where act 3 asks for them. Today the rows teach the
   existing verbs only (Lokum, the parry, focus, the wave).
3. **The view draws neither cracked floors nor niches.** A cracked floor is collision only (`floor.<id>`); a static
   stand-in of mine would stay after it breaks, so nothing shows the slab. Asked: `pk_prop_cracked_slab` drawn at the
   breakable's box while it is not broken (as `pk_prop_crate` is), and the niche likewise (`pk_prop_niche`, chapter I
   asked for it too).
4. **Kapadokya's arena columns** (`combat.arena.updrafts`) should get the same shimmer and embers as the chapter's
   column (engineer C: the shell reads `strip().play.updrafts` for the chapter's; the arena's are in
   `chapter().arenas[k].updrafts`).
5. **III opens its dungeon from house 1** (`seam_2`, Shokei's Bell Room): the shell must take the dungeon's house from
   `seams[].dungeon` (engineer C), never assume house 0.

## What could not be done (and why)

- **Nothing on screen is a generated piece of mine**: every place in the tables above is a stand-in; the dungeons'
  look (dark-gold back walls, clockwork) is all stand-ins, and the two dungeons read alike until their pieces exist.
- **Kyoto's act 3 needs Yankı Kesmesi only through a door by ability** (request 1): the gallery is built for the echo,
  but no rule of the world reacts to the echo yet.
- **Chapter II's record dies once**: the bot loses its first try at Kızıl Rüzgâr (a 15.2 m arena with two columns) and
  wins the second after waking at lamp_5. The bot is not the play check's competent player; the arena's fight was not
  re-measured by the play check with its columns (its 75.5 s median is from a 28 m arena without them).
- **The scenery boxes in the frames are guesses** (the chapters' meshes live on the PC; Kyoto's trees as boxes are crude).
- **The 22 m card check is the builder's and `feel_b_tests`' arithmetic** (the card meshes' real sizes are on the PC).
- **reach.py's turning gears assume timing** (a jump onto a gear's sampled place is taken when the gear is there); the
  bot proves the real rides.
- **Scratch**: all of it in the session's `scratchpad/content2a/`, deleted at the end; the lab's build (`make -C
  native/demo clean`) removed.
