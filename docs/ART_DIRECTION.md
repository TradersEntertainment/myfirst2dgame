# GÜNDÖNDÜ / SUNTURN — Art Direction: "Suskun dünya, konuşan ışık"

Rewritten 2026-11-27 from the director's brief (`docs/design/DIRECTION_V2.md` §4, binding) by the
art-direction pass. It replaces every earlier version of this file. The mechanic it dresses is
`docs/design/MECHANIC.md` (binding); the puzzles are `docs/design/CHAPTERS_V2.md`. Where a number
here touches the engine contract, `docs/TECH_SPEC.md` §6–§8 carries it too.

## Sahip için özet

Aradığımız resim şu: şafaktan önce, dar bir sokakta, kireç badanalı bir duvara vuran tek bir
fener ışığı. Dünya kısık sesle konuşur: toprak, kül, kemik, zeytin, pas. Renk yalnızca ışığa
aittir: büyük saatlerin göğüne, ateşe ve Işığın Saati'ne. İnsanlar gerçek boyda ve kadrajda
küçüktür; duygu yüzde değil, duruştadır. Her şey uzun zaman kullanılmıştır: taş basamak ayakla
oyulmuş, pirinç tokmak elle parlamış, kapının boyası rüzgârla soyulmuştur. Kamera bir sinema
kamerasıdır, masadaki bir maket değil: uzak katmanlar havayla yumuşar, oyun düzlemi ve hemen
arkası nettir.

Bu belgede her kural bir karede ölçülebilir:
- **Renk tavanı:** dünyanın yüzey renkleri OKLCh doygunluğu 0,065'i geçmez; kültürel vurgular
  (kilim, çini, tabela) 0,11'e kadar çıkar ve kadrajın %5'inden fazlasını kaplamaz. Lale'nin kök
  boya kırmızısı atkısı (`#922B2F`) oyunda bu sınırı aşan tek yüzeydir.
- **Oran:** yetişkinler yedi buçuk baş boyundadır; Lale 1,66 m'dir ve kadraj yüksekliğinin
  %18'ini tutar. Kapılar 2,0–2,1 m, taş duvarlar 50–70 cm kalınlıktadır.
- **Kamera:** oyun düzleminden 21 m geride, 24,7° düşey açı (Super 35'te 32 mm'lik bir objektife
  denk), f/1,4 ve 64 mm sanal sensör. Oyun düzleminin 8 m arkasına kadar bulanıklık 2 pikseli
  geçmez: maket görüntüsü yok.
- **Gece:** karanlık ama okunur. Ay ışığındaki duvar görüntüde 0,22–0,32 parlaklıkta, karanın en
  koyu %5'i 0,06'nın altına düşmez.
- **Yedi bölümün renk dizileri**, gecenin ve gündüzün ışık değerleri, Işığın Saati'nin gece ve
  gündüz nasıl göründüğü ve **on anahtar kare** aşağıdadır.

Işıkta ve kadrajda kimden öğrendiğimiz de yazılı (kopyalamak için değil): Ara Güler'in Anadolu ve
İstanbul sokakları, Hammershøi'nin sessiz odaları, Georges de La Tour'un tek mumla aydınlanan yüzleri,
Nuri Bilge Ceylan'ın *Bir Zamanlar Anadolu'da*'sındaki gece. Her bölümün de kendi görsel fikri var (§1.1).

Yeni görünüm tek bir kareyle sınanacak: *Saatli, 05:17, dedenin feneri* —
`docs/design/LOOK_FRAME_BRIEF.md` (değerlendirilen kare, iki saati aynı resimde gösteren B karesidir).

---

## 1. The picture we are chasing

A street before dawn in a small Aegean town. Lime-washed walls gone blue in the last of the night,
cobbles polished by a century of feet, a cat asleep on a pot. Over a workshop door one candle
lantern is still burning, and its honey light lies on the wall like something that was left there
on purpose. A woman in a dark wool coat stands in front of it with her bag still on her shoulder
and her hands in her pockets, looking up at the window above it. Nothing in the frame is cute,
nothing is shiny, nothing is new; everything is made with care and has been used for a long time.
Most of the picture is quiet: earth, ash, bone, olive, rust, and air you can see. The light is the
only thing that raises its voice. The picture should read as a painting at thumbnail size, as a
lived-in place at full size, and as a story to anyone who stops and looks (a black-bordered notice
pinned to the door; folding chairs from the condolence visits stacked against the wall; cigarette
ends in the gutter). The reference register is the still frame of a patient film and the plate of a
good illustrated novel for adults — never a toy box, never a fantasy game.

### 1.1 What it is: references for light and composition, and one idea per chapter
We learn light and composition from these, and copy nothing from them — no scene, no figure, no frame:
- **Ara Güler's photographs of Anatolian and Istanbul streets (1950s–70s):** period and wear; people small
  in a big, worn place; weather in the air; the dignity of ordinary work.
- **Vilhelm Hammershøi's interiors:** rooms that hold their breath; one window as the key; grey, bone and
  black with almost no colour; doors half open onto other rooms. Our interiors (the workshop, the hall in X,
  Signe's cabin) start here.
- **Georges de La Tour's candle paintings:** one small flame as the only key, a face and two hands lit from
  it, everything else falling into warm dark. The pool of a lantern at night starts here.
- **Nuri Bilge Ceylan, *Bir Zamanlar Anadolu'da* (2011):** Anatolian night under a few lights, faces lit by
  a single oil lamp, wind in dark grass. For its light only: never its scenes (a young woman bringing tea by
  a lamp is close to ours, and we do not stage it).

Each chapter is built around one visual idea of its own, in shape before colour:
- **Saatli (P, F):** the verticals of minaret, cypress and tower against long horizontal lime walls; one
  warm point in a blue field. By day in F the same verticals throw shadows, and the square's circle (plane
  tree, ring bench, mosaic) holds the centre.
- **Kapadokya:** soft cones of tuff in rows into the mist; the launch field the one hard horizontal; the
  balloon a vertical that grows out of it.
- **Nil:** horizontal bands — field, channel, dyke, river, far bank — cut by the shaduf's diagonal and the
  palms' verticals; shadows pooled under things.
- **Prag:** four identical narrow façades in a row, the repetition broken only by light; the iron lines of
  brackets and the basket line drawn across them.
- **Japonya:** steep triangles of roofs and cedars in falling snow; the circle of the round window; the long
  horizontal of the incense tray.
- **Kuzey:** the ribs of cod racks against snow; the white vertical of the tower; the beam the only moving
  line.

### What it is NOT (the traps, and how to recognise each in a frame)

| Trap | How it shows in a frame | The fix |
|---|---|---|
| **Toy** | big heads, short limbs, rounded everything, thick bevels, plastic gloss, dot eyes, a world that looks small enough to pick up | §2 proportions; roughness floor (§3); the camera of §6 |
| **Twee** | pastel candy colours, everything decorated, flowers everywhere, smiles, bouncing, "cozy" as the goal | the chroma ceiling (§4); restraint; detail gathers only where life is (§7) |
| **"Stylised game asset"** | sculpted-in noise on every surface, uniform hand-painted gradients, rim-lit hero props, ornament without function, fantasy trim | real objects drawn from their real craft (§3); wear has a cause |
| **Desaturated-and-dull** | grey, flat, low contrast, no key light, mud | colour is *moved into the light*, not removed: a strong key, coloured shadow, saturated skies at the great hours (§4–§5) |
| **Grimdark** | crushed blacks, rot, ruin, gloom for its own sake, sickly green grade | grief is quiet, not ugly: the town is cared for; night is dark *and* legible (§5.4) |
| **Photo-scan collage** | mismatched texel density, baked-in sunlight in base colours, photographic clutter, every surface equally detailed | simplified surfaces, one texel density per layer, delit textures, designed silhouettes (§3, §11) |
| **Miniature / tilt-shift** | blur that starts a few metres behind the character; a blurred band at top and bottom; high camera looking down on small saturated objects | §6.2: near layer ≤ 2 px blur; the camera is at human height and far away |

