# Look frame brief — "Saatli, 05:17, dedenin feneri" (Saatli, 05:17, grandfather's lantern)

Written 2026-11-27 by the art-direction pass. The first picture in the new look, and the one the
owner judges the direction by (`DIRECTOR_NOTES.md` §4). Rules: `docs/ART_DIRECTION.md` (KF1);
puzzle state and anchors: `docs/design/CHAPTERS_V2.md` P (P2 on arrival); units: `docs/TECH_SPEC.md`
§3, §7, §8.

## Sahip için

Bu kare oyunun ilk dakikalarından biri: Lale, dedesinin atölyesinin kapısına gelmiş. Saat 05:17;
ekim başında bu saat henüz gece, kasaba mavi ve uykuda. Kapının solunda, demir bir kolda dedenin
feneri hâlâ yanıyor; ışığı bal rengi. O ışığın içinde hâlâ dedenin son akşamı var: fenerin altındaki
dükkân saati 6:47'yi gösteriyor ve küçük penceresinde güneş denize batıyor, akşam sefaları açık, üst
kattaki komşu kadın penceresinde çayıyla. Biraz ötede, ışığın dışında, aynı evin öbür penceresi
kepenkli, kedi saksının üstünde uyuyor. Yukarıda, damların üstünde, kulenin ölü kadranı 5:17'de.

İlk bakışta "bu bir çocuk oyunu değil" dedirtecek üç şey:
1. **İki saat aynı resimde.** Yukarıda kasabanın durmuş saati 5:17'yi, aşağıda fenerin ışığındaki
   dükkân saati 6:47'yi gösteriyor. Kural ve yas tek kelime yazısız aynı karede: o küçük ışığın
   altında hâlâ dünkü akşam.
2. **Bir cenazenin ertesi sabahı, Türkiye'de nasılsa öyle.** Kapıda siyah çerçeveli bir vefat ilanı
   (bu uzaklıktan okunmuyor; oyunda yanına giden okur); duvarın dibinde taziyeden kalan katlanır
   sandalyeler üst üste; basamağın dibinde izmarit. Kimse bir şey açıklamıyor.
3. **Gerçek boyda, kadrajda küçük, yetişkin bir kadın**: çantası hâlâ omzunda, elleri paltosunun
   cebinde, fenere değil yukarıdaki ışıklı pencereye bakıyor. Fenere uzanan el finale saklı. Geri
   kalan her şey kısık, eskimiş, gerçek; tek yüksek ses bal rengi ışık. Sinema ışığı; oyuncak rengi
   yok.

Çalışma sırası: (1) sahibin Tripo 2. set için kredi onayı (henüz verilmedi,
`pipeline/_explore/tripo_test2/REPORT.md`); (2) üretim ve `cozykit.ingest`; (3) kodla yapılacak
varlıklar; (4) Blender karesi; (5) sahibin bilgisayarında gerçek motor karesi.

---

## 1. The moment
Chapter P, sky 05:17 (fixed). P1 is done: Lale has struck a match for Lokum (a plain 05:17 flame,
lavender glass, quiet pool) and he follows her. She has just arrived at the workshop door from the
square (walking right) and stopped, turned toward the lantern. P2 "on arrival" state: everything in
grandfather's pool lives at 18:47, everything outside it at 05:17. Nothing has been solved.

## 2. The set (scene space S, metres; path at y 0, z 0)

Frame A (the game camera) sees x ≈ 97.3–113.5 and y ≈ −2.7…6.5 at the play plane: the tower's face
(y 13) is out of it. **The judged frame is therefore Frame B** (§5), which holds both clocks. Anchors
marked ⚓ are those of `CHAPTERS_V2.md` and must not move; the tea tray, chair and stool (`P_saatli.md`
Z4, x 110.6–111.9) are outside both frames' focus and are not dressed for this still. Saatli faces
west: the sea is screen left, the hills screen right.

