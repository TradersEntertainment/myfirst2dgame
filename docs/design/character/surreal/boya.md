# Boya — boyanmış figür / the painted figure (yön önerisi, taslak)

> **Sahip için.** Bu yönde Lale, kasabanın boyalı fonlarından çıkıp gelmiş bir kadın: üç boyutlu ama her
> yüzeyi birkaç düz, örtücü boya lekesinden (guaş gibi); yüzü beş fırça darbesi (iki kaş, gözlerin gölgesi,
> burnun düzlemi, ağız). Işığı boyamıyoruz: kumaşın ve tenin yalnızca kendi rengini boyuyoruz, ışığı oyunun
> gerçek ışıkları (fener, ay, saat havuzları) veriyor; biçimi düzlemlere oyulmuş olduğu için ışık üzerine
> resimdeki gibi birkaç büyük leke halinde düşüyor. Üzerinde hiçbir şey kendiliğinden parlamıyor. Güçlü
> yanı: gece 194 pikselde ensedeki örgü halkası, boğazdaki kırmızı nokta, belden açılan palto ve ucunda alev
> olan uzun sırıkla bir kadın olarak okunuyor; saat havuzlarında (F8) rengi saate göre gerçekten değişiyor.
> Zayıf yanı (dürüstçe): şu hâliyle yakın çekimde **boyanmış ahşap bir oyma figür** gibi duruyor, guaş resmi
> gibi değil; eller hâlâ kaba; fırıncı Rahmi'nin önlüğü tahta gibi. Seçerseniz bir gün daha bunlara gider (§10).

**The idea in one sentence a stranger could say back:** *a carved woman painted in a few flat colours, who
takes the town's real light like a figure in an oil sketch.*

Files: `pipeline/_explore/lale_surreal/boya/` (`build.py` the figure, `paint.py` the surface, `geo.py` lofts
and tubes, `baker.py` Rahmi and F9, `firstlook.py`). Pictures: `previews/character/surreal/boya/`.