---

## 2. Proportion (with numbers)

Stylisation comes from restraint, never from anatomy. Nothing is exaggerated in size; where a
readable detail needs help at game distance (a clock hand, a cat's ear, a shutter), it may be
thickened or enlarged by **at most 10 %**.

### 2.1 People
- Adults are **7.5 heads** tall (older people 7–7.25, from a slight stoop, not a bigger head). Head
  height = body height / 7.5 (Lale: 1.66 / 7.5 = 0.22 m). An adult head is never more than 1/7
  of the body.
- **Lale: 1.66 m.** (If `docs/CHARACTERS.md` fixes another height, follow it within 1.60–1.72 m and
  move the camera distance of §6.1 by the same ratio so that she stays at 18 % of the frame.)
  Other adults 1.55–1.80 m. Children (the grandson in IV, children in F): real child proportions,
  5–6 heads.
- Hand length ≈ 0.75 × head height (Lale 0.17 m); foot ≈ 1.1 × head height. Eyes sit at half the
  head's height; eye width ≈ 1/5 of head width; **no enlarged eyes, ever**.
- Shoulder width ≈ 2 head heights (women) to 2.3 (men). Necks are real necks.

### 2.2 Animals
Animals are the species, at the species' size and gait, with one individual trait each.
- **Lokum**: an Anatolian spur-thighed tortoise (*Testudo graeca*). Carapace length **0.38 m**
  (`GAME_BIBLE.md`; old and unusually large for his kind — this is the one stylisation and it is
  deliberate), carapace height 0.17 m (≈ 45 % of length), head 0.05 m wide. Scutes worn smooth on
  top with the growth rings still visible at the margins; the rear marginal scute on the left
  chipped by a cart wheel long ago and healed rough. His **brass candle lantern**: 0.08 × 0.08 m,
  0.16 m to the top of its ring, four glass panes, on a leather harness (2 cm straps) padded with
  felt where it rests on the shell. Old wax drips on the felt pads only — never on the animal: the
  pads show the care.
- Cats: body 0.45–0.50 m without tail, 0.25 m at the shoulder; real cat heads (small). Dogs,
  donkeys, the rooster, pigeons, cattle egrets, the hedgehog: field-guide proportions. No animal is
  dressed or posed for the camera.

### 2.3 Architecture and furniture (real dimensions; wear and lean, not toy thickness)

| Element | Dimension |
|---|---|
| house door | 0.90–1.00 × 2.00–2.10 m; workshop and stable doors may be 1.10–1.30 wide; no door under 1.90 m that a person walks through |
| door handle / knocker | 0.95–1.05 m above the threshold |
| ground-floor storey (stone) | 2.4–2.8 m floor to floor; upper storeys 2.8–3.2 m |
| window sill | 0.85–0.95 m above the floor; **sedir windows** (old Anatolian and Aegean upper rooms) 0.35–0.45 m |
| wall thickness | rubble stone 0.50–0.70 m · tuff 0.40–0.80 · mudbrick 0.40–0.60 · brick 0.25–0.40 · timber frame 0.15–0.20 · Japanese timber and paper 0.10–0.15 (screens 0.03) · Norwegian plank cabin 0.15–0.20 |
| stair riser / tread | 0.15–0.19 / ≥ 0.27 m; worn into a dish at the centre |
| eaves overhang | 0.4–0.8 m (Japan 0.9–1.5) |
| table / chair seat / tea-house stool | 0.72–0.76 / 0.45 / 0.28–0.35 m |
| tea glass (ince belli) | 0.10 m tall |
| oil and gas lamps on brackets | as `CHAPTERS_V2.md` (IX lamps 2.2 m; grandfather's lantern flame point 1.7 m) |
| railings, parapets | 0.90–1.05 m |

Everything stands slightly out of true the way old buildings do (walls lean ≤ 1.5°, lintels sag
≤ 2 cm per metre, roof ridges dip). That is age, not wonk: no "chunky", no rubbery bevels.
Bevels are the size real edges are worn to (stone arrises 5–20 mm, timber 2–6 mm, metal ≤ 2 mm).

### 2.4 Minimum readable sizes at the default camera (≈ 117 px per metre at 1080 p)
Hero clock dials ≥ 0.50 m across (≈ 59 px); sun/moon apertures ≥ 0.20 m (≈ 23 px); shutters,
laundry and people's poses are already large. Anything the puzzle reads must be at least
**20 px** on its smallest decisive feature at 1080 p — check in the frame, not in the asset viewer.

---

## 3. Surface and material

### 3.1 General rules
- **Every surface has a history**: wear has a cause (feet, hands, rain, sun, soot, salt, animals)
  and sits where that cause acted. Nothing is uniformly noisy; nothing is uniformly clean.
- **Painterly by simplification**: large, quiet tonal variation (as a matte painter would lay it
  in) carrying crisp small events (a chip, a nail, a mended crack). High-frequency procedural
  noise everywhere is forbidden.
- **Delit**: no baked light, no baked cast shadow, at most 10 % baked occlusion in base colour
  (occlusion lives in the ORM map).
- **Texel density** within a depth layer is consistent: play and near layers ≈ 512–1024 px/m,
  mid ≈ 128–256 px/m, far ≈ 32–64 px/m.
- **Roughness floor 0.30 for dielectrics** except glass, water, glaze, lacquer, ice and wet stone.
  Nothing reads as plastic.
- **Hand-polish rule (how interactables are found, §7.3):** whatever people touch is polished by
  touching it: a brass knob, the worn rim of a well, a door edge, the handle of a pole. On those
  zones roughness drops to 0.25–0.45 against 0.7–0.95 around them, and the base colour lightens or
  darkens with the polish.

### 3.2 Library (base colour as sRGB hex; chroma as OKLCh C; dielectrics unless marked metal)

| Material | Base colour | C | Roughness | Wear and age |
|---|---|---|---|---|
| **Lime-washed stone** (kireç badana) | `#D6D0C3` fresh · `#CFC8B8` aged · older blue-tinged layer `#C9CCC8` · stone beneath `#8E8576` | 0.01–0.03 | 0.85–0.95 | many coats, flaking to older coats and stone at corners and at hand height; stone courses read through the wash (2–5 mm relief); rising damp 0–0.4 m darker, faintly green (C ≤ 0.03); **soot above every lamp and stove pipe** |
| **Rubble stone, andesite, basalt, cobbles** | `#6E6A63` · `#5E5B55` · `#4F4E4A` | ≤ 0.02 | 0.75–0.90; walked tops and treads 0.45–0.60 | cobbles dished and polished on top, dark mortar and weeds in the joints; lichen (C ≤ 0.05) on the shaded side; thresholds hollowed |
| **Tuff** (Kapadokya) | `#C8B3A3` lit stone · `#8A7A72` old · soot `#4C4744` | ≤ 0.04 | 0.85–0.95 | tool marks of the carving, softened by wind; black soot over doors and niches; pigeon-loft white streaks |
| **Mudbrick and plaster** (Nil) | `#998268` · plaster `#D4CBB9` | ≤ 0.05 | 0.90–0.98 | straw in the brick, plaster fallen in patches, hand-smoothed edges, painted door frames faded to ghosts |
| **Grey timber** | weathered silver `#8B857A` · shaded or oiled `#5E5850` | ≤ 0.03 | 0.75–0.90 | checks along the grain, raised grain, old paint (Aegean blue `#5D7A8A`, sage) surviving only in cracks; iron nails bleeding rust streaks |
| **Hammered copper** (metal) | worn bright `#B27B5E` · tinned inside `#C8C4BC` · verdigris (dielectric) `#6F8C80` | metal ≤ 0.10, patina ≤ 0.05 | 0.35–0.55, hammer dimples in the normal map | dents, re-tinning seams, verdigris in recesses, soot on the bottom of anything that has met fire |
| **Brass** (metal) | aged `#B39858` · polished by hands `#CDB47A` · tarnish `#6E6142` | ≤ 0.10 | polished 0.25–0.35, tarnished 0.55–0.70 | polished only where touched; engraved lines dark with old polish; never uniformly golden |
| **Iron** (wrought, cast, painted) | `#4A4744` · black paint `#2E2D2C` · rust `#7A5240` | ≤ 0.06 | 0.60–0.85 | rust at joints and fixings and in drip streaks on the wall below; hammer marks on wrought work; paint worn off at the touched places |
| **Wool, felt, kilim** | undyed oat `#CFC4AE` · black-brown `#4A423A` · natural dyes: indigo `#3E4C63`, weld `#B49A55`, walnut `#5B4A3C`, **faded** madder `#A77A6F` | wool ≤ 0.04, dyes ≤ 0.11 | 0.90–1.0 | trodden paths across rugs, fringes knotted and broken, darns in a different yarn; madder in rugs is always faded or light (L ≥ 0.55) so it never meets Lale's scarf (§4.4) |
| **Linen, cotton** | unbleached `#D3CBBB` · indigo-dyed `#3E4A5C` | ≤ 0.04 | 0.85–0.95 | creases from wear, sun-fade on shoulders and folds |
| **Terracotta** | `#A3735C` → sun-faded `#B98A72` | ≤ 0.065 | 0.85–0.95 | white salt bloom, moss on the shaded side, chips, pots mended with wire; **glaze** (sırlı) 0.15–0.30 roughness, glaze colours are accents (≤ 0.11) |
| **Glass** | old glass `#DDE5DE` (faint green), seeds and waves in the normal map | ≤ 0.02 | 0.05–0.10; grime in the corners 0.5 | lamp chimneys sooted at the top inside; flame glass takes the hour band as a material parameter (§9) |
| **Water** | no painted blue: colour from reflection and absorption; fountain `#3A3F33`, sea and river dark teal-grey | — | 0.02–0.08 | moss lines at the water level of basins; wet stone around fountains darker and at roughness 0.2–0.4 |
| **Snow and ice** | snow `#E1E4E6` (never `#FFFFFF`); compacted path `#B9BCBD`; ice `#D5D9DA` | ≤ 0.01 | snow 0.60–0.80, ice 0.05–0.20 | wind-cut crisp drift edges; footpaths trodden grey; blue in the shadows comes from the sky light, not from the albedo |
| **Washi, paper** | `#D9D1BE` | ≤ 0.03 | 0.90 | yellowed, patched with newer squares; backlit paper glows warm through its fibres |
| **Lacquer** (Japan) | aged vermilion `#A86048` · black `#25231F` | ≤ 0.11 (accent) | 0.20–0.35, worn to 0.6 at edges | worn through to black or wood at the edges and where hands rest |
| **Tarred wood** (Kuzey) | `#39332F` | ≤ 0.02 | 0.40–0.70 (tar sheen) | tar drips, salt bloom, rope burns |
| **Skin** | real skin tones, no blush painted on | ≤ 0.08 | 0.45–0.60 | sun-weathered faces and hands on people who work outdoors |

---

## 4. Colour

### 4.1 The ceiling (measured in OKLCh on base-colour maps and swatches)
- **World surfaces (dielectric): C ≤ 0.065** for 98 % of the texels of any base-colour map. This is
  the hushed world: earth, ash, bone, olive, rust.
- **Cultural accents** (a kilim border, a tile, a painted sign or relief, lacquer, a faded cabin):
  **C ≤ 0.11**, each accent ≤ 2 % of the frame area and all accents together ≤ 5 % of any frame.
- **Metals** (base colour = reflectance): aged brass, copper, gilt ≤ 0.10; polished zones are small.
- **Lale's scarf** (`#922B2F`, L 0.45, C 0.14, h 23°) is the only dielectric above C 0.11 in the
  game. Reserved.
- **Value range:** base colours between sRGB 30 and 235 (OKLab L 0.22–0.92); snow and fresh lime
  wash may reach 240 on top faces only. No pure black, no pure white.
- **Where saturation is allowed:** the sky at the great hours (dawn, sunset, blue hour, the
  aurora), fire and its glow, emissive practicals, the hour-light (glass, motes, pool light), and
  light falling on surfaces. A lime-washed wall may turn deep honey under a lantern: that is the
  light's colour, not the wall's.
- **Distances:** any surface colour with C > 0.05 stays ΔE_OK ≥ 0.10 from the scarf and from every
  hour band colour (§9.1). Checked by script on the palette swatches below; recheck when a chapter
  adds an accent.

### 4.2 Final-frame check (on the rendered, tone-mapped frame)
Excluding sky, emitters, flames, hour pools and named accents: by day 95 % of pixels have
C ≤ 0.09; by night, pixels within 3 m of a warm practical may reach C 0.15 (that is the light),
everything else ≤ 0.07.

### 4.3 Palette scripts (surfaces; every swatch inside the ceiling)
Each chapter has a signature craft motif (`DIRECTION_V2.md` §4.6b), a surface palette of six or
seven colours, and the colours of its sky and key at its hour. Swatch chroma was computed
(OKLCh) and checked against §4.1.

| Ch. | Motif | Surface palette (dominant → accent) | Sky and key at the chapter's hour |
|---|---|---|---|
| **P Saatli** 05:17 | Kütahya tile, hand-painted shop signs | lime wash `#D6D0C3` · andesite cobble `#5E5B55` · grey timber `#7B766C` · faded roof tile `#94705F` · sage shutter paint `#6C7563` · **accent** aged Kütahya cobalt-turquoise `#3D6680` | full night (sun ≈ −21°, early October): zenith `#182033` → horizon `#4A4A62` over the sea on the left and over the black ridge of the hills on the right; **no dawn seam**; stars; waning crescent low in the east; sky key `#8FA3C8`; shadow `#20283A` |
| **I Kapadokya** 06:05 | carved tuff, woven colour | tuff `#C8B3A3` · tuff shadow `#8A7A72` · basalt cap and soot `#4C4744` · dry vine and grass `#958865` · walnut wood `#6B5646` · **accents** faded madder kilim `#A77A6F`, kilim indigo `#44506A` | before 05:45 zenith `#3A3F63` → `#9C8BA8`; at 06:05 sun 3–6° `#FFB27A`, horizon `#F0B48E`, shadow `#6C6F98` (lavender) |
| **IV Nil** 12:00 | painted reliefs, reed | limestone `#D4CBB9` · sand and sandstone `#C9B293` · mudbrick `#998268` · palm and olive `#5D6248` · reed `#A39A6E` · **accents** faded Egyptian blue `#4E7480`, faded red ochre `#A3654A` | sun high `#FFF3E2` (the day band; no altitude is asserted — the visit is in November, the page's noon was in June), zenith `#5F86B8` → dusty horizon `#C9D4DE`; short shadow pooled under things `#5D6F8E`; interiors brown-violet dark, paint blooms only where light reaches |
| **IX Prag** 20:00 | sgraffito, iron, gaslight | sgraffito light `#CDC6B6` · sgraffito dark `#5B5853` · blackened sandstone `#6C635A` · iron `#3B3A39` · old roof tile `#8A6254` · **accent** verdigris copper `#6E8A80`; gilt (metal) `#B39858` on the Orloj only | zenith `#22305E` → horizon `#4C5E92` (last gold `#C89A6A` before 19:30); gaslight `#FFB066`; shadow `#1A2242`; wet cobbles |
| **X Japonya** 22:00 | lacquer, paper, snow | snow `#E1E4E6` · washi `#D9D1BE` · cedar and old timber `#5A4A3F` · thatch `#8A7A60` · granite `#888680` · sumi black `#25231F` · **accent** aged vermilion lacquer `#A86048` | night zenith `#0E1428` → `#1E2844`; moon `#B4C2DA` (0.2–0.3 lux); paper windows `#FFD39A`; shadow on snow `#2A3858` |
| **XII Kuzey** 00:00 | tarred wood, brass, aurora | tarred wood `#39332F` · weathered grey timber `#8A8379` · faded red-ochre cabin `#8C6052` · wet rock `#585B5B` · ice and snow `#D5D9DA` · hemp rope and nets `#9A8F78`; brass (metal) `#A6894F` | zenith `#0B1226` → `#1A2640`; aurora (sky only) `#5FD8A0` / `#8D78D4`; moon `#B7C3D9` 0.15 lux; shadow `#0B1120` |
| **F Saatli** day | the town whole: tile, signs, wedding-lamp brass | sunlit lime wash `#DCD6C9` · cobble `#6A665F` · plane bark `#8C8A7C` · plane leaf `#6A7050` · roof tile `#9C7663` · **accents** Kütahya tile `#3D6680`, wedding-lamp brass `#B49A62` | night as P until his lantern is out; then the first sunrise over the hills on the right: sun 2–6° `#FFB27A`, hill horizon `#F2B48A`, the sea on the left from lead `#4A4F55` to silver `#AEB4B8`; noon `#FFF3E2`; the real 18:47 over the sea `#FF9E5E` |

### 4.4 Lale's own colours, and why they read in all seven
| Part | Colour | Note |
|---|---|---|
| long wool coat (cold chapters, P, F) | charcoal-brown undyed wool `#3B3631` (L 0.34) | the darkest vertical at the play plane by day |
| linen jacket (IV) | indigo-dyed linen `#3E4A5C` (L 0.41) | dark against the white noon |
| shirt collar and cuffs | unbleached linen `#D3CBBB` | lights her neck and wrists: the hands read |
| **scarf** | **madder red `#922B2F`** (kök boya; L 0.45, C 0.14, h 23°) | her name is the tulip; the only deep red in the game |
| bag | canvas `#8C8371`, leather `#5A4434` | |
| astrolabe | brass `#B39858`, polished at the rim | |

Why it works everywhere: **value first**. By day she is a dark vertical with a light collar and
light hands against mid-to-light walls, rock, sand, plaster and snow (ΔL ≥ 0.25 in I, IV, X,
XII and F by day). By night she is read by rim and practical light, never by her own colour
(§5.4 requires ΔL ≥ 0.12 or a rim at every resting position). **Then hue**: the scarf sits
between the evening band (h 34°) and the dawn band (h 8°) in hue but is far darker (L 0.45 against
0.69 and 0.82) and absorbs light; nobody mistakes it for hour-light. The palettes keep every other
red faded or light (kilim madder `#A77A6F`, Nile ochre `#A3654A`, X lacquer `#A86048`, Kuzey cabin
`#8C6052`), each ≥ 0.10 ΔE_OK from the scarf. Cold variants add a wool cap and mittens in the
coat's charcoal or in undyed oat — never in red.

---

## 5. Light

### 5.1 Principles
One readable key in every frame (sun, moon, sky dome, a window, a flame); the viewer can point at
it. Shadows are coloured by the sky that fills them. Practicals glow and actually light their
surroundings. The units are those of `TECH_SPEC.md` §7 (sun 10 lux at stylised noon, a lantern
8–30 cd); the numbers below are given in those units and as targets on the final frame.

### 5.2 The great hours

| Hour (band) | Key | Key colour | Key level (§7 units) | Shadow (on lime wash) | Sky zenith → horizon |
|---|---|---|---|---|---|
| before dawn 04:00–05:45 | sky dome; moon if up | sky `#8FA3C8`, moon `#B7C3D9` | moon 0.15 lux; no sun | `#20283A` | `#182033` → `#4A4A62`; a rose-ash seam toward the sunrise only in the last half hour before first light (never at P's 05:17, which is full night) |
| dawn 05:45–08:30 | sun 2–10° | `#FFB27A` → `#FFD9B0` | 2.5–5 lux | `#6C6F98` lavender | `#5D6E95` → `#F0B48E` |
| day 08:30–15:30 | sun high | `#FFF3E2` | 8–10 lux | `#5D6F8E` (small, cool) | `#5F86B8` → `#C9D4DE` |
| sunset 15:30–19:30 | sun 2–10° | `#FF9E5E` | 3–4 lux | `#5B5A86` violet | `#4F5A86` → `#F2A06A` |
| blue hour 19:30–21:00 | sky dome | `#5D78B8` | moon 0–0.2 lux, sky only | `#1A2242` | `#22305E` → `#4C5E92` |
| evening 21:00–23:00 | moon, practicals | moon `#B4C2DA` | 0.2–0.3 lux | `#121828` (on snow `#2A3858`) | `#0E1428` → `#1E2844` |
| night 23:00–04:00 | moon, aurora (XII) | moon `#B7C3D9`, aurora spill `#6FD9A8` ≤ 0.05 lux | 0.15 lux | `#0B1120` | `#0B1226` → `#1A2640` |

### 5.3 Practicals
- **Open flame** (candle, oil, gas fishtail): core `#FFE2B0`, light `#FFB46B` (≈ 2100 K stylised),
  emissive 30–60 nits, a slow irregular flicker (0.5–3 Hz, ≤ 8 % intensity). Every visible open
  flame is a flame prop (MECHANIC V16).
- **Electric bulbs** (Saatli's street lamps, the bakery, Kuzey's cabins): `#FFD1A0` (≈ 2700 K), paler
  and steadier than any flame — **a bulb hums, a flame flickers**. Enamel shade, visible bulb:
  nobody may take it for a flame.
- **Windows**: 3–12 nits, behind curtains, lace, paper or steamed glass; never brighter than a
  flame's glass. **Embers and ovens** glow 4–15 nits through vents and door seams only.
- **Light the scene with them**: a lantern on a wall paints that wall (falloff visible, soot above
  it); a window throws a soft shape on the street; lit faces at night are lit from the side of the
  practical.

### 5.4 Exposure and contrast targets (on the final frame, OKLab L of the displayed pixel)

| Mood | Frame mean | Darkest 5 % | Brightest 2 % | Notes |
|---|---|---|---|---|
| noon | 0.55–0.65 | ≥ 0.12 | ≤ 0.96 | strong contrast, short shadows, shadows never black |
| dawn / sunset | 0.40–0.52 | ≥ 0.08 | ≤ 0.95 | long raking light; lit faces 0.7–0.85 |
| blue hour | 0.30–0.38 | ≥ 0.07 | practicals clip | windows and gaslight take over |
| night (P, X, XII, F) | **0.18–0.26** | **≥ 0.06** | practicals clip | moonlit wall 0.22–0.32; wall beside a lantern 0.65–0.80; Lale ΔL ≥ 0.12 from her background or rim-lit |

Night is dark **and legible**: the eye finds the street, the doors, the people and every
interactable within one second without a UI. If a night frame fails the darkest-5 % or the
moonlit-wall target, raise the sky fill, not the exposure.

### 5.5 Atmosphere per chapter (real volumes, never a filter)
| Ch. | Atmosphere |
|---|---|
| P | low sea mist below the town (height fog, top ≈ y −2), a faint street haze that gives each practical a small halo (≤ 0.4 × the flame's reach, never a sphere), bakery chimney smoke, a moth at the street lamp, breath not visible (mild) |
| I | valley mist thick before 06:30 and lit gold after sunrise; dust on the track; chimney and burner smoke; people's and the horse's breath in the cold |
| IV | dust over the track and in the hall's blade of light; spray from the channel; seed fluff over the reeds; haze on the far bank |
| IX | damp cobbles and old snow in the gutters (December; no falling snow in the play layer); river mist from 20:45; chimney smoke; small gaslight halos |
| X | falling snow (heavy → gentle → heavier with the hour track); hot-spring steam; incense smoke (straight in a kept light: the mechanic shows it); breath; snow falling from roofs at the bell |
| XII | dry snow drift; breath clouds; the sea-smoke banks (*frostrøyk*: opaque meshes, MECHANIC/CHAPTERS_V2 XII3), thick and pink at the dawn band; the aurora |
| F | P's night; at the first sunrise the sea mist burns off, pigeons go up from the tower, dust in the square by day, smoke from the bakery chimney |

---

## 6. Camera

### 6.1 The default (TECH_SPEC §8)
- **Distance 21 m** from the play plane, **height 2.6 m** above the followed rail point, **look
  height 1.9 m**, **vertical FOV 24.7°** — on a Super 35 16:9 sensor that is a 32 mm lens, a normal
  storytelling focal length. Visible at the play plane ≈ 16.3 × 9.2 m; **Lale ≈ 18 % of the frame
  height**; ≈ 117 px per metre at 1080 p.
- The path band sits at 28–32 % of the frame height from the bottom; the horizon of distant layers
  falls at 55–62 % (camera ≈ 2° below level). Look-ahead 1.6 m in the walking direction.
- **Zone distances** in the old chapter documents were set for a 16 m default: multiply them by
  1.3 (square 19 → 25 m, interiors 11 → 14.5 m). CHAPTERS_V2's "field zone pulls back to 20 m" (I3)
  becomes ≥ 24 m so that bench and windsock share the frame with margin.

### 6.2 Depth of field: a film camera, not a miniature
Physically based (the engine derives the focal length from FOV and sensor width): **sensor width
64 mm, f/1.4, focus at the play plane**. At the default distance this gives, at 1920 px width:

| Layer (TECH_SPEC §3) | Blur diameter |
|---|---|
| play z −1.5…1.5 | ≤ 0.5 px (sharp) |
| near z 1.5…8 | ≤ 1.9 px (reads sharp) |
| mid z 8…60 | 1.9 → 5.1 px |
| far z 60…600 | 5.1 → 6.7 px (plus aerial perspective, which does most of the work) |
| fore z −7…−1.5 | ≈ 3.4 px |
| **foreground framers** placed 4–9 m from the lens | 9 → 29 px |

Tests on any frame: **nothing within 8 m behind the play plane is softer than 2 px**; the far
horizon is never softer than ≈ 8 px; no blurred band at the top or bottom of the frame; no
vertical blur gradient on the ground (the tilt-shift tell). The old default (300 mm sensor, f/2.8,
16 m) blurred the near layer 4–7 px and the horizon 21 px: that is the miniature, retired.
Stars and far tiny emitters must not become bokeh discs: put them on a no-DOF sky layer.

### 6.3 Layers, parallax, softness
- **Foreground framers** (a branch, a doorway jamb, laundry, a cart wheel): only at the frame edges
  and the lower corners, ≤ 12 % of the frame area, value dark (L ≤ 0.20 by night, ≤ 0.35 by day),
  placed close to the lens so the optics blur them; never over an interactable or the path.
- **Play and near**: crisp; the highest local contrast in the frame lives here.
- **Mid**: contrast falls to ≈ 60 % by 60 m, colour shifts toward the sky's horizon colour.
- **Far**: 30–50 % contrast, simple designed shapes (designed, not blank: ridgelines, roofscapes,
  the tower, lights of a far village), coloured by atmosphere.
- Parallax comes from real depth: framers at 4–9 m from the lens slide 2–5× faster than the play
  plane; that is the deep 2.5D.

### 6.4 Letterbox and movement
- **2.39:1** letterbox (bars 12.8 % of the frame height top and bottom) for set pieces, arrivals,
  the shiver moments and every poster frame; eased in over 1.5 s; the play view is 16:9.
- Camera motion is smooth and slow: critically damped follow (0.6 s); authored pushes ≤ 0.3 m/s;
  cranes allowed in set pieces; no shake, no zoom punches, no whip pans, no Dutch angles.
- Motion blur subtle (shutter ≈ 90°): nothing smears.
- **"On twos" is retired**: animation is sampled smoothly at the display rate.
- What moves in every frame: something at hand scale (cloth, smoke, a flame, an animal breathing,
  water). Never everything; wind is one coherent field per chapter.

---

## 7. Composition for a side-on stage

### 7.1 Where the eye rests
- One focal area per frame: the brightest value contrast, the sharpest edges, the warmest or the
  only saturated colour, and life (a person, an animal, a flame) coincide there. In play that is
  Lale plus the thing she is near; in a puzzle frame it is the pool and what answers in it.
- Thirds: Lale on the third behind her walking direction (look-ahead gives space ahead); verticals
  (doors, the tower, a tree) on the opposite third.

### 7.2 Rest and detail (the owner's three-layer rule, `DIRECTION_V2.md` §4.6)
- **The large read**: the frame works as a five-value painting at 160 px wide.
- **Life at hand scale**: things people use, worn where they are used; each place's own craft.
- **The secret for those who look**: at least one per screen-width, written in the chapter
  document, placed on purpose, never explained.
- **Rest**: at least 30 % of every frame is quiet surface — sky, a long wall, water, snow — with
  only low-frequency variation and light on it (never blank: grain, wear, a mended place, light).
  Detail gathers in at most 40 % of the frame, where life is and where the eye is led.

### 7.3 Finding interactables without UI in a hushed palette
No accent paint on interactables (the old rule is retired). They are found by, in this order:
1. **light** — they sit where a key or a practical falls; local value contrast ≥ 0.15 L against
   their surround;
2. **hand-polish** (§3.1) — touched zones glint as the light or the camera moves;
3. **motion** — the one thing that stirs in a still corner (a cat's tail, a loose shutter);
4. **Lokum's attention** (MECHANIC R11.3) and the prompt glyph in range (§10).
Foreground never hides anything the player needs.

---

## 8. People and creatures

### 8.1 Faces at 18 % of the frame
At the default camera Lale is ≈ 195 px tall and her head ≈ 26 px. A face at that size is three
planes and a direction: brow, cheek and nose shadow, the angle of the head. So:
- faces are modelled anatomically, quietly (no outlines, no painted blush, no oversized irises);
  the eyes are dark, small, with **no sparkle highlight** at game distance (catchlights exist only
  in close shots);
- **emotion lives in posture**: the angle of the head, the shoulders, the weight, the hands;
- close shots (cutscene, notebook) show real faces with the same restraint.

### 8.2 Hands, cloth, hair
- **Hands** are the most expressive thing at 18 %: five real fingers, real length; gestures read
  from the silhouette of the hand and forearm (a palm raised, a hand stopping short of the
  lantern, fingers around a tea glass).
- **Cloth** has weight: wool hangs and swings late, linen creases, scarves lift in wind. Secondary
  motion (coat hem, scarf end, bag strap) on spring chains, damped, never wobbling.
- **Hair** is a mass with a few loose strands at the silhouette; tied, worn, moved by wind; never a
  helmet.

### 8.3 Animation
- **Must**: weight and balance; breath; idles that a real person does (shifts weight, settles the
  bag strap, looks at a thing, wipes cold hands on the coat); feet planted, no sliding at any game
  speed; turns that lead with the head; culturally exact gestures (the Turkish "no" is an upward
  tilt of the head with raised brows; tea is held by the rim).
- **Speed**: the walk is authored for the game's walking speed (2.4 m/s so far; movement is being redesigned with the action layer, `DIRECTOR_NOTES.md` §5). For
  an adult that is a long, purposeful stride at the edge of a run; if it reads as hurrying, the
  design team lowers the speed (about 1.7 m/s reads as a calm adult walk). Feet never slide to
  fit a speed.
- **Must not**: mug, wink, wave at the camera, bounce, squash and stretch, cartoon anticipation,
  "happy bounce", "look up in wonder", fidget loops, synchronised crowds.
- Characters are skinned meshes posed by the core (TECH_SPEC §6.2). Rigid parts remain for
  mechanisms (clock hands, shutters, the shaduf, gears).

### 8.4 Lokum, an animal
He is a tortoise and nothing else: diagonal gait, plastron clear of the ground, the head extending
and swinging slowly, a blink that takes half a second, the hiss and the retracted head when
startled, the long stillness of a basking animal. No wiggles, no wags, no knowing looks, no
expressions. His attention (the hint system) is a turned head and an extended neck. The lantern
sways on its harness with his gait. His one individual trait: settled on warm stone, he stretches
his neck and his back legs out flat behind him, the way old tortoises bask. (He never eats or
disturbs anything the puzzles read: flowers, laundry, pots.)
- **Speed**: MECHANIC §5 gives him ≈ 0.6 m/s, several times a real tortoise's pace. Animate it as a
  long-reaching, unhurried plod with a slow head swing and accept a quicker leg cycle than nature;
  never a scurry. If the walk cannot be made to look calm at that speed, the design team decides
  (see the art-direction report); the animation never slides.

Other animals: the same field-guide honesty. The cat runs on a cat's schedule; the rooster is a
working bird, not a mascot; an animal appears only where and when that animal would be (no monkeys at
a spring at night, no puffins in winter). Lokum never performs for an authored shot: no head over a
basket rim, no peeking from a bag, no lantern rising up a tower against the sky. His places abroad are
things a tortoise goes to (a warm flat stone, a clump of mallow, a dry plank); only Saatli has his
brass discs.

---

## 9. THE HOUR-LIGHT — the one loud thing

How the mechanic's cue stack (MECHANIC §4, R7) looks in this world. The things inside change
first; everything below is the light that tells *where* and *which hour*.

### 9.1 The seven bands against the palettes
Band colours are fixed by MECHANIC R7.1: before dawn lavender `#B4A8F0`, dawn rose `#FFA8B8`, day
white-gold `#FFF2B0`, sunset honey `#FFB347`, blue hour `#7EA2FF`, evening vermilion `#FF5E3A`,
night aurora green `#8AFFC8`. They are luminous (L 0.69–0.96) and the only saturated hues in a
frame besides fire and sky.

| Ch. | Bands that occur | How they separate from the chapter |
|---|---|---|
| P | lavender (the sky's own 05:17, quiet), **honey** (grandfather's 18:47) | honey is the complement of the blue night and the only warm light besides the bakery's paler bulb; lavender sits close to the ambient, so the quiet pool looks quiet — truthful |
| I | lavender, rose | by day the pool is read **by its things only** — the limp sock, the still pennant, the straight steam, the hush (or the birdsong on the bench) — and by its motes; never a lavender or rose tint on rock or grass (§9.3–9.4). The comparison is the same cloth inside and outside the pool |
| IV | day white-gold (quiet), **rose** (Dawn lens) | rose against white sand and limestone: a cool morning in the white noon; by day carried by motes and the farmer rising, not by light |
| IX | honey, blue, vermilion, rose, white-gold | four houses, four hours against one blue street: the blue house is the real evening; the others read as warm or pale islands |
| X | blue, vermilion, night green, white-gold (Noon), rose | white-gold on night snow is the most startling pool in the game; vermilion lamps never sit next to the aged lacquer (keep ≥ 3 m apart in frame) |
| XII | vermilion, night green (quiet), **blue** (the keeper's 20:00 and the beam) | blue in a navy night reads by brightness and by the fog clearing, not by hue; the aurora green in the sky is the night band itself, so a night pool there is quiet |
| F | lavender, honey, rose, white-gold, blue, night green | six hours in one square: the lamps are placed so no two pools of neighbouring hue touch in the poster frame |

### 9.2 By night
- **The flame** stays candle-warm (`#FFE2B0` core) whatever its hour: the fire is fire.
- **The glass** names the hour: Lokum's panes, a chimney, a stone lantern's paper, a taper's paper
  collar glow in the band colour (emissive 8–16 nits, tinted by a material parameter on the
  `glass` slot), with the flame visible through it.
- **The light on surfaces**: one point light at the flame point, 70 % band colour over candle
  warm (MECHANIC §4.3), radius reach × 1.5, inverse-square falloff that fades to nothing: on a
  lime-washed wall it is a wash of honey or rose that thins out, with soft shadows of the things
  in front of it (at most three shadowed pool lights per camera zone).
- **The dust turning in it**: motes are real dust: soft specks 1.5–3 cm (so that they exist at
  21 m), 30–60 visible in a settled 3 m pool, 8–15 in a walking 1.2 m pool, each twinkling slowly
  as it turns (period 1–3 s; brightness varies with angle, as a flake does), drifting the band's
  way (MECHANIC R7.1), brightest where an object of the place answers, thinning to nothing at the
  reach. Specks between the camera and the flame glow brighter (forward scattering).
- **The things inside** are lit honestly by that flame: the neighbour at her window in her 18:47 is
  lit from below and to the side by the lantern, not by a painted sunset.

### 9.3 By day
- The pool's light is invisible (a lantern at noon lights nothing); the **state changes** carry the
  puzzle (MECHANIC §4: two silhouettes per pool by day).
- **Motes grow to 8–10 cm and rise to a scene value of 8–10** against sunlit ground at ≈ 2
  (CORE_DELTA §4), blended in by `smoothstep(4, 8, sun_lux)`: by day they are bright soft dust in
  the band's colour, still with no edge.
- **The glass** reads as coloured glass in daylight (tint visible, emission low).
- An optional flat additive ground glow (MECHANIC §4.6) never darkens and ends at 0.7 × reach.

### 9.4 What must never happen
A globe, a dome or a sphere; a wall or a ring at the reach; any hard edge; a darkened patch; a
colour grade, LUT, vignette or fog colour applied inside a circle; a volumetric halo larger than
0.4 × reach (it would draw the sphere); sparkles, star shapes, trails, glyphs or sigils; motes that
pulse together; a pool that throbs; a pool brighter by day than the sun allows; things inside
re-graded instead of re-lit; a pool that "clears fog in a circle" (XII's fog banks are meshes with
their own states, as designed).

---

## 10. The interface as an instrument

- **No persistent HUD.** No rounded panels, no dark boxes behind text, no mascots, no celebratory
  sounds or bursts.
- **One serif** for everything set in type: EB Garamond (OFL, full Turkish coverage) is the
  candidate; title cards in letter-spaced capitals 64–76 px at 1080 p, body 26–30 px, nothing
  under 22 px. Text colour bone `#D8D0BE` on the picture with a soft dark halo (no box); brass
  `#B49A62` for engraved lines and glyphs. No pure white.
- **The astrolabe**: drawn as an engraved brass instrument — aged brass `#B39858`, hairline engraved
  rings (1.5 px at 1080 p, 3 px at 4K), the chapter's arc the only bright part, sun and moon as small
  engraved discs, lens sockets as glass beads lit in their band only when owned, Lokum's flame glyph
  a small engraved flame in its band. Polished at the rim where a thumb turns it. 26–34 % of the
  screen height when raised, bottom-left. The current rounded dark disc with a digital clock
  ("22:00") is a test overlay and must not survive into the game.
- **The notebook page**: laid paper `#D9CFB8` with foxing and a soft gutter shadow, sepia ink
  `#3A2E24`, graphite sketches, the only colour a watercolour wash in the band the place needs
  (MECHANIC R11.3). Every sketch is something he could have drawn: the place as he saw it, at the
  hour he lived there, washed in that hour's band; never a lantern placed at an answer
  (`NOTEBOOK.md` lists them). Grandfather's lines and Lale's line are hand-lettered images drawn per
  line (two different hands: his careful, slanted, a little old-fashioned; hers quick and upright),
  not a handwriting font. 60 % of the screen height. The current rounded handwriting font
  ("Dedem kasabanın saatini kurardı.") reads childish and is retired.
- **Prompts**: a key or button glyph 28 px inside a thin brass ring, above the thing, only in range;
  over Lokum a tiny struck match or a lens in its band. Fades in 0.2 s, out 0.3 s.
- **Title card**: roman numeral · place · hour, letter-spaced serif, bone on the picture, 5 s.

---

## 11. Prompting outside 3D generators (Tripo and others)

### 11.1 Never in a prompt
The project's name, the owner's name, character names (Lale, Lokum), the town's name, anything
that identifies the owner or the project. Prompts describe objects generically.

### 11.2 Words that pull toward our look
`naturalistic`, `real-world proportions`, `life-size`, `weathered`, `worn by decades of use`,
`hand-made`, `hand-forged`, `hammered`, `lime-washed`, `patina`, `tarnished`, `verdigris`,
`chipped`, `mended`, `faded paint`, `matte`, `low sheen`, `simplified large forms with crisp small
details`, `restrained`, `muted earth colours`, `museum object`, `ethnographic`, `Anatolian`,
`Aegean`, `vernacular architecture`, `traditional craft`, `the specific craft by name` (e.g.
`wrought-iron wall bracket`, `Kütahya-style tile`, `copper tinned inside`), `studio lighting, neutral`
(for image inputs), `isolated on plain background`.

### 11.3 Words that pull toward toy or generic game art (do not use; put in the negative prompt)
- toward toy: `cute`, `chibi`, `kawaii`, `cartoon`, `stylized`, `toy`, `figurine`, `miniature`,
  `diorama`, `clay`, `plasticine`, `claymation`, `felt`, `chunky`, `rounded`, `soft`, `cozy`,
  `whimsical`, `Pixar`, `big eyes`, `big head`, `smiling`;
- toward generic game art: `fantasy`, `magical`, `glowing`, `runes`, `ornate`, `epic`,
  `hand-painted` (WoW-style), `stylized PBR`, `game asset`, `low poly`, `Unreal Engine`, `octane`,
  `trending`, `4k`, `highly detailed`, `masterpiece`, `steampunk`.

### 11.4 Negative prompt (HD family)
`cartoon, toy, cute, chibi, stylized, figurine, miniature, clay, plasticine, plastic, glossy,
shiny, saturated colours, neon, fantasy, magical glow, big head, big eyes, smiling face, rounded
bevels, thick outlines, pristine, brand new, symmetrical perfection, base, pedestal, ground plane,
text, logo`

### 11.5 What to request technically
- HD family (v3.1 at the time of writing), texture + PBR on, **delight on**, 2K textures
  (`standard`), `quad=false`; face limit = the cinematic budget of the category minus 10 % (the
  generator overshoots 3–12 %).
- **State the real size and the facing** in the prompt ("about 2.05 m tall", "seen from the front,
  its front facing the viewer"); one object only; no base, no pedestal, no ground.
- Characters: **A-pose** (arms 40° down), neutral face with closed mouth, hands open with fingers
  apart, clothes that do not merge with the body at the armpits; then rigging (`biped`, skeleton
  spec `unreal`) and one walk; separate props (bag, scarf ends) where the generator allows.
- Separate the parts the game drives: lantern glass as its own material if possible (it becomes the
  `glass` slot), clock hands and aperture discs never baked into a dial, shutters separate from
  window frames.
- Expect to fix: wrong colours (re-grade the base colour into the palette at ingest), fused
  accessories (strap → collar), extra or missing small parts, gloss (raise roughness). Every
  generated asset passes through `cozykit.ingest` with profile `cinematic` and is looked at.

---

## 12. Ten key frames

Each is built and judged: hour, place, what is in frame, where the light comes from, the
palette, what the viewer should feel. Positions are scene space (`TECH_SPEC.md` §3). "Poster" frames
are letterboxed 2.39:1.

**KF1 — Saatli, 05:17: the lantern over the workshop door.** (Game camera; full brief:
`docs/design/LOOK_FRAME_BRIEF.md`.) The workshop door at x 106; left of it, grandfather's lantern on
an iron bracket, flame at (104.6, 1.7, 0.9), honey glass; under its light the shop clock at 6:47
with the sun sinking into the sea in its aperture, the akşam sefası open, the neighbour above at
her sedir window with a tea glass and a small watering can; to the right the ginger cat asleep on
the large pot in the blue. On the door, the black-bordered notice; against the wall to the left, the
folding chairs from the condolence visits, stacked. Lale stands near the lantern with her bag still on
her shoulder, hands in her coat pockets, looking up at the lit window (the reaching hand is kept for
F); Lokum behind her, his glass lavender. Key: the lantern (honey, warm side light on the lime wash);
fill: the night sky. Palette P + honey. Feel: a held breath; the first wrongness that is not wrong —
it is still his evening here. The judged picture is the poster framing (Frame B of the brief), which
also holds the tower's dead face at 5:17 above the roofs.

**KF2 — Saatli, 05:17: the doorstep (the first line).** Z0, x 0–14. Lale at the door of
grandfather's house with her bag; Lokum asleep in his wicker basket on the step (x 4.0, z 0.9),
lantern cold; the matchbox on the bay-window sill (x 5.2, y 1.1); the street falling away to the
right, the tower small in the mid layer with its dead face at 5:17. Key: sky dome; one electric
street lamp far right. Palette P, no warm flame anywhere: the frame waits for the first match.
Feel: arrival after a funeral; cold hands. The notebook's first line fades in and out.

**KF3 — Saatli, 05:17, 18:47 on the bench: the second tea glass (P2's shiver).** Outside, at the
workshop step, x 108–112. Lokum settled on his brass disc at x 110.2, his flame standing up, his honey
pool open over the stone bench: on the dented brass tray two tulip glasses of tea, poured and
steaming, a spoon in each; the low wicker chair empty; the child's stool beside it, worn pale. The cat's
pot empty (she has gone to her supper). Lale at the pot with the key in her hand, her head just turned to
the bench. Outside the pool the blue night, the stacked chairs grey. Key: Lokum's flame, low and warm,
lighting the glasses from the side; fill: the night sky. Palette P + honey. Feel: the glass was set for
her, every evening. Nothing is explained. (The workshop interior with his lamp lit and the wristwatch
under the loupe is an optional room, not the shiver; if a frame of it is wanted, it is "his corner, the
wristwatch".)

**KF4 — Kapadokya, 05:30 sky: the island of morning (I3 answer A).** Field zone (camera ≥ 24 m).
The valley sunk in stillness before dawn: tuff `#8A7A72` in blue shade, the far balloons dark and
flat, the windsock limp at x 173; at x 161 the pilot standing up at his bench in a small morning —
rose dust rising round him, Lokum's light on his face and hands, birdsong only there — looking at the
sock, thumb up. Lokum settled on the flat stone at the bench's end. Key: the sky dome (cool) and, in
the pool, Lokum's light. Palette I. Feel: you made the moment instead of waiting for it.

**KF5 — Nil, 12:00: the farmer rises (IV2).** The forecourt in white noon, shadows almost under
the objects; the channel's leak plugged by Lokum at x 154.5; around him a rose pool of cool morning
in which the old farmer gets up from lunch at x 152, wakes his grandson with a hand on his head and
goes to the shaduf at x 156.5; motes 8–10 cm, rose, rising slowly. Key: the high sun `#FFF3E2`. Palette IV;
the rose carried by motes and by the men moving, not by light. Feel: endurance; morning carried into
the hardest hour.

**KF6 — Prag, 20:15: the Street of Four Hours (poster).** Four identical narrow houses at x 70,
76, 82, 88: frost, smoke, morning glories and the baker at 70 (rose); sheets out, cat belly-up,
the seamstress at 76 (white-gold); akşam sefası, a curled cat, the clockmaker's tea at 82
(vermilion); the real blue evening at 88 with Marta at her workbench among the dismantled clock
figures. All four at their windows; the basket stopped on its sagging line between 82 and 76, two
old hands on it. Wet cobbles and old snow reflect three lamps and the blue sky. Key: the sky (blue
hour) and three practicals. Palette IX. Feel: neighbours who never share an hour, awake together once.

**KF7 — Japonya, 22:05: the moon in the round window (X3, Answer A).** The hall's doors shut, one
panel just slid open by the old nun, who has stepped out onto the veranda in her rubber boots, broom in
hand, at the first stroke; snow falling gently; through the open panel the incense tray with the last
weight dropped into the brass bowl and the round paper window with the moon arriving behind the clear
glass in its painted path; outside, the log striker swinging into the bell; snow sliding from the
pavilion roof. Lokum, called away from the cushion, in the snow at the foot of the veranda steps beside
her stick of incense, the scarf round him. Key: the moon through cloud, paper glowing warm from the
lamp inside. Palette X. Feel: stillness that finally lets time go.

**KF8 — Kuzey, 00:00 sky: the blue lane (XII3, poster).** The beam from the lighthouse, lit from
the keeper's fire at 20:00, sweeps through the banks of sea smoke; along it the smoke is gone and a
lane of clear blue water runs to the boat and its small electric bow light, turning for home; on the
pier the keeper at her window
lantern (blue glass), the table behind her set for two; above, the aurora's first curtain. Key:
the beam and the moon; aurora only in the sky. Palette XII. Feel: a boat comes home — not the one
she waits for.

**KF9 — Saatli, 05:17: six hours at once (F1, poster).** The square from the lane's end: the
bakery corner at dawn (shutters open, the gevrek cart out), the plane tree in day (awnings, children),
the tea house in his evening (stools down, backgammon), the walled fountain garden in blue (pigeons
roosting, an old couple on the bench), the gate road at night (hedgehogs), and his lantern over the
workshop door; the tower dark at 5:17 above them all. Key: six practicals and the sky. Palette P
with all six bands placed so no two neighbouring hues touch. Feel: the whole town alight at once,
and the knowledge of what comes next.

**KF10 — Saatli, 06:05: the first sunrise (F2).** The clock room: the low sun coming through the
frosted back of the great face, throwing the reversed numerals across the floor; Lale's hands on
the winding crank; his prayer-time calendar by the window, the pencilled sunrise column; through the
belfry the sun just clear of the hills and, the other way, the sea below going from lead to silver.
Key: the sun, 3°, `#FFB27A`, raking. Palette F at dawn. Feel: "Bu sabah ben kurdum." — she lets
the day come.

---

## 13. Checklists (reject and redo if any line fails)

### 13.1 Per asset
- [ ] Proportions as §2 at true scale next to a 1.66 m figure; nothing enlarged more than 10 %.
- [ ] Silhouette designed and readable at thumbnail; not a primitive; not rounded "toy".
- [ ] Base colour inside the ceiling (§4.1: 98 % of texels C ≤ 0.065; accents ≤ 0.11 and named);
      value between sRGB 30 and 235; delit; ≤ 10 % occlusion in base colour.
- [ ] Roughness ≥ 0.30 except the named glossy materials; touched zones hand-polished.
- [ ] Wear has causes and sits where they act; at least one mend, repair or trace of a hand.
- [ ] Texel density for its layer (§3.1); no high-frequency noise everywhere.
- [ ] Material from the library (§3.2) or a written addition to it.
- [ ] Cinematic contract (TECH_SPEC §6.1): budgets, textures, slots, front to −Z, origin on the
      ground; validator passes.
- [ ] Driven parts separate (hands, discs, shutters, glass slot).
- [ ] Preview rendered and **looked at**, then looked at again in a scene at game distance.
- [ ] Not a copy of any existing game's, film's or book's object or character (§14).

### 13.2 Per scene and per frame
- [ ] One readable key; coloured shadows; practicals light their surroundings.
- [ ] Exposure targets of §5.4 met (measure: mean, darkest 5 %, brightest 2 %, moonlit wall).
- [ ] Final-frame chroma check (§4.2); accents ≤ 5 % of area; the hour-light is the loudest thing.
- [ ] Camera and DOF per §6: near layer ≤ 2 px, no miniature tell; framers ≤ 12 % at the edges.
- [ ] The three layers of detail present in every screen-width; ≥ 30 % rest; one secret per
      screen-width placed and written down.
- [ ] Interactables found by light, polish, motion or Lokum within 1 s; nothing hidden by the
      foreground.
- [ ] Every visible open flame is a flame prop; every electric light visibly a bulb.
- [ ] Hour pools per §9: same kit inside and outside, no edge, no globe, motes as dust.
- [ ] Lale reads (ΔL ≥ 0.12 or rim) at every resting position.
- [ ] Something at hand scale moves; nothing bounces.
- [ ] No placeholder, grey box or test overlay in anything shown to the owner.

---

## 14. Staying clear of neighbours (pictures only)

The project's one list of neighbours, with what is ours in each case, is `docs/GAME_BIBLE.md` §11
(story, mechanic and words). This section adds only steers for pictures, and repeats the picture
consequences of that list:
- **Osman Hamdi Bey, *Kaplumbağa Terbiyecisi*:** never compose an old man among tortoises, a figure in a
  robe with tortoises at his feet, or an interior arranged like that painting.
- ***Back to the Future*:** never make the stopped tower alone, its hands at 5:17, the hero of key art; it
  is always seen with the lantern under it, or not at all.
- ***The Gardens Between*, *Braid*:** no radial distortion, no rewinding streaks, no slowed-down particles
  round a light.
- ***Dark Souls III*:** after the lantern is blown out, no world-wide fade to black; one dark doorstep
  between lit corners, and the sunrise follows.
- ***Coco*:** no turned photograph, no altar of framed faces.
- ***Great Expectations*, *Hugo*:** the workshop's stopped clocks are tagged repairs on plain walls, not a
  shrine; the crate of lamps is a crate.

- **Old Man's Journey** (a side-on journey through Mediterranean coastal towns, estrangement from a
  daughter): no pastel cut-paper towns, no landscape that reshapes under the player's hand, no
  flat illustrated look.
- **Gris, Journey, Alto**: no colour that returns to a grey world as reward, no flowing scarf as a
  mechanic or a glowing cloth, no sand-dune sublime.
- **Inside, Limbo, Little Nightmares**: no monochrome dread, no tilt-shift miniature dread, no
  silhouette-only figures.
- **Spiritfarer** (lanterns, a ferry, the dead): no boat of spirits, no lanterns for the dead in
  procession.
- **Kentucky Route Zero**: no theatrical flat stage lighting, no magical-realist sets that open like
  scenery.
- **Tanpınar's *Saatleri Ayarlama Enstitüsü*** (a muvakkithane clock-repairer remembered by the boy
  he formed): the kinship is owned in the bible, not denied. For pictures: no institute, no rows of
  clocks being set in unison, no satirical bureaucracy; the muvakkit's room is one padlocked door in a
  mosque wall and a quadrant on a bench.
- **Tarkovsky's *Nostalghia*** (a lit candle carried across a drained pool in one long take): never
  stage Lale carrying a taper across a pool or a basin in a long take.
- **Bergman's *Wild Strawberries*** (the clock without hands): no handless clock faces.
- **Hugo** (a clock-tower interior of brass gears and a boy): the clock room stays a working
  municipal mechanism, sparse and iron, not a brass gear jungle.
- **Kiki's Delivery Service** (a young woman with a companion animal in a seaside town): Lale is a
  grown woman in mourning; no flying, no bakery job, no cat companion.
- Skyward Sword, Ary and the Secret of Seasons, Momo: as MECHANIC §9.