| Element | Position and size | State / dressing |
|---|---|---|
| **Street** | cobbles x 92–120, z −20…12; a stone gutter along z −1.0; one worn step (0.16 m) in front of the house, z 0.25–0.55 | andesite cobbles dished and polished (§3.2 library), dark joints with weeds; damp near the gutter |
| **The neighbour's house** (grandfather's workshop is its ground floor) | façade x 102.6–109.6, wall face at z **1.10**; ground floor rubble stone, lime-washed, floor of the upper storey at y 2.35; upper storey lime-plastered timber frame; eaves at y 4.4 projecting 0.6 m; roof ridge y 5.8 at z 4 | wash flaking at the corners and at hand height; rising damp to 0.4 m; a dark soot tongue above the lantern from y 1.95 to 2.9, widening upward |
| **Workshop door** | opening x 105.55–106.45 (0.90 m), y 0–2.05; reveal 0.45 m deep, leaf at z 1.55; stone lintel 0.25 m | grey planks with blue paint left in the cracks, forged strap hinges, brass knob polished by a lifetime of hands, a tin strip patched along the bottom; **the vefat ilanı**: a printed sheet 0.21 × 0.30 m with a black border pinned at y 1.45, one corner lifted by the wind, and under it a small card in Nebahat's hand; text illegible at this distance (in play it is legible to a player who stands at it; this is the one place the game names the death, `P_saatli.md` Z4) |
| **Condolence chairs** | six folding wooden chairs, stacked, against the wall at x 102.4–103.4, z 1.3, top at y 1.6 | grey, slatted, a mosque's stencilled number on the back of each; outside the lantern's pool, blue |
| **Cigarette ends** | in the gutter and against the step, x 104.5–107.5 | five or six, flattened; nobody has swept since the visits |
| **Grandfather's lantern** ⚓ | flame point **(104.6, 1.70, 0.90)**; wrought-iron scroll bracket fixed to the wall at (104.6, 2.20, 1.10), tip at z 0.90, y 2.05; the lantern hangs from it: body 0.18 m across, bottom y 1.56, cap top 1.92, ring 1.98 | fixed flame, hour 18:47, reach 1.5 m; **honey glass** (band `#FFB347`), the only honey glass in town; one pane replaced by a slightly different glass held with solder (a secret: his own repair); soot inside the top of the glass |
| **Taper tin** ⚓ | (104.2, 1.0) on a nail, z 1.05; tin 0.12 × 0.08 × 0.20 m | an old tea tin, paint worn to the metal at the edges; eight beeswax tapers with undyed paper collars |
| **Shop clock** ⚓ | dial centre **(105.2, 2.50, 1.00)**, dial 0.50 m, round case 0.56 m, hung flat on two iron straps 0.10 m proud of the wall | bone enamel, cracked; brass hands at **6:47** (step); the sun/moon aperture (0.20 m wide, above the centre) shows **the sun sinking into the sea** |
| **The neighbour's sedir window** ⚓ | opening x 104.05–104.85, sill y 2.75 (stone, 0.06 proud), height 1.0 m; her chest anchor **(104.8, 2.9, 1.2)** | at 18:47: casements open inward, lace half-curtain pushed aside; she sits on the sedir at the right side of the opening, forearm on the sill, a tea glass in her right hand, a small copper watering can in the left, tipped over three geraniums in olive-oil tins on the sill; her room behind is dark |
| **Second upper window** (the same kit outside the pool) | x 107.2–108.0, same sill and size | at 05:17: shutters closed, a geranium tin on the sill, curtains drawn |
| **Small pot of akşam sefası** ⚓ | x 104.0, z 0.6, on the street; terracotta 0.22 m; flower heads at y ≈ 0.9 | **open** (18:47): cream-white flowers with a yellow throat (this variety keeps the ceiling; real magenta ones would not) |
| **Medium pot** ⚓ | x 107.3, z 0.6; 0.35 m | a snail on the rim; plain leaves |
| **Large pot with the ginger cat** ⚓ | x 108.4, z 0.6; pot 0.55 m; cat anchor (108.4, 0.75, 0.6) | akşam sefası in it **shut** (05:17); the cat asleep in a loaf, faded ginger-and-cream tabby (`#A98A6C`, C 0.057); the key under the pot, unseen |
| **Lokum's brass disc** ⚓ (the paw mark) | (110.2, 0.0, 0.40), a 0.12 m brass disc flush in a paving stone | engraved with a small tortoise in a ring (grandfather set it where Lokum likes to sit); polished by feet |
| **Lale** | root (105.3, 0.0, 0.3), facing the neighbour's window: yaw θ ≈ −130° (TECH_SPEC §3), her front toward screen left and into the screen, so the camera sees her in lost profile (*profil perdu*), her cheek and the line of her jaw lit honey | standing still, weight on the left leg; **both hands in her coat pockets; her canvas bag still on her shoulder**; head tilted up toward the lit window above the lantern (her eyes ≈ 1.55 m, the window sill 2.75 m); the reaching hand is kept for F; charcoal-brown wool coat, madder scarf (`#922B2F`) lit honey on the lantern side; the astrolabe is not yet hers (she finds it in P4) |
| **Lokum** | root (102.8, 0.0, −0.40), facing right; candle flame point at root + 0.45 m | following; neck extended toward grandfather's lantern (his attention, the hint system); low flame, lavender glass, quiet pool (1.2 m) |
| **Bakery corner** (left edge) | window x 97.5–99.0, y 0.9–2.2, in a wall at z 2.5; the side step at (99.5, 0.0, 2.0) where the cat is fed in the evening | steamed glass lit by an electric bulb; the baker's shape kneading behind it; the oven glows through the vents of its iron door; flour dust on the step |
| **Clock tower** | footprint x 101.0–104.2, z 8.0–11.2; stone shaft to 17 m, belfry to 20.5 m; face centre y 13.0, 1.8 m across | dark; hands at **5:17**; a swallow's nest under the cornice (visible in frame B only) |
| **Beyond** | roofs of neighbouring houses x 109.6–120 (eaves y 4.0–4.6), a cypress at (114, z 14), the night sky | full night: sky zenith `#182033`, horizon `#4A4A62`, stars, the black ridge of the hills low on the right; **no dawn seam** (at 05:17 in early October the sun is ≈ 21° below the horizon) |
| **Foreground framer** | a fig branch entering the top-left corner at about (103.2, 3.6, −14.0) (7 m from the lens) | dark leaves, soft (≈ 13 px blur), ≤ 6 % of the frame |
| **Secrets** (one per screen-width, never explained) | (1) on the door's stone jamb at y 1.05, a faint pencil line and an "L" under the grime — a child's height, long ago; (2) the soldered pane of the lantern | |

