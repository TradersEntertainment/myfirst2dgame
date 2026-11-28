# vista — Saatli'nin manzaraları, katman katman / the vistas as layered paintings

## Türkçe özet

Bu paket, kasabanın uzak manzaralarını **katmanlı resimler** olarak üretir. Tek bir kasaba (Saatli) kodla
kurulur: evler yamaçta eş yükselti çizgileri boyunca dizilir (kutu merdiveni değil: her evin alt
katı yokuşa göre taş kaide olur, çatılar balık pulu gibi bindirir), zeytinlikler düzensiz sekiler
üzerinde, kuru taş duvarlar, mezarlık tepesinde servi kümesi, ova yolu boyunca kavaklar, ada, burun ve
sırt. Bir **tanım dosyası** (`studies/*.vista.json`) yalnız kamerayı, saati, havayı (görüş mesafesi),
katmanların uzaklık aralıklarını ve yakın planı seçer. Blender her derinlik katmanını **aynı kamerayla
ayrı ayrı** ve kendi alfasıyla işler; ışık "plaka" olarak saklanır (albedo, normal, konum, gölgeli ay/güneş
ışığı, ortam kapanması, pencere kimlikleri). Sonra derleyici her katmanı **gerçek gökyüzü aracının
(`pipeline/sky`) aynı güneşi, ayı ve gök ışığıyla** yeniden aydınlatır, hava perspektifini uygular
(kontrast exp(−3,912·d/V), renk o yöndeki ufuk göğüne doğru), deniz (gerçek parıltı yolu), bulut (rüzgâr
yönünde, perspektifte), sis gölü, uzak ışıklar ve duman ekler, tek bir ton eğrisinden geçirir, ardından
her katmanı ressam gibi sadeleştirir (içerideki ayrıntı silinir, kenar keskin kalır) ve saat anahtarının
değerlerine göre notlar. Aynı katmanlar motora kart (plaka) olarak verilebilir.

Komutlar aşağıda. Üç çalışmanın resimleri, katman dökümleri, küçük resim/değer sayfaları ve paralaks
şeritleri `previews/vistas/` altındadır; her geçişin notu `previews/vistas/PASSES.md`'de.

---

## What it is

```
studies/<id>.vista.json   the description file (camera, date and minute, air, layers, near dressing,
                          lights, cloud, smoke, fog, art-key grades, far secret)
land.py      the relief of Saatli as functions of W (x east, y north, h up; metres; tower foot = origin)
world.py     the town as one deterministic world: houses on the contour, the tower, the mosque and minaret,
             the cemetery knoll (with the fresh grave), olive groves on terraces with harvest nets and
             families, the plain's poplar and eucalyptus rows, the press, farms and huts
near.py      near dressing per study (the square's edge, the street row, the mosque-yard parapet with Lale,
             his garden wall and persimmon, the bus shelter, the poles)
build.py     Blender (bpy module, Cycles CPU): terrain per layer as a polar band whose cell follows the
             pixel size, earth curvature with refraction, a camera-invisible coarse caster for shadows from
             outside the frame; every layer rendered alone into a multilayer EXR ("plate")
exr.py       a small EXR reader (the venv has no OpenEXR binding)
compose.py   relight + air + sky + cloud + sea + fog + lights + smoke + paint + grade + lay the layers
sheets.py    layer breakdown, thumbnail-and-values, parallax strip, the principle measures (OKLab)
parallax.py  plates re-projected on their own relief for a moved camera; tears are counted
deliver.py   the deliverables of the three studies into previews/vistas/
run.py       command line: build / compose
```

## The description file

```jsonc
{
 "id": "study_a_0517", "vista": "B",
 "date": "2004-10-29", "time": "05:17",          // Turkish civil time of that date (pipeline/sky)
 "lat": 38.5, "lon": 26.9,
 "camera": {"pos_W": [2.2, -43.6, 161.2], "yaw": 0.0, "pitch": 8.0, "vfov": 22.0, "aspect": 2.39},
 "atmosphere": {"name": "pastirma", "visibility_m": 15000, "k_rgb": [0.85, 1.0, 1.2]},  // the air law's V
 "wind": {"to_deg": 40.0},                        // ONE wind: cloud strands, smoke, sea lanes
 "layers": [ {"id": "L4_quarter", "range": [90, 470]}, ... ],   // distance bands from the camera (m)
 "content": {"windows": {"threshold": 0.52},      // which households are lit (clustered field)
             "olives": {"rmin": 300, "rmax": 2200, "harvest": false}},
 "near": [{"kind": "square_edge", "layer": "L3_square"}],
 "windows_light": {"fraction": 1.0, "nits": 5.0},
 "far_lights": [{"layer": "L6_plain_bay", "kind": "sodium", "nits": 40, "pos": [[x, y, h], ...]}],
 "boats": [{"nits": 60, "pos": [[x, y, h], ...]}],              // cold-white lamp boats on the sea
 "clouds": [{"height": 8500, "cover": 0.3, "scale_along": 16000, "scale_across": 2600,
             "wind_to_deg": 40, "band": [-45, 15], "gain": 4.0}],
 "smoke": {"fraction": 0.2, "rise": 14, "inversion": 232, "still": true},
 "fog":   {"top": 38.0},                          // a level fog lake (study c)
 "mist":  {"top": 152, "visibility_m": 900},       // smoke/mist lying in the ravines
 "frost": {"layers": ["L1_near"], "times": ["07:50", "07:35", "07:20"]},   // sun-time map
 "grades": {"L4_quarter": {"kuwahara": 2, "compress": 0.75, "target_L": 0.215}, "sky": {...}},
 "far_secret": {...}, "small_secrets": [...], "movers": [...]
}
```