## 1. Silhouette rules
- **194 px:** a dark column that breaks at the waist (half-belt, 0.64 of her height) and flares to a hem
  0.42 m from the ground; ~50 px of lighter trouser and boot below; a **separate heavy loop** at the nape with
  daylight inside it; shoulders ≤ 1.1 × hips (narrowed and sloped in round 1: round 0 had a man's pads);
  a long vertical with a flame at its top. One 7 px red band at the throat.
- **40 px:** five things survive (F7): the waist break, the loop, the leg gap below the hem, the pole with
  its light, a 1–2 px red point.
- Proportion 7.5 heads (0.22 m head), long neck and forearms; no big head, no big eyes.

## 2. The face
A carved head of flat planes (a low-resolution, flat-shaded ellipsoid: the painter's block-in) and five
strokes laid ON it as thin ribbons that follow the surface: heavy straight brows (inner end lower), one
dark plane of eye shadow under each (no eye, no white, no pupil, never lit), a wedge nose with one lighter
plane, a wide thin mouth. Long face, firm jaw. Hair pulled back flat, a clean painted hairline. It reads
adult and tired, never doll-like; its risk is the opposite (wood carving, see §9).

## 3. Cloth, hair, and our spring chains
- **Coat** (two lofted halves on the 16 coat joints, solidified over a grey lining): every ring of the
  skirt is built from the four chains `coat_fl/fr/bl/br_01–04`, so whatever the springs do, the cloth
  follows; front opening and vent opening per pose; three folds per half placed on purpose, deepest at the
  side seam. Authored per pose: run (vent parts, fronts open round the leading knee), jump (bell), kneel
  (left front laid over the planted thigh and falling past the knee; back panels pooled over the right
  calf; see `KNEEL_COAT`).
- **Braid 4:** the doubled loop is a closed curve through `braid_01–04`, plaited from three strands round
  a core (a 0.25 m pendulum, never a whip; swing 14–32°, 70° at the jump apex). Wick tie a pale band.
- **Strands 4:** two short temple strands, close to the head (lift in the run).
- **Bag 2** (morning only, not built), **astrolabe 2** (brass disc on its chain at the right hip; in the
  kneel it has swung down onto the pooled coat), **watch 1** (steel, upside down on the left lapel).
- The **red band has no bone**: a closed narrow ring at the collarbone line (evening state). It never flies.

## 4. The accent
One madder red at the throat, the pale linen collar points and the striped turned-back cuffs: three light
points on the dark column, so the hands and neck read first. No other saturated colour (the brass is
dulled to stay below the red).

## 5. What is surreal, and why it belongs to this story
She is not a person photographed; she is a **figure from the same painting as the town** (DIRECTION_V2 §4.6d:
the backdrop is a painting). In Saatli the morning and evening halves of everyone have come apart; she is
the one who stitches them back, and she looks like what holds the town together: paint. The surreal part
is the surface and the carving, never the anatomy or the light.

## 6. Light (the shading rule) — how paint and real light live together
1. **Local colour is painted**, as 3–5 opaque dabs per material that differ in hue more than in value
   (a painter keeps a plane's value and breaks its colour). Voronoi dabs stretched along the stroke, bent by
   a low noise. No photographic texture, no pores.
2. **The planes are carved in the geometry** (flat-shaded head, loft rings, folds), so any real light lands
   in a few big shapes. The paint barely tilts the normal (≤ 0.08).
3. **The painter's key** is in the albedo only: planes facing the sky are painted up to +12–20 % lighter,
   planes facing the ground as much darker. It reflects, never emits; in darkness she is black like
   everything else; under the hour pools she takes their colour (F8: lavender, white-gold, honey).
4. **Nothing on her emits.** The only lights are the pole's flame (a real point light at the cup, 5 W in the
   kit's units: a "drawing light" of about 1 m, which in the engine is a small light on the character
   lighting channel; its own brass cup is told not to shadow it, as LALE §5.7 asks), the match and the lamps.
   This helps the player: by night the brightest things on her are the hand on the pole, the collar and the
   face nearest the flame, and her body tells which hour she stands in.

## 7. The verbs
Run: the vent parts and the tails trail, the loop swings back, the pole forward tip-up. Jump: the coat
bells, the loop lifts. Vault and strike: the long line of the pole; feet and shadow always on the ground
line. Kneel and light a match: on the right knee, the coat pooled, the match flame between her fingers at
the lantern's door (F4). Wind a crank / palm on a door: the hands are real five-finger hands (palm block,
three-segment fingers, thumb; a fist that wraps the pole), weak in close-up (§9).

## 8. Morning against evening; karaltılar; the living; the tortoise
- Morning: the same figure closed (loop tucked, band high), the key in the albedo reads flatter under the
  cool sky (F3). Evening: loop out, coat open, pole lit.
- **Never a karaltı:** she has feet on the ground and a shadow (F1, F3), a painted LOCAL colour that the
  light reveals (a karaltı is unlit dark cloth), the red point, the loop, and the light at the end of a line.
- **The living** (F9): Rahmi in the same paint is her opposite in shape: wide, low, a white block of apron,
  a white cap, bare floured forearms, grey moustache, no long line, no loop, no red. The two cannot be
  confused at 194 px.
- **The tortoise** stays a real animal, painted in the same language, without a light on his back (the
  "Momo" read of round 1); not shown in this round.

## 9. How it would be built for the game
- **By code (all of it here):** the coat lofts on the chains, the braid, the band, the face strokes as
  ribbons conforming to the head, the pole. In the engine: skinned meshes from these lofts; a material with
  a hand-painted albedo atlas (dabs baked from the procedural shader), the painter's key baked into the
  albedo, flat or lightly smoothed normals by design, standard lit shading, no emissive. Moving lights work
  for free because only albedo is painted.
- **A generator could give** a better carved head and hands as a base mesh. At most two prompts, generic:
  1. "carved wooden sculpture head of a tired woman in her early thirties, long face, high flat cheekbones,
     straight nose, hair pulled back flat, planar faceted surfaces like a sculptor's block-in, no texture,
     neutral expression, adult proportions"
  2. "pair of long slender adult hands, one relaxed open and one closed around a 3 cm wooden rod, simplified
     planar carved forms, separate fingers, short square nails, neutral grey material"

## 10. The three biggest risks, and one more day
1. **Reads as a carved wooden folk figurine / toy**, not a painting (the flat facets and the egg of hair push
   it there; one step from "turistik hediyelik"). With a day: break the silhouette edges with painted lost
   edges (an inverted-hull of the neighbour colour), a looser stroke texture (larger, directional, visible
   bristles), the hair as two or three big painted masses instead of a helmet.
2. **The hands** are still tongs open and doughnut-stacks round the pole. With a day: one sculpted hand in two
   states (open, gripping) with knuckle planes, reused.
3. **At night she is mostly a silhouette** against the lamp (the camera sees her unlit side): the woman read
   rests on the loop, the waist and the flame, not on the face. With a day: test the pole flame at 5–8 W
   against the 150 W lamp, and the evening band one stroke wider.
Also: Rahmi's apron is a stiff board and his shoes are clogs; his kneading pose is not built.