## 3. Assets and their sources
All assets in the `cinematic` profile (TECH_SPEC §6.1) through `cozykit` (ingest or generator), set
`sat`. Outside-generator prompts use the negative prompt of `ART_DIRECTION.md` §11.4 and the
settings of §11.5 (HD, PBR, delight, 2K, `quad=false`, face limit = budget − 10 %); they never name
the project, the owner or the characters.

| Asset | Source | Prompt / method |
|---|---|---|
| `chr_lale` (posed for the still) | **Tripo** set 2 "woman in travelling clothes", then rig (`biped`, spec `unreal`) | "A woman of about thirty, life-size, 1.66 m, naturalistic adult proportions, A-pose with arms 40 degrees down and open hands; a long charcoal-brown undyed wool coat to below the knee, an unbleached linen shirt collar, a deep madder-red wool scarf, dark trousers, worn leather ankle boots; long dark hair in one low braid at the nape, a few loose strands at the temples; calm neutral face, mouth closed; plain, well-made, worn travelling clothes, muted colours, matte fabric; seen from the front, one figure, no base" |
| `chr_neighbour` (seated, upper body) | **Tripo — not in the set 2 list; needs its own approval** | "An older woman of about seventy, life-size, naturalistic proportions, seated, a dark wool cardigan over a faded printed cotton dress, a thin white headscarf tied loosely at the nape, a small tulip-shaped tea glass in one hand; calm face, mouth closed; matte; seen from the front, no base" |
| `cmn_tortoise` (Lokum) | **Tripo** set 2 "the tortoise as an animal" | "An old spur-thighed tortoise, life-size, 38 cm shell, naturalistic, high domed shell with worn smooth scutes and growth rings at the edges, one rear edge scute chipped long ago and healed rough, dull olive-brown and faded honey colours, scaly legs, small dark eyes, mouth closed, walking with the head extended; a real animal, matte; no lantern, no strap, no base" |
| `cmn_lokum_lantern` + harness | **Tripo** (lantern) + **code** (leather harness, felt pads, wax drips) | "A small antique brass candle lantern, 16 cm tall with its top ring, square, four clear glass panes, a short candle stub inside, domed cap with vent holes, tarnished brass polished at the edges by handling, wax drips; one object, no base" — panes rebuilt as the `glass` slot |
| `sat_door_lantern` | **Tripo** set 2 "wall lantern" + **code** (wrought-iron bracket) | "An old hand-made brass and tinned-iron hanging lantern from a small Aegean town, 40 cm tall, hexagonal body with six glass panes, one pane replaced by a slightly different piece of glass held with solder, a pierced domed cap with a ring on top, soot inside the top of the glass, a thick candle inside; tarnished, worn bright where hands open its little door; no bracket, no base" — panes → `glass` slot, flame → `emit_fire` |
| `sat_workshop_door` | **Tripo** set 2 "workshop door" | "A heavy old wooden shop door from a small Aegean town, 0.90 m wide and 2.05 m tall, vertical planks of grey weathered timber with faded blue paint left only in the cracks, hand-forged iron strap hinges and studs, a worn brass knob and an iron keyhole plate, the bottom edge patched with a tin strip; seen from the front; no frame, no wall" |
| `sat_house_neighbour` (wall shell with exact openings, sills, lintel, eaves) | **code** (`geo` + cinematic materials: lime-washed stone, plastered timber, tile) | the openings must land on the anchors above, which a generator cannot guarantee; set 2's "house front" is used as reference and for the window units and eaves brackets if they ingest cleanly |
| `sat_sedir_window` ×2 (casements, shutters, lace) | **Tripo** (from set 2 "house front" if separable) or **code** | shutters and casements as separate parts (two states) |
| `sat_shop_clock` (case) + `sat_clock_hands` + `sat_aperture_disc` | **Tripo** (case) + **code** (hands, disc painted with sun rising, sun high, sun into the sea, moon) | "An old round wall clock for a shop front, 56 cm across, white enamel dial with black numerals, cracked enamel, brass bezel, a small semicircular window above the centre, no hands; seen from the front, no base" |
| `cmn_street_cat_loaf` | **Tripo** set 2 "street cat" | "A sleeping ginger-and-cream tabby street cat curled in a loaf, life-size, 45 cm body, naturalistic, short coat with faded stripes, eyes closed, ears relaxed, real cat proportions; matte; no base" |
| `sat_pot_s/m/l` | **Tripo** set 2 "flower pots" | "Three old terracotta flower pots, 22 cm, 35 cm and 55 cm tall, sun-faded, white salt bloom, moss on one side, one mended with a twist of wire; empty; no base" |
| `sat_aksam_sefasi` (open / shut), `sat_geranium_tin` ×4 | **code** (`foliage` cards, two states) | cream-white four o'clocks; geraniums with faded red flowers kept ≤ C 0.11 |
| `cmn_taper_tin`, `cmn_taper`, `cmn_tea_glass`, `cmn_watering_can_small`, `sat_brass_disc` | **code** (lathe and box geometry, cinematic materials) | |
| `sat_vefat_ilani` | **code** (a card with a PIL-made texture: black border, illegible lines) | |
| `chr_lale_bag` | **Tripo** or **code** | "A worn canvas and leather travel holdall, 50 cm long, soft, its handles darkened by hands; no base" |
| `cmn_astrolabe` (at her hip) | **Tripo** set 2 "astrolabe" | as the set 2 brief |
| street, step, gutter, bakery corner, roofs beyond, tower massing and its 5:17 face, cypress, fig branch | **code** | terrain pieces, `geo`, foliage cards; tower stone in the lime/andesite library |
| sky, fog, motes | **engine / previz** | per §4 |