`grades` is the art key of the hour, per layer, in OKLab: `target_L` (the layer's mean value — the
few-value plan), `compress` (its internal value range), `chroma`/`cmax`/`tint`, `kuwahara` (radius of the
painterly simplification in pixels at 960 wide; scaled ×2 at 1920), `slope` (the tone curve's contrast
for land). The sky's grade adds the horizon's airlight band, named skyglows and a target zenith value.
Study B carries a list of `keys` (one per minute of the seam) with targets from VISTAS_DRAFT §4.3.

## How to build

Every render: `nice -n 10`, 2 threads, one at a time.

```
cd pipeline
# plates (Blender): development 960 x 16 samples, finals 1920 x 32
nice -n 10 /opt/sunturn/venv/bin/python -m vista.run build vista/studies/study_a_0517.vista.json --width 960 --samples 16
# a parallax set: small, with overscan to the right for a 30 m move
nice -n 10 /opt/sunturn/venv/bin/python -m vista.run build vista/studies/study_a_0517.vista.json --width 480 --samples 8 --overscan 0.6 --tag _par
# compose and deliver (no Blender)
nice -n 10 /opt/sunturn/venv/bin/python -m vista.deliver a --width 1920
nice -n 10 /opt/sunturn/venv/bin/python -m vista.deliver a --parallax
```

Plates go to `/tmp/sunturn-vistas/lookdev/<id>/plates_<width><tag>/` (`<layer>__k<i>.exr` per key light,
`plates.json` with the camera, the key directions, the chimneys and the minaret's ring).

## Layers as cards for the engine — what is true tonight (2026-11-28)

**The binding contract is `docs/design/VISTAS.md` §6.** What this package does today, honestly:

* **The plates are beauty bakes per hour, not relightable ones.** `compose` adds the key light only while the
  current sun is within ~8° of the baked direction (dot > 0.99); beyond that the land loses its sunlight. The
  extra sun positions (`k1..kN`) feed only the frost mask. The earlier claim "one bake per vista per season
  band, hours as grade numbers" was not true of this code; it becomes true with the **H horizon map**
  (VISTAS §6.3), which replaces the T channel.
* **The previz paints after the tone curve** (Kuwahara, per-layer grades on the frame's own means, and the new
  `paint.py` passes). An Unreal material cannot do that; these passes are **specifications** for frozen
  per-key constants and for painting the inputs (A, AO, N) at card resolution (VISTAS §6.3).
* **Parallax** (`parallax.py`) splats each pixel at its own position and counts only small holes; the gate is a
  ground-truth comparison and a rasterised depth mesh (VISTAS §6.10).
* **No depth of field** is applied to vistas in the previz; the engine's f/1.4 blurs them ≈ 7 px at 1920
  (VISTAS §6.6).
* **Z and W are dropped from the engine set**; lights are an instance list; textures A + N + H ≈ 210 MB per vista.

## The painter's half (`paint.py`, added 2026-11-28)

Declared per study in the scene file under `paint` and in the layer `grades`:
`paint.sun` (aureole + pale disc), `paint.sea` (the sea from the sky it mirrors, the stroke glitter),
`paint.sky_lateral`, and per layer `two_value`, `veg`, `split`, `regions`, `rim`, `flags`. Clouds take
`cover` as the fraction of the frame's sky (`cover_mode: frame`) and `min_rel` (never darker than the sky
behind). `door_lamps` hangs one lamp under every chimney of a layer. A key may carry `override` (its own air,
paint, lights) and `plates_tag` (its own near layer, the rest falling back to the main plates).
`deliver.py` refuses a study whose `calendar` checklist has an item neither `present` nor `waived` with a reason.

## Time per study on this machine (2 threads of a shared 4-core CPU, nice 10)

Filled in at the end of the round in `previews/vistas/PASSES.md` (section "Costs").

## What is changed from VISTAS_DRAFT (the look-dev's proposals)

* **The mosque moved** from W (−160, 170) to (−55, 312), on the high ground of the quarter: at the draft's
  place it lies 37° left of every north frame and below the eye, so neither the minaret nor its yard can
  be in vista B. Its yard's WSW parapet is now on the east lip of a side valley, which is also vista D's
  terrace (camera W (−64.7, 317.6), eye 177.2 m).
* **A side valley (Cami Deresi)**, a tributary of the ravine running NNW past the mosque (`land.side_valley`):
  without it the quarter, which is higher than the square, hides the plain and the bay from every street
  camera — the draft's "sea gap over the mosque yard" had no ground to stand on.
* **A bay north-west of the plain**, closed by the cape (`land.coast_x`), so that the north frames have
  sea in their gap. The coast west of the town (vista D) is as the draft has it.
* **The square's west end is the head of the stepped lane** (the ground falls away north of y −30 and
  west of x −10). From Frame B's eye, 1.2 m above the square, the square's own flat edge otherwise hides
  everything lower than −0.3°: the bay is at −1.24°.
* **The south bank is level** around the square (the draft's rib made it 20 m lower than the square).
* **Fog lake top 38 m above sea level** (13–35 m deep over the plain), not 60 m deep: with 60 m no poplar
  (16–24 m) or the press chimney (18 m) could pierce it, which the draft asks for.
