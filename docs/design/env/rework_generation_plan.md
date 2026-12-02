# Rework üretim planı / The rework's generation plan

2026-12-02. The art producer for the director. **Nothing was generated and no outside service was called**: this is the plan the owner approves one sentence at a time. Data (prompts, negatives, settings, sizes, every place each piece serves, the rounds): `docs/design/env/rework_generation_plan.json`, in the format of the kit rounds (`street_kit_round1.json`, `street_kit_round2.json`, `play_line_kit_round3.json`).

## Sahip için (Türkçe)

1. **Ekranda hâlâ kodla çizilmiş geçici şekiller var.** Beş bölümün evleri, balkonları, kemerleri, kuleleri, köprüleri, gemileri ve bekçi salonları; beş anı zindanının duvarları, kirişleri ve eşyaları; her bölümde kullanılan sekiz eşya (sandık, asılı lamba, Lokum'un levhası, kapı kanadı, dişli platform, yer lambası, arena kapısı, gizli niş); fırlatılan anahtar, testere ve tüy; dört bekçi ile beş anı muhafızının gövdesi. Bunların hepsi için Tripo'dan üretilecek parçaları, istek metinlerini ve maliyeti çıkardım. Hiçbir şey üretmedim, kredi harcanmadı.
2. **Toplam: 97 yeni parça, 6 tur (A-F).** Her parça bir çağrı: 97 çağrı; tekrar denemelerle en fazla 118. API anahtarınızla çağrı başına 20 kredi: yaklaşık **1.940 kredi, en fazla 2.360** (Studio hesabında kural hesabıyla en fazla ~3.540). Daha önce önerilen dört bekçi turu (en fazla 6 çağrı, 120 kredi) bu sayılara dahil değil; onun cümlesi aynı kalıyor.
3. **Elimizde olanı önce kullanıyoruz (kredisiz):** 28 Kasım'daki sokak kitinin altı ev cephesi ve saat kulesi Bölüm I'in evleri ve kulesi oluyor; sokak demirleri, taş basamaklar ve duvarlar, kahraman binalar, kasabalılar, atölye kapısı ve güve, böcek, karga, 05:17 Bekçisi yeniden yapılmıyor. Bekçinin elindeki çan sokak kitinin çanı. Lale (r3_e) ve kahraman binalara dokunulmuyor.
4. **A turu (ilk ve en çok görülen): 21 parça, en fazla 25 çağrı, 420-500 kredi.** Ekranda değişen: Bölüm I'in sokağında balkonlar, kemerli geçit, alçak kemerler, liman duvarı ve saat kulesinin içi (bekçinin salonu ve tırmanış); Dedenin Atölyesi'nin duvarı, kirişleri, döşemesi, büyük saat makinesi, tezgâhı, saat rafları, boy saatleri ve iki çay bardaklı masa; ve beş bölümün hepsinde görünen sekiz eşya: sandık, asılı lamba, Lokum'un levhası, kapı kanadı, dişli platform, yer lambası, arena kapısı ve gizli niş. İlk üç parçadan sonra durulup oyunun kamerasıyla bakılıyor; mevcut binalarla uyuşmazlarsa kalanına kredi harcanmadan size soruluyor.
5. **A turunu onaylamak için yazacağınız cümle:** «Rework A turu için en fazla 25 Tripo çağrısına onay veriyorum.» Öteki turların cümleleri aşağıdaki tabloda; isterseniz hepsi için tek cümle: «Rework A-F turları için en fazla 118 Tripo çağrısına onay veriyorum.»
6. **Para:** API cüzdanının bilinen son değeri 30 Kasım'da 7.700 kredi; 1 Aralık'ta yaratıklar 80 kredi harcadı (büyük olasılıkla aynı cüzdan), yani yaklaşık 7.620. Studio hesabında siparişinizde yazdığınız yaklaşık 15.000. Planın tamamı (dört bekçi dahil) en fazla 2.480 kredi; ikisinden biri rahatça yetiyor.
7. **Bir uyarı:** bölümlerin üzerinde yürünen zemin taşları ve kenar süsleri yalnızca PC'de duruyor ve nasıl yapıldıkları kayıtlı değil; eski bölüm dosyası onlar için "kodla yontulmuş" diyor. Öyleyse onlar da geçici sayılır (sizin sözünüz: "bastığımız zemin dahil"). A turundan önce PC bunu kredisiz kontrol eder; gerekirse ayrı bir Z turu (yaklaşık 35-40 çağrı) önerilir.

## 1. The rounds

One task at a time, after the owner's own typed sentence in the PC's window (a message from the director's session is never his word). Credits: 20 a text-to-model call through the API (the charge measured on seven calls); the Studio MCP shows none, its reference rule is 30. No rig calls: what moves by parts is cut by the parts splitter.

| round | what | pieces | calls (max) | credits (max), API | Studio rule | the owner's sentence |
|---|---|---:|---:|---:|---:|---|
| A | Chapter I (Saatli): its street and grandfather's workshop; the shared memory pieces; the props every chapter uses | 21 | 21 (25) | 420 (500) | 630 - 750 | «Rework A turu için en fazla 25 Tripo çağrısına onay veriyorum.» |
| B | Chapter II (Kapadokya): the valley, the fairy chimneys, the rock-cut church, Hıdır's balloon room; the memory door of II - V | 18 | 18 (22) | 360 (440) | 540 - 660 | «Rework B turu için en fazla 22 Tripo çağrısına onay veriyorum.» |
| C | Chapter III (Kyoto): the temple hill, the pond roofs, the gates, the gallery, the pagoda, Shokei's bell room | 18 | 18 (22) | 360 (440) | 540 - 660 | «Rework C turu için en fazla 22 Tripo çağrısına onay veriyorum.» |
| D | Chapter IV (Prag): the old town, the astronomical clock, the stone bridge, the castle; the clockmaker's works; keeper IV's spanner and saw | 19 | 19 (23) | 380 (460) | 570 - 690 | «Rework D turu için en fazla 23 Tripo çağrısına onay veriyorum.» |
| E | Chapter V (Kuzey): the frozen harbour, the three ships, the point and the lighthouse; Signe's lens room | 15 | 15 (18) | 300 (360) | 450 - 540 | «Rework E turu için en fazla 18 Tripo çağrısına onay veriyorum.» |
| F | The five memory guardians' own figures and the crow's feather | 6 | 6 (8) | 120 (160) | 180 - 240 | «Rework F turu için en fazla 8 Tripo çağrısına onay veriyorum.» |
| K | The four new keepers (II - V): the round already proposed, docs/handoff/briefs/rework_foes_round1_pc.md (reduced on 2026-12-01 to the four keepers; HANDOFF.md 2026-12-01) *(already proposed; not counted below)* | 4 | 4 (6) | 80 (120) | 120 - 180 | «Savaş modelleri 1. tur için en fazla 6 Tripo çağrısına onay veriyorum.» |
| **A - F** | this plan | **97** | **97 (118)** | **1.940 (2.360)** | 2.910 - 3.540 | «Rework A-F turları için en fazla 118 Tripo çağrısına onay veriyorum.» |
| with K | | 101 | 101 (124) | 2.020 (2.480) | 3.030 - 3.720 | |

**Order:** A first (chapter I is what the owner plays first; the props show in all five chapters the moment they are imported, because they keep the ids the game already draws). K whenever the owner types its sentence: keepers II - V are grey boxes today, so K before or with B. Then B, C, D, E in the chapters' order, F last (the guardians already borrow their keepers' generated parts, and a feather is on screen for a second). The stand-ins of the five chapters (167 rows of `build.py <n> --bare`) are all covered by A - E and the pieces we own (section 14).

## 2. Round A, piece by piece (the order the PC follows)

Pilot gate: After the first three (pk_ege_balcony, pk_mem_clockwork_wall, pk_prop_crate): ingest them, render them at the game camera (19 m) beside the hero building pk_dio_ege, a kit post and the moth; if their finish clashes with what is already in the game (the hero buildings and the creatures were made with a painted finish, the kit naturalistic), stop and report before the other 18.

| # | id | what | chapters | as generated / fitted (m) |
|---:|---|---|---|---|
| 1 | `pk_ege_balcony` | the wooden balcony every street storey uses (11 on I's street, the tower's five ledges, the hidden passage) (ahşap balkon) | I | w 3.4 h 1.4 d 1.3; fit length 3.4 m |
| 2 | `pk_mem_clockwork_wall` | the back wall of all five memory dungeons (the workshop, the balloon room, the bell room, the works, the lens room), their end walls and the partitions over their plate doors (slices) (anı zindanlarının saat makineli duvarı (beşi için)) | I, II, III, IV, V | w 6 h 6 d 0.6; fit length 6 m |
| 3 | `pk_prop_crate` | the breakable crate (about 30 in every chapter) (sandık) | I, II, III, IV, V | w 0.77 h 0.76 d 0.77; fit height 0.76 m |
| 4 | `pk_prop_pogo_bulb` | the hanging bulb she pogoes on (street squares, every dungeon's chain: the work lamps, sandbags, small bells, weight shaft, spare lamps are drawn with it) (asılı lamba (seke seke geçilen ampul)) | I, II, III, IV, V | w 0.22 h 0.6 d 0.22; fit width 0.22 m |
| 5 | `pk_prop_weight_plate` | Lokum's plate (two in every chapter: one on the street, one in the dungeon) (Lokum'un ağırlık levhası) | I, II, III, IV, V | w 1.2 h 0.08 d 1.2; fit length 1.2 m |
| 6 | `pk_prop_plate_door` | the leaf a plate holds: a door standing, a drawbridge or gangway lying (every chapter) (kapı kanadı / köprü) | I, II, III, IV, V | w 1.24 h 2.99 d 0.31; fit height 2.99 m |
| 7 | `pk_prop_gear_platform` | every moving platform (turning gears, wheels, lifts) until a platform can name its own piece; also the great wheels of IV, I's great movement wheel, and I's rusted floor teeth (sunk and tinted) (dişli platform) | I, II, III, IV, V | w 2.38 h 0.32 d 2.38; fit length 2.38 m |
| 8 | `pk_prop_ground_lamp` | the low lamp of the dungeons (2 in each) and V's fisherman's lantern on the ice (yer lambası) | I, II, III, IV, V | w 0.34 h 0.79 d 0.34; fit height 0.79 m |
| 9 | `pk_prop_arena_gate` | the iron gates that rise at both ends of every keeper's and guardian's arena (REWORK 13 names them for Tripo) (arena kapısı) | I, II, III, IV, V | w 1.2 h 4.5 d 0.25; fit height 4.5 m |
| 10 | `pk_prop_niche` | the hidden niche she breaks open (4 a chapter: one each storey, one in the dungeon); the default for every chapter until its own niche exists, chapter I's own (gizli niş (genel)) | I, II, III, IV, V | w 1 h 1.2 d 0.6; fit height 1.2 m |
| 11 | `pk_ege_gateway` | the house the plate door opens through (kemerli kapı geçidi (Lokum'un kapısı)) | I | w 3.6 h 7 d 0.8; fit height 7.5 m |
| 12 | `pk_ege_arcade` | the arcade over the alley (opening 2.2 m) and the sea wall's low arcade the ember dash runs under (1.62 m) (alçak kemerler (sokak ve deniz duvarı)) | I | w 6.6 h 6 d 1; fit length 6.6 m |
| 13 | `pk_ege_quay_wall` | the harbour inlet's quay walls under the roof run (the water itself is a surface, not an object) (liman rıhtım duvarı) | I | w 6 h 5 d 1; fit length 6 m |
| 14 | `pk_ege_tower_bay` | keeper I's hall (back wall, vault band, the walls over its two gates) and the tower climb's inner wall (saat kulesinin iç duvarı) | I | w 5.2 h 10 d 1; fit height 10 m |
| 15 | `pk_mem_beams` | the ceiling band of all five dungeons (tavan kirişleri (beşi için)) | I, II, III, IV, V | w 6 h 1.2 d 1.2; fit length 6 m |
| 16 | `pk_mem_floor` | the floor boards, galleries, the loft and the shelves' ledges of the dungeons of I - III (IV and V walk on pk_mem_plate_floor) (ahşap döşeme ve galeri kenarı (I-III)) | I, II, III | w 4 h 0.4 d 1.2; fit length 4 m |
| 17 | `pk_mem_clock_movement` | I's great movement (6.8 m) and the clockwork on every dungeon's wall (I 3, II 2, III 1, IV 11, V 5 discs) (kule saati makinesi (beşi için)) | I, II, III, IV, V | w 2 h 2 d 0.8; fit height 2 m |
| 18 | `pk_mem_ege_tea_table` | grandfather's table with two tea glasses, the stove beside it (the dungeon's secret: the second glass) (iki çay bardaklı masa ve soba) | I | w 3 h 1.4 d 1; fit length 3 m |
| 19 | `pk_mem_ege_workbench` | grandfather's workbench, the lathe on its bench, the long bench under the shelves (tiled) (saatçi tezgâhı) | I | w 2.6 h 1 d 0.8; fit length 2.6 m |
| 20 | `pk_mem_ege_clock_shelf` | the wall of shelves full of clocks, the shelves she climbs, the loft's shelves (saat rafları) | I | w 2.4 h 3 d 0.4; fit length 2.4 m |
| 21 | `pk_mem_ege_longcase` | the tall clock cases under the loft, the row of still pendulums under the work lamps (boy saati) | I | w 0.6 h 2.4 d 0.45; fit height 2.4 m |

## 3. Round B: Chapter II (Kapadokya): the valley, the fairy chimneys, the rock-cut church, Hıdır's balloon room; the memory door of II - V

18 pieces, at most 22 calls, 360 - 440 credits. Imported sets: env, mem. Sahip için: Bölüm II'nin kaya evleri, oyma balkonları, tünel, basamaklar, peribacaları, vadi, yeraltı geçidi, kaya kilisesi (Kızıl Rüzgâr'ın arenası); balon odasının zarfı, brülörü, sepetleri, dikiş masası.

| # | id | what | as generated / fitted (m) | rig |
|---:|---|---|---|---|
| 1 | `pk_kap_cave_front_a` | the cave houses' carved fronts (with b: the street's houses and the balconies' walls) (kaya ev cephesi (oyma)) | w 5 h 7 d 1; fit height 7 m | no |
| 2 | `pk_kap_cave_front_b` | the second cave house front, so that a row of houses is not a row of copies (kaya ev cephesi (yarı örme)) | w 5 h 7 d 1; fit height 7 m | no |
| 3 | `pk_kap_balcony` | the balconies carved in the tuff (11 on II's street and the chimney's ledges) (kayaya oyulmuş balkon) | w 3.4 h 1.2 d 1.3; fit length 3.4 m | no |
| 4 | `pk_kap_tunnel` | the tuff tunnel (the elder beetle's narrow way, ceiling 2.2 m) (tüf tüneli) | w 6.8 h 6 d 3; fit length 6.8 m | no |
| 5 | `pk_kap_rock_steps` | the steps cut up the cliff and the terrace at their top (kayaya oyulmuş basamaklar ve teras) | w 8.6 h 3 d 1.6; fit length 8.6 m | no |
| 6 | `pk_kap_door_rock` | the rock face over the door Lokum holds on his plate (taş kapının kaya yüzü) | w 3.6 h 7 d 1; fit height 7.5 m | no |
| 7 | `pk_kap_gully_floor` | the gully's floor under the chimney run; the hot vent hazard in the passage (a crop of its grate) (vadi tabanı ve sıcak delikler) | w 6 h 1 d 3; fit length 6 m | no |
| 8 | `pk_kap_tuff_cliff` | the gully's far wall, the rock under the passage, the tuff over the old shaft, the citadel's foot, the inside of the tallest chimney (tüf kaya yüzü (döşenebilir)) | w 6 h 6 d 0.8; fit length 6 m | no |
| 9 | `pk_kap_fairy_chimney` | the four chimney tops she jumps across, the tallest chimney (its column and its cap), the citadel (scaled up) (peribacası) | w 3.3 h 11 d 3.3; fit height 10.6 m | no |
| 10 | `pk_kap_passage` | the underground passage under the rock (carved walls, niches, the millstone door rolled aside) (yeraltı geçidi duvarı) | w 5 h 3 d 0.8; fit length 5 m | no |
| 11 | `pk_kap_church_bay` | Kızıl Rüzgâr's arena: the rock-cut church's back wall, its vault band, the rock over its two gates (kaya kilisesi duvarı) | w 5 h 10 d 1; fit height 10 m | no |
| 12 | `pk_kap_niche` | II's hidden niches (named by the breakable's "asset") (tüf niş) | w 1 h 1.2 d 0.6; fit height 1.2 m | no |
| 13 | `pk_kap_cracked_slab` | the cracked slab over the old shaft that Güneş Çakılması breaks (çatlak tüf levha) | w 2 h 0.3 d 2; fit length 2 m | no |
| 14 | `pk_mem_kap_envelope` | the balloon's envelope hanging from the beams in Hıdır's balloon room, its ribs over the shaft of warm air (balonun zarfı) | w 6 h 12 d 3; fit height 12 m | no |
| 15 | `pk_mem_kap_burner` | the balloon's burner and fuel cans under the shaft of warm air (balon brülörü) | w 1.6 h 1.6 d 0.8; fit height 1.6 m | no |
| 16 | `pk_mem_kap_basket` | the spare baskets stacked by the wall; small copies rise on ropes in the shaft of warm air (balon sepeti) | w 1.2 h 1.1 d 1.2; fit height 1.1 m | no |
| 17 | `pk_mem_kap_sewing_table` | the sewing tables with the nineteen patches (dikiş masası ve on dokuz yama) | w 3 h 1 d 0.9; fit length 3 m | no |
| 18 | `pk_mem_door` | the door back to the street in the dungeons of II - V (I keeps its own workshop door) (anının dönüş kapısı (II-V)) | w 1.4 h 2.4 d 0.3; fit height 2.4 m | no |

## 4. Round C: Chapter III (Kyoto): the temple hill, the pond roofs, the gates, the gallery, the pagoda, Shokei's bell room

18 pieces, at most 22 calls, 360 - 440 credits. Imported sets: env, mem. Sahip için: Bölüm III'ün tapınak cepheleri, verandalar, göletteki çatılar, kırmızı kapılar, çatılı galeri, yankı kapısı ve gongu, çan avlusu, pagoda; çan odasının çanları ve erken çalan büyük çan.

| # | id | what | as generated / fitted (m) | rig |
|---:|---|---|---|---|
| 1 | `pk_jpn_hall_front` | the temple halls' wooden fronts the verandas run along (tapınak salonu cephesi) | w 5 h 6 d 1.5; fit height 6.5 m | no |
| 2 | `pk_jpn_veranda` | the temple verandas (11 on III's street, the pagoda's ledges) (veranda (engawa)) | w 3.4 h 1 d 1.3; fit length 3.4 m | no |
| 3 | `pk_jpn_stone_steps` | the stone stair up the hill and the terrace with its retaining wall (granit basamaklar ve teras) | w 8.6 h 3 d 1.6; fit length 8.6 m | no |
| 4 | `pk_jpn_pond_bank` | the temple pond's stone banks and its far bank's wall; also the bell pit's walls and the cellar's stones (the water itself is a surface) (gölet taş kıyısı (döşenebilir)) | w 6 h 2 d 1; fit length 6 m | no |
| 5 | `pk_jpn_temple_roof` | the four temple roofs over the pond she runs across (the halls under them) (göletteki tapınak çatısı) | w 4 h 10 d 4; fit height 10.2 m | no |
| 6 | `pk_jpn_gate_wall` | the temple's gate wall over the opening Lokum's plate holds (sürgülü kapının duvarı) | w 3.6 h 7 d 1; fit height 7.5 m | no |
| 7 | `pk_jpn_cellar` | the storehouse's cellar under the court (its walls, shelves and jars) and the ground it is cut into (mahzen) | w 4.6 h 2.6 d 0.8; fit length 4.6 m | no |
| 8 | `pk_jpn_bellcourt_bay` | Çan Gölgesi's arena: the bell court's back wall, its roof band, the walls over its two gates (çan avlusu duvarı) | w 5 h 9 d 1; fit height 9 m | no |
| 9 | `pk_jpn_vermilion_gate` | the corridor of vermilion gates (copies one behind another along 141 - 151) (kırmızı kapı) | w 3 h 3.8 d 0.4; fit height 3.8 m | no |
| 10 | `pk_jpn_roofed_gallery` | the long roofed gallery of the echo run (ceiling 1.9 m) (çatılı galeri) | w 4 h 4 d 2.6; fit length 4 m | no |
| 11 | `pk_jpn_echo_gate` | the gate of the bell's echo at the gallery's end (opens to Yankı Kesmesi) (yankı kapısı) | w 1 h 2 d 0.2; fit height 1.9 m | no |
| 12 | `pk_jpn_gong` | the echo-struck gong under the gallery's roof (the echo button) (gong (yankının vurduğu düğme)) | w 0.9 h 1.2 d 0.4; fit height 1.2 m | no |
| 13 | `pk_jpn_pagoda_inside` | the pagoda climb's inner wall: its stair and beams (pagodanın içi) | w 4.5 h 7.5 d 1; fit height 7.5 m | no |
| 14 | `pk_jpn_pagoda` | the pagoda: its five roofs, its walls, the top floor and railing under the finial (the summit) (beş katlı pagoda) | w 6 h 16 d 6; fit height 16 m | no |
| 15 | `pk_mem_jpn_bell` | the bronze bells hanging from the bell room's beams; the swinging bell she rides across the pit (asılı bronz çan) | w 0.9 h 1.4 d 0.9; fit height 1.4 m | no |
| 16 | `pk_mem_jpn_great_bell` | the early bronze bell in its frame, its clockwork striker five minutes fast (III's memory) (erken çalan büyük çan) | w 6 h 6 d 3; fit height 6 m | no |
| 17 | `pk_jpn_niche` | III's hidden niches (ahşap duvar dolabı (niş)) | w 1 h 1.2 d 0.6; fit height 1.2 m | no |
| 18 | `pk_jpn_cracked_slab` | the court's cracked paving over the cellar (çatlak taş döşeme) | w 2 h 0.3 d 2; fit length 2 m | no |

## 5. Round D: Chapter IV (Prag): the old town, the astronomical clock, the stone bridge, the castle; the clockmaker's works; keeper IV's spanner and saw

19 pieces, at most 23 calls, 380 - 460 credits. Imported sets: env, mem, props, combatfx. Sahip için: Bölüm IV'ün kaldırımı, evleri, değirmeni, astronomik saati ve kadranı, yürüyen figürleri, taş köprüsü (heykeller, ayaklar, kule), saat kilitli kapısı, kale salonu; saatçinin makinesi (eşapman, sarkaç, demir döşeme); Çark Ustası'nın anahtarı ve testeresi.

| # | id | what | as generated / fitted (m) | rig |
|---:|---|---|---|---|
| 1 | `pk_prg_paving` | the old town's paving and kerb (the ground she walks on), the bridge deck, the castle court, the alley steps (arnavut kaldırımı ve bordür) | w 4 h 0.5 d 2; fit length 4 m | no |
| 2 | `pk_prg_house_a` | the old town's house fronts, the town hall's gothic wing with its oriel (sgraffito'lu eski ev) | w 6 h 8 d 1.2; fit height 8 m | no |
| 3 | `pk_prg_house_b` | the house fronts, the passage under an old house, the houses beside the castle alley's steps (geçitli barok ev) | w 6 h 8 d 1.2; fit height 8 m | no |
| 4 | `pk_prg_stone_wall` | the river's and the mill-race's banks, the castle court's old walls, the bridge deck's parapet (low copies) (nehir ve kale taş duvarı) | w 6 h 4 d 1; fit length 6 m | no |
| 5 | `pk_prg_mill` | the old mill over the race and its water wheel (su değirmeni) | w 7.4 h 7.4 d 4; fit length 7.4 m | no |
| 6 | `pk_prg_clock_tower` | the town hall's clock tower (its dial set separately), the clock's top, the gallery over the figures (astronomik saat kulesi) | w 10 h 18 d 3; fit height 18 m | no |
| 7 | `pk_prg_astro_dial` | the astronomical dial and the calendar dial under it (and the castle tower's clock face) (astronomik kadran) | w 5.4 h 5.4 d 0.4; fit height 5.4 m | no |
| 8 | `pk_prg_statue` | the statues of the stone bridge on their plinths (4) (köprü heykeli) | w 1.2 h 4.2 d 1.2; fit height 4.2 m | no |
| 9 | `pk_prg_bridge_pier` | the bridge's piers with their cutwaters and the fallen arch's stones (köprü ayağı ve yıkık kemer) | w 3 h 8 d 3; fit height 7.8 m | no |
| 10 | `pk_prg_bridge_tower` | the bridge tower at the far end of the stone bridge (köprü kule kapısı) | w 5 h 14 d 5; fit height 14 m | no |
| 11 | `pk_prg_hour_gate` | the castle's hour gate that opens to 05:17 Ağır Çekim (saat kilitli kale kapısı) | w 1 h 4.5 d 0.3; fit height 4.5 m | no |
| 12 | `pk_prg_castle_bay` | Çark Ustası's arena (back wall, vault, the walls over its gates) and the castle clock tower's inner wall, belfry and shaft (kale saat salonu duvarı) | w 5 h 10 d 1; fit height 10 m | no |
| 13 | `pk_prg_clock_figure` | the clock's two walking figures she rides to the gallery (moving platforms) (saatin yürüyen figürü) | w 0.8 h 1.7 d 0.6; fit height 1.7 m | no |
| 14 | `pk_fx_spanner` | the gear master's spanner (keeper IV and guardian IV throw it; she sends it back) (İngiliz anahtarı (fırlatılan)) | w 0.48 h 0.1 d 0.02; fit length 0.48 m | no |
| 15 | `pk_fx_saw_wheel` | the brass saw wheels keeper IV and guardian IV roll along the floor (testere çarkı (yuvarlanan)) | w 1.39 h 1.39 d 0.1; fit height 1.39 m | no |
| 16 | `pk_mem_prg_escapement` | the clockmaker's works in memory: the escapement, the heart of IV's dungeon (eşapman (saatçinin makinesi)) | w 2 h 3 d 0.6; fit height 3 m | no |
| 17 | `pk_mem_pendulum` | the pendulum she rides across the works' pit; its rod is cut as pk_prop_pendulum_rod (III's swinging bell hangs on that rod too) (büyük sarkaç) | w 1 h 5 d 0.3; fit height 5 m | no |
| 18 | `pk_mem_plate_floor` | the works' iron floor and the brass-plate galleries of IV; the lens room's galleries of V (demir levha döşeme) | w 4 h 0.4 d 1.2; fit length 4 m | no |
| 19 | `pk_prg_niche` | IV's hidden niches (demir parmaklıklı niş) | w 1 h 1.2 d 0.6; fit height 1.2 m | no |

## 6. Round E: Chapter V (Kuzey): the frozen harbour, the three ships, the point and the lighthouse; Signe's lens room

15 pieces, at most 18 calls, 300 - 360 credits. Imported sets: env, mem. Sahip için: Bölüm V'in karlı rıhtımı, ambarlar, buz kütleleri, üç gemi ve direkleri, batık kayık, kayalık, vinç, deniz feneri, güneş kilitli kapı, kulübe; mercek odasının büyük merceği ve ağırlığı.

| # | id | what | as generated / fitted (m) | rig |
|---:|---|---|---|---|
| 1 | `pk_kzy_quay` | the quay's stones under snow (the ground she walks on at the harbour, the point, the shore) (karlı rıhtım taşları) | w 4 h 0.5 d 2; fit length 4 m | no |
| 2 | `pk_kzy_harbour_house` | the harbour houses: the quay's warehouse at the start and Signe's house by the forge (liman ambarı cephesi) | w 10 h 7 d 1.2; fit length 10 m | no |
| 3 | `pk_kzy_ice_floe` | the harbour ice: the floes she crosses, the ice-fishing hole (a crop), the ice round the sunken boat, the frozen harbour beyond (the black water between is a surface) (buz kütlesi) | w 6 h 5 d 3; fit length 6 m | no |
| 4 | `pk_kzy_ship_hull` | the three frozen ships she crosses (their hulls and decks); far copies make the harbour beyond (buza sıkışmış gemi gövdesi) | w 17.4 h 8 d 5; fit length 17.4 m | no |
| 5 | `pk_kzy_mast` | the masts with their yards and frozen rigging (the lantern line hangs between two of them) (buzlu gemi direği) | w 4 h 9 d 1; fit height 9.2 m | no |
| 6 | `pk_kzy_sunken_boat` | the sunken boat under the cracked ice (its hold is the slam's niche) (buz altındaki batık kayık) | w 4.8 h 2.6 d 2; fit length 4.8 m | no |
| 7 | `pk_kzy_cliff` | the point's cliff face, its ledge, the cleft's walls, the rock under the lighthouse (karlı kaya yüzü (döşenebilir)) | w 6 h 6 d 1; fit length 6 m | no |
| 8 | `pk_kzy_hoist` | the hoist's timber frame, ropes and pulley in the cleft (its moving cage is the oil crate) (vinç iskelesi) | w 2 h 15 d 1; fit height 15.1 m | no |
| 9 | `pk_kzy_lighthouse` | the lighthouse on the point: its lantern room, the great lens, the dome, the lantern room floor (deniz feneri) | w 6.2 h 10 d 6.2; fit height 10 m | no |
| 10 | `pk_kzy_keepers_gate` | the keepers' gate that opens only to Gündöndü Mührü (güneş kilitli bekçi kapısı) | w 1 h 4.5 d 0.3; fit height 4.5 m | no |
| 11 | `pk_kzy_cottage` | the lightkeepers' cottage on the walk behind the last keeper's arena (fener bekçilerinin kulübesi) | w 6 h 4.4 d 4; fit length 6 m | no |
| 12 | `pk_mem_kzy_lens` | Signe's lens room: the great lens in its brass rings (also the turning lens she rides) (büyük fener merceği) | w 2 h 3 d 2; fit height 3 m | no |
| 13 | `pk_mem_kzy_weight` | the clockwork weight she rides up the lens room's shaft, its chain (saat ağırlığı ve zinciri) | w 0.5 h 1.6 d 0.5; fit height 1.6 m | no |
| 14 | `pk_kzy_niche` | V's hidden niches (buzlu sandık (niş)) | w 1 h 1.2 d 0.6; fit height 1.2 m | no |
| 15 | `pk_kzy_cracked_ice` | the cracked ice over the sunken boat that the slam breaks (çatlak buz levha) | w 2 h 0.3 d 2; fit length 2 m | no |

## 7. Round F: The five memory guardians' own figures and the crow's feather

6 pieces, at most 8 calls, 120 - 160 credits. Imported sets: foes, combatfx. Sahip için: Beş anı muhafızının kendi bedenleri (şimdilik bekçilerin küçültülmüş parçalarıyla çiziliyorlar) ve karganın fırlattığı tüy.

| # | id | what | as generated / fitted (m) | rig |
|---:|---|---|---|---|
| 1 | `pk_guardian_1` | muhafiz_saatli (2.6 m, the halberd idea): a figure of grandfather's workshop (Saatli'nin Anı Muhafızı) | w 1.6 h 2.6 d 0.8; fit height 2.6 m | no rig; parts: `pk_guardian1_body`, `pk_guardian1_head`, `pk_guardian1_arm_r`, `pk_guardian1_arm_l`, `pk_guardian1_cloak` |
| 2 | `pk_guardian_2` | muhafiz_kapadokya (2.6 m, the columns idea): a figure of the balloon room (Kapadokya'nın Anı Muhafızı) | w 2 h 2.6 d 1; fit height 2.6 m | no rig; parts: `pk_guardian2_body`, `pk_guardian2_sleeve_l`, `pk_guardian2_sleeve_r`, `pk_guardian2_tail` |
| 3 | `pk_guardian_3` | muhafiz_kyoto (2.6 m, the copies idea): a figure of the bell room (Kyoto'nun Anı Muhafızı) | w 1.6 h 2.6 d 0.8; fit height 2.6 m | no rig; parts: `pk_guardian3_body`, `pk_guardian3_head`, `pk_guardian3_arm_r`, `pk_guardian3_arm_l` |
| 4 | `pk_guardian_4` | muhafiz_prag (2.6 m, the saws idea): a figure of the clockmaker's works (Prag'ın Anı Muhafızı) | w 1.8 h 2.6 d 1; fit height 2.6 m | no rig; parts: `pk_guardian4_body`, `pk_guardian4_head`, `pk_guardian4_arm_saw`, `pk_guardian4_arm_hammer` |
| 5 | `pk_guardian_5` | muhafiz_kuzey (2.8 m, the halberd idea): a figure of the lens room (Kuzey'in Anı Muhafızı) | w 1.6 h 2.8 d 0.8; fit height 2.8 m | no rig; parts: `pk_guardian5_body`, `pk_guardian5_head`, `pk_guardian5_arm_r`, `pk_guardian5_arm_l`, `pk_guardian5_cloak` |
| 6 | `pk_fx_feather` | the smoke crow's feather (two a volley, every chapter's crows) (karganın tüyü) | w 0.45 h 0.09 d 0.03; fit length 0.45 m | no |

## 8. Round K (already proposed): the four keepers

`docs/handoff/briefs/rework_foes_round1_pc.md`, reduced on 2026-12-01 to the four new keepers: at most 6 calls (4 models, 2 retries), its prompts as written there, its own sentence. Not counted again in this plan's totals. The brief's "rig: yes (biped)" for keepers III - V is overtaken by REWORK 16 (keepers posed by parts): no rig calls; each is cut by `cozykit.parts` into the parts the view draws:

| id | keeper | parts | height |
|---|---|---|---:|
| `pk_keeper_2` | Kızıl Rüzgâr (chapter II) | `pk_keeper2_body`, `pk_keeper2_sleeve_l`, `pk_keeper2_sleeve_r`, `pk_keeper2_tail` | 3.4 m |
| `pk_keeper_3` | Çan Gölgesi (chapter III) | `pk_keeper3_body`, `pk_keeper3_head`, `pk_keeper3_arm_r`, `pk_keeper3_arm_l` | 3.6 m |
| `pk_keeper_4` | Çark Ustası (chapter IV) | `pk_keeper4_body`, `pk_keeper4_head`, `pk_keeper4_arm_saw`, `pk_keeper4_arm_hammer` | 3.5 m |
| `pk_keeper_5` | Gündöndü'nün Gölgesi (chapter V) | `pk_keeper5_body`, `pk_keeper5_head`, `pk_keeper5_arm_r`, `pk_keeper5_arm_l`, `pk_keeper5_cloak` | 3.9 m |

## 9. What already exists and is used first (no call)

| what | ids | serves | remade? |
|---|---|---|---|
| Round 1 of the street kit, six facades (generated 2026-11-28, 29 calls) (`pipeline/_explore/street_kit/round1/<id>/model_2k.glb (in git; 4K originals under _big/ on the PC)`) | `env_house_cumba`, `env_house_stone`, `env_house_plaster_stair`, `env_bakery_front`, `env_grocer_front`, `env_teahouse_front` | chapter I: the five house fronts behind the balconies and the four roof-run houses on the quay wall; cozykit.ingest as pk_ege_house_cumba, pk_ege_house_stone, pk_ege_house_stair, pk_ege_bakery, pk_ege_grocer, pk_ege_teahouse (profile cinematic, category building, the door at 2.0 m sets the scale); no call | no |
| Round 1's clock tower (env_clock_tower) (`pipeline/_explore/street_kit/round1/env_clock_tower/`) | `env_clock_tower` | chapter I: the belfry at the summit (its open stage) and the tower's shaft; ingest as pk_ege_clock_tower, cut by code; the dial's hands ours; no call | no |
| The kit (the play line's generated iron and stone, made from round 1 by cozykit/kit.py) (`Sunturn/SourceAssets/meshes/kit/`) | `pk_post_*`, `pk_lantern_*`, `pk_bollard_*`, `pk_bell`, `pk_gallows_*`, `pk_signpost_*`, `pk_board_sign_*`, `pk_door_lamp_*`, `pk_top_step*`, `pk_top_tread*`, `pk_wall_garden_*` | every chapter's posts, lanterns, bollards, bells, signs, door lamps; chapter I's stair and landing; keeper I's hand bell (pk_bell hung from pk_keeper1_arm_l by code); in the game; no call | no |
| The workshop door (a Tripo base, shipped) (`Sunturn/SourceAssets/meshes/sat/`) | `sat_workshop_door` | chapter I's dungeon: the door back to the street; no call | no |
| The living-diorama hero buildings (2026-11-30) (`Sunturn/SourceAssets/meshes/tripo_diorama/ (PC)`) | `pk_dio_ege_L/_R`, `pk_dio_kap_L/_R`, `pk_dio_jpn_L/_R`, `pk_dio_prg_L/_R`, `pk_dio_kzy_L/_R` | each chapter's seam houses; in the game | NEVER (the owner's order) |
| The five townspeople (2026-12-01) (`Sunturn/SourceAssets/meshes/tripo_npcs/ (PC)`) | `pk_npc_ege`, `pk_npc_kap`, `pk_npc_jpn`, `pk_npc_prg`, `pk_npc_kzy` | the forge's townsperson; in the game | no |
| The four creatures (2026-12-01) (`Sunturn/SourceAssets/meshes/tripo_enemies/ (PC)`) | `pk_enemy_moth`, `pk_enemy_crab`, `pk_enemy_crow`, `pk_boss_warden` | the moth (pk_foe_moth_*), the beetle (pk_foe_beetle_*), the crow (pk_foe_crow_*), keeper I (pk_keeper1_*); the elders are the same shapes with the purple-gold tint; split into parts by cozykit.parts on the PC (docs/handoff/reports/fx__final.md section 5); no call. The warden serves keeper I: its prompt asked for no bell, so if the fit picture shows none, the keeper1 spec's bell box is left out at the fit (an empty region stops the fit) and the kit's pk_bell hangs from pk_keeper1_arm_l instead | no |
| The heroine and her staff (`the PC (r3_e), Sunturn/SourceAssets/meshes/kit/pk_staff_r3`) | `r3_e`, `pk_staff_r3` | her; in the game | NEVER (r3_e) |

**Keeper I:** the warden made on 1 December serves (REWORK 16 names it the source of `pk_keeper1_*`; the parts spec was written for it). Its one lack against the design ("a lantern-halberd and a bell") is the bell in its left hand: the kit's `pk_bell`, hung from `pk_keeper1_arm_l` by code. Its prompt asked for no bell, so the keeper1 parts spec's bell box (`profiles/parts/keeper1.json`) is left out at the fit if the picture shows none (an empty region stops the fit). No call.

## 10. Not objects, and what code may do to a generated piece

- Water surfaces (I's harbour inlet, III's pond, IV's river and mill-race, V's black leads): a material plane like the sky; their banks and walls are objects and are in the plan. The director confirms this reading of §54.
- Light, flame, the sky, the hour-light, the warm air's shimmer, the bridge's glow.
- The backdrop cards: paintings (DIRECTION_V2 4.6d), not objects.
- The light effects of the fight (slash arc, shock ring, sun crescent, dust, ember, smoke orb): light and smoke, code-built on purpose (fx__final.md, "standin": false).
- Ropes and chains: lengths copied from a generated piece's own rope or chain (as the kit's sign chains).
- Slices, tiles, mirrored copies and tints of generated pieces: fitting by code, not stand-ins.

## 11. Before a round: checks on the PC (free)

1. Provenance of the PC-only chapter scenery the builder places (the ground she walks on in every chapter: pk_ege/kap/jpn/prg/kzy_terrace_4m or pk_kzy_pier_4m, the bridge arches, the cliff ends, the low stairs and ramps; the dressing: parapets, planters, balustrades, amphorae, railings, stone lanterns, ferns, fox statues, trees, the pavilion, the waterfall, the torii corridor), pk_dio_bell (the Memory Bell), pk_light_bridge (the Time Bridge), the rooms pk_dio_<cc>_in, pk_lokum_tortoise: read each one's import record or sidecar (generator, source). The v1.0 chapter file calls II's scenery "100% organic sculpted", i.e. made by code: if so they are stand-ins too, and the ground first (round Z below). A minute's reading, no credits.
2. gen_manifest.json holds none of the round's ids yet (the setup keeps the first file of a duplicate id).
3. The wallet: which channel pays (the API key reads its balance; the Studio MCP shows none) and that the key the owner once pasted into a chat has been renewed (DIRECTOR_NOTES 72).
4. Before round F: the four creatures and the keepers of round K split into parts (the guardians reuse their specs).

**Round Z (only if check 1 finds the scenery made by code):** the ground she walks on and its edges, per country: a walkway terrace block, a bridge arch, the chapter's end cliff, a low stair or ramp (I can take the kit's generated treads and garden walls, and the waiting kit rounds 2 - 3 already hold an Aegean paving patch, a kerb and wall lengths); then the dressing behind (parapets, planters, balustrades, amphorae, railings, lanterns, statues, trees, the pavilion, the waterfall). Estimate: 16 ground pieces, 12 - 18 dressing pieces, 35 - 40 with retries, 600 - 800 (API) credits. Its prompts are written when the check has answered (some of it may already be generated), in this plan's form, with its own sentence.

## 12. After each round: what the PC does

1. One task at a time, in the round's order; each raw download under Sunturn/SourceAssets/meshes/tripo_rework/_raw/<id>/ with a leading dot and its task.json (git-ignored), a row in tripo_rework/manifest.json (task id, model version, created, prompt, negative, settings, seconds, credits); look at the preview; Gate 0.
2. Fit: python -m cozykit.ingest <raw.glb> --intent <intent.json> --preview with this plan's "fit.ingest" (profile, category, size axis and metres; yaw read off the preview so the front faces -Y; texture 2048; slots to the vocabulary), into the piece's folder; cozykit.validate; look at each preview, then at game distance. Creatures: cozykit.parts fit, then split (Blender 5.0 in the background, as fx__final.md section 5).
3. Import: copy gen_manifest.json; the editor setup's targeted mode on the silent path, run_blocking(sets="<the round's sets>"); then python -I tools/manifest_guard.py --before <copy> --sets <sets> (exit 0, or put the copy back and stop).
4. The guard before any packaging: use_hero_buildings.py --check, use_npcs.py --check, use_enemies.py --check.
5. The props, the projectiles and the creatures' parts show at once (their ids are the ones the game draws); the street and dungeon pieces show after the content pass places them, in the next PC round's stills.
6. docs/legal/GENERATIONS.md gains the round's section (every call, task id, credits, where the file lives); tripo_rework/REPORT.md with three Turkish lines for the owner first; commit locally, push only on the owner's word.

Each round's sets for the targeted import: A: props, env, mem; B: env, mem; C: env, mem; D: env, mem, props, combatfx; E: env, mem; F: foes, combatfx; K: foes.

## 13. What the Linux side does (no credits; the director assigns it)

- **before round A's import:** Two new cooked sets in the editor setup: env -> /Game/Sunturn/Gen/Env, mem -> /Game/Sunturn/Gen/Mem (Content/Python/sunturn_setup/config.py SET_ROOTS, test_setup.py); otherwise they land in Gen/Meshes, which is never cooked.
- **before round A's import:** cozykit.ingest: a cut step (a box slice of a generated piece: pilasters, vault bands, tops, a rope) and clean ends for tiling, or the PC cuts them in Blender and records how.
- **after each round (the content pass):** tools/levels places the pieces: a per-chapter map from each bare-table need (this plan's "coverage") to its piece, fit and tiling, in place of standin_box; collision and reach untouched; `build.py <n> --bare` shrinks to what is still missing.
- **before rounds C - E's moving pieces show:** The view: geometry[].asset (presentation only, never hashed, like breakables[].asset) so a platform, door or bridge names its piece (the clock's figures, the pendulum bob, the swinging bell, the lens, the weight, the hoist's crate, the hour gate, the echo gate, the keepers' gate, II's millstone later); buttons drawn (the gong); the guardians' own part tables (pk_guardian<n>_<part>).
- **with round A:** Keeper I's bell: pk_bell hung from pk_keeper1_arm_l's hand (a socket at split time or the view).

## 14. The stand-ins, chapter by chapter, and the pieces that replace them

Every row of `python3 tools/levels/build.py <n> --bare` (run with `--check`, on the merged chapters). "how": **piece** (placed, uniform scale), **tile** (copies joined), **slice** (a cut of the piece by code), **existing** (a generated piece we own, no call), **surface** (not an object). The JSON's `coverage` holds the same with the modules.

### I Saatli

| needs | x | storey | pieces | how |
|---|---|---|---|---|
| a house front of the street a balcony hangs on: wall, windows, a door, eaves | 6.05 - 11.75, 22.85 - 27.75, 38.45 - 43.55, 59.05 - 63.75, 108.65 - 114.35 | 1.5 | `env_house_cumba`, `env_house_stone`, `env_house_plaster_stair`, `env_grocer_front`, `env_bakery_front` | existing: round 1's generated facades, ingested as pk_ege_house_* (no call), one to a place |
| a wooden balcony with its brackets and its underside | 7 - 10.8, 23.8 - 26.8, 39.4 - 42.6, 58 - 61.6, 63.2 - 66.6, 68 - 71.4, 81 - 86, 100.6 - 102.8, 109.6 - 113.4, 170.1 - 172.7, 174.1 - 176.7 | 1.5, 2, 3 | `pk_ege_balcony` | piece |
| an arcade over the street: arches, the mass above | 30.2 - 36.8 | 1 | `pk_ege_arcade` | piece |
| the house the door opens through: facade over a doorway | 44.9 - 48.1 | 1 | `pk_ege_gateway` | piece: the plate door leaf (pk_prop_plate_door) stands in its empty arch |
| a stone stair up a house front (the low stair pk_ege_stairs_low is 0.6 m) | 49.5 - 54.5 | 1.5 | `pk_top_step*`, `pk_top_tread*`, `env_house_plaster_stair` | existing: the kit's generated stair treads on the builder's steps; round 1's house with an outside stair behind |
| a raised stone landing with its retaining wall | 54.5 - 59 | 1.5 | `pk_wall_garden_*`, `pk_top_tread*` | existing: the kit's generated garden wall and treads |
| the harbour inlet's water surface and quay walls | 73 - 100 | 1 | `pk_ege_quay_wall` | tile: the water is a surface (no object, no call) |
| a house of the street: facade, roof edge | 73.5 - 77.7, 79.9 - 83.7, 87.1 - 90.9, 95.9 - 100.1 | 2 | `env_house_stone`, `env_teahouse_front`, `env_bakery_front`, `env_house_cumba` | existing: round 1's facades standing on pk_ege_quay_wall; their roof edge is the roof she runs on |
| the sea wall's low arcade: arches, the wall above | 137.5 - 145.5 | 1 | `pk_ege_arcade` | piece: scale 0.8, two copies |
| rusted gear teeth along the floor (a hazard) | 138.9 - 140.1, 141.5 - 142.7, 144.1 - 145.3 | 1 | `pk_prop_gear_platform` | piece: copies on edge, sunk, a rust tint (a code fit) |
| the clock tower's hall: its vault and the walls over its doors | 150.9 - 168.4 | 1 | `pk_ege_tower_bay` | slice: its top band |
| the hall's west door: the wall over the gate | 150.9 - 152.2 | 1 | `pk_ege_tower_bay` | slice: its pilaster |
| the hall's back wall with the clock's works behind | 151.9 - 167.4 | 1 | `pk_ege_tower_bay` | tile: three bays |
| the hall's east door: the wall over the gate | 167.1 - 168.4 | 1 | `pk_ege_tower_bay` | slice: its pilaster |
| the clock tower's inner wall and stair | 169.5 - 178.5 | 3 | `pk_ege_tower_bay`, `pk_ege_balcony` | tile: two bays stacked; the ledges are balconies |
| the belfry's floor and parapet at the top of the tower | 173.7 - 178.5 | 3 | `env_clock_tower` | existing: round 1's clock tower: its open belfry stage, cut by code |
| the clock tower's shaft: its walls, the clock face | 178.3 - 179.7 | 3 | `env_clock_tower` | existing: round 1's clock tower: its shaft and dial, the hands ours |
| the memory workshop's back wall: shelves, clock faces, gear trains in dark gold | 274 - 351 | 0 | `pk_mem_clockwork_wall`, `pk_mem_ege_clock_shelf` | tile |
| the workshop's ceiling beams with the lamps hanging from them | 279 - 346 | 0 | `pk_mem_beams`, `pk_prop_pogo_bulb` | tile: the hanging work lamps are pogo bulbs |
| the workshop's end wall | 279 - 280, 345 - 346 | 0 | `pk_mem_clockwork_wall` | slice |
| the workshop's floor boards | 280 - 292, 295 - 297, 299.4 - 345 | 1 | `pk_mem_floor` | tile |
| grandfather's table with two tea glasses on it, the stove beside it | 280.4 - 283.4 | 1 | `pk_mem_ege_tea_table` | piece |
| a clock on the workshop's wall: its face, its gear train | 284.6 - 287.4, 330.8 - 333.2, 334.8 - 339.2 | 0 | `pk_mem_clock_movement` | piece |
| the workshop's partition over the plate door | 289.25 - 289.95 | 1 | `pk_mem_clockwork_wall` | slice |
| grandfather's workbench: the vice, the lamp, the clocks waiting to be mended | 292 - 295 | 1 | `pk_mem_ege_workbench` | piece |
| the watchmaker's lathe on its bench | 297 - 299.4 | 1 | `pk_mem_ege_workbench` | piece: mirrored copy |
| the wall of shelves full of clocks, each stopped at its own hour | 300 - 317 | 1 | `pk_mem_ege_clock_shelf` | tile |
| a shelf of clocks: mantel clocks, alarm clocks, a cuckoo with its door open | 300.6 - 305.6, 310 - 316.4 | 1.5, 2.5 | `pk_mem_ege_clock_shelf` | slice: one shelf as each one-way ledge |
| the great movement of the tower clock grandfather kept mending, in dark gold | 305 - 311.8 | 0 | `pk_mem_clock_movement`, `pk_prop_gear_platform` | piece: at 6.8 m behind the turning wheel |
| the long bench under the shelves: clocks waiting to be mended, a lamp, a jar of springs | 306 - 320 | 1 | `pk_mem_ege_workbench` | tile |
| the tall clocks' pendulums hanging in a row under the work lamps, still | 317 - 323.8 | 1 | `pk_mem_ege_longcase` | piece: taller copies |
| the workshop's loft or a shelf in dark gold | 324 - 345 | 3 | `pk_mem_floor` | tile |
| the loft's shelves: the clocks he finished, each stopped at its own hour | 324 - 345 | 1 | `pk_mem_ege_clock_shelf` | tile |
| tall clock cases standing in a row under the loft, their doors open | 326 - 338 | 1 | `pk_mem_ege_longcase` | piece |
| the workshop's door back to the street | 343.3 - 344.7 | 3 | `sat_workshop_door` | existing: the workshop door already shipped (a Tripo base, ingested) |

### II Kapadokya

| needs | x | storey | pieces | how |
|---|---|---|---|---|
| a cave house's carved front in the tuff: doors, windows, pigeon holes | 4.45 - 9.55, 28.05 - 32.55, 51.65 - 61.95, 74.25 - 79.75 | 1.5 | `pk_kap_cave_front_a`, `pk_kap_cave_front_b` | piece |
| a balcony carved in the tuff of a cave house, its brackets cut from the rock | 5.4 - 8.6, 27 - 30.4, 31.8 - 35, 36.2 - 41, 52.6 - 55.4, 58 - 61, 75.2 - 78.8, 85.6 - 90.4, 112.6 - 114.8, 168.8 - 171.2, 172.6 - 175.2 | 1.5, 2, 3 | `pk_kap_balcony` | piece |
| a tunnel through the tuff: its mouth and the rock above | 10 - 16.8 | 1 | `pk_kap_tunnel` | piece |
| steps cut in the tuff up the cliff (the ramp pk_kap_ramp_4m is 0.6 m) | 19.4 - 23.8 | 1.5 | `pk_kap_rock_steps` | piece |
| a terrace cut in the tuff with its edge | 23.8 - 28 | 1.5 | `pk_kap_rock_steps` | piece: its terrace |
| a cave dwelling's rolling stone door and the rock face over it | 63.2 - 66.4 | 1 | `pk_kap_door_rock`, `pk_prop_plate_door` | piece |
| the gully's floor: tuff boulders and the warm vents | 85 - 112 | 1 | `pk_kap_gully_floor` | tile |
| the gully's far wall: tuff with carved windows and dovecotes | 85 - 112 | 1.5 | `pk_kap_tuff_cliff` | tile |
| a fairy chimney: its tuff column and its cap | 88.4 - 91.9, 94.1 - 97.3, 100.7 - 103.9, 108.3 - 111.7 | 2 | `pk_kap_fairy_chimney` | piece |
| the rock-cut church: its nave's vault and the rock over its doors | 130.7 - 147.9 | 1 | `pk_kap_church_bay` | slice |
| the rock-cut church's west door: the rock over the gate | 130.7 - 132 | 1 | `pk_kap_church_bay` | slice |
| the rock-cut church's back wall: carved arches, the old frescoes | 131.7 - 146.9 | 1 | `pk_kap_church_bay` | tile |
| the rock-cut church's east door: the rock over the gate | 146.6 - 147.9 | 1 | `pk_kap_church_bay` | slice |
| the underground passage: carved walls, niches, a millstone door rolled aside | 151.1 - 167.1 | 0 | `pk_kap_passage` | tile |
| the rock under the passage: its floor and the ground below | 151.1 - 167.1 | 0 | `pk_kap_tuff_cliff` | tile |
| the tuff over the old shaft and the passage, cut open | 153.8 - 159 | 1 | `pk_kap_tuff_cliff`, `pk_kap_cracked_slab` | slice: the breakable names pk_kap_cracked_slab |
| the rock across the way: a tuff citadel too high to climb | 158.7 - 163.3 | 2 | `pk_kap_fairy_chimney` | piece: scaled to 12.4 m |
| the citadel's foot over the low passage | 159.4 - 162.6 | 0 | `pk_kap_tuff_cliff` | slice |
| a hot vent in the passage's floor (a hazard) | 160 - 161.2 | 0 | `pk_kap_gully_floor` | slice: its grate |
| the chimney's hollow inside: carved steps and pigeon holes | 168 - 177 | 3 | `pk_kap_tuff_cliff` | tile |
| the chimney's cap: a dovecote's floor and its parapet at the top | 172.2 - 177 | 3 | `pk_kap_fairy_chimney` | slice: its cap |
| the tallest fairy chimney: its tuff column | 176.8 - 178.2 | 3 | `pk_kap_fairy_chimney` | slice |
| Hidir's balloon room in memory, in dark gold: the envelope's ribs and patches, sewing tables, the burner's clockwork | 294 - 360 | 0 | `pk_mem_clockwork_wall` | tile |
| the room's beams with the balloon's envelope hanging from them | 299 - 355 | 0 | `pk_mem_beams`, `pk_mem_kap_envelope` | tile |
| the balloon room's end wall | 299 - 300, 354 - 355 | 0 | `pk_mem_clockwork_wall` | slice |
| the balloon room's floor boards | 300 - 354 | 1 | `pk_mem_floor` | tile |
| the balloon room's floor or gallery in dark gold | 300 - 321, 330 - 339.8 | 2, 3 | `pk_mem_floor` | tile |
| the balloon room's door back to the valley | 300.2 - 301.6 | 3 | `pk_mem_door` | piece |
| the sewing tables with the nineteen patches | 308 - 322 | 1 | `pk_mem_kap_sewing_table` | tile |
| the balloon room's partition over the plate door | 309.25 - 309.95 | 1 | `pk_mem_clockwork_wall` | slice |
| the balloon's envelope hanging from the beams, its ribs and its patches | 322 - 334 | 0 | `pk_mem_kap_envelope` | piece |
| the shaft of warm air over the burner: its brass ribs, the rising baskets on their ropes | 325.8 - 330.2 | 1 | `pk_mem_kap_basket`, `pk_mem_kap_envelope` | piece: small baskets on ropes; the warm air is the shell's |
| the balloon's burner and its fuel cans, in dark gold | 326 - 330 | 1 | `pk_mem_kap_burner` | piece |
| the burner's and the basket's clockwork on the wall: gear trains, a pressure dial | 338.1 - 343.9, 345.2 - 348.8 | 0 | `pk_mem_clock_movement` | piece |
| the balloon's spare baskets stacked by the wall, their ropes coiled | 345.5 - 352.5 | 1 | `pk_mem_kap_basket` | piece |

### III Kyoto

| needs | x | storey | pieces | how |
|---|---|---|---|---|
| a temple hall's wooden front: lattice doors, eaves | 4.65 - 9.75, 20.05 - 24.55, 69.45 - 79.95, 92.65 - 97.95 | 1.5 | `pk_jpn_hall_front` | piece |
| a wooden veranda (engawa) of the temple with its posts | 5.6 - 8.8, 19 - 22.4, 23.8 - 27, 28.2 - 31.4, 41 - 46, 59.6 - 61.8, 70.4 - 73.2, 76 - 79, 93.6 - 97, 168.6 - 171.2, 172.6 - 175.2 | 1.5, 2, 3 | `pk_jpn_veranda` | piece |
| a stone stair up the hill (the low stair pk_jpn_stairs_low is 0.6 m) | 11.4 - 15.8 | 1.5 | `pk_jpn_stone_steps` | piece |
| a stone terrace with its retaining wall | 15.8 - 20 | 1.5 | `pk_jpn_stone_steps` | piece: its terrace |
| the temple pond's water and its stone banks | 33 - 59 | 1 | `pk_jpn_pond_bank` | tile: the water is a surface |
| the pond's far bank: a stone wall, a lower walkway, maples | 33 - 59 | 1.5 | `pk_jpn_pond_bank` | tile: the PC's maples in front |
| a temple roof over the pond: its tiles, its eaves, the hall under it | 33.5 - 37.7, 39.9 - 43.7, 47.1 - 50.9, 55.7 - 59.1 | 2 | `pk_jpn_temple_roof` | piece |
| the temple's sliding gate and the wall over it | 81.2 - 84.4 | 1 | `pk_jpn_gate_wall`, `pk_prop_plate_door` | piece |
| the ground the cellar is cut into: its walls and floor in section | 115.7 - 121.5 | 0 | `pk_jpn_pond_bank` | slice |
| the court's paving over the cellar, cracked | 115.9 - 121.3 | 1 | `pk_jpn_cracked_slab` | piece: named by the breakable |
| the storehouse's cellar under the court: its walls, shelves and jars | 116.3 - 120.9 | 0 | `pk_jpn_cellar` | piece |
| the bell court's great roof and the walls over its gates | 122.7 - 139.9 | 1 | `pk_jpn_bellcourt_bay` | slice |
| the bell court's west gate: the wall over it | 122.7 - 124 | 1 | `pk_jpn_bellcourt_bay` | slice |
| the bell court's back wall: the bell tower's frame behind it | 123.7 - 138.9 | 1 | `pk_jpn_bellcourt_bay` | tile |
| the bell court's east gate: the wall over it | 138.6 - 139.9 | 1 | `pk_jpn_bellcourt_bay` | slice |
| the corridor of vermilion gates: the gates and the ridge over them (pk_jpn_torii_corridor stands behind) | 141 - 151 | 1 | `pk_jpn_vermilion_gate` | piece: copies one behind another |
| a long roofed gallery along the cliff: its posts, eaves and roof | 155 - 166 | 1 | `pk_jpn_roofed_gallery`, `pk_jpn_gong` | tile: the gong hangs under its roof |
| the gate of the bell's echo: bronze leaves that open to Yanki Kesmesi | 164.9 - 165.9 | 1 | `pk_jpn_echo_gate` | piece |
| the pagoda's inner stair and its beams | 168 - 177 | 3 | `pk_jpn_pagoda_inside` | tile |
| the pagoda's top floor and its railing under the finial | 172.2 - 177 | 3 | `pk_jpn_pagoda` | slice |
| the pagoda: its five roofs and its walls | 176.8 - 178.2 | 3 | `pk_jpn_pagoda` | piece |
| Shokei's bell room in memory, in dark gold: the great bell's frame, its clockwork striker, ropes and beams | 294 - 366 | 0 | `pk_mem_clockwork_wall` | tile |
| the bell room's beams | 299 - 361 | 0 | `pk_mem_beams` | tile |
| the bell room's end wall | 299 - 300, 360 - 361 | 0 | `pk_mem_clockwork_wall` | slice |
| the bell room's floor boards | 300 - 322, 334 - 360 | 1 | `pk_mem_floor` | tile |
| a bronze bell hanging from the beams on its rope | 304.6 - 307.4, 311.6 - 313.6, 344.4 - 347.6, 350.8 - 353.2 | 0 | `pk_mem_jpn_bell` | piece |
| the bell room's partition over the plate door | 309.25 - 309.95 | 1 | `pk_mem_clockwork_wall` | slice |
| the striker's clockwork on the wall: gear trains, the escapement that runs five minutes fast | 317 - 323 | 0 | `pk_mem_clock_movement` | piece |
| the bell room's floor or gallery in dark gold | 321.6 - 324, 332.4 - 336.4, 343.8 - 360 | 1.5, 2 | `pk_mem_floor` | tile |
| the great bell's pit: its stone walls and the dark below | 322 - 334 | 1 | `pk_jpn_pond_bank` | tile |
| the early bronze bell in its frame, its clockwork striker five minutes fast | 325 - 331 | 0 | `pk_mem_jpn_great_bell` | piece |
| the bell room's door back to the temple | 334.1 - 335.5 | 3 | `pk_mem_door` | piece |
| the bell room's beams and frames over the guardian's gates | 340.3 - 340.9, 355.7 - 356.3 | 1 | `pk_mem_beams` | slice |

### IV Prag

| needs | x | storey | pieces | how |
|---|---|---|---|---|
| the old town's paving and its kerb | 0 - 14.4, 23 - 52, 68.4 - 74.4, 76 - 82 | 1 | `pk_prg_paving` | tile |
| an old town house front: its painted wall, windows, eaves | 0.05 - 6.15, 24.25 - 33.75, 76.25 - 81.95, 136.25 - 149.75 | 1.5 | `pk_prg_house_a`, `pk_prg_house_b` | piece |
| the passage under an old house: its vault and the house above | 6.2 - 10 | 1 | `pk_prg_house_b` | piece: its arched passage |
| the river and the mill-race: their water and stone banks | 14.4 - 23, 82 - 118 | 1 | `pk_prg_stone_wall` | tile: the water is a surface |
| the old mill over the race: its wall and roof | 15 - 22.4 | 1 | `pk_prg_mill` | piece |
| the mill's water wheel by the race | 16.2 - 21 | 0 | `pk_prg_mill` | piece: its wheel |
| the clock's top: the bell chamber's floor under the dial's crown | 35.6 - 39.2 | 3 | `pk_prg_clock_tower` | slice |
| the Old Town Hall's clock tower with the astronomical clock: dial, calendar, the figures' windows | 37 - 47 | 1 | `pk_prg_clock_tower` | piece |
| the astronomical dial: its rings, the zodiac, the sun and moon hands | 37.7 - 43.1 | 0 | `pk_prg_astro_dial` | piece |
| the calendar dial under the clock | 38.8 - 42 | 0 | `pk_prg_astro_dial` | piece: a smaller copy |
| the clock tower's gallery: its balustrade and brackets | 43.2 - 51 | 2 | `pk_prg_clock_tower` | slice: its carved gallery |
| the Old Town Hall's wing: its gothic front, the oriel, the roof walk | 52 - 58 | 1, 2 | `pk_prg_house_a` | piece |
| a house of the old town: its front and its tiled roof | 58 - 68.4 | 2 | `pk_prg_house_a`, `pk_prg_house_b` | piece |
| a stone gallery with its balustrade and brackets | 68.4 - 70 | 1.5 | `pk_prg_clock_tower` | slice: the gallery cut from the tower |
| the stone bridge's deck: its paving and parapet | 82 - 100.4, 106 - 118 | 1 | `pk_prg_paving`, `pk_prg_stone_wall` | tile: the parapet is a low copy of the wall |
| a statue of the bridge on its plinth | 84.4 - 85.6, 90.2 - 91.8, 96.4 - 97.6, 110.2 - 111.8 | 1, 2 | `pk_prg_statue` | piece |
| a pier of the bridge with its cutwater | 86 - 89, 109 - 112 | 1 | `pk_prg_bridge_pier` | piece |
| the fallen arch's stones in the river | 100.4 - 106 | 1 | `pk_prg_bridge_pier` | piece: a lower copy on its side |
| the Lesser Town bridge tower: its gate and its roof | 114 - 118 | 1 | `pk_prg_bridge_tower` | piece |
| the castle alley's stone steps and the houses beside them | 136 - 152 | 1 | `pk_prg_house_b`, `pk_prg_paving` | piece: copies stepping up |
| the castle's hour gate: oak leaves bound in iron and a clockwork lock that turns only for 05:17 Agir Cekim | 150.7 - 151.7 | 2 | `pk_prg_hour_gate` | piece |
| the castle's court: its paving over the old walls | 152 - 178 | 1 | `pk_prg_paving`, `pk_prg_stone_wall` | tile |
| the castle's clock hall: its vault | 153 - 170.4 | 1 | `pk_prg_castle_bay` | slice |
| the castle clock hall's doors: the walls over its gates | 153.7 - 154.3, 169.1 - 169.7 | 1 | `pk_prg_castle_bay` | slice |
| the castle's clock hall: its back wall with the great wheels behind | 154 - 169.4 | 1 | `pk_prg_castle_bay`, `pk_prop_gear_platform` | tile: the great wheels behind |
| a great wheel of the clockwork | 155.4 - 166.8, 170.5 - 176.7 | 0 | `pk_prop_gear_platform` | piece: scaled to 4.8 - 6.2 m, standing |
| the castle clock tower: its inner wall and the clock's works | 170 - 178 | 1 | `pk_prg_castle_bay` | tile |
| the castle clock tower's belfry floor and its parapet | 175 - 178 | 3 | `pk_prg_castle_bay` | slice |
| the castle clock tower: its shaft and its clock face | 177.8 - 179.2 | 1 | `pk_prg_castle_bay`, `pk_prg_astro_dial` | slice |
| the clockmaker's works in memory, in dark gold: the going train, the escapement, the dial's back | 294 - 366 | 0 | `pk_mem_clockwork_wall`, `pk_mem_prg_escapement`, `pk_mem_clock_movement`, `pk_prop_gear_platform` | tile |
| the works' beams and the dial's frame overhead | 299 - 361 | 0 | `pk_mem_beams` | tile |
| the works' end wall | 299 - 300, 360 - 361 | 0 | `pk_mem_clockwork_wall` | slice |
| a floor of the works in dark gold: plates of brass on iron frames | 300 - 333.4, 342.4 - 348.8, 356.8 - 360 | 1.5, 2, 3 | `pk_mem_plate_floor` | tile |
| the works' floor: iron plates over the clock's foundation | 300 - 360 | 1 | `pk_mem_plate_floor` | tile |
| the dial room's door into the works | 309.25 - 309.95 | 1 | `pk_mem_clockwork_wall` | slice |
| the clockmaker's door back to the street | 317.3 - 318.7 | 3 | `pk_mem_door` | piece |

### V Kuzey

| needs | x | storey | pieces | how |
|---|---|---|---|---|
| the quay's stones under snow | 0 - 10, 44 - 52.4, 53.8 - 54.8, 111.4 - 125.4, 143 - 151.6 | 1 | `pk_kzy_quay` | tile |
| a harbour house: a timber front under snow, small windows, a lamp | 0.25 - 9.55, 113.65 - 125.15 | 1.5 | `pk_kzy_harbour_house` | piece |
| the harbour ice: a floe, its snow and its broken edge | 10 - 14, 16.4 - 21.4, 25 - 33.6, 36.6 - 44, 54.8 - 60.2 | 1 | `pk_kzy_ice_floe` | piece |
| a lead of open black water between the floes | 14 - 16.4, 21.4 - 25, 33.6 - 36.6, 73 - 77.6, 95 - 105 | 1 | - | surface: water: a surface, not an object (no call) |
| an ice-fishing hole and the fisherman's lantern beside it | 28.4 - 29.6 | 1 | `pk_kzy_ice_floe`, `pk_prop_ground_lamp` | slice: the lantern is the ground lamp |
| a ship's deck under snow: planks, rails, hatches, the capstan | 60.1 - 73.1, 77.5 - 95.1, 104.9 - 113.2 | 1.5, 2 | `pk_kzy_ship_hull` | piece: its decks |
| a ship's hull held in the ice: its planks, frost and the ice heaped against it | 60.2 - 73, 77.6 - 95, 105 - 111.4 | 1 | `pk_kzy_ship_hull` | piece |
| a mast with its yards and frozen rigging | 63.6 - 66.8, 84.6 - 88.6, 93.85 - 94.15, 106.25 - 106.55 | 3 | `pk_kzy_mast` | piece |
| the frozen harbour beyond: ships held in the ice farther out, pressure ridges | 72.8 - 77.8, 94.6 - 105.4 | 1 | `pk_kzy_ship_hull`, `pk_kzy_ice_floe` | piece: far copies |
| a line strung between two masts with its lanterns | 94 - 106.4 | 1 | `pk_kzy_mast`, `pk_prop_pogo_bulb` | slice: a rope cut from the rigging; the lanterns are pogo bulbs |
| the ice and the water the sunken boat lies in, in section | 142.8 - 148.8 | 0 | `pk_kzy_ice_floe` | slice: the water is a surface |
| the sunken boat under the ice: its hull in section, its hold | 143.4 - 148.2 | 0 | `pk_kzy_sunken_boat` | piece |
| the point's cliff face under snow | 148.4 - 151.6 | 1 | `pk_kzy_cliff` | tile |
| a ledge of the cliff under snow | 149.6 - 151.6 | 2 | `pk_kzy_cliff` | slice |
| the cleft the hoist runs in: its rock walls, the hoist's timber frame, ropes and pulley | 151.6 - 153.6 | 1 | `pk_kzy_cliff`, `pk_kzy_hoist` | piece |
| the point's cliff and the lighthouse on it: rock under snow, the tower's stone | 153.6 - 172.6, 176.8 - 178 | 3 | `pk_kzy_cliff`, `pk_kzy_lighthouse` | tile |
| the keepers' gate in the lighthouse wall: an iron door with a sun on its lock that opens only to Gundondu Muhru | 153.9 - 154.9 | 2 | `pk_kzy_keepers_gate` | piece |
| the walk's gate piers: the walls over the arena's gates | 156.1 - 156.7, 171.5 - 172.1 | 1 | `pk_kzy_cliff` | slice |
| the lighthouse's walk: the lantern's base and the iron railing | 156.4 - 171.8 | 1 | `pk_kzy_lighthouse` | slice: the PC's railing pk_kzy_railing along it |
| the lightkeepers' cottage on the point: stone walls, a snowed roof, one window | 158.4 - 164.4 | 1 | `pk_kzy_cottage` | piece |
| the lighthouse: its lantern room, the great lens behind the glass, the dome | 171.8 - 178 | 1 | `pk_kzy_lighthouse` | piece |
| the lighthouse's lantern room floor round the great lamp | 172.6 - 176.8 | 3 | `pk_kzy_lighthouse` | slice |
| Signe's lens room forty years ago, in dark gold: the great lens in its brass rings, the clockwork that turns it, the weight's chain | 294 - 366 | 0 | `pk_mem_clockwork_wall`, `pk_mem_kzy_lens`, `pk_mem_clock_movement` | tile |
| the lens room's iron roof and the lantern's floor overhead | 299 - 361 | 0 | `pk_mem_beams` | tile |
| the lens room's end wall | 299 - 300, 360 - 361 | 0 | `pk_mem_clockwork_wall` | slice |
| a gallery of the lens room in dark gold: brass plates on iron | 300 - 350, 352 - 360 | 1, 1.5, 2, 3 | `pk_mem_plate_floor` | tile |
| the lens room's door back to the harbour | 303.3 - 304.7 | 3 | `pk_mem_door` | piece |
| the oil store's door | 309.25 - 309.95 | 1 | `pk_mem_clockwork_wall` | slice: the wall over the plate door |

## 15. Prompts, settings, Gate 0

- **Style:** the kit rounds' wording that worked ("Realistic proportions, naturalistic, weathered and lived-in, <the place>, muted <its> colours, realistic PBR materials, cinematic game asset, neutral even lighting, a single object on a plain background"), one clause per country, one for the memory dungeons, one for the shared props, one for the guardians (`style_clauses`). Each prompt states the real size, the view ("seen straight from the front", "from the side"), what must stay empty, and "both ends cut clean" for a piece that tiles.
- **Checked:** every prompt and negative against the PC's own `prompt_rules.py` banned list (names of the game, the owner, the towns, the characters, studios; "diorama", "storybook" and the like only in negatives) and a list of our own (towns, chapter names, real works, saints, brands); no line breaks; every prompt within the OpenAPI's 1024 characters (longest 768) and every negative within its 255 (longest 255), so either channel takes them unchanged.
- **Settings** (`settings_common`): HD family, v3.1 or the newest HD version listed (recorded), texture and PBR on, texture quality standard (2K: about 340 px/m on a 6 m piece against the screen's 110 - 125 px/m at 19 m), delight on, quad off; the face limit per piece.
- **Gate 0:** From the server preview, one retry (never more than one per piece, at most the round's retries) if: it is not one object; it has a base plate or ground slab beyond its own foot that cannot be cut off; it is a toy or a cartoon; it carries lettering, a cross, a crescent or a star (the keepers' gate's sun excepted); a front or wall piece came back as a whole free-standing building seen from a corner; an opening asked to be empty came back filled (a door, a leaf, a pane); a balcony or veranda came back with a railing along its long front edge; a guardian's arms are fused to its body so the parts splitter cannot cut them. Not a reason to retry, only to note: clock hands on a dial (cut by code), a white pane in a window (deleted by code), a size off by less than a third (the fit scales it).

## 16. What is weak

- **The finish.** The kit and these prompts are naturalistic; the hero buildings, the townspeople and the four creatures were made with a painted (gouache) finish. Round A's pilot gate shows the two side by side before the money is spent; the director chooses, the owner is asked only if it is a matter of taste.
- **Moving pieces wait on the view.** The clock's figures, the pendulum's bob, the swinging bell, the lens, the weight, the hoist's crate, the three gates by ability and the gong are generated in C - E but show only once a platform, door or button can name its piece (section 13); until then the gear, the iron leaf and nothing stand in.
- **Tiles repeat.** The dungeons' clockwork wall covers 60 - 77 m x 27 m per dungeon from one 6 m piece: mirrored and turned copies, the dark gold haze and the hero pieces in front hide it; if a still shows the repeat, one more variant is one call.
- **Scale is never trusted.** The generator does not keep real sizes (the hero buildings' doors came back 0.9 - 1.45 m); each piece is scaled at ingest from the measure named in its fit, and doors are checked at 2.0 m in the stills.
- **Water is read as a surface, not an object** (like the sky); if the director reads §54 otherwise, four water pieces (one a country) are a small round of their own.
- **The ground of the five chapters is unknown** until check 1 (round Z).
- **Nothing here was seen.** The prompts are written from what worked before; Gate 0 and the pilot gate are where a piece is judged.