## 4. Light (TECH_SPEC §7 units)

| Light | Where | Colour | Level | Notes |
|---|---|---|---|---|
| sun | elevation ≈ −21° (full night), below the hills on the right | — | **0 lux** | no seam on any horizon |
| moon | thin waning crescent, low in the east (screen right, behind): direction toward the moon S ≈ (0.75, 0.42, 0.51) | `#B7C3D9` | **0.15 lux** | the rim on the right edges of Lale, the cat and the eaves |
| sky light | dome | `#4A5A7E` | tune to the targets of §6 (start from the `r4_night` value and lower it until the moonlit wall reads L 0.24–0.30) | the night must stay dark |
| **grandfather's lantern** (pool light) | (104.6, 1.70, 0.90) | **`#FFB354`** (70 % honey `#FFB347` over candle `#FFB46B`) | **14 cd**, attenuation radius **2.25 m** (reach × 1.5), source radius 0.02 m, **shadowed** | volumetric scattering low: a halo ≤ 0.6 m radius, never a sphere; flame core `emit_fire` 45 nits `#FFE2B0`; glass 12 nits honey; flicker ≤ 8 % at 0.5–3 Hz |
| Lokum's candle (pool light) | root + 0.45 m | `#CEACD3` (70 % lavender over candle) | **6 cd**, radius 1.8 m, no shadow | glass 10 nits lavender; low flame |
| bakery bulb | (98.3, 1.4, 2.8), inside | `#FFD1A0` | 20 cd, radius 4 m, no shadow | window emissive 8 nits `#F2D2A6` (steamed); oven vents 10 nits `#FF8A3D` |
| street lamp (out of frame right) | (116.0, 3.2, 1.0) | `#FFD1A0` | 15 cd, radius 6 m, no shadow | a pale steady spill on the cobbles at the right edge; the moth circles it (frame B) |

**Atmosphere**: exponential height fog, density 0.020, height falloff 0.25, inscattering `#2A3550`,
start 8 m; volumetric fog on, forward scattering 0.3, albedo `#C8CEDA`; sea mist below y −2 (frame B).
**Motes** in the lantern's pool: band 4 (sunset), long sideways drift; 30–40 soft specks 1.5–3 cm,
slowly twinkling as they turn, densest at the clock, the flowers and the window (the things that
answer), thinning to nothing at 1.5 m; none in Lokum's quiet pool (MECHANIC R7.3).

## 5. Cameras

**Frame B — the two clocks (the frame that is judged).** Position (104.8, 1.2, −34.0), look-at
(104.8, 6.0, 0.0), letterbox **2.39:1** with a visible vertical FOV of 22° (full-frame vertical FOV
29.3°), sensor 64 mm, f/1.4, focus 34.0 m. The tower's dead face at 5:17 above the roofs and the shop
clock's 6:47 under the lantern in one picture; the stacked chairs, the notice on the door, Lale under
the window; the square's edge, the bakery, the moth at the street lamp, sea mist in the lower town on
the left. Camera tilt 8° (keep it there: verticals converge only slightly). Lale ≈ 13 % of the
letterboxed height. At 34 m the shop clock's aperture is only ≈ 12 px at 1080 p, under the 20 px floor
of `ART_DIRECTION.md` §2.4: Frame B is therefore judged at **3840 × 2160** (aperture ≈ 25 px), as a
poster is.

**Frame A — the game camera (the readability check).** Position (105.4, 2.6, −21.0), look-at
(105.4, 1.9, 0.0), vertical FOV 24.7°, 16:9, sensor width 64 mm, f/1.4, focus 21.0 m, letterbox 0.
Lale ≈ 18 % of the frame height. It proves that the game camera reads the rule (aperture ≈ 23 px at
1080 p); the tower is not in it. Final 1920 × 1080 (Blender working renders ≤ 1280 × 720 and ≤ 64
samples per TECH_SPEC §2; the finals with the main session's approval, ≈ 5 min each on two threads
at 1080 p, about four times that at 2160 p).

## 6. Grade and targets (measured on the displayed frame)
- White balance 5600 K; contrast 1.08; saturation 0.92; shadow tint toward `#1C2333` (15 %);
  highlight tint `#FFF4E6` (5 %); bloom 0.35, threshold 1.0 (practicals only); vignette 0.25;
  grain 0.05; no chromatic aberration, no lens dirt, no painterly filter.
- OKLab L targets: frame mean **0.20–0.26**; darkest 5 % **≥ 0.06**; the moonlit lime wall at
  x 109–110 **0.24–0.30**; the lime wall 0.5 m from the lantern **0.75–0.85** (clipping only within
  0.25 m of the flame); Lale's coat against the lantern-lit wall ΔL ≥ 0.3.
- Chroma: outside the lantern's light, 95 % of pixels C ≤ 0.07; the honey pool and the glass are the
  most saturated thing in the frame; the bakery window is visibly paler and steadier.
- DOF: the house, the pots and the cat at full sharpness; the tower shaft (z ≈ 9) ≤ 2 px; the fig
  branch soft.
- Readability: the aperture's sinking sun and the 6:47 hands readable at 1080 p (dial ≈ 59 px,
  aperture ≈ 23 px); the open window vs the shuttered one, the open flowers vs the shut ones, the
  neighbour's silhouette, all readable at thumbnail size.

## 7. What would make it fail (reject and redo)
Any toy proportion; any surface colour that competes with the honey; a halo or fog sphere around the
lantern; the pool reading as a lit disc on the ground; the bakery brighter than the lantern; a black,
unreadable night or a flat blue one; blur on the house or the cat; a face with sparkle eyes or a
smile; a placeholder anywhere in frame; text that can be read on the death notice.

## 8. What cannot be judged from this frame (honestly)
The motion (flicker, motes turning, the neighbour's watering, Lokum's gait), the sound (the pre-dawn
hush, the sunset band's hour voice of far gulls and sparrows settling), and the skinned characters in the
engine: until the bone-setting API is verified (TECH_SPEC §6.2), the engine frame uses posed static
meshes of Lale, the neighbour, Lokum and the cat exported from their rigs.
